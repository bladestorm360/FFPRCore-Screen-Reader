// Enemy condition feedback starts from a native presentation request.
// Sprite replacements, effects and direct body reactions require a drawn
// witness. Only owned speech text crosses the battle-owner boundary.
#include "battle.h"
#include "battle_util.h"
#include "status_appearance.h"
#include "../condition_labels.h"
#include "../core.h"
#include "../displayed_ui.h"
#include "../frame.h"
#include "../hooks.h"
#include "../json.h"
#include "../modtext.h"
#include "../say.h"
#include "../ui/preferences.h"
#include "../unity.h"
#include "../worker_job.h"
#include <array>
#include <climits>

namespace ffpr::battle::enemy_status {
namespace {
ref::Class kFunction{"Last.Battle","BattleConditionFunction"};
ref::Method mInit{kFunction,"Init",2};
ref::Class kSprite{"Last.Battle","BattleSpriteEntity"};
ref::Method mSetSprite{kSprite,"SetSprite",1};
ref::Field fCharacterRenderer{kSprite,"characterSR"};
ref::Class kMesh{"Last.Battle","EntityMeshRenderer"};
ref::Field fMeshSprite{kMesh,"sprite"};
ref::Field fMeshRenderer{kMesh,"meshRenderer"};
ref::Class kInstantiate{"Last.Battle","InstantiateManager"};
ref::Method mFromCondition{kInstantiate,"InitEnemyEntityFromCondition",2};
ref::Method mInitEnemy{kInstantiate,"InitEnemyEntity",2};
ref::Class kEffects{"Last.Battle","ConditionEffectEntityController"};
ref::Class kEffects3{"Last.Battle","ConditionEffectEntityController",game::kFF3};
ref::Class kEffects4{"Last.Battle","ConditionEffectEntityController",game::kAll & ~game::kFF3};
ref::Method mPlay3{kEffects3,"Play",3}, mPlay4{kEffects4,"Play",4};
ref::Field fController{kSprite,"ConditionEffectEntityController"};
ref::Field fEffects{kEffects,"conditionEffectList"};
ref::Class kEffect{"Last.Battle","ConditionEffectEntity"};
ref::Field fType{kEffect,"conditionType"}, fAsset{kEffect,"effectId"};
ref::Class kPlug{"Last.Battle","BattlePlugManager"};
ref::Method mPlug{kPlug,"Instance",0}, mEnemyUnits{kPlug,"GetEnemyUnits",0};

struct Form { game::Id title; int type; int asset; };
constexpr Form forms[]{
    {game::Id::FF2,402,129},
    {game::Id::FF4,401,26}, {game::Id::FF4,402,131}, {game::Id::FF4,403,237},
    {game::Id::FF5,401,296}, {game::Id::FF5,402,297},
    {game::Id::FF6,601,352},
};
int form_asset(int type) {
    // Verified against each installed condition-to-art dictionary and bundle.
    const auto title=game::current();
    for(const auto& form:forms)if(form.title==title&&form.type==type)return form.asset;
    return 0;
}
struct Label { int type=-1; std::wstring name; };
struct Visual {
    int type = -1;
    int asset = 0;
    void* function = nullptr; // identity only until found in the ready unit's function list
    void* effect = nullptr;
    std::wstring name;
    uint64_t revision = 0;
    bool queued = false;
    bool announced = false;
};
struct Binding {
    void* sprite=nullptr;
    void* unit=nullptr;
    void* controller=nullptr;
    uint64_t appearance_revision=0;
    uint64_t generation=0;
    std::wstring enemy;
    std::array<Label,3> conditions; // FFIV has the largest supported form set
    std::array<Visual,48> visuals;
};
std::array<Binding,64> bindings;
worker_job::Owner work;
uint64_t generation=0;
uint64_t visual_revision=0;
unsigned pending=0;
uint64_t observation_frame=UINT64_MAX;
int observation_work=0;
constexpr int kListLimit=64, kFrameReads=64, kWaitFrames=30;

void retire() {
    ++generation;pending=0;work.interrupt();
}
void clear() {
    retire();work.cancel();frame::cancel_label("EnemyStatus.Visible");
    frame::cancel_label("EnemyStatus.Opening");
    // Old owned strings are reclaimed only when a binding is reused.
}
Binding* binding_for_sprite(void* sprite) {
    if(!sprite)return nullptr;
    for(auto& binding:bindings)if(binding.generation==generation&&binding.sprite==sprite)return &binding;
    return nullptr;
}
Binding* bind_enemy(void* unit) {
    if(!kBattleEnemyData.is(unit))return nullptr;
    void* sprite=displayed::field(unit_info(unit),"<BattleSpriteEntity>k__BackingField");
    if(!unity::alive(sprite))return nullptr;
    auto* binding=binding_for_sprite(sprite);
    if(!binding)for(auto& candidate:bindings)if(!candidate.sprite||candidate.generation!=generation) {
        binding=&candidate;
        break;
    }
    if(!binding)return nullptr;
    if(binding->generation!=generation||binding->sprite!=sprite||binding->unit!=unit) {
        binding->sprite=sprite;
        ++binding->appearance_revision;binding->generation=generation;
        binding->conditions={};
        binding->visuals={};
        binding->enemy=enemy_name(unit).substr(0,256);
    }
    binding->unit=unit;
    binding->controller=ref::rd<void*>(sprite,fController);
    return binding;
}
void bind(void* unit,void* condition) {
    if(!frame::on_main_thread()||!unit||!condition||!kBattleEnemyData.is(unit))return;
    const int type=condition_type(condition);
    if(!form_asset(type))return;
    auto* binding=bind_enemy(unit);
    if(!binding)return;
    Label* label=nullptr;
    for(auto& at:binding->conditions)if(at.type==type){label=&at;break;}
    if(!label)for(auto& at:binding->conditions)if(at.type<0){label=&at;break;}
    if(label){label->type=type;label->name=condition_name(condition).substr(0,256);}
}
// Only this native-owner continuation retains the renderer witness.
void appearance(const Binding& binding,std::wstring label,std::function<int()> state) {
    if(!ui::prefs::enemy_status_announcements_enabled()||pending>=64||binding.enemy.empty()||label.empty())return;
    const auto owner_generation=generation;
    ++pending;
    frame::every_frame([owner_generation,name=binding.enemy,label=std::move(label),state=std::move(state)] {
        if(owner_generation!=generation)return false;
        if(!ui::prefs::enemy_status_announcements_enabled()){--pending;return false;}
        if(!in_battle())return true;
        const int ready=state();
        if(ready<0){--pending;return false;}
        if(!ready)return true;
        struct Input { std::wstring name,label; };
        worker_job::start(work,Input{name,label},[](Input& input){return input.name+L": "+input.label;},
            [owner_generation,state](std::wstring line) {
                if(owner_generation!=generation)return;
                --pending;
                if(in_battle()&&ui::prefs::enemy_status_announcements_enabled()&&state()==1)say(line,false);
            });
        return false;
    },"EnemyStatus.Visible",INT_MAX);
}

bool ready() {
    return frame::on_main_thread() && battle_presentation_ready() &&
           ui::prefs::enemy_status_announcements_enabled();
}
bool direct_candidate(int type) {
    switch (type) {
    case 10: case 13: case 14: case 33: case 34: case 204: case 206:
    case 404: case 409: case 410: case 603: case 604: case 609:
        return true;
    default:
        return false;
    }
}
Visual* visual_for(Binding& binding,int type) {
    for(auto& visual:binding.visuals)if(visual.type==type)return &visual;
    for(auto& visual:binding.visuals)if(visual.type<0) {
        visual.type=type;
        visual.revision=++visual_revision;
        return &visual;
    }
    return nullptr;
}
bool unique_effect(int asset,int type) {
    const auto* record=data::game_json("conditionvisuals").get(std::to_wstring(asset));
    const auto* unique=record?record->get(L"unique"):nullptr;
    const auto* types=record?record->get(L"types"):nullptr;
    return unique&&unique->b&&types&&types->arr.size()==1&&types->arr.front().n==type;
}

// One budget per frame across enemies, pending status effects and direct
// body changes. The attached function is an identity token until found in
// the current unit's native list. It never enters the speech worker.
bool function_drawn(const Binding& binding,const Visual& visual,void* body,int& budget) {
    if(!visual.function||!direct_candidate(visual.type)||budget<=0)return false;
    --budget;
    auto* list=info_functions(unit_info(binding.unit));
    const int count=unity::list_count(list);
    if(count<1||count>kListLimit)return false;
    for(int i=0;i<count&&budget>0;++i) {
        --budget;
        auto* function=unity::list_at(list,i);
        if(function==visual.function)
            return status_function_drawn(function,binding.sprite,body,visual.type,budget);
    }
    return false;
}
void wait_for_visual(Binding& binding,Visual& visual) {
    if(visual.queued||visual.announced||binding.enemy.empty()||pending>=64)return;
    visual.queued=true;
    ++pending;
    const auto owner=generation, revision=visual.revision;
    const auto expires=frame::count()+kWaitFrames;
    frame::every_frame([binding=&binding,visual=&visual,owner,revision,expires] {
        if(owner!=generation)return false;
        if(visual->revision!=revision){--pending;return false;}
        if(!ready()||frame::count()>expires||!unity::alive(binding->sprite)) {
            visual->queued=false;--pending;return false;
        }
        const auto tick=frame::count();
        if(observation_frame!=tick){observation_frame=tick;observation_work=kFrameReads;}
        if(observation_work<=0)return true;
        --observation_work;
        auto* body=ref::rd<void*>(binding->sprite,fCharacterRenderer);
        bool effect=false;
        if(visual->effect&&unity::alive(visual->effect)&&
           ref::rd<int>(visual->effect,fType)==visual->type&&ref::rd<int>(visual->effect,fAsset)==visual->asset)
            effect=status_effect_drawn(visual->effect,body,visual->asset,observation_work);
        const bool direct=!effect&&function_drawn(*binding,*visual,body,observation_work);
        if(!effect&&!direct)return true;

        std::wstring label;
        if(direct||unique_effect(visual->asset,visual->type)) {
            label=visual->name;
            if(label.empty())label=condition_labels::fallback(visual->type);
        }
        if(label.empty()&&effect) {
            const auto visual_key=L"Status appearance effect "+std::to_wstring(visual->asset);
            if(modtext::has(visual_key))label=T(visual_key);
        }
        if(label.empty())label=T(L"Status effect");
        struct Speech { std::wstring name,label; };
        worker_job::start(work,Speech{binding->enemy,std::move(label)},[](Speech& text) {
            return text.name+L": "+text.label;
        },[visual,owner,revision,observed=tick](std::wstring line) {
            if(owner!=generation)return;
            --pending;
            if(visual->revision!=revision)return;
            visual->queued=false;
            if(!ready()||line.empty()||frame::count()-observed>kWaitFrames)return;
            visual->announced=true;
            say(line,false);
        });
        return false;
    },"EnemyStatus.Visible",INT_MAX);
}

void register_function(Binding& binding,void* function,void* condition) {
    if(!function||!condition)return;
    const int type=condition_type(condition);
    if(type<=0)return;
    auto* visual=visual_for(binding,type);
    if(!visual||visual->function==function)return;
    if(visual->function) {
        visual->effect=nullptr;
        visual->asset=0;
        visual->revision=++visual_revision;
        visual->announced=visual->queued=false;
    }
    visual->function=function;
    visual->name=strip_icon(condition_name(condition)).substr(0,256);
    if(direct_candidate(type))wait_for_visual(binding,*visual);
}
void register_effect(Binding& binding,void* effect) {
    if(!effect||!unity::alive(effect)||!kEffect.is(effect))return;
    const int type=ref::rd<int>(effect,fType),asset=ref::rd<int>(effect,fAsset);
    if(type<=0||asset<=0)return;
    auto* visual=visual_for(binding,type);
    if(!visual||visual->effect==effect)return;
    if(!visual->function&&visual->effect) {
        visual->revision=++visual_revision;
        visual->announced=visual->queued=false;
    }
    visual->effect=effect;
    visual->asset=asset;
    wait_for_visual(binding,*visual);
}
void opening_visuals() {
    if(!ui::prefs::enemy_status_announcements_enabled())return;
    const auto owner=generation;
    frame::every_frame([owner,units=std::array<void*,9>{},count=-1,index=0,entry=0,effects=false]() mutable {
        if(owner!=generation||!ready())return false;
        if(count<0) {
            auto* plug=ref::call_static<void*>(mPlug);
            auto* list=plug?ref::call<void*>(mEnemyUnits,plug):nullptr;
            count=unity::array_length(list);
            if(count<1||count>static_cast<int>(units.size()))return false;
            for(int i=0;i<count;++i)units[i]=unity::array_at(list,i);
        }
        auto* binding=bind_enemy(units[index]);
        if(!binding)return ++index<count;
        auto* list=effects?ref::rd<void*>(binding->controller,fEffects):info_functions(unit_info(binding->unit));
        const int length=unity::list_count(list);
        const int limit=length<=kListLimit?length:0;
        // Spread the opening snapshot across ready frames. A large party of
        // enemies must not delay the native reveal or the first command.
        for(int inspected=0;entry<limit&&inspected<8;++entry,++inspected) {
            auto* item=unity::list_at(list,entry);
            if(effects)register_effect(*binding,item);
            else if(item)register_function(*binding,item,function_condition(item));
        }
        if(entry<limit)return true;
        entry=0;
        if(!effects){effects=true;return true;}
        effects=false;
        ++index;
        return index<count;
    },"EnemyStatus.Opening",9*(2*kListLimit/8));
}

Binding* bound_effect_owner(void* controller) {
    if(!controller||!ready())return nullptr;
    for(auto& binding:bindings)
        if(binding.generation==generation&&binding.controller==controller)return &binding;
    return nullptr;
}
void effect_played(void* self,Binding* binding,int before,int type,int asset) {
    if(!binding||before<0||!ready()||binding->generation!=generation)return;
    auto* effects=ref::rd<void*>(self,fEffects);
    const int after=unity::list_count(effects);
    // Ordinary status refresh can reuse its presentation. Only a newly
    // created native effect is evidence of a new visible onset.
    if(after<=before||after>kListLimit)return;
    auto* effect=unity::list_at(effects,after-1);
    if(ref::rd<int>(effect,fType)==type&&ref::rd<int>(effect,fAsset)==asset)register_effect(*binding,effect);
}
using Play3=void(*)(void*,void*,int,int,const void*);
using Play4=void(*)(void*,void*,int,int,bool,const void*);
Play3 o_play3;
Play4 o_play4;
void d_play3(void* self,void* prefab,int asset,int type,const void* mi) {
    Binding* binding=nullptr;
    int before=-1;
    hooks::guarded("EnemyStatus.BeforeEffect",[&] {
        binding=bound_effect_owner(self);
        if(binding)before=unity::list_count(ref::rd<void*>(self,fEffects));
    });
    o_play3(self,prefab,asset,type,mi);
    hooks::guarded("EnemyStatus.PresentedEffect",[=]{effect_played(self,binding,before,type,asset);});
}
void d_play4(void* self,void* prefab,int asset,int type,bool native_flag,const void* mi) {
    Binding* binding=nullptr;
    int before=-1;
    hooks::guarded("EnemyStatus.BeforeEffect",[&] {
        binding=bound_effect_owner(self);
        if(binding)before=unity::list_count(ref::rd<void*>(self,fEffects));
    });
    // FF1/2 pass an enemy flag here. FF4–6 pass a copy flag.
    o_play4(self,prefab,asset,type,native_flag,mi);
    hooks::guarded("EnemyStatus.PresentedEffect",[=]{effect_played(self,binding,before,type,asset);});
}

// In all six binaries the condition loader calls the ordinary asset loader,
// which assigns the sprite synchronously. Match those exact nested calls.
// A later sprite assignment has no authority to speak a condition label.
struct FormRequest { void* entity=nullptr; int type=-1; bool matched=false; };
thread_local FormRequest condition_request;
struct ConditionScope {
    FormRequest previous=condition_request;
    explicit ConditionScope(FormRequest request){condition_request=request;}
    ~ConditionScope(){condition_request=previous;}
};
using InitEnemy=void(*)(void*,void*,int32_t,const void*);
InitEnemy o_from_condition,o_init_enemy;
void d_from_condition(void* self,void* entity,int32_t type,const void* mi) {
    ConditionScope scope({entity,type,false});
    o_from_condition(self,entity,type,mi);
}
void d_init_enemy(void* self,void* entity,int32_t asset,const void* mi) {
    if(frame::on_main_thread())if(auto* binding=binding_for_sprite(entity)) {
        ++binding->appearance_revision;
    }
    const int type=condition_request.type;
    const bool matched=condition_request.entity==entity&&asset>0&&asset==form_asset(type);
    ConditionScope scope({entity,type,matched});
    o_init_enemy(self,entity,asset,mi);
}
using SetSprite=void(*)(void*,void*,const void*);
SetSprite o_set_sprite;
void d_set_sprite(void* self,void* sprite,const void* mi) {
    if(!frame::on_main_thread()||condition_request.entity!=self||!condition_request.matched) {
        o_set_sprite(self,sprite,mi);return;
    }
    void* mesh=nullptr;
    void* before=nullptr;
    hooks::guarded("EnemyStatus.BeforeSprite",[&] {
        if(binding_for_sprite(self)) {
            mesh=ref::rd<void*>(self,fCharacterRenderer);
            before=ref::rd<void*>(mesh,fMeshSprite);
        }
    });
    o_set_sprite(self,sprite,mi);
    hooks::guarded("EnemyStatus.Transformation",[=] {
        auto* binding=binding_for_sprite(self);
        if(!binding||!sprite||!mesh||before==sprite||
           ref::rd<void*>(mesh,fMeshSprite)!=sprite)return;
        const int type=condition_request.type;
        const auto revision=binding->appearance_revision;
        std::wstring label;
        for(const auto& at:binding->conditions)if(at.type==type){label=at.name;break;}
        if(label.empty())label=condition_labels::fallback(type);
        appearance(*binding,std::move(label),[binding,revision,mesh,sprite] {
            if(binding->appearance_revision!=revision||!unity::alive(mesh)||
               ref::rd<void*>(mesh,fMeshSprite)!=sprite)return -1;
            return displayed::renderer_visible(ref::rd<void*>(mesh,fMeshRenderer))?1:0;
        });
    });
}
using Init=void(*)(void*,void*,void*,const void*);
Init o_init;
void d_init(void* self,void* unit,void* condition,const void* mi) {
    const auto observe=[=] {
        bind(unit,condition);
        if(ready()&&condition)if(auto* binding=bind_enemy(unit))
            register_function(*binding,self,condition);
    };
    hooks::guarded("EnemyStatus.Identity",observe);
    o_init(self,unit,condition,mi);
    hooks::guarded("EnemyStatus.IdentityReady",observe);
}
int install() {
    events::on(events::Kind::BattleEntering,[]{retire();});
    events::on(events::Kind::BattleStart,&opening_visuals);
    events::on(events::Kind::BattleEnd,[]{clear();});
    events::on(events::Kind::TitleScreen,[]{clear();});
    int count=hooks::attach(mInit,&d_init,&o_init)?1:0;
    count+=(game::is(game::Id::FF3)?hooks::attach(mPlay3,&d_play3,&o_play3)
                                  :hooks::attach(mPlay4,&d_play4,&o_play4))?1:0;
    count+=hooks::attach(mFromCondition,&d_from_condition,&o_from_condition)?1:0;
    count+=hooks::attach(mInitEnemy,&d_init_enemy,&o_init_enemy)?1:0;
    return count+(hooks::attach(mSetSprite,&d_set_sprite,&o_set_sprite)?1:0);
}
core::Install s_install{"Battle.EnemyStatus",&install,117};
}

void announce_confirmed_application(void* unit, void* function, void* condition)
{
    if (!condition || !function || !ready()) return;
    auto* binding = bind_enemy(unit);
    if (!binding || binding->enemy.empty()) return;
    const int type = condition_type(condition);
    auto* visual = visual_for(*binding, type);
    if (!visual) return;
    auto name = strip_icon(condition_name(condition));
    if (name.empty()) name = condition_labels::fallback(type);
    if (name.empty()) return;
    // This application owns the cue. Invalidate any renderer work parked
    // during native Add, and pin the attached function for later effect loads.
    visual->revision = ++visual_revision;
    visual->function = function;
    visual->queued = false;
    visual->announced = true;
    say(binding->enemy + L": " + name, false);
}
}
