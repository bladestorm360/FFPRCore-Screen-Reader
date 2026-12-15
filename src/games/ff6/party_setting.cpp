#include "../../core/displayed_ui.h"
// The defense and airship arrangements use the same base controller. Native
// SelectContent supplies a selected index within a section. Entering another
// section focuses its cursor directly from the native state initializer.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>
#include "../../core/core.h"
#include "../../core/dedup.h"
#include "../../core/frame.h"
#include "../../core/hooks.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/say.h"
#include "../../core/text.h"
#include "../../core/ui_util.h"
#include "../../core/unity.h"
#include "../../core/status/status.h"
#include "../../core/system/cursor_event.h"

namespace ffpr::ff6 {
namespace {

constexpr uint8_t k6 = game::kFF6;

ref::Class  kPartySetting{"Last.UI.Common", "PartySettingMenuBaseController", k6};
ref::Field  fPartyStateMachine{kPartySetting, "stateMachine"};
ref::Field  fPartyMembers{kPartySetting, "members"};
ref::Field  fMembersCursor{kPartySetting, "membersCursor"};
ref::Field  fSlotsCursor{kPartySetting, "slotsCursor"};
ref::Field  fSelectingCursor{kPartySetting, "characterSelectingCursor"};
ref::Field  fSelectingCharacterId{kPartySetting, "selectingCharacterId"};
ref::Field  fPartySlotCount{kPartySetting, "slotCount"};
ref::Field  fSlot1Members{kPartySetting, "slot1Members"};
ref::Field  fSlot2Members{kPartySetting, "slot2Members"};
ref::Field  fSlot3Members{kPartySetting, "slot3Members"};
ref::Method mPartySelectContent{kPartySetting, "SelectContent", 1};
ref::Method mPartyOpen{kPartySetting, "Open", 6};
ref::Method mGetSlotCharacterId{kPartySetting, "GetSlotPostionCharaterId", 2};
ref::Method mSetSlot{kPartySetting, "SetSlot", 3};
ref::Method mBindCursor{kPartySetting, "SetCursor", 3};
ref::Class kPartyManager{"Last.Management", "PartySettingManager", k6};
ref::Method mPartyClose{kPartyManager, "Close", 0};
ref::Field fManagedController{kPartyManager, "controller"}, fIsOpen{kPartyManager, "isOpen"};
ref::Class kOpenCoroutine{"Last.Management", "PartySettingManager.<Open>d__7", k6};
ref::Method mOpenStep{kOpenCoroutine, "MoveNext", 0};
ref::Field fOpenManager{kOpenCoroutine, "<>4__this"};
ref::Class kCursor{"Last.UI", "Cursor", k6};
ref::Method mCursorFocus{kCursor, "SetFocus", 1};

ref::Class  kOwnedCharacter{"Last.Data.User", "OwnedCharacterData", k6};
ref::Method mCharacterId{kOwnedCharacter, "get_Id", 0};

// PartySettingMenuBaseController.State (FF6)
enum PartyState {
    FirstSlotSelect = 1, FirstMemberSelect = 2, MemberSelect = 3, MemberSelecting = 4,
    SlotSelect = 5, SlotSelecting = 6, SlotIndexSelect = 7, SlotIndexSelecting = 8, OnlySlotSelect = 9,
};

constexpr const char* kCtxPartySelect = "PartySetting.Select";
enum class Section { None, Characters, Slots };
void* g_controller = nullptr;
void* g_members_cursor = nullptr;
void* g_slots_cursor = nullptr;
void* g_selecting_cursor = nullptr;
Section g_announced_section = Section::None;
uint64_t g_focus_epoch = 0;
bool g_focus_posted = false;
bool g_selection_pending = false;
bool g_focus_available = false;
bool g_opening_pending = false;
bool g_opening_available = false;
struct Placement {
    int count = 0;
    int index = -1;
    int character_id = 0;
};
Placement g_placement;

bool is_member_state(int s) { return s == FirstMemberSelect || s == MemberSelect || s == MemberSelecting; }
bool is_slot_state(int s)
{
    return s == FirstSlotSelect || s == SlotSelect || s == SlotSelecting || s == SlotIndexSelect ||
           s == SlotIndexSelecting || s == OnlySlotSelect;
}

Section current_section(void* controller)
{
    const int state = ui::state_tag(controller, fPartyStateMachine);
    if (is_member_state(state)) return Section::Characters;
    if (is_slot_state(state)) return Section::Slots;
    return Section::None;
}

bool list_has(void* int_list, int value)
{
    int n = unity::list_count(int_list);
    if (n < 1 || n > 4) return false;
    for (int i = 0; i < n; ++i)
        if (unity::list_value<int32_t>(int_list, i) == value) return true;
    return false;
}

int assigned_party(void* controller, int id)
{
    if (id <= 0) return 0;
    if (list_has(ref::rd<void*>(controller, fSlot1Members), id)) return 1;
    if (list_has(ref::rd<void*>(controller, fSlot2Members), id)) return 2;
    if (list_has(ref::rd<void*>(controller, fSlot3Members), id)) return 3;
    return 0;
}

int selected_character_id(void* controller)
{
    if (!displayed::container_visible(g_selecting_cursor)) return 0;
    return ref::rd<int32_t>(controller, fSelectingCharacterId);
}

/// BuildCharacterAnnouncement: name, level, HP, MP, party assignment (FF4's native wording).
std::wstring character_announcement(void* controller, int index, bool from_focus)
{
    void* members = ref::rd<void*>(controller, fPartyMembers);
    const int count = unity::list_count(members);
    if (count < 1 || count > 14 || index < 0 || index >= count) return {};
    void* character = ui::list_item(members, index);
    if (!character) return {};
    std::vector<std::wstring> parts;
    void* view = displayed::field(controller, "view");
    auto name = displayed::text_field(view, "currentCharacterNameText");
    const int id = ref::call<int32_t>(mCharacterId, character);
    const int party = assigned_party(controller, id);
    const bool selected = id > 0 && id == selected_character_id(controller);
    if (from_focus || party) {
        auto focused_name = status::character_name(character);
        if (focused_name.empty()) return {};
        if (party || name != focused_name) {
            // An assigned member keeps its roster index. The native view
            // hides the portrait and details while the slot shows its owner.
            // During a handoff the details can also belong to the last focus.
            auto* list = displayed::field(view, "currentMemberContents");
            auto* card = ui::list_item(list, index);
            if (!displayed::container_visible(card)) return {};
            if (party) focused_name += L", " + TF(L"Party {0}", {text::num(party)});
            if (selected) focused_name += L", " + T(L"selected");
            return ui::menu_position(focused_name, index, count);
        }
    }
    if (name.empty()) return {};
    parts.push_back(name);
    auto job = displayed::text_field(view, "currentChracterJobText");
    auto level = displayed::pair(view, "fixedLevelText", "currentLevelText");
    auto vitals = displayed::vitals(view);
    for (auto value : {job, level, vitals}) if (!value.empty()) parts.push_back(std::move(value));
    auto assignment = T(L"not assigned");
    if (!text::is_blank(assignment)) parts.push_back(assignment);
    if (selected) parts.push_back(T(L"selected"));
    std::wstring out;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i) out += L", ";
        out += parts[i];
    }
    return ui::menu_position(out, index, count);
}

/// GetCharacterName: the member with this id.
std::wstring member_name(void* controller, int character_id)
{
    void* members = ref::rd<void*>(controller, fPartyMembers);
    int n = unity::list_count(members);
    if (n < 1 || n > 14) return {};
    for (int i = 0; i < n; ++i) {
        void* m = unity::list_at(members, i);
        if (m && ref::call<int32_t>(mCharacterId, m) == character_id) return status::character_name(m);
    }
    return {};
}

/// AnnounceSlot: the grid is 2 columns per party, parties side by side, 2 rows.
std::wstring slot_announcement(void* controller, int index)
{
    int slot_count = ref::rd<int32_t>(controller, fPartySlotCount);
    constexpr int kPartyWidth = 2;
    if (slot_count < 1 || slot_count > 3 || index < 0 || index >= slot_count * 4) return {};
    int total_width = slot_count * kPartyWidth;
    int row = index / total_width;
    int col = index % total_width;
    int party_number = col / kPartyWidth + 1;
    int position = row * kPartyWidth + col % kPartyWidth + 1;

    int character_id = ref::call<int32_t>(mGetSlotCharacterId, controller, slot_count, static_cast<int32_t>(index));
    std::wstring occupant;
    if (character_id == 0) {
        occupant = T(L"Empty");
    } else {
        occupant = member_name(controller, character_id);
        if (occupant.empty()) occupant = TF(L"Character {0}", {text::num(character_id)});
    }
    return TF(L"Party {0}, Position {1}: {2}", {text::num(party_number), text::num(position), occupant});
}

void publish_selection(void* controller, Section section, int index, bool from_focus,
                       std::wstring heading = {})
{
    std::wstring line;
    if (section == Section::Characters) line = character_announcement(controller, index, from_focus);
    if (section == Section::Slots) line = slot_announcement(controller, index);
    if (!line.empty() && section != g_announced_section) {
        g_announced_section = section;
        dedup::reset(kCtxPartySelect);
    }
    if (!line.empty() && !dedup::text(kCtxPartySelect, line)) line.clear();
    if (!heading.empty()) {
        if (!line.empty()) heading += L". " + line;
        ffpr::say(heading, true);
    } else if (!line.empty()) {
        ffpr::say(line, true);
    }
}

int focused_index(Section section, bool opening)
{
    if (section == Section::None) return -1;
    auto* cursor = section == Section::Characters ? g_members_cursor : g_slots_cursor;
    if (!unity::alive(cursor)) return -1;
    // The roster's populated card and detail panel establish its opening
    // selection while the native cursor is still being revealed.
    if (opening && section == Section::Characters) return ui::cursor_index(cursor);
    return displayed::container_visible(cursor) ? ui::cursor_index(cursor) : -1;
}

using OpenStep_t = bool (*)(void*, const void*);
OpenStep_t o_OpenStep = nullptr;
bool d_OpenStep(void* self, const void* mi)
{
    const bool more = o_OpenStep(self, mi);
    if (more || !frame::on_main_thread() || !g_opening_pending) return more;
    hooks::guarded("FF6.PartySetting.OpenReady", [&] {
        // The shared manager sets isOpen after SetupMenuBackground returns.
        // Both views have populated their title and roster before that yield.
        auto* manager = ref::rd<void*>(self, fOpenManager);
        if (!ref::rd<bool>(manager, fIsOpen)) return;
        auto* controller = ref::rd<void*>(manager, fManagedController);
        if (controller != g_controller) return;
        g_opening_pending = false;
        if (!displayed::container_visible(controller)) return;
        auto heading = displayed::text_field(displayed::field(controller, "view"), "titleText");
        const auto section = current_section(controller);
        publish_selection(controller, section, focused_index(section, true), true, std::move(heading));
    });
    return more;
}

void retire()
{
    ++g_focus_epoch;
    g_controller = g_members_cursor = g_slots_cursor = g_selecting_cursor = nullptr;
    g_announced_section = Section::None;
    g_focus_posted = false;
    g_selection_pending = false;
    g_opening_pending = false;
    g_placement = {};
}

using Open_t = void (*)(void*, void*, int32_t, void*, void*, void*, bool, const void*);
Open_t o_PartyOpen = nullptr;
void d_PartyOpen(void* self, void* members, int32_t count, void* fixed, void* cancel,
                 void* defaults, bool last_battle, const void* mi)
{
    o_PartyOpen(self, members, count, fixed, cancel, defaults, last_battle, mi);
    if (!frame::on_main_thread() || !self) return;
    hooks::guarded("FF6.PartySetting.Open", [&] {
        retire();
        g_controller = self;
        g_members_cursor = ref::rd<void*>(self, fMembersCursor);
        g_slots_cursor = ref::rd<void*>(self, fSlotsCursor);
        g_selecting_cursor = ref::rd<void*>(self, fSelectingCursor);
        g_opening_pending = g_opening_available;
    });
}

using Close_t = void (*)(void*, const void*);
Close_t o_PartyClose = nullptr;
void d_PartyClose(void* self, const void* mi)
{
    if (frame::on_main_thread()) retire();
    o_PartyClose(self, mi);
}

void schedule_focus_read(bool selection_marked)
{
    if (!g_focus_posted) {
        const auto epoch = g_focus_epoch;
        // Read the settled section and marker after native Confirm sets the
        // selected ID and completes the cursor handoff.
        frame::next_frame([epoch] {
            if (epoch != g_focus_epoch) return;
            g_focus_posted = false;
            const bool selection_event = std::exchange(g_selection_pending, false);
            if (g_placement.count) return;
            auto* controller = g_controller;
            if (!displayed::container_visible(controller)) return;
            const auto section = current_section(controller);
            if (section == Section::None) return;
            auto heading = selection_event && selected_character_id(controller) > 0 ? T(L"selected") : std::wstring{};
            if (section != g_announced_section)
                publish_selection(controller, section, focused_index(section, false), true, std::move(heading));
            else if (!heading.empty())
                ffpr::say(heading, true);
        }, "FF6.PartySetting.Focus");
        g_focus_posted = true;
    }
    if (selection_marked) g_selection_pending = true;
}

using Focus_t = void (*)(void*, bool, const void*);
Focus_t o_CursorFocus = nullptr;
void d_CursorFocus(void* self, bool focused, const void* mi)
{
    o_CursorFocus(self, focused, mi);
    if (!g_focus_available || !self || !frame::on_main_thread() || !g_controller ||
        g_focus_posted || g_opening_pending || g_placement.count ||
        (self != g_members_cursor && self != g_slots_cursor)) return;
    // SetFocus selects the animation and can be false on the active cursor.
    hooks::guarded("FF6.PartySetting.Focus", [] { schedule_focus_read(false); });
}

using BindCursor_t = void (*)(void*, void*, void*, void*, const void*);
BindCursor_t o_BindCursor = nullptr;
void d_BindCursor(void* self, void* default_object, void* focus_object, void* cursor, const void* mi)
{
    o_BindCursor(self, default_object, focus_object, cursor, mi);
    // Confirm in either view binds the separate selection marker.
    if (!self || !cursor || (!default_object && !focus_object) || !frame::on_main_thread() ||
        self != g_controller || cursor != g_selecting_cursor || g_opening_pending || g_placement.count) return;
    hooks::guarded("FF6.PartySetting.MarkSelection", [] { schedule_focus_read(true); });
}

using SelectIndex_t = void (*)(void* self, int32_t index, const void* mi);
SelectIndex_t o_PartySelectContent;
void d_PartySelectContent(void* self, int32_t index, const void* mi)
{
    o_PartySelectContent(self, index, mi);
    hooks::guarded("FF6.PartySettingMenuBaseController.SelectContent", [&] {
        if (!self || !frame::on_main_thread()) return;
        if (!g_focus_available && g_controller != self) {
            g_controller = self;
            g_announced_section = Section::None;
        }
        if (self != g_controller || g_opening_pending || g_placement.count) return;
        const auto section = current_section(self);
        if (section == Section::None) return;
        publish_selection(self, section, index, false);
    });
}

using SetSlot_t = void (*)(void*, int32_t, int32_t, int32_t, const void*);
SetSlot_t o_SetSlot = nullptr;
void d_SetSlot(void* self, int32_t count, int32_t index, int32_t character_id, const void* mi)
{
    int before = character_id;
    uint64_t epoch = 0;
    if (self && character_id > 0 && count >= 1 && count <= 3 && index >= 0 && index < count * 4 &&
        frame::on_main_thread() && self == g_controller && !g_opening_pending && !g_placement.count) {
        hooks::guarded("FF6.PartySetting.BeforePlacement", [&] {
            if (count != ref::rd<int32_t>(self, fPartySlotCount) || current_section(self) == Section::None) return;
            epoch = g_focus_epoch;
            before = ref::call<int32_t>(mGetSlotCharacterId, self, count, index);
        });
    }
    o_SetSlot(self, count, index, character_id, mi);
    if (before == character_id || epoch != g_focus_epoch || self != g_controller) return;
    hooks::guarded("FF6.PartySetting.Placement", [&] {
        if (ref::call<int32_t>(mGetSlotCharacterId, self, count, index) != character_id) return;
        // Let the view apply the changed slot and settle the native cursor.
        // The target index comes from the write, even if focus moves to the roster.
        frame::next_frame([epoch] {
            if (epoch != g_focus_epoch) return;
            const auto placed = std::exchange(g_placement, {});
            auto* controller = g_controller;
            if (!displayed::container_visible(controller)) return;
            const auto section = current_section(controller);
            if (section == Section::None || ref::rd<int32_t>(controller, fPartySlotCount) != placed.count ||
                ref::call<int32_t>(mGetSlotCharacterId, controller, placed.count, placed.index) != placed.character_id) return;
            const auto line = slot_announcement(controller, placed.index);
            if (line.empty()) return;
            g_announced_section = section;
            dedup::reset(kCtxPartySelect);
            ffpr::say(line, true);
        }, "FF6.PartySetting.Placement");
        // A native swap writes the focused destination before updating the old slot.
        g_placement = {count, index, character_id};
    });
}

/// The generic reader is handling one of the party screen's own cursors.
bool should_suppress()
{
    void* cur = cursor::current().cursor;
    if (!cur || !g_controller || !unity::alive(g_controller)) return false;
    return cur == ref::rd<void*>(g_controller, fMembersCursor) || cur == ref::rd<void*>(g_controller, fSlotsCursor) ||
           cur == ref::rd<void*>(g_controller, fSelectingCursor);
}

int install()
{
    int n = hooks::attach(mPartySelectContent, &d_PartySelectContent, &o_PartySelectContent) ? 1 : 0;
    const bool opened = hooks::attach(mPartyOpen, &d_PartyOpen, &o_PartyOpen);
    const bool closed = hooks::attach(mPartyClose, &d_PartyClose, &o_PartyClose);
    const bool focused = opened && closed && n && hooks::attach(mCursorFocus, &d_CursorFocus, &o_CursorFocus);
    g_focus_available = focused;
    g_opening_available = opened && closed && fOpenManager && fManagedController && fIsOpen &&
        hooks::attach(mOpenStep, &d_OpenStep, &o_OpenStep);
    const bool placed = opened && closed && mGetSlotCharacterId.ptr() && hooks::attach(mSetSlot, &d_SetSlot, &o_SetSlot);
    const bool selects = focused && fSelectingCharacterId && hooks::attach(mBindCursor, &d_BindCursor, &o_BindCursor);
    n += int(opened) + int(closed) + int(focused) + int(g_opening_available) + int(placed) + int(selects);
    events::on(events::Kind::MapChanging, [] { retire(); });
    events::on(events::Kind::TitleScreen, [] { retire(); });
    queries::define("MenuStates.Party.ShouldSuppress", [] {
        return hooks::guarded_r("FF6.PartySetting.ShouldSuppress", false, [] { return should_suppress(); });
    });
    cursor::add_suppressor("MenuStates.Party.ShouldSuppress");
    return n;
}

core::Install s_install{"FF6.PartySetting", &install, 512, game::kFF6};

} // namespace
} // namespace ffpr::ff6
