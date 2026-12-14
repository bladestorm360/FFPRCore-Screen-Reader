// Native name-popup edit detours with fake engine owners; no game or OS input.
#include "../src/core/ui/name_input.cpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

namespace fixture {
struct Node {
    const char* type = "InputField";
    Node* input = nullptr;
    std::wstring text, placeholder;
    int anchor = 0, focus = 0, key = 0;
    bool active = true;
};
std::vector<std::wstring> speech;std::map<events::Kind,std::vector<std::function<void()>>> listeners;
int original=0,reads=0;bool speech_on=true;
void open(void* p,const void*) {
    ++original;
    const auto& popup = *static_cast<Node*>(p);
    popup.input->text = popup.text;
    popup.input->anchor = popup.input->focus = static_cast<int>(popup.input->text.size());
}
void open_rename(void* p,void*,const void* method) { open(p,method); }
void deselect(void*,void*,const void*){++original;}
int keycode(void* p,const void*){return static_cast<Node*>(p)->key;}
int key(void* p,void* event,const void*) {
    ++original;auto& n=*static_cast<Node*>(p);const int code=static_cast<Node*>(event)->key;
    if(code==276&&n.focus>0)n.anchor=--n.focus;
    if(code==275&&n.focus<static_cast<int>(n.text.size()))n.anchor=++n.focus;
    if(code==273||code==278)n.anchor=n.focus=0;
    if(code==274||code==279)n.anchor=n.focus=static_cast<int>(n.text.size());
    if (code == 8 || code == 127) {
        if (n.anchor != n.focus) {
            const int first = (std::min)(n.anchor,n.focus);
            const int last = (std::max)(n.anchor,n.focus);
            n.text.erase(first,last-first);
            n.anchor=n.focus=first;
        } else if (code==8 && n.focus>0) {
            n.text.erase(--n.focus,1);
            n.anchor=n.focus;
        } else if (code==127 && n.focus<static_cast<int>(n.text.size())) {
            n.text.erase(n.focus,1);
        }
    }
    return 17;
}
}
namespace core {Install::Install(const char* n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char* n,const char* c,uint8_t g,const char* a):ns(n),name(c),games(g),assembly(a){}
Field::Field(Class& c,const char* n,const char* a):cls(c),name(n),alt(a){}
Method::Method(Class& c,const char* n,int a):cls(c),name(n),argc(a){}
bool Class::is(void* p){++fixture::reads;return p&&std::strcmp(static_cast<fixture::Node*>(p)->type,name)==0;}
int32_t Field::get(){
    ++fixture::reads;
    if (std::strcmp(name,"inputField")==0) return offsetof(fixture::Node,input);
    if (std::strcmp(name,"m_CaretPosition")==0) return offsetof(fixture::Node,anchor);
    if (std::strcmp(name,"m_CaretSelectPosition")==0) return offsetof(fixture::Node,focus);
    return -1;
}
void* Method::ptr(){++fixture::reads;return std::strcmp(name,"get_keyCode")==0?reinterpret_cast<void*>(&fixture::keycode):nullptr;}
il2cpp::Method* Method::get(){return nullptr;}
std::wstring rd_str(void* p,Field&){++fixture::reads;return static_cast<fixture::Node*>(p)->text;}
std::wstring rd_str_bounded(void* p,Field& f,size_t maximum){auto s=rd_str(p,f);return s.size()<=maximum?s:std::wstring();}
void call_failed_note(const char*){std::abort();}
}
namespace unity {bool active_in_hierarchy(void* p){++fixture::reads;return p&&static_cast<fixture::Node*>(p)->active;} }
namespace hooks {bool attach_raw(ref::Method&,void*,void**){return false;}void note_fault(const char*){std::abort();} }
namespace events {void on(Kind kind,std::function<void()> handler){fixture::listeners[kind].push_back(std::move(handler));} }
namespace settings {bool get_bool(const char*,bool){return fixture::speech_on;} }
namespace modtext {std::wstring T(std::wstring_view value){return std::wstring(value);} }
namespace ffpr {void say(std::wstring_view value,bool){fixture::speech.emplace_back(value);} }

int main() {
    namespace names=ui::name_input;using fixture::speech;
    int failures=0;const auto expect=[&](bool ok,const char* why){if(!ok){++failures;std::printf("FAIL %s\n",why);}};
    names::o_open=&fixture::open;names::o_open_rename=&fixture::open_rename;
    names::o_key=&fixture::key;names::o_deselect=&fixture::deselect;names::install();
    fixture::Node popup,input,event,other;popup.type="InputPopup";popup.input=&input;
    for (const auto* name : {L"Warrior",L"Firion",L"Luneth",L"Cecil",L"Bartz",L"Terra",L"Cosette"}) {
        popup.text=name;
        names::d_open(&popup,nullptr);
        expect(names::opening_line(&popup,L"Enter a name.")==std::wstring(L"Enter a name. ")+name,
               "each new native opening reads its actual prefilled name after native Open");
    }
    popup.text.clear();input.placeholder=L"Edgar";names::d_open(&popup,nullptr);
    expect(names::opening_line(&popup,L"Enter a name.")==L"Enter a name." &&
           names::opening_line(&popup,L"").empty(),"an empty native edit field never announces its placeholder");
    popup.text=L"Terra";names::d_open(&popup,nullptr);
    expect(names::opening_line(&popup,L"")==L"Terra","the actual name is spoken when there is no popup description");
    const auto set = [&](std::wstring text,int caret) {input.text=std::move(text);input.anchor=input.focus=caret;};
    const auto press=[&](int key){event.key=key;return names::d_key(&input,&event,nullptr);};
    expect(press(276)==17&&speech==std::vector<std::wstring>({L"a"}),"left arrow reads the native crossed letter and preserves return value");
    press(276);press(276);expect(speech.size()==3&&speech[1]==L"r"&&speech[2]==L"r","repeated equal letter moves are not deduplicated");
    press(275);expect(speech.back()==L"r","right arrow reads the crossed letter");
    press(8);expect(speech.back()==L"r"&&input.text==L"Tera","backspace speaks only the erased letter");
    set(L"aa",2);speech.clear();press(8);press(8);press(8);
    expect(speech==std::vector<std::wstring>({L"a",L"a"}),"equal deletions each speak once; deleting empty field stays silent");
    set(L" ",1);speech.clear();press(8);expect(speech==std::vector<std::wstring>({L"space"}),"deleted space has a spoken localized name");
    set(L"Terra",2);speech.clear();press(127);press(127);
    expect(input.text==L"Tea" && speech==std::vector<std::wstring>{L"r",L"r"},
           "forward Delete speaks the removed characters even while the caret stays in place");
    press(127);press(127);
    expect(input.text==L"Te" && speech==std::vector<std::wstring>{L"r",L"r",L"a"},
           "Delete at the end stays quiet");
    for (const int key : {8,127}) {
        set(L"Edgar",3);input.anchor=1;speech.clear();press(key);
        expect(speech==std::vector<std::wstring>{L"dg"} && input.text==L"Ear",
               "both deletion keys speak just the actual selected text");
    }
    set(L"Terra",2);input.anchor=1;speech.clear();
    const int native_calls=fixture::original;
    expect(press(273)==0&&press(274)==0&&speech==std::vector<std::wstring>{L"Terra",L"Terra"}&&
           input.anchor==1&&input.focus==2&&fixture::original==native_calls,
           "Up and Down read the whole name while preserving the current selection");
    press(278);expect(input.focus==0&&input.anchor==0,"Home retains native movement to the beginning");
    press(279);expect(input.focus==5&&input.anchor==5,"End retains native movement to the end");
    other.text=L"Other";other.anchor=other.focus=5;event.key=8;speech.clear();names::d_key(&other,&event,nullptr);
    expect(speech.empty()&&other.text==L"Othe","unrelated InputField retains native editing without name echo");
    set(L"Terra",0);speech.clear();press(276);expect(speech.empty(),"native caret boundary is silent");
    fixture::speech_on=false;press(275);expect(speech.empty(),"speech setting suppresses name echo");fixture::speech_on=true;
    names::d_deselect(&input,nullptr,nullptr);press(8);expect(speech.empty()&&!names::owner.input,"native deselection retires the field identity");
    names::d_open(&popup,nullptr);for(auto& handler:fixture::listeners[events::Kind::SceneLoaded])handler();
    expect(!names::owner.input,"scene changes retire owner identity");
    for (const auto* name : {L"Firion",L"Cecil",L"Edgar",L"Sabin",L"Cosette"}) {
        speech.clear();
        popup.type="ChangeNamePopup";popup.text=name;
        names::d_open_rename(&popup, &popup.placeholder, nullptr);
        expect(names::opening_line(&popup,L"")==name,
               "the direct opening callback uses the real naming or renaming field");
        names::popup_closed(&other);
        press(276);
        expect(speech==std::vector<std::wstring>{popup.text.substr(popup.text.size()-1)},
               "direct naming handles native caret movement, even after another popup closes");
        press(127);
        expect(speech.size()==2 && speech.front()==speech.back(),
               "direct renaming announces forward deletion at the unchanged caret");
        names::popup_closed(&popup);
        expect(names::opening_line(&popup,L"").empty() && !names::owner.input,
               "native popup close retires the direct field");
    }
    expect(names::echo(L"a中b",L"a中b",{2,2},{1,1},276)==L"中","non-Latin caret navigation retains the actual letter");
    expect(names::echo(L"a\U0001F600b",L"a\U0001F600b",{1,1},{2,2},275)==L"\U0001F600",
           "arrow speech keeps a UTF-16 surrogate pair intact");
    expect(names::echo(L"abcd",L"zzd",{0,0},{0,0},127).empty(),
           "a native rewrite that cannot be attributed to one removal has no deletion echo");
    std::printf("Native name-entry edits: %d native calls, %d failures\n",fixture::original,failures);return failures?1:0;
}
