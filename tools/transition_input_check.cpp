// check-sources: input/bindings.cpp text.cpp
// Actual keyboard binding dispatch and controller router; native/UI boundaries only are fake.
#include <cstdio>
#include <cstring>
#define install keyboard_install
#define s_install keyboard_registration
#include "../src/core/input/input_manager.cpp"
#undef install
#undef s_install
#include "../src/core/input/controller_router.cpp"
namespace fixture {
bool blocked = true, buttons = false, teleport = false,battle=false,menu_active=false;int one_button=-1;
bool soundscape=true;int single_key=-1;
bool interception=true,focused=true;
bool guide_active=false,choice_repeat=false,information=false,key_help=false;
bool shop=false,shop_panel=false;
bool party_overview=false;
bool text_input=false;
int terrain_field_reads=0, terrain_battle_reads=0;
struct Controller { void* player=reinterpret_cast<void*>(1); } controller;
int keymap = 0;int modifier=0;
std::string last_action;
float trigger = 1;
int actions = 0, speech = 0, native_reads = 0, modal_calls = 0,key_state_reads=0;
}
namespace core { Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {} }
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
il2cpp::Class* Class::get() { ++fixture::native_reads; return nullptr; }
int32_t Field::get() { ++fixture::native_reads; return std::strcmp(name,"fieldPlayer")==0?0:-1; }
il2cpp::Method* Method::get() { ++fixture::native_reads; return nullptr; }
void* Method::ptr() { ++fixture::native_reads; return nullptr; }
void call_failed_note(const char*) {}
}
namespace unity {
bool alive(void*) { ++fixture::native_reads; return false; }
void* get_component(void*, ref::Class&) { ++fixture::native_reads; return nullptr; }
}
namespace field::cache { void* get(ref::Class&) { ++fixture::native_reads; return &fixture::controller; } }
namespace field::terrain {
bool supported() { return true; }
void announce_field() { ++fixture::terrain_field_reads; ++fixture::actions; }
void announce_battle() { ++fixture::terrain_battle_reads; ++fixture::actions; }
}
namespace log_ { void write(const char*, ...) {} }
namespace actions {
bool defined(const char*) { return false; }
bool run(const char* action) { fixture::last_action = action; ++fixture::actions; return true; }
void define(const char*, Fn) {}
}
namespace queries {
bool is(const char* name) {
    if(std::strcmp(name,"PuzzleGuide.IsActive")==0)return fixture::guide_active;
    if(std::strcmp(name,"PuzzleGuide.CanRepeatDuringEvent")==0)return fixture::choice_repeat;
    if (std::strcmp(name, "GameStatePatches.IsInputTransitionBlocked") == 0) return fixture::blocked;
    if (std::strcmp(name, "GameStatePatches.IsFieldNavigationReady") == 0) return !fixture::blocked;
    if(std::strcmp(name,"BattleStateHelper.IsInBattle")==0)return fixture::battle;
    if(std::strcmp(name,"ReviewBuffer.IsInformation")==0)return fixture::information;
    if(std::strcmp(name,"FieldMenu.PartyOverviewActive")==0)return fixture::party_overview&&!fixture::blocked;
    if(std::strcmp(name,"ShopMenuTracker.IsShopMenuActive")==0||std::strcmp(name,"ShopMenuTracker.ValidateState")==0)return fixture::shop;
    if(std::strcmp(name,"ShopPartyReader.IsPanelShown")==0)return fixture::shop&&fixture::shop_panel;
    if(std::strcmp(name,"KeyHelpReader.IsScreenActive")==0)return fixture::key_help;
    if(std::strcmp(name,"TextInputWindow.IsOpen")==0)return fixture::text_input;
    return std::strcmp(name, "NavigationTargetTracker.IsEntity") == 0;
}
bool defined(const char*) { return false; }
void define(const char*, std::function<bool()>) {}
void define_text(const char*, std::function<std::wstring()>) {}
}
namespace menu_state { bool any_active() { return fixture::menu_active; } }
namespace frame { void subscribe(void (*)(), const char*) {} }
namespace modtext {
std::wstring T(std::wstring_view value) { return std::wstring(value); }
std::wstring TF(std::wstring_view value, std::initializer_list<std::wstring>) { return std::wstring(value); }
}
namespace ffpr { void say(std::wstring_view, bool) { ++fixture::speech; } void say_menu(std::wstring_view,bool){++fixture::speech;} void silence() { ++fixture::speech; } }
namespace ffpr::battle { void announce_acting_character_appearance() { ++fixture::actions; } }
namespace ffpr::fieldnav::autowalk { void input_updated() {} }
namespace ui {
namespace confirmation {bool is_open(){return false;}}
namespace text_input {bool is_open(){return false;}}
bool any_modal_open() { return false; }
bool handle_modal_input() { ++fixture::modal_calls; return fixture::text_input||input::bindings::update_capture(); }
namespace mod_menu {
bool is_open() { return false; }
void open() { ++fixture::actions; } void close() { ++fixture::actions; }
void navigate_previous() { ++fixture::actions; } void navigate_next() { ++fixture::actions; }
void adjust_current_item(int) { ++fixture::actions; } void toggle_current_item() { ++fixture::actions; }
void back() { ++fixture::actions; }
}
}
namespace settings {
int get_int(const char* key, int fallback) { return std::string(key) == ui::prefs::kNavigationKeymap ? fixture::keymap : fallback; }
bool get_bool(const char* key, bool fallback) {
    if(std::string(key)=="Soundscape")return fixture::soundscape;
    return std::string(key) == ui::prefs::kTeleportShortcuts ? fixture::teleport : fallback;
}
void set_int(const char*, int) { ++fixture::actions; }
}
namespace input {
bool interception_enabled(){return fixture::interception;}
bool key_held(Key){return false;} bool key_in_use(Key k){++fixture::key_state_reads;return fixture::single_key==int(k);}
const char* key_name(Key){return "Key";}
float right_stick_x(){return 0;}float right_stick_y(){return 0;}
bool key_pressed(Key k) { if(k==Key::F9)return fixture::single_key==int(k);return fixture::single_key<0 || fixture::single_key==int(k); } bool any_key_pressed() { return true; }
bool shift_held() { return (fixture::modifier&1)!=0; } bool ctrl_held() { return (fixture::modifier&2)!=0; } bool alt_held() { return (fixture::modifier&4)!=0; }
bool game_window_focused() { return fixture::focused; } bool gamepad_available() { return true; }
bool sdl_ready() { return true; }
bool button_pressed(int i) { return fixture::buttons || fixture::one_button==i; } bool button_held(int i) { return fixture::buttons || fixture::one_button==i; }
float left_trigger() { return fixture::trigger; } float right_trigger() { return 0; }
float left_stick_x() { return 0; } float left_stick_y() { return 0; }
std::wstring button_label(int) { return L"Button"; }
void update_native_input_ownership() {}
namespace global_hotkeys { void announce_current_vehicle() { ++fixture::actions; } void handle_item_details_key() { ++fixture::actions; } }
namespace gamepad {
void update() {} void shutdown() {}
bool dpad_up_pressed() { return fixture::buttons; } bool dpad_down_pressed() { return fixture::buttons; }
bool dpad_left_pressed() { return fixture::buttons; } bool dpad_right_pressed() { return fixture::buttons; }
bool rstick_up_pressed() { return fixture::buttons; } bool rstick_down_pressed() { return fixture::buttons; }
bool rstick_left_pressed() { return fixture::buttons; } bool rstick_right_pressed() { return fixture::buttons; }
bool lstick_up_pressed() { return fixture::buttons; } bool lstick_down_pressed() { return fixture::buttons; }
bool lstick_left_pressed() { return fixture::buttons; } bool lstick_right_pressed() { return fixture::buttons; }
}
}
namespace fixture {
bool execute(input::Key key,input::Mod mods,input::Context context) {
    if(blocked)return false;
    const int before=actions,oldkey=single_key,oldmod=modifier;
    single_key=int(key);modifier=int(mods);
    input::dispatch_registered_bindings(context);
    single_key=oldkey;modifier=oldmod;return actions>before;
}
}
int main() {
    int failures = 0;
    auto expect = [&](bool ok, const char* reason) { if (!ok) { ++failures; std::printf("FAIL %s\n", reason); } };
    input::initialize_bindings();input::install();
    for (const auto& entry : input::g_bindings) for (const auto& binding : entry.list)
        expect(!fixture::execute(entry.key, binding.mod, binding.ctx), "every registered keyboard binding rejects a transition");
    fixture::buttons = true; input::g_state = input::RouterState::ModMode; input::g_stick_click_button = input::kRightStick;
    input::bindings::begin_frame();input::router::update(input::Context::Field); input::update();
    expect(fixture::actions == 0 && fixture::speech == 0 && fixture::native_reads == 0 && fixture::modal_calls == 0,
        "loading input performs no mod action, speech, engine/cache lookup or modal callback");
    expect(!input::field_active() && input::g_stick_click_button < 0 && input::g_state == input::RouterState::Normal,
        "loading drops pending controller mod/stick gestures and field readiness");
    fixture::buttons = false; fixture::blocked = false;
    input::bindings::begin_frame();input::router::update(input::Context::Field);
    expect(fixture::actions == 0 && fixture::speech == 0, "LT held through loading cannot request navigation on return");
    fixture::trigger = 0; input::bindings::begin_frame();input::router::update(input::Context::Field);
    fixture::trigger = 1; input::bindings::begin_frame();input::router::update(input::Context::Field);
    expect(fixture::actions == 1, "a fresh LT press requests navigation after native readiness returns");
    expect(fixture::execute(input::Key::P, input::Mod::None, input::Context::Field) && fixture::actions == 2,
        "fresh keyboard directions remain available after loading");
    auto binding = [&](input::Key key, input::Mod mod, const char* action) {
        fixture::last_action.clear();
        const bool ran = fixture::execute(key, mod, input::Context::Field);
        expect(action ? ran && fixture::last_action == action : !ran && fixture::last_action.empty(),
               "only the selected navigation keymap dispatches its exact action");
    };
    using K = input::Key; using M = input::Mod;
    using C = input::Context;
    const auto review_key = [](K key, M modifier) {
        const int previous_key = fixture::single_key, previous_modifier = fixture::modifier;
        fixture::single_key = int(key); fixture::modifier = int(modifier);
        const bool review = input::bindings::entity_review_key(key);
        fixture::single_key = previous_key; fixture::modifier = previous_modifier;
        return review;
    };
    fixture::menu_active=true;
    expect(!fixture::execute(K::L,M::None,input::determine_context(false)) &&
           !fixture::execute(K::P,M::None,input::determine_context(false)),
           "a leftover field spell menu flag blocks ordinary Pathfinder input");
    fixture::menu_active=false;
    for (int layout : {0,1}) {
        fixture::keymap=layout;
        const auto browse=layout?K::RightBracket:K::L;
        const auto directions=layout?K::Backslash:K::P;
        expect(fixture::execute(browse,M::None,input::determine_context(false))&&fixture::last_action=="Mod.CycleNext",
               "arrival with the spell menu retired immediately accepts Pathfinder browse");
        expect(fixture::execute(directions,M::None,input::determine_context(false))&&fixture::last_action=="Mod.NavigateToEntity",
               "arrival with the spell menu retired immediately accepts directions");
        expect(fixture::execute(browse,M::Shift,input::determine_context(false))&&fixture::last_action=="Mod.CycleNextCategory",
               "arrival with the spell menu retired immediately accepts category and Storyline selection");
    }
    fixture::keymap=0;
    expect(fixture::execute(K::M,M::Alt,C::Field) && fixture::terrain_field_reads==1,
           "Alt+M reports the field terrain");
    expect(fixture::execute(K::M,M::Alt,C::Battle) && fixture::terrain_battle_reads==1,
           "Alt+M reports the battle terrain");
    expect(!fixture::execute(K::M,M::Alt,C::Global) && !fixture::execute(K::M,M::Ctrl,C::Global) &&
           !fixture::execute(K::M,M::Ctrl,C::Battle), "terrain and map details honor their respective contexts");
    binding(K::M,M::Ctrl,"Mod.AnnounceMapDescription");
    binding(K::M,M::Shift,"Mod.ToggleMapExitFilter");
    expect(fixture::terrain_field_reads==1, "Ctrl+M and Shift+M do not dispatch terrain");
    binding(K::M,M::None,"Mod.AnnounceCurrentMap");
    for (int layout = 0; layout < 2; ++layout) {
        fixture::keymap = layout;
        binding(K::P, M::None, layout ? "Mod.AnnounceEntityOnly" : "Mod.NavigateToEntity");
        binding(K::P, M::Shift, layout ? "Mod.ResetToAllCategory" : "Mod.TogglePathfindingFilter");
        binding(K::P, M::Ctrl, layout ? nullptr : "Mod.ToggleToLayerFilter");
        binding(K::Backslash, M::Alt, "Mod.ToggleEventGroupFilter");
        binding(K::Backslash, M::CtrlShift, "Mod.ToggleStoryGateFilter");
        binding(K::Backslash, M::ShiftAlt, "Mod.ToggleAutowalk");
        binding(K::Backslash, M::CtrlShiftAlt, nullptr);
        binding(K::K, M::None, layout ? nullptr : "Mod.AnnounceEntityOnly");
        binding(K::K, M::Shift, layout ? nullptr : "Mod.ResetToAllCategory");
        binding(K::J, M::None, layout ? nullptr : "Mod.CyclePrevious");
        expect(review_key(K::J,M::None)==(layout==0),"Previous Entity exempts the effective Letters key only");
        binding(K::L, M::Shift, layout ? nullptr : "Mod.CycleNextCategory");
        expect(!review_key(K::L,M::Shift),"category changes retain the normal stop policy");
        binding(K::LeftBracket, M::None, layout ? "Mod.CyclePrevious" : nullptr);
        expect(review_key(K::LeftBracket,M::None)==(layout==1),"Previous Entity exempts the effective Brackets key only");
        binding(K::RightBracket, M::Shift, layout ? "Mod.CycleNextCategory" : nullptr);
        binding(K::Backslash, M::None, layout ? "Mod.NavigateToEntity" : nullptr);
        binding(K::Backslash, M::Shift, layout ? "Mod.TogglePathfindingFilter" : nullptr);
        binding(K::Backslash, M::Ctrl, layout ? "Mod.ToggleToLayerFilter" : nullptr);
        binding(K::F6, M::None, "Mod.ToggleAudioBeacons");
        binding(K::F6, M::Shift, "Mod.ToggleBeaconMode");
        binding(K::Semicolon,M::Shift,"Soundscape.RangeDown");
        binding(K::Quote,M::Shift,"Soundscape.RangeUp");
        binding(K::Quote,M::Ctrl,"Mod.ToggleSoundscape");
        for (K removed : {K::Alpha9, K::Minus, K::Equals}) binding(removed, M::None, nullptr);
        binding(K::UpArrow, M::Ctrl, nullptr);
        fixture::teleport = true; binding(K::UpArrow, M::Ctrl, "Mod.TeleportNorth"); fixture::teleport = false;
    }
    fixture::keymap=0;fixture::single_key=int(K::Backslash);fixture::last_action.clear();
    const int before_layout=fixture::actions;input::update();
    expect(fixture::actions==before_layout&&fixture::last_action.empty(),"FF2 reported backslash no-op reproduces through full input tick with Letters layout and soundscape On");
    fixture::keymap=1;input::update();
    expect(fixture::actions==before_layout+1&&fixture::last_action=="Mod.NavigateToEntity"&&fixture::soundscape,
        "selecting Brackets dispatches actual full-tick navigation without disabling soundscape");
    for (const auto context : {input::Context::Global, input::Context::Battle, input::Context::Shop,
                               input::Context::Information}) {
        expect(fixture::execute(K::Backslash, M::ShiftAlt, context) && fixture::last_action == "Mod.ToggleAutowalk",
               "the Autowalk chord dispatches the shared action outside the field");
    }
    fixture::modifier = int(M::ShiftAlt);
    fixture::last_action.clear();
    input::update();
    expect(fixture::last_action == "Mod.ToggleAutowalk", "the full keyboard tick runs the Autowalk toggle");
    fixture::last_action.clear();
    fixture::focused = false;
    input::update();
    fixture::focused = true;
    expect(fixture::last_action.empty(), "the Autowalk toggle rejects background input");
    fixture::text_input = true;
    input::update();
    fixture::text_input = false;
    expect(fixture::last_action.empty(), "text entry owns the Autowalk chord while open");
    fixture::blocked = true;
    input::update();
    fixture::blocked = false;
    expect(fixture::last_action.empty(), "the Autowalk chord rejects an input transition");
    fixture::modifier = 0;
    namespace b=input::bindings;
    auto index=[](const char*id) {const auto&v=b::entries();for(size_t i=0;i<v.size();++i)if(v[i].id==id)return int(i);return -1;};
    auto pad_frame=[&](int button,input::Context context=input::Context::Field) {
        fixture::one_button=button;b::begin_frame();input::router::update(context);
    };
    fixture::trigger=0;fixture::single_key=-2;fixture::buttons=false;input::router::reset();pad_frame(-1);
    const int mode=index("pad.mode.toggle"),gil=index("pad.mode.field.gil"),hp=index("pad.mode.battle.hp");
    std::wstring conflict;
    expect(mode>=0&&gil>=0&&hp>=0,"mod-mode entry and individual context functions are registered for remapping");
    expect(b::set(mode,15,-1,conflict),"mode entry can move from Back to an unused button");
    pad_frame(input::kBack);expect(input::router_state()==input::RouterState::Normal&&!input::router::is_button_consumed(input::kBack),"old mode button is released to the game after remapping");pad_frame(-1);
    const int before_mode=fixture::actions;pad_frame(15);
    expect(input::router_state()==input::RouterState::ModMode&&input::suppress_game_input()&&input::router::is_button_consumed(15)&&fixture::actions==before_mode,"new mode button enters and owns input without firing an underlying function");
    pad_frame(15);expect(input::router_state()==input::RouterState::ModMode,"holding replacement mode button cannot immediately toggle back");pad_frame(-1);
    expect(b::set(gil,input::kBack,-1,conflict),"freed former mode button can be assigned to a mod-mode function");
    const int before_gil=fixture::actions;
    pad_frame(input::kWest);expect(fixture::actions==before_gil&&input::router_state()==input::RouterState::ModMode,"old mod-mode function button no longer fires");pad_frame(-1);
    pad_frame(input::kBack);expect(fixture::last_action=="Mod.AnnounceGilAmount"&&fixture::actions==before_gil+1&&input::router_state()==input::RouterState::Normal,"remapped mod-mode function runs on the former mode button and returns normally");pad_frame(-1);
    pad_frame(15);pad_frame(-1);pad_frame(15);expect(input::router_state()==input::RouterState::Normal,"replacement mode button also cancels mod mode");pad_frame(-1);
    fixture::battle=true;expect(b::set(hp,16,-1,conflict),"battle mod-mode functions have independent remaps");
    pad_frame(15,input::Context::Battle);pad_frame(-1,input::Context::Battle);const int before_hp=fixture::actions;
    pad_frame(input::kWest,input::Context::Battle);expect(fixture::actions==before_hp,"old battle-mode function binding is inactive");pad_frame(-1,input::Context::Battle);
    pad_frame(16,input::Context::Battle);expect(fixture::last_action=="Mod.AnnounceCharacterStatus"&&fixture::actions==before_hp+1,"replacement battle-mode function dispatches correctly");pad_frame(-1,input::Context::Battle);
    expect(!b::set(mode,input::kBack,-1,conflict)&&conflict==L"Read Gil","restoring a mode button checks functions now assigned to its former input");
    b::reset_all();fixture::battle=false;
    // Same-label registrations previously collapsed onto Alpha1's catalog ID.
    // Exercise the real input manager + catalog + dispatch, not a fake matcher.
    fixture::single_key=-2;fixture::modifier=0;fixture::keymap=0;
    const std::string legacy="key.2.Battle: displayed party member statistics.-1";
    auto party_keys=[] {
        for(int i=0;i<9;++i) {
            const std::string action="BattleParty.Slot"+std::to_string(i+1);
            input::add_binding(K(int(K::Alpha1)+i),M::None,input::Context::Battle,
                               action.c_str(),"Battle: displayed party member statistics");
        }
    };
    party_keys();
    const auto count=b::entries().size();
    party_keys();expect(b::entries().size()==count,"repeat registration retains stable independent IDs");
    const int first=index(legacy.c_str());
    expect(first>=0&&b::entries()[first].default_primary==int(K::Alpha1),"slot1 retains its legacy persistent binding ID");
    for(int game=1;game<=6;++game)for(int i=0;i<9;++i) {
        fixture::last_action.clear();
        expect(fixture::execute(K(int(K::Alpha1)+i),M::None,input::Context::Battle)&&
               fixture::last_action=="BattleParty.Slot"+std::to_string(i+1),
               "all-six shared battle keys1..9 dispatch only their requested party slot");
    }
    expect(b::set(first,int(K::F12),0,conflict),"legacy party slot1 still supports independent remapping");
    fixture::last_action.clear();fixture::execute(K::F12,M::None,input::Context::Battle);
    expect(fixture::last_action=="BattleParty.Slot1","saved/effective slot1 remap dispatches its original action");
    fixture::last_action.clear();fixture::execute(K::Alpha2,M::None,input::Context::Battle);
    expect(fixture::last_action=="BattleParty.Slot2","remapping slot1 cannot steal slot2");
    b::reset(first);
    input::add_binding(K::Slash,M::None,C::BattleParty,"BattleParty.Slot1","Main overview slot test");
    fixture::menu_active=true;fixture::party_overview=true;fixture::single_key=int(K::Slash);fixture::last_action.clear();
    input::update();
    expect(fixture::last_action=="BattleParty.Slot1","the main menu overview uses the existing battle party binding");
    fixture::single_key=-2;input::update();
    fixture::party_overview=false;fixture::single_key=int(K::Slash);fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"another menu cannot use the party overview binding");
    fixture::single_key=-2;input::update();
    fixture::menu_active=false;fixture::party_overview=true;fixture::single_key=int(K::Slash);fixture::last_action.clear();
    input::update();
    expect(fixture::last_action=="WaypointHandler.PathfindToCurrentWaypoint","the field waypoint shortcut takes precedence over a stale overview");
    fixture::party_overview=false;fixture::single_key=-2;input::update();
    // Native Opera owns only guide information; loading/field actions remain
    // blocked. Exercise actual dispatch, saved remaps and release ownership.
    fixture::blocked=true;fixture::trigger=0;fixture::single_key=int(K::G);fixture::modifier=1;
    b::event_guide_context(true);fixture::last_action.clear();input::update();
    expect(fixture::last_action=="PuzzleGuide.Next","blocked performance accepts Shift+G through real full tick");
    fixture::modifier=2;input::update();expect(fixture::last_action=="PuzzleGuide.Stop","blocked performance accepts Ctrl+G");
    fixture::single_key=int(K::P);fixture::modifier=0;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"performance cannot dispatch ordinary pathfinding");
    int guide_index=-1;
    for(size_t i=0;i<b::entries().size();++i)if(b::entries()[i].label==L"Puzzle guide: start, or the current step again")guide_index=int(i);
    expect(b::set(guide_index,int(K::F12),0,conflict),"guide retains its original persistent remapping entry");
    fixture::single_key=int(K::F12);input::update();
    expect(fixture::last_action=="PuzzleGuide.Next"&&b::event_guide_keyboard_in_use(),"remapped guide dispatches and owns native input during performance");
    b::event_guide_context(false);fixture::modifier=0;
    expect(b::event_guide_keyboard_in_use(),"consumed primary stays owned after native event ends");
    fixture::single_key=-2;expect(!b::event_guide_keyboard_in_use(),"released guide primary retires ownership");
    b::event_guide_context(true);fixture::single_key=int(K::F12);b::event_guide_keyboard_in_use();
    fixture::focused=false;expect(!b::event_guide_keyboard_in_use(),"focus loss clears physical key ownership");
    fixture::last_action.clear();input::update();expect(fixture::last_action.empty(),"unfocused performance cannot dispatch");
    fixture::focused=true;fixture::single_key=-2;b::reset(guide_index);b::reset_all();input::router::reset();pad_frame(-1,input::Context::Global);
    pad_frame(input::kBack,input::Context::Global);pad_frame(-1,input::Context::Global);
    fixture::last_action.clear();pad_frame(input::kWest,input::Context::Global);
    expect(fixture::last_action.empty()&&input::router_state()==input::RouterState::ModMode,"event mod mode cannot dispatch Gil or field actions");
    pad_frame(-1,input::Context::Global);pad_frame(input::kRightShoulder,input::Context::Global);
    expect(fixture::last_action=="PuzzleGuide.Next"&&input::router_state()==input::RouterState::Normal,"event mod mode RB dispatches only guide next");
    pad_frame(-1,input::Context::Global);pad_frame(input::kBack,input::Context::Global);pad_frame(-1,input::Context::Global);pad_frame(input::kLeftShoulder,input::Context::Global);
    expect(fixture::last_action=="PuzzleGuide.Stop","event mod mode LB stops guide");
    b::event_guide_context(false);fixture::single_key=int(K::G);fixture::modifier=1;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"ordinary loading still rejects guide after native performance retires");
    fixture::guide_active=true;fixture::choice_repeat=true;fixture::last_action.clear();input::update();
    expect(fixture::last_action=="PuzzleGuide.Next"&&!b::event_guide_context(),"owned choice repeat dispatches without changing Opera's native qualification");
    fixture::choice_repeat=false;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"stop-only loading cannot start or repeat a guide");
    fixture::single_key=-2;b::event_guide_keyboard_in_use();b::keyboard_allowed(false);
    fixture::single_key=int(K::G);fixture::modifier=2;input::update();expect(fixture::last_action=="PuzzleGuide.Stop"&&b::event_guide_keyboard_in_use(),"Ctrl+G can retire and own its physical key during loading after a previous typing context");
    fixture::single_key=int(K::P);fixture::modifier=0;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"owned cancellation never grants ordinary field/pathfinding access");
    fixture::single_key=-2;input::update();pad_frame(-1,input::Context::Global);pad_frame(input::kBack,input::Context::Global);pad_frame(-1,input::Context::Global);
    fixture::last_action.clear();pad_frame(input::kRightShoulder,input::Context::Global);
    expect(fixture::last_action.empty(),"controller stop-only context cannot request guidance");
    pad_frame(-1,input::Context::Global);pad_frame(input::kLeftShoulder,input::Context::Global);
    expect(fixture::last_action=="PuzzleGuide.Stop","controller movie/loading mod mode can retire an owned guide");
    fixture::blocked=false;fixture::battle=true;b::owned_guide_context(false,true);pad_frame(-1,input::Context::Battle);
    expect(!input::g_event_mode,"owned cancellation preserves the normal battle controller context");
    fixture::guide_active=false;fixture::battle=false;b::owned_guide_context(false,false);
    fixture::blocked=false;fixture::single_key=-2;fixture::modifier=0;
    fixture::single_key=int(K::Count);fixture::information=false;fixture::key_help=false;fixture::interception=true;fixture::text_input=false;
    const int recovery=index("key.0.Toggle control interception.-1");
    expect(recovery>=0&&b::set(recovery,int(K::F16),0,conflict),"recovery toggle accepts a remapped effective key");
    fixture::single_key=int(K::F9);fixture::last_action.clear();input::update();expect(fixture::last_action.empty(),"old F9 stops toggling interception after reassignment");
    fixture::single_key=int(K::F16);fixture::last_action.clear();fixture::interception=false;input::update();expect(fixture::last_action=="Input.ToggleControlInterception","effective recovery key still works while ordinary shortcuts are disabled");
    fixture::text_input=true;fixture::last_action.clear();input::update();expect(fixture::last_action.empty(),"text entry owns its keys before remapped recovery");fixture::text_input=false;
    const int captured=b::add("key.field.capture.fixture","Capture fixture",false,1,int(K::F19));b::capture(captured);fixture::single_key=int(K::Count);input::update();fixture::single_key=int(K::F9);fixture::last_action.clear();input::update();expect(!b::capturing()&&b::entries()[captured].primary==int(K::F9)&&fixture::last_action.empty(),"old F9 is capturable without toggling interception");fixture::interception=true;fixture::single_key=int(K::Count);
    for(int slot=1;slot<=9;++slot) {
        const std::string action="ShopPartyReader.AnnounceSlot"+std::to_string(slot);
        const std::string label="Shop: party member "+std::to_string(slot)+", equip comparison";
        input::add_binding(K(int(K::Alpha0)+slot),M::None,input::Context::Shop,action.c_str(),label.c_str());
    }
    fixture::shop=fixture::shop_panel=fixture::information=true;
    fixture::guide_active=fixture::choice_repeat=true;
    for(int slot=1;slot<=9;++slot) {
        fixture::single_key=int(K::Alpha0)+slot;fixture::last_action.clear();input::update();
        expect(fixture::last_action=="ShopPartyReader.AnnounceSlot"+std::to_string(slot),"displayed shop comparison retains each number key with another context ready");
    }
    fixture::single_key=int(K::Alpha2);fixture::shop_panel=false;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"equipment review with no shop comparison does not claim native character switching");
    fixture::shop=false;fixture::information=false;fixture::last_action.clear();input::update();
    expect(fixture::last_action.empty(),"outside a shop the number key does not request a shop comparison");
    std::printf("Transition input: binding guards, controller retirement/held LT, both layouts and shop focus: %d failures\n", failures);
    return failures ? 1 : 0;
}
