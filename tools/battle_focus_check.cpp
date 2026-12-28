// check-sources: battle/status_appearance.cpp battle/enemy_parts.cpp text.cpp
// Actual battle target/command and quantity-list detours; native collections/views are fixtures.
#include <map>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include "../src/core/frame.cpp"
#define install command_install
#define s_install command_registration
#include "../src/core/battle/battle_command.cpp"
#undef install
#undef s_install
#include "../src/core/battle/battle_appearance.cpp"
#define install hotkey_install
#define s_install hotkey_registration
#include "../src/core/input/global_hotkeys.cpp"
#undef install
#undef s_install
#define install quantity_install
#define s_install quantity_registration
#include "../src/core/battle/battle_quantity.cpp"
#undef install
#undef s_install
#define install item_install
#define s_install item_registration
#define o_SelectContent item_original
#define d_SelectContent item_select
#define announce_current_description item_description_action
#include "../src/core/battle/battle_item.cpp"
#undef announce_current_description
#undef d_SelectContent
#undef o_SelectContent
#undef install
#undef s_install
#define install save_install
#define s_install save_registration
#include "../src/core/system/save_load.cpp"
#undef install
#undef s_install
#define install field_magic_install
#define s_install field_magic_registration
#include "../src/games/ff3/magic_menu.cpp"
#undef install
#undef s_install
#define install ff2_magic_install
#define s_install ff2_magic_registration
#include "../src/games/ff2/magic_menu.cpp"
#undef install
#undef s_install
#define install formation_install
#define s_install formation_registration
#include "../src/games/ff6/status_list.cpp"
#undef install
#undef s_install
#define install choice_install
#define s_install choice_registration
#include "../src/core/dialogue/message_choice.cpp"
#undef install
#undef s_install
namespace fixture {
struct Node {void* window=nullptr;void* items=nullptr;void* list=nullptr;void* enemies=nullptr;void* players=nullptr;void* eligible_players=nullptr;void* cursor=nullptr;void* data=nullptr;void* view=nullptr;void* use=nullptr;void* status=nullptr;bool alive=true,visible=true,machine=false;Node* parent=nullptr;int state=0,index=0,enemy_id=0;std::wstring name;std::map<std::string,void*> fields;std::map<std::string,std::wstring> texts;std::string_view type;std::vector<void*> children;Node* monster_master=nullptr;};
using List=std::vector<void*>;
std::vector<std::wstring> spoken;
std::string detail_action;
bool dialogue_details = false;
std::vector<bool> interruptions;bool interrupt_turn=true,opening_turn=false,auto_detail=false;
bool visual_descriptions = true;
int ready_original_calls=0;
bool battle_art_ready=false;
int painting_art=0;
Node* neo_exdeath_sprite=nullptr;
Node* acting_art_unit=nullptr;
Node player_art_name;
Node asset_addresses, loaded_sprites;
Node battle_plug;
bool sprite_cache_ready=false;
std::map<std::wstring, Node> managed_names;
std::map<std::string,bool> states;
std::map<std::string,void*> owners;
std::map<std::string,std::function<bool()>> queries;
std::map<events::Kind,std::vector<events::Handler>> events;
std::map<std::string,std::wstring> guard;
std::map<std::string,long long> index_guard;
game::Id game=game::Id::FF6;
bool battle_active=true,player_rendered=true, nested=false,menu_open=true,side_only=false,cursor_row_first=false;Node manager;int original_calls=0;
std::function<void()> on_item_init;
using Commit=void(*)(void*,void*,const void*);
Commit commit_dispatch=nullptr,native_commit=nullptr;
std::string commit_hook;
std::function<void()> on_field_phase;
void field_phase(void*,const void*){++original_calls;if(on_field_phase)on_field_phase();}
void item_entry(void*,const void*){++original_calls;if(on_item_init)on_item_init();}
void phase(void*,const void*){++original_calls;}
void show(void* p,bool visible,const void*){++original_calls;static_cast<Node*>(p)->view=p;static_cast<Node*>(p)->visible=visible;}
void command_cursor(void*,int32_t,const void*){++original_calls;}
void select(void*,void*,int32_t,const void*){++original_calls;}
void quantity(void*,void*,int32_t,const void*){++original_calls;}
void equip_select(void*,void*p,int32_t index,int32_t,const void*){++original_calls;if(p)static_cast<Node*>(p)->index=index;}
void show_quantity(void*,void*,void*,void*,void*,const void*){++original_calls;}
void* managed_name(void*p,const void*){return p;}
void* player_art(void*,int32_t status,int32_t job,bool face,const void*){
 if(face)return nullptr;
 if(status==4 && job==4){player_art_name.name=L"BC_FF6_P004";return &player_art_name;}
 if(status==12 && job==12){player_art_name.name=L"BC_FF6_P012";return &player_art_name;}
 if(status==33 && job==21){player_art_name.name=L"BC_FF6_P018";return &player_art_name;}
 if(status==20){player_art_name.name=L"MO_FF6_N050_C00";return &player_art_name;}
 if(status==24){player_art_name.name=L"BC_FF4_P001";return &player_art_name;}
 if(status==25){player_art_name.name=L"BC_FF5_P003_J00";return &player_art_name;}
 if(status!=1)return nullptr;
 player_art_name.name=job==7?L"BC_FF1_P007":L"BC_FF1_P001";
 return &player_art_name;
}
bool is_open(void*,const void*){return menu_open;}
bool side_range(int,const void*){return side_only;}
void* party(void*p,const void*){return static_cast<Node*>(p)->list;}
void spell_cursor(void*,void*,bool,int32_t,const void*){++original_calls;}
void use_target_cursor(void*,void*,const void*){++original_calls;}
}
namespace core {Install::Install(const char*n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}
bool Class::is(void*p){
 if(!p)return false;
 const std::string_view check=name;
 if(check=="BattlePlayerEntity" && static_cast<fixture::Node*>(p)->type=="BattleEnemyEntity")return false;
 if(check=="ParticleSystemRenderer")return static_cast<fixture::Node*>(p)->type==check;
 if(check=="ChangeSkinColorConditionFunctionBase"||check=="BlinkConditionFunction"||
    check.starts_with("Doom")||check=="FreezeConditionFunction"||check=="LevitetoConditionFunction"||
    check=="VanishConditionFunction"||check=="TranslucentConditionFunction")
  return static_cast<fixture::Node*>(p)->type==check;
 return true;
}
il2cpp::Class*Class::get(){
 if(std::string_view(name)=="BattlePlugManager")return reinterpret_cast<il2cpp::Class*>(&fixture::battle_plug);
 if(!fixture::sprite_cache_ready)return nullptr;
 if(std::string_view(name)=="AssetBundlePathMatch")return reinterpret_cast<il2cpp::Class*>(&fixture::asset_addresses);
 if(std::string_view(name)=="ResourceManager")return reinterpret_cast<il2cpp::Class*>(&fixture::loaded_sprites);
 return nullptr;
}
int32_t Field::get(){
 const std::string n=name;
 if(n=="<BattleSpriteEntity>k__BackingField"||n=="characterSR"||n=="sprite")
  return offsetof(fixture::Node,data);
 if(n=="<MonsterMaster>k__BackingField")return offsetof(fixture::Node,monster_master);
 if(n=="<EffectEntityController>k__BackingField")return offsetof(fixture::Node,status);
 if(n=="<EffectController>k__BackingField"||n=="battleBackgroundController")return offsetof(fixture::Node,data);
 if(n=="meshRenderer")return offsetof(fixture::Node,view);
 if(n=="<BattleStatusControl>k__BackingField"||n=="<BattleStatusControlInfo>k__BackingField")
  return offsetof(fixture::Node,data);
 if(n=="battlePlayerDatas")return offsetof(fixture::Node,list);
 if(n=="rideOnMagicArmor")return offsetof(fixture::Node,machine);
 if(n=="battleMagicArmor")return offsetof(fixture::Node,eligible_players);
 if(n=="entityMeshRenderer")return offsetof(fixture::Node,view);
 if(n=="characterStatusId")return offsetof(fixture::Node,state);
 if(n=="jobId")return offsetof(fixture::Node,index);
 if(n=="battleWeaponRight")return offsetof(fixture::Node,use);
 if(n=="battleWeaponLeft")return offsetof(fixture::Node,window);
 if(n=="BattleWeaponSR")return offsetof(fixture::Node,view);
 if(n=="loadWeaponAsset")return offsetof(fixture::Node,data);
 if(n=="battleShield")return offsetof(fixture::Node,items);
 if(n=="shieldSR")return offsetof(fixture::Node,view);
 if(n=="movePos")return offsetof(fixture::Node,cursor);
 if(n=="ConditionEffectEntityController")return offsetof(fixture::Node,status);
 if(n=="conditionEffectList"||n=="particleSystems")return offsetof(fixture::Node,list);
 if(n=="effectId")return offsetof(fixture::Node,index);
 if(n=="currentReaction")return offsetof(fixture::Node,data);
 if(n=="currentType")return offsetof(fixture::Node,state);
 if(n=="isStart")return offsetof(fixture::Node,machine);
 if(n=="isEnd")return offsetof(fixture::Node,use);
 if(n=="entityMeshRenderers")return offsetof(fixture::Node,list);
 if(n=="originalData"||n=="completeAssetDic")return offsetof(fixture::Node,data);
 if(n=="changedSkinColor")return offsetof(fixture::Node,machine);
 if(n=="effectRender")return offsetof(fixture::Node,view);
 if(n=="effectMaterial")return offsetof(fixture::Node,use);
 if(n=="material")return offsetof(fixture::Node,use);
 if(n=="copied")return offsetof(fixture::Node,data);
 if(n=="doomCountEntityView")return offsetof(fixture::Node,status);
 if(n=="selectEnemyUniqueId"||n=="<UniqueId>k__BackingField")return offsetof(fixture::Node,enemy_id);
 if(n=="commandSelectController")return offsetof(fixture::Node,window);if(n=="targetData")return offsetof(fixture::Node,data);if(n=="useController")return offsetof(fixture::Node,use);if(n=="statusController")return offsetof(fixture::Node,status);if(n=="abilityWindowController")return offsetof(fixture::Node,window);if(n=="abilityItemList")return offsetof(fixture::Node,items);if(n=="rangeType")return offsetof(fixture::Node,state);if(n=="isMachineState")return offsetof(fixture::Node,machine);if(n=="contentList")return offsetof(fixture::Node,list);if(n=="enemyDataList"||n=="<TargetEnamyList>k__BackingField")return offsetof(fixture::Node,enemies);if(n=="playerDataList")return offsetof(fixture::Node,players);if(n=="<TargetPlayerList>k__BackingField")return offsetof(fixture::Node,eligible_players);if(n=="selectCursor")return offsetof(fixture::Node,cursor);if(n=="listController")return offsetof(fixture::Node,list);if(n=="<TargetCommand>k__BackingField"||n=="<Data>k__BackingField"||n=="<CurrentData>k__BackingField"||n=="<CharacterData>k__BackingField")return offsetof(fixture::Node,data);return -1;
}
void* instance(Class&){return &fixture::manager;}
void*Method::ptr(){
 if(std::string_view(name)=="get_Id")return reinterpret_cast<void*>(+[](void* p,const void*){
  return static_cast<fixture::Node*>(p)->index;
 });
 if(std::string_view(name)=="GetAssetName")return reinterpret_cast<void*>(&fixture::player_art);
 if(std::string_view(name)=="GetMovePos")return reinterpret_cast<void*>(+[](void* p,int type,const void*) {
  if(type!=0)std::abort();
  return unity::Vec3{0.0f,*static_cast<float*>(static_cast<fixture::Node*>(p)->cursor),0.0f};
 });
 if(std::string_view(name)=="PropertyToID")return reinterpret_cast<void*>(+[](void* property,const void*){
  const auto& key=static_cast<fixture::Node*>(property)->name;
  if(key==L"_TintColorWeight")return 2;
  if(key==L"_HollowOut")return 3;
  if(key==L"_TranceHollowOut")return 4;
  return 1;
 });
 if(std::string_view(name)=="GetColorImpl")return reinterpret_cast<void*>(+[](void* p,int,const void*) {
  const int palette=static_cast<fixture::Node*>(p)->index;
  if(palette==1)return std::array<float,4>{0.72f,0.56f,0.78f,1};
  if(palette==2)return std::array<float,4>{40.0f/255,40.0f/255,200.0f/255,1};
  if(palette==3)return std::array<float,4>{1,1,1,0.5f};
  if(palette==4)return std::array<float,4>{1,1,1,0};
  if(palette==5)return std::array<float,4>{168.0f/255,184.0f/255,112.0f/255,1};
  return std::array<float,4>{1,1,1,1};
 });
 if(std::string_view(name)=="GetFloatImpl")return reinterpret_cast<void*>(+[](void* p,int id,const void*){
  const auto* material=static_cast<fixture::Node*>(p);
  if(id==3||id==4)return material->state==id?1.0f:0.0f;
  if(!material->machine)return 0.0f;
  return id==2&&material->index==3?1.0f:0.5f;
 });
 if(std::string_view(name)=="get_sharedMaterial")return reinterpret_cast<void*>(+[](void* p,const void*){return static_cast<fixture::Node*>(p)->use;});
 if(std::string_view(name)=="get_sprite")return reinterpret_cast<void*>(+[](void* p,const void*) { return static_cast<fixture::Node*>(p)->data; });
 if(std::string_view(name)=="GetSpriteObj")return reinterpret_cast<void*>(+[](void* p,const void*) { return static_cast<fixture::Node*>(p)->data; });
 if(std::string_view(name)=="get_isPlaying")return reinterpret_cast<void*>(+[](void* p,const void*) { return static_cast<fixture::Node*>(p)->machine; });
 if(std::string_view(name)=="get_particleCount")return reinterpret_cast<void*>(+[](void* p,const void*) { return static_cast<fixture::Node*>(p)->index; });
 if(std::string(name)=="IsPlayerSingleSideAll"||std::string(name)=="IsEnemySingleSideAll")return reinterpret_cast<void*>(&fixture::side_range);if(std::string(name)=="get_IsOpen")return reinterpret_cast<void*>(&fixture::is_open);if(std::string(name)=="get_PartyList")return reinterpret_cast<void*>(&fixture::party);if(std::string(name)=="get_Name")return reinterpret_cast<void*>(&fixture::managed_name);return std::string(name).find("MesId")!=std::string::npos?reinterpret_cast<void*>(&fixture::managed_name):nullptr;
}
il2cpp::Method*Method::get(){return nullptr;}
std::wstring str(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}std::wstring rd_str(void*p,Field&){return str(p);}void call_failed_note(const char*){std::abort();}
void* new_str(const std::wstring& name){auto& value=fixture::managed_names[name];value.name=name;return &value;}
std::wstring rd_str_bounded(void* p,Field& f,size_t size){auto value=rd_str(p,f);return value.size()<=size?value:std::wstring{};}
}
namespace hooks {bool attach_raw(ref::Method& method,void* detour,void** original){
 if(fixture::native_commit&&std::string(method.cls.name)=="BattleMenuController"&&std::string(method.name).starts_with("<CommandSelectingInit>b__")){
  *original=reinterpret_cast<void*>(fixture::native_commit);fixture::commit_dispatch=reinterpret_cast<fixture::Commit>(detour);fixture::commit_hook=method.name;return true;
 }return false;
}bool attach_addr(void*,const char*,void*,void**){return false;}void note_fault(const char*){std::abort();}}
namespace unity {void*transform(void*p){return p;}void*parent(void*p){return p?static_cast<fixture::Node*>(p)->parent:nullptr;}void*get_component_in_parent(void*p,ref::Class&){return parent(p);}
void* get_component(void* p,ref::Class& type) {
 if(!p)return nullptr;
 const auto& fields=static_cast<fixture::Node*>(p)->fields;
 const auto component=fields.find(type.name);
 if(component!=fields.end())return component->second;
 return std::string_view(type.name)=="EffectReactionInspector"?nullptr:p;
}
void*get_component_in_children(void*p,ref::Class&,bool){return p;}void*find_descendant(void*,const wchar_t*,int){return nullptr;}int child_count(void*p){return p?static_cast<int>(static_cast<fixture::Node*>(p)->children.size()):0;}void*child(void*p,int i){return i>=0&&i<child_count(p)?static_cast<fixture::Node*>(p)->children[i]:nullptr;}
Vec3 local_position(void* object) {
    const auto* node = static_cast<fixture::Node*>(object);
    if (!node) return {};
    const float y = node->type == "StatueBackground" ? static_cast<float>(node->state) : 0.0f;
    return {static_cast<float>(node->index), y, 0.0f};
}
std::wstring name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}std::wstring ui_text(void*p){return name(p);}bool alive(void*p){return p&&static_cast<fixture::Node*>(p)->alive;}bool active_in_hierarchy(void*p){return alive(p)&&static_cast<fixture::Node*>(p)->visible;}int list_count(void*p){return p?static_cast<int>(static_cast<fixture::List*>(p)->size()):0;}void*list_at(void*p,int i){return p&&i>=0&&i<list_count(p)?(*static_cast<fixture::List*>(p))[i]:nullptr;}
bool enumerate_bounded(void*p,std::vector<void*>&out,int bound){out.clear();if(!p||list_count(p)>bound)return false;out=*static_cast<fixture::List*>(p);return true;}}
namespace unity {
int array_length(void* list){return list_count(list);}
void* array_at(void* list,int index){return list_at(list,index);}
}
namespace displayed {bool visible(void*p){return unity::active_in_hierarchy(p);}bool container_visible(void*p){return visible(p);}void*field(void*p,const char*n){if(!p)return nullptr;auto&v=*static_cast<fixture::Node*>(p);if(std::string(n)=="view")return v.view;auto it=v.fields.find(n);return it==v.fields.end()?nullptr:it->second;}std::wstring text_field(void*p,const char*n){if(!visible(p))return {};auto&v=*static_cast<fixture::Node*>(p);auto it=v.texts.find(n);return it==v.texts.end()?L"":it->second;}std::wstring pair(void*p,const char*a,const char*b){auto x=text_field(p,a),y=text_field(p,b);return x.empty()||y.empty()?L"":x+L" "+y;}}
namespace speech {void request_load(){}}
namespace sound {void initialize(){}}
namespace displayed {
std::wstring character_overview(void* content,void* window){
 auto* view=field(content,"view");auto line=target(content);
 for(auto value:{text_field(view,"jobNameText"),pair(view,"fixedNextText","nextExpText"),pair(view,"fixedLevelText","currentLevelText"),pair(view,"fixedJobLevel","jobLevelText"),formation_row(window,content)})
  if(!value.empty())line+=L", "+value;
 return line;
}
bool image_visible(void*p){return visible(p);}
bool renderer_visible(void* renderer){return visible(renderer);}
std::wstring text(void*p){return visible(p)?unity::ui_text(p):L"";}
std::wstring character(void*p){return text_field(p,"nameText");}std::wstring target(void*p){return visible(p)?character(field(p,"view")):L"";}
int target_count(void*p){int n=0;for(int i=0;i<unity::list_count(p);++i)if(!target(unity::list_at(p,i)).empty())++n;return n;}
void*cursor_row(void*,void*p){return fixture::cursor_row_first&&unity::list_count(p)>0?unity::list_at(p,0):nullptr;}
std::wstring formation_row(void*,void*){return {};}
std::wstring spell_row(void*p){return text_field(field(p,"view"),"spell");}
bool field_spell_unavailable(void*p){return visible(p)&&field(p,"graySpellName");}
}
namespace ffpr {void say(std::wstring_view v,bool interrupt){fixture::spoken.emplace_back(v);fixture::interruptions.push_back(interrupt);}}
namespace ffpr::battle {std::wstring visible_party_status_icons(void*) { return {}; }}
// Shared row sequencing/charge ownership is exercised with its actual source in
// party_esper_check. This focus fixture keeps only that service boundary fake.
namespace ui::character_row {void announce(void*,void*,std::wstring line,void*){ffpr::say(line,true);}}
namespace ui {void*list_item(void*p,int i){return unity::list_at(p,i);}int state_tag(void*p,ref::Field&){return p?static_cast<fixture::Node*>(p)->state:-1;}int cursor_index(void*p){return p?static_cast<fixture::Node*>(p)->index:-1;}std::wstring menu_position(const std::wstring&s,int i,int n){return s+L" ("+std::to_wstring(i+1)+L" of "+std::to_wstring(n)+L")";}}
namespace game {Id current(){return fixture::game;}}
namespace settings {
bool get_bool(const char* key, bool fallback)
{
    const std::string_view name(key);
    if (name == "AutoDetail") return fixture::auto_detail;
    if (name == "InterruptCharacterTurn") return fixture::interrupt_turn;
    if (name == ui::prefs::kVisualDescriptions) return fixture::visual_descriptions;
    return fallback;
}
}
namespace modtext {
bool has(std::wstring_view value){
 return value.starts_with(L"Neo Exdeath appearance ")||value.starts_with(L"Statue target appearance ")||
        value==L"Enemy appearance mn_ff5_121_c00"||value==L"Enemy appearance mn_ff5_122_c00"||
        value==L"Enemy appearance mn_ff4_063_c01"||
        value==L"Enemy appearance mn_ff6_127_c00"||value==L"Enemy appearance mn_ff6_144_c00"||
        value==L"Enemy appearance mn_ff1_046_c00"||value==L"Weapon appearance wp_ff1_sw02_c00"||
        value==L"Weapon appearance wp_ff2_sw00_c00"||value==L"Weapon appearance wp_ff6_sh00_c00"||
        value==L"Status appearance effect 83"||
        value==L"Character appearance bc_ff1_p001"||value==L"Character appearance bc_ff1_p007"||
        value==L"Character appearance bc_ff6_p004"||value==L"Character appearance bc_ff6_p012"||
        value==L"Character appearance bc_ff6_p018"||
        value==L"Character appearance mo_ff6_n050_c00"||value==L"Character appearance bc_ff4_p001"||
        value==L"Status appearance body bc_ff4_p001_p"||value==L"Status appearance body bc_ff6_p022"||
        value==L"Status appearance changed bc_ff5_p003_j00_o default_00"||
        value==L"Status appearance body bc_ff6_p025"||value==L"Character appearance bc_ff6_p011";
}
std::wstring T(std::wstring_view v){return std::wstring(v);}
std::wstring TF(std::wstring_view v,std::initializer_list<std::wstring>a){return text::format(v,a);}
}
namespace ffpr::battle::boss_visuals {
bool revealed_painting_art(int asset) { return asset == fixture::painting_art; }
void* visible_neo_exdeath_sprite() { return fixture::neo_exdeath_sprite; }
}
namespace menu_state {void set_active(const char*n,bool v){fixture::states[n]=v;}bool is_active(const char*n){return fixture::states[n];}void reset(const char*n){fixture::states[n]=false;}void set_active_exclusive(const char*n){fixture::states.clear();fixture::states[n]=true;}void register_reset(const char*,std::function<void()>){}}
namespace ffpr::ff2 {void set_active_exclusive(const char*n){menu_state::set_active_exclusive(n);}}
namespace dedup {bool text(const char*k,std::wstring_view v,Scope){if(fixture::guard[k]==v)return false;fixture::guard[k]=v;return true;}bool index(const char*k,long long value,Scope){auto [it,fresh]=fixture::index_guard.emplace(k,value);if(!fresh&&it->second==value)return false;it->second=value;return true;}void reset(const char*k){fixture::guard.erase(k);fixture::index_guard.erase(k);}}
namespace field::cache {void*get(ref::Class&c){return fixture::owners[c.name];}void register_object(ref::Class&c,void*p){fixture::owners[c.name]=p;}void clear(ref::Class&c){fixture::owners.erase(c.name);}}
namespace actions {void define(const char*,Fn){}bool run(const char* action){fixture::detail_action=action;return true;}}
namespace queries {void define(const char*n,std::function<bool()> f){fixture::queries[n]=std::move(f);}void define_text(const char*,std::function<std::wstring()>){ }bool is(const char*n){auto f=fixture::queries.find(n);return f!=fixture::queries.end()&&f->second();}std::wstring text(const char*){return {};}}
namespace events {void on(Kind k,Handler f){fixture::events[k].push_back(std::move(f));}void fire(Kind k){for(auto& f:fixture::events[k])f();}}
namespace cursor {const CursorEvent& current(){static CursorEvent value;return value;}void add_suppressor(const char*){}}
namespace log_ {void write(const char*,...){}}
namespace ffpr::system {void clear_other_menu_states(const std::string&){}bool is_field_state(){return false;}bool is_main_menu_state(){return true;}std::wstring ability_command_name(int){return L"Use";}void announce_command(const std::wstring&s,int,int){ffpr::say(s);}}
namespace ffpr::system {
bool is_field_navigation_ready() { return false; }
bool input_transition_blocked() { return false; }
}
namespace ffpr::menus {std::wstring spell_description(void*){return L"Removes poison.";}std::wstring spell_name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}void set_last_announced_ability(void*){}}

namespace ffpr::dialogue {std::wstring opera_lyric_heading_text(){return {};}std::wstring read_focused_button(void*,ref::Field&,ref::Field&){return {};}void read_popup_when_ready(void*,const char*,std::function<std::wstring()>,std::function<bool()>){ }
bool read_dialogue_appearance(){
    if (!fixture::dialogue_details) return false;
    ffpr::say(L"NPC appearance", true);
    return true;
}
namespace popup_state {void*active_popup(){return nullptr;}void set_active(const char*,void*,ref::Field*,bool){}void clear(){}}}
namespace il2cpp {
Class* class_parent(Class* type){return type;}
Class* object_class(Object* value){return reinterpret_cast<Class*>(value);}
void* read_static_ptr(Class* type,const char*){return reinterpret_cast<void*>(type);}
Method* find_method(Class* type,const char* name,int argc){
 return type&&std::string_view(name)=="TryGetValue"&&argc==2?reinterpret_cast<Method*>(&fixture::asset_addresses):nullptr;
}
void* method_pointer(Method* method){
 if(method!=reinterpret_cast<Method*>(&fixture::asset_addresses))return nullptr;
 return reinterpret_cast<void*>(+[](void* owner,void* key,void** found,const Method*){
  const auto& name=static_cast<fixture::Node*>(key)->name;
  const auto& values=static_cast<fixture::Node*>(owner)->fields;
  const auto match=values.find(std::string(name.begin(),name.end()));
  if(match==values.end())return false;
  *found=match->second;return true;
 });
}
}
namespace ffpr::battle {
ref::Class kBattleEnemyData{"Last.Battle","BattleEnemyData"};
ref::Class kBattlePlayerData{"Last.Battle","BattlePlayerData"};
void* unit_info(void* p){return p?static_cast<fixture::Node*>(p)->data:nullptr;}
void* info_functions(void* p){return p?static_cast<fixture::Node*>(p)->list:nullptr;}
void* acting_party_unit(){return fixture::acting_art_unit;}
std::wstring unit_name(void* p){return p?static_cast<fixture::Node*>(p)->name:std::wstring();}
bool battle_presentation_ready(){return fixture::battle_art_ready;}
bool in_battle(){return fixture::battle_active;}
bool formation_first_turn(){return fixture::opening_turn;}
void observe_target_party(void*){}
void clear_other_menu_states(const char*){}
bool state_active(const char*k){return menu_state::is_active(k);}void state_set(const char*k,bool v){menu_state::set_active(k,v);}void set_target_selection_active(bool v){menu_state::set_active(menu_state::BATTLE_TARGET,v);}void set_last_selected_command_index(int){}void set_current_actor(void*){}
int character_id(void*p){return p?static_cast<fixture::Node*>(p)->index:-1;}std::wstring character_name(void*p){return static_cast<fixture::Node*>(p)->name;}std::wstring command_mes_id(void*p){return static_cast<fixture::Node*>(p)->name;}std::wstring enemy_name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}std::wstring displayed_player(void*p){return fixture::player_rendered&&p?static_cast<fixture::Node*>(p)->name+L", HP 30/30":L"";}std::wstring optional_enemy_hp(void*){return {};}
bool blank(const std::wstring&s){return s.empty();}std::wstring message(const std::wstring&s,bool){return s;}std::wstring strip_icon(std::wstring_view s){return std::wstring(s);}il2cpp::Method*find_method_param_type(il2cpp::Class*,const char*,int,int,const char*){return nullptr;}
}
namespace fixture {
void command_data_ready(void* command,void* actor,void* targets,void* items,const void* mi) {
    static_cast<Node*>(command)->data=actor;
    ffpr::battle::d_SetCommandData(command,actor,targets,items,mi);
    if(::game::in(::game::kFF4|::game::kFF5|::game::kFF6)) {
        Node info;info.window=command;ffpr::battle::d_CommandSelectInit(&info,mi);
    }
}
}
int main(){using namespace fixture;namespace b=ffpr::battle;int failures=0;auto expect=[&](bool ok,const char*why){if(!ok){++failures;std::printf("FAIL %s\n",why);}};
 {
  dialogue_details=true;
  queries::define("ShopMenuTracker.ValidateState",[]{return true;});
  input::global_hotkeys::handle_item_details_key();
  expect(spoken.size()==1 && spoken.back()==L"NPC appearance" && detail_action.empty(),
         "a visible field conversation owns I ahead of a stale underlying menu context");
  queries::define("EventItemSelectState.IsActive",[]{return true;});
  input::global_hotkeys::handle_item_details_key();
  expect(spoken.size()==1 && detail_action=="EventItemSelect.ReadDetails",
         "the actual event item selector retains its own details key");
  dialogue_details=false;
  detail_action.clear();
  spoken.clear();
  interruptions.clear();
  queries::define("ShopMenuTracker.ValidateState",[]{return false;});
  queries::define("EventItemSelectState.IsActive",[]{return false;});
 }
 b::o_CommandSelectInit=+[](void*,const void*){++fixture::ready_original_calls;};
 b::o_SelectPlayer=b::o_SelectEnemy=&select;b::o_ShowWindow=&show;b::o_EnemysInit=b::o_PlayerInit=b::o_PlayerAll=b::o_EnemyAll=b::o_All=b::o_SidePlayerAll=b::o_SideEnemyAll=&phase;b::o_SetCursor=&command_cursor;
 Node target,cursor,enemy_a,enemy_b,ally,command,content,attack;enemy_a.name=enemy_b.name=L"Rukh";ally.name=L"Rydia";attack.name=L"Attack";content.data=&attack;
 List enemies{&enemy_a,&enemy_b},allies{&ally},commands{&content};target.cursor=&cursor;target.enemies=&enemies;target.players=target.eligible_players=&allies;target.view=&target;command.list=&commands;
 b::d_ShowWindow(&target,true,nullptr);b::d_EnemysInit(&target,nullptr);for(int i=0;i<120;++i)b::d_SelectEnemy(&target,&enemies,0,nullptr);
 expect(spoken.size()==1&&spoken[0]==L"Rukh A (1 of 2)","FF6 continuous native target refresh speaks initial focus only once");
 b::d_SelectEnemy(&target,&enemies,1,nullptr);b::d_SelectEnemy(&target,&enemies,0,nullptr);expect(spoken.size()==3,"distinct identical-name targets and returning to prior target remain audible");
 {
  b::o_TargetInputInit=b::o_TargetInputExit=+[](void*,const void*){};
  spoken.clear();
  b::d_TargetInputExit(&target,nullptr);
  b::d_SelectEnemy(&target,&enemies,0,nullptr);
  expect(spoken.empty()&&!menu_state::is_active(menu_state::BATTLE_TARGET),
         "FFVI's final native cursor callback cannot reopen the overlay or repeat its target");
  b::d_TargetInputInit(&target,nullptr);
  b::d_SelectEnemy(&target,&enemies,0,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Rukh A (1 of 2)"},
         "native target input entry admits a side-enemy selection on the retained controller");
  spoken.clear();
  const auto old_commit=b::o_CommandCommit;
  b::o_CommandCommit=+[](void* self,void*,const void*){
   b::d_ShowWindow(self,false,nullptr);
   b::d_SelectEnemy(self,static_cast<Node*>(self)->enemies,0,nullptr);
  };
  b::d_CommandCommit(&target,nullptr,nullptr);
  b::o_CommandCommit=old_commit;
  expect(spoken.empty()&&!menu_state::is_active(menu_state::BATTLE_TARGET),
         "the accepted Attack cannot speak target focus during native command-menu teardown");
  b::d_ShowWindow(&target,true,nullptr);
 }
 {
  // FFVI can cancel back to Attack and reopen its retained controller
  // without a ShowWindow edge. Exercise both native Init speech routes.
  spoken.clear();
  b::d_EnemysInit(&target,nullptr);
  for(int i=0;i<120;++i)b::d_SelectEnemy(&target,&enemies,0,nullptr);
  b::o_EnemysInit=+[](void* p,const void*){ffpr::battle::d_SelectEnemy(p,static_cast<Node*>(p)->enemies,0,nullptr);};
  b::d_EnemysInit(&target,nullptr);
  for(int i=0;i<120;++i)b::d_SelectEnemy(&target,&enemies,0,nullptr);
  b::o_EnemysInit=&phase;
  expect(spoken==std::vector<std::wstring>{L"Rukh A (1 of 2)",L"Rukh A (1 of 2)"},
         "reopening FFVI Attack reads the same focused target once per native entry");
  spoken.clear();
  b::d_PlayerInit(&target,nullptr);
  b::d_PlayerInit(&target,nullptr);
  expect(spoken.size()==2&&spoken[0].starts_with(L"Rydia")&&spoken[1]==spoken[0],
         "reopening a retained ally target menu reads its ready selection again");
  b::d_SelectEnemy(&target,&enemies,0,nullptr);
 }
 {
  Node info,entity,body,renderer,open_wings,folded_wings;
  info.data=&entity;entity.data=&body;body.view=&renderer;body.data=&open_wings;
  enemy_a.data=&info;
  open_wings.name=L"MN_FF5_121_C00";folded_wings.name=L"MN_FF5_122_C00";
  expect(!b::read_focused_enemy_appearance(),"art reader stays closed during battle entry");
  frame::g_main_tid=GetCurrentThreadId();battle_art_ready=true;
  spoken.clear();
  visual_descriptions=false;
  expect(!b::read_focused_enemy_appearance()&&spoken.empty(),"descriptions Off suppresses the focused enemy appearance");
  visual_descriptions=true;
  expect(b::read_focused_enemy_appearance()&&spoken.back()==L"Enemy appearance mn_ff5_121_c00",
         "the selected unit's rendered sprite selects its appearance");
  body.data=&folded_wings;
  expect(b::read_focused_enemy_appearance()&&spoken.back()==L"Enemy appearance mn_ff5_122_c00",
         "a changed sprite is resolved on demand without requiring another focus event");
  renderer.visible=false;
  expect(!b::read_focused_enemy_appearance(),"a hidden enemy body has no readable art");
  renderer.visible=true;
  cursor.index=1;
  expect(!b::read_focused_enemy_appearance(),"a changed native cursor cannot read the previous enemy");
  cursor.index=0;
  enemies[0]=&enemy_b;
  expect(!b::read_focused_enemy_appearance(),"a reused row cannot read the old target");
  enemies[0]=&enemy_a;
  folded_wings.name=L"MN_FF5_999_C00";
  expect(!b::read_focused_enemy_appearance(),"a missing localization does not speak the internal art name");
  open_wings.name=L"MN_FF6_127_C00";
  folded_wings.name=L"MN_FF6_144_C00";
  body.data=&open_wings;
  expect(!b::read_focused_enemy_appearance(),"painting stays silent until its native reveal is observed");
  painting_art=300;
  expect(b::read_focused_enemy_appearance()&&spoken.back()==L"Enemy appearance mn_ff6_127_c00",
         "the visible painted form has its own appearance");
  body.data=&folded_wings;
  expect(!b::read_focused_enemy_appearance(),"material-hidden form cannot use its description");
  painting_art=317;
  expect(b::read_focused_enemy_appearance()&&spoken.back()==L"Enemy appearance mn_ff6_144_c00",
         "the apparition supplies its description after the native reveal");
  painting_art=0;
  folded_wings.name=L"MN_FF1_046_C00";
  expect(b::read_focused_enemy_appearance()&&spoken.back()==L"Enemy appearance mn_ff1_046_c00",
         "Garland has a separate description for his battle armor");
  {
   struct AnimatedEnemy {int status,job; const wchar_t* description;};
   const AnimatedEnemy animated[]={{33,21,L"Character appearance bc_ff6_p018"},
                                  {4,4,L"Character appearance bc_ff6_p004"},
                                  {12,12,L"Character appearance bc_ff6_p012"}};
   folded_wings.name=L"Idle_00";
   entity.type="BattlePlayerEntity";
   for(const auto& costume:animated){
    entity.state=costume.status;entity.index=costume.job;
    spoken.clear();
    input::global_hotkeys::handle_item_details_key();
    expect(spoken==std::vector<std::wstring>{costume.description},
           "I describes the live FFVI animated enemy costume even when two sprites share a pose name");
   }
   renderer.visible=false;
   expect(!b::read_focused_enemy_appearance(),"an animated enemy must also have a visible renderer");
   renderer.visible=true;
   entity.type="BattleEnemyEntity";
   expect(!b::read_focused_enemy_appearance(),"a pose name on an ordinary enemy does not identify an animated costume");
  }
  {
   fixture::game=::game::Id::FF4;
   enemy_a.enemy_id=target.enemy_id=138;
   enemy_b.enemy_id=137;
   List filtered{&enemy_a};
   List rooted{&enemy_b,&enemy_a};
   target.enemies=&rooted;
   folded_wings.name=L"MN_FF4_063_C01";
   b::d_ShowWindow(&target,true,nullptr);
   expect(!b::focused_enemy_unit(),"a newly opened target window starts without an inherited target");
   b::d_SelectEnemy(&target,&filtered,0,nullptr);
   queries::define("BattleMagicMenuState.IsActive",[]{return true;});
   detail_action.clear();
   spoken.clear();
   input::global_hotkeys::handle_item_details_key();
   expect(spoken.size()==1&&spoken.back()==L"Enemy appearance mn_ff4_063_c01"&&detail_action.empty(),
          "I describes the Giant Soldier indexed through FFIV's filtered list before the underlying spell detail");
   target.enemy_id=enemy_b.enemy_id;
   expect(!b::read_focused_enemy_appearance(),"a changed native selected ID vetoes the previous target");
   b::d_EnemyAll(&target,nullptr);
   input::global_hotkeys::handle_item_details_key();
   expect(detail_action=="BattleMagicPatches.AnnounceCurrentDescription","without a single target I still reads the spell detail");
   queries::define("BattleMagicMenuState.IsActive",[]{return false;});
   target.enemies=&enemies;
   fixture::game=::game::Id::FF6;
  }
  {
   fixture::game=::game::Id::FF5;
   constexpr std::array ids{389,387,390,388,511};
   constexpr std::array descriptions{L"Neo Exdeath appearance upper right",L"Neo Exdeath appearance center",
      L"Neo Exdeath appearance lower left",L"Neo Exdeath appearance lower right",L""};
   std::array<Node,5> victims,masters;
   Node composite;
   composite.name=L"MN_FF5_158_C00";
   List roster;
   for(int index=0;index<static_cast<int>(ids.size());++index){
    masters[index].index=ids[index];
    victims[index].monster_master=&masters[index];
    victims[index].enemy_id=index+1;
    victims[index].data=&info;
    victims[index].name=L"Neo Exdeath";
    roster.push_back(&victims[index]);
   }
   target.enemies=&roster;
   folded_wings.name=L"MN_FF5_999_C00";
   b::d_ShowWindow(&target,true,nullptr);
   for(int index=0;index<static_cast<int>(ids.size());++index){
    cursor.index=index;
    target.enemy_id=victims[index].enemy_id;
    b::d_SelectEnemy(&target,&roster,index,nullptr);
    spoken.clear();
    neo_exdeath_sprite=&composite;
    input::global_hotkeys::handle_item_details_key();
    const auto* expected=descriptions[index];
    expect(*expected ? spoken==std::vector<std::wstring>{expected} : spoken.empty(),
           "I describes each live Neo Exdeath region and leaves its invisible dummy silent");
   }
   cursor.index=0;
   target.enemy_id=victims[0].enemy_id;
   b::d_SelectEnemy(&target,&roster,0,nullptr);
   visual_descriptions=false;
   expect(!b::read_focused_enemy_appearance(),"descriptions Off suppresses a Neo Exdeath region");
   visual_descriptions=true;
   composite.name=L"MN_FF5_159_C00";
   expect(!b::read_focused_enemy_appearance(),"a different composite does not describe the selected region");
   composite.name=L"MN_FF5_158_C00";
   roster.erase(roster.begin());
   expect(!b::read_focused_enemy_appearance(),"a defeated region that leaves native focus cannot be read");
   cursor.index=0;
   target.enemy_id=victims[1].enemy_id;
   b::d_SelectEnemy(&target,&roster,0,nullptr);
   expect(b::read_focused_enemy_appearance()&&spoken.back()==descriptions[1],"a surviving region still describes its own part");
   neo_exdeath_sprite=nullptr;
   expect(!b::read_focused_enemy_appearance(),"no region is read once the shared body is hidden");
   target.enemies=&enemies;
   fixture::game=::game::Id::FF6;
  }
  {
   constexpr std::array heights{284,284,284,150,150,150,150,0,0};
   std::array<Node,9> victims,masters;
   Node effect_owner,effects,background,object,renderer,sprite;
   const int previous_cursor_index=cursor.index;
   const int previous_target_id=target.enemy_id;
   auto* previous_effect_owner=battle_plug.status;
   battle_plug.status=&effect_owner;
   effect_owner.data=&effects;
   effects.data=&background;
   background.data=&object;
   object.type="StatueBackground";
   object.fields["SpriteRenderer"]=&renderer;
   renderer.data=&sprite;
   sprite.name=L"BG_FF6_50";
   List roster;
   for (int index=0;index<static_cast<int>(victims.size());++index) {
    masters[index].index=344+index;
    victims[index].monster_master=&masters[index];
    victims[index].enemy_id=index+1;
    victims[index].data=&info;
    roster.push_back(&victims[index]);
   }
   target.enemies=&roster;
   b::d_ShowWindow(&target,true,nullptr);
   for (int index=0;index<static_cast<int>(victims.size());++index) {
    cursor.index=index;
    target.enemy_id=victims[index].enemy_id;
    b::d_SelectEnemy(&target,&roster,index,nullptr);
    object.state=heights[index];
    spoken.clear();
    input::global_hotkeys::handle_item_details_key();
    const auto expected=std::wstring(L"Statue target appearance ")+static_cast<wchar_t>(L'A'+index);
    expect(spoken==std::vector<std::wstring>{expected},"I describes the selected statue region on its own tier");
   }
   object.state=75;
   expect(!b::read_focused_enemy_appearance(),"a scrolling background cannot describe a hidden tier");
   object.state=0;
   renderer.visible=false;
   expect(!b::read_focused_enemy_appearance(),"a hidden background cannot provide a target description");
   renderer.visible=true;
   sprite.name=L"BG_FF6_49";
   expect(!b::read_focused_enemy_appearance(),"a different background cannot use the statue mapping");
   battle_plug.status=previous_effect_owner;
   cursor.index=previous_cursor_index;
   target.enemy_id=previous_target_id;
   target.enemies=&enemies;
  }
  b::d_EnemyAll(&target,nullptr);
  expect(!b::read_focused_enemy_appearance(),"All Enemies does not reuse a prior single target");
  enemy_a.data=nullptr;
  battle_art_ready=false;
 }
 for (auto title : {::game::Id::FF1, ::game::Id::FF2, ::game::Id::FF3, ::game::Id::FF4, ::game::Id::FF5, ::game::Id::FF6}) {
  fixture::game=title;
  enemy_a.enemy_id=target.enemy_id=138;
  b::d_ShowWindow(&target,true,nullptr);
  spoken.clear();
  b::d_SelectEnemy(&target,&enemies,0,nullptr);
  expect(b::focused_enemy_unit()==&enemy_a,"fresh native selection records its enemy in every title");
  b::d_SelectEnemy(&target,&enemies,0,nullptr);
  expect(spoken.size()==(title==::game::Id::FF6?1:2),"the native refresh speech guard stays exclusive to FFVI");
  b::d_ShowWindow(&target,false,nullptr);
  expect(!b::focused_enemy_unit(),"closing targeting releases the enemy in every title");
 }
 fixture::game=::game::Id::FF6;
 {
  fixture::game=::game::Id::FF5;frame::g_main_tid=GetCurrentThreadId();
  Node actor, info, entity, body, renderer, regular, aged, status, status_info, groups, addresses, cache;
  actor.name=L"Lenna";actor.data=&info;info.data=&entity;entity.data=&body;entity.state=25;
  body.data=&regular;body.view=&renderer;regular.name=aged.name=L"Default_00";
  battle_plug.data=&status;status.data=&status_info;List party{&actor};status_info.list=&party;
  groups.fields["bc_ff5_p003_j00_o"]=&addresses;
  addresses.fields["Default_00"]=ref::new_str(L"aged-address");cache.fields["aged-address"]=&aged;
  asset_addresses.data=&groups;loaded_sprites.data=&cache;sprite_cache_ready=true;
  spoken.clear();battle_art_ready=false;b::observe_ff5_old_appearance(&actor);
  battle_art_ready=true;frame::run_tick();
  expect(spoken.empty()&&!b::old_appearances[0].identity,"battle entry cannot arm an Old cue");
  b::observe_ff5_old_appearance(&actor);b::observe_ff5_old_appearance(&actor);
  frame::run_tick();
  expect(spoken.empty()&&!b::ff5_old_appearance_visible(&actor),"a normal sprite with the same pose name stays silent");
  body.data=&aged;renderer.visible=false;
  for(int i=0;i<3;++i)frame::run_tick();
  expect(spoken.empty()&&!b::ff5_old_appearance_visible(&actor),"loaded aging art on a hidden renderer stays silent");
  renderer.visible=true;
  for(int i=0;i<3;++i)frame::run_tick();
  expect(spoken==std::vector<std::wstring>{L"Lenna: Old"}&&b::ff5_old_appearance_visible(&actor),
         "the live aged sprite announces once and is available to manual status reads");
  b::observe_ff5_old_appearance(&actor);frame::run_tick();
  expect(spoken.size()==1,"a refresh of the same visible application stays silent");
  b::retire_ff5_old_appearance(&actor);b::observe_ff5_old_appearance(&actor);frame::run_tick();
  expect(spoken.size()==2,"a fresh appearance after removal can announce again");
  b::retire_ff5_old_appearance(&actor);b::observe_ff5_old_appearance(&actor);
  party.clear();frame::run_tick();b::reset_ff5_old_appearance();frame::run_tick();
  expect(spoken.size()==2,"retired or unrooted targets cannot publish a pending appearance");
  battle_plug.data=nullptr;sprite_cache_ready=false;battle_art_ready=false;spoken.clear();
  fixture::game=::game::Id::FF6;
 }
 {
  Node actor,info,entity,body,renderer,pose,weapon,weapon_renderer,loader,blade;
  actor.data=&info;info.data=&entity;entity.data=&body;body.data=&pose;body.view=&renderer;
  entity.state=1;entity.index=1;pose.name=L"Default_00";
  acting_art_unit=&actor;
  spoken.clear();
  b::announce_acting_character_appearance();
  expect(spoken.empty(),"acting character description is closed during battle entry");
  battle_art_ready=true;
  visual_descriptions=false;
  b::announce_acting_character_appearance();
  expect(spoken.empty(),"descriptions Off suppresses the acting character appearance");
  visual_descriptions=true;
  b::announce_acting_character_appearance();
  expect(spoken.size()==1&&spoken.back()==L"Character appearance bc_ff1_p001",
         "the native owner supplies the actor's current status and job for its described outfit");
  entity.index=7;
  b::announce_acting_character_appearance();
  expect(spoken.size()==2&&spoken.back()==L"Character appearance bc_ff1_p007",
         "the promoted job resolves its own visible outfit despite the unchanged pose key");
  renderer.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.size()==2,"an acting character whose body is hidden contributes no appearance");
  fixture::game=game::Id::FF1;
  renderer.visible=true;
  entity.use=&weapon;weapon.view=&weapon_renderer;weapon.data=&loader;
  weapon_renderer.data=&blade;blade.name=L"Default_00";loader.name=L"WP_FF1_SW02_C00";
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007 Weapon appearance wp_ff1_sw02_c00",
         "the rendered sword adds its own appearance in the same utterance");
  weapon_renderer.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007","a loaded but hidden sword is silent");
  weapon_renderer.visible=true;loader.name=L"WP_FF1_SW02_C01";
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007","different sword art without wording stays silent");
  fixture::game=game::Id::FF2;
  loader.name=L"WP_FF2_SW00_C00";
  entity.use=nullptr;entity.window=&weapon;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007 Weapon appearance wp_ff2_sw00_c00",
         "an actual rendered off-hand weapon uses its title's exact art key");
  entity.window=nullptr;
  fixture::game=game::Id::FF1;
  Node controller,effect;
  List effects{&effect};
  effect.index=83;controller.list=&effects;entity.status=&controller;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007 Status appearance effect 83",
         "a visible body overlay adds its exact art description");
  effect.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff1_p007","an attached hidden overlay contributes no wording");
  Node particles,particle_renderer,tint_effect,inspector,reaction,other_body;
  List particle_systems{&particles},targets{&body};
  particles.fields["Renderer"]=&particle_renderer;
  particle_renderer.type="ParticleSystemRenderer";
  particles.machine=true;
  effect.visible=true;effect.fields["Renderer"]=&particle_renderer;effect.list=&particle_systems;
  auto drawn=[&](Node& cue,int asset){int work=64;return b::status_effect_drawn(&cue,&body,asset,work);};
  expect(!drawn(effect,83),"an enabled particle renderer with zero particles proves no visual cue");
  particles.index=1;
  expect(drawn(effect,83),"active drawn particles are a qualified condition cue");
  particle_renderer.visible=false;
  expect(!drawn(effect,83),"particles outside the visible renderer cannot count");
  tint_effect.fields["Renderer"]=nullptr;
  tint_effect.fields["EffectReactionInspector"]=&inspector;
  inspector.data=&reaction;inspector.machine=true;inspector.state=13;reaction.list=&targets;
  expect(drawn(tint_effect,351),"the active Reflect color reaction has a drawn target without a prefab renderer");
  targets={&other_body};
  expect(!drawn(tint_effect,351),"the color reaction must own the same body");
  targets={&body};inspector.state=0;
  expect(!drawn(tint_effect,351),"a camera reaction cannot verify an enemy status");
  entity.status=nullptr;
  fixture::game=game::Id::FF6;
  entity.state=20;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00",
         "a native field costume reused as a battle body selects its battle description");
  Node armor,armor_mesh,armor_sprite,armor_renderer;
  armor.view=&armor_mesh;armor_mesh.data=&armor_sprite;armor_mesh.view=&armor_renderer;
  entity.eligible_players=&armor;entity.machine=true;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance body bc_ff6_p022",
         "the drawn walker supplements the drawn rider");
  renderer.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Status appearance body bc_ff6_p022","the walker alone is described while the rider is hidden");
  renderer.visible=true;armor_renderer.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a hidden walker cannot contribute a description");
  entity.machine=false;entity.eligible_players=nullptr;
  Node costume_groups,merchant_addresses,costume_cache,merchant;
  merchant.name=pose.name;
  costume_groups.fields["bc_ff6_p025"]=&merchant_addresses;
  merchant_addresses.fields["Default_00"]=ref::new_str(L"merchant-address");
  costume_cache.fields["merchant-address"]=&merchant;
  asset_addresses.data=&costume_groups;loaded_sprites.data=&costume_cache;
  sprite_cache_ready=true;
  Node shield, shield_renderer, shield_sprite, shield_addresses;
  shield_sprite.name=pose.name;
  shield.view=&shield_renderer;
  entity.items=&shield;
  costume_groups.fields["wp_ff6_sh00_c00"]=&shield_addresses;
  shield_addresses.fields["Default_00"]=ref::new_str(L"shield-address");
  costume_cache.fields["shield-address"]=&shield_sprite;
  shield_renderer.data=&shield_sprite;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Weapon appearance wp_ff6_sh00_c00",
         "the shield renderer supplies the exact currently displayed shield group");
  shield_renderer.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a hidden shield is silent");
  shield_renderer.visible=true;
  shield_renderer.data=&pose;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a different sprite with the same pose name cannot claim the cached shield or disguise");
  entity.items=nullptr;
  body.data=&merchant;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Status appearance body bc_ff6_p025","the exact rendered Merchant disguise uses its own description");
  costume_groups.fields.erase("bc_ff6_p025");
  costume_groups.fields["bc_ff6_p011"]=&merchant_addresses;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff6_p011","a Mog Suit using the regular Mog art shares its description");
  body.data=&pose;sprite_cache_ready=false;
  Node tint,tint_material,wrong_renderer;
  List functions{&tint};info.list=&functions;
  tint.type="ChangeSkinColorConditionFunctionBase";
  tint.machine=true;tint.view=&renderer;tint.use=&tint_material;tint_material.index=1;
  int appearance_work=64;
  expect(b::status_function_drawn(&tint,&entity,&body,10,appearance_work)&&
         !b::status_function_drawn(&tint,&entity,&body,34,appearance_work),
         "FFVI's drawn violet Poison tint does not also confirm Zombie");
  tint_material.index=5;
  expect(b::status_function_drawn(&tint,&entity,&body,34,appearance_work)&&
         !b::status_function_drawn(&tint,&entity,&body,10,appearance_work),
         "FFVI's drawn olive Zombie tint does not also confirm Poison");
  tint_material.index=1;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance skin violet","the visible body uses the active material palette");
  tint_material.index=0;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a restored neutral material produces no tint cue");
  tint.view=&wrong_renderer;tint_material.index=1;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","the same tint on a different renderer produces no cue");
  Node blink,copy,copy_renderer,doom,doom_view,ones,tens,two,five;
  blink.type="BlinkConditionFunction";
  blink.data=&copy;copy.view=&copy_renderer;
  doom.type="DoomConditionFunction";
  doom.status=&doom_view;doom_view.children={&ones,&tens};
  ones.data=&five;ones.index=1;five.name=L"Battle_Common_DamageNumber_5";
  tens.data=&two;tens.index=-1;two.name=L"Battle_Common_DamageNumber_2";
  functions.assign({&blink,&doom});
  for (int title = 1; title <= 6; ++title) {
      fixture::game = static_cast<game::Id>(title);
      expect(b::visible_doom_countdown(&doom)==L"25", "party status can decode both visible Doom digits in every title");
  }
  fixture::game = game::Id::FF6;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance blink Status appearance doom 25",
         "a drawn Blink copy and left-to-right Doom glyphs extend the visible description");
  renderer.visible=false;doom_view.visible=false;
  expect(b::visible_doom_countdown(&doom).empty(), "a hidden Doom view exposes no countdown");
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Status appearance blink","the visible Blink body remains available in an original-body gap");
  renderer.visible=true;copy_renderer.visible=false;doom_view.visible=true;tens.visible=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance doom 5","hidden copy and digit contribute no description");
  Node freeze,frozen_material;
  freeze.type="FreezeConditionFunction";
  frozen_material.index=2;frozen_material.machine=true;renderer.use=&frozen_material;
  functions.assign({&freeze});
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance freeze","the native Freeze shader contributes a visible cue");
  frozen_material.machine=false;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","the zero-weight Freeze material contributes no cue");
  Node float_condition;
  float_condition.type="LevitetoConditionFunction";
  float float_height=0.0f;
  entity.cursor=&float_height;
  functions.assign({&float_condition});
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a pending Float condition does not describe a grounded sprite");
  float_height=0.12f;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance float","the live Float position contributes one cue");
  functions.clear();
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","a stale movement offset has no live Float condition");
  entity.cursor=nullptr;
  Node vanish,vanish_material;
  vanish.type="VanishConditionFunction";
  vanish.use=&vanish_material;renderer.use=&vanish_material;
  vanish_material.state=3;
  functions.assign({&vanish});
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance hollow body",
         "the player Vanish shader removes the solid body fill");
  vanish_material.state=4;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance hollow body",
         "the Trance Vanish shader also removes the solid fill");
  vanish_material.state=0;vanish_material.machine=true;vanish_material.index=4;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00 Status appearance translucent body",
         "Vanish can instead blend the clear tint at half weight");
  vanish.use=&frozen_material;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance mo_ff6_n050_c00","the condition cannot report another body's material");
  Node translucent;
  translucent.type="TranslucentConditionFunction";
  vanish_material.index=3;
  functions.assign({&translucent});
  fixture::game=game::Id::FF4;entity.state=24;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff4_p001 Status appearance translucent body",
         "FFIV's separate half-alpha tint is visible on the current body");
  renderer.use=nullptr;
  info.list=nullptr;
  fixture::game=game::Id::FF4;
  entity.state=24;
  Node groups,addresses,completed,pig,same_pose;
  pig.name=pose.name;same_pose.name=pose.name;
  groups.fields["bc_ff4_p001_p"]=&addresses;
  addresses.fields["Default_00"]=ref::new_str(L"pig-address");
  completed.fields["pig-address"]=&pig;
  asset_addresses.data=&groups;loaded_sprites.data=&completed;
  sprite_cache_ready=true;body.data=&pig;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Status appearance body bc_ff4_p001_p","drawn Pig art replaces the ordinary costume");
  body.data=&same_pose;
  b::announce_acting_character_appearance();
  expect(spoken.back()==L"Character appearance bc_ff4_p001","loaded Pig art with the same pose name cannot override a different drawn sprite");
  sprite_cache_ready=false;asset_addresses.data=nullptr;loaded_sprites.data=nullptr;
  acting_art_unit=nullptr;
  battle_art_ready=false;
 }
 // FF4/FF5 Items may be command 5, not command 3. Native graphics own readiness.
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);Node item_ctl,item_view,root,item_row,row_view,icon,item_cursor;List rows{&item_row};
 item_ctl.fields["selectCursor"]=&item_cursor;item_ctl.view=&item_view;item_view.fields["rootObject"]=&root;item_ctl.fields["contentList"]=&rows;item_ctl.fields["displayDataList"]=&rows;item_row.view=&row_view;row_view.fields["IconTextView"]=&icon;icon.texts["nameText"]=L"Potion";row_view.texts["countText"]=L"1";item_view.texts["descriptionText"]=L"Restores HP.";item_cursor.parent=&item_row;
 b::item_original=&quantity;b::o_use_init=b::o_close=&phase;spoken.clear();b::g_command_turn_ready=false;b::g_command_reannounce_pending=false;b::item_select(&item_ctl,&item_cursor,0,nullptr);
 expect(spoken.size()==1&&spoken[0].find(L"Potion, 1")==0&&b::g_command_reannounce_pending&&b::g_command_turn_ready,"all-five rendered battle item entry arms command return regardless of command index");
 spoken.clear();b::o_use_init=&item_entry;on_item_init=[&]{root.visible=false;b::item_select(&item_ctl,&item_cursor,0,nullptr);root.visible=true;};b::d_use_init(&item_ctl,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Potion, 1")==0,"native Items entry reads its first focus once after enabling the root");on_item_init={};
 Node equip_parent,sword,shield,sword_view,shield_view,sword_icon,shield_icon,check;
 List gear{&sword,&shield};item_view.fields["equipParent"]=&equip_parent;item_ctl.fields["equipList"]=&gear;item_ctl.fields["equipContnetList"]=&gear;
 sword.view=&sword_view;shield.view=&shield_view;sword_view.fields["iconTextView"]=&sword_icon;shield_view.fields["iconTextView"]=&shield_icon;
 sword_icon.texts["nameText"]=L"Wing Sword";shield_icon.texts["nameText"]=L"Diamond Shield";sword_view.fields["equipedIcon"]=&check;shield_view.fields["equipedIcon"]=&check;
 item_view.texts["descriptionText"]=L"A light sword that is effective against flying enemies.";
 b::o_select_equip=&equip_select;b::o_use_equip_init=&item_entry;spoken.clear();
 on_item_init=[&]{b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);};b::d_use_equip_init(&item_ctl,nullptr);
 expect(spoken==std::vector<std::wstring>{L"Wing Sword, Equipped (1 of 2)"},"all-six equipment entry speaks its rendered selection once, ignoring the stale ordinary-item cursor parent");
 if(n==5){
  spoken.clear();
  on_item_init=[&]{
   sword_icon.texts["nameText"]=L"Stale equipped row";
   b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);
   expect(spoken.empty(),"FFV never publishes a row in the middle of native equipment entry");
   sword_icon.texts["nameText"]=L"Wing Sword";
   item_cursor.index=1;
  };
  b::d_use_equip_init(&item_ctl,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Wing Sword, Equipped (1 of 2)"},"FFV publishes the explicit native selection using the completed strip");
  on_item_init={};
 }
 spoken.clear();b::d_select_equip(&item_ctl,&item_cursor,1,0,nullptr);b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);
 expect(spoken==std::vector<std::wstring>({L"Diamond Shield, Equipped (2 of 2)",L"Wing Sword, Equipped (1 of 2)"}),"equipment navigation and deliberate return remain audible");
 spoken.clear();b::item_description_action();expect(spoken==std::vector<std::wstring>{item_view.texts["descriptionText"]},"I reads the current rendered equipped-item description");
 auto_detail=true;spoken.clear();b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Equipped: A light sword")!=std::wstring::npos,"Autodetail appends the actual displayed equipment description");auto_detail=false;
 spoken.clear();on_item_init=[&]{equip_parent.visible=false;b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);equip_parent.visible=true;};b::d_use_equip_init(&item_ctl,nullptr);expect(spoken.size()==1,"native equipment entry waits until its strip is enabled and then reads once");on_item_init={};
 check.visible=false;sword_view.texts["countText"]=L"2";spoken.clear();b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);expect(spoken[0]==L"Wing Sword, 2 (1 of 2)","only rendered equipment quantity and checkmark are spoken");
 sword_icon.visible=false;spoken.clear();b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);expect(spoken.empty(),"hidden equipment name never falls back to undisplayed item data");sword_icon.visible=true;
 spoken.clear();b::d_select_equip(&item_ctl,&item_cursor,2,0,nullptr);expect(spoken.empty(),"equipment index beyond the actual current list is rejected");
 Node gear_ctl,gear_view,gear_root,hand,hand_view,hand_root,hand_icon,offhand,offhand_view,offhand_root,offhand_icon,gear_cursor;
 List hands{&hand,&offhand};gear_ctl.view=&gear_view;gear_ctl.fields["contentList"]=&hands;gear_ctl.fields["selectCursor"]=&gear_cursor;
 gear_view.fields["rootObject"]=&gear_root;hand.view=&hand_view;offhand.view=&offhand_view;
 hand_view.fields["rootObject"]=&hand_root;offhand_view.fields["rootObject"]=&offhand_root;
 hand_view.fields["iconTextView"]=&hand_icon;offhand_view.fields["iconTextView"]=&offhand_icon;
 hand_view.texts={{"partsText",L"R. Hand"},{"dominantText",L"(Favored Hand)"},{"countText",L"99"}};
 offhand_view.texts={{"partsText",L"L. Hand"}};hand_icon.texts["nameText"]=L"Sun Blade";offhand_icon.texts["nameText"]=L"Aegis Shield";
 gear_view.texts["descriptionText"]=L"A sword touched by the sun's grace.";
 b::o_gear_select=&quantity;b::o_gear_init=&item_entry;b::o_gear_close=&phase;
 spoken.clear();on_item_init=[&]{b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);};b::d_gear_init(&gear_ctl,nullptr);on_item_init={};
 expect(spoken==std::vector<std::wstring>({L"R. Hand (Favored Hand): Sun Blade (1 of 2)"}),"all-six Tab slot entry reads hand qualification plus name once without a hidden inventory quantity");
 spoken.clear();b::d_gear_select(&gear_ctl,&gear_cursor,1,nullptr);b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);
 expect(spoken==std::vector<std::wstring>({L"L. Hand: Aegis Shield (2 of 2)",L"R. Hand (Favored Hand): Sun Blade (1 of 2)"}),"both slots and deliberate return retain exact displayed labels");
 spoken.clear();b::item_description_action();expect(spoken==std::vector<std::wstring>({gear_view.texts["descriptionText"]}),"I reads this battle hand-panel description instead of the old Items description");
 auto_detail=true;spoken.clear();b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);expect(spoken.size()==1&&spoken[0].find(gear_view.texts["descriptionText"])!=std::wstring::npos,"slot Autodetail follows displayed description");auto_detail=false;
 spoken.clear();on_item_init=[&]{gear_root.visible=false;b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);gear_root.visible=true;};b::d_gear_init(&gear_ctl,nullptr);on_item_init={};expect(spoken.size()==1,"battle slot entry after delayed root activation reads once");
 hand_root.visible=false;spoken.clear();b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);expect(spoken.empty(),"hidden hand row rejected");hand_root.visible=true;
 spoken.clear();b::d_gear_select(&gear_ctl,&gear_cursor,2,nullptr);expect(spoken.empty(),"battle hand index validates actual current list");
 // Native candidate selection reuses BattleItemInfomationController and its
 // rendered quantities. Closing the old slot owner must not clear that focus.
 icon.texts["nameText"]=L"Ice Brand";row_view.texts["countText"]=L"1";item_view.texts["descriptionText"]=L"A sword encrusted with ice.";
 item_cursor.index=0;spoken.clear();b::item_select(&item_ctl,&item_cursor,0,nullptr);b::d_gear_close(&gear_ctl,nullptr);
 expect(spoken.size()==1&&spoken[0].find(L"Ice Brand, 1")==0&&states[menu_state::BATTLE_ITEM],"candidate list quantity stays readable when old hand owner closes");
 spoken.clear();b::item_description_action();expect(spoken==std::vector<std::wstring>({L"A sword encrusted with ice."}),"candidate I reads only its visible description without adding absent stat panels");
 icon.texts["nameText"]=L"Potion";row_view.texts["countText"]=L"1";
 item_cursor.index=0;item_view.texts["descriptionText"]=L"Restores HP.";spoken.clear();b::item_select(&item_ctl,&item_cursor,0,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Potion, 1")==0,"returning to ordinary Items restores its actual row");
 if(n==2){
  std::vector<double> hand_samples;for(int j=0;j<2000;++j){spoken.clear();const auto start=std::chrono::steady_clock::now();b::d_gear_select(&gear_ctl,&gear_cursor,0,nullptr);hand_samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());expect(spoken.size()==1,"hand-slot detour publishes one usable row");}
  std::sort(hand_samples.begin(),hand_samples.end());std::printf("Battle hand slot capture-to-fake-speech: median %.3f us, p99 %.3f us, max %.3f us (fake native/output only)\n",hand_samples[1000],hand_samples[1980],hand_samples.back());
  // Comparable actual-detour capture-to-first-submission timing with fake
  // native fields/output; excludes real Unity, dispatch and audible latency.
  for(bool equipped:{false,true}){std::vector<double> samples;for(int j=0;j<2000;++j){spoken.clear();const auto start=std::chrono::steady_clock::now();if(equipped)b::d_select_equip(&item_ctl,&item_cursor,0,0,nullptr);else b::item_select(&item_ctl,&item_cursor,0,nullptr);samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());expect(spoken.size()==1,"bounded item callback publishes one usable row synchronously");}std::sort(samples.begin(),samples.end());std::printf("%s capture-to-fake-speech: median %.3f us, p99 %.3f us, max %.3f us (fake native/output only)\n",equipped?"Equipment":"Ordinary Items",samples[1000],samples[1980],samples.back());}
 }
 if(n==6){item_ctl.machine=true;item_ctl.fields["machineContentList"]=&rows;icon.texts["nameText"]=L"Auto Crossbow";row_view.texts["countText"].clear();spoken.clear();b::item_select(&item_ctl,&item_cursor,0,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Auto Crossbow")==0,"shared FF6 reader retains rendered Tools names without hidden item counts");}
 root.visible=false;spoken.clear();b::item_select(&item_ctl,&item_cursor,0,nullptr);expect(spoken.empty(),"hidden item teardown cannot steal command context");root.visible=true;b::d_close(&item_ctl,nullptr);expect(!states[menu_state::BATTLE_ITEM],"item close releases its menu context");
 }
 fixture::game=game::Id::FF6;
 b::reset_target_focus();spoken.clear();player_rendered=false;b::d_PlayerInit(&target,nullptr);frame::run_tick();expect(spoken.empty(),"ally entry waits for the displayed party row");player_rendered=true;frame::run_tick();for(int i=0;i<3;++i)frame::run_tick();expect(spoken.size()==1&&spoken[0].find(L"Rydia")==0,"delayed party rendering publishes the initially focused ally once");
 b::reset_target_focus();spoken.clear();b::d_PlayerInit(&target,nullptr);b::d_ShowWindow(&target,false,nullptr);spoken.clear();for(int i=0;i<12;++i)frame::run_tick();expect(spoken.empty(),"target close cancels initial-read continuations");
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);spoken.clear();b::command_reset_state();b::d_ShowWindow(&target,true,nullptr);b::d_PlayerInit(&target,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Rydia")==0,"shared single-ally entry is audible in every game");}
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);spoken.clear();b::d_EnemyAll(&target,nullptr);b::d_PlayerAll(&target,nullptr);b::d_All(&target,nullptr);expect(spoken==std::vector<std::wstring>{L"All enemies",L"All allies",L"All allies and enemies"},"all-six whole-side entry is audible with no cursor or movement callback");}
 expect(b::mEnemyAll.cls.games==game::kAll && b::mPlayerAll.cls.games==game::kAll,"group targeting hook registration covers all six games");
 fixture::game=game::Id::FF6;for(bool restricted:{false,true}){side_only=restricted;spoken.clear();b::d_SidePlayerAll(&target,nullptr);b::d_SideEnemyAll(&target,nullptr);expect(spoken==std::vector<std::wstring>{restricted?L"All allies on this side":L"All allies",restricted?L"All enemies on this side":L"All enemies"},"FF6 separate side-entry phases announce the actual selected group");}
 const int previous_range=target.state;
 side_only=false;
 for(int range:{4,13}){
  target.state=range;spoken.clear();b::d_EnemyAll(&target,nullptr);b::d_SideEnemyAll(&target,nullptr);
  expect(spoken==std::vector<std::wstring>{L"All enemies",L"All enemies"},"FF6 all-enemy and random-enemy ranges announce their shared native highlight in both layouts");
 }
 target.state=previous_range;
 // Real fields have distinct lifetimes: playerDataList is the last click/
 // SelectContent cache; TargetPlayerList owns this command's eligible targets.
 // Reproduce Giant's Gloves -> Strength Tonic without aliasing those fields.
 for(int n=1;n<=6;++n){
  fixture::game=static_cast<game::Id>(n);Node robyn,seren;robyn.name=L"Robyn";seren.name=L"Seren";
  List self{&robyn},current{&seren,&robyn},empty;
  const auto enter=[&]{b::d_ShowWindow(&target,false,nullptr);b::d_ShowWindow(&target,true,nullptr);spoken.clear();b::d_PlayerInit(&target,nullptr);};
  cursor.index=0;target.players=target.eligible_players=&self;enter();
  expect(spoken.size()==1&&spoken[0].find(L"Robyn")==0,"self-targeting item retains its actual initial ally");
  target.players=&self;target.eligible_players=&current;enter();
  expect(spoken.size()==1&&spoken[0].find(L"Seren")==0,"new item initial focus uses its current eligible list, never the previous self-target cache");
  spoken.clear();b::d_SelectPlayer(&target,&current,1,nullptr);b::d_SelectPlayer(&target,&current,0,nullptr);
  expect(spoken.size()==2&&spoken[0].find(L"Robyn")==0&&spoken[1].find(L"Seren")==0,"correct target movement and deliberate backtracking remain audible");
  target.players=&current;target.eligible_players=&self;enter();
  expect(spoken.size()==1&&spoken[0].find(L"Robyn")==0,"filtered self-target list also overrides an older full-party cache");
  target.players=&self;target.eligible_players=&empty;enter();frame::run_tick();
  expect(spoken.empty(),"unready current targets cannot fall back to a stale nonempty cache");
  target.eligible_players=&current;frame::run_tick();
  expect(spoken.size()==1&&spoken[0].find(L"Seren")==0,"existing bounded native-entry retry reads the new ready target once");
  target.players=&current;target.eligible_players=&self;cursor.index=1;enter();
  expect(spoken.empty(),"index outside the current filtered list cannot index a stale longer list");
  cursor.index=0;frame::run_tick();expect(spoken.size()==1&&spoken[0].find(L"Robyn")==0,"ready current cursor completes the bounded initial read");
  b::o_PlayerInit=+[](void* p,const void*){++fixture::original_calls;auto* node=static_cast<fixture::Node*>(p);ffpr::battle::d_SelectPlayer(p,node->eligible_players,static_cast<fixture::Node*>(node->cursor)->index,nullptr);};
  target.players=&self;target.eligible_players=&current;enter();
  expect(spoken.size()==1&&spoken[0].find(L"Seren")==0,"native SelectContent during entry remains authoritative and is not announced twice");
  b::o_PlayerInit=&phase;b::d_ShowWindow(&target,false,nullptr);
  if(n==6){
   b::o_SideAttackPlayerInit=b::o_EnemySideAttackPlayerInit=&phase;
   for(auto initial:{&b::d_SideAttackPlayerInit,&b::d_EnemySideAttackPlayerInit}){
    target.players=&self;target.eligible_players=&current;b::d_ShowWindow(&target,true,nullptr);spoken.clear();initial(&target,nullptr);
    expect(spoken.size()==1&&spoken[0].find(L"Seren")==0,"FF6 side-attack single-ally entries use the same current native eligible list");
    b::d_ShowWindow(&target,false,nullptr);
   }
  }
 }
 target.players=target.eligible_players=&allies;cursor.index=0;
 List oversized(65,&enemy_a);spoken.clear();expect(!b::announce_enemy_target(&oversized,0)&&spoken.empty(),"oversized target snapshot is rejected without partial speech");
 b::o_SelectContent=&quantity;b::o_ShowUseSelect=&show_quantity;
 Node spell,spell_view,spell_icon,owned,magic_cursor,magic;spell.data=&owned;spell.view=&spell_view;owned.name=L"Cura";spell_view.fields["iconText"]=&spell_icon;spell_icon.texts["nameText"]=L"Cura";spell_view.texts={{"fixText",L"MP"},{"valueText",L"9"}};magic.view=&magic;List spells{&spell};magic.list=&spells;
 for(int n:{4,5}){fixture::game=static_cast<game::Id>(n);spoken.clear();b::command_reset_state();b::d_ShowWindow(&target,false,nullptr);b::d_ShowUseSelect(&magic,nullptr,nullptr,nullptr,nullptr,nullptr);b::d_SelectContent(&magic,&magic_cursor,0,nullptr);expect(b::g_command_turn_ready&&menu_state::is_active(menu_state::BATTLE_MAGIC),"quantity list restores command input ownership after target teardown");b::d_SetCursor(&command,0,nullptr);frame::run_tick();expect(spoken.size()==2&&spoken.back().find(L"Attack")==0,"FF4/FF5 magic cancel-return announces focused battle command");
 b::d_ShowUseSelect(&magic,nullptr,nullptr,nullptr,nullptr,nullptr);b::d_SelectContent(&magic,&magic_cursor,0,nullptr);expect(spoken.back().find(L"Cura, MP 9")==0,"spell list reopen reads displayed native cost and first focus");}
 namespace fm=ffpr::ff3;fixture::game=game::Id::FF3;
 Node field_window,field_list,field_cursor,poisona,poisona_view;List field_spells{&poisona};field_window.list=&field_list;field_list.window=&field_window;field_list.list=&field_spells;field_list.cursor=&field_cursor;poisona.data=&owned;poisona.view=&poisona_view;
 fm::o_UseListInit=fm::o_WindowUpdate=&phase;fm::o_ListSetCursor=&spell_cursor;
 menu_state::reset(menu_state::MAGIC_MENU);spoken.clear();fm::d_ListSetCursor(&field_list,&field_cursor,false,0,nullptr);expect(spoken.empty(),"native list cursor before focus does not speak during pre-entry");
 fm::d_UseListInit(&field_window,nullptr);field_window.state=1;fm::d_WindowUpdate(&field_window,nullptr);expect(spoken.empty()&&fm::g_pending_spell_window,"initial spell waits for native rendered row readiness");
 poisona_view.texts["spell"]=L"Poisona, Lv. 1, MP 25/25";fm::d_WindowUpdate(&field_window,nullptr);fm::d_WindowUpdate(&field_window,nullptr);expect(spoken.size()==1&&spoken[0].find(L"Poisona, Lv. 1, MP 25/25")==0,"FF3 Use entry speaks its first ready spell exactly once");
 poisona.fields["graySpellName"]=&poisona_view;spoken.clear();
 fm::d_ListSetCursor(&field_list,&field_cursor,false,0,nullptr);
 expect(spoken==std::vector<std::wstring>{L"Poisona, Lv. 1, MP 25/25, Unavailable (1 of 1)"},"FF3 unavailable spell keeps the name, level and charges");
 poisona.fields.erase("graySpellName");
 fm::g_pending_spell_window=&field_window;fm::on_set_next_state(&field_window,7);spoken.clear();fm::d_WindowUpdate(&field_window,nullptr);expect(spoken.empty()&&!fm::g_pending_spell_window,"command return cancels pending spell read");
 fm::g_pending_spell_window=&field_window;fm::on_set_next_state(&field_window,2);field_window.state=2;fm::d_WindowUpdate(&field_window,nullptr);expect(spoken.empty()&&!fm::g_pending_spell_window,"spell target entry cancels pending list speech before the target owns focus");
 Node empty_first,terra,terra_view,target_cursor,field_use;empty_first.visible=false;terra.data=&ally;terra.view=&terra_view;terra_view.texts["nameText"]=L"Terra";List field_members{&empty_first,&terra};field_use.list=&field_members;target_cursor.parent=&terra;field_window.use=&field_use;field_use.cursor=&target_cursor;
 menu_state::set_active(menu_state::MAGIC_MENU,true);spoken.clear();fm::on_use_set_cursor(&field_use,&target_cursor);fm::on_use_set_cursor(&field_use,&target_cursor);expect(spoken==std::vector<std::wstring>{L"Terra (1 of 1)",L"Terra (1 of 1)"},"compacted field target is read from native cursor parent and deliberate arrows repeat it");

 // Learn exit rebuilds both old spell/tome previews before publishing Command7.
 Node tome;List tomes{&tome};tome.name=L"Blind";field_list.items=&tomes;
 fm::o_CommandInit=&field_phase;field_window.state=3;menu_state::set_active(menu_state::MAGIC_MENU,true);spoken.clear();
 fixture::on_field_phase=[&]{fm::on_list_set_cursor(&field_list,&field_cursor);fm::on_use_set_cursor(&field_use,&target_cursor);};
 fm::d_CommandInit(&field_window,nullptr);fixture::on_field_phase={};expect(spoken.empty()&&!fm::spell_list_active()&&!fm::g_pending_spell_window,"Learn -> command retires both outgoing preview readers before native rebuild");
 for(int state:{0,2,5,7,8,9,10,11}) {field_window.state=state;menu_state::set_active(menu_state::MAGIC_MENU,true);spoken.clear();fm::on_list_set_cursor(&field_list,&field_cursor);expect(spoken.empty(),"command, character picker, popup and closed states cannot fall back to cached spell/tome lists");}
 for(int state:{1,4,6}) {field_window.state=state;menu_state::set_active(menu_state::MAGIC_MENU,true);fixture::guard.clear();spoken.clear();fm::on_list_set_cursor(&field_list,&field_cursor);expect(spoken.size()==1&&spoken[0].find(L"Poisona")==0,"Use/Remove/Forget still read their actual focused spell rows");}
 field_window.state=3;menu_state::set_active(menu_state::MAGIC_MENU,true);fixture::guard.clear();spoken.clear();fm::on_list_set_cursor(&field_list,&field_cursor);expect(spoken==std::vector<std::wstring>{L"Blind (1 of 1)"},"Learn reads the focused tome only in its native list phase");
 // Actual Exchange5 uses useController's three character rows, not the hidden
 // spell grid. Its native Init sets focus twice before the state is published.
 Node exchange_rows[3],exchange_views[3],exchange_data[3],source_status,source_view;
 List exchange_members;const wchar_t* exchange_names[]={L"Corrad, HP 2510/2510",L"Rae, HP 2376/2376",L"Robyn, HP 1881/1881"};
 for(int i=0;i<3;++i){exchange_rows[i].data=&exchange_data[i];exchange_rows[i].view=&exchange_views[i];exchange_views[i].texts["nameText"]=exchange_names[i];exchange_members.push_back(&exchange_rows[i]);}
 field_use.list=&exchange_members;field_window.status=&source_status;source_status.view=&source_view;
 source_view.texts={{"nameText",L"Ryco, HP 1818/1818"},{"jobNameText",L"Summoner"}};
 fm::o_ExchangeInit=&field_phase;fm::o_UseSetCursor=&use_target_cursor;spoken.clear();fixture::guard.clear();field_window.state=7;
 fixture::on_field_phase=[&]{target_cursor.index=0;target_cursor.parent=&exchange_rows[0];fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);};
 fm::d_ExchangeInit(&field_window,nullptr);fixture::on_field_phase={};expect(spoken.empty(),"Exchange native intermediate focus cannot speak before entry settles");
 field_window.state=5;fm::d_WindowUpdate(&field_window,nullptr);fm::d_WindowUpdate(&field_window,nullptr);
 expect(spoken==std::vector<std::wstring>{L"Exchange: Ryco, HP 1818/1818, Summoner. Corrad, HP 2510/2510 (1 of 3)"},"Exchange entry reads rendered source and focused recipient once");
 spoken.clear();for(int index:{1,2,1,0,0}){target_cursor.index=index;target_cursor.parent=&exchange_rows[index];fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);}
 expect(spoken.size()==5&&spoken[0]==L"Rae, HP 2376/2376 (2 of 3)"&&spoken[1]==L"Robyn, HP 1881/1881 (3 of 3)"&&spoken[3]==spoken[4],"Exchange arrows read the actual recipient and deliberate repeats remain audible");
 spoken.clear();fm::d_ExchangeInit(&field_window,nullptr);source_view.texts["nameText"]=L"Robyn, HP 1881/1881";target_cursor.index=1;target_cursor.parent=&exchange_rows[1];fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);fm::d_WindowUpdate(&field_window,nullptr);
 expect(spoken.size()==1&&spoken[0].starts_with(L"Exchange: Robyn, HP 1881/1881"),"source-character reentry reads the updated header and native cursor fulfils pending entry");
 spoken.clear();Node foreign_use;foreign_use.list=&exchange_members;foreign_use.cursor=&target_cursor;fm::d_UseSetCursor(&foreign_use,&target_cursor,nullptr);
 field_use.visible=false;fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);field_use.visible=true;
 target_cursor.visible=false;fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);target_cursor.visible=true;
 for(int state:{0,1,3,4,6,7,8,9,10,11}){field_window.state=state;fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);}
 expect(spoken.empty(),"foreign, hidden and inactive Exchange cursors cannot read retained rows");
 field_window.state=5;fm::d_ExchangeInit(&field_window,nullptr);source_view.texts["nameText"].clear();spoken.clear();fm::d_WindowUpdate(&field_window,nullptr);
 expect(spoken.empty()&&fm::g_pending_spell_window,"Exchange waits for its visible source header");
 for(int i=0;i<12;++i)fm::d_WindowUpdate(&field_window,nullptr);expect(!fm::g_pending_spell_window&&spoken.empty(),"unready Exchange observation remains bounded to the existing entry event");
 source_view.texts["nameText"]=L"Ryco";fm::d_ExchangeInit(&field_window,nullptr);fm::on_set_next_state(&field_window,7);field_window.state=7;fm::d_WindowUpdate(&field_window,nullptr);expect(spoken.empty(),"Exchange cancel retires pending focus before command return");
 std::vector<double> exchange_times;const int exchange_originals=original_calls;
 for(int episode=0;episode<1000;++episode){
  spoken.clear();const auto begin=std::chrono::steady_clock::now();
  field_window.state=7;fm::d_ExchangeInit(&field_window,nullptr);field_window.state=5;fm::d_WindowUpdate(&field_window,nullptr);
  for(int index=0;index<3;++index){target_cursor.index=index;target_cursor.parent=&exchange_rows[index];fm::d_UseSetCursor(&field_use,&target_cursor,nullptr);}
  fm::on_set_next_state(&field_window,7);field_window.state=7;fm::d_WindowUpdate(&field_window,nullptr);
  exchange_times.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());
 }
 expect(original_calls-exchange_originals==6000,"Exchange episode preserves every original entry, update and cursor call");
 std::sort(exchange_times.begin(),exchange_times.end());
 std::printf("Exchange full entry/three arrows/cancel capture-to-fake-speech: median %.3f us, p99 %.3f us, max %.3f us (fake native/output only)\n",exchange_times[500],exchange_times[990],exchange_times.back());
 fm::o_WindowSetActive=&show;field_window.state=2;menu_state::set_active(menu_state::MAGIC_MENU,true);spoken.clear();fm::d_WindowSetActive(&field_window,false,nullptr);fm::on_use_set_cursor(&field_use,&target_cursor);expect(spoken.empty(),"closed character target cannot announce a stale character row");
 namespace f2=ffpr::ff2;Node target_window,target_list,target_cursor2,target_data[4],target_views[4],target_rows[4];List target_contents;
 {
  Node ability, spell;ability.name=L"Cure";spell.fields["graySpellName"]=&spell;
  dedup::reset(f2::kCtxSpell);spoken.clear();f2::announce_spell(&ability,&spell,0,1);
  expect(spoken==std::vector<std::wstring>{L"Cure lv1, Unavailable (1 of 1)"},"FF2 appends the same unavailable label to the focused spell");
 }
 target_window.state=2;target_window.view=&target_window;owners["AbilityWindowController"]=&target_window;target_cursor2.parent=&target_rows[0];
 const wchar_t* target_names[]={L"Firion",L"Maria",L"Guy",L"Leon"};for(int i=0;i<4;++i){target_data[i].name=target_names[i];target_rows[i].data=&target_data[i];target_rows[i].view=&target_views[i];target_views[i].texts["nameText"]=target_names[i];target_contents.push_back(&target_rows[i]);}
 target_list.list=&target_contents;f2::o_UseSetCursor=&use_target_cursor;cursor_row_first=true;spoken.clear();
 for(int state:{2,8}){target_window.state=state;for(int index:{0,1,2,3,2,1,0}){target_cursor2.index=index;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);}}
 expect(spoken.size()==14,"FF2 target cursor reads every actual row in both target states, including backtracking");
 for(int state:{2,8})for(int index=0;index<4;++index){const size_t n=(state==2?0:7)+index;expect(spoken[n]==std::wstring(target_names[index])+L" ("+std::to_wstring(index+1)+L" of 4)","FF2 target cursor selects the row at native cursor.Index despite first-row ancestry");}
 target_window.state=2;spoken.clear();target_cursor2.index=-1;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_cursor2.index=4;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);
 target_cursor2.index=1;target_views[1].visible=false;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_views[1].visible=true;
 target_cursor2.index=1;target_rows[1].data=nullptr;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_rows[1].data=&target_data[1];
 target_cursor2.index=1;target_views[1].texts["nameText"].clear();f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_views[1].texts["nameText"]=target_names[1];
 target_cursor2.index=2;target_contents[2]=nullptr;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_contents[2]=&target_rows[2];
 target_cursor2.index=0;target_list.visible=false;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_list.visible=true;
 target_window.state=1;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_window.state=2;
 List too_many(10,&target_rows[0]);target_list.list=&too_many;target_cursor2.index=0;f2::d_UseSetCursor(&target_list,&target_cursor2,nullptr);target_list.list=&target_contents;
 expect(spoken.empty(),"FF2 target cursor stays silent for hidden, invalid, out-of-range, hole and oversized-party rows");cursor_row_first=false;
 namespace form=ffpr::ff6;Node empty_slot;empty_slot.view=&empty_slot;List formation{&empty_slot,&terra,&empty_slot,&empty_slot};target_cursor.parent=&empty_slot;spoken.clear();form::on_select_content(&formation,2,&target_cursor);form::on_select_content(&formation,3,&target_cursor);expect(spoken==std::vector<std::wstring>{L"Empty",L"Empty"},"consecutive highlighted empty formation slots are distinct audible events");
 Node save,save_view,save_data,cecil,tellah;save.view=&save_view;cecil.name=L"Cecil";tellah.name=L"Tellah";List saved_party{&cecil,nullptr,&tellah};save_data.list=&saved_party;
 save_view.texts={{"slotNameText",L"Quick Save"},{"areaNameText",L"Underground Waterway"},{"floorNameText",L"South Entrance"},{"charaNameText",L"Cecil"},{"fixedLevelText",L"Lv."},{"levelText",L"12"},{"timeStampDate",L"03/02/2026"},{"timeStampTime",L"13:58"},{"fixedTimeText",L"Time"},{"hourText",L"03"},{"timeSeparateText",L":"},{"minuteText",L"03"}};
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);auto value=ffpr::system::read_from_controller(&save,&save_data,1);expect(value==L"Quick Save, 03/02/2026, 13:58, Cecil, Lv. 12, Underground Waterway, South Entrance, Time 03:03. Party: Cecil, Tellah","all-six save slot reader preserves displayed fields and full-party exception across holes");}
 save_view.texts["emptyText"]=L"Save data is corrupted.";expect(ffpr::system::read_from_controller(&save,&save_data,0)==L"Quick Save: Save data is corrupted.","corrupted save row excludes stale hidden details and party");save_view.texts.erase("emptyText");save_view.texts.erase("charaNameText");save_view.texts.erase("levelText");auto slot=ffpr::system::read_from_controller(&save,&save_data,1);expect(slot.find(L"Lv.")==slot.npos&&slot.find(L"Underground Waterway")!=slot.npos,"missing rendered leader and level do not hide quicksave location or invent values");
 Node choice,choice_cursor,choice_row,choice_view;List choices{&choice_row};choice.cursor=&choice_cursor;choice.list=&choices;choice_row.view=&choice_view;choice_view.texts["text"]=L"Take the wheel";
 ffpr::dialogue::g_select.installed=true;ffpr::dialogue::o_select_show=[](void*,int32_t,const void*){};ffpr::dialogue::o_select_close=&phase;spoken.clear();ffpr::dialogue::d_select_show(&choice,0,nullptr);frame::run_tick();expect(spoken.size()==1&&spoken[0].find(L"Take the wheel")==0,"native dialogue choice announces default focus after text population");spoken.clear();ffpr::dialogue::d_select_show(&choice,0,nullptr);ffpr::dialogue::d_select_close(&choice,nullptr);frame::run_tick();expect(spoken.empty(),"choice close cancels pending initial focus");
 ffpr::dialogue::choice_install();
 ffpr::dialogue::g_select.installed=true;
 expect(!queries::is("MessageChoice.IsOpen"),"native choice starts closed");
 for(auto boundary:{events::Kind::MapChanging,events::Kind::BattleEntering,events::Kind::TitleScreen}) {
  spoken.clear();ffpr::dialogue::d_select_show(&choice,0,nullptr);
  expect(queries::is("MessageChoice.IsOpen"),"actual native Show publishes only its owned open flag");
  events::fire(boundary);frame::run_tick();
  expect(!queries::is("MessageChoice.IsOpen")&&spoken.empty(),"map/battle/title boundary retires the choice and stale initial speech without a native read");
 }
 ffpr::dialogue::d_select_show(&choice,0,nullptr);events::fire(events::Kind::SceneLoaded);
 expect(queries::is("MessageChoice.IsOpen"),"unrelated additive scene load preserves native choice ownership");
 ffpr::dialogue::d_select_close(&choice,nullptr);expect(!queries::is("MessageChoice.IsOpen"),"actual native Close retires choice ownership");
 {
     b::o_SetCommandData=+[](void*,void*,void*,void*,const void*){};
     fixture::Node actor,owner;actor.name=L"Maria";actor.index=7;
     for(int n=1;n<=6;++n)for(bool enabled:{false,true}) {
         fixture::game=static_cast<game::Id>(n);fixture::interrupt_turn=enabled;fixture::opening_turn=false;
         b::command_reset_state();dedup::reset(b::kTurnCtx);fixture::spoken.clear();fixture::interruptions.clear();
         fixture::command_data_ready(&owner,&actor,nullptr,nullptr,nullptr);
         expect(fixture::spoken.size()==1&&fixture::interruptions.back()==enabled,
             "all-six automatic turn announcement follows saved interrupt preference without being disabled");
         dedup::reset(b::kTurnCtx);fixture::opening_turn=true;fixture::interruptions.clear();
         fixture::command_data_ready(&owner,&actor,nullptr,nullptr,nullptr);
         expect(!fixture::interruptions.empty()&&!fixture::interruptions.back(),"opening turn preserves roster speech in both preference states");
     }
     fixture::opening_turn=false;fixture::interrupt_turn=true;
     const auto previous_commit=b::o_CommandCommit;b::o_CommandCommit=+[](void*,void*,const void*){};
     for(int n=1;n<=6;++n) {
         fixture::game=static_cast<game::Id>(n);b::command_reset_state();fixture::spoken.clear();
         fixture::command_data_ready(&owner,&actor,nullptr,nullptr,nullptr);
         menu_state::set_active(menu_state::BATTLE_COMMAND,false);menu_state::set_active(menu_state::BATTLE_MAGIC,true);
         fixture::command_data_ready(&owner,&actor,nullptr,nullptr,nullptr);
         expect(fixture::spoken.size()==1&&menu_state::is_active(menu_state::BATTLE_COMMAND)&&!menu_state::is_active(menu_state::BATTLE_MAGIC),
             "same-episode native command reentry restores ownership without another turn announcement");
         b::d_CommandCommit(&owner,nullptr,nullptr);
         fixture::command_data_ready(&owner,&actor,nullptr,nullptr,nullptr);
         expect(fixture::spoken==std::vector<std::wstring>({L"Maria's turn",L"Maria's turn"}),
             "all-six consecutive ready turns of the same character announce after accepted command");
     }
     b::o_CommandCommit=previous_commit;
     for(int n:{4,5,6}) {
         fixture::game=static_cast<game::Id>(n);b::command_reset_state();fixture::states.clear();fixture::spoken.clear();owner.data=&actor;
         ffpr::battle::d_SetCommandData(&owner,&actor,nullptr,nullptr,nullptr);
         expect(fixture::spoken.empty()&&!b::g_command_turn_ready,"ATB data preparation does not announce an input turn before native command readiness");
         Node actual_command,actual_actor,info,ready_content,ready_attack,ready_cursor;actual_actor.name=L"Rydia";actual_actor.index=8;
         ready_attack.name=L"Attack";ready_content.data=&ready_attack;List ready_list{&ready_content};
         actual_command.data=&actual_actor;actual_command.list=&ready_list;actual_command.cursor=&ready_cursor;info.window=&actual_command;
         const auto previous_ready=b::o_CommandSelectInit;
         b::o_CommandSelectInit=+[](void* owner,const void* mi){++fixture::ready_original_calls;ffpr::battle::d_SetCursor(static_cast<Node*>(owner)->window,0,mi);};
         const auto native_before=fixture::ready_original_calls;
         b::d_CommandSelectInit(&info,nullptr);
         expect(fixture::spoken==std::vector<std::wstring>({L"Rydia's turn",L"Attack (1 of 1)"})&&b::g_command_turn_ready&&
                fixture::owners["BattleCommandSelectController"]==&actual_command,
                "ATB native input entry announces its actual rooted actor then ready focus, even when the original sets its cursor before admission");
         expect(fixture::ready_original_calls==native_before+1,"ATB input-ready detour always invokes its native original once");
         fixture::battle_active=false;fixture::spoken.clear();b::command_reset_state();b::d_CommandSelectInit(&info,nullptr);
         expect(fixture::spoken.empty()&&!b::g_command_turn_ready&&fixture::ready_original_calls==native_before+2,
                "inactive battle input entry preserves native original and cannot reopen mod turn ownership");
         fixture::battle_active=true;
         b::command_reset_state();fixture::spoken.clear();List malformed_commands(65,&ready_content);actual_command.list=&malformed_commands;
         b::d_CommandSelectInit(&info,nullptr);
         expect(fixture::spoken==std::vector<std::wstring>{L"Rydia's turn"},"oversized command collections cannot add unbounded initial-focus work");
         b::command_reset_state();fixture::spoken.clear();actual_command.list=&ready_list;ready_content.visible=false;
         b::d_CommandSelectInit(&info,nullptr);
         expect(fixture::spoken==std::vector<std::wstring>{L"Rydia's turn"},"ATB ready focus cannot disclose an inactive previous-page command");ready_content.visible=true;
         b::o_CommandSelectInit=previous_ready;
     }
 }
 // Target announcements preserve the status supplied by the shared rendered party reader.
 for(int n=1;n<=6;++n) {
  fixture::game=static_cast<game::Id>(n);b::command_reset_state();spoken.clear();Node status_target;status_target.name=L"Maria, Amnesia";List status_targets{&status_target};
  expect(b::announce_player_target(&status_targets,0)&&spoken.size()==1&&spoken[0].find(L"Amnesia")!=std::wstring::npos,"all-six status-item targeting retains the displayed condition name");
 }
 // Return14 ends native battle ownership before live Unity views are destroyed.
 // Replay late cursor/data/target producers and already-pending frame work.
 b::o_SetCommandData=+[](void*,void*,void*,void*,const void*){++fixture::original_calls;};
 for(int n=1;n<=6;++n) {
  fixture::game=static_cast<game::Id>(n);battle_active=true;states.clear();
  b::command_reset_state();b::clear_cached_target_controller();spoken.clear();
  Node actor;actor.name=L"Corrad";actor.index=1;
  fixture::command_data_ready(&command,&actor,nullptr,nullptr,nullptr);
  b::d_SetCursor(&command,0,nullptr);
  expect(spoken.size()==2&&spoken.back().starts_with(L"Attack"),"all-six live turn and command speech remain available");
  spoken.clear();b::notify_command_submenu_active();b::d_SetCursor(&command,0,nullptr);frame::run_tick();
  expect(spoken.size()==1&&spoken[0].starts_with(L"Attack"),"ordinary submenu cancel still reads focused command");
  spoken.clear();b::notify_command_submenu_active();b::d_SetCursor(&command,0,nullptr);
  battle_active=false;states.clear();frame::run_tick();
  expect(spoken.empty()&&!menu_state::is_active(menu_state::BATTLE_COMMAND),"pending cancel read stays silent after Return14");
  b::command_reset_state();b::clear_cached_target_controller();
  const int before=original_calls;
  fixture::command_data_ready(&command,&actor,nullptr,nullptr,nullptr);b::d_SetCursor(&command,0,nullptr);
  b::notify_command_submenu_active();b::d_SelectPlayer(&target,&allies,0,nullptr);
  b::d_SelectEnemy(&target,&enemies,0,nullptr);b::d_PlayerAll(&target,nullptr);
  b::d_EnemyAll(&target,nullptr);b::d_All(&target,nullptr);b::d_ShowWindow(&target,true,nullptr);
  b::begin_initial_target_read(&target,true);frame::run_tick();
  expect(original_calls==before+8,"title-return guards never suppress the native original operations");
  expect(spoken.empty()&&!b::g_command_turn_ready&&!b::g_command_reannounce_pending&&
         !menu_state::is_active(menu_state::BATTLE_COMMAND)&&!menu_state::is_active(menu_state::BATTLE_TARGET),
         "late command/target callbacks cannot speak or resurrect battle ownership during title load");
  battle_active=true;states.clear();b::command_reset_state();spoken.clear();
  fixture::command_data_ready(&command,&actor,nullptr,nullptr,nullptr);b::d_SetCursor(&command,0,nullptr);
  expect(spoken.size()==2&&spoken.back().starts_with(L"Attack"),"next real battle starts normally after title-return teardown");
 }
 std::printf("Battle/field magic, save rows, formation and choice focus: %d failures\n",failures);return failures?1:0;
}
