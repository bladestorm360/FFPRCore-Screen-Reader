// check-sources: field/map_state_program.cpp field/baked_map.cpp field/baked_router.cpp json.cpp text.cpp ../games/ff5/library_model.cpp ../games/ff5/catapult_model.cpp ../games/ff5/stone_model.cpp ../games/ff5/book_model.cpp ../games/ff5/pyramid_model.cpp ../games/ff5/jachol_model.cpp ../games/ff5/mechanics_model.cpp
#define FFPR_LIBRARY_OWNER_MAIN retained_exdeath_library_owner_main
#include "ff5_library_owner_check.cpp"

namespace exdeath_owner {
void scene(int map, field::baked_route::Cell position, int layout, int bridge, bool spinning = false) {
    owner::flags({});
    fixture::storage.map_id = map;
    fixture::user.area_id = 40;
    fixture::area.values.fill(0);
    fixture::area.values[0] = layout;
    fixture::area.values[1] = bridge;
    owner::native_scene(map);
    owner::position = position;
    if (spinning) for (auto& actor : owner::actors) {
        if (actor.property->id >= 26 && actor.property->id <= 33) actor.own_hidden = false;
    }
    fixture::animation_playing = spinning;
    if (spinning) {
        fixture::animation_tiles.values[0]=&fixture::animation_tile;
        owner::names.push_back(L"sc_e_0266:床が動くアニメ");
        owner::properties.push_back({11,&owner::names.back()});
        owner::actors.push_back({&owner::properties.back(),false,&fixture::animation_tiles});
        fixture::controls.push_back(&owner::actors.back());
    }
}

void step() {
    actions::run("GameModule.PuzzleGuide");
    owner::drain();
}

bool target(int map, int entity) {
    return owner::targets.size() == 1 && owner::targets.front().goal.map_id == map &&
           owner::targets.front().goal.entity_id == entity;
}
}

int main() {
    if (retained_exdeath_library_owner_main()) return 1;
    using namespace owner;
    using namespace exdeath_owner;
    const auto bytes = fixture::read("data/ff5/maps.bin");
    if (!field::baked::load(bytes.data(), bytes.size())) return 2;
    ff5::library::stop(false);
    scene(397, {2,6,17}, 0, 0);
    const auto initial_reads = fixture::native_control_reads;
    step();
    check(target(397,24) && fixture::native_control_reads == initial_reads,
          "south entry requests the actual start with no extra actor observation");
    respond();

    ready = false;
    for (int i = 0; i < 20; ++i) actions::run("GameModule.FieldStateChanged");
    for (int i = 0; i < 80; ++i) pulse();
    check(tasks.size() == 1 && fixture::native_control_reads == initial_reads,
          "scene events coalesce without reading the actor while native control is blocked");
    scene(397, {2,6,10}, 0, 0, true);
    ready = true;
    pulse();
    drain();
    check(spoken.back() == L"North. On cue, move one step Up." && fixture::native_control_reads == initial_reads + 2,
          "the moving floor uses one stop-contact observation and one animation lookup");
    const auto tones = timing_tones;
    const auto initial_speech = spoken.size();
    fixture::animation_frame = 1;
    pulse();
    check(timing_tones == tones && spoken.size() == initial_speech,
          "the first cycle gives the instruction time to speak");
    phase_test_time += 2.4;
    fixture::animation_frame = 0;
    pulse();
    fixture::animation_frame = 1;
    pulse();
    pulse();
    check(timing_tones == tones + 1 && spoken.size() == initial_speech + 1 && spoken.back() == L"Up",
          "north speaks and sounds once at the matching native frame");

    timing_audio = false;
    selected_entity = {};
    selected_entity.valid = true;
    selected_entity.category = 1;
    selected_entity.entity_id = 9;
    step();
    const auto west_speech = spoken.size();
    phase_test_time += 2.4;
    fixture::animation_frame = 2;
    pulse();
    check(spoken.back() == L"West. On cue, move one step Up." && spoken.size() == west_speech,
          "the west chest uses the verified north contact with its own timing");
    fixture::animation_frame = 4;
    pulse();
    check(timing_tones == tones + 1 && spoken.size() == west_speech + 1 && spoken.back() == L"Up",
          "switching off the tone still gives the spoken west cue");
    timing_audio = true;
    selected_entity.entity_id = 10;
    fixture::animation_tile.elapsed=600.f;
    step();
    const auto east_speech = spoken.size();
    phase_test_time += 2.4;
    pulse();
    check(spoken.back() == L"East. On cue, move one step Up." && spoken.size() == east_speech,
          "the east chest waits through the west frame");
    fixture::animation_frame = 12;
    pulse();
    check(spoken.size()==east_speech,"the start of east cue frame 12 is too early");
    fixture::animation_tile.elapsed=631.f;
    pulse();
    pulse();
    check(timing_tones == tones + 2 && spoken.size() == east_speech + 1 && spoken.back() == L"Up",
          "the east chest speaks and sounds once at the fractional cue before frame 13");
    blocked_stop=field::baked_route::Cell{2,6,9};
    step();
    check(spoken.back()==L"East. On cue, move one step Right.","an obstructed contact changes the step, not the timing window");
    blocked_stop.reset();
    selected_entity = {};
    const auto reads_after_start = fixture::native_control_reads;
    const auto phase_reads = fixture::animation_frame_reads;
    for (int i = 0; i < 200; ++i) actions::run("GameModule.PuzzleGuideMove");
    check(fixture::native_control_reads == reads_after_start && fixture::animation_frame_reads == phase_reads,
          "movement never polls the stop contact or advances the solution");

    ready = false;
    battle = true;
    event(events::Kind::BattleEntering);
    scene(397, {2,6,9}, 1, 0);
    actions::run("GameModule.FieldStateChanged");
    const auto during_battle = routes;
    for (int i = 0; i < 80; ++i) pulse();
    check(routes == during_battle && fixture::animation_frame_reads == phase_reads,
          "a stop receipt and its tone cannot publish during the encounter");
    battle = false;
    ready = true;
    event(events::Kind::BattleEnd);
    pulse();
    drain();
    check(target(397,24) && fixture::native_control_reads == reads_after_start,
          "unfavorable native outcome returns to the center after battle");
    respond();

    scene(397, {2,6,10}, 0, 0);
    const auto before_reload = routes;
    step();
    check(routes == before_reload+1 && target(397,-1) && targets.front().goal.cell==field::baked_route::Cell{2,6,11},
          "hidden stop on reload walks one tile south before the north rearm step");
    respond();
    scene(397, {2,6,9}, 5, 0);
    step();
    check(target(397,4), "a favorable stop uses the north stair without another timing request");
    respond();

    scene(397, {2,6,9}, 5, 0);
    fixture::storage.map_id = 0;
    fixture::user.area_id = 0;
    step();
    check(targets.size()==2 && targets.front().goal.entity_id==4 && targets.back().goal.entity_id==24,
          "the ready 7F guide requests both safe candidates with no saved owner metadata");
    respond();

    auto_walk=true;
    using field::exdeath_floor::Passage;
    using field::exdeath_floor::center;
    for(const auto passage:{Passage::North,Passage::West,Passage::East}){
        const int contact_index=passage==Passage::East?1:0;
        const auto contact=field::exdeath_floor::cardinal_stops[contact_index];
        const int chest=passage==Passage::West?9:passage==Passage::East?10:-1;
        const int layout=passage==Passage::West?8:passage==Passage::East?2:5;
        const int goal=chest<0?4:chest;
        selected_entity={};selected_entity.valid=true;selected_entity.category=1;selected_entity.entity_id=chest;
        if(passage==Passage::East){
            scene(397,{2,6,17},0,0);
            step();
            check(target(397,24),"east chest Autowalk first requests the center platform");
            if(!publish)return 7;
            field::PathInfo approach;
            approach.success=true;approach.step_count=7;approach.guidance_index=0;
            approach.walk_phases.emplace_back();approach.walk_phases.front().cells={{2,6,17},center};
            std::exchange(publish,{})(std::move(approach));
            check(walk_active&&walking_goal&&walking_goal->entity_id==24,"Autowalk starts the platform approach");
            ready=false;actions::run("GameModule.FieldStateChanged");
            const auto before_center=routes;
            pulse();drain();
            check(routes==before_center,"Autowalk waits through the native platform start scene");
            scene(397,center,0,0,true);
            selected_entity={}; // scanner refresh may temporarily hide the retained chest
            ready=true;walk_active=false;pulse();drain();
        } else {
            scene(397,center,0,0,true);
            step();
        }
        check(targets.size()==4&&targets.front().goal.entity_id==27&&targets[contact_index].goal.cell==contact.cell,
              "each alignment offers the same four cardinal contacts and prefers North");
        field::PathInfo step_path;
        step_path.success=true;step_path.step_count=1;step_path.guidance_index=contact_index;step_path.walk_phases.emplace_back();
        step_path.walk_phases.front().cells={center,contact.cell};
        auto deliver=std::exchange(publish,{});
        if(!deliver)return 4;
        deliver(std::move(step_path));
        if(!timed_window||!timed_sent)return 5;
        fixture::animation_tile.elapsed=50.f;
        check(timed_window(.08)==false,"the actual animation clock blocks an early input");
        fixture::animation_tile.elapsed=float(((field::exdeath_floor::alignment_frame(passage)+.5)*.125-.105)*400);
        check(timed_window(.08)==true,"the actual animation clock opens the safe input window");
        timed_sent();
        scene(397,contact.cell,layout,0);
        fixture::local.values[0]=field::exdeath_floor::alignment_frame(passage);
        if(passage==Passage::East)fixture::storage.map_id=0;
        actions::run("GameModule.FieldStateChanged");pulse();drain();
        check(!targets.empty()&&targets.front().goal.map_id==397&&targets.front().goal.entity_id==goal,
              "the onward chest or stair is tried first, even with missing saved map metadata");
        if(!publish)return 6;
        field::PathInfo onward;
        onward.success=true;onward.step_count=2;onward.guidance_index=0;
        onward.walk_phases.emplace_back();onward.walk_phases.front().cells={contact.cell};
        std::exchange(publish,{})(std::move(onward));
        check(walking_goal&&walking_goal->entity_id==goal,"Autowalk continues past the moving tile to the actual destination");
        walk_active=false;
    }
    ff5::library::stop(false);
    auto_walk=true;automatic_readout=false;selected_entity={};
    scene(401,{1,21,10},5,1);
    step(); // Storyline on 10F delegates to this same registered guide action.
    check(target(401,1),"the reported Storyline approach selects the visible bridge restore tile");
    field::PathInfo bridge_leg;
    bridge_leg.success=true;bridge_leg.step_count=4;bridge_leg.guidance_index=0;
    bridge_leg.walk_phases.resize(1);
    bridge_leg.walk_phases.front().cells={{1,21,10},{1,22,10},{1,22,11},{1,22,12},{1,22,13}};
    auto restore_route=std::exchange(publish,{});
    if(restore_route)restore_route(bridge_leg);
    check(walk_active&&walking_goal&&walking_goal->entity_id==1&&walking_goal->cell==field::baked_route::Cell{1,22,13},
          "the delegated Storyline request starts Autowalk to the restore tile");
    ready=false;actions::run("GameModule.FieldStateChanged");
    const auto bridge_requests=routes;pulse();drain();
    check(routes==bridge_requests,"the bridge handoff waits through the native scene");
    scene(401,{1,22,13},5,0);
    walk_active=false;ready=true;pulse();drain();
    check(routes==bridge_requests+1&&target(401,13),"the native restored layout selects the actual onward stairs");
    auto stairs_route=std::exchange(publish,{});
    bridge_leg.step_count=12;
    bridge_leg.walk_phases.front().cells={{1,22,13},{1,22,12}};
    if(stairs_route)stairs_route(bridge_leg);
    check(walk_active&&walking_goal&&walking_goal->entity_id==13,
          "the restored bridge continues Autowalk without a fresh request or automatic readout");
    ff5::library::stop(false);
    auto_walk=false;automatic_readout=true;

    scene(401, {1,14,9}, 5, 0);
    step();
    check(target(401,14), "west arrival selects the actual collapse trigger");
    respond();
    scene(401, {1,18,9}, 5, 1);
    step();
    check(target(401,1), "collapsed bridge selects the recovery control");
    respond();
    scene(401, {1,22,13}, 5, 0);
    step();
    check(target(401,13), "restored bridge resumes from the actual control position");
    respond();

    ready = false;
    event(events::Kind::MapChanging);
    scene(402, {1,6,6}, 5, 0);
    event(events::Kind::MapChanged);
    for (int i = 0; i < 60; ++i) pulse();
    check(queries::is("GameModule.PuzzleGuideActive"), "final stair remains pending during loading");
    ready = true;
    pulse();
    drain();
    check(!queries::is("GameModule.PuzzleGuideActive") && spoken.back() == L"Puzzle guide finished",
          "the ready native floor transition finishes the guide");
    check(fixture::wrong_owner == 0, "native reads and speech preserve their actual owner");
    std::printf("Exdeath native owner: %d cases, %d failures\n", cases, fixture::failures);
    return fixture::failures ? 3 : 0;
}
