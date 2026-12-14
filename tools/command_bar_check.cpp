// check-sources: text.cpp
// Actual item/command consumers: startup preload, menu ownership and re-entry.
#include <map>
#include <cstdio>
#include <cstdlib>
#include "../src/core/system/command_bar.cpp"
#include "../src/core/menus/item_menu.cpp"
namespace fixture {
struct Node {
    void* cursor=nullptr;
    void* rows=nullptr;
    void* data=nullptr;
    void* list_owner=nullptr;
    const wchar_t* name=L"";
    int id=1,state=1,next_state=1,index=0;
    bool alive=true,active=true;
};
using List=std::vector<void*>;
bool menu=false;
bool shop_equip=false;
game::Id current_game=game::Id::FF1;
std::map<std::string,void*> owners;
std::map<std::string,long long> indices;
std::vector<std::wstring> spoken;
std::vector<frame::Step> pending;
bool item_menu_active=false;
}
namespace core { Install::Install(const char*n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}
Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}
bool Class::is(void*p){return p!=nullptr;}
int32_t Field::get(){std::string n=name;
 if(n=="selectCursor")return offsetof(fixture::Node,cursor);
 if(n=="contentList"||n=="contents"||n=="dataList")return offsetof(fixture::Node,rows);
 if(n=="<Data>k__BackingField"||n=="commandController")return offsetof(fixture::Node,data);
 if(n=="itemListController")return offsetof(fixture::Node,list_owner);
 if(n=="nextState")return offsetof(fixture::Node,next_state);
 if(n=="<EquipmentCommandIdCash>k__BackingField")return offsetof(fixture::Node,id);
 if(n=="<Id>k__BackingField")return offsetof(fixture::Node,id);
 return -1;}
std::wstring rd_str(void* p,Field& f){return p&&std::string_view(f.name)=="<Name>k__BackingField"?static_cast<fixture::Node*>(p)->name:L"";}
}
namespace hooks {bool attach_raw(ref::Method&,void*,void**){return false;}void note_fault(const char*){std::abort();}}
namespace log_ {void write(const char*,...){} }
namespace unity {
bool alive(void*p){return p&&static_cast<fixture::Node*>(p)->alive;}
bool active_in_hierarchy(void*p){return alive(p)&&static_cast<fixture::Node*>(p)->active;}
int list_count(void*p){return p?static_cast<int>(static_cast<fixture::List*>(p)->size()):0;}
void*list_at(void*p,int i){return p&&i>=0&&i<list_count(p)?(*static_cast<fixture::List*>(p))[i]:nullptr;}
void* get_component_in_parent(void*,ref::Class&){return nullptr;}
}
namespace field::cache {
void*get(ref::Class&c){return fixture::owners[c.name];}
void register_object(ref::Class&c,void*p){fixture::owners[c.name]=p;}
void clear(ref::Class&c){fixture::owners.erase(c.name);}
}
namespace game {Id current(){return fixture::current_game;}}
namespace ffpr::system {bool is_main_menu_state(){return fixture::menu;}}
namespace frame {int every_frame(Step s,const char*,int){fixture::pending.push_back(std::move(s));return 1;}}
namespace dedup {
bool index(const char*k,long long i,Scope){auto it=fixture::indices.find(k);if(it!=fixture::indices.end()&&it->second==i)return false;fixture::indices[k]=i;return true;}
void reset(const char*k){fixture::indices.erase(k);}
}
namespace ui {
int cursor_index(void*p){return p?static_cast<fixture::Node*>(p)->index:-1;}
int state_tag(void*p,ref::Field&){return p?static_cast<fixture::Node*>(p)->state:-1;}
std::wstring menu_position(const std::wstring&s,int,int){return s;}
}
namespace ffpr {void say(std::wstring_view s,bool){fixture::spoken.emplace_back(s);}}
namespace modtext {std::wstring T(std::wstring_view s){return std::wstring(s);}}
namespace actions {void define(const char*,std::function<void()>){}}
namespace menu_state {
bool is_active(const char*){return fixture::item_menu_active;}
void set_active(const char*,bool active){fixture::item_menu_active=active;}
void reset(const char*){fixture::item_menu_active=false;}
void register_reset(const char*,std::function<void()>){ }
}
namespace displayed {
int target_count(void*){return 0;}
void* cursor_row(void*,void*){return nullptr;}
std::wstring target(void*){return {};}
}
namespace ui::character_row {void announce(void*,void*,std::wstring,void*){}}
namespace ffpr::menus::detail {
bool enumerate(void* collection,std::vector<void*>& out){
    if(!collection)return false;
    out=*static_cast<fixture::List*>(collection);
    return true;
}
bool menu_manager_open(){return fixture::menu;}
bool auto_detail(){return false;}
bool blank(std::wstring_view line){return line.empty();}
std::wstring strip_icon(std::wstring_view line){return std::wstring(line);}
void clear_other_menu_states(const char*){}
}
namespace queries {
void define(const char*,std::function<bool()>){}
bool is(const char* name){return std::string_view(name)=="ShopMenuTracker.EnteredEquipmentSubmenu"&&fixture::shop_equip;}
}
int main(){using namespace fixture;namespace s=ffpr::system;int failures=0;
auto expect=[&](bool ok,const char*why){if(!ok){++failures;std::printf("FAIL %s\n",why);}};
auto read_pending=[&] {
    for(auto& step:pending)expect(!step(),"ready command read completes without further frames");
    pending.clear();
};
s::o_EquipCommandInit=[](void*,const void*){};
s::o_EquipSetCursor=[](void* owner,int32_t value,const void*){
    auto* bar=static_cast<Node*>(owner);
    static_cast<Node*>(bar->cursor)->index=value;
    bar->id=value+1;
};
for(int n=1;n<=6;++n){current_game=static_cast<game::Id>(n);Node item,equip,magic,bar,cur,row,data;List rows{&row};bar.cursor=&cur;bar.rows=&rows;row.data=&data;item.data=&bar;
owners["ItemWindowController"]=&item;owners["EquipmentWindowController"]=&equip;owners["AbilityWindowController"]=&magic;magic.state=4;equip.data=&bar;
menu=false;spoken.clear();s::schedule_item_read(&bar);s::schedule_equip_read(&bar);if(n==1)s::schedule_magic_read(&bar);
for(auto&step:pending)expect(!step(),"background preload ends its bounded reader immediately");pending.clear();
expect(spoken.empty()&&!s::is_command_bar_active(),"non-menu intro/field preload speaks no command and claims no cursor");
menu=true;s::try_read_item(&bar);expect(spoken.size()==1&&spoken.back()==L"Use","real menu still reads Use");
s::try_read_item(&bar);expect(spoken.size()==1,"existing same-index event guard retained");
cur.index=1;data.id=2;rows.push_back(&row);s::try_read_item(&bar);expect(spoken.size()==2&&spoken.back()==L"Sort","real menu move reads next command");
cur.index=0;spoken.clear();s::try_read_equip(&bar);expect(spoken.size()==1&&spoken.back()==L"Equip","real equipment command remains audible");
if(n==1){data.id=1;spoken.clear();s::try_read_magic(&bar);expect(spoken.size()==1&&spoken.back()==L"Use","FF1 magic command remains audible");}
menu=false;s::try_read_item(&bar);menu=true;cur.index=0;data.id=1;spoken.clear();s::try_read_item(&bar);expect(spoken.size()==1,"menu re-entry re-arms existing index guard");
menu=false;spoken.clear();shop_equip=true;
s::d_EquipCommandInit(&equip,nullptr);read_pending();
expect(spoken==std::vector<std::wstring>{L"Equip"}&&s::is_command_bar_active(),"shop entry speaks the initially focused Equip once and owns cursor speech");
s::d_EquipSetCursor(&bar,1,nullptr);read_pending();
expect(spoken==std::vector<std::wstring>{L"Equip",L"Optimal"},"shop command move speaks Optimal once");
s::schedule_equip_read(&item);read_pending();
expect(spoken.size()==2,"a different equipment controller cannot claim focus");
equip.state=2;
expect(!s::is_command_bar_active(),"equipment slot selection gives up command cursor ownership");
equip.state=1;bar.id=1;cur.index=0;
s::d_EquipCommandInit(&equip,nullptr);read_pending();
expect(spoken.size()==3&&spoken.back()==L"Equip","returning from slots reads the shop command focus");
shop_equip=false;
s::d_EquipCommandInit(&equip,nullptr);read_pending();
expect(spoken.size()==3&&!s::is_command_bar_active(),"closing shop leaves no command speech from a stale window");
shop_equip=true;s::d_EquipCommandInit(&equip,nullptr);read_pending();
expect(spoken.size()==4&&spoken.back()==L"Equip","reopening shop speaks fresh initial focus");
shop_equip=false;indices.clear();std::printf("FF%d preload, main menu and shop command focus checked\n",n);}

current_game=game::Id::FF6;
namespace items=ffpr::menus;
Node window,bar,command_cursor,use,sort,key_items,list,list_cursor,first,second;
List commands{&use,&sort,&key_items};
List rows{&first,&second};
bar.rows=&commands;bar.cursor=&command_cursor;window.data=&bar;window.list_owner=&list;
use.data=&use;sort.data=&sort;key_items.data=&key_items;sort.id=2;key_items.id=3;
list.rows=&rows;list.cursor=&list_cursor;first.name=L"Ether";second.name=L"Potion";
owners.clear();owners["ItemWindowController"]=&window;menu=true;spoken.clear();
s::o_ItemCommandSelectInit=[](void*,const void*){};
s::o_ItemSetCursor=[](void*,const void*){};
s::d_ItemCommandSelectInit(&window,nullptr);read_pending();
expect(spoken==std::vector<std::wstring>{L"Use"},"Item command entry reads Use once");
command_cursor.index=1;s::d_ItemSetCursor(&bar,nullptr);read_pending();
expect(spoken.size()==2&&spoken.back()==L"Sort","browsing Item commands speaks Sort");
command_cursor.index=0;s::d_ItemSetCursor(&bar,nullptr);
window.next_state=2;read_pending();
expect(spoken.size()==2,"the pending Use transition drops a reset of the outgoing command cursor");
window.state=2;window.next_state=1;
window.state=1;s::d_ItemCommandSelectInit(&window,nullptr);read_pending();
expect(spoken.size()==3&&spoken.back()==L"Use","cancel returns to Use and speaks it again");
command_cursor.index=2;s::d_ItemSetCursor(&bar,nullptr);read_pending();
expect(spoken.size()==4&&spoken.back()==L"Key Items","browsing Item commands speaks Key Items");

items::o_ItemListSelectContent=[](void*,void*,int32_t,void*,int32_t,const void*){};
items::o_ItemWindowSetActive=[](void*,bool,const void*){};
auto select_initial=[](void* self,const void* mi){
    auto& ctl=*static_cast<Node*>(self);
    items::d_ItemListSelectContent(self,ctl.rows,0,ctl.cursor,0,mi);
};
auto idle_init=[](void*,const void*){};
items::o_UseSelectInit=select_initial;
items::o_ImportantSelectInit=idle_init;
items::o_OrganizeSelectInit=idle_init;
window.state=window.next_state=2;spoken.clear();
items::d_UseSelectInit(&list,nullptr);read_pending();
expect(spoken==std::vector<std::wstring>{L"Ether"},"synchronous entry callback and fallback speak the first row once");
items::o_UseSelectInit=idle_init;
items::d_UseSelectInit(&list,nullptr);
items::d_ItemListSelectContent(&list,&rows,0,&list_cursor,0,nullptr);read_pending();
expect(spoken==std::vector<std::wstring>{L"Ether",L"Ether"},"fresh Use entry and native callback before the fallback");
window.state=window.next_state=3;
items::d_ImportantSelectInit(&list,nullptr);read_pending();
items::d_ItemListSelectContent(&list,&rows,0,&list_cursor,0,nullptr);
expect(spoken==std::vector<std::wstring>{L"Ether",L"Ether",L"Ether"},"Key Items fallback and later entry callback speak once");
items::d_ItemListSelectContent(&list,&rows,1,&list_cursor,0,nullptr);
items::d_ItemListSelectContent(&list,&rows,0,&list_cursor,0,nullptr);
expect(spoken.size()==5&&spoken[3]==L"Potion"&&spoken[4]==L"Ether","browsing away and back speaks both rows");
window.state=window.next_state=4;
items::d_OrganizeSelectInit(&list,nullptr);read_pending();
expect(spoken.size()==6&&spoken.back()==L"Ether","Sort keeps a fallback when native initial focus is silent");
items::d_OrganizeSelectInit(&list,nullptr);window.next_state=1;read_pending();
expect(spoken.size()==6,"backing out cancels an unspoken list read before the visible state changes");
window.state=window.next_state=4;
items::d_OrganizeSelectInit(&list,nullptr);items::d_ItemWindowSetActive(&window,false,nullptr);read_pending();
expect(spoken.size()==6,"closing the Item window retires pending list speech");
std::printf("Command contexts: %d failures\n",failures);return failures?1:0;}
