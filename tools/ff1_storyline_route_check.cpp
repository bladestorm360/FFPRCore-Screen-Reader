// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"

namespace {
using namespace field;
using namespace field::storyline;
using baked_nav::Planned;
using baked_route::Cell;

struct Arrival {
    int map;
    Cell cell;
};

struct RouteArrival {
    Arrival party;
    std::optional<Cell> ship;
};

struct Chapter {
    ObjectiveId objective;
    Arrival origin;
    int completion;
};

map_state::Flags scene_state(const Ff1Receipts& receipts, const baked::Submap& room)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.treasure.fill(0);
    flags.global.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    flags.treasure[244] = receipts[5]; // Sarah's gift opens the castle departure scene.
    flags.treasure[501] = receipts[10];
    flags.treasure[246] = receipts[11];
    flags.treasure[247] = receipts[12];
    flags.treasure[248] = receipts[13];
    flags.treasure[505] = receipts[14];
    flags.treasure[508] = receipts[17];
    flags.treasure[253] = receipts[19];
    flags.current_map_id = room.first_map_id;
    const auto* map = fixture::records.get(baked::str(room.name));
    const auto* area = map ? map->get(L"area_id") : nullptr;
    flags.current_area_id = room.world ? 1 : area ? static_cast<int>(area->n) : 0;
    return flags;
}

bool reaches_contact(const Planned& leg, const Objective& objective, int map)
{
    const auto& phase = leg.path.walk_phases.back();
    if (map != objective.map || leg.goal.map_id != map || phase.cells.empty()) return false;
    if (objective.kind != TargetKind::Interact) return phase.cells.back() == leg.goal.cell;
    const auto& actor = phase.arrival_interaction;
    return actor && actor->entity_id == leg.goal.entity_id && actor->cell == leg.goal.cell &&
           actor->object_type == static_cast<int>(objective.object_type);
}

std::optional<RouteArrival> replay(const Ff1Receipts& receipts, Arrival origin, const Objective& objective,
                                   std::optional<Cell> ship = {}, bool must_board = false)
{
    bool boarded = false;
    std::set<std::tuple<int, int, int, int>> visited;
    for (int count = 0; count < 32; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y).second) return {};
        const auto* room = baked::submap_by_map_id(origin.map);
        if (!room) return {};
        auto state = scene_state(receipts, *room);
        state.current_map_id = origin.map;
        Planned leg;
        for (const auto& target : contacts(objective, origin.map)) {
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind,
                                        false, 1, {}, {}, {}, ship);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%ls from %d/L%d,%d,%d -> %d in %d steps | %ls %ls\n", objective.label.data(),
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || path.npc_approach || path.required_trap || path.walk_phases.empty()) return {};
        if (ship && origin.map == 1) for (const auto& phase : path.walk_phases) {
            if (phase.cells.empty() || phase.movement_transportation_id != 4) continue;
            const bool walks_on = phase.vehicle_before == route_progress::VehicleAction::WalkOn && phase.cells.size() > 1;
            const auto& aboard = phase.cells[walks_on ? 1 : 0];
            if (!boarded && aboard != *ship) return {};
            boarded = true;
            ship = phase.cells.back();
            std::printf("  ship crosses from %d,%d to %d,%d\n", aboard.x, aboard.y, ship->x, ship->y);
        }
        if (!path.next_map_id) {
            const auto& end = path.walk_phases.back().cells;
            if (!end.empty())
                std::printf("  endpoint L%d,%d,%d for map %d actor %d at L%d,%d,%d\n",
                            end.back().layer, end.back().x, end.back().y, leg.goal.map_id, leg.goal.entity_id,
                            leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y);
            if (!reaches_contact(leg, objective, origin.map) || (must_board && !boarded)) return {};
            return RouteArrival{{origin.map, end.back()}, ship};
        }
        const auto& transition = leg.pending.incoming_transition;
        if (!transition || transition->random_transfer || transition->destination != path.next_map_id) return {};
        const auto& cells = path.walk_phases.back().cells;
        if (cells.empty() || cells.back() != transition->entry) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transition->entity_id,
                    transition->arrival.layer, transition->arrival.x, transition->arrival.y);
        origin = {transition->destination, transition->arrival};
    }
    return {};
}

std::optional<Arrival> leave_pravoka(const Ff1Receipts& receipts, Arrival after_bikke)
{
    // The ship award rotates the player and leaves the interaction tile in
    // place. The Crown objective first selects the actual town exit.
    const auto stage = ff1_stage(receipts, after_bikke.map);
    if (!stage.objective || stage.objective->id != ObjectiveId::FindCrown) return {};
    const auto targets = contacts(*stage.objective, after_bikke.map);
    if (targets.size() != 1 || targets.front().goal.map_id != 13 ||
        targets.front().goal.entity_id != 5 || targets.front().kind != TargetKind::Transition) return {};
    const auto* town = baked::submap_by_map_id(after_bikke.map);
    const auto state = scene_state(receipts, *town);
    const auto& target = targets.front();
    const auto leg = exdeath_routes::route(after_bikke.map, after_bikke.cell, state, target.goal, target.kind);
    if (!leg.path.success || leg.path.walk_phases.empty() || leg.path.walk_phases.back().cells.empty()) return {};
    const auto end = leg.path.walk_phases.back().cells.back();
    const auto& objects = baked::grids(*town).objects;
    const auto exit = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
        return object.type == baked::ObjType::GotoMap && object.entity_id() == target.goal.entity_id &&
               object.layer == end.layer && object.contains(end.x, end.y);
    });
    if (exit == objects.end() || exit->a != 1 || exit->b != 5) return {};
    const auto* world = baked::submap_by_map_id(exit->a);
    map_state::Resolver world_state(scene_state(receipts, *world), fixture::records);
    const auto* landing = baked_nav::point_in(*world, exit->b, world_state);
    if (!landing) return {};
    std::printf("Leave Pravoka after Bikke in %d steps: exit 5 -> Overworld %d,%d\n",
                leg.path.step_count, landing->tx, landing->ty);
    return Arrival{world->first_map_id, {1,landing->tx,landing->ty}};
}

void audit_to_canoe(Ff1Receipts receipts, RouteArrival after_crown)
{
    // The chest victory continuation opens the chest and grants the Crown
    // while the party stays on the verified interaction side.
    receipts[10] = 1;
    RouteArrival current = after_crown;
    const std::array steps{
        std::pair{ObjectiveId::BringCrown, 11}, std::pair{ObjectiveId::MeetMatoya, 8},
        std::pair{ObjectiveId::ReturnEye, 12}, std::pair{ObjectiveId::WakePrince, 13},
        std::pair{ObjectiveId::GetPowder, 14}, std::pair{ObjectiveId::OpenCanal, 15},
        std::pair{ObjectiveId::Vampire, 16}, std::pair{ObjectiveId::StarRuby, 17},
        std::pair{ObjectiveId::GiveRuby, 18}, std::pair{ObjectiveId::EarthRod, 19},
        std::pair{ObjectiveId::EarthSlab, 20}, std::pair{ObjectiveId::Lich, 21},
        std::pair{ObjectiveId::Canoe, 22},
    };
    for (const auto& [expected, completion] : steps) {
        const auto stage = ff1_stage(receipts, current.party.map);
        const bool matches = stage.objective && stage.objective->id == expected;
        exdeath_routes::check(matches, "the preceding native receipt selects the next objective through the canoe award");
        if (!matches) return;
        if (stage.advice)
            exdeath_routes::check(replay(receipts, current.party, *stage.advice, current.ship).has_value(),
                                  "the optional clue is reachable from the preceding quest's end");
        const auto arrival = replay(receipts, current.party, *stage.objective, current.ship);
        exdeath_routes::check(arrival.has_value(), "the quest reaches the native contact through the intervening maps");
        if (!arrival) return;
        current = *arrival;
        receipts[completion] = 1;
        if (completion == 11) current.party = {33, {0,25,15}}; // Astos victory sets the party here.
        if (completion == 15) current.party = {21, {2,25,53}}; // The canal scene returns the party to the cave.
        if (completion == 18) ++current.party.cell.x; // The successful handover backs the party one tile east.
        if (completion == 21) current.party = {80, {0,13,29}}; // The restored crystal scene walks one tile north.
    }
}

void audit_opening()
{
    // Final player placements after the opening, audience, rescue return,
    // Lute gift, bridge construction and prologue scenes respectively.
    const std::array chapters{
        Chapter{ObjectiveId::Audience, {1, {1,145,155}}, 1},
        Chapter{ObjectiveId::Garland, {3, {0,20,9}}, 2},
        Chapter{ObjectiveId::Lute, {3, {0,20,9}}, 5},
        Chapter{ObjectiveId::LeaveCastle, {3, {0,19,9}}, 6},
        Chapter{ObjectiveId::CrossBridge, {2, {2,26,43}}, 7},
        Chapter{ObjectiveId::GetShip, {1, {1,145,145}}, 9},
    };
    Ff1Receipts receipts;
    receipts.fill(0);
    receipts[0] = 1;
    std::optional<Arrival> after_bikke;
    for (const auto& chapter : chapters) {
        const auto stage = ff1_stage(receipts, chapter.origin.map);
        const bool matches = stage.objective && stage.objective->id == chapter.objective;
        exdeath_routes::check(matches, "the prior native scene selects the expected FF1 objective");
        if (!matches) return;
        if (stage.advice)
            exdeath_routes::check(replay(receipts, chapter.origin, *stage.advice).has_value(),
                                  "the optional Cornelia clue is reachable before the objective");
        const auto endpoint = replay(receipts, chapter.origin, *stage.objective);
        exdeath_routes::check(endpoint.has_value(), "the FF1 chapter reaches its native interaction or walk trigger");
        if (chapter.objective == ObjectiveId::GetShip && endpoint) after_bikke = endpoint->party;
        receipts[chapter.completion] = 1;
        if (chapter.completion == 2) receipts[3] = 1; // Garland's return completes in the throne room.
        if (chapter.completion == 6) receipts[4] = 1; // The bridge is present on the following route.
    }
    if (after_bikke) {
        const auto world = leave_pravoka(receipts, *after_bikke);
        exdeath_routes::check(world && world->map == 1 && world->cell == Cell{1,203,143},
                              "the ship award links to the real Overworld departure from Pravoka");
        if (world) {
            const auto stage = ff1_stage(receipts, world->map);
            // The native ship-award call places model 4 at (203,146).
            const Cell ship{1,203,146};
            const bool crown_selected = stage.objective && stage.objective->id == ObjectiveId::FindCrown;
            const auto crown = crown_selected ? replay(receipts, *world, *stage.objective, ship, true) : std::nullopt;
            exdeath_routes::check(crown.has_value(),
                                  "the party boards Bikke's ship and reaches the Crown chest in Marsh Cave");
            if (crown) audit_to_canoe(receipts, *crown);
        }
    }
}

std::string contents(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
}

int main()
{
    const auto bytes = contents("data/ff1/maps.bin");
    if (!baked::load(bytes.data(), bytes.size()) ||
        !json::parse(contents("data/ff1/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF1;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(audit_opening);
    worker.join();
    const int failures = exdeath_routes::failures;
    std::printf("FFI opening through the canoe award: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
