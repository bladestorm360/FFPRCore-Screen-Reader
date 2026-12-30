// check-sources: text.cpp json.cpp battle/scan_feedback.cpp
// Actual damage, condition-add and special-effect producers; no game is run.
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <cstddef>
#include <chrono>
#include <fstream>
#include <tuple>
#include "../src/core/json.h"
#include "../src/core/battle/battle_message.cpp"
#include "../src/core/battle/special_feedback.cpp"
#include "../src/core/battle/stat_feedback.cpp"
#include "../src/core/battle/action_effects.cpp"
#include "../src/core/condition_labels.h"
namespace fixture {
struct Node {void* functions=nullptr;void* act=nullptr;void* targets=nullptr;void* actor=nullptr;void* after_results=nullptr;void* temporary=nullptr;void* modifiers=nullptr;std::array<int32_t,29> temporary_values{},base_values{};int value=0,type=0,id=0,sibling_type=0,hp=10;std::wstring name,kind;std::vector<void*> conditions;void* abilities=nullptr;void* command=nullptr;int continuous=0;};
using List=std::vector<void*>;using Dict=std::vector<std::pair<void*,void*>>;
std::vector<std::wstring> spoken;std::vector<std::function<void()>> work;
int speech_interrupts=0;
bool record_battle_logs=false;
std::vector<std::string> battle_logs;
std::vector<frame::Task> native_posts;std::vector<frame::Step> admission_retries;bool background_busy=false;
std::vector<frame::Task> effect_ui_posts;bool omit_zero_digits=false;
std::vector<frame::Task> action_ui_posts;
std::vector<std::pair<events::Kind,events::Handler>> event_handlers;
using ViewMessage=bool(*)(void*,const void*);
ViewMessage view_message_dispatch=nullptr;
ViewMessage native_action_original=nullptr;
int native_name_calls=0;
using HitMessage=bool(*)(void*,void*,const void*);
HitMessage hit_message_dispatch=nullptr,native_hit_original=nullptr;
bool defer_digits=false;std::vector<std::function<void()>> digit_callbacks;
bool enemy_critical=false;
int ko_master_id=-1;
int aging_observations=0, aging_retirements=0;
Dict* next_modifiers=nullptr;bool direct_applies=true,ff5_callback=false;
json::Value status_catalog;
json::Value condition_visuals;
Node* native_enemy_add = nullptr;
bool enemy_status_on = true, presentation_ready = true;
game::Id game_id=game::Id::FF2;Node *effect=nullptr,*victim=nullptr,*caster=nullptr,*provider=nullptr,*key=nullptr;int drawn=1,native_calls=0,expected_type=-1;bool apply=false;
void empty(void*,const void*){++native_calls;}
void view(void*,void*,bool,const void*){++native_calls;}
void exchange(void*,void*,void*,void*,int32_t,const void*){++native_calls;}
void update(void*,const void*) {++native_calls;if(apply)ffpr::battle::special_feedback::d_exchange(provider,caster,victim,key,0,nullptr);}
void render(void*,void*,int32_t,bool,bool,const void*) {++native_calls;}
void render6(void*,void*,int32_t,unity::Vec2,bool,bool,const void*) {++native_calls;}
void* utility(void*,int32_t value,bool recovery,bool miss,const void*) {
 if(game_id==game::Id::FF6)ffpr::battle::d_render_damage6(nullptr,nullptr,value,{},recovery,miss,nullptr);
 else ffpr::battle::d_render_damage(nullptr,nullptr,value,recovery,miss,nullptr);
 return nullptr;
}
void* utility2(void* unit,int32_t value,bool recovery,bool miss,bool,const void* mi) {return utility(unit,value,recovery,miss,mi);}
void basic(void*,void* unit,int32_t value,int32_t hit,bool recovery,const void*) {if(omit_zero_digits&&value==0&&hit==0)return;ffpr::battle::d_utility_damage(unit,value,recovery,hit==2,nullptr);}
int ability_id(void* p,const void*){return p?static_cast<Node*>(p)->id:0;}
void basic2(void*,void* unit,int32_t value,int32_t hit,bool recovery,bool se,const void*) {ffpr::battle::d_utility_damage2(unit,value,recovery,hit==2,se,nullptr);}
void basic5(void* self,void* unit,int32_t value,int32_t hit,bool recovery,int32_t,const void* mi) {basic(self,unit,value,hit,recovery,mi);}
void result_view(void* self,void* target,bool recovery,const void*) {
 // The game's ViewEntity and AfterViewDamage loops can reach the typed damage
 // producer directly. This dispatch models all six real ABI variants, without
 // manufacturing a surrounding per-unit view hook/resource scope.
 if(game_id==game::Id::FF2)ffpr::battle::d_CreateDamageViewFF2(self,target,987654,expected_type,recovery,true,nullptr);
 else if(game_id==game::Id::FF5)ffpr::battle::d_CreateDamageViewFF5(self,target,987654,expected_type,recovery,0,nullptr);
 else ffpr::battle::d_CreateDamageView(self,target,987654,expected_type,recovery,nullptr);
}
void after_batch(void* self,const void*) {
 const int previous_type=expected_type,previous_digits=drawn;
 expected_type=0;drawn=1;result_view(self,victim,false,nullptr);
 expected_type=6;result_view(self,caster,true,nullptr);
 expected_type=previous_type;drawn=previous_digits;
}
void status_modify(void*,void* unit,const void*) {
 ++native_calls;
 auto* temporary=static_cast<Node*>(static_cast<Node*>(unit)->temporary);
 if(temporary&&next_modifiers)temporary->modifiers=next_modifiers;
}
void direct_modify(void* parameter,int32_t type,int32_t value,const void*) {
 ++native_calls;const int id=ffpr::battle::stat_feedback::slot(type);
 if(type==2||type==3)return; // native current HP/MP, not temporary maximum fields
 if(direct_applies&&id>0&&id<29)static_cast<Node*>(parameter)->temporary_values[id]+=value;
}
void stat_add(void*,void* unit,int32_t,const void*) {
 if(game_id==game::Id::FF2)ffpr::battle::d_UpdateTempParamter(nullptr,unit,nullptr);
 else ffpr::battle::stat_feedback::status(nullptr,unit,nullptr);
}
void stat_add5(void* self,void* unit,int32_t id,bool callback,const void* mi) {
 ff5_callback=callback;stat_add(self,unit,id,mi);
}
}
namespace core {Install::Install(const char* n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){}}
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}
bool Class::is(void*p){if(!p)return false;const auto&kind=static_cast<fixture::Node*>(p)->kind;return kind==std::wstring(name,name+std::strlen(name))||(std::string(name)=="BattleFunction13"&&kind==L"BattleFunction13Serial");}
il2cpp::Class* Class::get(){return nullptr;}
int32_t Field::get(){
 const std::string n=name;
 if(n=="abilityList")return offsetof(fixture::Node,abilities);
 if(n=="<Command>k__BackingField")return offsetof(fixture::Node,command);
 if(n=="<CurrentActType>k__BackingField")return offsetof(fixture::Node,type);
 if(n=="inStagingBattleActData")return offsetof(fixture::Node,act);
 if(n=="<functionBases>k__BackingField")return offsetof(fixture::Node,functions);
 if(n=="<battleActData>k__BackingField")return offsetof(fixture::Node,act);
 if(n=="TargetUnitDatas"||n=="<TargetUnitDatas>k__BackingField")return offsetof(fixture::Node,targets);
 if(n=="<AttackUnitData>k__BackingField")return offsetof(fixture::Node,actor);
 if(n=="ContinuousFight")return offsetof(fixture::Node,continuous);
 if(n=="<IAfterCalcResultDic>k__BackingField")return offsetof(fixture::Node,after_results);
 if(n=="<Value1>k__BackingField")return offsetof(fixture::Node,value);
 if(n=="absorptionType")return std::string(cls.name)=="BattleFunction13"?offsetof(fixture::Node,type):offsetof(fixture::Node,sibling_type);
 if(n=="<BattleTempParameter>k__BackingField")return offsetof(fixture::Node,temporary);
 if(n=="parameterGroupDic")return offsetof(fixture::Node,modifiers);
 for(size_t i=1;i<ffpr::battle::stat_feedback::fields.size();++i)if(auto* field=ffpr::battle::stat_feedback::fields[i];field&&n==field->name)
  return static_cast<int32_t>(offsetof(fixture::Node,temporary_values)+i*sizeof(int32_t));
 for(size_t i=1;i<ffpr::battle::stat_feedback::base_fields.size();++i)if(auto* field=ffpr::battle::stat_feedback::base_fields[i];field&&n==field->name)
  return static_cast<int32_t>(offsetof(fixture::Node,base_values)+i*sizeof(int32_t));
 return -1;
}
il2cpp::Method* Method::get(){return (std::strcmp(name,"get_Id")==0&&std::strcmp(cls.name,"Ability")==0)||std::strcmp(name,"get_AbilityId")==0?reinterpret_cast<il2cpp::Method*>(1):nullptr;}
void* Method::ptr(){return get()?reinterpret_cast<void*>(&fixture::ability_id):nullptr;}
std::wstring str(void*p){return p?static_cast<fixture::Node*>(p)->name:L"";}
void call_failed_note(const char*){std::abort();}
}
namespace game{Id current(){return fixture::game_id;}}
namespace log_ {
void write(const char* pattern, ...) {
 if(!fixture::record_battle_logs)return;
 char line[512];
 va_list args;
 va_start(args,pattern);
 std::vsnprintf(line,sizeof(line),pattern,args);
 va_end(args);
 fixture::battle_logs.emplace_back(line);
}
}
namespace hooks{bool attach_raw(ref::Method& method,void* detour,void** original){
 if(std::string(method.cls.name)!="ActFunctionProvider")return false;
 if(fixture::native_action_original&&std::string(method.name)=="ViewMessage"){*original=reinterpret_cast<void*>(fixture::native_action_original);fixture::view_message_dispatch=reinterpret_cast<fixture::ViewMessage>(detour);return true;}
 if(fixture::native_hit_original&&std::string(method.name)=="HitViewMessage"){*original=reinterpret_cast<void*>(fixture::native_hit_original);fixture::hit_message_dispatch=reinterpret_cast<fixture::HitMessage>(detour);return true;}
 return false;
}bool attach_addr(void*,const char*,void*,void**){return false;}void note_fault(const char*){std::abort();}}
namespace il2cpp{void* method_pointer(Method*){return nullptr;}Method* virtual_method(void*,Method*){return nullptr;}}
namespace unity{
int list_count(void*p){return p?static_cast<int>(static_cast<fixture::List*>(p)->size()):0;}
void* list_at(void*p,int i){return p&&i>=0&&i<list_count(p)?(*static_cast<fixture::List*>(p))[i]:nullptr;}
int dict_count(void*p){return p?static_cast<int>(static_cast<fixture::Dict*>(p)->size()):0;}
bool dict_entry(void*p,int i,uint64_t&k,uint64_t&v,int,int){if(!p||i<0||i>=dict_count(p))return false;const auto&e=(*static_cast<fixture::Dict*>(p))[i];k=reinterpret_cast<uint64_t>(e.first);v=reinterpret_cast<uint64_t>(e.second);return true;}
bool alive(void*p){return p!=nullptr;}
int array_length(void*p){return list_count(p);}
void* array_at(void*p,int i){return list_at(p,i);}
}
namespace il2cpp {
bool read_string(void* object,wchar_t* out,size_t capacity) {
 if(!object||!out)return false;
 const auto& value=static_cast<fixture::Node*>(object)->name;
 if(value.size()>=capacity)return false;
 std::copy(value.begin(),value.end(),out);
 out[value.size()]=L'\0';
 return true;
}
}
namespace ffpr{void say(std::wstring_view s,bool interrupt){fixture::spoken.emplace_back(s);if(interrupt)++fixture::speech_interrupts;}}
namespace modtext{std::wstring T(std::wstring_view s){if(fixture::game_id==game::Id::FF2)if(const auto* key=fixture::status_catalog.get(std::wstring(s));key)if(const auto* value=key->get(L"en");value&&value->is_string())return value->s;return std::wstring(s);}std::wstring TF(std::wstring_view s,std::initializer_list<std::wstring>a){return text::format(s,a);}const std::wstring& lang(){static const std::wstring value=L"en";return value;}LocaleScope::LocaleScope(std::wstring){}LocaleScope::~LocaleScope(){}}
namespace data {const json::Value& game_json(const char*) {return fixture::condition_visuals;}}
namespace background{bool post(std::function<void()>f,Lane){if(fixture::background_busy)return false;fixture::work.push_back(std::move(f));return true;}}

namespace frame{bool on_main_thread(){return true;}uint64_t count(){return 1;}double now(){return 1;}void cancel_label(const char*){}void after_frames(int,Task task,const char* label){if(std::strcmp(label,"Battle.TargetEffectResult")==0)fixture::effect_ui_posts.push_back(std::move(task));else fixture::action_ui_posts.push_back(std::move(task));}void post(Task t){fixture::native_posts.push_back(std::move(t));}int every_frame(Step s,const char*,int){fixture::admission_retries.push_back(std::move(s));return int(fixture::admission_retries.size());}}
namespace events{void on(Kind kind,Handler handler){fixture::event_handlers.emplace_back(kind,std::move(handler));}void fire(Kind kind){for(auto& entry:fixture::event_handlers)if(entry.first==kind)entry.second();}}
namespace dedup{bool text(const char*,std::wstring_view,Scope){return true;}void reset(const char*){}}

namespace ffpr::battle::rendered {void damage(void*,bool,std::function<void(int)>f){if(fixture::defer_digits){const int digits=fixture::drawn;fixture::digit_callbacks.push_back([f=std::move(f),digits]{f(digits);});}else f(fixture::drawn);}void hit_count(void*){}}
namespace ffpr::battle {
bool in_battle(){return true;}
bool battle_presentation_ready(){return fixture::presentation_ready;}
ref::Class kBattleEnemyData{"Last.Battle","BattleEnemyData"};
void observe_ff5_old_appearance(void*){++fixture::aging_observations;}
void retire_ff5_old_appearance(void*){++fixture::aging_retirements;}
void reset_ff5_old_appearance(){}
std::wstring unit_name(void*p){return p?static_cast<fixture::Node*>(p)->name:L"Unknown";}
std::wstring command_mes_id(void*p){return p?static_cast<fixture::Node*>(p)->name:std::wstring();}
ActionSpeech action_speech(void* p)
{
    return {p ? static_cast<fixture::Node*>(p)->name : L"", false};
}
void action_actor_started(void*){}void action_actor_finished(){}
void* unit_parameter(void*p){return p;}void* unit_info(void*p){return p;}void* info_parameter(void*p){return p;}void* info_functions(void*p){return p?static_cast<fixture::Node*>(p)->functions:nullptr;}
void* function_condition(void*p){return p;}void* function_unit(void*p){return p;}
int param_current_hp(void*p){return p?static_cast<fixture::Node*>(p)->hp:0;}bool is_out_battle(void*){return false;}bool is_in_battle(){return true;}
int condition_id(void*p){return p?static_cast<fixture::Node*>(p)->id:0;}int condition_type(void*p){return p?static_cast<fixture::Node*>(p)->type:0;}
std::vector<void*> confirmed_conditions(void*p){return p?static_cast<fixture::Node*>(p)->conditions:std::vector<void*>{};}
void* current_condition_list(void*p){return p?&static_cast<fixture::Node*>(p)->conditions:nullptr;}
std::vector<void*> current_conditions(void*p){return confirmed_conditions(p);}std::vector<void*> list_items(void*p){return p?*static_cast<fixture::List*>(p):fixture::List{};}
std::wstring resolve_condition_name(void*p,int id,int*type){const int value=p?condition_type(p):id==fixture::ko_master_id?kConditionTypeKO:id==900?4:0;if(type)*type=value;return condition_labels::fallback(value);}
std::wstring strip_icon(std::wstring_view s){return std::wstring(s);}bool blank(const std::wstring&s){return s.empty();}
il2cpp::Method* find_method_param_type(il2cpp::Class*,const char*,int,int,const char*){return nullptr;}
namespace enemy_status {
void announce_confirmed_application(void* unit,void* function,void* condition) {
 if (function && condition) ffpr::say(unit_name(unit)+L": "+condition_labels::fallback(condition_type(condition)),false);
}
}
}
namespace fixture {
int removal_id=-1;bool remove_current=true,remove_functions=true;
void remove_native(void*,void* unit,int32_t id,const void*) {
 auto* node=static_cast<Node*>(unit);auto erase=[&](List& list){list.erase(std::remove_if(list.begin(),list.end(),[&](void* p){return removal_id<0||static_cast<Node*>(p)->id==id;}),list.end());};
 if(remove_current)erase(node->conditions);
 if(remove_functions&&node->functions)erase(*static_cast<List*>(node->functions));
}
void remove_bulk(void* self,void* unit,void*,void*,const void* mi){remove_native(self,unit,removal_id,mi);}
}
namespace settings {bool get_bool(const char* key,bool fallback){if(std::strcmp(key,"EnemyStatusAnnouncements")==0)return fixture::enemy_status_on;return std::strcmp(key,"EnemyCriticalStatus")==0?fixture::enemy_critical:fallback;}}
int main(){using namespace fixture;namespace b=ffpr::battle;namespace s=b::special_feedback;int failures=0;
 auto expect=[&](bool ok,const char*name){if(!ok){++failures;std::printf("FAIL %s\n",name);}};
 {std::ifstream input("data/ff2/mod_text.json");std::string bytes{std::istreambuf_iterator<char>(input),{}};expect(json::parse(bytes,status_catalog),"real FFII condition translation overrides load");}
 b::o_Add=[](void*,void*,int32_t,const void*){};
 b::o_AddFF5=[](void*,void*,int32_t,bool,const void*){};
 for(int n=1;n<=6;++n) {
  game_id=static_cast<game::Id>(n);
  std::ifstream input("docs/re/ff"+std::to_string(n)+"_condition_visual_audit.json");
  const std::string bytes{std::istreambuf_iterator<char>(input),{}};
  json::Value catalog;
  const auto* rows=json::parse(bytes,catalog)?catalog.get(L"conditions"):nullptr;
  expect(rows!=nullptr,"matching condition identity audit loads");
  if(!rows)continue;
  for(const auto& row:rows->arr) {
   if(row.get(L"type")->n!=b::kConditionTypeKO)continue;
   ko_master_id=static_cast<int>(row.get(L"id")->n);
   for(bool critical_enabled:{false,true}) {
    enemy_critical=critical_enabled;
    Node first,second,ko;
    first.kind=second.kind=L"BattleEnemyData";first.name=second.name=L"Gatlinger";
    ko.id=ko_master_id;ko.type=b::kConditionTypeKO;first.conditions={&ko};
    auto add=[&](Node& enemy) {
     if(n==5)b::d_AddFF5(nullptr,&enemy,ko_master_id,true,nullptr);
     else b::d_Add(nullptr,&enemy,ko_master_id,nullptr);
    };
    spoken.clear();add(first);add(second);
    expect(spoken==std::vector<std::wstring>{L"Gatlinger: KO",L"Gatlinger: KO"},
           "both enemy KOs speak even with the same name and only a master receipt for the second");
   }
  }
 }
 ko_master_id=-1;enemy_critical=false;spoken.clear();
 // Replay native direct + bulk reconciliation with status inherited from an
 // earlier battle: no condition_added call or remembered Add history is seeded.
 b::o_RemoveFunction=&remove_native;b::o_RemoveConditionFunction=&remove_bulk;
 for(int n=1;n<=6;++n)for(bool bulk:{false,true}) {
  game_id=static_cast<game::Id>(n);b::removal_reset_state();spoken.clear();
  Node target,status;target.name=L"Ally";status.id=13;status.type=n==2?204:10;
  List live{&status};target.functions=&live;target.conditions={&status};removal_id=13;
  auto cure=[&]{if(bulk)b::d_RemoveConditionFunction(nullptr,&target,nullptr,nullptr,nullptr);else b::d_RemoveFunction(nullptr,&target,13,nullptr);};
  remove_current=remove_functions=true;cure();
  expect(spoken==std::vector<std::wstring>{L"Ally: Poison removed"},"all-six direct/bulk native reconciliation announces carried persistent Poison without Add history");
  spoken.clear();cure();expect(spoken.empty(),"repeated empty reconciliation does not fabricate a removal");
  b::removal_reset_state();target.conditions={&status};live={&status};remove_current=false;cure();
  expect(spoken.empty(),"condition still applied after a function change remains silent");
  b::removal_reset_state();target.conditions={&status};live={&status};remove_current=true;remove_functions=false;cure();
  expect(spoken.empty(),"a remaining stacked native function prevents premature removal speech");
  b::removal_reset_state();target.conditions={&status};live={&status};remove_functions=true;b::g_battle_end_cleanup=true;cure();
  expect(spoken.empty(),"battle-end native cleanup preserves the established silent policy");
  b::removal_reset_state();live.assign(129,&status);target.conditions={&status};cure();
  expect(spoken.empty(),"over-bound condition storage is rejected before observation traversal");
 }
 remove_current=remove_functions=true;removal_id=-1;b::removal_reset_state();spoken.clear();
 for(int n=1;n<=6;++n)for(bool enabled:{false,true}) {
  game_id=static_cast<game::Id>(n);enemy_critical=enabled;b::removal_reset_state();
  Node enemy,critical;enemy.name=L"Giant Rat";enemy.kind=L"BattleEnemyData";critical.id=900;critical.type=4;
  List live{&critical};enemy.conditions={&critical};enemy.functions=&live;
  spoken.clear();b::condition_added(&enemy,900);
  expect(spoken.empty(),"hidden enemy Critical remains silent even with the old preference enabled");
  spoken.clear();enemy.conditions.clear();b::condition_added(&enemy,900);
  expect(spoken.empty(),"unconfirmed enemy Add cannot disclose hidden Critical");
  enemy.conditions={&critical};b::removal_reset_state();spoken.clear();b::d_RemoveFunction(nullptr,&enemy,900,nullptr);
  expect(spoken.empty(),"hidden enemy Critical removal remains silent");
  enemy.kind=L"BattlePlayerData";enemy.name=L"Corrad";enemy.conditions={&critical};spoken.clear();b::condition_added(&enemy,900);
  expect(spoken==std::vector<std::wstring>{L"Corrad: Critical"},"party critical health remains audible regardless of enemy disclosure");
 }
 enemy_critical=false;b::removal_reset_state();spoken.clear();
 // Enemy Add/removal reconciliation is identity/state, never presentation.
 // Even a named condition with visible art must be announced by its actual
 // renderer owner. Defeat is the explicit exception.
 for(int n=1;n<=6;++n)for(bool critical_enabled:{false,true})for(int type:{25,10,205})for(bool bulk:{false,true}) {
  game_id=static_cast<game::Id>(n);enemy_critical=critical_enabled;
  Node enemy,status;enemy.name=type==25?L"Vampire Lord":L"Enemy";enemy.kind=L"BattleEnemyData";
  status.id=29;status.type=type;List live{&status};enemy.conditions={&status};enemy.functions=&live;
  b::removal_reset_state();spoken.clear();b::condition_added(&enemy,29);
  expect(spoken.empty(),"all-six raw enemy additions cannot disclose hidden Regen or bypass the visual-effect owner");
  enemy.conditions.clear();b::condition_added(&enemy,29);
  expect(spoken.empty(),"unconfirmed enemy Add cannot leak a fallback condition label");
  enemy.conditions={&status};removal_id=29;
  if(bulk)b::d_RemoveConditionFunction(nullptr,&enemy,nullptr,nullptr,nullptr);
  else b::d_RemoveFunction(nullptr,&enemy,29,nullptr);
  expect(spoken.empty(),"raw enemy removal cannot disclose a hidden condition regardless of Critical opt-in");
  enemy.kind=L"BattlePlayerData";enemy.name=L"Ally";enemy.conditions={&status};live={&status};
  b::removal_reset_state();spoken.clear();b::condition_added(&enemy,29);
  expect(spoken.size()==1,"party condition additions remain owned by their existing feedback path");
  spoken.clear();
  if(bulk)b::d_RemoveConditionFunction(nullptr,&enemy,nullptr,nullptr,nullptr);
  else b::d_RemoveFunction(nullptr,&enemy,29,nullptr);
  expect(spoken.size()==1,"party condition removals remain audible");
 }
 enemy_critical=false;removal_id=-1;b::removal_reset_state();spoken.clear();
 {
  const auto insert = [](void*,void* unit,int32_t,const void*) {
   if (native_enemy_add) static_cast<List*>(static_cast<Node*>(unit)->functions)->push_back(native_enemy_add);
  };
  b::o_Add = insert;
  b::o_AddFF5 = [](void* self,void* unit,int32_t id,bool callback,const void* method) {
   ff5_callback=callback;b::o_Add(self,unit,id,method);
  };
  for (int n=1;n<=6;++n) {
   game_id=static_cast<game::Id>(n);
   std::ifstream input("data/ff"+std::to_string(n)+"/condition_visuals.json");
   const std::string bytes{std::istreambuf_iterator<char>(input),{}};
   expect(json::parse(bytes,condition_visuals),"application policy loads for each title");
   const auto* policy=condition_visuals.get(L"@confirmed_add");
   expect(policy && !policy->obj.empty(),"each title has independently reviewed visible statuses");
   if(!policy)continue;
   for(const auto& [key,entry]:policy->obj) {
    const int id=std::stoi(key),type=static_cast<int>(entry.n);
    Node enemy,condition;List active;enemy.kind=L"BattleEnemyData";enemy.name=L"Enemy";
    enemy.functions=&active;condition.id=id;condition.type=type;
    const auto apply = [&] {
     if(n==5)b::d_AddFF5(nullptr,&enemy,id,true,nullptr);
     else b::d_Add(nullptr,&enemy,id,nullptr);
    };
    spoken.clear();native_enemy_add=nullptr;apply();
    expect(spoken.empty(),"refused native status Add stays silent");
    native_enemy_add=&condition;apply();
    const auto line=L"Enemy: "+condition_labels::fallback(type);
    expect(spoken==std::vector<std::wstring>{line},"a reviewed visible status speaks on its newly attached function");
    apply();expect(spoken.size()==1,"an already active native condition is not another application");
    active.clear();apply();expect(spoken.size()==2,"the same enemy can be affected again after removal");
    spoken.clear();active.clear();enemy_status_on=false;apply();
    expect(spoken.empty(),"the current enemy status setting controls the confirmed path");
    active.clear();enemy_status_on=true;presentation_ready=false;apply();
    expect(spoken.empty(),"native battle loading does not announce an application");
    presentation_ready=true;
   }
  }
  native_enemy_add=nullptr;condition_visuals={};spoken.clear();
 }
 b::o_CreateDamageView=&basic;b::o_CreateDamageViewFF2=&basic2;b::o_CreateDamageViewFF5=&basic5;
 b::o_utility_damage=&utility;b::o_utility_damage2=&utility2;b::o_render_damage=&render;b::o_render_damage6=&render6;
 {
  game_id=game::Id::FF6;
  native_action_original=[](void* act,const void*) {
   b::d_SetCommadnMessageFF6(nullptr,act,false,nullptr);
   return true;
  };
  b::o_SetCommadnMessageFF6=[](void* self,void* message,bool left,const void* mi) {
   b::d_SetMessageFF6(self,message,left,mi);
  };
  b::o_SetMessageFF6=[](void*,void*,bool,const void*) {++native_name_calls;};
  b::o_SetSystemMessageFF6=b::o_SetMessageFF6;
  b::install();
  expect(view_message_dispatch,"FFVI hooks the native action-name provider");
  b::o_InitActionState=[](void* execution,const void* mi) {
   if(view_message_dispatch)view_message_dispatch(static_cast<Node*>(execution)->act,mi);
  };
  b::o_EndFinishingState=&empty;
  b::o_GenerateSlipDamageTo=[](void*,void* unit,const void* mi) {
   b::d_utility_damage(unit,1,false,false,mi);
  };
  const auto flush_action=[] {
   auto posted=std::move(action_ui_posts);
   action_ui_posts.clear();
   for(auto& task:posted)task();
  };
  Node cyan,flurry,ghost,execution;
  cyan.name=L"Cyan";flurry.name=L"Flurry";ghost.name=L"Ghost";
  flurry.actor=&cyan;execution.act=&flurry;
  spoken.clear();record_battle_logs=true;
  for (const auto [phase,amount] : {std::pair{1,204}, {2,210}, {2,198}, {3,187}}) {
   flurry.continuous=phase;
   b::d_InitActionState(&execution,nullptr);
   flush_action();
   drawn=amount;
   b::d_CreateDamageView(nullptr,&ghost,amount,0,false,nullptr);
   b::d_EndFinishingState(&execution,nullptr);
  }
  expect(spoken==std::vector<std::wstring>{L"Cyan: Flurry",L"Ghost: 204 damage",
         L"Ghost: 210 damage",L"Ghost: 198 damage",L"Ghost: 187 damage"},
         "Flurry names the activation once and keeps its four native damage results");
  expect(native_name_calls==4,"each Flurry phase still reaches the game's UI");
  spoken.clear();
  flurry.continuous=1;
  b::d_InitActionState(&execution,nullptr);
  flush_action();
  b::d_EndFinishingState(&execution,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Cyan: Flurry"},"a second use of the same technique speaks again");
  Node result;
  result.name=L"A separate native result";
  b::d_SetSystemMessageFF6(nullptr,&result,false,nullptr);
  flush_action();
  expect(native_name_calls==6&&spoken.size()==2&&spoken.back()==result.name,
         "separate native messages retain their UI and speech");
  Node locke, defeat;
  locke.kind=L"BattlePlayerData";locke.name=L"Locke";
  defeat.name=L"The party was defeated.";
  for (const auto [id, type] : {std::pair{5, 5}, {11, 11}, {15, 34}}) {
   Node condition;
   condition.id=id;condition.type=type;
   locke.conditions={&condition};
   spoken.clear();
   const auto interrupts_before=speech_interrupts;
   b::condition_added(&locke,id);
   b::d_SetSystemMessageFF6(nullptr,&defeat,false,nullptr);
   flush_action();
   expect(spoken==std::vector<std::wstring>{L"Locke: "+condition_labels::fallback(type), defeat.name} &&
          speech_interrupts==interrupts_before, "defeat queues behind the final KO, Stone or Zombie");
  }
  {
   Node edgar,tools,item,use,execution_child,chainsaw;
   edgar.name=L"Edgar";tools.name=L"MSG_CMD_NAME_10";item.name=L"MSG_CMD_NAME_02";
   use.actor=execution_child.actor=&edgar;
   use.command=&tools;
   execution_child.name=L"Chainsaw";
   execution_child.type=5;
   List abilities{&chainsaw};execution_child.abilities=&abilities;
   const auto start=[&](Node& act) {
    execution.act=&act;
    b::d_InitActionState(&execution,nullptr);
    flush_action();
   };
   const auto finish=[&] { b::d_EndFinishingState(&execution,nullptr); };
   const auto damage=[&] {
    drawn=350;
    b::d_CreateDamageView(nullptr,&ghost,350,0,false,nullptr);
   };
   spoken.clear();
   use.name=L"Auto Crossbow";
   start(use);damage();finish();
   expect(spoken==std::vector<std::wstring>{L"Edgar: Auto Crossbow",L"Ghost: 350 damage"},
          "a single-action Tool names the selected item before its damage");
   spoken.clear();
   use.name=L"Noiseblaster";
   start(use);
   Node confusion;
   confusion.type=12;
   b::enemy_status::announce_confirmed_application(&ghost,&confusion,&confusion);
   finish();
   expect(spoken==std::vector<std::wstring>{L"Edgar: Noiseblaster",L"Ghost: Confusion"},
          "a status-only Tool speaks before its confirmed condition");
   spoken.clear();
   use.name=L"Chainsaw";
   const int native_calls_before=native_name_calls;
   for (const int outcome : {206,205}) {
    chainsaw.id=outcome;
    start(use);finish();
    start(execution_child);damage();finish();
   }
   expect(spoken==std::vector<std::wstring>{L"Edgar: Chainsaw",L"Ghost: 350 damage",
          L"Edgar: Chainsaw",L"Ghost: 350 damage"},
          "each Chainsaw use speaks once across either outcome and preserves damage");
   expect(native_name_calls==native_calls_before+4,
          "both Chainsaw phases still reach the game's name presenter");
   use.command=&item;use.name=L"Potion";spoken.clear();
   start(use);finish();
   expect(spoken==std::vector<std::wstring>{L"Edgar: Potion"},"the Item command retains its activation speech");
  }
  for (const auto [activation, first_followup, name] :
       {std::tuple{127,1383,L"Flurry"}, std::tuple{130,1386,L"Tempest"}}) {
   Node ability,act;
   List abilities{&ability};
   act.abilities=&abilities;act.actor=&cyan;act.name=name;execution.act=&act;
   const int before_names=native_name_calls;
   spoken.clear();
   for (const auto [id,amount] :
        {std::pair{activation,272}, {first_followup,275}, {first_followup+1,275}, {first_followup+2,274}}) {
    ability.id=id;
    b::d_InitActionState(&execution,nullptr);
    flush_action();
    drawn=amount;
    b::d_CreateDamageView(nullptr,&ghost,amount,0,false,nullptr);
    b::d_EndFinishingState(&execution,nullptr);
   }
   const std::wstring announcement=std::wstring(L"Cyan: ")+name;
   expect(spoken==std::vector<std::wstring>{announcement,L"Ghost: 272 damage",
          L"Ghost: 275 damage",L"Ghost: 275 damage",L"Ghost: 274 damage"},
          "Bushido ability records speak one activation when all ContinuousFight fields are zero");
   expect(native_name_calls==before_names+4,"each Bushido strike forwards the native view message");
   ability.id=activation;
   b::d_InitActionState(&execution,nullptr);
   flush_action();
   b::d_EndFinishingState(&execution,nullptr);
   expect(spoken.size()==6&&spoken.back()==announcement,"a later native Bushido activation speaks again");
  }
  drawn=1;
  b::d_GenerateSlipDamageTo(nullptr,&ghost,nullptr);
  drawn=648;
  b::d_CreateDamageView(nullptr,&ghost,648,0,false,nullptr);
  expect(battle_logs.size()>=4&&spoken.size()>=2&&
         battle_logs[battle_logs.size()-4].find("source=utility sap=1 result_type=-1 result_value=1 renderer_value=1")!=std::string::npos &&
         battle_logs[battle_logs.size()-3].find("displayed_value=1")!=std::string::npos &&
         battle_logs[battle_logs.size()-2].find("source=basic sap=0 result_type=0 result_value=648 renderer_value=648")!=std::string::npos &&
         battle_logs.back().find("displayed_value=648")!=std::string::npos &&
         spoken[spoken.size()-2]==L"Ghost: 1 damage"&&spoken.back()==L"Ghost: 648 damage",
         "Sap and a subsequent attack log distinct sources and preserve their visible damage results");
  record_battle_logs=false;battle_logs.clear();spoken.clear();
  // Native action initialization supplies the ability. Only a successful
  // Escape condition start supplies a removed unit.
  b::o_EscapeStart=&empty;
  Node terra,snort,ability;
  terra.name=L"Terra";snort.name=L"Snort";snort.actor=&ghost;
  List snort_abilities{&ability};snort.abilities=&snort_abilities;execution.act=&snort;
  for (const int id : {340,1322,1429}) {
   ability.id=id;
   b::d_InitActionState(&execution,nullptr);
   flush_action();
   expect(spoken==std::vector<std::wstring>{L"Ghost: Snort"},"a selected Snort target produces no speculative removal");
   b::d_EscapeStart(&terra,nullptr);
   expect(spoken==std::vector<std::wstring>{L"Ghost: Snort",L"Terra: removed from battle"},
          "the applied Escape condition names its own unit after the native Snort name");
   b::d_EndFinishingState(&execution,nullptr);
   b::d_EscapeStart(&terra,nullptr);
   expect(spoken.size()==2,"an Escape callback after action completion does not repeat the removal");
   spoken.clear();
  }
  ability.id=340;
  b::d_InitActionState(&execution,nullptr);flush_action();
  presentation_ready=false;
  b::d_EscapeStart(&terra,nullptr);
  presentation_ready=true;
  b::d_EndFinishingState(&execution,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Ghost: Snort"},"a callback outside ready battle presentation stays silent");
  spoken.clear();
  ability.id=331;snort.name=L"Flee";
  b::d_InitActionState(&execution,nullptr);flush_action();
  b::d_EscapeStart(&terra,nullptr);
  b::d_EndFinishingState(&execution,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Ghost: Flee"},"ordinary Flee preserves the game's message");
  spoken.clear();
 }
 // Joint production postfix -> actual target-effect module -> speech, without
 // stubbing the helper result. The native zero-Hit path has no digit renderer.
 {
  namespace a=b::action_effects;game_id=game::Id::FF3;
  Node user,ability,act,function,enemy;user.name=L"Rae";ability.id=96;List abilities{&ability};
  act.actor=&user;act.abilities=&abilities;function.act=&act;enemy.name=L"Enemy1";enemy.kind=L"BattleEnemyData";
  a::install();a::observe_action(&act,L"Rae",L"Draw Attacks");spoken.clear();omit_zero_digits=true;
  b::d_CreateDamageView(&function,&enemy,0,0,false,nullptr);
  expect(spoken.empty()&&effect_ui_posts.size()==1,"actual zero-value result postfix captures its own function and target");
  auto posted=std::move(effect_ui_posts);effect_ui_posts.clear();for(auto& task:posted)task();
  expect(spoken==std::vector<std::wstring>{L"Enemy1: Affected by Draw Attacks"},"joint actual result and effect producer names the affected enemy");
  spoken.clear();b::d_CreateDamageView(&function,&enemy,0,2,false,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Enemy1: Miss"}&&effect_ui_posts.empty(),"native rendered Miss is retained without a success overlay");
  a::finish_action();a::enabled=false;omit_zero_digits=false;spoken.clear();
 }
 s::o_view=s::o_after=s::o_attack=s::o_after_attack=&result_view;
 s::o_after_batch=&after_batch;
 // Nominal healing intent must not override the innermost displayed colour.
 // The numeric argument is deliberately different from the rendered digits.
 Node skeleton;skeleton.name=L"Skeleton";
 for(int n=1;n<=6;++n) {
  game_id=static_cast<game::Id>(n);drawn=94;
  auto create=[&](int hit,bool recovery,bool miss=false){
   spoken.clear();
   if(n==2)b::d_CreateDamageViewFF2(nullptr,&skeleton,9999,miss?2:hit,recovery,true,nullptr);
   else if(n==5)b::d_CreateDamageViewFF5(nullptr,&skeleton,9999,miss?2:hit,recovery,0,nullptr);
   else b::d_CreateDamageView(nullptr,&skeleton,9999,miss?2:hit,recovery,nullptr);
  };
  create(4,false);expect(spoken==std::vector<std::wstring>{L"Skeleton: 94 damage"},"Cure/Recovery intent rendered as damage is announced as damage in every game");
  create(4,true);expect(spoken==std::vector<std::wstring>{L"Skeleton: Recovered 94 HP"},"actual rendered HP recovery keeps its healing wording");
  create(0,true);expect(spoken==std::vector<std::wstring>{L"Skeleton: Recovered 94 HP"},"rendered recovery also wins over plain Hit intent");
  create(4,false,true);expect(spoken==std::vector<std::wstring>{L"Skeleton: Miss"},"miss presentation remains separate from healing intent");
  create(5,false);expect(spoken==std::vector<std::wstring>{L"Skeleton: 94 MP damage"},"explicit MP damage remains MP");
  create(6,true);expect(spoken==std::vector<std::wstring>{L"Skeleton: Recovered 94 MP"},"explicit MP recovery remains MP");
 }
 drawn=1;spoken.clear();
 Node guy;guy.name=L"Guy";Node drain;drain.kind=L"AbsorptionFunction";drain.value=2;List functions{&drain};Dict dict{{&guy,&functions}};Node owner;owner.functions=&dict;
 for(auto id:{game::Id::FF1,game::Id::FF2,game::Id::FF3,game::Id::FF4,game::Id::FF5,game::Id::FF6}){
  game_id=id;expected_type=0;spoken.clear();s::d_view(&owner,&guy,false,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Guy: 1 MP damage"},"actual primary absorption renderer labels MP without speaking internal damage argument");
  expected_type=4;spoken.clear();s::d_attack(&owner,&guy,true,nullptr);expect(spoken==std::vector<std::wstring>{L"Guy: Recovered 1 MP"},"attacker MP recovery stays MP");
  expected_type=2;spoken.clear();s::d_view(&owner,&guy,false,nullptr);expect(spoken==std::vector<std::wstring>{L"Guy: Miss"},"MP scope preserves native misses");
  drain.value=1;expected_type=0;spoken.clear();s::d_view(&owner,&guy,false,nullptr);expect(spoken==std::vector<std::wstring>{L"Guy: 1 damage"},"HP drain remains HP");drain.value=2;
  expect(s::damage_type(0)==0,"scope cannot leak into later attacks");
 }
 Node physical;physical.kind=L"PhysicalFunction";functions.push_back(&physical);expected_type=0;spoken.clear();s::d_view(&owner,&guy,false,nullptr);expect(spoken[0]==L"Guy: 1 damage","a physical primary hit cannot inherit its secondary MP type");
 spoken.clear();s::d_after(&owner,&guy,false,nullptr);expect(spoken[0]==L"Guy: 1 MP damage","secondary MP drain retains its resource through a physical action");functions.pop_back();
 owner.kind=L"BattleFunction13";owner.type=1;owner.functions=nullptr;expected_type=0;spoken.clear();s::d_view(&owner,&guy,false,nullptr);
 expect(spoken==std::vector<std::wstring>{L"Guy: 1 MP damage"},"base percentage absorption reads its outer MP resource with plain Hit and no FunctionBase list");
 owner.type=0;spoken.clear();s::d_view(&owner,&guy,false,nullptr);expect(spoken[0]==L"Guy: 1 damage","percentage HP absorption remains HP");
 for(int n=1;n<=6;++n)for(const auto* variant:{L"BattleFunction13",L"BattleFunction13Serial",L"BattleFunction13FF2",L"BattleFunction13FF3"}) {
  if(n!=2&&std::wstring(variant)==L"BattleFunction13Serial")continue;
  game_id=static_cast<game::Id>(n);owner.kind=variant;
  const bool sibling=owner.kind==L"BattleFunction13FF2"||owner.kind==L"BattleFunction13FF3";
  owner.type=sibling?0:1;owner.sibling_type=sibling?1:0;spoken.clear();expected_type=0;
  s::d_view(&owner,&guy,false,nullptr);expect(spoken==std::vector<std::wstring>{L"Guy: 1 MP damage"},"each actual absorption class reads its own resource field, including FFII sibling");
  expected_type=4;s::d_attack(&owner,&guy,true,nullptr);expect(spoken.back()==L"Guy: Recovered 1 MP","sibling attacker MP recovery is preserved");
  expected_type=2;s::d_view(&owner,&guy,false,nullptr);expect(spoken.back()==L"Guy: Miss","sibling MP scope preserves Miss");
  owner.type=sibling?1:0;owner.sibling_type=sibling?0:1;expected_type=0;s::d_view(&owner,&guy,false,nullptr);expect(spoken.back()==L"Guy: 1 damage","each sibling HP mode ignores the unrelated base-layout value");
  expect(s::damage_type(0)==0,"sibling resource scope restores on return");
 }
 // Replay the two separate visible producers in the user's Parasite sequence.
 owner.kind.clear();owner.functions=&dict;functions.push_back(&physical);spoken.clear();expected_type=0;s::d_view(&owner,&guy,false,nullptr);
 owner.kind=L"BattleFunction13FF2";owner.functions=nullptr;owner.sibling_type=1;s::d_view(&owner,&guy,false,nullptr);
 Node parasite;parasite.name=L"Parasite";expected_type=6;s::d_attack(&owner,&parasite,true,nullptr);
 expect(spoken==std::vector<std::wstring>({L"Guy: 1 damage",L"Guy: 1 MP damage",L"Parasite: Recovered 1 MP"}),"Parasite physical hit, MP drain and MP recovery keep independent labels");
 functions.pop_back();owner.kind.clear();owner.functions=&dict;
 // The previously missing path: native inlined loops bypass all d_view/d_after
 // wrappers. Replay both reported attacks through the actual typed damage,
 // utility, renderer and rendered-digit callback, with no manually seeded MP.
 for(int n=1;n<=6;++n)for(int physical_digits:{12,13}) {
  game_id=static_cast<game::Id>(n);expect(!s::g_secondary_mp,"direct native replay starts with no enclosing MP scope");
  Node main_function,mp_function,caster_unit;main_function.kind=L"BattleFunction4";mp_function.kind=L"BattleFunction13FF2";mp_function.type=0;mp_function.sibling_type=1;caster_unit.name=L"Parasite";
  const bool split=n==1||n==2;Dict secondary{{&guy,nullptr}};if(split)mp_function.after_results=&secondary;
  auto parts=[&]{drawn=physical_digits;expected_type=0;result_view(split?&mp_function:&main_function,&guy,false,nullptr);drawn=1;if(split){victim=&guy;caster=&caster_unit;s::d_after_batch(&mp_function,nullptr);}else{result_view(&mp_function,&guy,false,nullptr);expected_type=6;result_view(&mp_function,&caster_unit,true,nullptr);}};
  spoken.clear();parts();
  expect(spoken==std::vector<std::wstring>({L"Guy: "+std::to_wstring(physical_digits)+L" damage",L"Guy: 1 MP damage",L"Parasite: Recovered 1 MP"}),"direct three-part native replay preserves physical/MP drain/recovery across every game's actual damage ABI");
  expect(!s::g_secondary_mp&&!s::g_after_batch_owner&&b::g_damage_context.unit==nullptr,"each direct part restores its resource/target/phase context");
  if(split){spoken.clear();drawn=physical_digits;expected_type=0;s::d_view(&mp_function,&guy,false,nullptr);expect(spoken==std::vector<std::wstring>{L"Guy: "+std::to_wstring(physical_digits)+L" damage"},"non-inlined primary wrapper also preserves physical damage held by the MP handler");mp_function.after_results=nullptr;}
  expected_type=0;drawn=0;result_view(&mp_function,&guy,false,nullptr);expect(spoken.back()==L"Guy: 0 MP damage","direct rendered zero MP drain remains typed");
  expected_type=2;result_view(&mp_function,&guy,false,nullptr);expect(spoken.back()==L"Guy: Miss","direct MP miss remains Miss");
  expected_type=4;drawn=1;mp_function.sibling_type=0;result_view(&mp_function,&guy,true,nullptr);expect(spoken.back()==L"Guy: Recovered 1 HP","direct HP absorption recovery keeps HP");
  expected_type=0;result_view(&main_function,&guy,false,nullptr);expect(spoken.back()==L"Guy: 1 damage","later ordinary attack cannot inherit a previous MP part");
  mp_function.sibling_type=1;if(split)mp_function.after_results=&secondary;defer_digits=true;spoken.clear();parts();
  expect(spoken.empty()&&digit_callbacks.size()==3,"all three digit callbacks may wait until after the native stack returns");
  mp_function.sibling_type=0;guy.name=L"Later actor";caster_unit.name=L"Later caster";
  auto ready=std::move(digit_callbacks);digit_callbacks.clear();for(auto&f:ready)f();defer_digits=false;guy.name=L"Guy";
  expect(spoken==std::vector<std::wstring>({L"Guy: "+std::to_wstring(physical_digits)+L" damage",L"Guy: 1 MP damage",L"Parasite: Recovered 1 MP"}),"deferred digit callbacks retain each copied name/resource after native owner/context changes");
 }
 game_id=game::Id::FF2;expected_type=0;drawn=1;
 expected_type=0;spoken.clear();s::d_view(&owner,&guy,true,nullptr);expect(spoken[0]==L"Guy: Recovered 1 MP","native rendered recovery polarity survives MP resource correction");
 game_id=game::Id::FF2;Node maria;maria.name=L"Maria";Node amnesia;amnesia.id=14;amnesia.type=205;maria.conditions={&amnesia};spoken.clear();b::condition_added(&maria,14);expect(spoken==std::vector<std::wstring>{L"Maria: Amnesia"},"Fog's actual confirmed Amnesia reaches the condition-add producer");
 Node temporary,persistent;temporary.id=10;temporary.type=10;persistent.id=13;persistent.type=204;maria.conditions={&temporary,&persistent};spoken.clear();b::condition_added(&maria,10);b::condition_added(&maria,13);
 expect(spoken==std::vector<std::wstring>({L"Maria: Venom",L"Maria: Poison"}),"actual FFII infliction producer keeps temporary Venom separate from persistent Poison using the real catalog");
 // Imbibe is an applied unnamed condition, not a Swap/unique operation. Exercise
 // the real existing Add postfix with the condition already confirmed by native
 // processing; names, removal tracking and repeated legitimate applications stay
 // on that producer. No spell-name or parameter-total inference is involved.
 Node gottos;gottos.name=L"Gottos";Node imbibe;imbibe.id=50;imbibe.type=203;gottos.conditions={&imbibe};
 b::o_Add=[](void*,void*,int32_t,const void*){++native_calls;};
 spoken.clear();const int before_imbibe=native_calls;b::d_Add(nullptr,&gottos,50,nullptr);
 expect(native_calls==before_imbibe+1&&spoken==std::vector<std::wstring>{L"Gottos: Attack up, Evasion down"},"Imbibe actual Add postfix names both confirmed stat effects");
 b::d_Add(nullptr,&gottos,50,nullptr);expect(spoken.size()==2,"a repeated native Imbibe application remains audible without text deduplication");
 for(auto game:{game::Id::FF1,game::Id::FF3,game::Id::FF4,game::Id::FF5,game::Id::FF6}){game_id=game;expect(condition_labels::fallback(203).empty(),"FFII's unused condition enum cannot name an effect in another game");}
 game_id=game::Id::FF2;
 expect(condition_labels::fallback(625).empty(),"internal no-select flags stay silent");
 for(int type:{6,7,8,9,10,11,12,32,34,204,205,401,402,403,404,405,406,601,603})expect(!condition_labels::fallback(type).empty(),"named harmful condition types have fallback labels");
 Node brain;brain.name=L"Brain";Node act;act.actor=&brain;Dict swap_targets{{&maria,nullptr}};owner.act=&act;owner.functions=&swap_targets;owner.kind=L"BattleFunction23";Node keynode;keynode.name=L"WM_CHANGE";Node providernode;
 caster=&brain;victim=&maria;provider=&providernode;key=&keynode;s::o_update=&update;s::o_exchange=&exchange;s::o_swap=&view;
 auto flush=[] {auto jobs=std::move(work);work.clear();for(auto&f:jobs)f();auto posts=std::move(native_posts);native_posts.clear();for(auto&f:posts)f();};
 spoken.clear();apply=false;s::d_update(&owner,nullptr);s::d_swap(&owner,&maria,false,nullptr);flush();expect(spoken.empty(),"Swap with no native exchange never claims success");
 apply=true;s::d_update(&owner,nullptr);s::d_swap(&owner,&maria,false,nullptr);flush();expect(spoken==std::vector<std::wstring>{L"Maria: HP and MP exchanged with Brain"},"actual native Swap exchange speaks once at its target view");
 s::d_swap(&owner,&maria,false,nullptr);flush();expect(spoken.size()==1,"one actual exchange is consumed once, without text deduplication");
 keynode.name=L"WM_DISPEL";s::d_update(&owner,nullptr);s::d_swap(&owner,&maria,false,nullptr);flush();expect(spoken.size()==1,"other native unique effects cannot announce Swap");
 keynode.name=L"WM_CHANGE";s::d_update(&owner,nullptr);s::d_swap(&owner,&maria,false,nullptr);++s::g_epoch;flush();expect(spoken.size()==1,"battle-end cancellation rejects a queued obsolete Swap announcement");
 // Actual all-six status refresh + typed direct-write hooks. Only changed native
 // modifier entries/fields cause stat feedback; damage amounts and spell names
 // do not participate. FFII exercises its existing combined removal hook.
 namespace stats=ffpr::battle::stat_feedback;
 stats::original_status=b::o_UpdateTempParamter=&status_modify;
 stats::original_direct=&direct_modify;b::o_Add=&stat_add;b::o_AddFF5=&stat_add5;
 {
  game_id=game::Id::FF5;stats::reset();stats::active=true;spoken.clear();
  Node lenna,old;lenna.name=L"Lenna";old.id=37;old.type=b::kConditionTypeOld;
  List targets{&lenna}, old_functions{&old};
  lenna.conditions={&old};lenna.functions=&old_functions;
  b::removal_reset_state();
  b::d_AddFF5(nullptr,&lenna,37,true,nullptr);flush();
  expect(spoken.empty()&&aging_observations==1,"Old Add only arms observation of the aged sprite");
  stats::observe_action(&lenna,L"Lenna",&targets);
  stats::original_aging_parameters=+[](void* unit,const void*) {
   for(int stat:{4,6,5,14}) stats::direct(unit,stat,-1,nullptr);
  };
  const int writes=native_calls;
  for(int tick=0;tick<15;++tick) stats::aging_parameters(&lenna,nullptr);
  stats::finish_action(&lenna,&targets);flush();
  expect(native_calls==writes+60&&lenna.temporary_values[4]==-15&&spoken.empty(),
         "fifteen aging ticks still change four native stats without direct or delayed speech");
  stats::direct(&lenna,4,2,nullptr);flush();
  expect(spoken==std::vector<std::wstring>{L"Lenna: Strength up"},"an ordinary write to the same stat remains audible after aging");
  spoken.clear();
  b::d_RemoveFunction(nullptr,&lenna,37,nullptr);flush();
  expect(spoken.empty()&&aging_retirements==1,"Old removal retires the visual receipt without a raw condition announcement");
  stats::reset();
 }
 for(auto game:{game::Id::FF1,game::Id::FF2,game::Id::FF3,game::Id::FF4,game::Id::FF5,game::Id::FF6}) {
  game_id=game;stats::reset();spoken.clear();work.clear();Node ally,temp;ally.name=L"Ally";ally.temporary=&temp;
  Dict empty_modifiers,defense_up{{reinterpret_cast<void*>(11),reinterpret_cast<void*>(8)}};
  temp.modifiers=&empty_modifiers;next_modifiers=&empty_modifiers;
  stats::status(nullptr,&ally,nullptr);flush();expect(spoken.empty(),"initial status setup registers names without revealing passive statistics");
  stats::active=true;Node protect;protect.id=22;protect.type=19;ally.conditions={&protect};next_modifiers=&defense_up;
  if(game==game::Id::FF5){b::d_AddFF5(nullptr,&ally,22,true,nullptr);expect(ff5_callback,"FFV's callback Boolean reaches the original unchanged");}
  else b::d_Add(nullptr,&ally,22,nullptr);
  flush();expect(spoken==std::vector<std::wstring>{L"Ally: Protect, Defense up"},"applied condition and actual stat direction share one ordered result in every adapter");
  spoken.clear();stats::status(nullptr,&ally,nullptr);flush();expect(spoken.empty(),"unchanged native stat refresh creates no modification event");
  spoken.clear();next_modifiers=&empty_modifiers;stats::status(nullptr,&ally,nullptr);flush();expect(spoken==std::vector<std::wstring>{L"Ally: Defense down"},"actual modifier removal reports its resulting stat direction");
  spoken.clear();stats::direct(&ally,10,7,nullptr);flush();expect(spoken==std::vector<std::wstring>{L"Ally: Attack up"},"direct typed stat mutation announces the changed native field and bound unit");
  spoken.clear();direct_applies=false;stats::direct(&ally,10,7,nullptr);flush();expect(spoken.empty(),"a native no-op cannot announce a direct statistic change");direct_applies=true;
  stats::direct(&ally,2,-7,nullptr);stats::direct(&ally,3,7,nullptr);flush();expect(spoken.empty(),"current HP and MP remain exclusively owned by rendered damage/recovery speech");
  Dict strength_one{{reinterpret_cast<void*>(4),reinterpret_cast<void*>(1)}},strength_two{{reinterpret_cast<void*>(4),reinterpret_cast<void*>(2)}};
  temp.modifiers=&strength_one;next_modifiers=&strength_two;stats::status(nullptr,&ally,nullptr);flush();expect(spoken==std::vector<std::wstring>{L"Ally: Strength up"},"a later-turn modifier increment speaks without needing another spell-name event");
  spoken.clear();next_modifiers=&defense_up;stats::status(nullptr,&ally,nullptr);stats::cleanup();flush();expect(spoken.empty(),"battle cleanup cancels queued obsolete statistic output");
  stats::active=true;temp.modifiers=&empty_modifiers;next_modifiers=&defense_up;
  auto before=stats::capture(&ally);Node replacement;replacement.modifiers=&defense_up;ally.temporary=&replacement;stats::updated(&ally,before);flush();expect(spoken.empty(),"a replaced native temporary-parameter owner invalidates the old snapshot");ally.temporary=&temp;
  Dict excessive(65,{reinterpret_cast<void*>(10),reinterpret_cast<void*>(1)});temp.modifiers=&excessive;expect(!stats::capture(&ally).valid,"oversized native dictionaries are rejected before entry reads");
  if(game==game::Id::FF2) {
   // Isolate this application from the preceding synthetic Protect scenario;
   // that fixture deliberately replaced its dictionary without a native cure.
   temp.modifiers=&empty_modifiers;Dict drink{{reinterpret_cast<void*>(10),reinterpret_cast<void*>(14)},{reinterpret_cast<void*>(17),reinterpret_cast<void*>(static_cast<intptr_t>(-20))}};
   next_modifiers=&drink;ally.conditions={&imbibe};b::d_Add(nullptr,&ally,50,nullptr);flush();expect(spoken==std::vector<std::wstring>{L"Ally: Attack up, Evasion down"},"Imbibe's descriptive fallback and structured native modifier changes produce one result");
  }
  stats::reset();next_modifiers=nullptr;spoken.clear();work.clear();
  stats::active=true;Node unrefreshed;unrefreshed.name=L"Target";List action_targets{&unrefreshed};
  stats::observe_action(&guy,L"Guy",&action_targets);
  stats::direct(&unrefreshed,10,3,nullptr);flush();
  expect(spoken==std::vector<std::wstring>{L"Target: Attack up"},"a direct-only target binds from the actual action without any previous condition");
  spoken.clear();stats::finish_action(&guy,&action_targets);flush();expect(spoken.empty(),"action completion never repeats a previously observed direct write");
  stats::direct(&unrefreshed,15,10,nullptr);flush();
  expect(spoken.empty(),"critical-health internal Luck writes stay silent in every game");
  unrefreshed.temporary_values[15]=0;stats::finish_action(&guy,&action_targets);flush();
  expect(spoken.empty(),"critical-health Luck restoration cannot leak through action completion");
  {stats::AddScope applied(&unrefreshed);applied.changes[11]=-8;expect(!stats::announce_condition(&unrefreshed,L"KO",5),"KO retains its ordinary condition producer");}
  flush();expect(spoken.empty(),"KO Add never describes removed buff statistics as an active effect");
  unrefreshed.hp=0;unrefreshed.base_values[11]=-8;stats::finish_action(&guy,&action_targets);flush();
  expect(spoken.empty(),"dead-target refresh bookkeeping is silent and advances the comparison baseline");unrefreshed.hp=10;
  unrefreshed.base_values[1]=-20;stats::finish_action(&guy,&action_targets);flush();
  expect(spoken==std::vector<std::wstring>{L"Target: Level down"},"unique/inlined base-stat writes are observed at the exact action-completion boundary");
  spoken.clear();unrefreshed.base_values[2]=100;stats::finish_action(&guy,&action_targets);flush();
  expect(spoken==std::vector<std::wstring>{L"Target: Maximum HP up"},"maximum-resource statistics remain distinct from current HP damage");
  stats::reset();spoken.clear();work.clear();
 }
 for(int n=1;n<=6;++n) {
  game_id=static_cast<game::Id>(n);
  stats::reset();stats::active=true;spoken.clear();
  Node enemy,temp;
  enemy.name=L"Gatlinger";enemy.kind=L"BattleEnemyData";enemy.temporary=&temp;
  Dict empty,attack_up{{reinterpret_cast<void*>(10),reinterpret_cast<void*>(7)}};
  temp.modifiers=&empty;next_modifiers=&attack_up;
  expect(!stats::capture(&enemy).valid,"hidden enemy modifier dictionaries are not captured");
  if(n==2)b::d_UpdateTempParamter(nullptr,&enemy,nullptr);
  else stats::status(nullptr,&enemy,nullptr);
  flush();expect(temp.modifiers==&attack_up&&spoken.empty(),"enemy status refresh still applies Attack silently");
  spoken.clear();List targets{&enemy};
  stats::observe_action(&enemy,L"Gatlinger",&targets);
  stats::direct(&enemy,10,7,nullptr);stats::direct(&enemy,10,-7,nullptr);
  flush();expect(enemy.temporary_values[10]==0&&spoken.empty(),"native enemy Attack up and down apply without a spoken raw stat");
  spoken.clear();enemy.base_values[10]=6;
  stats::finish_action(&enemy,&targets);
  flush();expect(spoken.empty(),"action completion cannot disclose a hidden enemy statistic");
  spoken.clear();
  stats::reset();next_modifiers=nullptr;
 }
 // Whole capture -> native continuation -> formatting job -> first fake speech,
 // plus a paused formatter scenario. These timings exclude Unity/native costs,
 // real worker scheduling/Prism/audible delay; they are not game-frame claims.
 game_id=game::Id::FF2;Node profiled,profile_temp;profiled.name=L"Ally";profiled.temporary=&profile_temp;
 Dict profile_empty,profile_dense;
 for(int i=1;i<=28;++i)if(i!=2&&i!=3)profile_dense.push_back({reinterpret_cast<void*>(static_cast<intptr_t>(i)),reinterpret_cast<void*>(1)});
 for(bool dense:{false,true}) {
  std::vector<double> elapsed;stats::reset();stats::active=true;profile_temp.modifiers=&profile_empty;
  for(int i=0;i<1000;++i) {
   next_modifiers=dense?(i%2?&profile_empty:&profile_dense):&profile_empty;spoken.clear();
   const auto begin=std::chrono::steady_clock::now();stats::observe_action(&profiled,L"Ally",nullptr);stats::status(nullptr,&profiled,nullptr);flush();
   elapsed.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());
  }
  std::sort(elapsed.begin(),elapsed.end());
  std::printf("Stat %s capture-to-first-fake-speech: median %.3f us, p99 %.3f us, max %.3f us (fake native/worker/output only)\n",dense?"26 modifiers":"unchanged",elapsed[500],elapsed[990],elapsed.back());
 }
 spoken.clear();work.clear();profile_temp.modifiers=&profile_empty;const int before_stalled=native_calls;
 for(int i=0;i<64;++i){next_modifiers=i%2?&profile_empty:&profile_dense;stats::status(nullptr,&profiled,nullptr);}
 expect(native_calls==before_stalled+64&&work.size()==64,"a paused stat formatter cannot hold native continuation");
 stats::cleanup();flush();expect(spoken.empty(),"retired queued stat work cannot speak in the next battle");
 stats::reset();stats::active=true;spoken.clear();profile_temp.modifiers=&profile_empty;next_modifiers=&profile_dense;
 background_busy=true;stats::status(nullptr,&profiled,nullptr);
 expect(work.empty()&&stats::pending==1&&!admission_retries.empty(),"a busy worker lane retains the owned stat event without blocking native continuation");
 background_busy=false;for(auto& retry:admission_retries)expect(!retry(),"stat event admission succeeds when the lane recovers");admission_retries.clear();flush();
 expect(spoken.size()==1&&stats::pending==0,"a stat event rejected by initial queue admission remains audible after retry");
 stats::reset();stats::active=true;spoken.clear();profile_temp.modifiers=&profile_empty;
 for(int i=0;i<65;++i){next_modifiers=i%2?&profile_empty:&profile_dense;stats::status(nullptr,&profiled,nullptr);}
 expect(work.size()==64&&stats::pending==64,"stalled stat work has a finite64-event retention bound");flush();
 expect(spoken.size()==64&&spoken.front().find(L"Statistic feedback is busy; some changes could not be read.")==0,"overflow reports an accessible recovery notice while retained results are preserved");
 stats::reset();next_modifiers=nullptr;spoken.clear();work.clear();
 // Isolated bounded observation cost, excluding real native/Unity and speech.
 owner.kind.clear();List busy_functions(16,&drain);Dict busy_targets(64,{nullptr,&busy_functions});busy_targets.back().first=&guy;owner.functions=&busy_targets;
 std::vector<double> samples;bool observed=true;
 for(int i=0;i<2000;++i){const auto start=std::chrono::steady_clock::now();observed&=s::absorption_mp(&owner,&guy,true);samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());}
 std::sort(samples.begin(),samples.end());expect(observed,"maximum bounded MP observation preserves its last-target result");
 std::printf("MP observation 64 targets/16 functions: median %.3f us, p99 %.3f us, max %.3f us (fake native, no audible timing)\n",samples[1000],samples[1980],samples.back());
 game_id=game::Id::FF2;expected_type=0;drawn=1;
 for(bool mp:{false,true}){Node direct;direct.kind=mp?L"BattleFunction13FF2":L"BattleFunction4";direct.sibling_type=1;samples.clear();for(int i=0;i<2000;++i){spoken.clear();const auto start=std::chrono::steady_clock::now();result_view(&direct,&guy,false,nullptr);samples.push_back(std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count());expect(spoken.size()==1,"direct producer submits one rendered result");}std::sort(samples.begin(),samples.end());std::printf("Direct %s capture-to-fake-speech: median %.3f us, p99 %.3f us, max %.3f us (fake native/output only)\n",mp?"MP":"physical",samples[1000],samples[1980],samples.back());}
 std::printf("%s: actual damage/status/Swap producers, all-six resource scopes; %d failures\n",failures?"FAIL":"PASS",failures);return failures?1:0;
}
