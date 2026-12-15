// check-sources: text.cpp
// Exercise native entry, cursor handoffs and horizontal selections without launching FFVI.
#include "../src/games/ff6/party_setting.cpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <utility>

namespace fixture {
struct Node {
    bool visible = true;
    int state = 0, index = 0, count = 0, id = 0;
    Node* member_cursor = nullptr;
    Node* slot_cursor = nullptr;
    Node* selecting_cursor = nullptr;
    void* member_list = nullptr;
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
bool owner = true;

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
void selection(void* self, int32_t index, const void*) {
    ++select_calls;
    auto& view = *static_cast<Node*>(self);
    if (view.state == 2 || view.state == 3) {
        view.member_cursor->index = index;
        view.detail = static_cast<Node*>(view.members.at(index))->name;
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
int32_t Field::get() { return off_; }
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() {
    if (std::string_view(name) == "get_Id") return reinterpret_cast<void*>(&fixture::member_id);
    return reinterpret_cast<void*>(&fixture::slot_id);
}
void call_failed_note(const char*) { std::abort(); }
}
namespace hooks {
bool attach_raw(ref::Method& method, void*, void** original) {
    const std::string_view name = method.name;
    if (name == "Open") *original = reinterpret_cast<void*>(&fixture::begin);
    else if (name == "MoveNext") *original = reinterpret_cast<void*>(&fixture::opening_step);
    else if (name == "Close") *original = reinterpret_cast<void*>(&fixture::close);
    else if (name == "SetFocus") *original = reinterpret_cast<void*>(&fixture::focus);
    else if (name == "SelectContent") *original = reinterpret_cast<void*>(&fixture::selection);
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
int list_count(void* list) { return list ? static_cast<int>(static_cast<std::vector<void*>*>(list)->size()) : 0; }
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
    Node screen, roster_cursor, grid_cursor, selecting_cursor, unrelated, terra, locke;
    screen.member_cursor=&roster_cursor;
    screen.slot_cursor=&grid_cursor;
    screen.selecting_cursor=&selecting_cursor;
    fMembersCursor.off_=offsetof(Node,member_cursor);
    fSlotsCursor.off_=offsetof(Node,slot_cursor);
    fSelectingCursor.off_=offsetof(Node,selecting_cursor);
    fPartySlotCount.off_=offsetof(Node,count);
    fOpenManager.off_=offsetof(Opening,manager);
    fManagedController.off_=offsetof(Manager,controller);
    fIsOpen.off_=offsetof(Manager,open);
    terra.name=L"Terra";terra.id=1;
    locke.name=L"Locke";locke.id=2;
    screen.members={&terra,&locke};
    screen.member_list=&screen.members;
    screen.cards=screen.members;
    int checks=0,failures=0;
    const auto expect=[&](bool pass,const char* message) {
        ++checks;
        if (!pass) { ++failures; std::printf("FAIL %s\n",message); }
    };
    expect(install()==5,"the live select, open, ready, close and cursor hooks attach");

    for (const int count : {3,1,2}) {
        Manager menu{&screen};
        Opening opening{&menu};
        Manager another_menu{&unrelated};
        Opening another_opening{&another_menu, false};
        spoken.clear();screen.visible=true;screen.detail=L"Terra";screen.state=2;
        screen.heading = count == 1 ? L"Form a Party" : L"Party Formation";
        roster_cursor.visible=false;
        roster_cursor.index=0;grid_cursor.index=0;screen.slots[0]=0;screen.slots[1]=2;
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
        expect(spoken.back()==L"Party 1, Position 2: Locke","horizontal slot movement still speaks the occupant");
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
    std::printf("FFVI party arrangement: %d checks, %d failures.\n",checks,failures);
    return failures?1:0;
}
