// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"

namespace {
using namespace field;
using namespace field::storyline;
using exdeath_routes::check;

struct Arrival {
    int map;
    baked_route::Cell cell;
    int vehicle = 1;
};

struct Journey {
    int receipt;
    Arrival start;
    std::optional<Arrival> parked;
    std::array<int, 4> added_flags{};
    bool skipped_surgate = false;
};

using baked_nav::GuideTarget;
using baked_nav::Planned;

Planned follow_leg(const Journey& journey, Arrival origin, const Ff5Receipts& receipts,
                   std::vector<GuideTarget> targets)
{
    const auto* room = baked::submap_by_map_id(origin.map);
    auto flags = exdeath_routes::flags(origin.map, 0, 0);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    for (const int flag : journey.added_flags) {
        if (flag > 0 && static_cast<size_t>(flag) < flags.scenario.size()) flags.scenario[flag] = 1;
    }
    const auto* metadata = fixture::records.get(baked::str(room->name));
    const auto* area = metadata ? metadata->get(L"area_id") : nullptr;
    flags.current_area_id = room->world ? 1 : area ? static_cast<int>(area->n) : 0;

    baked_nav::RouteSnapshot snapshot(map_state::Resolver(flags, fixture::records));
    snapshot.map_id = origin.map;
    snapshot.submap = room;
    snapshot.layer = origin.cell.layer;
    snapshot.position = baked_nav::world_of_cell(*room, origin.cell);
    snapshot.vehicle = {true, origin.vehicle, baked::transport(origin.vehicle)->type, {}};
    snapshot.vehicle.map_id = origin.map;
    snapshot.vehicle_shortcuts = true;
    snapshot.locale = L"en";
    snapshot.candidates = std::move(targets);
    if (journey.parked) {
        const auto& parked = *journey.parked;
        if (origin.vehicle != parked.vehicle && origin.map == parked.map) {
            snapshot.vehicles.push_back({nullptr, baked::transport(parked.vehicle)->type, parked.vehicle, {},
                                        baked_nav::world_of_cell(*room, parked.cell)});
        }
        snapshot.saved_vehicles.push_back({parked.vehicle, parked.map,
                                           {static_cast<float>(parked.cell.x), static_cast<float>(parked.cell.y), 0}});
    }
    for (const auto& source : baked::grids(*room).objects) {
        if (source.type == baked::ObjType::PointIn || source.type == baked::ObjType::GotoMap ||
            source.type == baked::ObjType::Warp || !snapshot.state.active(*room, source, true)) continue;
        const auto actor = snapshot.state.effective(*room, source);
        baked_nav::NativeObstacle obstacle;
        obstacle.type = static_cast<int>(actor.type);
        obstacle.id = actor.entity_id();
        obstacle.raw_name = baked::object_identifier(source);
        obstacle.cell = {actor.layer, actor.tx, actor.ty};
        if (journey.receipt == 108 && origin.map == 347 && actor.entity_id() == 1 && actor.type == baked::ObjType::NPC) {
            // The deck initializer's native staging moves Xezat out of his
            // permanent off-map position before the controls return.
            obstacle.cell = {1,17,32};
        }
        obstacle.npc = actor.type == baked::ObjType::NPC || actor.type == baked::ObjType::ShopNPC;
        obstacle.chest = actor.type == baked::ObjType::TreasureBox;
        obstacle.trigger = baked_route::step_event(actor);
        obstacle.collider = actor.type == baked::ObjType::CollisionEntity;
        obstacle.collision = actor.a;
        obstacle.transportation_ids = snapshot.state.transportation_mask(*room, source);
        obstacle.transportation_restricted = obstacle.transportation_ids != ~uint64_t{0};
        obstacle.applies = (obstacle.transportation_ids & baked_route::transportation_bit(origin.vehicle)) != 0;
        snapshot.obstacles.push_back(std::move(obstacle));
    }
    ++exdeath_routes::legs;
    return baked_nav::plan_snapshot(snapshot);
}

bool walk_story(const Journey& journey)
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), journey.receipt, 1);
    if (journey.skipped_surgate) receipts[105] = 0;
    for (const int flag : journey.added_flags) {
        if (flag > 0 && static_cast<size_t>(flag) < receipts.size()) receipts[flag] = 1;
    }
    const auto stage = ff5_stage(receipts);
    if (!stage.objective || static_cast<int>(stage.objective->id) - static_cast<int>(ObjectiveId::Ff5Scenario) != journey.receipt)
        return false;
    Arrival origin = journey.start;
    std::set<std::tuple<int, int, int, int, int>> seen;
    for (int leg = 0; leg < 48; ++leg) {
        if (!seen.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle).second) return false;
        auto targets = contacts(*stage.objective, origin.map);
        if (targets.empty()) return false;
        std::printf("Trying receipt %d from map %d L%d,%d,%d, vehicle %d\n", journey.receipt,
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle);
        const auto result = follow_leg(journey, origin, receipts, std::move(targets));
        const auto& path = result.path;
        std::printf("%3d %d/L%d,%d,%d (vehicle %d) -> %d in %d steps | %ls %ls\n", journey.receipt,
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle,
                    path.next_map_id, path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || !path.reason.empty() || path.walk_phases.empty()) return false;
        if (!path.next_map_id) {
            const auto& last = path.walk_phases.back();
            if (result.goal.map_id != origin.map || last.cells.empty()) return false;
            const auto end = last.cells.back();
            const auto target = result.goal.cell;
            const int interaction = last.arrival_interaction ? last.arrival_interaction->entity_id : -1;
            std::printf("    arrival L%d,%d,%d, target %d/L%d,%d,%d entity %d, interaction %d\n", end.layer, end.x,
                        end.y, result.goal.map_id, target.layer, target.x, target.y, result.goal.entity_id, interaction);
            if (journey.receipt == 106 && origin.map == 12 && !last.manual_after) return false;
            if (journey.receipt == 104 && origin.vehicle == 4 &&
                (path.walk_phases.size() != 2 || last.movement_transportation_id != 0 ||
                 last.vehicle_before != route_progress::VehicleAction::ConfirmLand || last.cells.size() < 2)) return false;
            if (journey.receipt == 116 && end == origin.cell && path.step_count == 0) return false;
            if (journey.receipt == 118 && origin.map == 18 &&
                (!last.manual_after || last.action_after != L"surface here")) return false;
            return end == target || (interaction >= 0 && interaction == result.goal.entity_id);
        }
        const auto& next = result.pending.incoming_transition ? result.pending.incoming_transition : result.pending.incoming_trap;
        if (!next || next->destination != path.next_map_id || next->random_transfer) return false;
        const auto* floor = baked::submap_by_map_id(next->destination);
        if (!floor) return false;
        if (ff5_local_guide(stage.objective->id, next->destination)) {
            // The companion puzzle checks run the native continuation on
            // these floors. Assert that Storyline reaches its actual entry.
            return (journey.receipt == 117 && next->destination == 370 && next->arrival == baked_route::Cell{0,18,6}) ||
                   (journey.receipt == 124 && next->destination == 397 && next->arrival == baked_route::Cell{2,6,17});
        }
        origin = {next->destination, next->arrival, floor->world ? origin.vehicle : 1};
        if (floor->world) origin.cell.layer = 1;
    }
    return false;
}

void audit_following_bal(int receipt)
{
    // Start after the listed native event/continuation. The router supplies
    // each intermediate arrival, including the exact layer and local exits.
    const Journey chapter[] = {
        {103, {175, {1,18,5}}},                  // Krile's bedroom conversation
        {104, {12, {1,85,176}, 4}},               // wind drake departs Bal
        {104, {12, {1,112,101}, 4}},              // over Ghido's trigger, still airborne
        {104, {12, {1,109,101}}},                // on foot after the observed landing approach
        {105, {12, {1,112,101}, 4}, {}, {997}},  // Ghido's island sinks
        {105, {153, {1,24,39}}, {}, {997}},      // actual Surgate castle landing
        {106, {154, {1,14,12}}, Arrival{12, {1,77,112}, 4}, {997}}, // Surgate introduction, drake on the approach
        {107, {347, {1,17,28}}},                 // landing on the fleet
        {107, {347, {1,17,28}}, {}, {}, true},  // direct fleet landing, without visiting Surgate
        {108, {351, {1,10,9}}},                  // rest and alarm below deck
        {108, {347, {1,17,22}}},                 // deck arrival after leaving the stairs
        {109, {347, {1,17,29}}},                 // Xezat's attack scene
        {110, {347, {1,18,26}}},                 // approach to the fleet submarine
        {112, {599, {1,7,8}}},                   // submarine journey to the Barrier Tower
        {113, {353, {1,12,16}}},                 // Xezat leaves the party at the tower
        {114, {354, {1,15,9}}},                  // transfer of the Whisperweed
        {115, {362, {1,16,30}}},                 // return after defeating the tower guardian
        {116, {353, {1,10,15}}, {}, {394}},       // return from the generator, escape is active
        {117, {18, {1,169,165}, 8}},             // escape aboard the submarine
        {117, {618, {1,7,9}}},                    // cave mouth after the submarine passage
        {117, {373, {0,18,5}}, {}, {294}},        // after the stone and flooded passage guide
        {118, {375, {1,13,16}}, Arrival{12, {1,173,159}, 4}, {294,997,998}}, // Ghido gives the Guardian Branch
        {118, {374, {1,8,5}}, {}, {294,997,998}}, // return across the flooded passage
        {118, {618, {1,7,6}}, {}, {294,997,998}}, // return to the submarine
        {118, {18, {1,112,102}, 8}, {}, {294,997,998}}, // Ghido's scripted submarine exit
        {118, {12, kFf5MooreSurfacing, 8}, {}, {294,997,998}}, // same-position surface continuation
        {118, {377, {1,14,55}}, {}, {997,998}},  // landing at the forest entrance
        {119, {377, {1,13,49}}, {}, {338}},        // the Guardian Branch opens the forest
        {119, {377, {1,32,32}}, {}, {338,437}},    // the first tree opens
        {119, {379, {1,53,26}}, {}, {338,437,438}}, // the second tree opens
        {119, {380, {1,5,14}}, {}, {338,437,438}}, // the final forest passage
        {120, {381, {1,36,11}}, {}, {338}},        // fade into the burning forest
        {120, {381, {1,34,10}}, {}, {338,339}},    // the moogle reveals the refuge route
        {120, {382, {1,16,10}}, {}, {338,339}},   // talk to the moogle in the refuge
        {120, {382, {1,16,10}}, {}, {338,339,340}}, // the playable refuge exit
        {121, {383, {1,19,25}}, {}, {338}},        // Guardian Tree entrance
        {122, {384, {1,16,10}}, {}, {338}},        // Krile after Exdeath's attack
        {123, {12, {1,56,121}, 4}, {}, {997,998}}, // the drake departs the Guardian Tree
        {124, {393, {2,12,9}}, {}, {359}},        // Castle Exdeath's illusion is removed
        {124, {402, {1,5,4}}, {}, {359}},         // playable landing after the bridge
        {124, {403, {2,14,14}}, {}, {337,359}},   // the chest reveals Gilgamesh
        {125, {403, {2,7,10}}, {}, {359}},        // Gilgamesh's banishment
    };
    for (const auto& journey : chapter) {
        if (receipt && receipt != journey.receipt) continue;
        const bool complete = walk_story(journey);
        std::printf("FFV receipt %d %s\n", journey.receipt, complete ? "reaches contact" : "unresolved");
        check(complete, "the prior native landing links to the next Storyline contact");
    }
}
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 2) return 2;
    const int receipt = argc == 2 ? std::atoi(argv[1]) : 0;
    if (argc == 2 && (receipt < 103 || receipt > 125)) return 2;
    const auto read = [](const char* path) {
        std::ifstream stream(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    const auto maps = read("data/ff5/maps.bin");
    if (!baked::load(maps.data(), maps.size()) ||
        !json::parse(read("data/ff5/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(audit_following_bal, receipt);
    worker.join();
    std::printf("FFV after Bal: %d production route legs, %d unresolved contacts\n",
                exdeath_routes::legs, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
