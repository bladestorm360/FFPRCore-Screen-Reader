// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
#include "../src/games/ff5/mechanics_model.cpp"
#include "../src/games/ff5/timed_guide_phase.h"

namespace exdeath_routes {
using namespace field;
using namespace baked_nav;
int assertions = 0, failures = 0, legs = 0;

void check(bool condition, const char* message) {
    ++assertions;
    if (!condition) {
        ++failures;
        std::printf("FAIL %s\n", message);
    }
}

map_state::Flags flags(int map, int layout, int bridge) {
    map_state::Flags state;
    state.scenario.fill(0);
    state.treasure.fill(0);
    state.global.fill(0);
    state.area.fill(0);
    state.local.fill(0);
    state.current_map_id = map;
    state.current_area_id = 40;
    state.scenario[359] = 1; // The illusion has already been removed before these floors.
    state.area[0] = layout;
    state.area[1] = bridge;
    return state;
}

struct ParkedVehicle {
    int id;
    int map;
    Cell cell;
};

struct RouteObservations {
    std::span<const int> auto_groups;
    const Pending* pending = nullptr;
    std::optional<ParkedVehicle> additional_vehicle;
    std::optional<std::pair<int,Cell>> wandering_npc;
    std::optional<ParkedVehicle> second_vehicle;
    std::span<const std::pair<int,Cell>> wandering_npcs;
    BrowseRoute* browse = nullptr;
    std::optional<bool> hovercraft_carried;
    std::span<const std::pair<int,Cell>> npc_positions;
    std::span<const int> absent_npcs;
    std::function<bool()> cancelled;
};

Planned route(int map, Cell start, const map_state::Flags& state,
              MapGoal goal, TargetKind kind, bool spinning = false, int vehicle = 1,
              std::shared_ptr<const ActiveRoute> previous = {}, std::optional<Cell> observed_goal = {},
              std::optional<Cell> parked_goal = {}, std::optional<Cell> parked_on_world1 = {}, int parked_id = 4,
              std::span<const int> hidden_actor_ids = {}, const RouteObservations& observations = {}) {
    ++legs;
    RouteSnapshot snapshot(map_state::Resolver(state, fixture::records));
    snapshot.map_id = map;
    snapshot.submap = baked::submap_by_map_id(map);
    snapshot.layer = start.layer;
    snapshot.position = world_of_cell(*snapshot.submap, start);
    snapshot.vehicle = {true, vehicle, baked::transport(vehicle)->type, {}};
    snapshot.auto_groups.assign(observations.auto_groups.begin(), observations.auto_groups.end());
    if (observations.pending) snapshot.pending = *observations.pending;
    snapshot.cancelled = observations.cancelled;
    snapshot.hovercraft_carried = observations.hovercraft_carried;
    snapshot.vehicle_shortcuts = goal.storyline;
    snapshot.locale = L"en";
    snapshot.kind = kind;
    snapshot.goal = std::move(goal);
    if (parked_goal && snapshot.goal.transportation_id > 0) {
        const auto* model = baked::transport(snapshot.goal.transportation_id);
        snapshot.vehicles.push_back({nullptr, model->type, model->id, {}, world_of_cell(*snapshot.submap, *parked_goal)});
    }
    const auto park = [&](const ParkedVehicle& parked) {
        snapshot.vehicle_shortcuts = true;
        if (map == parked.map) {
            const auto* model = baked::transport(parked.id);
            snapshot.vehicles.push_back({nullptr, model->type, model->id, {}, world_of_cell(*snapshot.submap, parked.cell)});
        } else {
            snapshot.saved_vehicles.push_back({parked.id, parked.map,
                {static_cast<float>(parked.cell.x), static_cast<float>(parked.cell.y), 0}});
        }
    };
    if (parked_on_world1) park({parked_id, 1, *parked_on_world1});
    if (observations.additional_vehicle) park(*observations.additional_vehicle);
    if (observations.second_vehicle) park(*observations.second_vehicle);
    snapshot.previous_active = std::move(previous);
    for (const auto& original : baked::grids(*snapshot.submap).objects) {
        if (original.type == baked::ObjType::PointIn || original.type == baked::ObjType::GotoMap ||
            original.type == baked::ObjType::Warp) continue;
        bool active = snapshot.state.active(*snapshot.submap, original, true);
        if (map == 397 && spinning) {
            // The initializer does not run the center scene. Compare the
            // actual original scene's bounded Show and Hide effects instead.
            const int id = original.entity_id();
            if ((id >= 12 && id <= 23) || (id >= 26 && id <= 33) || (id >= 35 && id <= 40)) active = true;
            if (id == 25) active = false;
        }
        if (!active || (original.type == baked::ObjType::Entity &&
            std::find(hidden_actor_ids.begin(), hidden_actor_ids.end(), original.entity_id()) != hidden_actor_ids.end())) continue;
        const auto object = snapshot.state.effective(*snapshot.submap, original);
        NativeObstacle obstacle;
        obstacle.type = int(object.type);
        obstacle.id = object.entity_id();
        obstacle.raw_name = baked::object_identifier(original);
        obstacle.cell = {object.layer, object.tx, object.ty};
        if (observed_goal && snapshot.goal.map_id == map && obstacle.id == snapshot.goal.entity_id &&
            obstacle.raw_name == snapshot.goal.raw_name)
            obstacle.cell = *observed_goal;
        obstacle.npc = object.type == baked::ObjType::NPC || object.type == baked::ObjType::ShopNPC;
        if (obstacle.npc && std::find(observations.absent_npcs.begin(), observations.absent_npcs.end(), obstacle.id) !=
            observations.absent_npcs.end()) continue;
        if (obstacle.npc) for (const auto& [id, cell] : observations.npc_positions) {
            if (obstacle.id != id) continue;
            obstacle.cell = cell;
            obstacle.movement_known = true;
            break;
        }
        if (obstacle.npc && observations.wandering_npc && obstacle.id == observations.wandering_npc->first) {
            obstacle.cell = observations.wandering_npc->second;
            obstacle.movement_known = obstacle.wanders = true;
        }
        if (obstacle.npc) for (const auto& [id,cell] : observations.wandering_npcs) {
            if (obstacle.id != id) continue;
            obstacle.cell = cell;
            obstacle.movement_known = obstacle.wanders = true;
            break;
        }
        obstacle.chest = object.type == baked::ObjType::TreasureBox;
        obstacle.trigger = baked_route::step_event(object);
        obstacle.collider = object.type == baked::ObjType::CollisionEntity;
        obstacle.collision = object.a;
        obstacle.transportation_ids = snapshot.state.transportation_mask(*snapshot.submap, original);
        obstacle.transportation_restricted = obstacle.transportation_ids != ~uint64_t{0};
        obstacle.applies = (obstacle.transportation_ids & baked_route::transportation_bit(vehicle)) != 0;
        snapshot.obstacles.push_back(std::move(obstacle));
    }
    if (observations.browse) *observations.browse = plan_browse_snapshot(snapshot).route;
    return plan_snapshot(snapshot);
}

ff5::library::Plan advice(int map, Cell player, const map_state::Flags& state,
                         std::optional<bool> stop = {}, puzzle_policy::Policy policy = {true,true}, int chest = -1) {
    ff5::mechanics::Snapshot snapshot;
    snapshot.map = map;
    snapshot.player = player;
    snapshot.flags = state;
    snapshot.exdeath_stop_visible = stop;
    snapshot.exdeath_chest = chest;
    snapshot.locale = L"en";
    snapshot.policy = policy;
    return ff5::mechanics::plan(snapshot, fixture::guide_recipes);
}

void guided_leg(int map, Cell start, int layout, int bridge, int expected,
                const char* message, std::optional<bool> stop = {}) {
    const auto state = flags(map, layout, bridge);
    const auto plan = advice(map, start, state, stop);
    const auto selected = std::find_if(plan.targets.begin(), plan.targets.end(), [expected](const auto& target) {
        return target.goal.entity_id == expected;
    });
    const bool correct = !plan.unknown && selected != plan.targets.end() && plan.targets.size() <= 2;
    check(correct, message);
    if (!correct) return;
    const auto& target = *selected;
    const auto result = route(map, start, state, target.goal, target.kind, stop == true);
    check(result.path.success && !result.path.required_trap, "selected production target has a trap-free route");
    if (!result.path.success || result.path.required_trap)
        std::printf("  map %d at %d,%d,%d layout %d bridge %d: %ls / %ls\n", map, start.layer, start.x, start.y,
                    layout, bridge, result.path.error.c_str(), result.path.reason.c_str());
}

Planned reloaded_floor(const map_state::Flags& stale, int layout,
                       const std::vector<GuideTarget>& candidates, Cell from={2,6,9})
{
    using field::exdeath_floor::map;
    ++legs;
    RouteSnapshot snapshot(map_state::Resolver(stale,fixture::records));
    snapshot.map_id=map;
    snapshot.submap=baked::submap_by_map_id(map);
    snapshot.layer=2;
    snapshot.position=world_of_cell(*snapshot.submap,from);
    snapshot.vehicle={true,1,1,{}};
    snapshot.locale=L"en";
    snapshot.candidates=candidates;
    // A native reload still supplies visible blockers with no usable
    // interpreter receipt. Feed those to the actual candidate planner.
    map_state::Resolver visible(flags(map,layout,0),fixture::records);
    for (const auto& object : baked::grids(*snapshot.submap).objects) {
        if (!visible.active(*snapshot.submap,object)) continue;
        NativeObstacle actor;
        actor.type=int(object.type);
        actor.id=object.entity_id();
        actor.raw_name=baked::object_identifier(object);
        actor.cell={object.layer,object.tx,object.ty};
        actor.chest=object.type==baked::ObjType::TreasureBox;
        actor.trigger=baked_route::step_event(object);
        snapshot.obstacles.push_back(std::move(actor));
    }
    return plan_snapshot(snapshot);
}

int verify() {
    using namespace field::exdeath_floor;
    const Cell stops[] = {{2,5,9},{2,6,9},{2,7,9},{2,7,10},{2,7,11},{2,6,11},{2,5,11},{2,5,10}};
    guided_leg(397, {2,6,17}, 0, 0, 24, "south entry starts the moving floor at its actual center");
    const auto north_timing = advice(397,center,flags(397,0,0),true);
    check(north_timing.targets.empty() && north_timing.exdeath_timing == Passage::North,
          "a moving floor waits for a timed north dismount instead of routing off immediately");
    for(size_t i=0;i<std::size(stops);++i){
        MapGoal target;target.map_id=map;target.cell=stops[i];target.entity_id=26+int(i);
        target.raw_name=L"床を止める";target.avoid_other_events=true;
        const auto dismount=route(map,center,flags(map,0,0),target,TargetKind::Infer,true);
        const bool one_step=dismount.path.success&&dismount.path.step_count==1&&dismount.path.walk_phases.size()==1&&
            dismount.path.walk_phases.front().cells==std::vector{center,stops[i]};
        if(i%2)check(one_step,"each cardinal dismount has a direct route to the shared stop script");
        std::printf("Stop %d at %d,%d: production router %s a direct edge\n",target.entity_id,stops[i].x,stops[i].y,
            one_step?"proves":"does not prove");
    }
    const auto reload = advice(397, {2,6,10}, flags(397,0,0), false);
    check(reload.targets.size() == 1 && reload.targets.front().goal.cell == Cell{2,6,11},
          "reload at the center restarts the scene before requesting a hidden stop");
    const auto unknown_stop = advice(397,center,flags(397,0,0));
    check(!unknown_stop.exdeath_timing && unknown_stop.targets.size()==1 &&
        unknown_stop.targets.front().goal.cell==Cell{2,6,11},
        "missing stop visibility offers only a route the strict planner must prove");
    auto unowned = flags(397,0,0);
    unowned.current_map_id = 0;
    unowned.current_area_id = 0;
    const auto resume = advice(397,{2,6,9},unowned);
    check(!resume.unknown && resume.targets.size()==2 && resume.targets.front().goal.entity_id==4 &&
        resume.targets.back().goal.entity_id==24, "quicksave reload tries the actual exit before a retry");
    for (const int layout : {0,2,4,5,6,8}) {
        const auto leg = reloaded_floor(unowned,layout,resume.targets);
        check(leg.path.success && !leg.path.required_trap && !leg.path.event_on_route &&
            leg.goal.entity_id==(layout>=4 && layout<=6 ? 4 : 24),
            "the open layout supplies a playable North leg or a safe route back to the center");
    }
    const Cell east_edge{2,7,6};
    const auto former_reset=advice(397,east_edge,flags(397,8,0)).targets.front();
    const auto missing=reloaded_floor(unowned,5,{former_reset},east_edge);
    check(!missing.path.success&&missing.path.reason==L"Destination is no longer available",
        "a reset-only guide reproduces the logged failure from beside the open corridor");
    for (const Cell side : {Cell{2,5,6},east_edge}) {
        const auto edge_resume=advice(397,side,unowned);
        const auto leg=reloaded_floor(unowned,5,edge_resume.targets,side);
        check(leg.path.success&&leg.goal.entity_id==4&&leg.path.step_count==5&&
            !leg.path.required_trap&&!leg.path.event_on_route,
            "with the reset retired, the real five-step stair route works from either side");
    }
    const auto edge_resume=advice(397,east_edge,unowned);
    const auto closed=reloaded_floor(unowned,8,edge_resume.targets,east_edge);
    check(closed.path.success&&closed.goal.entity_id==25,
        "a closed real corridor still guides the native reset when the stair is blocked");
    check(advice(397,center,unowned,true).exdeath_timing==Passage::North,
        "a confirmed spinning floor can still give the tone after metadata is lost");
    guided_leg(397, {2,6,3}, 0, 0, 4, "north entry is already beyond the puzzle");
    guided_leg(397, {2,5,6}, 2, 0, 25, "north corridor's west edge uses its actual native reset trigger");
    guided_leg(397, {2,7,6}, 8, 0, 25, "north corridor's east edge uses its actual native reset trigger");
    guided_leg(397, {2,6,6}, 5, 0, 4, "the native north reset permits the next stair route");
    guided_leg(397, {2,6,6}, 2, 0, 4, "a save already on the reset tile can depart north");
    for (int layout = 1; layout <= 9; ++layout) {
        const int goal = layout >= 4 && layout <= 6 ? 4 : 24;
        for (const Cell stop : stops) guided_leg(397, stop, layout, 0, goal,
            "all nine native outcomes progress or return to the center without timing assumptions");
    }
    guided_leg(397, {2,9,6}, 2, 0, 24, "east optional chest branch can retry the floor");
    guided_leg(397, {2,3,6}, 8, 0, 24, "west optional chest branch can retry the floor");
    for (const int id : {9,10}) {
        const auto wanted = destination(id);
        const auto timing = advice(397,center,flags(397,0,0),true,{true,true},id);
        check(timing.targets.empty() && timing.exdeath_timing == wanted, "the selected chest owns its timing cue");
        const int layout = id == 9 ? 8 : 2;
        const auto state = flags(397,layout,0);
        const auto plan = advice(397,stops[1],state,{}, {true,true},id);
        check(!plan.targets.empty() && plan.targets.front().goal.entity_id == id,
            "the correct stopped layout gives the selected chest priority");
        if (!plan.targets.empty()) {
            const auto& goal = plan.targets.front().goal;
            for(const auto contact:stops){
                const auto chest = route(397,contact,state,goal,TargetKind::Interact);
                const bool arrival=chest.path.success && !chest.path.required_trap && !chest.path.event_on_route &&
                    !chest.path.walk_phases.empty() && chest.path.walk_phases.back().arrival_interaction &&
                    chest.path.walk_phases.back().arrival_interaction->entity_id == id;
                check(arrival,"any landing on the right alignment reaches the actual chest interaction stance");
                std::printf("Stop at %d,%d with layout %d: chest %d %s in %d steps\n",contact.x,contact.y,layout,id,
                    arrival?"reachable":"unreachable",chest.path.step_count);
            }
            const auto locked = route(397,{2,6,17},flags(397,0,0),goal,TargetKind::Interact);
            check(locked.path.success && !locked.path.event_on_route && !locked.path.walk_phases.empty() &&
                locked.path.walk_phases.back().cells.back() == center && locked.pending.goal.entity_id == id,
                "directions to the blocked chest approach the moving floor and keep the original chest");
        }
    }
    // Native links for frames 0–8 advance through layouts 1–9, then reverse.
    constexpr std::array layouts{1,2,3,4,5,6,7,8,9,8,7,6,5,4,3,2};
    for(int phase=0;phase<frame_count;++phase)
        check(layout_for_frame(phase)==layouts[phase],"the timing model matches every native stop-script branch");
    for (const auto passage : {Passage::North,Passage::West,Passage::East}) {
        const auto cue = cue_frame(passage);
        const int observed_lead=passage==Passage::East?2:3;
        check(!matches(passage,layouts[cue]) && matches(passage,layouts[cue+observed_lead]),
            "each cue accounts for the observed delay to its alignment");
        for(const double move:{.08,.16,.24}){
            const auto time=(alignment_frame(passage)+.5)*.125-move-.025;
            check(automatic_window(passage,{time,.125},move),"the safe input window accounts for native tile speed");
            if(passage!=Passage::North)check(!automatic_window(passage,{time-.05,.125},move)&&
                !automatic_window(passage,{time+.05,.125},move),"a chest input must leave room before and after native arrival");
        }
    }
    check(automatic_window(Passage::East,{.0625,.125},.10)&&automatic_window(Passage::West,{1.0625,.125},.10),
        "Autowalk can use both matching chest alignments within a full native rotation");
    check(automatic_window(Passage::North,{1.4375,.125},.10)&&layout_for_frame(16)==1,
        "the second north band is usable and the exact native loop edge falls through to an encounter");
    check(layouts[12+2]==3 && matches(Passage::East,layouts[cue_frame(Passage::East)+2]),
        "the integer fallback retains the earlier East lead");
    const double cue=1.579;
    const auto contact_layout=[](double time){return layout_for_frame(static_cast<int>(time/.125)%16);};
    using ff5::library::manual_east_cue_crossed;
    check(manual_east_cue_crossed(1.565,{cue,.125})&&
        !manual_east_cue_crossed(cue,{1.590,.125})&&
        !manual_east_cue_crossed(1.565,{1.625,.125}),
        "East speaks only on a fresh fractional crossing and skips a late frame");
    check(!matches(Passage::East,contact_layout(1.625+.406))&&
        matches(Passage::East,contact_layout(cue+.406)),
        "the recorded East cue-to-contact interval now falls inside the chest alignment");
    for (int map : {398,399,400}) {
        const auto* room = baked::submap_by_map_id(map);
        const auto& objects = baked::grids(*room).objects;
        const auto entry = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
            return object.type == baked::ObjType::PointIn && object.a == 1;
        });
        check(entry != objects.end(), "intermediate stair arrival has native PointIn 1");
        if (entry != objects.end())
            guided_leg(map, {entry->layer,entry->tx,entry->ty}, 5, 0, 14,
                "intermediate floors link the moving floor to the actual bridge trigger");
    }
    guided_leg(401, {1,14,9}, 5, 0, 14, "west entrance reaches the actual collapse trigger");
    guided_leg(401, {1,18,9}, 5, 1, 1, "collapse routes around unsafe tiles to restore the bridge");
    guided_leg(401, {1,22,13}, 5, 0, 13, "restored bridge reaches the final exit without re-triggering collapse");
    guided_leg(401, {1,21,10}, 5, 1, 1, "the logged Storyline approach reaches the actual restore tile without a fall");
    guided_leg(401, {1,18,14}, 5, 1, 13, "already across the collapsed bridge can leave directly");
    guided_leg(401, {1,26,6}, 5, 0, 10, "isolated east landing returns to the lower floor");
    guided_leg(401, {1,6,9}, 5, 0, 8, "first isolated west landing retains its actual lower stair");
    guided_leg(401, {1,8,11}, 5, 1, 9, "second isolated west landing retains its actual lower stair");
    guided_leg(401, {1,11,7}, 5, 0, 12, "isolated middle landing returns to the lower floor");
    for (Cell landing : {Cell{1,21,6},Cell{1,22,6},Cell{1,20,8},Cell{1,22,8},Cell{1,24,9},Cell{1,23,10}})
        guided_leg(400, landing, 5, 1, 1, "each exact lower-floor fall landing can recover to the restore contact");
    for (const auto& point : baked::grids(*baked::submap_by_map_id(400)).objects) {
        if (point.type != baked::ObjType::PointIn || point.a < 2 || point.a > 6) continue;
        const Cell at{point.layer,point.tx,point.ty};
        guided_leg(400, at, 5, 0, 14, "native return staircase can reach the bridge before collapse");
        guided_leg(400, at, 5, 1, 1, "native return staircase can reach the restore contact after collapse");
    }
    MapGoal ordinary;
    ordinary.map_id = 401;
    ordinary.cell = {1,14,9};
    const auto recovered = route(400, {1,11,8}, flags(400,5,0), ordinary, TargetKind::Spot);
    check(recovered.path.success && !recovered.path.required_trap,
          "ordinary routing also uses the restored same-floor passage");
    const auto& passage = recovered.pending.incoming_transition;
    check(passage && passage->destination == 400 && passage->arrival == Cell{1,15,4},
          "passage ends at the controlled player position, not the cinematic start");
    const auto last = advice(401, {1,22,13}, flags(401,5,0));
    check(last.finish_map == 402, "only the actual destination after the final stair completes the crossing");
    check(advice(397, {2,6,17}, flags(397,0,0), {}, {false,true}).targets.empty(),
          "Navigation toggle disables these routes independently");
    check(!advice(397, {2,6,17}, flags(397,0,0), {}, {true,false}).targets.empty(),
          "Other toggle preserves the navigation solution");
    auto wrong = flags(397,5,0);
    wrong.current_area_id = 39;
    const auto foreign = advice(397,{2,6,17},wrong);
    check(foreign.targets.size()==2 && foreign.targets.back().goal.entity_id==24,
        "a favorable layout value from another area still requires a live route proof");
    wrong.current_map_id = 401;
    check(advice(401,{1,14,9},wrong).unknown, "the bridge still requires its own area state");
    std::printf("Exdeath production: %d assertions, %d physical legs, %d failures\n", assertions, legs, failures);
    return failures || fixture::wrong_owner ? 3 : 0;
}
}

int main() {
    using namespace exdeath_routes;
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const auto read = [](const char* path) {
        std::ifstream stream(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    const auto bytes = read("data/ff5/maps.bin");
    if (!baked::load(bytes.data(), bytes.size()) ||
        !json::parse(read("data/ff5/mapstate.json"), fixture::records) ||
        !json::parse(read("data/ff5/puzzles.json"), fixture::guide_recipes)) return 2;
    fixture::game_id = game::Id::FF5;
    g_loaded = g_prepared = true;
    int result = 2;
    std::thread worker([&] { result = verify(); });
    worker.join();
    return result;
}
