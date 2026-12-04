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
    std::optional<Cell> airship;
};

struct Chapter {
    ObjectiveId objective;
    Arrival origin;
    int completion;
};

struct ScriptedArrival {
    int actor;
    int point;
    Arrival landing;
    Cell ready;
    bool interact = true;
};

std::optional<ScriptedArrival> scripted_arrival(ObjectiveId objective, int map)
{
    if (objective == ObjectiveId::BoardSubmarine && map == 52)
        return ScriptedArrival{64, 101, {98,{2,30,59}}, {2,30,59}};
    if (objective == ObjectiveId::EnterPast && map == 72)
        return ScriptedArrival{39, 1, {113,{0,38,28}}, {0,38,27}};
    if (objective == ObjectiveId::ReturnToPast && map == 72)
        return ScriptedArrival{64, 1, {113,{0,38,28}}, {0,38,28}, false};
    return {};
}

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
    flags.treasure[254] = receipts[24];
    flags.treasure[513] = receipts[26]; // Warp Cube award.
    flags.treasure[507] = receipts[31];
    flags.treasure[511] = receipts[33]; // Chime award.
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
                                   std::optional<Cell> ship = {}, bool must_board = false,
                                   std::optional<Cell> airship = {})
{
    bool boarded = false;
    const bool levistone = objective.id == ObjectiveId::Levistone;
    const bool ice_departure = (objective.id == ObjectiveId::Airship || objective.id == ObjectiveId::AirshipAdvice) &&
                               origin.map >= 88 && origin.map <= 92;
    const bool ice_trip = levistone || ice_departure;
    const bool island_departure = ice_departure && origin.map == 91 && origin.cell == Cell{0,19,16};
    const bool north_departure = ice_departure && origin.map == 88 && origin.cell == Cell{2,12,7};
    int cleared_encounter_map = 0;
    int drops = 0;
    baked_nav::Pending pending;
    const std::array canoe{baked::transport(2)->group};
    const std::span<const int> automatic = receipts[22] == 1 ? std::span<const int>{canoe} : std::span<const int>{};
    std::set<std::tuple<int, int, int, int, bool>> visited;
    for (int count = 0; count < 32; ++count) {
        const bool callback_seen = origin.map == cleared_encounter_map;
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, callback_seen).second) return {};
        const auto* room = baked::submap_by_map_id(origin.map);
        if (!room) return {};
        auto state = scene_state(receipts, *room);
        state.current_map_id = origin.map;
        if (callback_seen) state.local[0] = 1;
        Planned leg;
        exdeath_routes::RouteObservations observations{automatic, &pending, {}};
        if (airship) observations.additional_vehicle = exdeath_routes::ParkedVehicle{3, 1, *airship};
        for (const auto& target : contacts(objective, origin.map)) {
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind,
                                        false, 1, {}, {}, {}, ship, 4, {}, observations);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%ls from %d/L%d,%d,%d -> %d in %d steps | %ls %ls\n", objective.label.data(),
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || (path.required_trap && !ice_trip) || path.walk_phases.empty()) return {};
        if (path.npc_approach) {
            const bool ice_encounter = ice_trip && origin.map == 92;
            std::optional<Cell> blocker;
            if (ice_encounter) blocker = Cell{0,21,7};
            if (objective.id == ObjectiveId::WarpCube && origin.map == 104) blocker = Cell{0,24,57};
            if (objective.id == ObjectiveId::Tiamat && origin.map == 107) blocker = Cell{0,17,18};
            if (objective.id == ObjectiveId::LuteSlab && origin.map == 115) blocker = Cell{0,38,32};
            const auto& last = path.walk_phases.back();
            if (!blocker || callback_seen || !last.manual_after ||
                last.cells.empty() || last.arrival_direction < 0 || last.arrival_direction > 3) return {};
            const auto at = last.cells.back();
            constexpr std::array offsets{Cell{0,0,-1}, Cell{0,1,0}, Cell{0,0,1}, Cell{0,-1,0}};
            const auto direction = offsets[static_cast<size_t>(last.arrival_direction)];
            const Cell actor{at.layer,at.x + direction.x,at.y + direction.y};
            if (actor != *blocker) return {};
            if (ice_encounter && (origin.cell != Cell{0,21,6} || at != origin.cell)) return {};
            // Battles 123, 827, 239 and 197 hide their doorway guards and
            // set map-local flag 0 in their respective victory callbacks.
            std::printf("  native encounter on map %d at %d,%d, then the passage clears\n",
                        origin.map, actor.x, actor.y);
            cleared_encounter_map = origin.map;
            origin.cell = at;
            pending = leg.pending;
            continue;
        }
        if (origin.map == 1) for (const auto& phase : path.walk_phases) {
            if (phase.cells.empty()) continue;
            if (airship && phase.movement_transportation_id == 3) {
                airship = phase.cells.back();
                std::printf("  airship crosses from %d,%d to %d,%d\n",
                            phase.cells.front().x, phase.cells.front().y, airship->x, airship->y);
            }
            if (!ship || phase.movement_transportation_id != 4) continue;
            const bool walks_on = phase.vehicle_before == route_progress::VehicleAction::WalkOn && phase.cells.size() > 1;
            const auto& aboard = phase.cells[walks_on ? 1 : 0];
            if (!boarded && aboard != *ship) return {};
            boarded = true;
            ship = phase.cells.back();
            std::printf("  ship crosses from %d,%d to %d,%d\n", aboard.x, aboard.y, ship->x, ship->y);
        }
        if (!path.next_map_id) {
            const auto& phase = path.walk_phases.back();
            const auto& end = phase.cells;
            if (!end.empty())
                std::printf("  endpoint L%d,%d,%d for map %d actor %d at L%d,%d,%d\n",
                            end.back().layer, end.back().x, end.back().y, leg.goal.map_id, leg.goal.entity_id,
                            leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y);
            if (const auto scripted = scripted_arrival(objective.id, origin.map)) {
                const auto& actor = phase.arrival_interaction;
                const auto& objects = baked::grids(*room).objects;
                const auto transfer = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                    return object.type == baked::ObjType::Warp && object.entity_id() == scripted->actor &&
                           object.a == scripted->landing.map && object.b == scripted->point &&
                           ((object.d & 255) != 1) == scripted->interact &&
                           object.contains(leg.goal.cell.x, leg.goal.cell.y);
                });
                if (end.empty() || transfer == objects.end()) return {};
                if (scripted->interact) {
                    if (!actor || actor->entity_id != scripted->actor || actor->cell != leg.goal.cell ||
                        actor->object_type != static_cast<int>(baked::ObjType::AnimEntity)) return {};
                } else if (end.size() < 2 || end.back() != leg.goal.cell) return {};
                map_state::Resolver resolver(state, fixture::records);
                const auto* destination = baked::submap_by_map_id(transfer->a);
                const auto* arrival = destination ? baked_nav::point_in(*destination, transfer->b, resolver) : nullptr;
                if (!resolver.active(*room, *transfer) || !arrival ||
                    Cell{arrival->layer,arrival->tx,arrival->ty} != scripted->landing.cell) return {};
                std::printf("  contact %d enters %d/L%d,%d,%d\n", scripted->actor, scripted->landing.map,
                            scripted->ready.layer, scripted->ready.x, scripted->ready.y);
                return RouteArrival{{scripted->landing.map, scripted->ready}, ship, airship};
            }
            if (!reaches_contact(leg, objective, origin.map) || (must_board && !boarded) ||
                (levistone && (drops != 2 || cleared_encounter_map != 92 || path.required_trap))) return {};
            return RouteArrival{{origin.map, end.back()}, ship, airship};
        }
        const bool drop = leg.pending.incoming_trap.has_value();
        const auto& transition = drop ? leg.pending.incoming_trap : leg.pending.incoming_transition;
        if (!transition || transition->random_transfer || transition->destination != path.next_map_id) return {};
        const auto& cells = path.walk_phases.back().cells;
        if (cells.empty() || cells.back() != transition->entry) return {};
        if (drop) {
            const bool to_b3 = origin.map == 91 && transition->destination == 92 && transition->arrival == Cell{0,21,6};
            const bool to_island = origin.map == 88 && transition->entity_id == 38 && transition->destination == 91 &&
                                   transition->arrival == Cell{0,20,17};
            if (!ice_trip || !path.required_trap || (!to_b3 && !to_island)) return {};
            ++drops;
        }
        if (ice_departure && origin.map == 88 && transition->destination == 1) {
            if (transition->arrival != Cell{1,192,177} ||
                (island_departure && (drops != 1 || transition->entity_id != 19)) ||
                (north_departure && (drops != 0 || transition->entity_id != 13))) return {};
        }
        if (objective.id == ObjectiveId::Tiamat) {
            constexpr std::array upward_contacts{12, 14, 19, 51, 60, 60, 10};
            if (origin.map == 1 && (transition->entity_id != 75 || transition->destination != 105)) return {};
            if (origin.map >= 105 && origin.map < 112 &&
                (transition->entity_id != upward_contacts[static_cast<size_t>(origin.map - 105)] ||
                 transition->destination != origin.map + 1 || transition->arrival != leg.goal.cell)) return {};
        }
        if (objective.id == ObjectiveId::ReturnToPast && origin.map == 72) {
            if (transition->entity_id != 64 || transition->destination != 113 ||
                transition->arrival != Cell{0,38,28} || cells.size() < 2) return {};
            return RouteArrival{{113, {0,38,28}}, ship, airship};
        }
        std::printf("  exit %d, arrival L%d,%d,%d\n", transition->entity_id,
                    transition->arrival.layer, transition->arrival.x, transition->arrival.y);
        pending = leg.pending;
        baked_nav::g_pending = &pending;
        baked_nav::note_trap_start(origin.map, transition->entry);
        baked_nav::record_map_arrival(transition->destination, transition->arrival);
        baked_nav::g_pending = nullptr;
        if (origin.map == 98 && transition->destination == 52) {
            if (transition->entity_id != 19 || transition->arrival != Cell{1,55,37} ||
                !path.walk_phases.back().manual_after) return {};
            origin = {52, {1,55,37}};
        } else origin = {transition->destination, transition->arrival};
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

void audit_campaign(Ff1Receipts receipts, RouteArrival after_crown)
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
        std::pair{ObjectiveId::Canoe, 22}, std::pair{ObjectiveId::Marilith, 23},
        std::pair{ObjectiveId::Levistone, 24}, std::pair{ObjectiveId::Airship, 25},
        std::pair{ObjectiveId::BuyFairy, 27}, std::pair{ObjectiveId::ReleaseFairy, 28},
        std::pair{ObjectiveId::Oxyale, 29}, std::pair{ObjectiveId::MeetMermaid, 30},
        std::pair{ObjectiveId::RosettaStone, 31}, std::pair{ObjectiveId::Kraken, 34},
        std::pair{ObjectiveId::LearnLufenian, 32}, std::pair{ObjectiveId::Chime, 33},
        std::pair{ObjectiveId::WarpCube, 26}, std::pair{ObjectiveId::Tiamat, 35},
        std::pair{ObjectiveId::EnterPast, 36}, std::pair{ObjectiveId::LuteSlab, 37},
        std::pair{ObjectiveId::PastLich, 38}, std::pair{ObjectiveId::PastMarilith, 39},
        std::pair{ObjectiveId::PastKraken, 40}, std::pair{ObjectiveId::PastTiamat, 41},
        std::pair{ObjectiveId::Chaos, 42},
    };
    for (const auto& [expected, completion] : steps) {
        const auto stage = ff1_stage(receipts, current.party.map);
        const bool matches = stage.objective && stage.objective->id == expected;
        exdeath_routes::check(matches, "the preceding native receipt selects the next campaign objective");
        if (!matches) return;
        if (stage.advice)
            exdeath_routes::check(replay(receipts, current.party, *stage.advice, current.ship, false, current.airship).has_value(),
                                  "the optional clue is reachable from the preceding quest's end");
        const auto arrival = replay(receipts, current.party, *stage.objective, current.ship, false, current.airship);
        exdeath_routes::check(arrival.has_value(), "the quest reaches the native contact through the intervening maps");
        if (!arrival) return;
        current = *arrival;
        receipts[completion] = 1;
        if (completion == 11) current.party = {33, {0,25,15}}; // Astos victory sets the party here.
        if (completion == 15) current.party = {21, {2,25,53}}; // The canal scene returns the party to the cave.
        if (completion == 18) ++current.party.cell.x; // The successful handover backs the party one tile east.
        if (completion == 21) current.party = {80, {0,13,29}}; // The restored crystal scene walks one tile north.
        if (completion == 23) current.party = {87, {0,12,57}}; // The Fire Crystal ceremony ends here.
        if (completion == 24) {
            current.party = {91, {0,19,16}}; // The Levistone scene restores this footing.
            const auto next = ff1_stage(receipts, current.party.map);
            if (next.objective)
                exdeath_routes::check(replay(receipts, {88, {2,12,7}}, *next.objective, current.ship).has_value(),
                                      "the northern B1 component reaches its own native door without a pit detour");
        }
        if (completion == 25) {
            current.party = {1, {1,212,234}};
            current.airship = Cell{1,212,230}; // The native award parks the craft north of the party.
        }
        if (completion == 28) current.party.cell.x = 61; // The release scene walks the party west.
        if (completion == 30) {
            ++current.party.cell.x; // The woman vanishes as the party walks east.
            const auto entry = ff1_stage(receipts, current.party.map);
            const bool selects_barrel = entry.objective && entry.objective->id == ObjectiveId::BoardSubmarine;
            const auto shrine_arrival = selects_barrel ?
                replay(receipts, current.party, *entry.objective, current.ship, false, current.airship) : std::nullopt;
            exdeath_routes::check(shrine_arrival && shrine_arrival->party.map == 98 && shrine_arrival->party.cell == Cell{2,30,59},
                                  "Onrac's actual barrel takes the party into the Sunken Shrine");
            if (!shrine_arrival) return;
            current = *shrine_arrival;
        }
        if (completion == 34) current.party = {96, {0,20,12}}; // The crystal scene restores this position.
        if (completion == 31 || completion == 36) {
            // Re-enter from the actual repeatable exit landing, without
            // advancing the main replay's party or its parked vehicles.
            const Arrival outside = completion == 31 ? Arrival{52,{1,55,37}} : Arrival{72,{0,38,28}};
            const auto entry = ff1_stage(receipts, outside.map);
            const auto repeated = entry.objective ?
                replay(receipts, outside, *entry.objective, current.ship, false, current.airship) : std::nullopt;
            const int expected_map = completion == 31 ? 98 : 113;
            exdeath_routes::check(repeated && repeated->party.map == expected_map,
                                  "Storyline uses the repeatable native reentry after leaving the area");
        }
        if (completion == 32) {
            ++current.party.cell.x;
            current.party.cell.y += 2; // The final Unne scene moves the party east, then south.
        }
        if (completion == 35) current.party = {112, {1,16,13}};
        if (completion == 37) current.party = {115, {0,38,26}};
    }
    const auto final_stage = ff1_stage(receipts, current.party.map);
    exdeath_routes::check(final_stage.complete && !final_stage.objective,
                          "the native ending receipt completes Storyline");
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
            if (crown) audit_campaign(receipts, *crown);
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
    std::printf("FFI campaign: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
