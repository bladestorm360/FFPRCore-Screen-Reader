// check-sources: text.cpp displayed_values.cpp ui/navigation_buffer.cpp
// Real menu, party, warning and chest readers with fake native graphics/owners.
#include <map>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include "../src/core/frame.cpp"
#include "../src/core/background.cpp"
#include "../src/core/ui/review_buffer.cpp"
#define s_install equip_registration
#define install equip_install
#include "../src/core/menus/equip_menu.cpp"
#undef install
#undef s_install
#define s_install extra_registration
#define install extra_install
#include "../src/core/menus/item_equipment.cpp"
#undef install
#undef s_install
#include "../src/core/battle/battle_party.cpp"
#include "../src/core/field/condition_feedback.cpp"
#include "../src/core/field/navigable_entity.cpp"
#define kShopController tracked_shop_class
#define kShopInfoController tracked_shop_info_class
#define STATE_SELECT_COMMAND tracked_command_state
#define STATE_SELECT_PRODUCT tracked_product_state
#define STATE_SELECT_SELL_ITEM tracked_sell_state
#define install tracker_install
#define s_install tracker_registration
#include "../src/core/shop/shop_tracker.cpp"
#undef kShopController
#undef kShopInfoController
#undef STATE_SELECT_COMMAND
#undef STATE_SELECT_PRODUCT
#undef STATE_SELECT_SELL_ITEM
#undef install
#undef s_install
#define install shop_install
#define s_install shop_registration
#include "../src/core/shop/shop_patches.cpp"
#undef install
#undef s_install

namespace fixture {
struct Node {int effect=0;bool has=true;void* animation=nullptr;void* list=nullptr;void* view=nullptr;void* description=nullptr;Node* parent=nullptr;bool alive=true,active=true,enabled=true;int state=0,id=0;std::wstring name;std::map<std::string,void*> fields;std::map<std::string,std::wstring> text;unity::Vec3 pos{};};
using List=std::vector<void*>;
std::map<std::string,void*> owners;std::map<std::string,actions::Fn> actions;std::map<std::string,bool> states, bools;std::map<std::string,std::function<void()>> resets;
std::map<int,Node*> shop_content;
std::vector<std::wstring> spoken;int delta=0,native_calls=0,wrong_thread=0;bool battle=false;
DWORD thread=GetCurrentThreadId();game::Id game=game::Id::FF2;
void native(){if(GetCurrentThreadId()!=thread)++wrong_thread;}
void tick(){frame::run_tick();DWORD end=GetTickCount()+5000;while(ui::review::g_build_pending && GetTickCount()<end){std::this_thread::yield();frame::run_tick();}}
bool contains(std::wstring_view s){for(const auto&x:spoken)if(x.find(s)!=x.npos)return true;return false;}
std::function<void(bool)> on_parameter;std::function<void(int)> on_equipment_page;
std::map<std::string,void*> idle_hooks;
int idle_calls=0;Node iterator_result;
void* native_idle(void*,const void*){native();++idle_calls;return &iterator_result;}
void* page_idle(const char* owner,void* self){
 auto found=idle_hooks.find(owner);
 return found==idle_hooks.end()?native_idle(self,nullptr):reinterpret_cast<void*(*)(void*,const void*)>(found->second)(self,nullptr);
}
int shop_type(void*p,const void*){native();return static_cast<Node*>(p)->state;}
void phase(void*,const void*){++native_calls;}
void parameter_flag(void*,bool p,const void*){++native_calls;if(on_parameter)on_parameter(p);}
void equipment_page(void*,int p,const void*){++native_calls;if(on_equipment_page)on_equipment_page(p);}
void active(void*,bool,const void*){++native_calls;}
void description(void*,void*,bool,const void*){++native_calls;}
void difference(void*,void*,void*,int,const void*){++native_calls;}
void slot(void*,void*,const void*){++native_calls;}
std::function<void()> on_select;
void select(void*,void*,int,const void*){++native_calls;if(on_select)on_select();}
void update(void*,void*,bool,const void*){++native_calls;}
void attribute(void*,int32_t,const void*){++native_calls;}
void focus(void*,void*,bool,const void*){++native_calls;}
bool damage(void*,void*,void*,int,int,const void*){++native_calls;return true;}
}
namespace core {Install::Install(const char*n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){} Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}
bool Class::is(void*p){fixture::native();return p!=nullptr;}void*Method::ptr(){fixture::native();return std::string(name)=="get_TypeId"?reinterpret_cast<void*>(&fixture::shop_type):nullptr;}il2cpp::Method*Method::get(){return nullptr;}
int32_t Field::get(){fixture::native();std::string n=name;if(n=="<IsActive>k__BackingField")return offsetof(fixture::Node,enabled);if(n=="<ContentId>k__BackingField"||n=="<ItemType>k__BackingField")return offsetof(fixture::Node,id);if(n=="iconTextView"||n=="targetData")return offsetof(fixture::Node,animation);if(n=="shopListItemContentView")return offsetof(fixture::Node,view);if(n=="nameText"||n=="priceText")return offsetof(fixture::Node,description);if(n=="attributeType")return offsetof(fixture::Node,id);if(n=="contentList"||n=="contentDataList"||n=="targetSelectContentList")return offsetof(fixture::Node,list);if(n=="view")return offsetof(fixture::Node,view);if(n=="descriptionText")return offsetof(fixture::Node,description);if(n=="currentEffect")return offsetof(fixture::Node,effect);if(n=="animationController")return offsetof(fixture::Node,animation);return -1;}
std::wstring rd_str(void*p,Field&){fixture::native();return p?static_cast<fixture::Node*>(p)->name:L"";}void call_failed_note(const char*){std::abort();}
}
namespace hooks {bool attach_raw(ref::Method&m,void* detour,void** original){
 if(std::string(m.name)!="StartIdle")return false;
 fixture::idle_hooks[m.cls.name]=detour;*original=reinterpret_cast<void*>(&fixture::native_idle);return true;
}void note_fault(const char*){std::abort();}}
namespace actions {void define(const char*n,Fn f){fixture::actions[n]=std::move(f);}bool run(const char*n){auto i=fixture::actions.find(n);if(i==fixture::actions.end())return false;i->second();return true;}bool defined(const char*n){return fixture::actions.count(n)!=0;}}
namespace ffpr::system {bool is_main_menu_state(){return true;}}
namespace queries {std::wstring text(const char*){return {};}void define(const char*,std::function<bool()>){}void define_text(const char*,std::function<std::wstring()>){}bool is(const char*n){return std::string(n)=="GameStatePatches.IsFieldPlayerState";} }
namespace events {void on(Kind,Handler){} }
namespace settings {bool get_bool(const char*k,bool d){auto i=fixture::bools.find(k);return i==fixture::bools.end()?d:i->second;}int get_int(const char*k,int d){return std::string(k)=="StatDeltaMode"?fixture::delta:d;} }
namespace game {Id current(){return fixture::game;}const Flags&flags(){static Flags f;return f;} }
namespace modtext {std::wstring T(std::wstring_view s){return std::wstring(s);}std::wstring TF(std::wstring_view s,std::initializer_list<std::wstring>a){return text::format(s,a);}const std::wstring&lang(){static std::wstring s=L"en";return s;}LocaleScope::LocaleScope(std::wstring){}LocaleScope::~LocaleScope(){} }
namespace ffpr {void say(std::wstring_view s,bool){fixture::spoken.emplace_back(s);}void say_parts(std::vector<std::wstring>p,bool){fixture::spoken.emplace_back(text::join(p,L". "));}void say_sequence(std::vector<std::wstring>p,bool){say_parts(std::move(p),true);} }
namespace ui {std::wstring menu_position(const std::wstring&s,int,int){return s;}int cursor_index(void*p){return static_cast<fixture::Node*>(p)->id;}int state_tag(void*p,ref::Field&){return p?static_cast<fixture::Node*>(p)->state:0;} }
namespace unity {bool alive(void*p){fixture::native();return p&&static_cast<fixture::Node*>(p)->alive;}bool active_in_hierarchy(void*p){return alive(p)&&static_cast<fixture::Node*>(p)->active&&(!static_cast<fixture::Node*>(p)->parent||active_in_hierarchy(static_cast<fixture::Node*>(p)->parent));}void*transform(void*p){fixture::native();return p;}void*get_component_in_parent(void*p,ref::Class&){fixture::native();return p?static_cast<fixture::Node*>(p)->parent:nullptr;}Vec3 local_position(void* p){fixture::native();return p?static_cast<fixture::Node*>(p)->pos:Vec3{};}Vec3 position(void*){fixture::native();return {};}std::wstring ui_text(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}std::wstring name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}int list_count(void*p){fixture::native();return p?static_cast<int>(static_cast<fixture::List*>(p)->size()):0;}void*list_at(void*p,int i){fixture::native();return p&&i>=0&&i<list_count(p)?(*static_cast<fixture::List*>(p))[i]:nullptr;} }
namespace ffpr::battle::party_status {std::vector<std::wstring> current_lines(void*,void*){return {};}}
namespace displayed {
std::wstring condition_appearance(void*){return {};}
std::vector<std::wstring> charge_lines(void*){return {};}
bool container_visible(void*p){return unity::active_in_hierarchy(p);}bool visible(void*p){return container_visible(p)&&static_cast<fixture::Node*>(p)->enabled;}bool world_visible(void*p){return visible(p);}void*image_sprite(void*p){return visible(p)?p:nullptr;}
void*field(void*p,const char*n){fixture::native();if(!p)return nullptr;auto&o=*static_cast<fixture::Node*>(p);if(std::string(n)=="view")return o.view;if(std::string(n)=="contentList")return o.list;auto i=o.fields.find(n);return i==o.fields.end()?nullptr:i->second;}
std::wstring text(void*p){return visible(p)?static_cast<fixture::Node*>(p)->name:L"";}std::wstring text_field(void*p,const char*n){fixture::native();if(!container_visible(p))return {};auto&node=*static_cast<fixture::Node*>(p);auto f=node.fields.find(n);if(f!=node.fields.end())return text(f->second);auto i=node.text.find(n);return i==node.text.end()?L"":i->second;}
std::optional<bool> equipment_ability_enabled(void*p){return visible(p)?std::optional<bool>(static_cast<fixture::Node*>(p)->has):std::nullopt;}
std::wstring focused_row_text(void* component) { return text(component); }
std::vector<std::wstring>texts(void*){return {};}std::wstring comparison_arrow(void*){return {};}std::wstring character(void*p){return text_field(p,"nameText")+L", HP "+text_field(p,"currentHpText")+L"/"+text_field(p,"maxHpText")+L", MP "+text_field(p,"currentMpText");}std::wstring conditions(void*){return {};}
}
namespace field::cache {void*get(ref::Class&c){auto i=fixture::owners.find(c.name);return i==fixture::owners.end()?nullptr:i->second;}void register_object(ref::Class&c,void*p){fixture::owners[c.name]=p;}void clear(ref::Class&c){fixture::owners.erase(c.name);} }
namespace field {bool live_entity(void*p){return p!=nullptr;}bool treasure_opened(void*){return false;}bool entity_is_present(void*){return true;}std::wstring get_message(const std::wstring&s,bool){return s;} }
namespace fixture {bool carrying_hovercraft=false;}
namespace ffpr::fieldnav::vehicle_landing {std::optional<bool> hovercraft_carried(){return fixture::carrying_hovercraft;}}
namespace unity {void* parent(void* p){return p?static_cast<fixture::Node*>(p)->parent:nullptr;}}
namespace field::r {ref::Class kFieldMapObjectDefault{"Last.Entity.Field","FieldMapObjectDefault"};ref::Method mMapObjectGetCanAction{kFieldMapObjectDefault,"get_CanAction",0};}
// The actual Entity lifetime implementation now reads native action assignment.
// These owner fakes keep that lookup explicit even though this fixture has no NPC.
namespace field::r {
ref::Field fEntityProperty{kFieldMapObjectDefault,"<Property>k__BackingField"};
ref::Field fEventActionId{kFieldMapObjectDefault,"<ActionId>k__BackingField"};
ref::Field fEventScriptId{kFieldMapObjectDefault,"<ScriptId>k__BackingField"};
ref::Field fTalkMessageKey{kFieldMapObjectDefault,"<MessageKey>k__BackingField"};
ref::Field fTalkChangeCharacterStatusId{kFieldMapObjectDefault,"<ChangeCharacterStatusId>k__BackingField"};
ref::Field fTalkCloseMessageKey{kFieldMapObjectDefault,"<CloseMessageKey>k__BackingField"};
}
namespace field {bool call_virtual_bool(ref::Method&,void* p){fixture::native();return p&&static_cast<fixture::Node*>(p)->enabled;}}
namespace il2cpp {Class*object_class(void*){return nullptr;} }
namespace ffpr::menus::detail {bool auto_detail(){return ui::prefs::auto_detail_enabled();}bool blank(std::wstring_view s){return s.empty();}std::wstring strip_icon(std::wstring_view s){return std::wstring(s);}void clear_other_menu_states(const char*){}bool shop_menu_active(){return false;}void shop_clear_for_equipment_submenu(){}void shop_set_menu_active(){} }
namespace ffpr::battle {bool in_battle(){return fixture::battle;}int character_id(void*p){return p?static_cast<fixture::Node*>(p)->id:-1;}void*player_owned_character(void*p){return displayed::field(p,"owned");}void*current_actor(){return nullptr;}std::wstring character_name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}std::wstring unit_name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";} }
namespace ffpr::battle {
// This fixture supplies rendered rows only. The submenu replay owns live parameters.
void* unit_parameter(void*) { return nullptr; }
int param_current_hp(void*) { return 0; }
int param_current_mp(void*) { return 0; }
int param_confirmed_or_base(void*, Stat) { return 0; }
}
namespace menu_state {void reset_all(){}void set_active(const char*n,bool b){fixture::states[n]=b;}bool is_active(const char*n){return fixture::states[n];}void reset(const char*n){fixture::states[n]=false;auto i=fixture::resets.find(n);if(i!=fixture::resets.end())i->second();}void register_reset(const char*n,std::function<void()>f){fixture::resets[n]=std::move(f);} }
namespace dedup {bool index(const char*,long long,Scope){return true;}void reset(const char*){} }
namespace ffpr::shop {bool live(void*p,ref::Class&){return unity::alive(p);}void*master_get_data(ref::Class& k,int id){fixture::native();auto it=fixture::shop_content.find(id);return std::string(k.name)=="Content"&&it!=fixture::shop_content.end()?it->second:nullptr;}std::wstring strip_icon_markup(std::wstring_view s){return std::wstring(s);}void magic_reset_state(){} }
namespace field {
void* map_handle() { return nullptr; }
VehicleState current_vehicle() { return {}; }
int test_map_id=0;
int current_map_id() { return test_map_id; }
}
namespace field::baked {const Submap*submap_by_map_id(int){return nullptr;}}
namespace field::baked_nav {bool cell_at(void*,unity::Vec3,field::baked_route::Cell&){return false;}}
namespace input {void add_binding(Key,Mod,Context,const char*,const char*){} }
namespace log_ {void write(const char*,...){} }
namespace sound {void initialize(){} }
namespace speech {void request_load(){} }
int main(){background::prepare();using namespace fixture;using namespace ffpr::menus;int failures=0;auto expect=[&](bool b,const char*s){if(!b){++failures;std::printf("FAIL %s\n",s);}};
 {
    fixture::game=game::Id::FF4;
    Node hovercraft,enterprise;
    hovercraft.parent=&enterprise;
    hovercraft.pos={0,0,0};enterprise.pos={128,256,0};
    field::Entity vehicle;vehicle.kind=field::Kind::Vehicle;vehicle.transportation_id=2;vehicle.transport_id=7;
    vehicle.name=L"Hovercraft";vehicle.game=&hovercraft;
    fixture::carrying_hovercraft=true;
    expect(vehicle.position().x==128&&vehicle.format_description({},true).find(L"Carried by the Enterprise")!=std::wstring::npos,
           "carried hovercraft tracks its carrier, without publishing a boarding route or a stale origin");
    enterprise.pos.x=192;
    expect(vehicle.position().x==192,"hovercraft follows movement of the same live carrier");
    fixture::carrying_hovercraft=false;hovercraft.parent=nullptr;hovercraft.pos={176,240,0};
    expect(vehicle.position().x==176&&vehicle.format_description({},true).find(L"Carried by the Enterprise")==std::wstring::npos,
           "released hovercraft uses its new parked position immediately");
 }
 equip_install();o_EquipWindowSetActive=&active;o_EquipInfoSelectContent=&slot;o_EquipSelectSelectContent=&select;o_difference=&difference;
 Node window,info,select,desc,desc_view,panel,cursor,slot_view,icon,candidate,status,status_view,stat,row,slot_label,slot_option,slot_both;
 List slots{&slot_view},candidates{&candidate},stats{&row};
 slot_view.parent=&info;icon.parent=&slot_view;slot_view.fields["equipTextView"]=&icon;icon.text["nameText"]=L"Dagger";slot_label.parent=&slot_view;slot_option.parent=&slot_view;slot_both.parent=&slot_view;slot_label.name=L"R. Hand";slot_view.fields["partText"]=&slot_label;slot_view.fields["optionText"]=&slot_option;slot_view.fields["bothHandsText"]=&slot_both;info.list=&slots;info.view=&info;select.view=&select;candidate.name=L"Spear";Node candidate_view,candidate_row;candidate_row.view=&candidate_view;cursor.parent=&candidate_row;candidate_view.text["countText"]=L"4";select.list=&candidates;select.fields["statusController"]=&status;
 row.view=&stat;stat.text={{"categoryText",L"Attack"},{"beforValueText",L"26"},{"afterValueText",L"30"}};status.list=&stats;status.view=&status_view;desc.view=&desc_view;desc_view.description=&panel;panel.name=L"Attack +7 Accuracy +65";window.fields={{"statusController",&status},{"descriptionController",&desc},{"infoWindowController",&info},{"selectWindowController",&select}};
 d_EquipWindowSetActive(&window,true,nullptr);
 {
  Node other_slot,other_icon;other_slot.fields["equipTextView"]=&other_icon;
  other_slot.text["partText"]=L"L. Hand";other_icon.text["nameText"]=L"Empty";
  slots.push_back(&other_slot);info.text["nameText"]=L"Banon";window.state=1;
  o_EquipInfoUpdateView=&fixture::equipment_page;
  for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);for(bool auto_detail:{false,true}){
   bools["AutoDetail"]=auto_detail;spoken.clear();
   expect(equipped_review_source()==&info,"visible Equip command phase supplies the active party member");
   actions::run("EquipMenuState.ReviewEquipped");tick();
   expect(ui::review::active()&&contains(L"R. Hand: Dagger")&&contains(L"L. Hand: Empty")==auto_detail,
          "I opens the equipped slots buffer and Autodetail controls the full read");
   spoken.clear();ui::review::last();expect(contains(L"L. Hand: Empty"),"empty native slot is browsable");
   d_EquipInfoUpdateView(&info,1,nullptr);expect(!ui::review::active(),"character change retires equipped snapshot");
  }}
  info.active=false;expect(!equipped_review_source(),"hidden equipment view cannot open the buffer");info.active=true;
  window.state=2;expect(!equipped_review_source(),"item selection keeps its own detail command");window.state=0;
  slots.pop_back();
 }
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);for(bool auto_detail:{false,true}){bools["AutoDetail"]=auto_detail;spoken.clear();d_EquipInfoSelectContent(&info,&cursor,nullptr);tick();expect(spoken.size()==1&&spoken[0]==(auto_detail?L"R. Hand: Dagger. Attack +7 Accuracy +65":L"R. Hand: Dagger"),"slot speaks visible label, name and optional current info panel");spoken.clear();d_difference(&status,nullptr,nullptr,0,nullptr);tick();expect(spoken.empty()&&!ui::review::active(),"slot native stat updates never create or speak comparison deltas");panel.name=L"Attack +11 Accuracy +55";spoken.clear();d_EquipSelectSelectContent(&select,&cursor,0,nullptr);tick();expect(spoken[0]==L"Spear, 4"&&contains(L"Attack 26 to 30")==auto_detail,"candidate Autodetail controls full comparison only");spoken.clear();ui::review::next();expect(contains(L"Attack 26 to 30"),"arrows review assembled comparisons");panel.name=L"A metal-tipped spear.";spoken.clear();ui::review::details();expect(spoken.size()==1&&spoken[0]==panel.name,"I reads live toggled description, independently of comparison buffer");panel.name=L"Attack +7 Accuracy +65";}}
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);for(bool autodetail:{false,true}){bools["AutoDetail"]=autodetail;
  const std::wstring labels[]{L"R. Hand",L"L. Hand",L"Arms",L"Head",L"Body"};
  const std::wstring names[]{L"Mythril Sword",L"Mythril Sword",L"Mythril Gloves",L"Gold Hairpin",L"Silver Cuirass"};
  for(int slot_index=0;slot_index<5;++slot_index){slot_label.name=labels[slot_index];icon.text["nameText"]=names[slot_index];slot_option.name=slot_index==1?L"(Favored Hand)":L"";spoken.clear();d_EquipInfoSelectContent(&info,&cursor,nullptr);tick();auto expected=labels[slot_index]+(slot_index==1?L" (Favored Hand)":L"")+L": "+names[slot_index]+(autodetail?L". Attack +7 Accuracy +65":L"");expect(spoken.size()==1&&spoken[0]==expected,"all-six slot labels and displayed favored hand remain audible in both Autodetail states");}
 }}
 slot_label.name=L"L. Hand";slot_option.name=L"(Favored Hand)";slot_option.enabled=false;icon.text["nameText"]=L"Mythril Sword";bools["AutoDetail"]=false;spoken.clear();d_EquipInfoSelectContent(&info,&cursor,nullptr);tick();expect(spoken.size()==1&&spoken[0]==L"L. Hand: Mythril Sword","hidden favored-hand text is not announced");slot_option.enabled=true;slot_option.name.clear();
 for(int n:{5,6}){fixture::game=static_cast<game::Id>(n);slot_both.name=L"Both Hands";spoken.clear();d_EquipInfoSelectContent(&info,&cursor,nullptr);tick();expect(spoken.size()==1&&spoken[0]==L"L. Hand Both Hands: Mythril Sword","FF5/FF6 rendered both-hands qualification remains audible");}
 slot_both.name.clear();slot_label.name=L"R. Hand";icon.text["nameText"]=L"Dagger";
 bools["AutoDetail"]=false;info.active=false;on_select=[&]{d_EquipInfoSelectContent(&info,&cursor,nullptr);};spoken.clear();d_EquipSelectSelectContent(&select,&cursor,0,nullptr);tick();expect(spoken.size()==1&&spoken[0]==L"Spear, 4","hidden nested slot preview cannot announce or steal candidate focus");spoken.clear();ui::review::next();expect(contains(L"Attack 26 to 30"),"outer candidate keeps its comparison after nested preview");on_select={};info.active=true;
 bools["AutoDetail"]=false;delta=1;spoken.clear();d_EquipSelectSelectContent(&select,&cursor,0,nullptr);tick();spoken.clear();ui::review::next();expect(contains(L"Attack: gained 4")&&!contains(L"26"),"equipment comparison buffer respects Brief");panel.name=L"A metal-tipped spear.";ffpr::menus::o_description=&description;spoken.clear();ffpr::menus::d_description(&desc,nullptr,false,nullptr);tick();expect(spoken.empty(),"page toggle refreshes buffer without re-announcing the item");ui::review::last();expect(contains(L"A metal-tipped spear."),"page toggle replaces stale information-panel buffer text");d_EquipWindowSetActive(&window,false,nullptr);expect(!ui::review::active(),"equipment close releases buffer");
 Node item_window,equipment,equipment_view,selected,item_icon,detail,detail_view,extra_row,extra_view,element_row,element_view,fire_icon,fire_image;
 List extra_stats{&extra_row},elements{&element_row},element_icons{&fire_icon};extra_row.view=&extra_view;extra_view.text={{"nameText",L"Attack"},{"plusText",L"+"},{"valueText",L"12"}};
 equipment.view=&equipment_view;equipment_view.fields["selectItemView"]=&selected;selected.fields["IconTextView"]=&item_icon;item_icon.text["nameText"]=L"Mythril Sword";
 equipment.fields["detailController"]=&detail;detail.view=&detail_view;detail_view.fields={{"statusContentList",&extra_stats},{"attributeContentList",&elements}};
 element_row.view=&element_view;element_view.text["nameText"]=L"Attack element";element_view.fields["iconsList"]=&element_icons;fire_icon.id=1;fire_icon.fields["image"]=&fire_image;
 item_window.state=7;item_window.fields["itemEquipController"]=&equipment;item_window.view=&desc_view;desc_view.text["descriptionText"]=L"A light sword.";ffpr::menus::o_enter=&phase;ffpr::menus::o_window_update=&phase;ffpr::menus::o_equipable_update=&slot;ffpr::menus::o_all_attributes=&active;ffpr::menus::o_one_attribute=&attribute;ffpr::menus::d_all_attributes(&element_row,false,nullptr);ffpr::menus::d_one_attribute(&element_row,1,nullptr);
 actions::define("ItemDescriptionAnnouncer.AnnounceCurrentDescription",[&]{ffpr::say(desc_view.text["descriptionText"],true);});
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);for(bool autodetail:{false,true}){bools["AutoDetail"]=autodetail;spoken.clear();ffpr::menus::d_enter(&item_window,nullptr);ffpr::menus::d_window_update(&item_window,nullptr);tick();expect(spoken[0]==L"Mythril Sword"&&contains(L"Attack +12")==autodetail&&contains(L"Attack element Fire")==autodetail,"all-six extra item screen reads visible stats/icons only with Autodetail");spoken.clear();ui::review::next();expect(contains(L"Attack +12"),"extra item stats stay in arrow buffer with Autodetail off");spoken.clear();desc_view.text["descriptionText"]=L"Attack +12";ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();expect(contains(L"Mythril Sword")&&contains(L"Attack +12"),"extra-screen I reads the complete current-screen buffer");desc_view.text["descriptionText"]=L"A light sword.";}}
 ffpr::menus::d_all_attributes(&element_row,false,nullptr);spoken.clear();ffpr::menus::d_enter(&item_window,nullptr);ffpr::menus::d_window_update(&item_window,nullptr);tick();ui::review::last();ui::review::previous();expect(!contains(L"Fire"),"gray elemental icons are never disclosed as active item properties");
 {
  Node item_data,zero_stat,zero_view,ability_row,ability_view,ability_value,magic_row,magic_view;
  equipment.animation=&item_data;item_data.id=3;
  List stats{&zero_stat,&extra_row},abilities{&ability_row},magic{&magic_row};
  zero_stat.view=&zero_view;zero_view.text={{"nameText",L"Defense"},{"valueText",L"0"}};
  ability_row.view=&ability_view;ability_view.text["nameText"]=L"Bushido Blade";
  ability_view.fields["valueText"]=&ability_value;ability_value.name=L"OK";ability_value.has=true;
  magic_row.view=&magic_view;magic_view.text["nameText"]=L"Fira";
  detail_view.fields["statusContentList"]=&stats;
  detail_view.fields["abilityContentList"]=&abilities;
  detail_view.fields["magicContentList"]=&magic;
  item_icon.text["nameText"]=L"Barrier Ring";extra_view.text={{"nameText",L"Magic"},{"plusText",L"+"},{"valueText",L"2"}};
  bools["AutoDetail"]=false;
  ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();
  expect(contains(L"Barrier Ring")&&contains(L"Magic +2")&&!contains(L"Defense")&&!contains(L"Bushido Blade")&&
         !contains(L"Attack element")&&!contains(L"Fira"),
         "a ring reads its active bonus without inactive ability, zero stat, empty element or magic rows");
  ui::review::first();spoken.clear();ui::review::next();
  expect(contains(L"Magic +2"),"the first property available to arrow review is applicable");
  item_data.id=2;item_icon.text["nameText"]=L"Burning Fist";
  extra_view.text={{"nameText",L"Agility"},{"plusText",L"-"},{"valueText",L"2"}};
  ffpr::menus::d_one_attribute(&element_row,1,nullptr);
  ability_value.has=true;magic_view.text["valueText"]=L"10%";
  ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();
  expect(contains(L"Agility -2")&&contains(L"Bushido Blade OK")&&contains(L"Fira 10%"),
         "active abilities, negative modifiers and applicable magic values survive an item switch");
  ability_value.has=false;
  ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();
  expect(contains(L"Bushido Blade No")&&!contains(L"Bushido Blade OK")&&contains(L"Attack element Fire"),
         "the weapon announces dimmed compatibility as No and retains highlighted elemental damage");
  extra_view.text={{"nameText",L"Attack"},{"plusText",L"+"},{"valueText",L"12"}};
  detail_view.fields["statusContentList"]=&extra_stats;
  detail_view.fields.erase("abilityContentList");detail_view.fields.erase("magicContentList");
  equipment.animation=nullptr;
  item_icon.text["nameText"]=L"Mythril Sword";
  ffpr::menus::d_all_attributes(&element_row,false,nullptr);
 }
 Node page_visible,page_hidden,eligible,ineligible,eligible_view,ineligible_view,can,cannot;
 List pages{&page_visible,&page_hidden},eligible_rows{&eligible},ineligible_rows{&ineligible};
 page_visible.list=&eligible_rows;page_hidden.list=&ineligible_rows;page_hidden.active=false;
 eligible.view=&eligible_view;eligible_view.text["nameText"]=L"Warrior";ineligible.view=&ineligible_view;ineligible_view.text["nameText"]=L"Mage";
 equipment.fields["equipableList"]=&pages;can.enabled=true;cannot.enabled=false;
 ffpr::menus::d_equipable_update(&eligible,&can,nullptr);ffpr::menus::d_equipable_update(&ineligible,&cannot,nullptr);
 detail.active=false;ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();
 expect(contains(L"Warrior, Can equip")&&!contains(L"Mage")&&!contains(L"Attack element"),"current eligibility page is buffered; hidden pages and hidden stats are excluded");
 page_visible.active=false;page_hidden.active=true;ffpr::menus::capture(&equipment,false);tick();spoken.clear();ui::review::details();
 expect(contains(L"Mage, Cannot equip")&&!contains(L"Warrior"),"page change replaces names and native rendered eligibility colors");

 Node pager,pager_view;equipment.fields["pager"]=&pager;pager.view=&pager_view;
 pager_view.text={{"currentPageText",L"1"},{"separatorText",L"/"},{"maxPageText",L"2"}};
 selected.text["countText"]=L"1";
 ffpr::menus::o_parameter_flag=&parameter_flag;ffpr::menus::o_page=&equipment_page;
 on_parameter=[&](bool parameter){desc_view.text["descriptionText"]=parameter?L"Attack +12":L"A light sword.";};
 on_equipment_page=[&](int page){detail.active=page==0;page_visible.active=false;page_hidden.active=page==1;pager_view.text["currentPageText"]=page==0?L"1":L"2";};
 bools["AutoDetail"]=false;
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);
  on_equipment_page(0);on_parameter(false);spoken.clear();d_enter(&item_window,nullptr);d_window_update(&item_window,nullptr);tick();
  expect(spoken==std::vector<std::wstring>{L"Mythril Sword, quantity 1"},"all-six equipment entry speaks rendered item and quantity exactly once");
  spoken.clear();d_parameter_flag(&equipment,true,nullptr);tick();expect(spoken.empty(),"Q refresh does not repeat the item entry");ui::review::details();
  expect(contains(L"Attack +12")&&!contains(L"A light sword.")&&contains(L"Page 1/2"),"description/stat-summary toggle replaces current footer without inventing a page change");
  spoken.clear();d_page(&equipment,1,nullptr);tick();ui::review::details();
  expect(contains(L"Page 2/2")&&contains(L"Mage, Cannot equip")&&!contains(L"Warrior")&&!contains(L"Attack element"),"numbered page hook replaces eligibility, page text and hides first-page statistics");
  spoken.clear();d_page(&equipment,0,nullptr);d_parameter_flag(&equipment,false,nullptr);tick();ui::review::details();
  expect(contains(L"Page 1/2")&&contains(L"A light sword.")&&!contains(L"Mage"),"rapid page/description return publishes only latest rendered panel");
 }

 // Real native SetPage activates the incoming list before its animated CanvasGroup
 // fades in. The page coroutine calls StartIdle only after the incoming animation
 // completes. A one-shot SetPage capture therefore observes no rendered labels.
 // Drive the actual registered producer; on the old source this is native-only.
 ffpr::menus::extra_install();
 Node warrior_text,mage_text;warrior_text.name=L"Warrior";mage_text.name=L"Mage";
 eligible_view.fields["nameText"]=&warrior_text;ineligible_view.fields["nameText"]=&mage_text;
 Node stat_text;stat_text.name=L"Attack";extra_view.fields["nameText"]=&stat_text;
 Node unrelated_page;
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);
  for(int page:{1,0,1,0}){
   on_equipment_page=[&](int p){detail.active=p==0;page_visible.active=p==0;page_hidden.active=p==1;
    warrior_text.enabled=mage_text.enabled=stat_text.enabled=false;pager_view.text["currentPageText"]=p==0?L"1":L"2";};
   d_page(&equipment,page,nullptr);tick();
   warrior_text.enabled=page==0;mage_text.enabled=page==1;stat_text.enabled=page==0;
   const auto before=idle_calls;auto* result=page_idle(page==0?"ItemEquipmentDetailController":"ItemEquipableController",page==0?&detail:&page_hidden);
   tick();spoken.clear();ui::review::details();
   expect(result==&iterator_result&&idle_calls==before+1,"page-ready hook preserves native iterator and calls original once");
   expect(contains(page==0?L"Warrior, Can equip":L"Mage, Cannot equip")&&
          !contains(page==0?L"Mage":L"Warrior"),"all-six animated page readiness restores only current visible equip jobs on repeated switches");
   expect(page!=0||contains(L"Attack +12"),"returning to animated stat page restores current visible parameters");
  }
  auto generation=ffpr::menus::g_generation;
  page_idle("ItemEquipableController",&unrelated_page);tick();
  expect(ffpr::menus::g_generation==generation,"unrelated page-ready producers cannot replace the equipment buffer");
 }
 on_parameter={};on_equipment_page={};
 item_window.state=0;ffpr::menus::d_window_update(&item_window,nullptr);tick();expect(!ui::review::active(),"native equipment-state exit releases its buffer");
 auto closed_generation=ffpr::menus::g_generation;page_idle("ItemEquipableController",&page_hidden);tick();
 expect(!ui::review::active()&&ffpr::menus::g_generation==closed_generation,"late page-animation completion cannot reopen a closed equipment buffer");
 item_window.state=7;item_window.active=false;ffpr::menus::d_enter(&item_window,nullptr);ffpr::menus::d_window_update(&item_window,nullptr);tick();expect(!ui::review::active()&&!ffpr::menus::g_pending_entry,"closed equipment owner cancels pending entry");
 ui::review::clear();
 Node shop,shop_info,shop_view,shop_panel,shop_item,shop_icon,shop_name,shop_item_view,shop_price;shop.state=2;shop.fields["infoController"]=&shop_info;shop_info.view=&shop_view;shop_view.description=&shop_panel;shop_item.animation=&shop_icon;shop_icon.description=&shop_name;shop_name.name=L"Spear";shop_item.view=&shop_item_view;shop_item_view.description=&shop_price;shop_price.name=L"100 Gil";shop_panel.name=L"Attack +11";ffpr::shop::set_cached_controller(&shop);ffpr::shop::set_shop_menu_active(true);
 // Real all-six product IDs differ from the equipment tables' primary keys.
 // Exercise native Content classification through focused-item cache publication;
 // unknown/magic/consumable records must not make idle portraits incompatible.
 const int product_ids[6][4]={{62,130,2,209},{47,102,2,212},{50,135,2,203},{127,224,2,311},{27,174,2,267},{93,197,2,331}};
 for(int n=1;n<=6;++n){
  fixture::game=static_cast<game::Id>(n);
  for(int kind=0;kind<4;++kind){
   Node record;record.state=kind==0?2:kind==1?3:kind==2?1:4;
   shop_content.clear();shop_item.id=product_ids[n-1][kind];shop_content[shop_item.id]=&record;
   spoken.clear();ffpr::shop::announce_focused_item(&shop_item,0,1);
   const int expected=kind<2?record.state:-1;
   expect(ffpr::shop::last_item_content_id()==shop_item.id&&ffpr::shop::last_item_content_type()==expected,"all-six focused Content record controls equipment classification, not overlapping Weapon/Armor IDs");
  }
  shop_content.clear();shop_item.id=999999;spoken.clear();ffpr::shop::announce_focused_item(&shop_item,0,1);
  expect(ffpr::shop::last_item_content_type()==-1,"missing product data retires old equipment classification");
 }
 shop_content.clear();
 const std::pair<const wchar_t*,const wchar_t*> shop_examples[] = {
     {L"Potion", L"50"}, {L"Mythril Sword", L"100"}, {L"Bronze Shield", L"75"},
     {L"Fire", L"200"}, {L"Mythril Ring", L"300"}
 };
 for (int n = 1; n <= 6; ++n) {
  fixture::game = static_cast<game::Id>(n);
  const bool ff5 = fixture::game == game::Id::FF5;
  for (const auto& [item, price] : shop_examples) {
   shop_name.name = item;
   shop_price.name = std::wstring(price) + (ff5 ? L"" : L" Gil");
   const auto item_and_price = shop_name.name + L". " + price + (ff5 ? L" gil" : L" Gil");
   for (bool autodetail : {false, true}) {
    bools["AutoDetail"] = autodetail;
    for (const auto* panel_text : {L"Attack +11", L"A metal-tipped spear."}) {
     shop_panel.name = panel_text;
     spoken.clear();
     ffpr::shop::announce_focused_item(&shop_item, 0, 1);
     const auto expected = autodetail ? item_and_price + L". " + panel_text : item_and_price;
     expect(spoken.size() == 1 && spoken[0] == expected,
            "shop focus speaks the rendered price before the optional panel across all six games");
    }
    shop_panel.name = L"A metal-tipped spear.";
    spoken.clear();
    ffpr::shop::announce_current_item_details();
    expect(spoken.size() == 1 && spoken[0] == shop_panel.name,
           "shop I reads the current description in both Autodetail states");
   }
  }
 }
 bools["AutoDetail"]=false;shop_name.name=L"Mythril Ring";shop_price.enabled=false;spoken.clear();ffpr::shop::announce_focused_item(&shop_item,0,1);expect(spoken.size()==1&&spoken[0]==L"Mythril Ring","hidden shop price is not fabricated");shop_price.enabled=true;shop_price.name=L"  ";spoken.clear();ffpr::shop::announce_focused_item(&shop_item,0,1);expect(spoken.size()==1&&spoken[0]==L"Mythril Ring","blank shop price is not fabricated");shop_price.name=L"300 Gil";
 shop_panel.enabled=false;expect(ffpr::shop::description_from_ui().empty(),"hidden shop description cannot disclose cached content");shop_panel.enabled=true;ffpr::shop::clear_state();
 // Exercise the actual Entity category implementation, including remote copies.
 for(const auto* activation:{L"Interactive Object",L"Interactive",L"Event",L"ToLayer",L"Warp Tile"}) {
  field::Entity object;object.kind=field::Kind::Event;object.event_type=activation;
  const auto expected=object.event_type==L"Interactive Object"||object.event_type==L"Interactive"?field::Category::Objects:field::Category::Events;
  for(int floor:{0,98}){object.remote_map_id=floor;expect(object.category()==expected,"manual activation selects Objects; automatic activation stays Events on current and remote floors");}
 }
 field::Entity consumed;consumed.kind=field::Kind::Event;consumed.game=&shop_item;
 shop_item.enabled=true;expect(consumed.is_alive(),"native-actionable inspection remains available");
 shop_item.enabled=false;expect(!consumed.is_alive(),"a consumed native action is unavailable even before its graphics are removed");shop_item.enabled=true;
 Node party,p1,p2,p3,v1,v2,v3,unit1,unit3;List members{&p1,&p2,&p3};party.list=&members;party.enabled=false;p1.view=&v1;p2.view=&v2;p3.view=&v3;v1.enabled=false;v1.text={{"nameText",L"Firion"},{"currentHpText",L"120"},{"maxHpText",L"200"},{"currentMpText",L"30"}};v2.active=false;v3.text={{"nameText",L"Guy"},{"currentHpText",L"170"},{"maxHpText",L"250"},{"currentMpText",L"20"}};p1.fields["<TargetData>k__BackingField"]=&unit1;p3.fields["<TargetData>k__BackingField"]=&unit3;battle=true;ffpr::battle::o_update=&update;ffpr::battle::o_focus=&focus;ffpr::battle::d_update(&party,nullptr,false,nullptr);ffpr::battle::d_focus(&party,&unit1,true,nullptr);
 spoken.clear();ffpr::battle::announce_active_status();expect(contains(L"Firion, HP 120/200, MP 30"),"H reads native focused member even with disabled controller/view scripts");spoken.clear();ffpr::battle::announce_slot(3);expect(contains(L"Guy"),"hidden middle row does not renumber party slots");spoken.clear();ffpr::battle::announce_slot(2);expect(spoken.empty(),"hidden member parameters are not disclosed");
 // Controllers can be hidden while their serialized target panel is rendered.
 party.active=false;Node wrong_owner;owners["BattlePlayerInfomationController"]=&wrong_owner;
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);ffpr::battle::observe_target_party(&party);expect(ffpr::battle::displayed_player(&unit1)==L"Firion, HP 120/200, MP 30","all-six native target owner reads independently rooted visible ally row");}
 v1.active=false;expect(ffpr::battle::displayed_player(&unit1).empty(),"target panel visibility still vetoes hidden ally statistics");v1.active=true;party.active=true;

 Node damage_owner,animation,entity;damage_owner.animation=&animation;o_execute=&damage;battle=false;spoken.clear();d_execute(&damage_owner,nullptr,&entity,1,1,nullptr);tick();expect(contains(L"Status damage"),"field warning defaults on");bools["StatusDamage"]=false;spoken.clear();int before=native_calls;for(int i=0;i<20;++i){d_execute(&damage_owner,nullptr,&entity,i,0,nullptr);tick();}expect(native_calls==before+20&&spoken.empty(),"toggle off preserves every native damage operation while muting warning");bools["StatusDamage"]=true;for(int i=0;i<3;++i){d_execute(&damage_owner,nullptr,&entity,i,0,nullptr);tick();}expect(spoken.size()==3,"identical native damage events remain distinct with warning on");
 field::Entity chest;chest.kind=field::Kind::TreasureChest;chest.name=L"Egil's Torch";chest.remote_map_id=2010;chest.floor_name=L"Castle Deist";chest.opened_known=false;bools.erase("SpoilTreasureChestContents");expect(chest.display_name()==L"Treasure Chest"&&chest.format_description({}).find(L"Torch")==std::wstring::npos,"remote chest contents cannot leak by default");chest.opened_known=true;expect(chest.display_name()==L"Unopened Treasure Chest","remote chest renders known unopened state without spoilers");chest.opened=true;expect(chest.display_name()==L"Opened Treasure Chest"&&chest.format_description({}).find(L"Castle Deist")!=std::wstring::npos,"remote chest renders opened state and floor without spoilers");bools["SpoilTreasureChestContents"]=true;expect(chest.display_name()==L"Opened Egil's Torch","explicit spoil preference allows contents while retaining opened state");bools["SpoilTreasureChestContents"]=false;chest.opened=false;chest.remote_map_id=0;expect(chest.display_name()==L"Unopened Treasure Chest","live/cached chest labels obey preference immediately");expect(wrong_thread==0,"no native pointers or graphics are read on review worker");
 for (const auto kind : {field::Kind::NPC,field::Kind::Event,field::Kind::MapExit,field::Kind::SavePoint,field::Kind::Vehicle,field::Kind::ScriptTrigger}) {
  field::Entity object;object.kind=kind;object.name=L"Conversation";object.event_type=L"Interactive Object";
  object.remote_map_id=187;object.floor_name=L"Deist Cavern B5";
  expect(object.format_description({},true).find(L"(Deist Cavern B5)")!=std::wstring::npos && object.format_description({},true).find(L"steps")==std::wstring::npos,
   "every other-floor object type retains its floor and suppresses distance even if given direct evidence");
  object.remote_map_id=0;object.pos={0,224,0};
  expect(object.format_description({},false,L"Requires travelling through B2 first").find(L"(Requires travelling through B2 first)")!=std::wstring::npos && object.format_description({}).find(L"steps")==std::wstring::npos,
   "same-floor indirect and unknown reachability never invent steps/bearing");
  expect(object.format_description({},true).find(L"14.0 steps North")!=std::wstring::npos,"directly reachable object retains ordinary distance and direction");
 }
 chest.remote_map_id=187;chest.floor_name=L"Deist Cavern B5";chest.opened_known=true;
 for(bool opened : {false,true}) {
  chest.opened=opened;
  expect(chest.format_description({})==(opened?L"Opened Treasure Chest (Deist Cavern B5) - Treasure Chest":L"Unopened Treasure Chest (Deist Cavern B5) - Treasure Chest"),
   "known remote chest state updates preserve the exact cross-floor label");
 }
 chest.pickup=true;chest.opened=false;
 expect(chest.display_name()==L"Treasure"&&chest.format_description({})==L"Treasure (Deist Cavern B5) - Treasure","loose pickups have no chest or unopened wording and retain their floor");
 chest.pickup=false;expect(chest.display_name()==L"Unopened Treasure Chest","ordinary chest labels remain distinct from loose treasure");
 {
  const auto previous_game=fixture::game;
  fixture::game=game::Id::FF6;
  field::Entity encounter;
  encounter.kind=field::Kind::NPC;
  encounter.entity_id=2;
  encounter.name=L"Touch Flame to Start Battle";
  encounter.raw_name_known=true;
  encounter.audio_hint=L"sc_e_0537:炎に触れると戦闘12";
  encounter.remote_map_id=417;
  encounter.floor_name=L"Burning Home";
  expect(encounter.format_description({},false,L"Requires travelling through Burning Home first") ==
         L"Battle (Burning Home) (Requires travelling through Burning Home first) - NPC",
         "remote flame keeps its route note and receives a neutral name");
  bools["StorylineSpoilers"]=true;
  expect(encounter.display_name()==L"Battle with Balloons", "spoiler mode updates a cached flame row");
  encounter.remote_map_id=0;
  field::test_map_id=417;
  expect(encounter.display_name()==L"Battle with Balloons", "the same name applies on the live floor");
  field::test_map_id=418;
  expect(encounter.display_name()==encounter.name, "the same raw name on another floor does not match");
  encounter.kind=field::Kind::Event;
  encounter.entity_id=5;
  encounter.remote_map_id=414;
  encounter.audio_hint=L"sc_e_0532:扉に入ろうとすると敵出現";
  expect(encounter.display_name()==L"Battle with Balloons", "the door ambush uses its actual formation");
  encounter.entity_id=1;
  encounter.remote_map_id=420;
  encounter.audio_hint=L"sc_e_0539:フレイムイーターとバトル、救出後西の山を目指す。シャドウ離脱";
  expect(encounter.display_name()==L"Battle with Flame Eater", "only the final encounter names Flame Eater");
  bools.erase("StorylineSpoilers");
  expect(encounter.display_name()==L"Boss Battle", "turning spoilers off restores the neutral boss label");
  field::test_map_id=0;
  fixture::game=previous_game;
 }
 std::printf("Equipment/party/status warning/chest disclosure and object floor labels: %d failures\n",failures);return failures?1:0;
}
