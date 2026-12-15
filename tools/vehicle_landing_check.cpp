// check-sources: text.cpp ui/navigation_buffer.cpp
// Actual native landing-guide detours; no game/engine/device is launched.
#define main retained_party_fixture_main
#include "party_esper_check.cpp"
#undef main
#include "../src/core/fieldnav/vehicle_landing.cpp"
#include "../src/games/ff6/airship.cpp"
#include "../src/games/ff6/vehicles.cpp"

namespace field {
VehicleState fixture_vehicle;
int fixture_map=4;
fixture::Node fixture_player;
int current_map_id(){fixture::native();return fixture_map;}
void* player(){fixture::native();return &fixture_player;}
std::optional<int> fixture_move;
std::optional<bool> fixture_asset;
VehicleState current_vehicle(){fixture::native();return fixture_vehicle;}
int current_vehicle_id(){fixture::native();return fixture_vehicle.valid?fixture_vehicle.id:0;}
std::optional<int> player_movement_state(){fixture::native();return fixture_move;}
std::optional<bool> player_uses_vehicle_asset(){fixture::native();return fixture_asset;}
std::wstring vehicle_game_name(int,const std::wstring&){fixture::native();return {};}
}
namespace field::cache {
void* get_or_refresh(ref::Class& type){return get(type);}
}
namespace ffpr::fieldnav::move_state {
int fixture_mode=kWalk;
std::wstring fixture_name;
int current(){return fixture_mode;}
std::wstring current_name(){return fixture_name;}
std::wstring move_state_name(int mode){return mode==kAirship ? L"Airship" : L"Walking";}
bool is_on_foot(){return true;} // deliberate stale cache during boarding/loaded saves
void set_on_foot(){}void set_vehicle_state(int,const std::wstring&){}void reset(){}
}
namespace landing_fixture {
int originals=0;
fixture::Node* save_manager=nullptr;
bool cargo_event_handled=false;
std::optional<bool> cargo_landing_output;
bool landing_event(void*,int32_t,void*,bool* result,const void*) {
    ++originals;
    if (result && cargo_landing_output) *result=*cargo_landing_output;
    return cargo_event_handled;
}
int attribute=4,attribute_reads=0;
bool attribute_throws=false;
unity::Vec3 cell{3,4,0};
unity::Vec3 to_cell(void*,unity::Vec3,const void*){fixture::native();return cell;}
int get_attribute(void*,unity::Vec2 cell,const void*){
    fixture::native();++attribute_reads;
    if(attribute_throws)throw 1;
    return cell.x==3&&cell.y==4?attribute:0;
}
bool ready=true,blocked=false;
bool walking=false;
bool occupied=false;
int overlap_reads=0, overlap_vehicle=0;
bool landing_overlap(void*,int32_t vehicle,const void*) {
    fixture::native();
    ++overlap_reads;
    overlap_vehicle=vehicle;
    return occupied;
}
void show(void* self,bool,const void*){
    ++originals;static_cast<fixture::Node*>(fixture::get(*static_cast<fixture::Node*>(self),"landingGuide"))->active=true;
}
void change(void*,bool,const void*){++originals;}
int flight_selections = 0;
bool& flight_flag(fixture::Node& node, const char* field) {
    return *reinterpret_cast<bool*>(reinterpret_cast<char*>(&node) + fixture::offset(field));
}
void flight_selection(void* self, bool up, const void*) {
    ++flight_selections;
    auto& node = *static_cast<fixture::Node*>(self);
    if (up && fixture::get(node, "upAction")) flight_flag(node, "selectedUp") = true;
    else if (fixture::get(node, "downAction")) flight_flag(node, "selectedUp") = false;
}
void flight_actions(void* self, void* up, void* down, void*, void*, const void*) {
    ++originals;
    auto& node = *static_cast<fixture::Node*>(self);
    fixture::set(node, "upAction", up);
    fixture::set(node, "downAction", down);
    ffpr::fieldnav::vehicle_landing::d_ff5_flight_selection(self, flight_flag(node, "selectedUp"), nullptr);
}
float camera_angle=0, camera_height=0;
int camera_reads=0, camera_writes=0;
void rotate_camera(void*,float value,const void*) { ++camera_writes; camera_angle=value; }
void raise_camera(void*,float value,const void*) { ++camera_writes; camera_height=value; }
float read_camera_angle(void*,const void*) { ++camera_reads; return camera_angle; }
float read_camera_height(void*,bool,const void*) { ++camera_reads; return camera_height; }
void activate_airship(void* self,bool enabled,const void*) {
    ++camera_writes;
    flight_flag(*static_cast<fixture::Node*>(self),"<InputEnable>k__BackingField")=enabled;
}
void hide(void* self,const void*){
    ++originals;static_cast<fixture::Node*>(fixture::get(*static_cast<fixture::Node*>(self),"landingGuide"))->active=false;
}
}
namespace ffpr::fieldnav::autowalk {
bool travelling() { return landing_fixture::walking; }
}
namespace il2cpp {
void* read_static_ptr(Class*,const char*) {fixture::native();return landing_fixture::save_manager;}
}
namespace unity {Vec3 position(void*){fixture::native();return {16,32,0};}}
namespace ffpr::system {
bool is_field_navigation_ready(){fixture::native();return landing_fixture::ready;}
bool input_transition_blocked(){fixture::native();return landing_fixture::blocked;}
}
int main(){
    using namespace fixture;using namespace ffpr::fieldnav::vehicle_landing;
    frame::g_main_tid=fixture::owner;
    int failures=0;auto expect=[&](bool ok,const char* why){if(!ok){++failures;std::printf("FAIL %s\n",why);}};
    o_ShowLandingGuide=&landing_fixture::show;o_SwitchLandable=&landing_fixture::change;o_HideLandingGuide=&landing_fixture::hide;
    o_ff4_landing_event=&landing_fixture::landing_event;
    o_ff5_flight_actions=&landing_fixture::flight_actions;
    o_ff5_flight_selection=&landing_fixture::flight_selection;
    {
        fixture::game=game::Id::FF5;
        field::fixture_map=1;
        field::fixture_vehicle={true,6,3,{}};
        Node manager,guide,map,controller;
        set(manager,"landingGuide",&guide);
        set(map,"fieldController",&controller);
        owners["FieldMap"]=&map;
        extra_methods["IsDuplicateTransportationAll"]=reinterpret_cast<void*>(&landing_fixture::landing_overlap);
        reset_landing_state();spoken.clear();
        landing_fixture::occupied=true;
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.empty() && landing_fixture::overlap_reads==1 && landing_fixture::overlap_vehicle==6,
               "a positive native FFV preview cannot announce an occupied landing");
        landing_fixture::occupied=false;
        d_SwitchLandable(&manager,true,nullptr);
        d_SwitchLandable(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land"} && landing_fixture::overlap_reads==2,
               "leaving the overlap restores one cue and steady landable state needs no model query");
        owners.erase("FieldMap");extra_methods.erase("IsDuplicateTransportationAll");
    }
    {
        fixture::game=game::Id::FF5;
        Node manager, guide, flight;
        set(manager, "landingGuide", &guide);
        auto& input_enabled = landing_fixture::flight_flag(flight, "<InputEnable>k__BackingField");
        input_enabled = true;
        field::fixture_map=1;
        field::fixture_vehicle={true,11,8,{}};
        spoken.clear();
        landing_fixture::originals=0;
        landing_fixture::flight_selections=0;
        constexpr auto land_open = L"Land selected. Up selects Fly higher.";
        constexpr auto climb_open = L"Fly higher selected. Down selects Land.";
        d_ff5_flight_actions(&flight,nullptr,&flight,nullptr,nullptr,nullptr);
        expect(spoken.empty(),"a one-action setup does not speak a two-choice menu");
        d_ShowLandingGuide(&manager,true,nullptr);
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land",land_open},
               "native terrain and the actual selected choice are distinct");
        d_ff5_flight_selection(&flight,true,nullptr);
        d_ff5_flight_selection(&flight,true,nullptr);
        d_ff5_flight_selection(&flight,false,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land",land_open,L"Fly higher",L"Land"},
               "only real native highlight changes are read");
        input_enabled=false;
        set(flight,"upAction",nullptr);
        set(flight,"downAction",nullptr);
        d_ff5_flight_selection(&flight,true,nullptr);
        expect(spoken.size()==4,"native close clears input and prevents stale choice speech");
        landing_fixture::flight_flag(flight,"selectedUp")=true;
        input_enabled=true;
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        expect(spoken.size()==5&&spoken.back()==climb_open,"reopening respects a remembered Up highlight");
        landing_fixture::blocked=true;
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        d_ff5_flight_selection(&flight,false,nullptr);
        landing_fixture::blocked=false;
        field::fixture_vehicle={true,6,8,{}};
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        d_ff5_flight_selection(&flight,true,nullptr);
        field::fixture_vehicle={true,11,8,{}};
        field::fixture_map=299;
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        d_ff5_flight_selection(&flight,false,nullptr);
        expect(spoken.size()==5,"transitions, ordinary models and other maps stay quiet");
        field::fixture_map=1;
        d_SwitchLandable(&manager,false,nullptr);
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        expect(spoken.size()==6&&spoken.back()==land_open,
               "the Land choice speaks even where the separate terrain cue stays silent");
        expect(landing_fixture::originals==9&&landing_fixture::flight_selections==14,
               "every installation and selection forwards its original once");
        field::fixture_map=19;
        field::fixture_vehicle={true,::field::kFf5DivingSailingAirship,2,{}};
        spoken.clear();
        landing_fixture::flight_flag(flight,"selectedUp")=false;
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        d_ff5_flight_selection(&flight,true,nullptr);
        d_ff5_flight_selection(&flight,false,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Dive selected.",L"Take off",L"Dive"},
               "the merged-world chooser opens on Dive and reads native highlight changes");
        landing_fixture::flight_flag(flight,"selectedUp")=true;
        d_ff5_flight_actions(&flight,&flight,&flight,nullptr,nullptr,nullptr);
        expect(spoken.size()==4&&spoken.back()==L"Take off selected.",
               "the merged-world chooser can open on Take off without appending a key hint");
        field::fixture_map=4;
    }
    for(int n=1;n<=6;++n){
        fixture::game=static_cast<game::Id>(n);Node manager,guide,other,hidden;
        guide.active=hidden.active=false;set(manager,"landingGuide",&guide);set(other,"landingGuide",&hidden);
        landing_fixture::ready=true;landing_fixture::blocked=false;
        field::fixture_vehicle={true,3,3,{}};
        reset_landing_state();spoken.clear();landing_fixture::originals=0;
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land"},"native Show path speaks with stale on-foot cache; no Switch callback required");
        expect(last_announcement_time()>=0,"shared FF6 priority timestamp follows the actual spoken edge");
        d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.size()==1,"both native producers share one state edge, not repeated text suppression");
        d_SwitchLandable(&other,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.size()==1,"another hidden guide cannot reset the active guide's edge");
        d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.size()==2,"leaving and re-entering landable terrain announces the new edge");
        d_HideLandingGuide(&manager,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.size()==2,"hidden guide updates remain silent");
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.size()==3,"a new visible landing guide after disembarking can announce again");
        reset_landing_state();d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.size()==4,"map/battle context reset permits the fresh visible guide");
        expect(landing_fixture::originals==11,"every native operation runs exactly once");

        reset_landing_state();spoken.clear();
        const double before_preview=last_announcement_time();
        for(int type:{0,1,4,5,13,-1}) {
            field::fixture_vehicle={true,2,type,{}};
            d_ShowLandingGuide(&manager,true,nullptr);
            d_SwitchLandable(&manager,false,nullptr);d_SwitchLandable(&manager,true,nullptr);
        }
        field::fixture_vehicle={};d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.empty()&&last_announcement_time()==before_preview,"foot, automatic canoe, markers, invalid and unknown vehicles stay silent without claiming speech priority");
        for(int type:{2,3,6,7,8,9,10,11,12}) {
            field::fixture_vehicle={true,20+type,type,{}};
            d_ShowLandingGuide(&manager,true,nullptr);
            const auto count=spoken.size();
            d_SwitchLandable(&manager,true,nullptr);
            expect(spoken.size()==count,"same mounted model retains its guide edge");
        }
        expect(spoken.size()==9,"native manual mounted vehicles each establish a fresh landing context");
        field::fixture_vehicle={true,1,1,{}};d_ShowLandingGuide(&manager,true,nullptr);
        field::fixture_vehicle={true,3,3,{}};d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.size()==10,"boarding after an on-foot preview cannot inherit its landable state");

        // Reproduce the own-log sequence: guide initialization between native
        // ChangeMap1 and FieldReady2, then Player3 without a movement edge.
        reset_landing_state();spoken.clear();landing_fixture::originals=0;
        const double prior_speech=last_announcement_time();
        landing_fixture::ready=false;
        d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.empty()&&last_announcement_time()==prior_speech,"loading a landable guide is silent and cannot claim FF6 speech priority");
        landing_fixture::ready=true;
        d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.empty(),"control returning does not replay the loading-time state");
        d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land"},"a real landability edge after loading still announces");
        expect(landing_fixture::originals==6,"loading suppression preserves each native operation exactly once");

        // Ready Player/Transport state alone is insufficient during a fade or
        // queued transition. The shared input-context gate owns those cases.
        for(bool initial:{false,true}) {
            reset_landing_state();spoken.clear();landing_fixture::originals=0;
            landing_fixture::blocked=true;
            d_ShowLandingGuide(&manager,initial,nullptr);
            d_ShowLandingGuide(&manager,true,nullptr);
            expect(spoken.empty(),"native initialization/changes during fades remain silent");
            landing_fixture::blocked=false;d_ShowLandingGuide(&manager,true,nullptr);
            expect(spoken.empty(),"fade completion cannot replay an already observed landable state");
            d_ShowLandingGuide(&manager,false,nullptr);d_SwitchLandable(&manager,true,nullptr);
            expect(spoken==std::vector<std::wstring>{L"Can land"},"Switch producer still speaks a new live edge after a fade");
            expect(landing_fixture::originals==5,"fade suppression never skips the native producer");
        }
        for(bool initial:{false,true}) {
            reset_landing_state();spoken.clear();landing_fixture::ready=false;
            d_ShowLandingGuide(&manager,initial,nullptr);
            landing_fixture::ready=true;d_ShowLandingGuide(&manager,initial,nullptr);
            expect(spoken.empty(),"initial unavailable or landable baseline stays silent after load/menu/battle return");
            d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
            expect(spoken==std::vector<std::wstring>{L"Can land"},"subsequent live movement keeps landing guidance in either initial state");
        }
    }
    {
        fixture::game=game::Id::FF3;field::fixture_vehicle={true,9,3,{}};
        field::fixture_map=4;Node manager,guide,map,controller;
        guide.active=true;set(manager,"landingGuide",&guide);set(map,"fieldController",&controller);
        owners["FieldMap"]=&map;
        extra_methods["ConvertWorldPositionToCellPosition"]=reinterpret_cast<void*>(&landing_fixture::to_cell);
        extra_methods["GetCellAttribute"]=reinterpret_cast<void*>(&landing_fixture::get_attribute);
        landing_fixture::ready=true;landing_fixture::blocked=false;landing_fixture::attribute=4;
        reset_landing_state();spoken.clear();d_ShowLandingGuide(&manager,true,nullptr);
        landing_fixture::attribute=16;d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land",L"Can dive"},"Nautilus changes land to dive while the native guide stays available, with one action edge across both producers");
        landing_fixture::attribute=14;d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land",L"Can dive",L"Can land"},"Nautilus changes dive back to ordinary landing without a false unavailable edge");
        d_ShowLandingGuide(&manager,false,nullptr);landing_fixture::attribute=16;d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.back()==L"Can dive"&&spoken.size()==4,"a newly available native dive zone announces Can dive");
        reset_landing_state();spoken.clear();landing_fixture::ready=false;d_ShowLandingGuide(&manager,true,nullptr);
        landing_fixture::ready=true;d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.empty(),"loading-time dive availability is seeded silently and never replayed at control return");
        d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can dive"},"later live dive availability remains audible after loading");
        reset_landing_state();spoken.clear();landing_fixture::attribute=4;
        d_ShowLandingGuide(&manager,true,nullptr);
        landing_fixture::walking=true;landing_fixture::attribute=16;
        d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can land"},"Autowalk hides a change from landing to diving inside a visible guide");
        landing_fixture::walking=false;
        reset_landing_state();spoken.clear();landing_fixture::attribute_throws=true;
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.empty(),"failed native terrain observation cannot claim either a dive or a landing");
        landing_fixture::attribute_throws=false;
        landing_fixture::cell={-253,-252,0};
        expect(available_action(field::fixture_vehicle)==LandingAction::Dive,"wrapped native coordinates identify the same actual dive terrain");
        landing_fixture::cell={NAN,4,0};const auto malformed_reads=landing_fixture::attribute_reads;
        expect(available_action(field::fixture_vehicle)==LandingAction::Unknown&&landing_fixture::attribute_reads==malformed_reads,"invalid conversion cannot enter native attribute wrapping or fabricate dive availability");
        landing_fixture::cell={3,4,0};
        const auto began=std::chrono::steady_clock::now();double peak=0;
        for(int i=0;i<1000;++i){const auto one=std::chrono::steady_clock::now();
            expect(available_action(field::fixture_vehicle)==LandingAction::Dive,"bounded copied native dive observation remains stable");
            peak=std::max(peak,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-one).count());}
        std::printf("Dive observer1000 fake-owner samples: %.3fms aggregate/%.3fms peak; real native/frame/audio unmeasured\n",std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count(),peak);
        const auto reads=landing_fixture::attribute_reads;
        for(int n:{1,2,4,5,6}) {fixture::game=static_cast<game::Id>(n);reset_landing_state();d_ShowLandingGuide(&manager,true,nullptr);}
        fixture::game=game::Id::FF3;field::fixture_vehicle.id=8;reset_landing_state();d_ShowLandingGuide(&manager,true,nullptr);
        expect(landing_fixture::attribute_reads==reads,"other games and unupgraded Nautilus add no terrain query or dive capability");
        fixture::game=game::Id::FF3;field::fixture_vehicle={true,14,6,{}};field::fixture_map=3;
        reset_landing_state();spoken.clear();d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can surface"},"underwater Nautilus uses Can surface once across both native guide producers");
        d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can surface",L"Can surface"},"leaving and returning to a native surface zone announces a new surface opportunity");
        reset_landing_state();spoken.clear();landing_fixture::walking=true;
        d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.empty(),"Autowalk consumes a surfacing edge silently across both producers");
        landing_fixture::walking=false;
        d_SwitchLandable(&manager,true,nullptr);
        expect(spoken.empty(),"a suppressed edge does not play back when Autowalk stops");
        d_ShowLandingGuide(&manager,false,nullptr);d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can surface"},"manual travel announces the next native surfacing edge");
        fixture::game=game::Id::FF5;
        for(int id:{8,13}){field::fixture_vehicle={true,id,6,{}};reset_landing_state();spoken.clear();d_ShowLandingGuide(&manager,true,nullptr);
            expect(spoken==std::vector<std::wstring>{L"Can surface"},"both actual FFV submarine models use the same surface action term");}
        expect(landing_fixture::attribute_reads==reads,"submarine surfacing uses native guide availability without a terrain query");
        owners.erase("FieldMap");extra_methods.erase("ConvertWorldPositionToCellPosition");extra_methods.erase("GetCellAttribute");
    }
    {
        Node manager,guide;
        set(manager,"landingGuide",&guide);
        field::fixture_map=4;
        field::fixture_vehicle={true,6,3,{}};
        for (int n=1;n<=6;++n) {
            fixture::game=static_cast<game::Id>(n);
            reset_landing_state();spoken.clear();landing_fixture::walking=true;
            d_ShowLandingGuide(&manager,true,nullptr);d_SwitchLandable(&manager,true,nullptr);
            expect(spoken.empty(),"ordinary landing readiness stays quiet during Autowalk in each game");
            landing_fixture::walking=false;
            d_ShowLandingGuide(&manager,false,nullptr);d_SwitchLandable(&manager,true,nullptr);
            expect(spoken==std::vector<std::wstring>{L"Can land"},"manual travel retains ordinary landing readiness in each game");
        }
    }
    {
        fixture::game=game::Id::FF4;
        Node manager,guide,save,data;
        set(manager,"landingGuide",&guide);
        set(save,"<SaveData>k__BackingField",&data);
        auto& carrying=*reinterpret_cast<bool*>(reinterpret_cast<char*>(&data)+fixture::offset("carryingHoverShip"));
        landing_fixture::save_manager=&save;
        field::fixture_vehicle={true,10,8,{}};
        bool available=true;
        reset_landing_state();spoken.clear();
        carrying=false;
        landing_fixture::cargo_event_handled=false;
        expect(!d_ff4_landing_event(&data,10,nullptr,&available,nullptr)&&available&&spoken.empty(),
               "ordinary landable terrain does not mean a hovercraft can be picked up");
        landing_fixture::cargo_event_handled=true;
        available=false;
        expect(d_ff4_landing_event(&data,10,nullptr,&available,nullptr)&&!available,
               "a native pickup keeps both the handled return and the original landing flag");
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can pick up hovercraft"},
               "the parked hovercraft speaks once even though the ordinary landing flag is false");
        landing_fixture::cargo_event_handled=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::cargo_event_handled=true;
        d_ff4_landing_event(&data,8,nullptr,&available,nullptr);
        expect(spoken.size()==1,"the Falcon is not the hovercraft carrier");
        landing_fixture::blocked=true;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::blocked=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken.size()==1,"a pickup edge during a transition remains silent");
        landing_fixture::cargo_event_handled=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::cargo_event_handled=true;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken.size()==2&&spoken.back()==L"Can pick up hovercraft", "flying away and back re-arms pickup speech");

        spoken.clear();
        carrying=true;
        landing_fixture::cargo_landing_output=true;
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken.empty(),"the generic guide does not claim aircraft landing while carrying");
        expect(d_ff4_landing_event(&data,10,nullptr,&available,nullptr)&&available,
               "the observer preserves the native lowering result");
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can lower hovercraft"},
               "the cargo landing result speaks once on entering a native lowering area");
        landing_fixture::cargo_landing_output=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::walking=true;
        landing_fixture::cargo_landing_output=true;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken.size()==1,"Autowalk consumes hovercraft readiness without announcing it");
        landing_fixture::walking=false;
        landing_fixture::cargo_landing_output=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::cargo_landing_output=true;
        landing_fixture::blocked=true;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        landing_fixture::blocked=false;
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        expect(spoken.size()==1,"lowering availability during a transition remains silent");
        carrying=false;
        landing_fixture::cargo_event_handled=false;
        landing_fixture::cargo_landing_output.reset();
        d_ff4_landing_event(&data,10,nullptr,&available,nullptr);
        d_ShowLandingGuide(&manager,true,nullptr);
        expect(spoken==std::vector<std::wstring>{L"Can lower hovercraft",L"Can land"},
               "the Enterprise's ordinary landing cue returns once the craft is released");
        landing_fixture::save_manager=nullptr;
    }
    {
        namespace airship=ffpr::ff6;
        fixture::game=game::Id::FF6;
        Node map,controller,controls,player;
        fixture::set(map,"fieldController",&controller);
        fixture::set(controls,"fieldPlayer",&player);
        owners["FieldMap"]=&map;
        airship::o_SetZAxisRotateBirdCamera=&landing_fixture::rotate_camera;
        airship::o_SetFlightAltitude=&landing_fixture::raise_camera;
        airship::o_SwitchInputEnable=&landing_fixture::activate_airship;
        extra_methods["GetZAxisRotateBirdCamera"]=reinterpret_cast<void*>(&landing_fixture::read_camera_angle);
        extra_methods["GetFlightAltitudeFieldOfViewRatio"]=reinterpret_cast<void*>(&landing_fixture::read_camera_height);
        auto& reads=landing_fixture::camera_reads;
        auto& writes=landing_fixture::camera_writes;
        landing_fixture::ready=true;
        for (const int id : {7,8}) {
            field::fixture_vehicle={true,id,8,{}};
            spoken.clear();reads=writes=0;
            airship::d_SwitchInputEnable(&controls,true,nullptr);
            airship::d_SetZAxisRotateBirdCamera(&controller,90.0f,nullptr);
            airship::d_SetFlightAltitude(&controller,0.8f,nullptr);
            airship::announce_airship_or_character_status();
            expect(spoken.empty()&&reads==0&&writes==3,
                   "scripted Trance still uses its native camera, without airship reads or speech");
        }
        for (const int id : {4,5}) {
            field::fixture_vehicle={true,id,8,{}};
            spoken.clear();reads=writes=0;
            landing_fixture::camera_angle=90.0f;
            landing_fixture::camera_height=0.8f;
            airship::g_last_direction=airship::g_last_altitude=-1;
            airship::d_SwitchInputEnable(&controls,true,nullptr);
            airship::d_SetZAxisRotateBirdCamera(&controller,180.0f,nullptr);
            airship::d_SetFlightAltitude(&controller,0.2f,nullptr);
            airship::announce_airship_or_character_status();
            expect(spoken.size()==5&&spoken.back()==L"Heading 180 degrees. Low altitude"&&reads==6&&writes==3,
                   "the Blackjack and Falcon read the actual heading and altitude under player control");
            const auto accepted=spoken.size();
            airship::d_SwitchInputEnable(&controls,false,nullptr);
            airship::d_SetFlightAltitude(&controller,0.7f,nullptr);
            expect(spoken.size()==accepted&&reads==6,"disabled controls do not read the flight camera");
        }
        spoken.clear();reads=writes=0;landing_fixture::ready=false;
        airship::d_SwitchInputEnable(&controls,true,nullptr);
        airship::d_SetFlightAltitude(&controller,0.7f,nullptr);
        expect(spoken.empty()&&reads==0&&writes==2,"loading and native events do not read the flight camera");
        landing_fixture::ready=true;
        namespace ms=ffpr::fieldnav::move_state;
        airship::install_vehicle_words();
        ms::fixture_mode=ms::kAirship;
        ms::fixture_name=L"Trance";
        expect(queries::text("MoveStateHelper.GetMoveStateName")==L"Trance",
               "the vehicle status uses the actual native flight name in the cutscene");
        ms::fixture_mode=ms::kCanoe;
        expect(queries::text("MoveStateHelper.GetMoveStateName")==L"Chocobo",
               "the FFVI chocobo label remains available");
        ms::fixture_mode=ms::kWalk;
        airship::g_airship=nullptr;
        extra_methods.erase("GetZAxisRotateBirdCamera");
        extra_methods.erase("GetFlightAltitudeFieldOfViewRatio");
        owners.erase("FieldMap");
        owners.erase("FieldPlayerController");
    }
    expect(wrong==0,"native view reads remain on their owner");
    fixture::game=game::Id::FF3;spoken.clear();field::fixture_move=0;field::fixture_asset=false;
    on_get_on(5);
    expect(spoken.empty(),"restored canoe context cannot announce boarding while the local player still has the walking asset");
    field::fixture_asset=true;on_get_on(5);
    expect(spoken==std::vector<std::wstring>{L"On canoe"},"actually applied canoe asset permits native boarding feedback");
    std::printf("All-six landing-guide actual-source detours: %d failures\n",failures);return failures?1:0;
}
