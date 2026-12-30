// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main

namespace forest_routes {
using namespace field;
using namespace baked_nav;
using exdeath_routes::check;
using exdeath_routes::route;

struct Chest { int map, id; Cell cell; };
constexpr Chest prefire_chests[] = {
    {377,8,{1,13,31}}, {377,10,{1,36,30}},
    {379,1,{1,23,22}}, {379,3,{1,31,14}}, {379,5,{1,65,23}},
    {377,16,{1,36,53}}, {377,17,{1,55,54}}, {377,18,{1,52,9}}, {377,19,{1,44,30}},
};
constexpr Chest north_chest{381,20,{1,38,4}};

MapGoal chest_goal(Chest chest)
{
    const auto* actor = forest_chests::object_at(chest.map, chest.cell, chest.id, baked::ObjType::TreasureBox);
    check(actor != nullptr, "the selected chest is a real native actor");
    MapGoal goal{chest.map,chest.cell,true,{},0,chest.id};
    if (actor) goal.raw_name = baked::object_identifier(*actor);
    goal.object_type = int(baked::ObjType::TreasureBox);
    return goal;
}

struct Walk { int map; Cell at; map_state::Flags state; };
Walk forest_start(int map, Cell cell, int stage)
{
    auto state = exdeath_routes::flags(map,0,0);
    state.current_area_id = map == 383 ? 86 : 79;
    state.scenario[117] = 1;
    if (stage >= 1) state.scenario[118] = state.scenario[338] = 1;
    if (stage >= 2) state.scenario[437] = 1;
    if (stage >= 3) state.scenario[438] = 1;
    if (stage >= 4) state.scenario[119] = 1;
    if (stage >= 5) state.scenario[120] = state.scenario[339] = state.scenario[340] = 1;
    return {map,cell,state};
}

void replay_chest(Chest chest, Walk walk, std::span<const int> expected_maps, std::span<const int> expected_actions)
{
    const auto goal = chest_goal(chest);
    for (int leg = 0; leg < 10; ++leg) {
        walk.state.current_map_id = walk.map;
        const auto result = route(walk.map,walk.at,walk.state,goal,TargetKind::Interact);
        const auto& path = result.path;
        if (!path.success || path.walk_phases.empty()) {
            std::printf("Chest %d (%d,%d), leg %d from %d (%d,%d): %ls / %ls\n", chest.id, chest.cell.x,
                chest.cell.y, leg, walk.map, walk.at.x, walk.at.y, path.error.c_str(), path.reason.c_str());
            check(false, "a chest has a usable first leg at each native arrival");
            return;
        }
        check(!path.required_trap && (walk.state.scenario[119] == 1 || !path.event_on_route),
            "a pre-fire chest route requires no trap or incidental scene");
        for (const auto& phase : path.walk_phases)
            if ((walk.map == 377 || walk.map == 381) && walk.state.scenario[119] == 0)
                check(std::find(phase.cells.begin(),phase.cells.end(),Cell{1,37,13}) == phase.cells.end(),
                    "the pre-fire walk avoids stepping on the fire trigger");

        const auto& end = path.walk_phases.back();
        const auto& pending = result.pending;
        if (path.next_map_id || end.manual_after)
            check(pending.valid && pending.goal.entity_id == goal.entity_id && pending.goal.map_id == goal.map_id &&
                pending.goal.cell == goal.cell && pending.goal.raw_name == goal.raw_name,
                "the selected chest survives each door or prerequisite");
        if (path.next_map_id) {
            const auto& transfer = pending.incoming_transition;
            if (expected_maps.empty() || expected_maps.front() != path.next_map_id || !transfer || end.cells.empty() ||
                transfer->entry != end.cells.back() || transfer->destination != path.next_map_id) {
                std::printf("Chest %d (%d,%d) from %d: next %d expected %d, transfer %d, final cell (%d,%d)\n",
                    chest.id,chest.cell.x,chest.cell.y,walk.map,path.next_map_id,expected_maps.empty()?0:expected_maps.front(),
                    transfer?transfer->destination:0,end.cells.empty()?-1:end.cells.back().x,end.cells.empty()?-1:end.cells.back().y);
                check(false, "the route takes the required door and records the landed position");
                return;
            }
            expected_maps = expected_maps.subspan(1);
            const Cell expected_arrival = path.next_map_id == 379 ? Cell{1,18,42} :
                path.next_map_id == 381 ? Cell{1,43,57} : Cell{1,5,14};
            check(transfer->arrival == expected_arrival, "the confirmed passage lands at its native point");
            walk.map = transfer->destination;
            walk.at = transfer->arrival;
            continue;
        }
        if (end.manual_after) {
            const int action = end.field_action_script == L"sc_e_0118" ? 45 :
                end.arrival_interaction ? end.arrival_interaction->entity_id : -1;
            if (expected_actions.empty() || expected_actions.front() != action || end.cells.empty()) {
                check(false, "the route reaches the exact pending entrance or tree interaction");
                return;
            }
            expected_actions = expected_actions.subspan(1);
            walk.at = end.cells.back();
            if (action == 45) {
                check(walk.at == Cell{1,13,48}, "the entrance scene is reached by stepping on its tile");
                walk.state.scenario[118] = walk.state.scenario[338] = 1;
                walk.at = {1,13,49}; // Native scene restores the party one step south.
            } else {
                const bool first = action == 60;
                check(end.arrival_interaction->cell == (first ? Cell{1,33,31} : Cell{1,54,25}) &&
                    end.arrival_direction >= 0 && end.arrival_interaction->continue_route,
                    "the tree is faced from a legal stance using the native interaction");
                walk.state.scenario[first ? 437 : 438] = 1;
            }
            continue;
        }
        const bool faced = !end.cells.empty() && end.arrival_direction >= 0 && end.arrival_interaction &&
            end.arrival_interaction->entity_id == chest.id && end.arrival_interaction->cell == chest.cell &&
            std::abs(end.cells.back().x-chest.cell.x)+std::abs(end.cells.back().y-chest.cell.y) == 1;
        if (!faced || !expected_maps.empty() || !expected_actions.empty())
            std::printf("Chest %d (%d,%d) ended on %d (%d,%d), direction %d, actor %d, %zu doors and %zu actions left\n",
                chest.id,chest.cell.x,chest.cell.y,walk.map,end.cells.empty()?-1:end.cells.back().x,
                end.cells.empty()?-1:end.cells.back().y,end.arrival_direction,
                end.arrival_interaction?end.arrival_interaction->entity_id:-1,expected_maps.size(),expected_actions.size());
        check(faced && expected_maps.empty() && expected_actions.empty(), "each walk finishes facing the actual chest");
        return;
    }
    check(false, "the chest replay completes without repeating a route");
}

void verify_treasure()
{
    constexpr std::array first_maps{378,379}, second_maps{380,381};
    constexpr std::array all_maps{378,379,380,381};
    constexpr std::array first_actions{45,60};
    constexpr std::array all_actions{45,60,17};
    constexpr std::array second_action{17};
    for (auto chest : prefire_chests) {
        const auto entrance = forest_start(377,{1,13,49},0);
        if (chest.map == 379) {
            replay_chest(chest,entrance,first_maps,first_actions);
            replay_chest(chest,forest_start(379,{1,18,42},2),{},{});
        } else if (chest.id < 16) {
            constexpr std::array branch{45};
            replay_chest(chest,entrance,{},branch);
            replay_chest(chest,forest_start(377,{1,13,49},1),{},{});
        } else {
            replay_chest(chest,entrance,all_maps,all_actions);
            replay_chest(chest,forest_start(377,{1,35,30},2),all_maps,second_action);
            replay_chest(chest,forest_start(379,{1,53,26},3),second_maps,{});
            replay_chest(chest,forest_start(381,{1,43,57},3),{},{});
            chest.map = 381; // Both native records refer to the same pickup.
            replay_chest(chest,forest_start(379,{1,53,26},3),second_maps,{});
        }
    }
    for (const int duplicate : {377,381}) {
        auto chest = north_chest;
        chest.map = duplicate;
        for (const auto& walk : {forest_start(377,{1,13,49},0),forest_start(379,{1,53,26},3),forest_start(381,{1,43,57},3)}) {
            const auto before_fire = route(walk.map,walk.at,walk.state,chest_goal(chest),TargetKind::Interact);
            check(!before_fire.path.success && before_fire.path.reason == L"Story gated" && !before_fire.pending.valid,
                "the northern chest is consistently gated before the fire");
        }
    }
    replay_chest(north_chest,forest_start(381,{1,36,11},4),{},{});
    for (const Cell cell : {Cell{1,26,44},Cell{1,9,41},Cell{1,54,44}})
        replay_chest({383,0,cell},forest_start(383,{1,47,48},5),{},{});
}

void verify_chest_browsing()
{
    using namespace field::filter_worker;
    for (const int current : {377,379,381}) {
        FilterInput input;
        input.current_map = current;
        input.reachable_only = false;
        input.continued_goal = input.continued_chest = input.selected_has = true;
        input.selected_category = Category::Chests;
        input.selected_map = input.continued_map = 377;
        input.selected_entity_id = input.continued_entity_id = 17;
        for (const int map : {377,379,381}) {
            const auto* submap = baked::submap_by_map_id(map);
            for (const auto& actor : baked::grids(*submap).objects) {
                if (actor.type != baked::ObjType::TreasureBox) continue;
                FilterRow row;
                row.index = input.rows.size();
                row.kind = Kind::TreasureChest;
                row.category = Category::Chests;
                row.remote_map = map == current ? 0 : map;
                row.entity_id = actor.entity_id();
                row.cell_x = actor.tx;
                row.cell_y = actor.ty;
                row.raw_name = baked::object_identifier(actor);
                input.rows.push_back(std::move(row));
            }
        }
        check(input.rows.size() == 17, "the native forest inventory reproduces the logged duplicate rows");
        const auto filtered = build_categories(input);
        const auto& chests = filtered.views[static_cast<size_t>(Category::Chests)];
        check(chests.order.size() == 10, "the forest inventory lists each chest once before the fire");
        for (const auto i : chests.order) {
            const auto& row = input.rows[i];
            const int map = row.remote_map ? row.remote_map : current;
            const int canonical = field::forest_routes::chest_floor(map,row.entity_id);
            check(!canonical || canonical == map, "the retained chest belongs to the floor with the playable approach");
        }
        const auto selected = [&](int index) {
            return index >= 0 && input.rows[chests.order[index]].entity_id == 17 &&
                (current == 381 ? input.rows[chests.order[index]].remote_map == 0 :
                                  input.rows[chests.order[index]].remote_map == 381);
        };
        check(selected(chests.continued) && selected(chests.restored),
            "a saved or continued selection follows the deduplicated chest");
    }

    const auto walk = forest_start(381,{1,43,57},3);
    const auto browse = [&](Chest chest) {
        RouteSnapshot snapshot(map_state::Resolver(walk.state, fixture::records));
        snapshot.map_id = walk.map;
        snapshot.submap = baked::submap_by_map_id(walk.map);
        snapshot.position = world_of_cell(*snapshot.submap, walk.at);
        snapshot.locale = L"en";
        snapshot.kind = TargetKind::Interact;
        snapshot.goal = chest_goal(chest);
        return plan_browse_snapshot(snapshot).route;
    };
    const auto local = browse({381,17,{1,55,54}});
    check(local.direct && !local.via_map_id, "the playable local chest can announce its bearing");
    const auto old_row = browse({377,17,{1,55,54}});
    check(!old_row.direct && !old_row.via_map_id && old_row.reason.empty(),
        "an old remote row can use its floor label without turning the route into listing text");
    const auto remote = browse({379,5,{1,65,23}});
    check(!remote.direct && remote.via_map_id == 380, "the middle-floor chest names the passage to take first");
    const auto gated = browse(north_chest);
    check(!gated.direct && !gated.via_map_id && gated.reason == L"Story gated",
        "browsing keeps the true progression gate");
}

int verify() {
    auto state = exdeath_routes::flags(377,0,0);
    state.current_area_id = 79;
    state.scenario[117] = state.scenario[118] = 1;
    MapGoal fire;
    fire.map_id = 381;
    fire.cell = {1,36,11};
    const auto fire_scene = route(377,{1,36,11},state,fire,TargetKind::Spot);
    check(fire_scene.path.success && fire_scene.pending.incoming_transition &&
          fire_scene.pending.incoming_transition->destination == 381 &&
          fire_scene.pending.incoming_transition->arrival == Cell{1,36,11},
          "the fire scene resumes in the actual burning forest after the world cutscene");
    if (!fire_scene.path.success) std::printf("Fire route: %ls / %ls\n",fire_scene.path.error.c_str(),fire_scene.path.reason.c_str());

    state.current_map_id = 381;
    state.scenario[119] = 1;
    MapGoal refuge;
    refuge.map_id = 382;
    refuge.cell = {1,16,10};
    const auto before_help = route(381,{1,36,11},state,refuge,TargetKind::Spot);
    check(!before_help.path.success,"the forest's refuge is unavailable before the native rescue contact");
    state.scenario[339] = 1;
    const auto opened = route(381,{1,36,11},state,refuge,TargetKind::Spot);
    check(opened.path.success && !opened.path.required_trap && opened.pending.incoming_transition &&
          opened.pending.incoming_transition->destination == 382 &&
          opened.pending.incoming_transition->arrival == Cell{1,16,10},
          "the revealed refuge route resumes in the playable cave after the native scene");
    if (!opened.path.success) std::printf("Refuge route: %ls / %ls\n",opened.path.error.c_str(),opened.path.reason.c_str());

    state.current_map_id = 383;
    state.current_area_id = 86;
    state.scenario[120] = state.scenario[340] = 1;
    const auto return_cave = route(383,{1,47,48},state,refuge,TargetKind::Spot);
    check(return_cave.path.success && return_cave.pending.incoming_transition &&
          return_cave.pending.incoming_transition->arrival == Cell{1,16,10},
          "the post-rescue forest return uses the same playable cave landing");

    struct Tree { int map, destination, prerequisite, opened; Cell player, control; };
    const Tree trees[] = {{377,378,117,437,{1,33,32},{1,33,31}},
                          {379,380,438,438,{1,54,26},{1,54,25}}};
    for (const auto& tree : trees) {
        auto before = exdeath_routes::flags(tree.map,0,0);
        before.current_area_id = 79;
        MapGoal control;
        control.map_id = tree.map;
        control.cell = tree.control;
        check(route(tree.map,tree.player,before,control,TargetKind::Interact).path.success,
              "the unopened tree control is reachable as an ordinary interaction");
        MapGoal beyond;
        beyond.map_id = tree.destination;
        beyond.cell = {1,5,14};
        check(!route(tree.map,tree.player,before,beyond,TargetKind::Spot).path.success,
              "the tree does not grant the route beyond its native prerequisite");
        before.scenario[tree.prerequisite] = before.scenario[tree.opened] = 1;
        before.scenario[118] = 1;
        const auto through = route(tree.map,tree.player,before,beyond,TargetKind::Spot);
        check(through.path.success && through.path.next_map_id == tree.destination,
              "the native tree opening enables its original passage");
    }
    verify_treasure();
    verify_chest_browsing();
    std::printf("Forest of Moore: %d assertions, %d route legs, %d failures\n",exdeath_routes::assertions,
                exdeath_routes::legs,exdeath_routes::failures);
    return fixture::wrong_owner || exdeath_routes::failures ? 3 : 0;
}
}

int main() {
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read = [](const char* path) {
        std::ifstream stream(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream),{});
    };
    const auto bytes = read("data/ff5/maps.bin");
    if (!field::baked::load(bytes.data(),bytes.size()) || !json::parse(read("data/ff5/mapstate.json"),fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    field::baked_nav::g_loaded = field::baked_nav::g_prepared = true;
    int result = 2;
    std::thread worker([&] { result = forest_routes::verify(); });
    worker.join();
    return result;
}
