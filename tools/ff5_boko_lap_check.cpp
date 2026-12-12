// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/games/ff5/boko_lap.h"
#include "guide_walk_fixture.h"

namespace {
using namespace field;
using namespace baked_nav;
using namespace ff5::boko;
using exdeath_routes::check;

Planned lap_leg(const baked::Submap& map, const map_state::Flags& state, Cell origin, const GuideTarget& target)
{
    ++exdeath_routes::legs;
    RouteSnapshot snapshot(map_state::Resolver(state,fixture::records));
    snapshot.map_id = world;
    snapshot.submap = &map;
    snapshot.layer = origin.layer;
    snapshot.position = world_of_cell(map,origin);
    snapshot.vehicle = {true,mount,baked::transport(mount)->type,{}};
    snapshot.locale = L"en";
    snapshot.goal = target.goal;
    snapshot.kind = target.kind;
    // Observe just the real mounted markers instead of filling the loaded
    // world with every remotely possible actor from an opaque initializer.
    for (const auto& actor : baked::grids(map).objects) {
        if (!ff5_boko_lap::source(world,actor) || !snapshot.state.active(map,actor)) continue;
        const auto pose = snapshot.state.effective(map,actor);
        NativeObstacle observed;
        observed.cell = {-1,pose.tx,pose.ty};
        observed.id = actor.entity_id();
        observed.type = int(actor.type);
        observed.raw_name = baked::object_identifier(actor);
        observed.trigger = true;
        observed.transportation_restricted = true;
        observed.transportation_ids = snapshot.state.transportation_mask(map,actor);
        observed.applies = true;
        snapshot.obstacles.push_back(std::move(observed));
    }
    check(snapshot.obstacles.size()==1 && snapshot.obstacles.front().id==target.goal.entity_id,
          "only the outstanding checkpoint remains when three native receipts are recorded");
    return plan_snapshot(snapshot);
}

int verify()
{
    int walked = 0;
    const auto* map = baked::submap_by_map_id(world);
    if (!map) return 2;
    for (int layout : {0,1}) {
        auto state = exdeath_routes::flags(world,0,0);
        state.current_area_id = 1;
        // Recovering the airship plays the Void scene before the party can
        // visit the quest giver. The altered coast is already loaded.
        for (const int bit : {125,127,137,139,988,999,activation_flag(layout)}) state.scenario[bit] = 1;
        state.scenario[layout_flag] = layout;
        map_state::Resolver resolver(state,fixture::records);
        for (const auto& checkpoint : checkpoints) {
            const auto& actors = baked::grids(*map).objects;
            const auto source = std::find_if(actors.begin(),actors.end(),[&](const auto& actor) {
                return actor.type == baked::ObjType::Event && actor.entity_id() == checkpoint.entity;
            });
            check(source != actors.end(), "the checkpoint has an independently baked native contact");
            if (source == actors.end()) continue;
            const auto pose = resolver.effective(*map,*source);
            check(resolver.active(*map,*source) && Cell{pose.layer,pose.tx,pose.ty} == checkpoint.at &&
                  resolver.transportation_mask(*map,*source) == baked_route::transportation_bit(mount),
                  "the active world layout puts the actual Boko-only marker at the guide endpoint");
        }

        for (const auto& origin : checkpoints) {
            for (const auto& destination : checkpoints) {
                if (origin.entity == destination.entity) continue;
                Snapshot snapshot;
                snapshot.map = world;
                snapshot.player = origin.at;
                snapshot.locale = L"en";
                snapshot.receipts.fill(1);
                const auto index = &destination - checkpoints.data();
                snapshot.receipts[index] = 0;
                auto next = plan(snapshot);
                check(next.targets.size() == 1 && next.targets.front().goal.entity_id == destination.entity,
                      "the guide selects the remaining native checkpoint from a partial save");
                if (next.targets.size() != 1) continue;
                const auto& target = next.targets.front();
                auto progress = state;
                for (size_t i=0;i<snapshot.receipts.size();++i)
                    progress.scenario[activation_flag(layout)+1+i] = snapshot.receipts[i];
                const auto result = lap_leg(*map,progress,origin.at,target);
                const auto& p = result.path;
                auto at = origin.at;
                const bool complete = p.success && !p.next_map_id && !p.required_trap && !p.event_on_route &&
                      p.step_count > 0 && follow_guide_walk(p,at,walked) && at == destination.at &&
                      std::all_of(p.walk_phases.begin(),p.walk_phases.end(),[](const auto& phase) {
                          return phase.vehicle_before == route_progress::VehicleAction::None &&
                              (phase.movement_transportation_id < 0 || phase.movement_transportation_id == mount);
                      });
                check(complete,"production routing stays on Boko through the exact native checkpoint");
                if (!complete) {
                    std::printf("layout %d, from %d to %d: success %d event %d next %d steps %d / %s %s\n",
                                layout,origin.entity,destination.entity,p.success,p.event_on_route,p.next_map_id,p.step_count,
                                text::to_utf8(p.reason).c_str(),text::to_utf8(p.error).c_str());
                    for (const auto& phase : p.walk_phases)
                        if (!phase.cells.empty())
                            std::printf("  Phase end %d,%d/%d, native action %d, transport %d, movement %d, cells %zu\n",
                                        phase.cells.back().x,phase.cells.back().y,phase.cells.back().layer,
                                        int(phase.vehicle_before),phase.transportation_id,phase.movement_transportation_id,phase.cells.size());
                }
            }
        }
        Snapshot snapshot;
        snapshot.map = world;
        snapshot.locale = L"en";
        snapshot.receipts.fill(1);
        check(plan(snapshot).finished, "four native receipts complete the lap");
        snapshot.receipts[3].reset();
        check(!plan(snapshot).finished, "an unreadable receipt never completes the lap");
    }
    std::printf("FFV Boko lap: %d assertions, %d production route legs, %d walked tiles, %d failures\n",
                exdeath_routes::assertions,exdeath_routes::legs,walked,exdeath_routes::failures);
    return fixture::wrong_owner || exdeath_routes::failures ? 1 : 0;
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read = [](const char* path) {
        std::ifstream stream(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream),{});
    };
    const auto bytes = read("data/ff5/maps.bin");
    if (!baked::load(bytes.data(),bytes.size()) || !json::parse(read("data/ff5/mapstate.json"),fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    int result = 2;
    std::thread worker([&] { result = verify(); });
    worker.join();
    return result;
}
