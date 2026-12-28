// check-sources: text.cpp ui/navigation_buffer.cpp
// Actual renderer, battle party, Esper readers and review worker; fake native owner only.
#include <map>
#include <array>
#include <thread>
#include <cstdio>
#include <cstdlib>
#include <chrono>
#include "../src/core/frame.cpp"
#include "../src/core/system/field_menu.cpp"
#include "../src/core/background.cpp"
#include "../src/core/displayed_ui.cpp"
#include "../src/core/battle/battle_party.cpp"
#include "../src/core/battle/party_status.cpp"
#include "../src/core/condition_labels.h"
#include "../src/core/ui/character_row.cpp"
#include "../src/core/ui/review_buffer.cpp"
#include "../src/games/ff6/ability_espers.cpp"
namespace unity {
template<> int32_t list_value<int32_t>(void* value,int index) {
    return (*static_cast<std::vector<int32_t>*>(value))[index];
}
}
#include "../src/games/ff6/blitz_input.cpp"
namespace fixture {
struct Node {std::array<void*,128> fields{};int command=0,kind=0,id=0,hp=0,max_hp=0,mp=0;bool alive=true,active=true,enabled=true,owned=true,focused=true;float alpha=1,r=1,g=1,b=1;Node* parent=nullptr;void* sprite=nullptr;std::wstring value;};
using List=std::vector<void*>;
std::map<std::string,int> offsets;std::vector<std::wstring> spoken;std::map<std::string,void*> owners;
std::map<std::string,void*> extra_methods;
std::map<std::string,std::wstring> guards;
std::vector<int32_t> blitz_commands;
std::map<std::string,std::function<std::wstring()>> text_queries;
std::map<std::string,std::function<bool()>> bool_queries;
std::map<std::string,actions::Fn> party_actions;
std::map<events::Kind,std::vector<events::Handler>> status_events;
std::map<input::Key,std::string> party_keys;
std::set<std::string> active_menus;
DWORD owner=GetCurrentThreadId();int wrong=0;uint64_t native_calls=0;bool autodetail=false;game::Id game=game::Id::FF6;
bool main_menu=true,palette_ready=true,battle_active=true;
void* input_actor=nullptr;
int red_palette=static_cast<int>(0xff4040ffu);
void native(){++native_calls;if(GetCurrentThreadId()!=owner)++wrong;}
int offset(const char*n){auto [i,inserted]=offsets.emplace(n,static_cast<int>(offsets.size()));return static_cast<int>(offsetof(Node,fields))+i->second*static_cast<int>(sizeof(void*));}
void set(Node&n,const char*k,void*v){*reinterpret_cast<void**>(reinterpret_cast<char*>(&n)+offset(k))=v;}
void* get(Node&n,const char*k){return *reinterpret_cast<void**>(reinterpret_cast<char*>(&n)+offset(k));}
bool enabled(void*p,const void*){native();return static_cast<Node*>(p)->enabled;}
displayed::Color color(void*p,const void*){native();auto& n=*static_cast<Node*>(p);return {n.r,n.g,n.b,n.alpha};}
void* renderer(void*,const void*){native();return nullptr;}
void* sprite(void*p,const void*){native();return static_cast<Node*>(p)->sprite;}
void* content(void*p,int index,const void*){native();auto*l=static_cast<List*>(get(*static_cast<Node*>(p),"rows"));return l&&index>=0&&index<static_cast<int>(l->size())?(*l)[index]:nullptr;}
void phase(void*,const void*){}void update(void*,void*,bool,const void*){}void focus(void*,void*,bool,const void*){}
std::function<void()> on_details_show;
void show(void*p,void*,void*,void*,const void*){static_cast<Node*>(p)->active=true;if(on_details_show)on_details_show();}void details_update(void*,void*,void*,const void*){}void list_select(void*,int,int,const void*){}
void tick(){const auto until=GetTickCount64()+5000;do{frame::run_tick();std::this_thread::yield();}while(ui::review::g_build_pending&&GetTickCount64()<until);}
Node make_text(const wchar_t*v){Node n;n.kind=1;n.value=v;return n;}
Node sprite_node;
Node image(){Node n;n.kind=2;n.sprite=&sprite_node;return n;}
bool contains(std::wstring_view s){for(auto&v:spoken)if(v.find(s)!=v.npos)return true;return false;}
}
namespace core {Install::Install(const char*n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){}}
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Field::Field(Class&c,const char*n,const char*a):cls(c),name(n),alt(a){}Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}
il2cpp::Class* Class::get(){fixture::native();return reinterpret_cast<il2cpp::Class*>(this);}
bool Class::is(void*p){fixture::native();if(!p)return false;auto&n=*static_cast<fixture::Node*>(p);std::string k=name;if(k=="BattlePlayerData")return n.kind!=9;if(k=="BattlePlayerEntity")return n.kind==4;if(k=="ChangeSkinColorConditionFunctionBase")return n.kind==5;if(k=="ConditionEffectEntity")return n.kind==6;if(k=="Renderer"||k=="SpriteRenderer")return n.kind==8;if(k=="StatusWindowContentViewBase")return n.kind==3;if(k=="Image")return n.kind==2;if(k=="Graphic")return n.kind==1||n.kind==2;if(k=="Behaviour")return true;return true;}
void*Method::ptr(){fixture::native();std::string n=name;if(auto it=fixture::extra_methods.find(n);it!=fixture::extra_methods.end())return it->second;if(n=="get_isVisible"||n=="get_isPlaying")return reinterpret_cast<void*>(&fixture::enabled);if(n=="get_enabled")return reinterpret_cast<void*>(&fixture::enabled);if(n=="get_color")return reinterpret_cast<void*>(&fixture::color);if(n=="get_canvasRenderer")return reinterpret_cast<void*>(&fixture::renderer);if(n=="get_overrideSprite")return reinterpret_cast<void*>(&fixture::sprite);if(n=="GetContentObject")return reinterpret_cast<void*>(&fixture::content);return nullptr;}
il2cpp::Method*Method::get(){return reinterpret_cast<il2cpp::Method*>(ptr());}
int32_t Field::get(){fixture::native();if(std::string(cls.name)=="StatusWindowContentViewBase"&&std::string(cls.ns)=="Serial.Template.UI.KeyInput")return fixture::offset(std::string(name)=="defaultCursorParent"?"nativeDefaultParent":"nativeFocusParent");if(std::string(name)=="<IsFocus>k__BackingField")return offsetof(fixture::Node,focused);if(std::string(name)=="callerCommandId")return offsetof(fixture::Node,command);if(std::string(name)=="<ContentId>k__BackingField")return offsetof(fixture::Node,id);if(std::string(name)=="<IsOwned>k__BackingField")return offsetof(fixture::Node,owned);return fixture::offset(name);}
void call_failed_note(const char*){std::abort();}
}
namespace il2cpp {
bool read_static_int(Class*,const char* name,int& value){
 fixture::native();
 if(!fixture::palette_ready)return false;
 const std::string_view palette=name;
 if(palette=="White")value=static_cast<int>(0xffffffffu);
 else if(palette=="Gray")value=static_cast<int>(0xff999999u);
 else if(palette=="Red")value=fixture::red_palette;
 else return false;
 return true;
}
Class*object_class(Object*){fixture::native();return reinterpret_cast<Class*>(1);}int32_t field_offset(Class*,const char*n){fixture::native();return fixture::offset(n);}void*resolve_icall(const char*){return nullptr;}
}
namespace unity {
bool alive(void*p){fixture::native();return p&&static_cast<fixture::Node*>(p)->alive;}bool active_in_hierarchy(void*p){return alive(p)&&static_cast<fixture::Node*>(p)->active&&(!static_cast<fixture::Node*>(p)->parent||active_in_hierarchy(static_cast<fixture::Node*>(p)->parent));}
void*transform(void*p){fixture::native();return p;}void*parent(void*p){fixture::native();return p?static_cast<fixture::Node*>(p)->parent:nullptr;}void*get_component(void*p,ref::Class& k){fixture::native();if(!p)return nullptr;if(std::string(k.name)=="EffectReactionInspector")return fixture::get(*static_cast<fixture::Node*>(p),"inspector");if(std::string(k.name)=="Renderer")return static_cast<fixture::Node*>(p)->kind==8?p:fixture::get(*static_cast<fixture::Node*>(p),"renderer");return p;}void*get_component_in_parent(void*p,ref::Class&){return parent(p);}
std::wstring ui_text(void*p){fixture::native();return static_cast<fixture::Node*>(p)->value;}
std::vector<void*>texts(void*p,bool){fixture::native();auto* list=p?static_cast<fixture::List*>(fixture::get(*static_cast<fixture::Node*>(p),"texts")):nullptr;return list?*list:fixture::List{};}std::vector<void*>components_in_children(void*,ref::Class&,bool){return {};}
void*get_component_in_children(void*p,ref::Class&,bool){fixture::native();return p?fixture::get(*static_cast<fixture::Node*>(p),"child_renderer"):nullptr;}
std::wstring name(void* p){return p?static_cast<fixture::Node*>(p)->value:L"";}
int list_count(void*p){fixture::native();if(p==&fixture::blitz_commands)return static_cast<int>(fixture::blitz_commands.size());return p?static_cast<int>(static_cast<fixture::List*>(p)->size()):0;}void*list_at(void*p,int i){fixture::native();return p&&i>=0&&i<list_count(p)?(*static_cast<fixture::List*>(p))[i]:nullptr;}
void* dict_reference(void* dictionary,int32_t key){return list_at(dictionary,key);}
}
namespace unity {int array_length(void*p){return list_count(p);}void*array_at(void*p,int i){return list_at(p,i);}}
namespace unity {bool enumerate_bounded(void*p,std::vector<void*>&out,int bound){fixture::native();out.clear();if(!p||list_count(p)>bound)return false;out=*static_cast<fixture::List*>(p);return true;}}
namespace displayed {std::wstring conditions(void*p){return p&&visible(p)?static_cast<fixture::Node*>(p)->value:std::wstring();}}
namespace displayed {std::wstring condition_appearance(void*){return {};}}
namespace hooks {bool attach_raw(ref::Method&,void*,void**){return false;}void note_fault(const char*){std::abort();}}
namespace game {Id current(){return fixture::game;}}
namespace ref {void* instance(Class& type){return fixture::owners[type.name];}}
namespace field::cache {void*get(ref::Class&c){return fixture::owners[c.name];}void register_object(ref::Class&c,void*p){fixture::owners[c.name]=p;}}
namespace ffpr::battle {ref::Class kBattlePlayerData{"Last.Battle","BattlePlayerData"};bool in_battle(){return fixture::battle_active;}void*player_owned_character(void*p){return displayed::field(p,"owned");}int character_id(void*p){return p?static_cast<fixture::Node*>(p)->id:0;}void*current_actor(){return fixture::input_actor;}std::wstring character_name(void*p){return p?static_cast<fixture::Node*>(p)->value:std::wstring();}std::wstring unit_name(void*p){return p?static_cast<fixture::Node*>(p)->value:std::wstring();}
void* unit_info(void*p){return displayed::field(p,"info");}
void* info_parameter(void*p){return displayed::field(p,"parameter");}
void* unit_parameter(void*p){return info_parameter(unit_info(p));}
int param_current_hp(void*p){return static_cast<fixture::Node*>(p)->hp;}
int param_current_mp(void*p){return static_cast<fixture::Node*>(p)->mp;}
int param_confirmed_or_base(void*p,Stat){return static_cast<fixture::Node*>(p)->max_hp;}
void* current_condition_list(void*p){return displayed::field(p,"conditions");}
void* info_functions(void*p){return displayed::field(p,"functions");}
void* function_condition(void*p){return displayed::field(p,"condition");}
int condition_id(void*p){return p?static_cast<fixture::Node*>(p)->id:0;}
int condition_type(void*p){return p?static_cast<fixture::Node*>(p)->command:0;}
std::wstring condition_name(void*p){
    if (!p) return {};
    const auto& data = *static_cast<fixture::Node*>(p);
    return data.value.empty() ? condition_labels::fallback(data.command) : data.value;
}
}
namespace speech {void request_load(){}}
namespace ffpr::battle::boss_visuals {
std::optional<int> fixture_pull;
std::optional<int> atomos_pull_percent(void*){return fixture_pull;}
}
namespace ffpr::battle {
bool battle_presentation_ready(){return fixture::battle_active;}
std::wstring visible_doom_countdown(void* function){return displayed::text_field(function,"shownDoomDigits");}
}
namespace sound {void initialize(){}}
namespace ffpr::ff6 {bool auto_detail(){return fixture::autodetail;}void set_ability_focus(void*,const std::wstring&,const std::wstring&){} }
namespace ffpr {void say(std::wstring_view v,bool){fixture::spoken.emplace_back(v);}void say_parts(std::vector<std::wstring>v,bool){fixture::spoken.push_back(text::join(v,L". "));}void say_sequence(std::vector<std::wstring>v,bool b){say_parts(std::move(v),b);}}
namespace modtext {bool has(std::wstring_view key){return key.starts_with(L"Field appearance mo_");}std::wstring T(std::wstring_view v){
    if (fixture::game == game::Id::FF2 && v == L"Venom") return L"Poison";
    return std::wstring(v);
}std::wstring TF(std::wstring_view v,std::initializer_list<std::wstring>a){
    return text::format(v==L"BossVisual.AtomosPullPercent"?L"Atomos pull {0}%":v,a);
}}
namespace ui {int state_tag(void*p,ref::Field&){fixture::native();return p?static_cast<fixture::Node*>(p)->command:-1;}std::wstring menu_position(const std::wstring&s,int,int){return s;}int cursor_index(void*p){return p?static_cast<fixture::Node*>(p)->id:-1;}}
namespace actions {void define(const char*name,Fn fn){fixture::party_actions[name]=std::move(fn);}bool run(const char* name){auto it=fixture::party_actions.find(name);if(it==fixture::party_actions.end())return false;it->second();return true;}}
namespace queries {void define(const char* name,std::function<bool()> fn){fixture::bool_queries[name]=std::move(fn);} }
namespace queries {
bool is(const char* name){auto it=fixture::bool_queries.find(name);return it!=fixture::bool_queries.end()&&it->second();}
void define_text(const char* name,std::function<std::wstring()> fn){fixture::text_queries[name]=std::move(fn);}
std::wstring text(const char* name){auto it=fixture::text_queries.find(name);return it==fixture::text_queries.end()?std::wstring{}:it->second();}
}
namespace ffpr::system {bool is_main_menu_state(){return fixture::main_menu;}void wait_and_read_cursor(void*){}}
namespace events {void on(Kind kind,Handler fn){fixture::status_events[kind].push_back(std::move(fn));} }
namespace menu_state {bool is_active(const char* name){return fixture::active_menus.contains(name);}}
namespace input {void add_binding(Key key,Mod,Context context,const char*action,const char*){if(context==Context::BattleParty)fixture::party_keys[key]=action;}}
namespace input {std::wstring left_trigger_label(){return L"LT";}std::wstring right_trigger_label(){return L"RT";}}
namespace settings {bool get_bool(const char*,bool){return fixture::autodetail;}int get_int(const char*,int d){return d;}}
namespace dedup {bool text(const char*k,std::wstring_view v,Scope){if(fixture::guards[k]==v)return false;fixture::guards[k]=v;return true;}void reset(const char*k){fixture::guards.erase(k);}}
namespace log_ {void write(const char*,...){} }
int main(){using namespace fixture;background::prepare();int failed=0;auto expect=[&](bool ok,const char*s){if(!ok){++failed;std::printf("FAIL %s\n",s);}};
 {
  Node manager,menu,info,bar,image_controller,key,key_view,confirm_text=make_text(L"Enter"),arrow=image(),diagonal=image();
  std::array<Node,4> icons;
  List icon_list{&icons[0],&icons[1],&icons[2],&icons[3]};
  blitz_commands={0,4,7,8};
  owners["BattleUIManager"]=&manager;set(manager,"controller",&menu);set(menu,"infomationController",&info);
  set(menu,"commandInputController",&bar);set(info,"currentSpecialCommandIdList",&blitz_commands);
  set(bar,"commandImageController",&image_controller);set(image_controller,"iconsList",&icon_list);
  for(auto& icon:icons){set(icon,"<IsEnable>k__BackingField",reinterpret_cast<void*>(1));set(icon,"upArrowImage",&arrow);set(icon,"diagonalArrowImage",&diagonal);}
  set(icons[3],"keyIconController",&key);set(key,"view",&key_view);set(key_view,"keyText",&confirm_text);
  ffpr::ff6::install_blitz_input();
  const auto read=[] {return queries::text("FF6.BlitzInput.Details");};
  info.command=4;expect(read().empty(),"move list does not expose undisplayed inputs");
  info.command=9;expect(read()==L"Blitz input: Left, Right, Down-Left, Enter","Blitz reads the visible arrows and native keyboard label in order");
  confirm_text.value=L"Space";expect(read().ends_with(L"Space"),"Blitz reads the live remapped confirmation label");
  Node button=image();List button_graphics{&button};
  set(key_view,"keyText",nullptr);set(key_view,"iconImageList",&button_graphics);
  expect(read().ends_with(L"Confirm"),"a visible graphical button speaks its native confirm action");
  button.active=false;expect(!read().ends_with(L"Confirm"),"hidden button graphics supply no instruction");
  bar.active=false;expect(read().empty(),"closed Blitz prompt retires its details");
  bar.active=true;battle_active=false;expect(read().empty(),"Blitz details require a ready battle");
  battle_active=true;owners.erase("BattleUIManager");
 }
 {
  Node thumb,texture,character,content,portrait=image();
  portrait.sprite=&thumb;thumb.sprite=&texture;
  set(content,"menuCharacterController",&character);set(character,"characterImageView",&portrait);
  extra_methods["get_texture"]=reinterpret_cast<void*>(&fixture::sprite);
  for(int title=1;title<=6;++title) {
    const auto id=std::to_wstring(title);
    texture.value=L"sactx-128x128-MO_FF"+id+L"_P001-abc";
    expect(displayed::character_sprite_description(&content)==L"Field appearance mo_ff"+id+L"_p001","Status sprite uses the visible outfit atlas across all six games");
  }
  portrait.active=false;
  expect(displayed::character_sprite_description(&content).empty(),"a covered Status sprite supplies no appearance");
  extra_methods.erase("get_texture");
 }
 {
  Node spell, view, icon, name=make_text(L"Cure"), cost=make_text(L"4");
  set(spell,"view",&view);set(view,"iconText",&icon);set(icon,"nameText",&name);set(view,"valueText",&cost);
  name.parent=&icon;icon.parent=&view;view.parent=&spell;
  cost.r=cost.g=cost.b=153.0f/255.0f;
  expect(!displayed::field_spell_unavailable(&spell),"gray cost does not make a normal spell unavailable");
  name.r=name.g=name.b=153.0f/255.0f;
  expect(displayed::field_spell_unavailable(&spell),"the native gray spell name is unavailable");
  name.r=154.0f/255.0f;
  expect(!displayed::field_spell_unavailable(&spell),"a different palette byte is not a disabled spell");
  name.r=153.0f/255.0f;name.alpha=0;
  expect(!displayed::field_spell_unavailable(&spell),"transparent retained text cannot mark a spell unavailable");
  name.alpha=1;name.enabled=false;
  expect(!displayed::field_spell_unavailable(&spell),"disabled graphics stay silent");
  name.enabled=true;view.active=false;
  expect(!displayed::field_spell_unavailable(&spell),"inactive recycled rows stay silent");
  view.active=true;palette_ready=false;
  expect(!displayed::field_spell_unavailable(&spell),"unknown palette stays silent");
  palette_ready=true;set(icon,"nameText",nullptr);
  expect(!displayed::field_spell_unavailable(&spell)&&!displayed::field_spell_unavailable(nullptr),"missing labels stay silent");
 }
 {
  Node value=make_text(L"OK");
  expect(displayed::equipment_ability_enabled(&value)==true,"the equipment ability's native white value represents an active property");
  value.r=value.g=value.b=153.0f/255.0f;
  expect(displayed::equipment_ability_enabled(&value)==false,"native gray disables the ability even when the visible word stays OK");
  value.r=value.g=value.b=1.f;value.alpha=0.f;
  expect(!displayed::equipment_ability_enabled(&value).has_value(),"a faded ability value does not qualify");
  value.alpha=1.f;palette_ready=false;
  expect(!displayed::equipment_ability_enabled(&value).has_value(),"unavailable native palette does not certify an ability");
  palette_ready=true;
 }
 // Actual character formatter/detail consumer, with the eight current-only MP
 // cells shown in FF1/III. Native cursor ownership retires I without comparing
 // speech strings or borrowing a previous character's values.
 {
  Node r,v,cursor,anchor,other,window,cursor_image=image();cursor.parent=&anchor;set(r,"view",&v);set(v,"cursorParent",&other);set(v,"frontParent",&other);set(v,"backParent",&other);v.kind=3;set(v,"nativeDefaultParent",&other);set(v,"nativeFocusParent",&anchor);set(cursor,"image",&cursor_image);
  window.command=2;cursor.focused=false;set(window,"selectCursor",&cursor);
  Node n=make_text(L"Corrad"),h=make_text(L"36"),mx=make_text(L"47"),scalar=make_text(L"999"),job=make_text(L"Warrior"),
       next_label=make_text(L"Next Level in"),next=make_text(L"54"),lv_label=make_text(L"Lv."),lv=make_text(L"3"),
       jl_label=make_text(L"Job Level"),jl=make_text(L"1");
  set(v,"nameText",&n);set(v,"currentHpText",&h);set(v,"maxHpText",&mx);set(v,"currentMpText",&scalar);
  set(v,"jobNameText",&job);set(v,"fixedNextText",&next_label);set(v,"nextExpText",&next);
  set(v,"fixedLevelText",&lv_label);set(v,"currentLevelText",&lv);set(v,"fixedJobLevel",&jl_label);set(v,"jobLevelText",&jl);
  std::array<Node,8> counts;List charges;
  for(auto& cell:counts){cell=make_text(L"0");charges.push_back(&cell);}set(v,"currentLvMpTextList",&charges);
  for(auto id:{game::Id::FF1,game::Id::FF3}){
   fixture::game=id;autodetail=false;spoken.clear();
   auto brief=displayed::character_overview(&r,&window);
   expect(brief==L"Corrad, HP 36/47, Warrior, Lv. 3, Job Level 1, Next Level in 54","short overview gives visible levels before next-level experience and excludes all MP charges/scalar");
   ui::character_row::announce(&r,&cursor,brief,&window);
   expect(spoken==std::vector<std::wstring>{brief},"Autodetail off produces one short row");
   auto detail=ui::character_row::details();
   expect(detail.starts_with(L"Level 1 MP 0")&&detail.ends_with(L"Level 8 MP 0")&&detail.find(L"Corrad")==detail.npos&&detail.find(L"HP")==detail.npos&&detail.find(L"999")==detail.npos,"I reads only current MP levels, without repeating the short status line");
   counts[7].value=L"5";expect(ui::character_row::details().ends_with(L"Level 8 MP 5"),"I reads fresh native counts without stale text cache");
   counts[7].active=false;expect(ui::character_row::details().find(L"Level 8")==detail.npos,"hidden charge remains absent");counts[7].active=true;
   autodetail=true;spoken.clear();ui::character_row::announce(&r,&cursor,brief,&window);
   expect(spoken.size()==1&&spoken[0].starts_with(brief+L". ")&&spoken[0].ends_with(L"Level 8 MP 5"),"Autodetail queues the charge tail after overview");
   expect(spoken[0].find(brief,brief.size())==std::wstring::npos,"Autodetail never repeats the full status line");
   expect(ui::character_row::details().find(brief)==std::wstring::npos,"manual I remains MP-only with Autodetail enabled");
   List actual_rows{&r};expect(displayed::cursor_row(&cursor,&actual_rows)==&r,"native FocusCursorParent resolves the displayed overview row");
   Node unrelated;cursor.parent=&unrelated;expect(ui::character_row::details().empty(),"cursor moving to another row releases old details");cursor.parent=&anchor;
   set(v,"nativeFocusParent",nullptr);set(v,"nativeDefaultParent",&anchor);expect(!ui::character_row::details().empty(),"native DefaultCursorParent is also a valid character focus anchor");set(v,"nativeFocusParent",&anchor);set(v,"nativeDefaultParent",&other);
   cursor.active=false;expect(ui::character_row::details().empty(),"hidden native cursor releases details");cursor.active=true;
   cursor.focused=false;expect(!ui::character_row::details().empty(),"native Select clears IsFocus on the active character cursor; I still works");
   window.command=1;expect(ui::character_row::details().empty(),"passive List overview cannot steal item/spell I");window.command=0;expect(ui::character_row::details().empty(),"closed None overview cannot steal details");window.command=2;
   set(window,"selectCursor",&other);expect(ui::character_row::details().empty(),"a different active native cursor retires the old overview");set(window,"selectCursor",&cursor);
   ui::character_row::announce(&r,&cursor,brief);expect(!ui::character_row::details().empty(),"visible item/spell target does not misuse native IsFocus either");ui::character_row::announce(&r,&cursor,brief,&window);
   cursor_image.alpha=0;expect(ui::character_row::details().empty(),"hidden cursor image retires details even with live controller");cursor_image.alpha=1;
   main_menu=false;expect(ui::character_row::details().empty(),"menu exit/preload cannot expose character details");main_menu=true;
   ui::character_row::clear();expect(ui::character_row::details().empty(),"context retirement clears borrowed owners");counts[7].value=L"0";
  }
  expect(displayed::target(&r)==L"Corrad, HP 36/47","item/spell targets retain concise name and HP");
  charges.push_back(&scalar);expect(displayed::charge_lines(&v).empty(),"invalid over-eight charge count is rejected");
  autodetail=false;fixture::game=game::Id::FF6;
 }
 Node party,ordinary,target,row,view,unit,copy,owned;party.active=false;owned.id=4;set(unit,"owned",&owned);set(copy,"owned",&owned);List empty,rows{&row};set(party,"contentList",&empty);set(party,"targetSelectContentList",&rows);set(row,"view",&view);set(row,"<TargetData>k__BackingField",&unit);
 Node name=make_text(L"Rydia"),hp=make_text(L"30"),maximum=make_text(L"30"),mp=make_text(L"10");set(view,"nameText",&name);set(view,"currentHpText",&hp);set(view,"maxHpText",&maximum);set(view,"currentMpText",&mp);row.enabled=false;
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);ffpr::battle::observe_target_party(&party);expect(ffpr::battle::displayed_player(&copy)==L"Rydia, HP 30/30, MP 10","all-six actual party reader matches rendered target by native character identity with hidden controller");expect(displayed::target(&row)==L"Rydia, HP 30/30, MP 10","disabled target scripts do not hide their rendered name/vitals");}
 // A different live but hidden target controller can be the latest native
 // observation. Attack still renders the ordinary owner's matching party row.
 Node hidden_party,hidden_row,hidden_view;hidden_view.active=false;List hidden_rows{&hidden_row};set(hidden_party,"targetSelectContentList",&hidden_rows);set(hidden_row,"view",&hidden_view);set(hidden_row,"<TargetData>k__BackingField",&unit);
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);ffpr::battle::observe_target_party(&hidden_party);expect(ffpr::battle::displayed_player(&copy)==L"Rydia, HP 30/30, MP 10","a newer hidden owner cannot silence the ally rendered in the ordinary Attack party panel");}
 Node command_text=make_text(L"Defend");set(view,"commandText",&command_text);name.value=L"Firion";hp.value=L"1363";maximum.value=L"1605";mp.value=L"10";
 expect(ffpr::battle::displayed_player(&copy)==L"Firion, HP 1363/1605, MP 10, Defend","Attack ally speech contains exactly the displayed name, HP, current MP and command without inventing maximum MP");
 Node hidden_mp_max=make_text(L"999");hidden_mp_max.active=false;set(view,"maxMpText",&hidden_mp_max);
 hp.value=maximum.value=L"1900";command_text.value=L"Attack";
 ffpr::battle::g_execution_player=&unit;
 for(int n=1;n<=6;++n){fixture::game=static_cast<game::Id>(n);spoken.clear();ffpr::battle::announce_active_status();ffpr::battle::announce_active_status();expect(spoken==std::vector<std::wstring>({L"Firion, HP 1900/1900, MP 10",L"Firion, HP 1900/1900, MP 10"}),"all-six H status reads current/max HP and only displayed current MP, without appending the separate command or suppressing repeated requests");expect(ffpr::battle::displayed_player(&copy)==L"Firion, HP 1900/1900, MP 10, Attack","ally targeting still includes the displayed command column independently from H status");}
 // Keep the native danger-color equivalent. A Critical function alone is
 // not proof of current low health, and gray HP cannot substitute for live KO.
 Node info,parameter,critical_condition,critical_function,ko_condition;
 critical_condition.command=4;critical_condition.id=4;critical_condition.value=L"Critical";
 ko_condition.command=5;ko_condition.id=5;ko_condition.value=L"KO";
 set(unit,"info",&info);set(info,"parameter",&parameter);
 set(critical_function,"condition",&critical_condition);List functions{&critical_function},conditions;
 set(info,"functions",&functions);set(parameter,"conditions",&conditions);
 for(int n=1;n<=6;++n){
  fixture::game=static_cast<game::Id>(n);name.value=L"Rae";hp.value=L"21";maximum.value=L"297";
  hp.r=1;hp.g=hp.b=64.0f/255;spoken.clear();ffpr::battle::g_execution_player=&unit;
  ffpr::battle::announce_active_status();ffpr::battle::announce_active_status();
  expect(spoken==std::vector<std::wstring>({L"Rae, HP 21/297, MP 10, Critical",L"Rae, HP 21/297, MP 10, Critical"}),"all-six H reads red HP once per explicit request, independent of a Critical function");
  expect(ffpr::battle::displayed_player(&copy)==L"Rae, HP 21/297, MP 10, Attack, Critical","target preserves command and native danger equivalent");
  spoken.clear();ffpr::battle::announce_slot(1);expect(contains(L"Critical"),"number row retains the shared danger cue");
  hp.r=hp.g=hp.b=153.0f/255;hp.value=L"0";conditions={&ko_condition};
  spoken.clear();ffpr::battle::announce_active_status();expect(contains(L"KO")&&!contains(L"Critical"),"native current KO is read at zero HP");
  conditions.clear();hp.value=L"643";spoken.clear();ffpr::battle::announce_active_status();expect(!contains(L"KO"),"revival retires KO even while the old gray presentation remains");
  hp.r=hp.g=hp.b=1;hp.value=L"21";spoken.clear();ffpr::battle::announce_active_status();expect(!contains(L"Critical"),"a persistent Critical function and white low HP do not invent danger");
  hp.r=1;hp.g=hp.b=64.0f/255;hp.alpha=0;spoken.clear();ffpr::battle::announce_active_status();expect(!contains(L"Critical"),"transparent HP cannot disclose danger");hp.alpha=1;
  palette_ready=false;spoken.clear();ffpr::battle::announce_active_status();expect(!contains(L"Critical"),"unavailable native palette fails closed");palette_ready=true;
 }
 // Leave the shared party fixture in its original ready state.
 set(unit,"info",nullptr);name.value=L"Firion";hp.value=maximum.value=L"1900";hp.r=hp.g=hp.b=1;
 ffpr::battle::g_execution_player=nullptr;
 // Exercise the registered battle I query with the native active member/target.
 ffpr::battle::install();
 {
  ffpr::system::install();
  Node menu, group, panel, character, view, empty, not_shown;
  Node name=make_text(L"Cyan"), hp=make_text(L"571"), max_hp=make_text(L"897"),
       lv=make_text(L"23"), level=make_text(L"Lv."), exp=make_text(L"3839"), next=make_text(L"Next Level in");
  next.active=true;not_shown.active=false;not_shown.value=L"999";
  List groups{&group},panels{&panel},rows{&empty,&character};
  set(menu,"<IsOpne>k__BackingField",reinterpret_cast<void*>(1));
  set(menu,"subMenuList",&groups);set(group,"<SubMenuList>k__BackingField",&panels);
  set(panel,"contentList",&rows);set(character,"view",&view);view.kind=3;
  set(view,"nameText",&name);set(view,"currentHpText",&hp);set(view,"maxHpText",&max_hp);
  set(view,"fixedLevelText",&level);set(view,"currentLevelText",&lv);set(view,"fixedNextText",&next);set(view,"nextExpText",&exp);
  set(view,"currentMpText",&not_shown);owners["MainMenuController"]=&menu;
  battle_active=false;spoken.clear();
  expect(queries::is("FieldMenu.PartyOverviewActive"),"the open native overview owns the slot shortcuts");
  actions::run("BattleParty.Slot1");actions::run("BattleParty.Slot2");
  expect(spoken==std::vector<std::wstring>{L"Cyan, HP 571/897, Lv. 23, Next Level in 3839"},
      "overview slot keys respect native row indices, actual vitals and displayed level ordering");
  spoken.clear();menu.command=1;actions::run("BattleParty.Slot2");
  expect(!queries::is("FieldMenu.PartyOverviewActive")&&spoken.empty(),"main menu subpanes give up the overview slot keys");
  menu.command=0;active_menus.insert(menu_state::POPUP);actions::run("BattleParty.Slot2");
  expect(!queries::is("FieldMenu.PartyOverviewActive")&&spoken.empty(),"a popup cannot borrow the background overview");
  active_menus.erase(menu_state::POPUP);main_menu=false;actions::run("BattleParty.Slot2");
  expect(!queries::is("FieldMenu.PartyOverviewActive")&&spoken.empty(),"the field cannot borrow the cached menu slot keys");
  owners.erase("MainMenuController");main_menu=true;battle_active=true;
 }
 std::array<Node,8> battle_counts;List battle_charges;
 for(auto& cell:battle_counts){cell=make_text(L"2");battle_charges.push_back(&cell);}set(view,"currentLvMpTextList",&battle_charges);
 for(auto id:{game::Id::FF1,game::Id::FF3}) {
  fixture::game=id;active_menus={menu_state::BATTLE_COMMAND};ffpr::battle::g_execution_player=&unit;
  for(bool auto_on:{false,true}) {
   autodetail=auto_on;auto details=text_queries.at("BattleParty.ChargeDetails")();
   expect(details.starts_with(L"Level 1 MP 2")&&details.ends_with(L"Level 8 MP 2")&&details.find(L"Firion")==details.npos&&details.find(L"HP")==details.npos&&details.find(L"Attack")==details.npos,"battle I reads only displayed MP levels with either Autodetail setting");
  }
  active_menus={menu_state::BATTLE_TARGET};ffpr::battle::g_focused_player=&unit;
  expect(text_queries.at("BattleParty.ChargeDetails")().starts_with(L"Level 1 MP 2"),"ally-target I uses the same MP-only payload");
 }
 active_menus.clear();ffpr::battle::g_execution_player=nullptr;ffpr::battle::g_focused_player=nullptr;autodetail=false;set(view,"currentLvMpTextList",nullptr);
 hp.value=L"1363";maximum.value=L"1605";command_text.value=L"Defend";
 command_text.active=false;expect(ffpr::battle::displayed_player(&copy)==L"Firion, HP 1363/1605, MP 10","hidden command text is not disclosed");name.value=L"Rydia";hp.value=maximum.value=L"30";
 Node cursor,anchor,empty_row;cursor.parent=&anchor;set(view,"cursorParent",&anchor);List raw_slots{&empty_row,&row};
 expect(displayed::cursor_row(&cursor,&raw_slots)==&row,"field/formation focus follows native cursor anchor despite empty first slot and separate row GameObject");
 name.alpha=0;expect(ffpr::battle::displayed_player(&unit).empty(),"fully transparent names do not disclose a target");name.alpha=1;
 Node window,portrait_owner,portrait=image(),front,back;window.command=5;portrait.parent=&front;set(row,"menuCharacterController",&portrait_owner);set(portrait_owner,"characterImageView",&portrait);set(view,"frontParent",&front);set(view,"backParent",&back);
 expect(displayed::formation_row(&window,&row)==L"Front Row","Formation row uses displayed portrait parent");portrait.parent=&back;expect(displayed::formation_row(&window,&row)==L"Back Row","whole FF4 formation shift reports actual resulting row");window.command=2;expect(displayed::formation_row(&window,&row).empty(),"magic/item/status selections never announce row");
 fixture::game=game::Id::FF6;Node esper,list_view,scroll,stone,stone_view,icon,equipped=image(),master=image();Node stone_name=make_text(L"Alexander"),desc=make_text(L"Divine Judgment: Sears all enemies with a beam of holy light."),cost_label=make_text(L"MP Cost"),cost=make_text(L"45");List stone_rows{&stone};List data{&unit};set(esper,"view",&list_view);set(esper,"contentDataList",&data);set(list_view,"scrollView",&scroll);set(scroll,"rows",&stone_rows);set(stone,"view",&stone_view);set(stone_view,"IconTextView",&icon);set(icon,"nameText",&stone_name);set(stone_view,"equipIcon",&equipped);set(stone_view,"masterImage",&master);set(list_view,"descriptionText",&desc);set(list_view,"fixedMpText",&cost_label);set(list_view,"mpValueText",&cost);
 ui::review::install();
 ffpr::ff6::install();
 Node ability_window,status_controller,status_view,terra_name=make_text(L"Terra"),job=make_text(L"Magitek Elite"),current_mp=make_text(L"585"),max_mp=make_text(L"713"),hidden_level=make_text(L"61");hidden_level.active=false;
 owners["AbilityWindowController"]=&ability_window;set(ability_window,"magicStoneListController",&esper);set(ability_window,"statusController",&status_controller);set(status_controller,"view",&status_view);set(status_view,"nameText",&terra_name);set(status_view,"jobNameText",&job);set(status_view,"currentMpText",&current_mp);set(status_view,"maxMpText",&max_mp);set(status_view,"currentLevelText",&hidden_level);
 ffpr::ff6::o_ListSelectContent=&list_select;ffpr::ff6::d_ListSelectContent(&esper,0,0,nullptr);tick();expect(contains(L"Alexander, Equipped, Mastered, MP Cost 45")&&ui::review::active(),"Esper list reads equip marker through native virtual-scroll lookup and builds current panel buffer");spoken.clear();ui::review::details();expect(contains(L"Divine Judgment")&&contains(L"45")&&!contains(L"Terra")&&!contains(L"61"),"Esper-only list buffer excludes active-character header and retains current description/cost");
 Node details,detail_view,spell,spell_view,spell_icon,holy=make_text(L"Holy"),progress=make_text(L"100"),percent=make_text(L"%"),rate=make_text(L"2"),times=make_text(L"x"),progress_label=make_text(L"Progress"),rate_label=make_text(L"Acquisition Rate"),level_label=make_text(L"At level up:"),strength=make_text(L"Strength"),plus=make_text(L"+"),bonus=make_text(L"2");List spells{&spell};set(details,"view",&detail_view);set(detail_view,"nameText",&stone_name);set(detail_view,"targetEquipeedIcon",&equipped);set(detail_view,"masterImage",&master);set(detail_view,"skillLevelText",&progress_label);set(detail_view,"acquisitionRatetext",&rate_label);set(detail_view,"contents",&spells);set(spell,"view",&spell_view);set(spell_view,"magicNameText",&spell_icon);set(spell_icon,"nameText",&holy);set(spell_view,"skillLevelText",&progress);set(spell_view,"percentText",&percent);set(spell_view,"acquisitionRateText",&rate);set(spell_view,"multiplicationText",&times);set(spell_view,"masterImage",&master);set(detail_view,"levelUpText",&level_label);set(detail_view,"parameterNameText",&strength);set(detail_view,"parameterFixText",&plus);set(detail_view,"parameterValueText",&bonus);set(detail_view,"descriptionText",&desc);set(detail_view,"fixedMpText",&cost_label);set(detail_view,"mpValueText",&cost);
 set(ability_window,"magicStoneDetailsController",&details);
 ffpr::ff6::o_DetailsShow=&show;ffpr::ff6::o_DetailsUpdateView=&details_update;
 spoken.clear();ffpr::ff6::d_DetailsShow(&details,nullptr,nullptr,nullptr,nullptr);
 ffpr::ff6::d_DetailsUpdateView(&details,nullptr,nullptr,nullptr);tick();tick();
 spoken.clear();ui::review::details();
 expect(contains(L"Divine Judgment")&&contains(L"MP Cost 45")&&!contains(L"Holy"),
        "I reads the visible summon footer on the heading");
 spoken.clear();ui::review::current();ui::review::next();
 expect(spoken==std::vector<std::wstring>{L"Progress, Acquisition Rate",L"At level up: Strength + 2"},
        "the arrow buffer contains only the column headings and nonselectable bonus");
 Node replacement;replacement.id=2;stone_name.value=L"Ramuh";spoken.clear();ffpr::ff6::d_DetailsUpdateView(&details,nullptr,&replacement,nullptr);tick();expect(contains(L"Ramuh, Equipped"),"native details highlight change announces the newly selected Esper and its equip marker");
 spoken.clear();ui::review::next();
 expect(ui::review::index()==1,"details review is on the level-up bonus");
 ffpr::ff6::read_details(&details,false);
 ui::review::previous();
 ffpr::ff6::read_details(&details,false);
 spoken.clear();tick();tick();
 expect(spoken==std::vector<std::wstring>{L"Progress, Acquisition Rate"}&&ui::review::index()==0,
        "a same-Esper view refresh keeps the review position and replays Up during publication");
 {
  namespace esper_ui = ffpr::ff6;
  const auto previous_owner=frame::g_main_tid;
  frame::g_main_tid=GetCurrentThreadId();
  Node native_cursor, reflect, reflect_view, reflect_icon, reflect_name=make_text(L"Reflect");
  Node reflect_progress=make_text(L"0"), reflect_rate=make_text(L"5");
  native_cursor.id=-1;
  set(details,"selectCursor",&native_cursor);
  set(reflect,"view",&reflect_view);
  set(reflect_view,"magicNameText",&reflect_icon);
  set(reflect_icon,"nameText",&reflect_name);
  set(reflect_view,"skillLevelText",&reflect_progress);
  set(reflect_view,"percentText",&percent);
  set(reflect_view,"multiplicationText",&times);
  set(reflect_view,"acquisitionRateText",&reflect_rate);
  spells.push_back(&reflect);
  esper_ui::o_select_detail_spell=+[](void* self,int32_t index,const void*) {
   auto* owner=static_cast<Node*>(self);
   static_cast<Node*>(get(*owner,"selectCursor"))->id=index;
   auto* view=static_cast<Node*>(get(*owner,"view"));
   static_cast<Node*>(get(*view,"descriptionText"))->value=L"Protects the target.";
  };
  esper_ui::o_select_detail_heading=+[](void* self,void*,const void*) {
   static_cast<Node*>(get(*static_cast<Node*>(self),"selectCursor"))->id=-1;
  };
  spoken.clear();
  expect(queries::is("ReviewBuffer.IsInformation"),"Esper detail retains its supplemental arrow buffer");
  esper_ui::d_select_detail_spell(&details,0,nullptr);
  esper_ui::d_select_detail_spell(&details,1,nullptr);
  esper_ui::d_select_detail_spell(&details,1,nullptr);
  esper_ui::d_select_detail_heading(&details,&replacement,nullptr);
  esper_ui::d_select_detail_spell(&details,1,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Holy, 100%, x 2, Mastered",L"Reflect, 0%, x 5",
         L"Ramuh, Equipped, Mastered",L"Reflect, 0%, x 5"},
         "native movement and wrap announce the real spell or heading once per focus change");
  spoken.clear();
  ui::review::details();
  expect(spoken==std::vector<std::wstring>{L"Protects the target. MP Cost 45"},
         "I reads the newly focused spell description and MP cost");
  spoken.clear();
  reflect_name.active=false;
  esper_ui::d_select_detail_spell(&details,0,nullptr);
  esper_ui::d_select_detail_spell(&details,1,nullptr);
  esper_ui::d_select_detail_spell(&details,32,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Holy, 100%, x 2, Mastered"},
         "unrendered and out-of-range rows stay silent");
  details.active=false;
  esper_ui::d_select_detail_heading(&details,&replacement,nullptr);
  expect(spoken.size()==1,"a hidden detail controller cannot announce focus");
  details.active=true;
  spells.pop_back();
  desc.value=L"Divine Judgment: Sears all enemies with a beam of holy light.";
  set(details,"selectCursor",nullptr);
  frame::g_main_tid=previous_owner;
 }
 {
  Node menu_character, roster_character, former_owner;
  List candidates{&roster_character};
  former_owner.id=2;
  const auto previous_owner=frame::g_main_tid;
  frame::g_main_tid=GetCurrentThreadId();
  extra_methods["get_MagicStoneId"]=reinterpret_cast<void*>(+[](void* object,const void*){return static_cast<Node*>(object)->id;});
  ffpr::ff6::o_set_equipped_stone=+[](void* member,int32_t id,const void*) {
      static_cast<Node*>(member)->id=id;
  };
  ffpr::ff6::o_equip_stone=+[](void*,void*,void* candidates,bool popup,const void*){
      if(popup)return;
      auto* member=static_cast<Node*>(static_cast<List*>(candidates)->front());
      ffpr::ff6::d_set_equipped_stone(member,member->id==1?0:1,nullptr);
  };
  ffpr::ff6::o_equip_stone_init=+[](void* view,const void*){
      auto* member=get(*static_cast<Node*>(view),"fixtureRosterMember");
      ffpr::ff6::d_set_equipped_stone(member,2,nullptr);
  };
  set(details,"fixtureRosterMember",&roster_character);
  spoken.clear();ffpr::ff6::d_equip_stone(&details,&menu_character,&candidates,true,nullptr);
  expect(spoken.empty(),"opening the magicite transfer prompt does not speak an uncommitted change");
  details.active=false;
  ffpr::ff6::d_equip_stone(&details,&menu_character,&candidates,false,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Equipped"}&&menu_character.id==0&&roster_character.id==1,
         "direct list confirm announces the roster write even though the hidden details controller holds a separate copy");
  spoken.clear();ffpr::ff6::d_equip_stone(&details,&menu_character,&candidates,false,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Unequipped"}&&roster_character.id==0,
         "direct list removal confirms the roster write to an empty slot");
  details.active=true;
  spoken.clear();ffpr::ff6::d_set_equipped_stone(&former_owner,0,nullptr);
  expect(spoken.empty(),"transfer cleanup of the former owner is not a separate player removal");
  ffpr::ff6::d_equip_stone_init(&details,nullptr);
  ffpr::ff6::d_equip_stone_init(&details,nullptr);
  expect(spoken==std::vector<std::wstring>{L"Equipped"}&&roster_character.id==2,
         "accepted transfer announces the committed assignment once, and an unchanged write is silent");
  extra_methods.erase("get_MagicStoneId");
  frame::g_main_tid=previous_owner;
 }

 // Same cursor, two native pages: return must rebuild without a SelectContent callback.
 Node list_cursor;set(esper,"selectCursor",&list_cursor);
 ffpr::ff6::o_details_ready=&phase;
 esper.active=false;spoken.clear();ffpr::ff6::d_DetailsShow(&details,nullptr,nullptr,&replacement,nullptr);
 ffpr::ff6::d_DetailsUpdateView(&details,nullptr,&replacement,nullptr);
 ffpr::ff6::d_details_ready(&details,nullptr);tick();tick();spoken.clear();ui::review::details();
 expect(contains(L"Divine Judgment")&&!contains(L"Terra"),"details native ready phase restores the heading footer on Q with unchanged Esper identity");
 on_details_show=[&]{ffpr::ff6::d_DetailsUpdateView(&details,nullptr,&replacement,nullptr);ffpr::ff6::d_details_ready(&details,nullptr);};
 spoken.clear();ffpr::ff6::d_DetailsShow(&details,nullptr,nullptr,&replacement,nullptr);tick();tick();
 expect(contains(L"Ramuh, Equipped")&&ui::review::active(),"Show cannot cancel its nested native state-entry UpdateView/ready publication");on_details_show={};
 ffpr::ff6::reset_esper_list_guard();details.active=false;esper.active=true;spoken.clear();
 ffpr::ff6::refresh_esper_list(&ability_window);tick();tick();spoken.clear();ui::review::details();
 expect(contains(L"Divine Judgment")&&!contains(L"Holy, 100%")&&!contains(L"Terra"),"return to list rebuilds current panel without moving the native cursor");
 // An unowned, rendered blank slot must replace stale/pending content, including I.
 Node blank_data,blank_row,blank_view,blank_icon,blank_name=make_text(L"");blank_data.owned=false;
 set(blank_row,"view",&blank_view);set(blank_view,"IconTextView",&blank_icon);set(blank_icon,"nameText",&blank_name);
 data.push_back(&blank_data);data.push_back(&blank_data);stone_rows.push_back(&blank_row);stone_rows.push_back(&blank_row);
 spoken.clear();ffpr::ff6::d_ListSelectContent(&esper,1,0,nullptr);tick();
 expect(spoken==std::vector<std::wstring>{L"Empty"},"unowned visible blank speaks Empty once");
 spoken.clear();ui::review::details();expect(spoken==std::vector<std::wstring>{L"Empty"}&&ffpr::ff6::esper_details_reannounce_text()==L"Empty","blank buffer and manual details contain only Empty, without hidden Esper name or prior footer");
 spoken.clear();ffpr::ff6::d_ListSelectContent(&esper,2,0,nullptr);tick();expect(spoken==std::vector<std::wstring>{L"Empty"},"moving to another blank slot remains an announcement event");
 spoken.clear();ffpr::ff6::d_ListSelectContent(&esper,0,0,nullptr);tick();expect(contains(L"Ramuh, Equipped"),"blank to former Esper speaks its name again despite the retained local text guard");
 ffpr::ff6::d_ListSelectContent(&esper,0,0,nullptr);ffpr::ff6::d_ListSelectContent(&esper,1,0,nullptr);tick();spoken.clear();ui::review::details();
 expect(spoken==std::vector<std::wstring>{L"Empty"},"obsolete queued named buffer cannot replace the latest blank");
 stone_rows[1]=nullptr;spoken.clear();ffpr::ff6::d_ListSelectContent(&esper,1,0,nullptr);tick();
 expect(spoken.empty()&&!ui::review::active()&&ffpr::ff6::esper_details_reannounce_text().empty(),"unready virtual row cancels stale information without prematurely announcing Empty");
 stone_rows[1]=&blank_row;ffpr::ff6::d_ListSelectContent(&esper,1,0,nullptr);tick();
 ffpr::ff6::reset_esper_list_guard();ffpr::ff6::refresh_esper_list(&ability_window);ffpr::ff6::reset_esper_list_guard();tick();expect(!ui::review::active(),"rapid page return then close cancels pending native reads");
 ffpr::ff6::reset_esper_list_guard();expect(!ui::review::active(),"closing Esper context cancels queued buffer work");
 // Reproduce the four rendered rows from the Medusa report. The registration
 // is production Battle.Party; input dispatch/catalog are checked separately.
 Node four_owner;std::array<Node,4> four_rows,four_views,four_names,four_hp,four_max;List four;
 const wchar_t* names[]={L"Corrad",L"Rae",L"Robyn",L"Ryco"};
 const wchar_t* current[]={L"187",L"239",L"219",L"255"};
 const wchar_t* maxima[]={L"254",L"239",L"245",L"255"};
 for(int i=0;i<4;++i) {
  four_names[i]=make_text(names[i]);four_hp[i]=make_text(current[i]);four_max[i]=make_text(maxima[i]);
  set(four_rows[i],"view",&four_views[i]);set(four_views[i],"nameText",&four_names[i]);
  set(four_views[i],"currentHpText",&four_hp[i]);set(four_views[i],"maxHpText",&four_max[i]);four.push_back(&four_rows[i]);
 }
 set(four_owner,"contentList",&four);set(four_owner,"targetSelectContentList",&empty);
 ffpr::battle::g_party_owners.clear();ffpr::battle::observe_target_party(&four_owner);autodetail=false;
 const input::Key check_keys[]{input::Key::Slash,input::Key::Period,input::Key::Comma,input::Key::M,input::Key::N};
 expect(party_keys.size()==5&&!party_keys.count(input::Key::Alpha2)&&!party_keys.count(input::Key::Alpha3),"exactly five party bindings leave native keyboard L/R2/3 unbound");
 for(int n=1;n<=6;++n)for(int i=0;i<5;++i) {
  fixture::game=static_cast<game::Id>(n);spoken.clear();
  const auto action=party_keys.at(check_keys[i]);
  expect(action=="BattleParty.Slot"+std::to_string(i+1),"production punctuation/M/N registration maps each key to its own slot action");
  party_actions.at(action)();
  expect(i<4 ? spoken==std::vector<std::wstring>{std::wstring(names[i])+L", HP "+current[i]+L"/"+maxima[i]} : spoken.empty(),
         "all-six party actions read the requested rendered row and reject absent fifth slots");
 }
 Node fifth_row,fifth_view,fifth_name=make_text(L"Yang"),fifth_hp=make_text(L"321"),fifth_max=make_text(L"432");
 set(fifth_row,"view",&fifth_view);set(fifth_view,"nameText",&fifth_name);set(fifth_view,"currentHpText",&fifth_hp);set(fifth_view,"maxHpText",&fifth_max);
 four.push_back(&fifth_row);fixture::game=game::Id::FF4;spoken.clear();party_actions.at("BattleParty.Slot5")();
 expect(spoken==std::vector<std::wstring>{L"Yang, HP 321/432"},"FFIV's fifth displayed party slot is independently readable without becoming the active actor");
 four.pop_back();
 four_views[1].active=false;spoken.clear();party_actions.at("BattleParty.Slot2")();party_actions.at("BattleParty.Slot4")();
 expect(spoken==std::vector<std::wstring>{L"Ryco, HP 255/255"},"hidden slot2 stays silent without renumbering visible slot4");
 // The ordinary HUD is hidden while these lists have focus. Replay the
 // registered keys against the normal native update, with stale HUD text and
 // a newer target-only owner to ensure neither drives the submenu read.
 {
  std::array<Node,5> players,characters,infos,parameters,mp_fields;
  std::array<Node*,5> party_rows{&four_rows[0],&four_rows[1],&four_rows[2],&four_rows[3],&fifth_row};
  List roster;
  for(int i=0;i<5;++i){
   characters[i].value=i<4?names[i]:L"Yang";
   parameters[i].hp=20+i;parameters[i].max_hp=30+i;parameters[i].mp=10+i;
   set(players[i],"owned",&characters[i]);set(players[i],"info",&infos[i]);set(infos[i],"parameter",&parameters[i]);
   set(*party_rows[i],"<TargetData>k__BackingField",&players[i]);
   auto* slot_view=static_cast<Node*>(get(*party_rows[i],"view"));
   slot_view->active=false;mp_fields[i]=make_text(L"999");set(*slot_view,"currentMpText",&mp_fields[i]);
   roster.push_back(&players[i]);
  }
  set(four_owner,"<PlayerList>k__BackingField",&roster);
  ffpr::battle::o_update=&fixture::update;
  ffpr::battle::d_update(&four_owner,&roster,false,nullptr);
  for(auto& handler:status_events.at(events::Kind::BattleStart))handler();
  ffpr::battle::d_update(&hidden_party,&roster,true,nullptr);
  for(int game_number=1;game_number<=6;++game_number){
   fixture::game=static_cast<game::Id>(game_number);
   if(game_number==4)four.push_back(&fifth_row);
   for(auto menu:{menu_state::BATTLE_MAGIC,menu_state::BATTLE_ITEM,menu_state::BATTLE_TARGET}){
    active_menus={menu};
    for(int i=0;i<5;++i){
     spoken.clear();party_actions.at(party_keys.at(check_keys[i]))();
     const auto expected=characters[i].value+L", HP "+std::to_wstring(parameters[i].hp)+L"/"+
       std::to_wstring(parameters[i].max_hp)+L", MP "+std::to_wstring(parameters[i].mp);
     expect(i<4||game_number==4?spoken==std::vector<std::wstring>{expected}:spoken.empty(),
            "battle Magic, Items, and targeting keys read live status in original order and skip absent slots");
    }
   }
   if(game_number==4)four.pop_back();
  }
  Node ko;ko.id=5;ko.command=5;ko.value=L"KO";List applied{&ko};
  parameters[1].hp=0;parameters[1].mp=7;set(parameters[1],"conditions",&applied);
  spoken.clear();party_actions.at(party_keys.at(check_keys[1]))();
  expect(spoken==std::vector<std::wstring>{characters[1].value+L", HP 0/31, MP 7, KO"},"submenu reads current vitals and applied condition after the native row was hidden");
  battle_active=false;spoken.clear();party_actions.at(party_keys.at(check_keys[1]))();
  expect(spoken.empty(),"a stale submenu flag outside battle cannot expose a retained row");battle_active=true;
  active_menus.clear();spoken.clear();party_actions.at(party_keys.at(check_keys[1]))();
  expect(spoken.empty(),"closing a battle submenu restores the visible-row boundary");
  for(auto* party_row:party_rows){
   set(*party_row,"<TargetData>k__BackingField",nullptr);
   set(*static_cast<Node*>(get(*party_row,"view")),"currentMpText",nullptr);
  }
  set(four_owner,"<PlayerList>k__BackingField",nullptr);
  for(auto& handler:status_events.at(events::Kind::BattleEnd))handler();
  ffpr::battle::o_update=nullptr;
 }
 // Current ally conditions must own all three readers even when the native
 // rotating status column still displays a previous condition. This boundary
 // fixture reproduces the reported revived Robyn/Reflect cases on actual code.
 Node live_owner,live_row,live_view,live_unit,live_copy,live_owned,live_info,live_parameter;
 Node live_name=make_text(L"Robyn"),live_hp=make_text(L"643"),live_max=make_text(L"1430");
 Node status_ui,live_status_view,stale_text=make_text(L"KO"),reflect=make_text(L"Reflect"),reflect_function;
 reflect.id=413;reflect.command=413;live_owned.id=3;
 set(live_unit,"owned",&live_owned);set(live_copy,"owned",&live_owned);
 set(live_unit,"info",&live_info);set(live_info,"parameter",&live_parameter);
 set(reflect_function,"condition",&reflect);List live_functions{&reflect_function},live_conditions{&reflect};
 set(live_info,"functions",&live_functions);set(live_parameter,"conditions",&live_conditions);
 set(live_row,"view",&live_view);set(live_row,"<TargetData>k__BackingField",&live_unit);
 set(live_view,"nameText",&live_name);set(live_view,"currentHpText",&live_hp);set(live_view,"maxHpText",&live_max);
 set(live_row,"condtionController",&status_ui);set(status_ui,"view",&live_status_view);
 List stale_texts{&stale_text};set(live_status_view,"texts",&stale_texts);List live_rows{&live_row};
 set(live_owner,"contentList",&live_rows);set(live_owner,"targetSelectContentList",&empty);
 ffpr::battle::g_party_owners.clear();ffpr::battle::observe_target_party(&live_owner);
 ffpr::battle::g_execution_player=&live_unit;autodetail=false;
 for(int n=1;n<=6;++n){
  fixture::game=static_cast<game::Id>(n);stale_text.value=L"KO";live_functions={&reflect_function};live_conditions={&reflect};
  for(int reader=0;reader<3;++reader){
   spoken.clear();if(reader==0)ffpr::battle::announce_active_status();else if(reader==1)ffpr::battle::announce_slot(1);else spoken.push_back(ffpr::battle::displayed_player(&live_copy));
   expect(contains(L"Reflect")&&!contains(L"KO"),"all-six H/number/target use current Reflect and reject the stale KO column");
  }
  stale_text.value=L"Reflect";live_functions.clear();live_conditions.clear();
  for(int reader=0;reader<3;++reader){
   spoken.clear();if(reader==0)ffpr::battle::announce_active_status();else if(reader==1)ffpr::battle::announce_slot(1);else spoken.push_back(ffpr::battle::displayed_player(&live_copy));
   expect(!contains(L"Reflect"),"all-six H/number/target immediately retire removed Reflect despite a stale rendered column");
  }
  live_conditions={&reflect};
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view)==std::vector<std::wstring>{L"Reflect"},"current parameter conditions work independently of battle functions");
  live_conditions.clear();live_functions={&reflect_function,&reflect_function};
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view)==std::vector<std::wstring>{L"Reflect"},"permanent/function-only conditions and stacked functions retain one native identity");
  live_conditions={&reflect};
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view)==std::vector<std::wstring>{L"Reflect"},"same native ID in both sources is one condition, without text deduplication");
  Node same_label=reflect,unnamed,invalid; same_label.id=414;unnamed.id=999;invalid.value=L"invalid";
  live_conditions={&reflect,&same_label,&unnamed,&invalid,nullptr};live_functions={nullptr,&reflect_function};
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view)==std::vector<std::wstring>({L"Reflect",L"Reflect"}),"distinct IDs with equal labels remain distinct; unnamed/null/invalid conditions are skipped");
  live_conditions.assign(129,&reflect);const auto before_calls=native_calls;
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view).empty()&&native_calls-before_calls<32,"oversized current storage is rejected before traversal");
  live_conditions.clear();live_functions.assign(129,&reflect_function);
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view).empty(),"oversized function storage is rejected before traversal");
  live_functions.clear();set(live_info,"parameter",nullptr);
  expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view).empty(),"unready parameter and empty functions cannot reuse an old status");set(live_info,"parameter",&live_parameter);
  expect(ffpr::battle::party_status::current_lines(nullptr,&live_view).empty(),"missing ally data cannot borrow another ally's conditions");
  live_conditions={&reflect};live_view.active=false;spoken.clear();ffpr::battle::announce_slot(1);
  expect(spoken.empty()&&ffpr::battle::displayed_player(&live_copy).empty(),"hidden rows cannot expose current internal ally state");live_view.active=true;
 }
 {
  fixture::game=game::Id::FF5;
  live_conditions={&reflect};
  ffpr::battle::boss_visuals::fixture_pull=50;
  spoken.clear();ffpr::battle::announce_slot(1);
  expect(!spoken.empty()&&spoken.back().ends_with(L"Reflect, Atomos pull 50%"),
         "the party status announces Atomos progress after the conditions");
  ffpr::battle::boss_visuals::fixture_pull.reset();
 }
 {
  struct StatusCase { game::Id title; int id, type; const wchar_t* native_name; const wchar_t* expected; };
  constexpr StatusCase statuses[] = {
   {game::Id::FF1, 9, 10, L"", L"Poison"},
   {game::Id::FF2, 10, 10, L"Venom", L"Venom"},
   {game::Id::FF2, 13, 204, L"", L"Poison"},
   {game::Id::FF3, 13, 401, L"Mini", L"Mini"},
   {game::Id::FF4, 15, 403, L"Pig", L"Pig"},
   {game::Id::FF5, 37, 32, L"Old", L"Old"},
   {game::Id::FF6, 13, 601, L"", L"Imp"},
  };
  for (const auto& status : statuses) {
   fixture::game = status.title;
   Node condition, function;
   condition.id = status.id;
   condition.command = status.type;
   condition.value = status.native_name;
   set(function,"condition",&condition);
   const std::wstring target_line = std::wstring(L"Robyn, HP 643/1430, ") + status.expected;
   live_conditions = {&condition};
   live_functions.clear();
   expect(ffpr::battle::displayed_player(&live_copy) == target_line,
          "spell targeting reads the active condition from the selected ally");
   live_conditions.clear();
   live_functions = {&function};
   expect(ffpr::battle::displayed_player(&live_copy) == target_line,
          "spell targeting includes an active condition carried by a battle function alone");
   live_functions.clear();
   expect(ffpr::battle::displayed_player(&live_copy) == L"Robyn, HP 643/1430",
          "cleared conditions disappear on the next target read");
  }
  fixture::game = game::Id::FF5;
  Node old, alternate, old_function;
  old.id = 37;
  alternate.id = 114;
  old.command = alternate.command = 32;
  set(old_function,"condition",&alternate);
  live_conditions = {&old};
  live_functions = {&old_function};
  expect(ffpr::battle::displayed_player(&live_copy) == L"Robyn, HP 643/1430, Old",
         "the two native variants describe one active Old status between visible poses");
  live_conditions.clear();
  live_functions.clear();
 }
 // Corrad and Ryko carry independent current conditions. Reordering visible
 // rows changes number ownership, while H/targeting retain native ally identity.
 Node second_row,second_view,second_unit,second_owned,second_info,second_parameter;
 Node second_name=make_text(L"Ryko"),second_hp=make_text(L"100"),second_max=make_text(L"500");
 second_owned.id=4;set(second_unit,"owned",&second_owned);set(second_unit,"info",&second_info);
 set(second_info,"parameter",&second_parameter);List second_conditions{&reflect};set(second_parameter,"conditions",&second_conditions);
 set(second_row,"view",&second_view);set(second_row,"<TargetData>k__BackingField",&second_unit);
 set(second_view,"nameText",&second_name);set(second_view,"currentHpText",&second_hp);set(second_view,"maxHpText",&second_max);
 live_name.value=L"Corrad";live_conditions={&reflect};live_functions.clear();live_rows={&live_row,&second_row};
 for(int n=1;n<=6;++n){
  fixture::game=static_cast<game::Id>(n);spoken.clear();ffpr::battle::announce_slot(1);ffpr::battle::announce_slot(2);
  expect(spoken==std::vector<std::wstring>({L"Corrad, HP 643/1430, Reflect",L"Ryko, HP 100/500, Reflect"}),"two allies each read their current Reflect on the number row");
  live_rows={&second_row,&live_row};spoken.clear();ffpr::battle::announce_slot(1);ffpr::battle::announce_active_status();
  expect(spoken==std::vector<std::wstring>({L"Ryko, HP 100/500, Reflect",L"Corrad, HP 643/1430, Reflect"}),"numbering follows displayed rows while H remains on the current actor");
  second_conditions.clear();expect(ffpr::battle::displayed_player(&second_unit)==L"Ryko, HP 100/500","removing one ally's Reflect does not use the other ally's state");
  second_conditions={&reflect};live_rows={&live_row,&second_row};
 }
 {
  namespace b=ffpr::battle;
  Node turn_command,enemy;enemy.kind=9;enemy.value=L"Enemy";
  live_unit.value=L"Corrad";second_unit.value=L"Ryko";
  const auto previous_menus=active_menus;const auto previous_command=owners["BattleCommandSelectController"];
  const auto previous_player=b::g_execution_player;const auto previous_name=b::g_execution_name;
  const auto previous_ongoing=b::g_action_ongoing;const auto previous_focus=b::g_focused_player;
  const auto previous_input=input_actor;input_actor=&second_owned;second_owned.value=L"Ryko";
  owners["BattleCommandSelectController"]=&turn_command;set(turn_command,"targetData",&second_owned);
  for(int n:{4,5,6}) {
   fixture::game=static_cast<game::Id>(n);
   for(const auto* context:{menu_state::BATTLE_COMMAND,menu_state::BATTLE_MAGIC,menu_state::BATTLE_ITEM,menu_state::BATTLE_TARGET}) {
    active_menus={context};b::action_actor_started(&enemy);spoken.clear();b::announce_active_turn();
    expect(spoken==std::vector<std::wstring>{L"Ryko's turn"},"ATB enemy execution cannot replace the ready command/submenu character in T");
    expect(b::acting_party_unit()==&second_unit,"appearance follows the ready actor in every command context");
   }
   active_menus={menu_state::BATTLE_COMMAND};b::action_actor_started(&live_unit);spoken.clear();b::announce_active_turn();
   expect(spoken==std::vector<std::wstring>{L"Ryko's turn"},"ATB ready command owner outranks a different executing party member");
   spoken.clear();b::announce_active_status();expect(!spoken.empty()&&spoken.front().starts_with(L"Ryko,"),"ATB H follows the character whose command menu owns input");
   second_view.active=false;b::action_actor_started(&enemy);spoken.clear();b::announce_active_turn();
   expect(spoken==std::vector<std::wstring>{L"Ryko's turn"},"ATB T retains its admitted rooted commander when a target/animation panel hides that party row");second_view.active=true;
   active_menus.clear();b::action_actor_started(&enemy);spoken.clear();b::announce_active_turn();
   expect(spoken==std::vector<std::wstring>{L"No active character"},"T never labels an enemy action as a character turn");
   expect(!b::acting_party_unit(),"an enemy action has no party appearance owner");
   b::g_focused_player=&live_unit;spoken.clear();b::announce_active_status();
   expect(spoken==std::vector<std::wstring>{L"No active character"},"H retains its previous non-party-action behavior despite an old party focus marker");
   b::action_actor_started(&live_unit);spoken.clear();b::announce_active_turn();
   expect(spoken==std::vector<std::wstring>{L"Corrad's turn"},"executing party turns remain available without a command menu");
   expect(b::acting_party_unit()==&live_unit,"appearance uses the admitted executing actor outside the command menus");
   b::action_actor_finished();spoken.clear();b::announce_active_turn();
   expect(spoken==std::vector<std::wstring>{L"No active character"},"finished action cannot turn an old focus marker into a new ready turn");
   expect(!b::acting_party_unit(),"the previous party focus supplies no appearance after execution");
  }
  active_menus=previous_menus;owners["BattleCommandSelectController"]=previous_command;
  b::g_execution_player=previous_player;b::g_execution_name=previous_name;
  b::g_action_ongoing=previous_ongoing;b::g_focused_player=previous_focus;
  input_actor=previous_input;
 }
 live_rows={&live_row};fixture::game=game::Id::FF3;
 auto measure_episode=[&](const char* label){
  const auto calls=native_calls;const auto start=std::chrono::steady_clock::now();double peak=0;
  for(int i=0;i<1000;++i){
   spoken.clear();const auto begin=std::chrono::steady_clock::now();ffpr::battle::announce_active_status();ffpr::battle::announce_slot(1);spoken.push_back(ffpr::battle::displayed_player(&live_copy));
   peak=std::max(peak,std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-begin).count());
  }
  std::printf("Live-status H+number+target episode %s: 1000 episodes %.3f ms aggregate, %.3f us peak; %llu fake-native calls/episode; game-frame/audible cost unmeasured\n",label,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count(),peak,static_cast<unsigned long long>((native_calls-calls)/1000));
 };
 live_conditions.clear();measure_episode("no conditions");live_conditions={&reflect};measure_episode("current Reflect");
 std::array<Node,256> dense_conditions;std::array<Node,128> dense_functions;
 live_conditions.clear();live_functions.clear();
 for(int i=0;i<256;++i){dense_conditions[i].id=1000+i;dense_conditions[i].value=L"Reflect";if(i<128)live_conditions.push_back(&dense_conditions[i]);else{set(dense_functions[i-128],"condition",&dense_conditions[i]);live_functions.push_back(&dense_functions[i-128]);}}
 expect(ffpr::battle::party_status::current_lines(&live_unit,&live_view).size()==256,"both maximum ready sources fit the fixed native-ID bound without truncation");
 measure_episode("128 current + 128 distinct functions");
 expect(wrong==0,"renderer/native pointers remain exclusively on their owner thread");std::printf("Party/Esper actual-source renderer, targeting, formation and page buffers: %d failures\n",failed);return failed?1:0;
}
