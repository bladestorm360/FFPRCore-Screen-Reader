// check-sources: text.cpp
// Exercise native entry, cursor handoffs and horizontal selections without launching FFVI.
#include "../src/games/ff6/party_setting.cpp"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>

namespace fixture {
struct PartyIds {
    std::array<char, 24> header{};
    int length = 4, padding = 0;
    std::array<int, 4> characters{};
};
struct PartyList {
    std::array<char, 16> header{};
    PartyIds* items = nullptr;
};
std::array<PartyIds, 3> assigned_ids;
std::array<PartyList, 3> assigned_lists;

struct Node {
    bool visible = true;
    int state = 0, index = 0, count = 0, id = 0, selected_id = 0;
    Node* member_cursor = nullptr;
    Node* slot_cursor = nullptr;
    Node* selecting_cursor = nullptr;
    void* member_list = nullptr;
    std::array<PartyList*, 3> assignments{};
    std::vector<void*> members;
    std::vector<void*> cards;
    std::array<int,12> slots{};
    std::wstring name;
    std::wstring detail;
    std::wstring heading;
};
struct Manager { Node* controller; bool open = false; };
struct Opening { Manager* manager; bool more = true; };

std::vector<std::wstring> spoken;
std::vector<frame::Task> posts;
std::wstring previous_line;
std::map<events::Kind,std::vector<events::Handler>> listeners;
cursor::CursorEvent cursor_event;
int open_calls = 0, open_steps = 0, close_calls = 0, native_focus_calls = 0, select_calls = 0;
int slot_writes = 0;
bool owner = true;
bool reject_placement = false;
int marker_bindings = 0;

void begin(void* self, void*, int32_t count, void*, void*, void*, bool, const void*) {
    ++open_calls;
    static_cast<Node*>(self)->count = count;
}
void close(void*, const void*) { ++close_calls; }
bool opening_step(void* self, const void*) {
    ++open_steps;
    auto* opening = static_cast<Opening*>(self);
    if (!opening->more) opening->manager->open = true;
    return opening->more;
}
void focus(void*, bool, const void*) { ++native_focus_calls; }
int member_id(void* self, const void*) { return static_cast<Node*>(self)->id; }
int slot_id(void* self, int32_t, int32_t index, const void*) { return static_cast<Node*>(self)->slots.at(index); }
void set_slot(void* self, int32_t count, int32_t index, int32_t id, const void*) {
    ++slot_writes;
    if (reject_placement || count < 1 || count > 3 || index < 0 || index >= count * 4) return;
    auto& screen = *static_cast<Node*>(self);
    screen.slots.at(index) = id;
    const int party = (index % (count * 2)) / 2;
    const int position = (index / (count * 2)) * 2 + index % 2;
    screen.assignments.at(party)->items->characters.at(position) = id;
}
using SetSlot = void (*)(void*, int32_t, int32_t, int32_t, const void*);
SetSlot place = &set_slot;
void set_cursor(void*, void*, void*, void*, const void*) { ++marker_bindings; }
using SetCursor = void (*)(void*, void*, void*, void*, const void*);
SetCursor bind_cursor = &set_cursor;

void selection(void* self, int32_t index, const void*) {
    ++select_calls;
    auto& view = *static_cast<Node*>(self);
    if (view.state == 2 || view.state == 3) {
        view.member_cursor->index = index;
        const auto* member = static_cast<Node*>(view.members.at(index));
        // Native selection keeps the roster index and hides the details for
        // members whose sprites have moved to a slot.
        const bool assigned = std::find(view.slots.begin(), view.slots.end(), member->id) != view.slots.end();
        view.detail = assigned ? L"" : member->name;
    } else {
        view.slot_cursor->index = index;
    }
}
void frame_done() {
    auto tasks = std::exchange(posts, {});
    for (auto& task : tasks) task();
}
}

namespace ref {
Class::Class(const char* n,const char* c,uint8_t g,const char* a):ns(n),name(c),games(g),assembly(a){}
Field::Field(Class& c,const char* n,const char* a):cls(c),name(n),alt(a){}
Method::Method(Class& c,const char* n,int a):cls(c),name(n),argc(a){}
int32_t Field::get() {
    if (std::string_view(name) == "selectingCharacterId") return offsetof(fixture::Node, selected_id);
    return off_;
}
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() {
    if (std::string_view(name) == "get_Id") return reinterpret_cast<void*>(&fixture::member_id);
    return reinterpret_cast<void*>(&fixture::slot_id);
}
void call_failed_note(const char*) { std::abort(); }
}
namespace hooks {
bool attach_raw(ref::Method& method, void* detour, void** original) {
    const std::string_view name = method.name;
    if (name == "Open") *original = reinterpret_cast<void*>(&fixture::begin);
    else if (name == "MoveNext") *original = reinterpret_cast<void*>(&fixture::opening_step);
    else if (name == "Close") *original = reinterpret_cast<void*>(&fixture::close);
    else if (name == "SetFocus") *original = reinterpret_cast<void*>(&fixture::focus);
    else if (name == "SelectContent") *original = reinterpret_cast<void*>(&fixture::selection);
    else if (name == "SetSlot") {
        fixture::place = reinterpret_cast<fixture::SetSlot>(detour);
        *original = reinterpret_cast<void*>(&fixture::set_slot);
    }
    else if (name == "SetCursor") {
        fixture::bind_cursor = reinterpret_cast<fixture::SetCursor>(detour);
        *original = reinterpret_cast<void*>(&fixture::set_cursor);
    }
    else return false;
    return true;
}
void note_fault(const char*) { std::abort(); }
}
namespace displayed {
void* field(void* object, const char* name) {
    if (!object) return nullptr;
    if (std::string_view(name) == "view") return object;
    if (std::string_view(name) == "currentMemberContents") return &static_cast<fixture::Node*>(object)->cards;
    return nullptr;
}
std::wstring text_field(void* view, const char* name) {
    if (!view) return {};
    const auto* screen = static_cast<fixture::Node*>(view);
    if (std::string_view(name) == "titleText") return screen->heading;
    return std::string_view(name) == "currentCharacterNameText" ? screen->detail : L"";
}
std::wstring pair(void*, const char*, const char*) { return {}; }
std::wstring vitals(void*) { return L"HP 10/10"; }
bool container_visible(void* view) { return view && static_cast<fixture::Node*>(view)->visible; }
}
namespace unity {
bool alive(void* view) { return view != nullptr; }
int array_length(void* array) { return il2cpp::read_field<int32_t>(array,kArrayLengthOff); }
int list_count(void* list) {
    for (const auto& party : fixture::assigned_lists)
        if (list == &party) return party.items->length;
    return list ? static_cast<int>(static_cast<std::vector<void*>*>(list)->size()) : 0;
}
void* list_at(void* list, int index) {
    return index >= 0 && index < list_count(list) ? static_cast<std::vector<void*>*>(list)->at(index) : nullptr;
}
}
namespace ui {
int state_tag(void* view, ref::Field&) { return static_cast<fixture::Node*>(view)->state; }
int cursor_index(void* cursor) { return static_cast<fixture::Node*>(cursor)->index; }
void* list_item(void* list,int index) { return unity::list_at(list,index); }
std::wstring menu_position(const std::wstring& value,int,int) { return value; }
}
namespace ffpr::status { std::wstring character_name(void* value) { return static_cast<fixture::Node*>(value)->name; } }
namespace core { Install::Install(const char*,int(*)(),int,uint8_t) {} }
namespace dedup {
bool text(const char*,std::wstring_view line,Scope) { return std::exchange(fixture::previous_line,std::wstring(line)) != line; }
void reset(const char*) { fixture::previous_line.clear(); }
}
namespace ffpr { void say(std::wstring_view text,bool) { fixture::spoken.emplace_back(text); } }
namespace cursor {
const CursorEvent& current() { return fixture::cursor_event; }
void add_suppressor(const char*) {}
}
namespace queries { void define(const char*,std::function<bool()>) {} }
namespace events { void on(Kind kind,Handler handler) { fixture::listeners[kind].push_back(std::move(handler)); } }
namespace frame {
bool on_main_thread() { return fixture::owner; }
void next_frame(Task task,const char*) { fixture::posts.push_back(std::move(task)); }
}
namespace modtext {
std::wstring T(std::wstring_view text) { return std::wstring(text); }
std::wstring TF(std::wstring_view format,std::initializer_list<std::wstring> args) {
    std::wstring line(format);
    int index = 0;
    for (const auto& part : args) {
        const auto token = L"{" + std::to_wstring(index++) + L"}";
        const auto start = line.find(token);
        if (start != line.npos) line.replace(start,token.size(),part);
    }
    return line;
}
}

int main() {
    using namespace ffpr::ff6;
    using namespace fixture;
    fPartyMembers.off_ = offsetof(Node,member_list);
    // The native object holds a reference to its list, like the IL2CPP layout.
    Node screen, roster_cursor, grid_cursor, selecting_cursor, unrelated, terra, locke, cyan;
    screen.member_cursor=&roster_cursor;
    screen.slot_cursor=&grid_cursor;
    screen.selecting_cursor=&selecting_cursor;
    fMembersCursor.off_=offsetof(Node,member_cursor);
    fSlotsCursor.off_=offsetof(Node,slot_cursor);
    fSelectingCursor.off_=offsetof(Node,selecting_cursor);
    fPartySlotCount.off_=offsetof(Node,count);
    fSlot1Members.off_=offsetof(Node,assignments);
    fSlot2Members.off_=offsetof(Node,assignments)+sizeof(PartyList*);
    fSlot3Members.off_=offsetof(Node,assignments)+2*sizeof(PartyList*);
    for (size_t i=0; i<assigned_lists.size(); ++i) {
        assigned_lists[i].items = &assigned_ids[i];
        screen.assignments[i] = &assigned_lists[i];
    }
    fOpenManager.off_=offsetof(Opening,manager);
    fManagedController.off_=offsetof(Manager,controller);
    fIsOpen.off_=offsetof(Manager,open);
    terra.name=L"Terra";terra.id=1;
    locke.name=L"Locke";locke.id=2;
    cyan.name=L"Cyan";cyan.id=3;
    screen.members={&terra,&locke,&cyan};
    screen.member_list=&screen.members;
    screen.cards=screen.members;
    selecting_cursor.visible=false;
    int checks=0,failures=0;
    const auto expect=[&](bool pass,const char* message) {
        ++checks;
        if (!pass) { ++failures; std::printf("FAIL %s\n",message); }
    };
    expect(install()==7,"the live menu, focus, slot write and selection marker hooks attach");

    for (const int count : {3,1,2}) {
        Manager menu{&screen};
        Opening opening{&menu};
        Manager another_menu{&unrelated};
        Opening another_opening{&another_menu, false};
        spoken.clear();screen.visible=true;screen.detail=L"Terra";screen.state=2;
        screen.heading = count == 1 ? L"Form a Party" : L"Party Formation";
        roster_cursor.visible=false;
        roster_cursor.index=0;grid_cursor.index=0;
        screen.slots.fill(0);
        for (auto& party : assigned_ids) party.characters.fill(0);
        screen.slots[1]=cyan.id;
        assigned_ids[0].characters[1]=cyan.id;
        d_PartyOpen(&screen,nullptr,count,nullptr,nullptr,nullptr,false,nullptr);
        cursor_event.cursor=&roster_cursor;
        expect(should_suppress(),"the party controller takes its own cursor from the generic reader on open");
        d_CursorFocus(&unrelated,true,nullptr);
        expect(posts.empty(),"other menus schedule no work");
        d_CursorFocus(&roster_cursor,false,nullptr);
        d_CursorFocus(&grid_cursor,true,nullptr);
        expect(posts.empty()&&spoken.empty(),"cursor styling stays quiet while the native menu opens");
        frame_done();
        expect(d_OpenStep(&opening,nullptr)&&spoken.empty(),"the native transition can yield without announcing");
        expect(!d_OpenStep(&another_opening,nullptr)&&spoken.empty(),"another menu cannot claim the opening read");
        opening.more=false;
        expect(!d_OpenStep(&opening,nullptr)&&spoken==std::vector<std::wstring>{
            screen.heading+L". Terra, HP 10/10, not assigned"},
            "the completed opening reads the displayed header and selection with no arrow press");
        roster_cursor.visible=true;
        d_PartySelectContent(&screen,1,nullptr);
        expect(spoken.back()==L"Locke, HP 10/10, not assigned","horizontal character movement still speaks the displayed entry");

        d_CursorFocus(&roster_cursor,false,nullptr);
        d_CursorFocus(&grid_cursor,false,nullptr);
        screen.state=5;
        frame_done();
        expect(spoken.back()==L"Party 1, Position 1: Empty","vertical movement announces only the real empty slot");
        d_PartySelectContent(&screen,1,nullptr);
        expect(spoken.back()==L"Party 1, Position 2: Cyan","horizontal slot movement still speaks the occupant");
        d_PartySelectContent(&screen,count*2+1,nullptr);
        expect(spoken.back()==L"Party 1, Position 4: Empty","the lower slot row uses the native grid width in each menu");

        screen.detail=L"Terra";
        d_CursorFocus(&roster_cursor,false,nullptr);
        d_CursorFocus(&grid_cursor,true,nullptr);
        screen.state=3;
        frame_done();
        expect(spoken.back()==L"Locke","return to the roster speaks only the focused card when the old details are stale");
        const auto lines=spoken.size();
        d_CursorFocus(&roster_cursor,false,nullptr);
        frame_done();
        expect(spoken.size()==lines,"focus styling in the same section produces no repeat");
        d_CursorFocus(&grid_cursor,false,nullptr);
        screen.state=9;
        d_PartyClose(&menu,nullptr);
        frame_done();
        expect(spoken.size()==lines&&!should_suppress(),"close invalidates pending speech and cursor ownership");
    }
    expect(open_calls==3&&open_steps==9&&close_calls==3&&select_calls==9&&native_focus_calls==27,
           "each original native callback is preserved");

    for (const int count : {1, 2, 3}) {
        Manager menu{&screen};
        Opening opening{&menu,false};
        spoken.clear();
        screen.slots.fill(0);
        for (auto& party : assigned_ids) party.characters.fill(0);
        screen.state=FirstMemberSelect;
        screen.detail=L"Terra";
        roster_cursor.index=0;
        grid_cursor.index=count*4-1;
        d_PartyOpen(&screen,nullptr,count,nullptr,nullptr,nullptr,false,nullptr);
        d_OpenStep(&opening,nullptr);
        screen.state=FirstSlotSelect;
        const auto before=spoken.size();
        const auto placement=L"Party "+std::to_wstring(count)+L", Position 4: Terra";
        place(&screen,count,grid_cursor.index,terra.id,nullptr);
        d_CursorFocus(&roster_cursor,true,nullptr);
        screen.state=MemberSelect;
        frame_done();
        expect(spoken.size()==before+1&&spoken.back()==placement,
               "confirm speaks the successful placement even when focus returns to the roster");
        d_PartySelectContent(&screen,1,nullptr);
        const auto after_movement=spoken.size();
        d_PartySelectContent(&screen,0,nullptr);
        expect(spoken.size()==after_movement+1&&spoken.back()==L"Terra, Party "+std::to_wstring(count),
               "an assigned character's top-row stop speaks the character and party when details are hidden");

        screen.state=SlotIndexSelect;
        grid_cursor.index=0;
        const auto before_rejection=spoken.size();
        reject_placement=true;
        place(&screen,count,0,locke.id,nullptr);
        frame_done();
        reject_placement=false;
        expect(spoken.size()==before_rejection&&screen.slots[0]==0,"a rejected write does not confirm placement");
        place(&screen,count,count*4-1,terra.id,nullptr);
        frame_done();
        expect(spoken.size()==before_rejection,"the same occupant does not repeat the placement");
        set_slot(&screen,count,0,locke.id,nullptr);
        place(&screen,count,0,terra.id,nullptr);
        place(&screen,count,count*4-1,locke.id,nullptr);
        frame_done();
        expect(spoken.size()==before_rejection+1&&spoken.back()==L"Party 1, Position 1: Terra",
               "a native swap reads the focused destination and avoids the displaced occupant's slot");
        place(&screen,count,0,cyan.id,nullptr);
        d_PartyClose(&menu,nullptr);
        frame_done();
        expect(spoken.size()==before_rejection+1,"closing the arrangement cancels a pending placement read");
    }
    expect(slot_writes==21,"all placement attempts call the original slot setter");

    for (const int count : {1, 2, 3}) {
        Manager menu{&screen};
        Opening opening{&menu,false};
        spoken.clear();
        screen.slots.fill(0);
        for (auto& party : assigned_ids) party.characters.fill(0);
        screen.state=FirstMemberSelect;
        screen.detail=L"Terra";
        screen.selected_id=0;
        selecting_cursor.visible=false;
        roster_cursor.index=0;
        grid_cursor.index=0;
        d_PartyOpen(&screen,nullptr,count,nullptr,nullptr,nullptr,false,nullptr);
        d_OpenStep(&opening,nullptr);
        const auto before=spoken.size();
        bind_cursor(&screen,&terra,&terra,&roster_cursor,nullptr);
        frame_done();
        expect(spoken.size()==before,"ordinary roster cursor binding does not confirm a character");

        // The touch callback binds the marker before showing it and
        // recording the chosen member. Keyboard/controller show it first.
        if (count==1) selecting_cursor.visible=true;
        if (count==3) d_CursorFocus(&grid_cursor,false,nullptr);
        bind_cursor(&screen,&terra,&terra,&selecting_cursor,nullptr);
        if (count!=1) selecting_cursor.visible=true;
        screen.selected_id=terra.id;
        screen.state=SlotSelect;
        d_CursorFocus(&grid_cursor,false,nullptr);
        frame_done();
        expect(spoken.size()==before+1&&spoken.back()==L"selected. Party 1, Position 1: Empty",
               "confirm speaks selected and the destination still reads when focus moves");

        const auto before_grid_confirm=spoken.size();
        bind_cursor(&screen,&terra,&terra,&selecting_cursor,nullptr);
        screen.state=SlotSelecting;
        frame_done();
        expect(spoken.size()==before_grid_confirm+1&&spoken.back()==L"selected",
               "confirm speaks selected when focus stays in the same section");

        screen.state=MemberSelect;
        d_PartySelectContent(&screen,1,nullptr);
        expect(spoken.back()==L"Locke, HP 10/10, not assigned","another roster entry does not inherit selected");
        d_PartySelectContent(&screen,0,nullptr);
        expect(spoken.back()==L"Terra, HP 10/10, not assigned, selected",
               "browsing the chosen roster entry appends selected after its details");

        set_slot(&screen,count,0,terra.id,nullptr);
        d_PartySelectContent(&screen,0,nullptr);
        expect(spoken.back()==L"Terra, Party 1, selected",
               "the selected occupied entry can be read without a detail pane");
        selecting_cursor.visible=false;
        d_PartySelectContent(&screen,0,nullptr);
        expect(spoken.back()==L"Terra, Party 1","a hidden marker clears selected even if the native ID remains");

        const auto before_cancel=spoken.size();
        bind_cursor(&screen,&terra,&terra,&selecting_cursor,nullptr);
        frame_done();
        expect(spoken.size()==before_cancel,"a marker that remains hidden confirms nothing");
        selecting_cursor.visible=true;
        bind_cursor(&screen,&terra,&terra,&selecting_cursor,nullptr);
        d_PartyClose(&menu,nullptr);
        frame_done();
        expect(spoken.size()==before_cancel,"closing the menu cancels a pending member confirmation");
    }
    expect(marker_bindings==15,"all cursor bindings preserve the game call");
    std::printf("FFVI party arrangement: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
