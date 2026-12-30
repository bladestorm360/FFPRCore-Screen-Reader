// Actual shared transition helper; native alpha-zero semantics verified separately
// by tools/re/trap_fade_check.py against all six matching GameAssembly binaries.
#include <cstdio>
#include <cstdlib>
#include "../src/core/fieldnav/map_transition.cpp"
namespace fixture {
float alpha=0, image_alpha=1;
int calls=0;
bool used_ready=false;
std::wstring location_text, last_spoken;
field::baked_route::Cell player_at;
int manager=0,map_id=0,scans=0,invalidations=0,arrivals=0;
bool same_map_drop=false, door=false;
int door_returns=0, door_return_scan=0;
bool magic_menu=false, ability_menu=false, battle_magic=false;
int ability_resets=0;
game::Id title=game::Id::FF4;
}
namespace game {Id current(){return fixture::title;}}
bool ready_native(void*,const void*) { ++fixture::calls; return fixture::alpha==0; }
bool old_finish(void*,const void*) { ++fixture::calls; return fixture::alpha==0 && fixture::alpha!=fixture::image_alpha; }
namespace core { Install::Install(const char* n,int(*f)(),int o,uint8_t g):name(n),fn(f),order(o),games(g){} }
namespace ref {
Class::Class(const char*n,const char*c,uint8_t g,const char*a):ns(n),name(c),games(g),assembly(a){}
Method::Method(Class&c,const char*n,int a):cls(c),name(n),argc(a){}
il2cpp::Class* Class::get(){return nullptr;} il2cpp::Method* Method::get(){return nullptr;}
void* Method::ptr(){fixture::used_ready=std::string(name)=="IsStateFadeIn"; return fixture::used_ready ? reinterpret_cast<void*>(&ready_native):reinterpret_cast<void*>(&old_finish);}
void* instance(Class&){return &fixture::manager;}
}
namespace hooks {bool attach_raw(ref::Method&,void*,void**){return false;} void note_fault(const char*){std::abort();}}
namespace log_ {void write(const char*,...){} }
namespace frame {double now(){return 0;} }
namespace menu_state {
std::vector<std::string> active_states(){return{};}
void reset(const char* key){
    if(std::string_view(key)==MAGIC_MENU)fixture::magic_menu=false;
    if(std::string_view(key)==BATTLE_MAGIC)fixture::battle_magic=false;
}
}
namespace actions {
bool defined(const char* name){return game::is(game::Id::FF5)&&std::string_view(name)=="FF5JobAbility.ClearAllTrackers";}
bool run(const char* name){
    if(!defined(name))return false;
    ++fixture::ability_resets;
    fixture::ability_menu=false;
    return true;
}
}
namespace queries {void define(const char*,std::function<bool()>){ } void define_text(const char*,std::function<std::wstring()>){ } std::wstring text(const char*){return fixture::location_text;} }
namespace events {void fire(Kind kind){if(kind==Kind::MapChanged)++fixture::arrivals;} void on(Kind,Handler){} }
namespace field {int current_map_id(){return fixture::map_id;} void request_rescan(){++fixture::scans;} }
namespace field {void* map_handle(){return nullptr;} void* player(){return nullptr;}}
namespace field::baked_nav {bool player_cell(void*,void*,baked_route::Cell& at){at=fixture::player_at;return true;} bool note_trap_start(int,const baked_route::Cell&){return fixture::same_map_drop;}}
namespace field::scanner {bool needs_scan(int){return false;} void invalidate_map(){++fixture::invalidations;} }
namespace ffpr::fieldnav::route_readout {
bool expects_field_action(){return false;}
void field_action_started(int,const field::baked_route::Cell&){}
void field_returned(bool){}
}
namespace ffpr::fieldnav::autowalk {
namespace diagnostics {
void departing(int, const field::baked_route::Cell*) {}
void landed(int) {}
}
bool field_action_started(bool){return fixture::door;}
void field_action_returned(int map) {
    if (fixture::door && map == fixture::map_id) {
        ++fixture::door_returns;
        fixture::door_return_scan = fixture::scans;
    }
}
}
namespace ffpr {void say(std::wstring_view line,bool){fixture::last_spoken=line;} }
namespace modtext {std::wstring T(std::wstring_view s){return std::wstring(s);} std::wstring TF(std::wstring_view s,std::initializer_list<std::wstring> values){return s==L"Entering {0}"?L"Entering "+*values.begin():std::wstring(s);} }
namespace text {std::wstring trim(std::wstring_view s){return std::wstring(s);} bool is_blank(std::wstring_view s){return s.empty();}}
bool outer_blocked=false;
void native_change(void*,int32_t,const void*){outer_blocked=ffpr::fieldnav::map_transition::is_state_changing();}
int main(){
    int failures=0;
    auto expect=[&](bool v,const char* m){if(!v){++failures;std::printf("FAIL %s\n",m);}};
    using ffpr::fieldnav::map_transition::is_screen_fading;
    fixture::alpha=0; fixture::image_alpha=0;
    expect(!old_finish(nullptr,nullptr),"native old completion reproduces transparent pitfall latch");
    expect(!is_screen_fading() && fixture::used_ready,"settled transparent pitfall resumes shared scanner/input readiness");
    fixture::image_alpha=1;
    expect(!is_screen_fading(),"ordinary completed fade resumes");
    for(float alpha:{0.01f,0.5f,1.0f}){fixture::alpha=alpha;expect(is_screen_fading(),"active fade stays blocked");}
    using namespace ffpr::fieldnav::map_transition;
    fixture::alpha=0;fixture::map_id=407;o_ChangeState=&native_change;
    d_ChangeState(nullptr,3,nullptr);
    expect(outer_blocked && !is_state_changing(),"outer transition detour gates its entire prefix/original/postfix without leaving a stale gate");
    const int initial_scans=fixture::scans, initial_arrivals=fixture::arrivals;
    d_ChangeState(nullptr,12,nullptr); d_ChangeState(nullptr,3,nullptr);
    expect(fixture::scans==initial_scans+1 && fixture::arrivals==initial_arrivals,"scripted same-map return refreshes without inventing a floor change");
    fixture::same_map_drop=true;
    d_ChangeState(nullptr,12,nullptr);
    expect(fixture::invalidations==1 && fixture::arrivals==initial_arrivals,"planned same-map drop invalidates before native script and waits for return");
    d_ChangeState(nullptr,3,nullptr);
    expect(fixture::arrivals==initial_arrivals+1 && fixture::scans==initial_scans+2,"planned same-map drop resumes route lifecycle after native return");
    fixture::map_id=4;
    d_ChangeState(nullptr,3,nullptr);
    const int before_gimmick_scans=fixture::scans,before_gimmick_arrivals=fixture::arrivals;
    d_ChangeState(nullptr,11,nullptr);
    expect(fixture::scans==before_gimmick_scans,"FFIV door and cargo animations do not scan while native Gimmick owns the field");
    d_ChangeState(nullptr,4,nullptr);
    expect(fixture::scans==before_gimmick_scans+1&&fixture::arrivals==before_gimmick_arrivals,
           "FFIV Gimmick return refreshes the current map without inventing a transition");
    fixture::title=game::Id::FF1;
    fixture::door=true;
    const int before_door_scans=fixture::scans;
    d_ChangeState(nullptr,11,nullptr);
    expect(fixture::scans==before_door_scans&&fixture::door_returns==0,
           "A verified stock door also waits outside native Gimmick in FFI");
    d_ChangeState(nullptr,3,nullptr);
    d_ChangeState(nullptr,3,nullptr);
    expect(fixture::door_returns==1&&fixture::door_return_scan==before_door_scans+1&&
           fixture::scans==fixture::door_return_scan&&fixture::arrivals==before_gimmick_arrivals,
           "The same-map door resumes once after its geometry is invalidated");
    fixture::door=fixture::same_map_drop=false;
    for (int game=1; game<=6; ++game) {
        fixture::title=static_cast<::game::Id>(game);
        fixture::map_id=473;
        d_ChangeState(nullptr,kStatePlayer,nullptr);
        fixture::magic_menu=true;
        fixture::ability_menu=game==5;
        fixture::battle_magic=true;
        const int before=fixture::ability_resets;
        d_ChangeState(nullptr,kStateChangeMap,nullptr);
        fixture::map_id=29;
        d_ChangeState(nullptr,2,nullptr);
        expect(fixture::magic_menu&&fixture::ability_menu==(game==5)&&fixture::ability_resets==before,
               "native map construction keeps menu retirement out of loading");
        d_ChangeState(nullptr,kStatePlayer,nullptr);
        expect(!fixture::magic_menu&&!fixture::ability_menu&&fixture::battle_magic&&
               fixture::ability_resets==before+(game==5),
               "the playable arrival clears field spell menus and leaves battle-owned state alone");
        d_ChangeState(nullptr,kStateTransport,nullptr);
        expect(fixture::ability_resets==before+(game==5),"the mounted return does not clear the trackers twice");
        d_ChangeState(nullptr,5,nullptr);
        d_ChangeState(nullptr,kStatePlayer,nullptr);
        expect(fixture::ability_resets==before+(game==5),"same-map menu cancel keeps its own cleanup path");
    }
    fixture::map_id=322;
    d_ChangeState(nullptr,kStatePlayer,nullptr);
    fixture::map_id=3;fixture::location_text=L"Narshe 1F";fixture::player_at={1,15,57};
    d_ChangeState(nullptr,kStateChangeMap,nullptr);
    expect(fixture::last_spoken.empty(),"the mine landing stays silent while the map loads");
    d_ChangeState(nullptr,kStatePlayer,nullptr);
    expect(fixture::last_spoken==L"Entering Narshe 1F, Southwest Approach","the native arrival names the part of town it actually reached");
    expect(!ffpr::fieldnav::location_message::should_announce_fade_message(L"Narshe 1F"),
           "the qualified arrival still owns the one location announcement");
    std::printf("Fade readiness check: %d failures\n",failures);return failures?1:0;
}
