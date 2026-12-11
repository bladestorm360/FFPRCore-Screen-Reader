// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"

namespace {
using namespace field;
using namespace baked_nav;
using Action = route_progress::VehicleAction;
constexpr Cell cave{1,166,106};
constexpr Cell bird_origin{1,173,232};
constexpr Cell parked_airship{1,175,232};

bool lands(const Planned& plan, const baked::Submap& world, int model, bool at_cave)
{
    const auto* row = baked::transport(model);
    const auto& grid = baked::grids(world);
    return row && std::any_of(plan.path.walk_phases.begin(),plan.path.walk_phases.end(),[&](const auto& phase) {
        if (phase.vehicle_before != Action::ConfirmLand || phase.transportation_id != model ||
            !phase.action_cell || phase.cells.empty() || phase.cells.front() != *phase.action_cell) return false;
        const auto landing = *phase.action_cell;
        return baked::group_lands(row->landing_group,baked::attribute(grid,landing.x,landing.y)) &&
            (!at_cave || (landing.x == 166 && (landing.y == 107 || landing.y == 108)));
    });
}

bool reaches_cave(const Planned& plan, const baked::Submap& world, int model)
{
    const auto& phases = plan.path.walk_phases;
    return plan.path.success && !plan.path.required_trap && !plan.path.event_on_route && !phases.empty() &&
        phases.back().movement_transportation_id == 0 && !phases.back().cells.empty() &&
        phases.back().cells.back() == cave && lands(plan,world,model,true);
}

int replay()
{
    const auto* world = baked::submap_by_map_id(19);
    const auto* cave_map = baked::submap_by_map_id(194);
    const auto* bird = baked::transport(5);
    if (!world || !cave_map || !baked::transport(7) || !baked::transport(19) || !bird) return 2;
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.treasure.fill(0);
    flags.global.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    for (const int id : {125,127,137,139,140,141,277,987,988,999}) flags.scenario[id] = 1;
    flags.current_map_id = 19;
    flags.current_area_id = 1;
    const auto& world_grid = baked::grids(*world);
    const auto door = std::find_if(world_grid.objects.begin(),world_grid.objects.end(),[](const auto& actor) {
        return actor.type == baked::ObjType::GotoMap && actor.entity_id() == 87 && actor.a == 194 &&
            actor.b == 2 && actor.contains(cave.x,cave.y);
    });
    if (door == world_grid.objects.end()) return 2;
    const auto route = [&](int model, Cell from, int parked, size_t village_layout = 2) {
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.submap = world;
        snapshot.map_id = 19;
        snapshot.layer = 1;
        snapshot.locale = L"en";
        snapshot.position = world_of_cell(*world,from);
        snapshot.vehicle = {true,model,baked::transport(model)->type,{}};
        snapshot.goal = {19,cave,false,{},0,door->entity_id(),baked::object_identifier(*door)};
        snapshot.kind = TargetKind::Transition;
        if (const auto* airship = baked::transport(parked))
            snapshot.vehicles.push_back({nullptr,airship->type,airship->id,{},world_of_cell(*world,parked_airship)});
        const auto& live_village = ff5_merged_world::village_layouts[village_layout];
        for (size_t i = 0; i < live_village.size(); ++i) {
            NativeObstacle entrance;
            entrance.id = ff5_merged_world::village_actors[i];
            entrance.cell = {-1,live_village[i],232 + int(i)};
            entrance.type = int(baked::ObjType::Event);
            entrance.raw_name = ff5_merged_world::village_identifier;
            entrance.trigger = entrance.transportation_restricted = true;
            entrance.transportation_ids = baked_route::transportation_bit(1);
            snapshot.obstacles.push_back(std::move(entrance));
        }
        auto result = plan_snapshot(snapshot);
        std::printf("Model %d from (%d,%d), parked %d: success %d, steps %d, phases %zu | %s %s\n",
                    model,from.x,from.y,parked,result.path.success,result.path.step_count,result.path.walk_phases.size(),
                    text::to_utf8(result.path.reason).c_str(),text::to_utf8(result.path.error).c_str());
        for (const auto& phase : result.path.walk_phases) if (!phase.cells.empty()) {
            const auto start = phase.cells.front(), end = phase.cells.back();
            std::printf("  action %d model %d movement %d (%d,%d) -> (%d,%d)\n",int(phase.vehicle_before),
                        phase.transportation_id,phase.movement_transportation_id,start.x,start.y,end.x,end.y);
        }
        return result;
    };
    int failures = 0;
    const auto check = [&](bool condition, const char* message) {
        if (!condition) { ++failures; std::printf("FAIL %s\n",message); }
    };
    check(reaches_cave(route(7,{1,111,102},0),*world,7),"Airship takes the legal landing and enters the cave on foot");
    for (const int airship : {7,19}) {
        flags.scenario[146] = airship == 19 ? 1 : 0;
        check(reaches_cave(route(airship,parked_airship,0),*world,airship),
              "Each merged-world airship connects from the Phantom Village approach");
        const auto changed = route(5,bird_origin,airship,airship == 7 ? 2 : 3);
        const auto& phases = changed.path.walk_phases;
        check(reaches_cave(changed,*world,airship) && lands(changed,*world,5,false) && phases.size() == 5 &&
              std::all_of(phases.begin(),phases.end(),[](const auto& phase) { return !phase.cells.empty(); }) &&
              phases[0].cells.back() != parked_airship && phases[0].cells.back() == phases[1].cells.front() &&
              phases[2].cells.back() == parked_airship && phases[3].cells.front() == parked_airship &&
              phases[3].vehicle_before == Action::ConfirmBoard && phases[3].transportation_id == airship &&
              phases[3].cells.back() == phases[4].cells.front(),
              "Black Chocobo dismounts safely, walks to the observed airship, boards, flies and lands before entry");
    }
    const auto unavailable = route(5,bird_origin,0);
    check(!unavailable.path.success && unavailable.path.reason == L"Requires Airship",
          "Without an observed airship the cave route gives the verified prerequisite");

    const Cell lower_cave{1,165,115};
    const std::wstring lower_name = L"17:洞窟への入り口";
    const auto* lower_exit = baked::world_exit_at(world_grid,119,lower_name,lower_cave.x,lower_cave.y,191);
    check(lower_exit,"the lower Pirates' Hideout entrance is a named Map Exit");
    for (const Cell origin : {Cell{1,164,115},Cell{1,166,115},Cell{1,168,118}}) {
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.submap = world;
        snapshot.map_id = 19;
        snapshot.layer = 1;
        snapshot.locale = L"en";
        snapshot.position = world_of_cell(*world,origin);
        snapshot.vehicle = {true,19,baked::transport(19)->type,{}};
        snapshot.goal = {19,lower_cave,false,{},0,119,lower_name};
        snapshot.kind = TargetKind::Transition;
        const auto plan = plan_snapshot(snapshot);
        const auto& phases = plan.path.walk_phases;
        const bool reached = plan.path.success && lands(plan,*world,19,false) && !phases.empty() &&
            phases.back().movement_transportation_id == 0 && !phases.back().cells.empty() &&
            phases.back().cells.back() == lower_cave;
        if (!reached) std::printf("Lower cave from %d,%d: %ls / %ls\n",origin.x,origin.y,plan.path.reason.c_str(),plan.path.description.c_str());
        check(reached,"Autowalk has a legal landing and foot step into the lower cave from the reported airship poses");
    }

    auto state = map_state::Resolver(flags,fixture::records);
    const auto* entry = point_in(*cave_map,door->b,state);
    if (!entry) return 2;
    const auto& cave_grid = baked::grids(*cave_map);
    const auto interior = std::find_if(cave_grid.objects.begin(),cave_grid.objects.end(),[](const auto& actor) {
        return actor.type == baked::ObjType::GotoMap && actor.a == 195 && actor.entity_id() == 5 && actor.b == 1;
    });
    if (interior == cave_grid.objects.end()) return 2;
    flags.current_map_id = 194;
    flags.current_area_id = 81;
    RouteSnapshot inside(map_state::Resolver(flags,fixture::records));
    inside.submap = cave_map;
    inside.map_id = 194;
    inside.layer = entry->layer;
    inside.locale = L"en";
    inside.position = world_of_cell(*cave_map,{entry->layer,entry->tx,entry->ty});
    inside.goal = {194,{interior->layer,interior->tx,interior->ty},false,{},0,interior->entity_id(),
                   baked::object_identifier(*interior)};
    inside.kind = TargetKind::Transition;
    const auto onward = plan_snapshot(inside);
    const auto* hideout = baked::submap_by_map_id(interior->a);
    const auto* arrival = hideout ? point_in(*hideout,interior->b,inside.state) : nullptr;
    check(onward.path.success && !onward.path.walk_phases.empty() &&
          !onward.path.walk_phases.back().cells.empty() &&
          onward.path.walk_phases.back().cells.back() == inside.goal.cell && arrival &&
          Cell{arrival->layer,arrival->tx,arrival->ty} == Cell{1,12,21},
          "The real cave arrival walks to the Pirates' Hideout entrance and its PointIn");
    std::printf("FFV Pirates' Hideout: %d failures, %d worker-native calls\n",failures,fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 1 : 0;
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read = [](const char* path) {
        std::ifstream f(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f),{});
    };
    const auto map = read("data/ff5/maps.bin");
    if (!field::baked::load(map.data(),map.size()) || !json::parse(read("data/ff5/mapstate.json"),fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    int result = 2;
    std::thread worker([&] { result = replay(); });
    worker.join();
    return result;
}
