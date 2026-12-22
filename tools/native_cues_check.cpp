// check-sources: bestiary/bestiary_reader.cpp field/event_labels.cpp field/npc_names.cpp field/vehicle_identity.cpp text.cpp dedup.cpp json.cpp
// Real interaction/status detours, real all-six policy and labels; fake native
// renderers and parked workers. No game, device, runtime probe or hidden stats.
#define main bestiary_fixture_main
#define FFPR_NATIVE_CUES_FIXTURE
#include "bestiary_check.cpp"
#undef FFPR_NATIVE_CUES_FIXTURE
#undef main
#include "../src/core/field/interaction_cue.cpp"
#include "../src/core/battle/enemy_status.cpp"
#include <fstream>
namespace fixture {
bool worker=false,ready=true,battle=true,status_on=true,speech=true,spoilers=false;
int wrong_owner=0,native_calls=0,map_id=0;
field::baked_route::Cell marker_cell{1,49,48};
std::map<int,Node*> vehicle_models;int model_count_override=-1,model_lookups=0;
std::vector<std::function<void()>> jobs;
json::Value labels,names,visuals;
std::array<std::optional<int>,2> shrine_switches;
List enemies;
void* status_plug(const void*){return &enemies;}
void* status_enemies(void*,const void*){return &enemies;}
std::wstring locale=L"en";
void native(){if(worker)++wrong_owner;}
void integer(Node& n,const char* field,int v){*reinterpret_cast<int*>(reinterpret_cast<char*>(&n)+offset(field))=v;}
void flush(){auto queued=std::move(jobs);jobs.clear();worker=true;for(auto& job:queued)job();worker=false;for(int i=0;i<5;++i)tick();}
struct NativeAnimationKey {
    void* header[2]{};
    int32_t length;
};
static_assert(offsetof(NativeAnimationKey, length) == il2cpp::kStringLengthOff);
NativeAnimationKey near_key{{},4}, front_key{{},5}, empty_key{{},0};
void leave_inline(Node& icon) { set(icon, "playingAnimKey", &empty_key); }
void play_near(void* icon,const void*) { ++native_calls; set(*static_cast<Node*>(icon), "playingAnimKey", &near_key); }
void play_front(void* icon,const void*) { ++native_calls; set(*static_cast<Node*>(icon), "playingAnimKey", &front_key); }
void hide_icon(void* icon,const void*) { ++native_calls; leave_inline(*static_cast<Node*>(icon)); }
void draw_icon(void* icon,bool enabled,const void*) { ++native_calls; integer(*static_cast<Node*>(icon), "rendererEnable", enabled); }
void no_init(void*,void*,void*,const void*){++native_calls;}
void play_effect(void* controller,void* effect,int asset,int type,const void*) {
    ++native_calls;
    auto* effects=static_cast<List*>(displayed::field(controller,"conditionEffectList"));
    if(!effects||!effect||std::find(effects->begin(),effects->end(),effect)!=effects->end())return;
    auto& entity=*static_cast<Node*>(effect);
    integer(entity,"effectId",asset);integer(entity,"conditionType",type);
    effects->push_back(effect);
}
void play_effect4(void* controller,void* effect,int asset,int type,bool,const void* mi) {
    play_effect(controller,effect,asset,type,mi);
}
int requested_art=0;
void* loaded_sprite=nullptr;
void init_enemy(void*,void* entity,int32_t,const void* mi){
    if(loaded_sprite)ffpr::battle::enemy_status::d_set_sprite(entity,loaded_sprite,mi);
}
void from_condition(void* self,void* entity,int32_t,const void* mi){
    if(requested_art)ffpr::battle::enemy_status::d_init_enemy(self,entity,requested_art,mi);
}
void set_sprite(void* entity,void* sprite,const void*){
    set(*static_cast<Node*>(displayed::field(entity,"characterSR")),"sprite",sprite);
}
void load(int n){for(auto [kind,file]:{std::pair{&labels,"eventlabels.json"},std::pair{&names,"translation.json"},std::pair{&visuals,"condition_visuals.json"}}){
    std::ifstream in("data/ff"+std::to_string(n)+"/"+file,std::ios::binary);
    const std::string raw{std::istreambuf_iterator<char>(in),{}};
    *kind=json::Value{}; // Match production's fresh per-game resource snapshot.
    if(!json::parse(raw,*kind))std::abort();
}}
}
namespace frame {
bool on_main_thread(){return !fixture::worker;}
void post(Task task){every_frame([task=std::move(task)]{task();return false;},"Post",1);}
}
namespace background {bool post(std::function<void()> job,Lane){fixture::jobs.push_back(std::move(job));return true;}}
namespace settings {
bool get_bool(const char* key,bool def){
    const std::string_view name(key);
    if(name=="EnemyStatusAnnouncements")return fixture::status_on;
    if(name=="SpeechEnabled")return fixture::speech;
    if(name=="StorylineSpoilers")return fixture::spoilers;
    if(name=="VisualDescriptions")return fixture::visual_descriptions;
    return def;
}}
namespace data {const json::Value& game_json(const char* kind){
    const std::string_view name(kind);
    return name=="conditionvisuals"?fixture::visuals:name=="translation"?fixture::names:fixture::labels;
}}
namespace modtext {const std::wstring& lang(){return fixture::locale;}}
namespace modtext {LocaleScope::LocaleScope(std::wstring){}LocaleScope::~LocaleScope(){}}
namespace displayed {
bool world_visible(void* p){fixture::native();return container_visible(p)&&static_cast<fixture::Node*>(p)->rendered;}
bool renderer_visible(void* p){fixture::native();return container_visible(p)&&static_cast<fixture::Node*>(p)->rendered;}
}
namespace fixture {int renderer_count=1;void* vehicle=nullptr;int vehicle_id=0;}
namespace unity {std::vector<void*> components_in_children(void* p,ref::Class&,bool){fixture::native();return std::vector<void*>(fixture::renderer_count,p);}void* get_component_in_children(void* p,ref::Class&,bool){fixture::native();return displayed::field(p,"shader");}}
namespace ffpr::system {bool is_field_navigation_ready(){return fixture::ready;}}
namespace field::map_state {
std::optional<int> ready_scenario_flag(int index)
{
    fixture::native();
    if (!fixture::ready || index < 167 || index > 168) return {};
    return fixture::shrine_switches[index-167];
}
}
namespace ffpr::dialogue {
std::wstring drawn_field_actor_art(void* p,std::wstring_view){
    return displayed::world_visible(p)?L"mo_ff5_n119_c00":L"";
}}
namespace field {
bool vehicle_type_of(void* p,int& type,int& id,std::wstring& message){fixture::native();
    if(p!=fixture::vehicle)return vehicle_identity_from_model(p,&fixture::vehicle_models,fixture::map_id,type,id,message);
    type=3;id=fixture::vehicle_id;message=L"Airship";return true;}
std::wstring vehicle_display_name(int,int,const std::wstring& message){fixture::native();return message;}
void* entity_property(void* p){return displayed::field(p,"property");}
int object_type_of(void* p){return p?ref::rd<int>(p,r::fPropObjectType):-1;}
std::wstring entity_name_from_property(void* p){return p?static_cast<fixture::Node*>(p)->words:L"";}
std::wstring npc_navigation_name(void* p,const std::wstring*)
{
    auto* property = entity_property(p);
    const auto raw = ref::rd_str(property, r::fPropName);
    const auto id = ref::rd<int>(property, r::fPropEntityId);
    const auto key = L"@actor/" + std::to_wstring(fixture::map_id) + L"/" + std::to_wstring(id) + L"/" + raw;
    const auto* row = fixture::names.get(key);
    const auto* label = row ? row->get(fixture::locale) : nullptr;
    return label ? label->s : entity_name_from_property(p);
}
npc_names::Label npc_display_label(const std::wstring& name){return npc_names::parse(name);}
int current_map_id_or_user_data(){fixture::native();return fixture::map_id;}
int game_object_layer(void*){fixture::native();return 9+fixture::marker_cell.layer;}
void* map_handle(){fixture::native();return &fixture::map_id;}
namespace baked_nav {
bool cell_at(void*,unity::Vec3,baked_route::Cell& cell){fixture::native();cell=fixture::marker_cell;return true;}
}
namespace r {
ref::Class kPropertyEntity{"Last.Map","PropertyEntity"};
ref::Field fPropName{kPropertyEntity,"<Name>k__BackingField"};
ref::Field fPropEntityId{kPropertyEntity,"<EntityId>k__BackingField"};
ref::Field fPropObjectType{kPropertyEntity,"<ObjectType>k__BackingField"};
ref::Class kPropertyEvent{"Last.Map","PropertyEvent"};
ref::Field fEventActionId{kPropertyEvent,"<ActionId>k__BackingField"};
ref::Field fEventScriptId{kPropertyEvent,"<ScriptId>k__BackingField"};
ref::Class kFieldTresureBox{"Last.Entity.Field","FieldTresureBox"};
ref::Class kFieldNonPlayer{"Last.Entity.Field","FieldNonPlayer"};
}
}
namespace unity {
void* transform(void* p){fixture::native();return p;}
Vec3 local_position(void*){fixture::native();return {};}
int dict_count(void* p){fixture::native();return fixture::model_count_override>=0?fixture::model_count_override:p?int(static_cast<std::map<int,fixture::Node*>*>(p)->size()):0;}
void* dict_reference(void* p,int32_t id){fixture::native();++fixture::model_lookups;if(!p)return nullptr;
    auto& models=*static_cast<std::map<int,fixture::Node*>*>(p);auto at=models.find(id);return at==models.end()?nullptr:at->second;}
}
namespace ffpr::battle {
ref::Class kBattleEnemyData{"Last.Battle","BattleEnemyData"};
bool in_battle(){return fixture::battle;}
bool battle_presentation_ready(){return fixture::battle&&fixture::ready;}
void* unit_info(void* unit){fixture::native();return displayed::field(unit,"info");}
void* info_functions(void* info){fixture::native();return displayed::field(info,"functions");}
void* function_condition(void* fn){fixture::native();return displayed::field(fn,"condition");}
std::wstring enemy_name(void* p){fixture::native();return static_cast<fixture::Node*>(p)->words;}
int condition_type(void* p){fixture::native();return p?*reinterpret_cast<int*>(reinterpret_cast<char*>(p)+fixture::offset("type")):0;}
std::wstring condition_name(void* p){fixture::native();return static_cast<fixture::Node*>(p)->words;}
std::wstring strip_icon(std::wstring_view s){return std::wstring(s);}
bool status_effect_drawn(void* effect,void* body,int,int& work){
    fixture::native();--work;return displayed::renderer_visible(effect)&&displayed::renderer_visible(body);
}
bool status_function_drawn(void* fn,void*,void* body,int,int& work){
    fixture::native();--work;return displayed::renderer_visible(fn)&&displayed::renderer_visible(body);
}
}
int main(){
    using namespace fixture;namespace interaction=field::interaction_cue;namespace status=ffpr::battle::enemy_status;
    int failures=0;auto expect=[&](bool yes,const char* why){if(!yes){++failures;std::printf("FAIL %s\n",why);}};
    // The Class fake normally accepts view types. Test object identity through
    // direct native cue entry below, using the central raw-name label overload.
    interaction::o_near=&play_near;interaction::o_front=&play_front;
    interaction::o_hide=&hide_icon;interaction::o_draw=&draw_icon;
    status::o_init=&no_init;
    status::o_from_condition=&from_condition;status::o_init_enemy=&init_enemy;status::o_set_sprite=&set_sprite;
    status::o_play3=&play_effect;status::o_play4=&play_effect4;
    struct Form { int type,asset; const wchar_t* label; };
    for(int n=1;n<=6;++n){
        fixture::game=static_cast<game::Id>(n);load(n);
        const Form forms[]{
            {401,n==4?26:n==5?296:0,L"Mini"},
            {402,n==2?129:n==4?131:n==5?297:0,L"Toad"},
            {403,n==4?237:0,L"Pig"},
            {601,n==6?352:0,L"Imp"},
            {10,0,L"Poison"}, {7,0,L"Sleep"}, {8,0,L"Paralysis"}, {4,0,L"Critical"},
        };
        for(const auto& form:forms) {
            status::clear();spoken.clear();jobs.clear();
            Node unit,info,sprite,condition,mesh,body,original,changed,wrong;
            unit.kind="Enemy";unit.words=L"Enemy";condition.words=form.label;
            integer(condition,"type",form.type);
            set(unit,"info",&info);set(info,"<BattleSpriteEntity>k__BackingField",&sprite);
            set(sprite,"characterSR",&mesh);set(mesh,"meshRenderer",&body);set(mesh,"sprite",&original);
            status::d_init(&condition,&unit,&condition,nullptr);
            const auto transform=[&](Node& replacement) {
                loaded_sprite=&replacement;
                status::d_from_condition(nullptr,&sprite,form.type,nullptr);
                loaded_sprite=nullptr;
            };
            requested_art=form.asset?form.asset:999;
            body.rendered=false;transform(changed);tick();flush();
            expect(spoken.empty(),"unseen replacement cannot announce");
            body.rendered=true;tick();
            expect((!jobs.empty())==(form.asset>0),"only a qualified visible enemy form queues owned speech");
            flush();
            expect(form.asset?spoken==std::vector<std::wstring>{std::wstring(L"Enemy: ")+form.label}:spoken.empty(),
                   "the installed condition-to-art policy announces the exact visible form only");
            spoken.clear();
            transform(changed);tick();flush();
            expect(spoken.empty(),"an unchanged sprite cannot announce a form");
            if(!form.asset)continue;
            requested_art=form.asset+1;
            transform(wrong);tick();flush();
            expect(spoken.empty(),"a mismatched asset cannot announce a form");
            loaded_sprite=&original;
            status::d_init_enemy(nullptr,&sprite,form.asset,nullptr);
            loaded_sprite=nullptr;tick();flush();
            expect(spoken.empty(),"ordinary enemy or boss art load cannot announce a form");
            requested_art=form.asset;
            status::d_from_condition(nullptr,&sprite,form.type,nullptr);
            status::d_set_sprite(&sprite,&wrong,nullptr);tick();flush();
            expect(spoken.empty(),"a sprite change after the native load returned cannot announce a form");
            status_on=false;
            transform(changed);tick();flush();
            expect(spoken.empty(),"the existing setting controls form announcements");status_on=true;
            transform(original);tick();
            expect(!jobs.empty(),"visible form is awaiting a worker with owned strings");
            status::d_init_enemy(nullptr,&sprite,1,nullptr);flush();
            expect(spoken.empty(),"ordinary sprite restoration cancels parked speech");
            transform(changed);tick();status::retire();flush();
            expect(spoken.empty(),"battle transition cancels a parked form announcement");
        }
        status::clear();
    }
    for(int n=1;n<=6;++n) {
        fixture::game=static_cast<game::Id>(n);load(n);
        const int poison_assets[]{0,87,51,40,51,43,69};
        const int reflect_assets[]{0,0,0,53,165,351,1162};
        Node unit,info,sprite,body,controller,condition,fn,effect,again,unrelated;
        List effects,functions{&fn},other_effects;
        unit.kind="Enemy";unit.words=L"Enemy";condition.words=L"Poison";
        integer(condition,"type",10);fn.rendered=false;
        set(unit,"info",&info);set(info,"<BattleSpriteEntity>k__BackingField",&sprite);
        set(info,"functions",&functions);set(fn,"condition",&condition);
        set(sprite,"characterSR",&body);set(sprite,"ConditionEffectEntityController",&controller);
        set(controller,"conditionEffectList",&effects);set(unrelated,"conditionEffectList",&other_effects);
        const auto play=[&](Node& owner,Node& cue,int asset,int type){
            if(n==3)status::d_play3(&owner,&cue,asset,type,nullptr);
            else status::d_play4(&owner,&cue,asset,type,false,nullptr);
        };
        const auto restart=[&]{status::clear();spoken.clear();jobs.clear();effects.clear();};
        restart();status::d_init(&fn,&unit,&condition,nullptr);
        play(unrelated,effect,poison_assets[n],10);tick();flush();
        expect(spoken.empty(),"an effect on another controller cannot announce this enemy's status");
        effect.rendered=false;play(controller,effect,poison_assets[n],10);tick();flush();
        expect(spoken.empty(),"an attached effect must actually draw before speech");
        effect.rendered=true;tick();flush();
        expect(spoken==std::vector<std::wstring>{L"Enemy: Poison"},"all six Play adapters announce a visible identified condition");
        fn.rendered=true;play(controller,effect,poison_assets[n],10);tick();flush();
        expect(spoken.size()==1,"the same native visual application can have two witnesses");

        restart();fn.rendered=false;
        play_effect(&controller,&effect,poison_assets[n],10,nullptr);
        enemies={&unit};status::opening_visuals();tick();tick();tick();flush();enemies.clear();
        expect(spoken==std::vector<std::wstring>{L"Enemy: Poison"},"a drawn effect already present at battle opening is observed");

        restart();status::d_init(&fn,&unit,&condition,nullptr);
        if(reflect_assets[n]) {
            play(controller,effect,reflect_assets[n],413);tick();flush();
            expect(spoken==std::vector<std::wstring>{L"Enemy: Reflect"},"the game-specific Reflect presentation identifies the condition");
            effects.clear();play(controller,again,reflect_assets[n],413);tick();flush();
            expect(spoken.size()==2,"a new native presentation can announce a reapplication");
        }
        restart();
        const int sleep_assets[]{0,86,50,39,50,42,236};
        integer(condition,"type",7);condition.words=L"Sleep";
        status::d_init(&fn,&unit,&condition,nullptr);
        play(controller,effect,sleep_assets[n],7);tick();
        expect(!jobs.empty(),"the visible particle cue can already be waiting when confirmed Add claims it");
        status::announce_confirmed_application(&unit,&fn,&condition);
        flush();
        expect(spoken==std::vector<std::wstring>{L"Enemy: Sleep"},"confirmed Sleep replaces the pending duplicate visual cue in every game");

        if (n>=4) {
            restart();
            const int stop_assets[]{0,0,0,0,156,95,329};
            integer(condition,"type",17);condition.words=L"Stop";
            status::d_init(&fn,&unit,&condition,nullptr);
            effect.rendered=false;
            play(controller,effect,stop_assets[n],17);
            status::announce_confirmed_application(&unit,&fn,&condition);
            tick();flush();
            effect.rendered=true;tick();flush();
            expect(spoken==std::vector<std::wstring>{L"Enemy: Stop"},"confirmed Stop speaks once even if the color observer is late");
        }
        integer(condition,"type",10);condition.words=L"Poison";
        restart();status::d_init(&fn,&unit,&condition,nullptr);
        play(controller,effect,poison_assets[n],9);tick();flush();
        expect(spoken==std::vector<std::wstring>{L"Enemy: Status effect"},"asset and condition disagreement cannot expose a hidden identity");
        restart();status::d_init(&fn,&unit,&condition,nullptr);
        play(controller,effect,poison_assets[n],10);tick();
        ready=false;flush();ready=true;
        expect(spoken.empty(),"leaving ready battle cancels a parked effect announcement");
        restart();status::d_init(&fn,&unit,&condition,nullptr);
        play(controller,effect,poison_assets[n],10);tick();
        Node next_unit=unit;next_unit.words=L"Replacement";
        status::d_init(&fn,&next_unit,&condition,nullptr);flush();
        expect(spoken.empty(),"replacing the unit on the same sprite retires its pending cue");
        status::clear();
    }
    expect(wrong_owner==0,"status worker never reads a native object");
    // All-six marker hooks share the same lifecycle; exact FF2 Gate label is
    // tested against the real generated catalog rather than a hardcoded result.
    load(2);fixture::game=game::Id::FF2;spoken.clear();interaction::clear();
    Node icon,object,property,renderer;std::wstring raw=L"鉄格子";
    set(icon,"OwnerInteractiveEntity",&object);set(icon,"spriteRenderer",&renderer);integer(icon,"interactiveIconType",5);integer(icon,"rendererEnable",1);
    set(object,"property",&property);set(property,"<Name>k__BackingField",&raw);
    // Fake class tests are specialized below via named fixture kinds.
    object.kind="Object";icon.kind="Icon";
    const auto play_near_hook = [&] { interaction::d_near(&icon, nullptr); };
    const auto play_front_hook = [&] { interaction::d_front(&icon, nullptr); };
    const auto reenter = [&] { leave_inline(icon); play_near_hook(); };
    play_near_hook(); play_near_hook();
    expect(jobs.size()==1&&spoken.empty(),"unchanged marker queues one owned cue while worker remains parked");
    interaction::d_hide(&icon,nullptr);flush();expect(spoken.empty(),"leaving interaction range cancels parked cue");
    play_near_hook();flush();expect(spoken.size()==1&&spoken[0].find(L"Iron gate")!=std::wstring::npos,"reappearing marker uses real Iron gate label");
    play_front_hook();flush();expect(spoken.size()==1,"Near to Front with same visible occurrence does not reannounce");
    fixture::game=game::Id::FF6;fixture::map_id=397;load(6);
    raw=L"ダクトから落ちて移動";
    integer(property,"<ObjectType>k__BackingField",int(field::baked::ObjType::Entity));
    integer(property,"<EntityId>k__BackingField",37);
    integer(property,"<ActionId>k__BackingField",2);
    integer(property,"<ScriptId>k__BackingField",392);
    const field::route_progress::InteractionTarget vent{{1,49,48},37,5,true};
    spoken.clear();interaction::clear();interaction::note_route_prompt(397,vent);tick();reenter();flush();
    expect(spoken.empty(),"a new marker yields to the route prompt for the same vent");
    interaction::clear();reenter();interaction::note_route_prompt(397,vent);flush();
    expect(spoken.empty(),"a parked vent marker yields to a later route prompt for the same arrival");
    ++marker_cell.x;
    interaction::note_route_prompt(397,vent);reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Vent"},"a different contact is still eligible to speak");
    --marker_cell.x;
    spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Vent"},"the vent speaks again at a later native appearance");
    fixture::game=game::Id::FF5;fixture::map_id=430;fixture::load(5);
    raw=L"sc_e_0305:上下に操作する";
    integer(property,"<ObjectType>k__BackingField",int(field::baked::ObjType::Entity));
    integer(property,"<ActionId>k__BackingField",2);
    integer(property,"<ScriptId>k__BackingField",2115);
    integer(property,"<EntityId>k__BackingField",14);
    shrine_switches={0,1};
    spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Left switch, Up"} &&
           field::safe_event_label(&object,L"Interactive Object")==L"Left switch, Up",
           "the left shrine lever reports its live up position in both readers");
    integer(property,"<EntityId>k__BackingField",1);
    integer(property,"<ScriptId>k__BackingField",2304);
    spoilers=true;spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Right switch, Down"},
           "the right shrine lever reads the other flag even with spoilers enabled");
    shrine_switches[1]=0;
    expect(field::safe_event_label(&object,L"Interactive Object")==L"Right switch, Up",
           "a new pathfinder scan reads the resulting lever position");
    shrine_switches[1].reset();
    expect(field::safe_event_label(&object,L"Interactive Object")==L"Right switch",
           "unavailable native flag data leaves the named control without a guessed position");
    fixture::map_id=0;spoilers=false;
    integer(property,"<ObjectType>k__BackingField",0);
    integer(property,"<ActionId>k__BackingField",0);
    integer(property,"<ScriptId>k__BackingField",0);
    spoken.clear();object.kind="NPC";object.words=L"ev_e_0013: Jun";
    reenter();flush();
    expect(spoken==std::vector<std::wstring>({L"Interact: Jun"}),"native NPC interaction cue omits developer script prefix and ordinal");
    for(int n=1;n<=6;++n) {
        fixture::game=static_cast<game::Id>(n);
        load(n);
        raw=L"Future scene metadata";object.words=L"Future scene title";
        auto& route_label=labels.obj[raw];
        route_label.type=json::Value::Type::String;
        route_label.s=L"Future scene title";
        object.kind="NPC";
        integer(property,"<ObjectType>k__BackingField",static_cast<int>(field::baked::ObjType::NPC));
        integer(property,"<ActionId>k__BackingField",2);
        integer(property,"<ScriptId>k__BackingField",100);
        object.words=L"ev_e_0013: Innkeeper";
        spoken.clear();reenter();flush();
        expect(spoken==std::vector<std::wstring>{L"Interact: Innkeeper"},"scripted NPCs use their pathfinder name with spoilers off in all six games");
        spoilers=true;spoken.clear();reenter();spoilers=false;flush();
        expect(spoken==std::vector<std::wstring>{L"Interact: Innkeeper"},"an NPC name survives turning spoilers off while its cue is pending");
        for (const auto type : {field::baked::ObjType::Event, field::baked::ObjType::RandomEvent}) {
            integer(property,"<ObjectType>k__BackingField",static_cast<int>(type));
            spoken.clear();reenter();flush();
            expect(spoken==std::vector<std::wstring>{L"Interact: Innkeeper"},
                   "an NPC with an event object type keeps its pathfinder name");
        }
        object.words=L"???";
        spoken.clear();reenter();flush();
        expect(spoken==std::vector<std::wstring>{L"Interact: ???"},"the actor's reviewed name mask is still spoken");

        object.words=L"Future scene title";
        for(const auto type : {field::baked::ObjType::Event, field::baked::ObjType::RandomEvent, field::baked::ObjType::Entity}) {
            object.kind="Object";
            integer(property,"<ObjectType>k__BackingField",static_cast<int>(type));
            integer(property,"<ActionId>k__BackingField",2);
            integer(property,"<ScriptId>k__BackingField",100);
            spoken.clear();reenter();flush();
            expect(spoken==std::vector<std::wstring>{L"Interact: Scene trigger"},"event script prompts keep titles hidden by default in all six games");
            spoilers=true;spoken.clear();reenter();flush();
            expect(spoken==std::vector<std::wstring>{L"Interact: Future scene title"},"the spoiler setting permits a named scene prompt");
            spoken.clear();reenter();spoilers=false;flush();
            expect(spoken.empty(),"disabling spoilers suppresses a queued scene title");
        }
        route_label.s=L"Switch";
        spoken.clear();reenter();flush();
        expect(spoken==std::vector<std::wstring>{L"Interact: Switch"},"a reviewed physical subject is still available with spoilers off");
        integer(property,"<ObjectType>k__BackingField",0);
        integer(property,"<ActionId>k__BackingField",0);
        integer(property,"<ScriptId>k__BackingField",0);
        raw=L"鉄格子";object.words=L"ev_e_0013: Jun";
        for (const auto kind : {"NPC", "Object", "Chest"}) {
            spoken.clear();object.kind=kind;
            reenter();flush();
            const auto first = spoken;
            play_near_hook();play_front_hook();flush();
            expect(first.size()==1 && spoken==first,"stationary and Near/Front changes keep one cue per native appearance");
            reenter();flush();
            expect(spoken.size()==2 && spoken[0]==spoken[1],"inlined native leave replays the same NPC, object and chest cue in every game");
            spoken.clear();
            reenter();leave_inline(icon);flush();
            expect(spoken.empty(),"inlined native leave drops a parked cue without calling Hide");
            reenter();reenter();flush();
            expect(spoken==first,"rapid re-entry replaces pending speech with the fresh native appearance");
        }
        spoken.clear();
        object.kind="NPC";object.words=L"NPC";fixture::vehicle=&object;fixture::vehicle_id=n+10;
        reenter();flush();
        expect(spoken==std::vector<std::wstring>({L"Interact: Airship"}),"vehicle model labels precede generic NPC inheritance in every game's interaction cue");
        reenter();flush();
        expect(spoken==std::vector<std::wstring>({L"Interact: Airship",L"Interact: Airship"}),"return to the same vehicle repeats its twice visible interaction prompt");
        fixture::vehicle=nullptr;
    }
    fixture::game=game::Id::FF5;fixture::map_id=136;load(5);
    raw=L"sc_e_0096:クルルが助けに来る";object.kind="NPC";object.words=L"Krile Comes to the Rescue";
    integer(property,"<ObjectType>k__BackingField",6);integer(property,"<EntityId>k__BackingField",37);
    integer(property,"<ActionId>k__BackingField",2);integer(property,"<ScriptId>k__BackingField",379);
    spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Moogle by the tree-house door"},"the reported trigger describes the visible moogle rather than Krile's scene title");
    object.rendered=false;spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: NPC"},"an undrawn moogle uses a neutral NPC name without exposing the scene title");
    fixture::game=game::Id::FF6;fixture::map_id=27;load(6);
    raw=L"sc_e_0028:NPC1神官";object.words=L"Event 0028: NPC1 Priest";object.rendered=true;
    integer(property,"<ObjectType>k__BackingField",static_cast<int>(field::baked::ObjType::NPC));
    integer(property,"<EntityId>k__BackingField",23);integer(property,"<ScriptId>k__BackingField",57);
    spoken.clear();reenter();flush();spoilers=true;reenter();flush();spoilers=false;
    expect(spoken==std::vector<std::wstring>{L"Interact: High Priestess", L"Interact: High Priestess"},
           "the Figaro priestess interaction announces the same reviewed role in both spoiler modes");
    fixture::map_id=21;
    for (int actor : {277, 278}) {
        raw=actor == 277 ? L"sc_e_0030:NPC帝国兵(左)" : L"sc_e_0031:NPC帝国兵(右)";
        object.words=actor == 277 ? L"Event 0030: NPC Imperial Soldier" : L"Event 0031: NPC Imperial Soldier";
        integer(property,"<EntityId>k__BackingField",actor);
        integer(property,"<ScriptId>k__BackingField",actor == 277 ? 59 : 60);
        spoken.clear();reenter();flush();spoilers=true;reenter();flush();spoilers=false;
        expect(spoken==std::vector<std::wstring>{L"Interact: Imperial Soldier", L"Interact: Imperial Soldier"},
               "each Figaro soldier's scripted interaction uses their NPC role in both spoiler modes");
    }
    raw=L"sc_e_0036:NPC11フィガロ兵";object.words=L"Event 0036: NPC11 Figaro Soldier";
    integer(property,"<EntityId>k__BackingField",262);integer(property,"<ScriptId>k__BackingField",65);
    spoken.clear();reenter();flush();spoilers=true;reenter();flush();spoilers=false;
    expect(spoken==std::vector<std::wstring>{L"Interact: Figaro Soldier", L"Interact: Figaro Soldier"},
           "the Figaro fire event announces the soldier who initiates it");
    fixture::map_id=66;
    raw=L"ev_e_0062:バナンと話してリターナーへ協力するかどうか選択";object.words=L"Event 0062";
    integer(property,"<EntityId>k__BackingField",1);integer(property,"<ScriptId>k__BackingField",91);
    spoken.clear();reenter();flush();spoilers=true;reenter();flush();spoilers=false;reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Banon",L"Interact: Banon",L"Interact: Banon"},
           "all three entries to Banon's decision name the same native NPC");
    fixture::game=game::Id::FF5;fixture::map_id=205;load(5);
    raw=L"ウィングラプター";object.kind="Object";
    integer(property,"<ObjectType>k__BackingField",static_cast<int>(field::baked::ObjType::AnimEntity));
    integer(property,"<EntityId>k__BackingField",17);
    spoken.clear();reenter();flush();
    expect(spoken==std::vector<std::wstring>{L"Interact: Wing Raptor"},
           "the interaction marker uses the same reviewed boss identity as the NPC destination");
    object.rendered=true;integer(property,"<ObjectType>k__BackingField",0);
    integer(property,"<EntityId>k__BackingField",0);integer(property,"<ActionId>k__BackingField",0);
    integer(property,"<ScriptId>k__BackingField",0);raw=L"鉄格子";load(2);
    fixture::vehicle=nullptr;fixture::game=game::Id::FF2;
    // A freshly recreated world-map vehicle has native identity before the
    // asynchronous discovery cache is populated. Ordinary NPCs can reuse the
    // same ObjectId, so verify the exact actor/map/enabled model relationship.
    Node model,other_actor;std::wstring native_name=L"The Nautilus";
    for(int n=1;n<=6;++n){
        fixture::game=static_cast<game::Id>(n);fixture::map_id=n==3?4:1;
        const int ids[]={3,3,9,3,7,4};const int id=ids[n-1];
        integer(property,"<ObjectId>k__BackingField",id);
        integer(model,"id",id);integer(model,"type",n==6?8:3);
        integer(model,"<StayMapId>k__BackingField",fixture::map_id);integer(model,"<Enable>k__BackingField",1);
        set(model,"<MapObject>k__BackingField",&object);set(model,"messageId",&native_name);
        fixture::vehicle_models={{id,&model}};object.kind="NPC";object.words=L"NPC";
        spoken.clear();const int before=fixture::model_lookups;
        reenter();flush();
        expect(spoken==std::vector<std::wstring>{L"Interact: The Nautilus"}&&fixture::model_lookups==before+1,
            "all-six cold discovery prompts resolve the exact native vehicle with one keyed model lookup");
        for(int invalid=0;invalid<5;++invalid){
            set(model,"<MapObject>k__BackingField",invalid==0?&other_actor:&object);
            integer(model,"<StayMapId>k__BackingField",fixture::map_id+(invalid==1));
            integer(model,"<Enable>k__BackingField",invalid==2?0:1);
            integer(model,"id",invalid==3?id+1:id);fixture::model_count_override=invalid==4?65:-1;
            spoken.clear();reenter();flush();
            expect(spoken==std::vector<std::wstring>{L"Interact: NPC"},"reused ID, other map, disabled/mismatched or oversized native models cannot name an ordinary NPC as a vehicle");
        }
        fixture::model_count_override=-1;fixture::vehicle_models.clear();
    }
    fixture::game=game::Id::FF2;fixture::map_id=0;
    object.kind="Object";spoken.clear();
    reenter();flush();
    raw=L"Unmapped object";integer(property,"<AssetId>k__BackingField",72);
    expect(field::safe_event_label(&object,L"Interactive Object")==L"Iron gate","verified live sprite ID names an unknown developer identifier");
    renderer.visible=false;reenter();flush();expect(spoken.size()==1,"hidden marker cannot announce");
    reenter();renderer.visible=true;tick();flush();
    expect(spoken.size()==2,"a new icon rendered on the following frame retains its cue");
    interaction::d_draw(&icon,false,nullptr);
    interaction::d_draw(&icon,true,nullptr);flush();
    expect(spoken.size()==3,"restored native draw state announces its existing active marker once");
    interaction::d_draw(&icon,true,nullptr);flush();
    expect(spoken.size()==3,"repeated draw enable cannot create another appearance");
    load(2);
    {
        std::ifstream review_file("tools/event_warp_reviews.json",std::ios::binary);
        const std::string review_bytes{std::istreambuf_iterator<char>(review_file),{}};json::Value reviews;
        expect(json::parse(review_bytes,reviews)&&reviews.arr.size()==16,"exact reviewed travel corpus loads");
        integer(property,"<AssetId>k__BackingField",0);integer(property,"<ObjectType>k__BackingField",2);
        for(const auto& row:reviews.arr) {
            raw=row.get(L"raw")->s;map_id=int(row.get(L"map_id")->n);
            const int id=int(row.get(L"entity_id")->n);integer(property,"<EntityId>k__BackingField",id);
            expect(field::safe_event_label(&object,L"Event")==L"Warp Tile","live native Event label identifies inspected warp pad");
            worker=true;expect(field::safe_event_label(raw,L"Event",map_id,id,2)==L"Warp Tile","copied other-floor label uses the same inspected warp identity without native calls");worker=false;
        }
        map_id=0;
        expect(field::safe_event_label(L"Unreviewed scene",L"Event")==L"Event trigger","unknown scene is not inferred to be a warp from routing alone");
    }
    expect(field::safe_event_label(L"隠し通路",L"Interactive Object",21,36,5)==L"Wall near bed" &&
           field::safe_event_label(L"隠し通路",L"Interactive Object",43,22,5)==L"Wall",
           "Paul's shared hidden-passage identifier names each actual concealing wall");
    expect(field::safe_event_label(L"sc_e_0025:隠し通路の蓋",L"Interactive Object",118,14,5)==L"Rock",
           "Josef's separate rock switch retains its physical identity");
    load(6);
    expect(field::safe_event_label(L"sc_e_0089:隠し通路入口",L"Interactive Object",3,132,5)==L"Rock",
           "Narshe's passage entrance names the stone actually turned in its script");
    expect(field::safe_event_label(L"上の建物で時計を6時10分50秒に合わせると隠し扉",L"Interactive Object")==L"Clock",
           "a clock concealing a passage stays Clock without exposing its solution");
    load(1);
    expect(field::safe_event_label(L"GeneralEventObject",L"Interactive Object",22,55,5)==L"Gravestone",
           "an unnamed FF1 gravestone uses its reviewed native context");
    expect(field::safe_event_label(L"GeneralEventObject",L"Interactive Object",110,19,5)==L"Computer",
           "the same generic identifier can resolve to a different physical object");
    load(4);
    expect(field::safe_event_label(L"MP回復",L"Interactive Object",41,3,5)==L"Pot" &&
           field::safe_event_label(L"MP回復",L"Event",41,3,2)==L"Pot" &&
           field::safe_event_label(L"MP回復",L"Event",153,6,2)==L"Fountain",
           "healing-pot helper is functional and retains its identity independently of the fountain's script context");
    load(5);
    expect(field::safe_event_label(L"sc_e_0362",L"Interactive Object",40,151,5)==L"Barrel" &&
           field::safe_event_label(L"sc_e_0362",L"Interactive Object",78,5,5)==L"Pot",
           "shared item-message script cannot turn barrels and pots into chests");
    locale=L"fr";worker=true;
    expect(field::safe_event_label(L"sc_e_0030:セイレーンと戦闘",L"Interactive Object")==L"Sirène",
           "named actors use the actual game locale on an owned data worker");
    worker=false;locale=L"ja";
    expect(field::safe_event_label(L"sc_e_0030:セイレーンと戦闘",L"Interactive Object")==L"セイレーン",
           "Japanese uses the reviewed proper name without a script outcome");
    locale=L"en";expect(wrong_owner==0,"identity formatting on an owned worker performs no native reads");
    std::printf("Native interaction/enemy presentation cues: %d failures\n",failures);return failures?1:0;
}
