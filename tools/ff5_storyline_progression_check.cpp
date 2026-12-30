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
    int unfinished_receipt = 0;
    bool companion_guide = false;
    std::array<int, 4> area_flags{};
    std::optional<bool> rift_tree_hidden;
};

using baked_nav::GuideTarget;
using baked_nav::Planned;
constexpr int kFleetEncounterWon = 256 + 35;
constexpr int kBarrierGalufSpokenTo = 256 + 138;

std::optional<baked_route::Cell> fleet_deck_pose(int actor, bool after_encounter)
{
    using baked_route::Cell;
    // Positions written by the attack scene and by the gangway battle's
    // victory continuation. These actors have off-map prefab homes.
    const std::array poses{
        std::pair{3, after_encounter ? Cell{1,15,25} : Cell{1,15,24}},
        std::pair{4, after_encounter ? Cell{1,19,25} : Cell{1,18,32}},
        std::pair{27, Cell{1,17,38}},
        std::pair{28, after_encounter ? Cell{1,16,35} : Cell{1,15,23}},
        std::pair{29, after_encounter ? Cell{1,17,33} : Cell{1,18,35}},
        std::pair{30, after_encounter ? Cell{1,18,35} : Cell{1,16,33}},
        std::pair{43, Cell{1,24,29}},
    };
    for (const auto& [id, cell] : poses) if (id == actor) return cell;
    return {};
}

Planned follow_leg(const Journey& journey, Arrival origin, const Ff5Receipts& receipts,
                   std::vector<GuideTarget> targets, std::optional<baked_route::Cell> fleet_patrol = {},
                   baked_nav::BrowseRoute* browse = nullptr)
{
    const auto* room = baked::submap_by_map_id(origin.map);
    auto flags = exdeath_routes::flags(origin.map, 0, 0);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    std::copy(journey.area_flags.begin(), journey.area_flags.end(), flags.area.begin());
    for (const int flag : journey.added_flags) {
        if (flag >= static_cast<int>(receipts.size()) && static_cast<size_t>(flag) < flags.scenario.size()) flags.scenario[flag] = 1;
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
        const bool rift_forest = origin.map == 543 && journey.rift_tree_hidden == true;
        if (rift_forest && source.type == baked::ObjType::Entity && source.entity_id() == 13) continue;
        const bool rift_battle = rift_forest && source.type == baked::ObjType::Event && source.entity_id() == 21;
        if (source.type == baked::ObjType::PointIn || source.type == baked::ObjType::GotoMap ||
            source.type == baked::ObjType::Warp || (!rift_battle && !snapshot.state.active(*room, source, true))) continue;
        const auto actor = snapshot.state.effective(*room, source);
        baked_nav::NativeObstacle obstacle;
        obstacle.type = static_cast<int>(actor.type);
        obstacle.id = actor.entity_id();
        obstacle.raw_name = baked::object_identifier(source);
        obstacle.cell = {actor.layer, actor.tx, actor.ty};
        if (journey.receipt == 132 && origin.map == 408 && actor.type == baked::ObjType::NPC) {
            if (actor.entity_id() == 2) obstacle.cell = {1,13,16};
            if (actor.entity_id() == 67) obstacle.cell = {1,16,13};
        }
        if (journey.receipt == 108 && origin.map == 347 && actor.entity_id() == 1 && actor.type == baked::ObjType::NPC) {
            // The deck initializer's native staging moves Xezat out of his
            // permanent off-map position before the controls return.
            obstacle.cell = {1,17,32};
        }
        if (journey.receipt == 109 && origin.map == 347 && actor.type == baked::ObjType::NPC) {
            const int id = actor.entity_id();
            const bool cleared = receipts[kFleetEncounterWon] == 1;
            if (id == 1 || (cleared && (id == 27 || id == 31 || id == 43))) continue;
            if ((id >= 28 && id <= 30) && receipts[256 + 32 + id - 28] == 1) continue;
            if (const auto pose = fleet_deck_pose(id, cleared)) obstacle.cell = *pose;
            if (id == 30 && fleet_patrol) obstacle.cell = *fleet_patrol;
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
    if (browse) {
        snapshot.goal = snapshot.candidates.front().goal;
        snapshot.kind = snapshot.candidates.front().kind;
        snapshot.candidates.clear();
        *browse = baked_nav::plan_browse_snapshot(snapshot).route;
    }
    auto result = baked_nav::plan_snapshot(snapshot);
    if (origin.map == 19 && journey.receipt == 141) {
        for (const auto& phase : result.path.walk_phases) {
            if (phase.cells.empty()) continue;
            std::printf("    flight recovery L%d,%d,%d -> L%d,%d,%d model %d action %ls\n",
                        phase.cells.front().layer, phase.cells.front().x, phase.cells.front().y,
                        phase.cells.back().layer, phase.cells.back().x, phase.cells.back().y,
                        phase.transportation_id, phase.action_after.c_str());
        }
    }
    if (!result.path.success && (journey.receipt == 131 || journey.receipt == 136) &&
        result.goal.map_id == origin.map) {
        baked_route::Request movement;
        movement.submap = room;
        movement.start = origin.cell;
        movement.goals = {result.goal.cell};
        movement.ignore_hazards = true;
        movement.goals_open = true;
        movement.terminal_goal = true;
        if (origin.vehicle > 1) {
            const auto* row = baked::transport(origin.vehicle);
            movement.transportation_id = row->id;
            movement.vehicle_group = row->group;
            movement.vehicle_type = row->type;
            movement.landing_group = row->landing_group;
        }
        baked_nav::apply_ff5_world_terrain(movement, &snapshot.state);
        const auto base = baked_route::find(movement);
        const auto& grid = baked::grids(*room);
        baked_nav::SnapshotScope scope(snapshot);
        const auto live = baked_nav::live_blockers(*room, grid, movement.goals);
        auto exact = movement;
        exact.transitions = baked_nav::current_transitions(*room);
        exact.blocked = live.hard();
        exact.directional = live.directional;
        exact.live_traps = true;
        exact.traps = live.traps;
        exact.allow_trap_goal = true;
        live.apply_transport(exact);
        const auto from_live = baked_route::find(exact);
        movement.transitions = std::make_shared<baked::TransitionGrid>();
        movement.live_traps = true;
        const auto terrain = baked_route::find(movement);
        std::printf("    base terrain from map %d to L%d,%d,%d: %d (%d without baked transitions), start/goal attr %d/%d\n", origin.map,
                    result.goal.cell.layer, result.goal.cell.x, result.goal.cell.y, base.found ? base.steps() : -1,
                    terrain.found ? terrain.steps() : -1, baked_route::terrain_at(movement, grid, origin.cell.x, origin.cell.y),
                    baked_route::terrain_at(movement, grid, result.goal.cell.x, result.goal.cell.y));
        std::printf("    same search with projected blockers: %d\n", from_live.found ? from_live.steps() : -1);
        if (!from_live.found) {
            const auto reached = baked_route::flood(exact);
            for (size_t i = 1; i < terrain.cells.size(); ++i) {
                const auto at = terrain.cells[i];
                if (reached.reachable(at)) continue;
                std::printf("    first disconnected terrain step L%d,%d,%d is terminal=%d current=%d\n", at.layer, at.x, at.y,
                            baked_route::terminal_transition(exact, grid, at), baked::current_pushback(grid, at.layer, at.x, at.y));
                for (const auto& actor : grid.objects)
                    if (actor.contains(at.x, at.y))
                        std::printf("      actor type %d id %d group %ls active %d\n", int(actor.type), actor.entity_id(),
                                    baked::str(actor.group).c_str(), snapshot.state.active(*room, actor, true));
                break;
            }
        }
    }
    return result;
}

bool walk_story(const Journey& journey, std::optional<BranchId> branch = {})
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), journey.receipt, 1);
    if (journey.unfinished_receipt > 0) receipts[journey.unfinished_receipt] = 0;
    for (const int flag : journey.added_flags) {
        if (flag > 0 && static_cast<size_t>(flag) < receipts.size()) receipts[flag] = 1;
    }
    const auto selected_stage = [&](int map) {
        if (!branch) return ff5_stage(receipts, map);
        const auto branches = ff5_branches(receipts, map);
        const auto selected = std::find_if(branches.begin(), branches.end(),
                                           [branch](const auto& option) { return option.id == branch; });
        return selected == branches.end() ? Stage{} : selected->stage;
    };
    const auto start_stage = selected_stage(journey.start.map);
    if (!start_stage.objective || static_cast<int>(start_stage.objective->id) - static_cast<int>(ObjectiveId::Ff5Scenario) != journey.receipt)
        return false;
    if (journey.companion_guide) return ff5_local_guide(start_stage.objective->id, journey.start.map);
    Arrival origin = journey.start;
    std::optional<baked_route::Cell> fleet_patrol;
    bool changed_ghido_stone = false;
    std::set<std::tuple<int, int, int, int, int>> seen;
    for (int leg = 0; leg < 48; ++leg) {
        if (!seen.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle).second) return false;
        const auto stage = selected_stage(origin.map);
        if (!stage.objective || stage.objective->id != start_stage.objective->id) return false;
        Ff5RouteContext context;
        context.retrieve_submarine = origin.map == 19 && origin.vehicle == 1 && journey.parked &&
                                     journey.parked->map == 29 && journey.parked->vehicle == 13;
        context.recover_shrine_airship = journey.receipt == 143 && origin.map == 19 && origin.vehicle == 1 && journey.parked.has_value();
        context.rift_tree_hidden = journey.rift_tree_hidden;
        context.trench_passage_open = journey.area_flags[2];
        auto targets = contacts(*stage.objective, origin.map, context);
        if (targets.empty()) return false;
        std::printf("Trying receipt %d from map %d L%d,%d,%d, vehicle %d\n", journey.receipt,
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle);
        const auto result = follow_leg(journey, origin, receipts, std::move(targets), fleet_patrol);
        const auto& path = result.path;
        std::printf("%3d %d/L%d,%d,%d (vehicle %d) -> %d in %d steps | %ls %ls\n", journey.receipt,
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle,
                    path.next_map_id, path.step_count, path.reason.c_str(), path.error.c_str());
        if (journey.receipt == 109 && origin.map == 347 && path.success && path.npc_approach &&
            !fleet_patrol && !path.walk_phases.empty() && path.walk_phases.back().wait_for_npc &&
            !path.walk_phases.back().cells.empty()) {
            // At the scene's initial poses the two wandering enemies occupy
            // both lanes. Exercise the wait prefix, then a legal one-tile
            // movement by the left patrol before requesting the next leg.
            const auto wait_at = path.walk_phases.back().cells.back();
            constexpr baked_route::Cell left_patrol{1,16,33};
            if (wait_at.layer != left_patrol.layer || std::abs(wait_at.x - left_patrol.x) +
                std::abs(wait_at.y - left_patrol.y) != 1) return false;
            const auto step = wait_at == baked_route::Cell{1,17,33} ? baked_route::Cell{1,16,32} : baked_route::Cell{1,17,33};
            baked_route::Request movement;
            movement.submap = baked::submap_by_map_id(347);
            if (!baked::walkable(baked::grids(*movement.submap), step.layer, step.x, step.y, false) ||
                !baked_route::direction_allowed(movement, left_patrol, step)) return false;
            std::printf("    wait at %d,%d, deck patrol steps to %d,%d\n", wait_at.x, wait_at.y, step.x, step.y);
            origin.cell = wait_at;
            fleet_patrol = step;
            seen.clear();
            continue;
        }
        const bool stone_prerequisite = journey.receipt == 118 && origin.map == 371;
        const bool stone_summary = stone_prerequisite && path.reason == L"Stone must be moved";
        if (!path.success || (!path.reason.empty() && !stone_summary) || path.walk_phases.empty()) {
            if (!path.walk_phases.empty() && path.walk_phases.back().arrival_interaction)
                std::printf("    native interaction %d before final contact\n", path.walk_phases.back().arrival_interaction->entity_id);
            return false;
        }
        if (!path.next_map_id) {
            const auto& last = path.walk_phases.back();
            if (last.cells.empty() || (!stone_prerequisite && result.goal.map_id != origin.map)) return false;
            const auto end = last.cells.back();
            const auto target = result.goal.cell;
            const int interaction = last.arrival_interaction ? last.arrival_interaction->entity_id : -1;
            std::printf("    arrival L%d,%d,%d, target %d/L%d,%d,%d entity %d, interaction %d\n", end.layer, end.x,
                        end.y, result.goal.map_id, target.layer, target.x, target.y, result.goal.entity_id, interaction);
            if (journey.receipt == 106 && origin.map == 12 && !last.manual_after) return false;
            if (journey.receipt == 104 && origin.vehicle == 4 &&
                (path.walk_phases.size() != 2 || last.movement_transportation_id != 0 ||
                 last.vehicle_before != route_progress::VehicleAction::ConfirmLand || last.cells.size() < 2)) return false;
            if (journey.receipt == 109 && origin.map == 347) {
                const bool cleared = receipts[kFleetEncounterWon] == 1;
                const auto contact = cleared ? baked_route::Cell{1,17,43} : baked_route::Cell{1,17,37};
                if (end != contact || interaction != (cleared ? 34 : 27)) return false;
            }
            if (journey.receipt == 116 && origin.map == 353) {
                // Baked walking cells are one row above these authored object
                // coordinates. The final approach faces Galuf from the north.
                if (receipts[kBarrierGalufSpokenTo] != 1)
                    return result.goal.entity_id == 8 && interaction == 8 && target == baked_route::Cell{1,10,19} &&
                           end == baked_route::Cell{1,10,18};
                return result.goal.entity_id == 16 && end == baked_route::Cell{1,10,15} && path.step_count > 0;
            }
            if (journey.receipt == 118 && origin.map == 375) {
                if (result.goal.entity_id != 5 || end != baked_route::Cell{1,12,33}) return false;
                const auto& chamber = baked::grids(*baked::submap_by_map_id(375)).objects;
                const auto pool = std::find_if(chamber.begin(), chamber.end(), [](const auto& object) {
                    return object.type == baked::ObjType::Warp && object.entity_id() == 5;
                });
                if (pool == chamber.end() || pool->a != 374) return false;
                const auto& b5 = baked::grids(*baked::submap_by_map_id(374)).objects;
                const auto arrival = std::find_if(b5.begin(), b5.end(), [point = pool->b](const auto& object) {
                    return object.type == baked::ObjType::PointIn && object.a == point;
                });
                if (arrival == b5.end() || baked_route::Cell{arrival->layer, arrival->tx, arrival->ty} !=
                    baked_route::Cell{1,8,12}) return false;
                // Accept the pool prompt and resume where the native swim leaves the party.
                origin = {374, {1,8,12}};
                continue;
            }
            if (stone_prerequisite) {
                if (!last.manual_after || !last.arrival_interaction || last.arrival_direction < 0) return false;
                const auto& chest = *last.arrival_interaction;
                if (end.layer != chest.cell.layer || std::abs(end.x - chest.cell.x) +
                    std::abs(end.y - chest.cell.y) != 1) return false;
                if (receipts[179] == 1) {
                    if (interaction != 28) return false;
                    receipts[176] = receipts[179] = 0;
                } else {
                    constexpr std::array chest_ids{30, 29, 28, 31, 32};
                    const auto occupied = std::find(chest_ids.begin(), chest_ids.end(), interaction);
                    if (occupied == chest_ids.end() || interaction == 28) return false;
                    const auto flag = 174 + std::distance(chest_ids.begin(), occupied);
                    if (receipts[flag] != 1) return false;
                    receipts[flag] = 0;
                    receipts[179] = 1;
                }
                // The Yes branch changes the stone and door collision in place.
                origin.cell = end;
                changed_ghido_stone = true;
                seen.clear();
                continue;
            }
            if (journey.receipt == 118 && origin.map == 618) {
                return result.goal.entity_id == 63 && interaction == 63 && target == baked_route::Cell{1,7,10} &&
                       end == baked_route::Cell{1,7,9};
            }
            if (journey.receipt == 143 && context.recover_shrine_airship && !last.manual_after) return false;
            if (journey.receipt == 143 && origin.map == 430 && stage.objective->object_type == baked::ObjType::Entity) {
                const int lever = result.goal.entity_id == 14 ? 167 : result.goal.entity_id == 1 ? 168 : -1;
                if (lever < 0 || receipts[lever] != 1 || last.arrival_direction < 0 ||
                    end.layer != target.layer || std::abs(end.x - target.x) + std::abs(end.y - target.y) != 1) return false;
                // Native interaction toggles that lever and leaves the player on the approach tile.
                receipts[lever] = 0;
                origin.cell = end;
                seen.clear();
                continue;
            }
            if (journey.receipt == 156 && origin.map == 543 && result.goal.entity_id == 3 && path.step_count == 0) return false;
            if (journey.receipt == 118 && origin.map == 18 &&
                (!last.manual_after || last.action_after != L"surface here")) return false;
            if (journey.receipt == 147 && origin.map == 19 &&
                (!last.manual_after || last.action_after != (origin.vehicle == 19 ? L"land" : L"dive here"))) return false;
            return end == target || (interaction >= 0 && interaction == result.goal.entity_id);
        }
        const auto& next = result.pending.incoming_transition ? result.pending.incoming_transition : result.pending.incoming_trap;
        if (!next || next->destination != path.next_map_id || next->random_transfer) return false;
        if (journey.receipt == 118 && origin.map == 374 && origin.cell == baked_route::Cell{1,8,12}) {
            const auto& last = path.walk_phases.back();
            if (!result.pending.incoming_transition || path.required_trap || next->destination != 374 ||
                next->entity_id != 6 || next->arrival != baked_route::Cell{1,8,6} || last.cells.empty() ||
                last.cells.back() != baked_route::Cell{1,8,9}) return false;
        }
        if (journey.receipt == 118 && origin.map == 370 && next->destination == 371) {
            // Both step-on return passages reset the stone before the next plan.
            if (next->entity_id != 29 && next->entity_id != 30) return false;
            std::fill_n(receipts.begin() + 174, 6, 0);
            if (next->entity_id == 29) receipts[176] = receipts[177] = 1;
        }
        if (journey.receipt == 118 && origin.map == 371 && next->destination == 370 &&
            changed_ghido_stone && (next->entity_id != 1 || next->arrival != baked_route::Cell{0,19,18})) return false;
        if (journey.receipt == 117 && result.goal.transportation_id == kFf5GalufSubmarine) {
            if (path.required_trap || !result.pending.incoming_transition) return false;
            if (origin.map == 161 && next->destination == kFf5GalufSurface &&
                next->arrival != baked_route::Cell{1,83,148}) return false;
            if (origin.map == 328 && (next->entity_id != 3 || next->arrival != baked_route::Cell{1,116,164}))
                return false;
        }
        if (journey.receipt == 143 && origin.map == 430 && (next->entity_id != 16 ||
            next->destination != 429 || next->arrival != baked_route::Cell{1,10,10})) return false;
        if (journey.receipt == 143 && origin.map == 19 && next->destination == 443) {
            const auto& last = path.walk_phases.back();
            if (next->entity_id != 106 || (origin.vehicle == 7 && (last.movement_transportation_id != 0 ||
                last.vehicle_before != route_progress::VehicleAction::ConfirmLand))) return false;
            if (context.recover_shrine_airship) {
                const bool boarded = std::any_of(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                    return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard;
                });
                if (boarded != (origin.cell == baked_route::Cell{1,132,155})) return false;
            }
        }
        const auto* floor = baked::submap_by_map_id(next->destination);
        if (!floor) return false;
        if (ff5_local_guide(stage.objective->id, next->destination)) {
            // The companion puzzle checks run the native continuation on
            // these floors. Assert that Storyline reaches its actual entry.
            return (journey.receipt == 117 && next->destination == 370 && next->arrival == baked_route::Cell{0,18,6}) ||
                   (journey.receipt == 124 && next->destination == 397 && next->arrival == baked_route::Cell{2,6,17}) ||
                   (journey.receipt == 148 && next->destination == 473 && next->arrival == baked_route::Cell{2,3,11});
        }
        int arrival_vehicle = floor->world ? origin.vehicle : 1;
        if (journey.receipt == 117 && origin.map == kFf5GalufSurface && next->destination == kFf5GalufSeabed) {
            const auto& last = path.walk_phases.back();
            if (!last.manual_after || last.action_after != L"dive here" || last.cells.back() != next->arrival ||
                last.transportation_id != kFf5GalufSubmarine) return false;
            if (origin.vehicle == 1 && (last.vehicle_before != route_progress::VehicleAction::WalkOn ||
                last.vehicle_direction != 0 || last.cells.front() != baked_route::Cell{1,125,154})) return false;
            arrival_vehicle = kFf5GalufSubmarine;
        }
        origin = {next->destination, next->arrival, arrival_vehicle};
        if (floor->world) origin.cell.layer = 1;
    }
    return false;
}

void audit_journeys(std::span<const Journey> journeys, int receipt)
{
    for (const auto& journey : journeys) {
        if (receipt && receipt != journey.receipt) continue;
        const bool complete = walk_story(journey);
        std::printf("FFV receipt %d %s\n", journey.receipt,
                    complete ? (journey.companion_guide ? "selects companion guide" : "reaches contact") : "unresolved");
        check(complete, "the prior native landing links to the next Storyline contact");
    }
}

void audit_surgate_contacts()
{
    using baked_nav::MapGoal;
    using baked_route::Cell;
    const auto* exterior = baked::submap_by_map_id(153);
    const auto* library = baked::submap_by_map_id(160);
    if (!exterior || !library) { check(false, "Surgate exterior and library exist"); return; }
    auto flags = exdeath_routes::flags(153, 0, 0);
    flags.scenario[105] = 1;
    flags.current_area_id = 52;
    const auto exact = [](const baked::Submap& room, baked::ObjType type, int id) -> const baked::Object* {
        const auto& objects = baked::grids(room).objects;
        const auto at = std::find_if(objects.begin(), objects.end(), [&](const auto& actor) {
            return actor.type == type && actor.entity_id() == id;
        });
        return at == objects.end() ? nullptr : &*at;
    };
    const auto goal_at = [](int map, const baked::Object& actor, Cell cell, bool examine) {
        MapGoal goal;
        goal.map_id = map;
        goal.cell = cell;
        goal.entity_id = actor.entity_id();
        goal.raw_name = baked::object_identifier(actor);
        goal.object_type = int(actor.type);
        goal.examine = examine;
        return goal;
    };
    const auto end_at = [](const Planned& route) -> std::optional<Cell> {
        if (!route.path.success || route.path.next_map_id || route.path.walk_phases.empty() ||
            route.path.walk_phases.back().cells.empty()) return {};
        return route.path.walk_phases.back().cells.back();
    };
    const auto adjacent = [](std::optional<Cell> end, Cell target) {
        return end && end->layer == target.layer && std::abs(end->x - target.x) + std::abs(end->y - target.y) == 1;
    };
    const auto unreachable = [](const Planned& route) {
        return !route.path.success && !route.path.next_map_id && route.path.reason.empty() &&
               route.path.error == L"No path found" && !route.pending.valid;
    };
    for (const auto& [id, start] : std::array{std::pair{61, Cell{1,24,35}}, std::pair{201, Cell{1,24,39}}}) {
        const auto* gate = exact(*exterior, baked::ObjType::Event, id);
        check(gate && baked_route::step_event(*gate), "Surgate gate uses a native walk trigger");
        if (!gate) continue;
        const Cell target{gate->layer, gate->tx, gate->ty};
        const auto route = exdeath_routes::route(153, start, flags, goal_at(153, *gate, target, false), TargetKind::Spot);
        std::printf("Surgate gate %d steps %d: %ls / %ls\n", id, route.path.step_count, route.path.reason.c_str(), route.path.error.c_str());
        check(end_at(route) == target, "Surgate gate route steps on its actual trigger");
    }
    if (const auto* soldier = exact(*exterior, baked::ObjType::NPC, 20)) {
        const Cell target{soldier->layer, soldier->tx, soldier->ty};
        const auto route = exdeath_routes::route(153, {1,24,39}, flags, goal_at(153, *soldier, target, true), TargetKind::Interact);
        check(adjacent(end_at(route), target), "Surgate Soldier can be reached at his native talk position");
    } else check(false, "Surgate Soldier retains his native NPC identity");

    flags.scenario[520] = 1; // Either gate trigger or the soldier opens it.
    auto library_flags = flags;
    library_flags.current_map_id = 160;
    const auto* sealed = exact(*library, baked::ObjType::Entity, 64);
    const auto* opened = exact(*library, baked::ObjType::Entity, 67);
    if (!sealed || !opened) { check(false, "Surgate barrel native variants exist"); return; }
    const Cell sealed_cell{sealed->layer, sealed->tx, sealed->ty}, opened_cell{1,31,4};
    map_state::Resolver before(library_flags, fixture::records);
    check(before.active(*library, *sealed) && !before.active(*library, *opened),
          "unopened barrel is active and the off-map opened copy is absent");

    const auto barrel_goal = goal_at(160, *sealed, sealed_cell, true);
    auto exterior_flags = flags;
    exterior_flags.scenario[125] = 1;
    const auto exterior_route = exdeath_routes::route(153, {1,31,18}, exterior_flags,
        barrel_goal, TargetKind::Interact);
    const auto link = exterior_route.pending.incoming_transition;
    const auto* library_entry = baked_nav::point_in(*library, 5, before);
    if (link) std::printf("Surgate exterior arrival %d/L%d,%d,%d\n", link->destination, link->arrival.layer, link->arrival.x, link->arrival.y);
    check(exterior_route.path.success && link && link->destination == 160 && library_entry &&
          link->arrival == Cell{library_entry->layer,library_entry->tx,library_entry->ty},
          "Surgate exterior reaches the actual library entrance");
    if (!link || link->destination != 160) return;
    const auto blocked = exdeath_routes::route(160, link->arrival, library_flags, barrel_goal, TargetKind::Interact);
    // The stationary elder stands in the only access to the alcove until
    // the Castle Exdeath receipt retires his native entity group.
    const auto* elder = exact(*library, baked::ObjType::NPC, 34);
    check(elder && before.active(*library, *elder) && unreachable(blocked),
          "the east entrance reports the standard unreachable result while the elder occupies the passage");
    library_flags.scenario[125] = 1;
    map_state::Resolver later(library_flags, fixture::records);
    check(elder && !later.active(*library, *elder), "the later native story state clears the elder's alcove");
    const auto to_sealed = exdeath_routes::route(160, link->arrival, library_flags,
        goal_at(160, *sealed, sealed_cell, true), TargetKind::Interact);
    check(adjacent(end_at(to_sealed), sealed_cell), "library entrance reaches the unopened barrel's interaction");

    // The native initializer restores the swapped barrel on a later visit only
    // after the three books have been returned. Earlier, the live scene owns it.
    for (int receipt : {432, 521, 522, 523}) library_flags.scenario[receipt] = 1;
    map_state::Resolver after(library_flags, fixture::records);
    const auto shown = after.effective(*library, *opened);
    check(!after.active(*library, *sealed) && after.active(*library, *opened) &&
          Cell{shown.layer,shown.tx,shown.ty} == opened_cell, "barrel receipt replaces the original with the opened copy at its native placement");
    auto returning_flags = library_flags;
    returning_flags.current_map_id = 153;
    const auto remote_opened = exdeath_routes::route(153, {1,31,18}, returning_flags,
        goal_at(160, *opened, opened_cell, true), TargetKind::Interact);
    check(remote_opened.path.success && remote_opened.pending.incoming_transition &&
          remote_opened.pending.incoming_transition->destination == 160,
          "the projected opened barrel remains a valid destination from the exterior");
    const auto to_opened = exdeath_routes::route(160, link->arrival, library_flags,
        goal_at(160, *opened, opened_cell, true), TargetKind::Interact);
    check(adjacent(end_at(to_opened), opened_cell), "library entrance reaches the opened barrel's interaction");
    std::printf("Surgate library barrel, sealed steps %d, opened steps %d\n",
                to_sealed.path.step_count, to_opened.path.step_count);

    // The lower staircase in the owner log lands in a different section
    // from the courtyard entrance tested above. Preserve that native arrival.
    const Cell lower_arrival{1,12,16};
    const Cell corridor_approach{1,9,17};
    const auto* corridor = baked::submap_by_map_id(159);
    const auto* lower_stair = corridor ? exact(*corridor, baked::ObjType::GotoMap, 4) : nullptr;
    if (!lower_stair) { check(false, "the lower staircase has its native route contact"); return; }
    const auto downstairs = exdeath_routes::route(159, corridor_approach, flags,
        goal_at(159, *lower_stair, {lower_stair->layer, lower_stair->tx, lower_stair->ty}, false), TargetKind::Transition);
    const auto* lower_point = baked_nav::point_in(*library, lower_stair->b, before);
    check(downstairs.path.success && end_at(downstairs) == Cell{1,9,18} && lower_stair->a == 160 &&
          lower_point && lower_arrival == Cell{lower_point->layer, lower_point->tx, lower_point->ty},
          "walking onto the exact lower staircase supplies the reported arrival tile");
    auto early = flags;
    early.current_map_id = 160;
    const auto too_early = exdeath_routes::route(160, lower_arrival, early, barrel_goal, TargetKind::Interact);
    std::printf("Surgate lower arrival before Castle Exdeath: %d steps, map %d | %ls %ls\n",
                too_early.path.step_count, too_early.path.next_map_id, too_early.path.reason.c_str(), too_early.path.error.c_str());
    check(unreachable(too_early), "the lower library arrival uses the standard unreachable result");
    const auto browse_at = [&](int map, Cell cell, map_state::Flags state) {
        state.current_map_id = map;
        baked_nav::RouteSnapshot snapshot(map_state::Resolver(state, fixture::records));
        snapshot.map_id = map;
        snapshot.submap = baked::submap_by_map_id(map);
        snapshot.position = baked_nav::world_of_cell(*snapshot.submap, cell);
        snapshot.layer = cell.layer;
        snapshot.vehicle = {true, 1, baked::transport(1)->type, {}};
        snapshot.locale = L"en";
        snapshot.goal = barrel_goal;
        snapshot.goal.object_type = -1;
        snapshot.goal.examine = false;
        snapshot.kind = TargetKind::Interact;
        if (map == 160) {
            // Browsing consumes the same live wall and far-side trigger as
            // directions. An empty observation opens the passage in this test.
            for (const auto& [type, id] : std::array{std::pair{baked::ObjType::Entity, 58},
                                                   std::pair{baked::ObjType::Event, 59}}) {
                const auto* actor = exact(*library, type, id);
                if (!actor || !snapshot.state.active(*library, *actor, true)) continue;
                baked_nav::NativeObstacle observed;
                observed.id = id;
                observed.type = int(type);
                observed.collision = actor->a;
                observed.cell = {actor->layer, actor->tx, actor->ty};
                observed.raw_name = baked::object_identifier(*actor);
                observed.trigger = baked_route::step_event(*actor);
                snapshot.obstacles.push_back(std::move(observed));
            }
        }
        return baked_nav::plan_browse_snapshot(snapshot);
    };
    const auto published_reason = [](std::wstring reason, const wchar_t* key, bool spoilers) {
        fixture::storyline_spoilers = spoilers;
        baked_nav::apply_storyline_spoiler(reason, key);
        fixture::storyline_spoilers = false;
        return reason;
    };
    auto after_elder = early;
    after_elder.scenario[125] = 1;
    const std::array approach_floors{std::pair{160, lower_arrival}, std::pair{159, corridor_approach},
        std::pair{158, Cell{1,2,8}}, std::pair{156, Cell{1,16,14}},
        std::pair{154, Cell{1,6,4}}, std::pair{153, Cell{1,24,31}}};
    for (const auto& [map, cell] : approach_floors) {
        early.current_map_id = map;
        const auto story_route = exdeath_routes::route(map, cell, early, barrel_goal, TargetKind::Interact);
        const auto story_browse_plan = browse_at(map, cell, early);
        const auto& story_browse = story_browse_plan.route;
        check(unreachable(story_route) && !story_browse.direct && !story_browse.via_map_id && story_browse.reason.empty(),
              "the elder-blocked barrel uses the standard unreachable readout across the castle floors");
        after_elder.current_map_id = map;
        const auto shelf_route = exdeath_routes::route(map, cell, after_elder, barrel_goal, TargetKind::Interact);
        const auto shelf_browse_plan = browse_at(map, cell, after_elder);
        const auto& shelf_browse = shelf_browse_plan.route;
        std::printf("Surgate room %d with the book passage closed: next floor %d, browse via %d | %ls %ls\n",
                    map, shelf_route.path.next_map_id, shelf_browse.via_map_id,
                    shelf_route.path.reason.c_str(), shelf_route.path.error.c_str());
        check(unreachable(shelf_route) && !shelf_browse.direct && !shelf_browse.via_map_id && shelf_browse.reason.empty(),
              "the book-blocked barrel uses the standard unreachable readout across the lower approach");
        // Check preferences and reveal text at the same owner boundary used
        // by directions and browsing after the planning worker returns.
        frame::post([map, story_path = story_route.path, story_browse_plan,
                     shelf_path = shelf_route.path, shelf_browse_plan, published_reason] {
            const auto route_note = published_reason(story_path.reason, story_path.storyline_spoiler_key, true);
            const auto browse_note = published_reason(story_browse_plan.route.reason, story_browse_plan.storyline_spoiler_key, true);
            check(route_note == L"Defeat Exdeath in his castle" && browse_note == route_note,
                  "directions and browsing both reveal the verified early gate with spoilers on");
            check(published_reason(story_path.reason, story_path.storyline_spoiler_key, false).empty() &&
                  published_reason(story_browse_plan.route.reason, story_browse_plan.storyline_spoiler_key, false).empty(),
                  "turning spoilers off before publication hides the requirement from both outputs");
            std::printf("Surgate story gate on room %d: directions %ls | browse %ls\n", map, route_note.c_str(), browse_note.c_str());
            check(published_reason(shelf_path.reason, shelf_path.storyline_spoiler_key, true).empty() &&
                  published_reason(shelf_browse_plan.route.reason, shelf_browse_plan.storyline_spoiler_key, true).empty(),
                  "the book passage stays neutral with spoilers on");
        });
    }
    early.current_map_id = 160;
    early.scenario[125].reset();
    const auto unknown_route = exdeath_routes::route(160, lower_arrival, early, barrel_goal, TargetKind::Interact);
    const auto unknown_browse = browse_at(160, lower_arrival, early);
    check(unreachable(unknown_route) && !unknown_browse.route.direct && !unknown_browse.route.via_map_id &&
          unknown_browse.route.reason.empty() && !unknown_route.path.storyline_spoiler_key &&
          !unknown_browse.storyline_spoiler_key, "unavailable progression state never reveals a requirement");

    const auto replay = [&](const baked::Object& barrel, Cell target, map_state::Flags state) {
        int map = 160;
        Cell start = lower_arrival;
        std::set<std::tuple<int, int, int, int>> visited;
        for (int count = 0; count < 12 && visited.emplace(map, start.layer, start.x, start.y).second; ++count) {
            state.current_map_id = map;
            const auto leg = exdeath_routes::route(map, start, state, goal_at(160, barrel, target, true), TargetKind::Interact);
            std::printf("Surgate lower arrival barrel %d: from %d/L%d,%d,%d, %d steps to %d | %ls %ls\n",
                        barrel.entity_id(), map, start.layer, start.x, start.y, leg.path.step_count,
                        leg.path.next_map_id, leg.path.reason.c_str(), leg.path.error.c_str());
            if (!leg.path.success || leg.path.npc_approach || !leg.path.reason.empty()) return false;
            if (!leg.path.next_map_id) {
                if (count == 0 || map != 160 || end_at(leg) != Cell{1,30,4}) return false;
                const auto& approach = leg.path.walk_phases.back().arrival_interaction;
                return approach && approach->entity_id == barrel.entity_id() && approach->cell == target;
            }
            const auto& next = leg.pending.incoming_transition ? leg.pending.incoming_transition : leg.pending.incoming_trap;
            if (!next || next->destination != leg.path.next_map_id || next->random_transfer) return false;
            map = next->destination;
            start = next->arrival;
        }
        return false;
    };
    for (int book : {521, 522, 523}) after_elder.scenario[book] = 1;
    check(replay(*sealed, sealed_cell, after_elder), "lower library arrival reaches the sealed barrel across the needed rooms");
    check(replay(*opened, opened_cell, library_flags), "lower library arrival reaches the opened barrel across the needed rooms");
}

void audit_galuf_submarine_return()
{
    using baked_route::Cell;
    constexpr Arrival boat{kFf5GalufSurface, {1,125,153}, kFf5GalufSubmarine};
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 117, 1);
    GuideTarget target;
    target.kind = TargetKind::Spot;
    target.goal.map_id = boat.map;
    target.goal.cell = boat.cell;
    target.goal.transportation_id = boat.vehicle;
    const std::pair<Arrival, int> outside[] = {
        {{12, {1,83,146}}, 161}, {{12, {1,85,176}}, 328}, {{12, {1,80,136}}, 161}
    };
    for (const auto& [origin, next_map] : outside) {
        const Journey journey{117, origin, boat};
        baked_nav::BrowseRoute browse;
        const auto directions = follow_leg(journey, origin, receipts, {target}, {}, &browse);
        const auto& crossing = directions.pending.incoming_transition;
        const Cell arrival = next_map == 328 ? Cell{1,6,20} : Cell{1,30,8};
        check(browse.via_map_id == next_map && browse.reason.empty() && directions.path.success &&
              crossing && crossing->destination == next_map && crossing->arrival == arrival &&
              !directions.path.required_trap, "submarine browse and directions use the reachable approach to Gil Cave");
        check(walk_story(journey), "Galuf's World Storyline reaches Ghido's cave through Gil Cave and Dive");
    }
    constexpr Arrival east{12, {1,116,164}};
    const Journey shore{117, east, boat};
    baked_nav::BrowseRoute browse;
    const auto boarding = follow_leg(shore, east, receipts, {target}, {}, &browse);
    check(boarding.path.success && !boarding.path.next_map_id && browse.reason != L"Requires vehicle" &&
          boarding.path.walk_phases.size() == 2 &&
          boarding.path.walk_phases.back().vehicle_before == route_progress::VehicleAction::WalkOn &&
          boarding.path.walk_phases.back().cells == std::vector<Cell>{{1,125,154}, boat.cell},
          "the east shore route walks north onto the selected submarine");
    check(walk_story({117, boat}), "the mounted surfaced submarine offers Dive from its current position");
    check(walk_story({117, {161, {1,30,8}}, boat}), "Storyline leaves Quelb to reach the submarine");
    check(walk_story({117, {167, {2,20,50}}, boat}), "Storyline leaves Castle Bal to reach the submarine");
    check(walk_story({117, {330, {1,11,38}}, boat}), "Storyline leaves Drakenvale to reach the submarine");
}

void audit_ghido_submarine_browse()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 118, 1);
    receipts[176] = receipts[177] = receipts[294] = 1;
    const Journey journey{118, {373, {0,6,22}}};
    for (const auto& target : {std::pair{618, baked_route::Cell{1,7,10}},
                              std::pair{618, baked_route::Cell{1,9,12}},
                              std::pair{619, baked_route::Cell{1,6,7}},
                              std::pair{619, baked_route::Cell{1,6,10}},
                              std::pair{619, baked_route::Cell{1,8,7}},
                              std::pair{619, baked_route::Cell{1,8,10}}}) {
        baked_nav::MapGoal goal;
        goal.map_id = target.first;
        goal.cell = target.second;
        goal.examine = target.second != baked_route::Cell{1,9,12};
        const auto kind = goal.examine ? TargetKind::Interact : TargetKind::Transition;
        baked_nav::BrowseRoute browse;
        const auto route = follow_leg(journey, journey.start, receipts, {{goal, kind, {}}}, {}, &browse);
        check(browse.via_map_id == 372 && browse.reason.empty() && route.path.success &&
              route.pending.goal.map_id == goal.map_id && route.pending.goal.cell == goal.cell,
              "submarine browsing and directions preserve the destination across the stone prerequisite");
        const Arrival stone_room{371, {0,11,6}};
        const auto chest = follow_leg(journey, stone_room, receipts, {{goal, kind, {}}}, {}, &browse);
        check(chest.path.success && !browse.direct && browse.reason == L"Stone must be moved" &&
              chest.path.description.find(L"Take the stone") != std::wstring::npos,
              "submarine browsing names the prerequisite and directions explain the reachable stone operation");
        auto centered = receipts;
        centered[176] = centered[177] = 0;
        Arrival origin{371, {0,9,12}};
        bool reached = false;
        for (int leg = 0; leg < 6; ++leg) {
            const auto approach = follow_leg(journey, origin, centered, {{goal, kind, {}}});
            if (!approach.path.success || approach.path.walk_phases.empty()) break;
            if (approach.path.next_map_id == 0) {
                const auto& last = approach.path.walk_phases.back();
                if (origin.map != goal.map_id || last.cells.empty()) break;
                const auto end = last.cells.back();
                reached = goal.examine ? end.layer == goal.cell.layer && last.arrival_direction >= 0 &&
                    std::abs(end.x - goal.cell.x) + std::abs(end.y - goal.cell.y) == 1 : end == goal.cell;
                break;
            }
            const auto& next = approach.pending.incoming_transition;
            if (!next || (origin.map == 371 && (next->entity_id != 1 || next->destination != 370))) break;
            origin = {next->destination, next->arrival};
        }
        check(reached, "centering the stone opens the route through the actual submarine contact");
    }
}

void audit_fleet_doors()
{
    using baked_route::Cell;
    using Type = baked::ObjType;
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(),108,1);
    const std::tuple<int,int,int,int> stairs[]{
        {347,24,349,1},{349,3,350,1},{349,1,347,3},{350,10,352,1},
        {350,6,349,2},{350,8,351,1},{351,2,350,2},{352,2,350,3}
    };
    for (const auto& [map,actor,destination,point] : stairs) {
        const auto* source = baked::submap_by_map_id(map);
        const auto& grid = baked::grids(*source);
        const auto exit = std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object){
            return baked::world_exit(object) && object.entity_id() == actor && object.a == destination && object.b == point;
        });
        map_state::Resolver state(exdeath_routes::flags(map,0,0),fixture::records);
        const auto* landing = baked_nav::point_in(*baked::submap_by_map_id(destination),point,state);
        check(exit != grid.objects.end() && landing,"fleet deck direction keeps the native exit and its arrival");
        if (exit == grid.objects.end() || !landing) continue;
        baked_nav::MapGoal goal;
        goal.map_id = destination;
        goal.cell = {landing->layer,landing->tx,landing->ty};
        const auto approach = std::array{Cell{exit->layer,exit->tx-1,exit->ty},Cell{exit->layer,exit->tx+1,exit->ty},
            Cell{exit->layer,exit->tx,exit->ty-1},Cell{exit->layer,exit->tx,exit->ty+1}};
        const bool reached = std::any_of(approach.begin(),approach.end(),[&](const Cell& start){
            if (!baked::walkable(grid,start.layer,start.x,start.y,true)) return false;
            const Journey from{107,{map,start}};
            const auto result = follow_leg(from,from.start,receipts,{{goal,TargetKind::Spot,{}}});
            const auto& hop = result.pending.incoming_transition;
            return result.path.success && hop && hop->entity_id == actor && hop->arrival == goal.cell &&
                result.path.full_description.find(L"take the exit to") != std::wstring::npos;
        });
        check(reached,"the fleet route speaks the walk-through exit and lands on the matching deck");
    }

    const auto* below_deck = baked::submap_by_map_id(352);
    const auto& grid = baked::grids(*below_deck);
    for (const bool second : {false,true}) {
        auto after = receipts;
        after[109] = 1;
        after[110] = second;
        const int actor = second ? 18 : 10;
        const auto hatch = std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object){
            return object.type == Type::Warp && object.entity_id() == actor && (object.d & 255) != 1 &&
                baked::object_identifier(object) == L"蓋（下）";
        });
        check(hatch != grid.objects.end(),"the native hatch has its own state-specific manual arc");
        if (hatch == grid.objects.end()) continue;
        map_state::Resolver state(exdeath_routes::flags(352,0,0),fixture::records);
        const auto* landing = baked_nav::point_in(*baked::submap_by_map_id(hatch->a),hatch->b,state);
        if (!landing) { check(false,"the manual hatch has a native arrival"); continue; }
        baked_nav::MapGoal goal;
        goal.map_id = hatch->a;
        goal.cell = {landing->layer,landing->tx,landing->ty};
        const Journey from{second ? 110 : 109,{352,{1,7,11}}};
        const auto result = follow_leg(from,from.start,after,{{goal,TargetKind::Spot,{}}});
        const auto& hop = result.pending.incoming_transition;
        check(result.path.success && hop && hop->entity_id == actor && !result.path.walk_phases.empty() &&
              result.path.walk_phases.back().manual_after && result.path.walk_phases.back().native_interaction_prompt && result.path.walk_phases.back().action_after.empty(),
              "the native hatch state describes the required manual interaction");
    }
}

void audit_following_bal(int receipt)
{
    if (receipt == 0 || receipt == 107) audit_fleet_doors();
    if (receipt == 0 || receipt == 118) audit_ghido_submarine_browse();
    if (receipt == 0) audit_surgate_contacts();
    if (receipt == 0 || receipt == 117) audit_galuf_submarine_return();
    if (receipt == 0 || receipt == 116) {
        Ff5Receipts before_talk;
        before_talk.fill(0);
        std::fill_n(before_talk.begin(), 116, 1);
        const Journey escape{116, {353, {1,10,15}}};
        auto previous = *ff5_stage(before_talk, 353).objective;
        previous.contacts = {16, -1, -1};
        previous.kind = TargetKind::Infer;
        previous.object_type = baked::ObjType::Warp;
        check(!follow_leg(escape, escape.start, before_talk, contacts(previous, 353)).path.success,
              "the prior escape target reproduces the inactive destination before Galuf's conversation");
    }
    if (receipt == 0 || receipt == 109) {
        Ff5Receipts before_encounter;
        before_encounter.fill(0);
        std::fill_n(before_encounter.begin(), 109, 1);
        const Journey attack{109, {347, {1,17,29}}};
        baked_nav::MapGoal boss;
        boss.map_id = 347;
        boss.cell = {1,17,44};
        boss.entity_id = 34;
        boss.storyline = boss.examine = true;
        const auto blocked = follow_leg(attack, attack.start, before_encounter, {{boss, TargetKind::Interact, {}}});
        check((!blocked.path.success || blocked.path.npc_approach) && !blocked.path.next_map_id,
              "the live gangway blocker prevents the former direct route to the next encounter");
    }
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
        {107, {347, {1,17,28}}, {}, {}, 105},   // direct fleet landing, without visiting Surgate
        {108, {351, {1,10,9}}},                  // rest and alarm below deck
        {108, {347, {1,17,22}}},                 // deck arrival after leaving the stairs
        {109, {351, {1,10,9}}},                  // return to the deck during the encounter sequence
        {109, {347, {1,17,29}}},                 // native attack landing, gangway still blocked
        {109, {347, {1,17,29}}, {}, {288,289,290}}, // optional deck encounters cleared first
        {109, {347, {1,17,37}}, {}, {kFleetEncounterWon}}, // native gangway encounter cleared
        {110, {347, {1,18,26}}},                 // approach to the fleet submarine
        {112, {599, {1,7,8}}},                   // submarine journey to the Barrier Tower
        {113, {353, {1,12,16}}},                 // Xezat leaves the party at the tower
        {114, {354, {1,15,9}}},                  // transfer of the Whisperweed
        {115, {362, {1,16,30}}},                 // return after defeating the tower guardian
        {116, {353, {1,10,15}}},                 // first controllable position after the roof escape
        {116, {353, {1,10,18}}, {}, {kBarrierGalufSpokenTo}}, // Galuf's talk enables the escape step
        {117, {18, {1,169,165}, 8}},             // escape aboard the submarine
        {117, {618, {1,7,9}}},                    // cave mouth after the submarine passage
        {117, {373, {0,18,5}}, {}, {294}},        // after the stone and flooded passage guide
        {118, {375, {1,13,16}}, Arrival{12, {1,173,159}, 4}, {294,997,998}}, // Ghido gives the Guardian Branch
        {118, {374, {1,8,12}}, {}, {294,997,998}}, // observed wet-side arrival after the return pool
        {118, {374, {1,8,5}}, {}, {294,997,998}}, // already ashore near the B4 stairs
        {118, {373, {0,6,22}}, {}, {176,177,294}}, // logged B4 quicksave position, southwest puzzle layout
        {118, {371, {0,11,6}}, {}, {176,177,294}}, // the return entrance resets to southwest
        {118, {371, {0,9,12}}, {}, {176,179,294}}, // holding the stone beside the center chest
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
    audit_journeys(chapter, receipt);
}

void audit_rift_chain_return()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 156, 1);
    Arrival origin{529, {0,21,3}};
    Journey journey{156, origin};
    GuideTarget guide;
    guide.kind = TargetKind::Spot;
    guide.goal.map_id = 528;
    guide.goal.cell = {1,10,19};
    guide.goal.storyline = true;
    for (const auto& [actor, landing] : std::array{
            std::pair{21, baked_route::Cell{0,19,12}}, std::pair{17, baked_route::Cell{0,11,10}},
            std::pair{18, baked_route::Cell{0,11,3}}, std::pair{8, baked_route::Cell{1,10,19}}}) {
        const auto route = follow_leg(journey, origin, receipts, {guide});
        const auto& next = route.pending.incoming_transition ? route.pending.incoming_transition : route.pending.incoming_trap;
        const int destination = actor == 8 ? 528 : 529;
        const bool reached = route.path.success && route.path.next_map_id == destination && next &&
                              next->entity_id == actor && next->arrival == landing;
        std::printf("Rift chain return %d: %d steps, map %d | %ls %ls\n", actor, route.path.step_count,
                    route.path.next_map_id, route.path.reason.c_str(), route.path.error.c_str());
        check(reached, "Rift chain return reaches the exact native interaction or exit and its landing");
        if (!reached) return;
        origin = {destination, landing};
    }
}

void audit_rift_ruins_chest()
{
    using baked_route::Cell;
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 156, 1);
    const Journey journey{156, {528, {1,15,11}}};
    constexpr int chain_room = 529;
    constexpr Cell chest_cell{0,26,3};
    constexpr Cell chest_approach{0,26,4};
    const auto* room = baked::submap_by_map_id(chain_room);
    const auto* object = room ? baked_nav::baked_by_entity_id(
        baked::grids(*room), 14, baked::ObjType::TreasureBox, chest_cell) : nullptr;
    check(object != nullptr, "the reported Ruins chest is present at its native location");
    if (!object) return;

    GuideTarget chest{{chain_room, chest_cell, false, {}, 0, 14, baked::object_identifier(*object)},
                      TargetKind::Interact};
    chest.goal.object_type = static_cast<int>(object->type);
    const auto spot = [](int map, Cell cell) {
        return GuideTarget{{map, cell}, TargetKind::Spot};
    };
    struct Crossing { int actor, map; Cell approach, arrival; int facing = -1; };
    const auto cross = [&](Arrival origin, const GuideTarget& target, Crossing step) {
        baked_nav::BrowseRoute browse;
        const auto route = follow_leg(journey, origin, receipts, {target}, {}, &browse);
        const auto& phases = route.path.walk_phases;
        const auto& transition = route.pending.incoming_transition;
        const bool reached = route.path.success && route.path.next_map_id == step.map &&
            transition && transition->entity_id == step.actor && transition->arrival == step.arrival &&
            route.pending.goal.map_id == target.goal.map_id && route.pending.goal.cell == target.goal.cell &&
            !phases.empty() && !phases.back().cells.empty() && phases.back().cells.back() == step.approach;
        std::printf("Rift Ruins chain %d from %d/%d,%d: next %d | %ls %ls\n", step.actor, origin.map,
                    origin.cell.x, origin.cell.y, route.path.next_map_id,
                    route.path.reason.c_str(), route.path.error.c_str());
        check(reached, "Ruins route reaches the native approach and keeps the selected destination");
        if (reached && step.facing >= 0) {
            const auto& phase = phases.back();
            const auto& confirm = phase.arrival_interaction;
            const Cell contact{0, transition->x, transition->y};
            const bool exact_confirm = phase.manual_after && phase.arrival_direction == step.facing && confirm &&
                confirm->continue_route && confirm->entity_id == step.actor && confirm->cell == contact &&
                confirm->object_type == static_cast<int>(baked::ObjType::Entity);
            if (!exact_confirm)
                std::printf("Ruins manual contact %d: facing %d/%d manual %d identity %d type %d\n",
                            step.actor, phase.arrival_direction, step.facing, phase.manual_after,
                            confirm ? confirm->entity_id : -1, confirm ? confirm->object_type : -1);
            check(exact_confirm,
                  "Ruins chain supplies an exact native Confirm and an onward route");
        }
        if (origin.map != step.map)
            check(browse.via_map_id == step.map && browse.reason.empty(),
                  "Ruins destination browse reports the reachable next room");
        else {
            const bool local = target.goal.map_id == origin.map;
            check(!browse.direct && browse.via_map_id == 0 &&
                  (local ? browse.same_floor_detour && browse.reason.empty() : browse.reason == L"Passage required"),
                  "Ruins destination browse gives a bearing or identifies the intervening passage");
        }
        return reached;
    };
    const auto walk_crossings = [&](Arrival origin, const GuideTarget& target, const auto& steps) {
        for (const auto& step : steps) {
            if (!cross(origin, target, step)) return false;
            origin = {step.map, step.arrival};
        }
        return true;
    };
    const std::array forward{
        Crossing{0, chain_room, {1,10,20}, {0,9,3}},
        Crossing{16, chain_room, {0,11,3}, {0,12,7}, 1},
        Crossing{19, chain_room, {0,11,10}, {0,10,15}, 3},
        Crossing{24, chain_room, {0,27,12}, chest_approach, 0}};
    const std::array backward{
        Crossing{0, chain_room, {1,10,20}, {0,21,3}},
        Crossing{21, chain_room, {0,20,4}, {0,19,12}, 3},
        Crossing{24, chain_room, {0,27,12}, chest_approach, 0}};
    if (!walk_crossings(journey.start, chest, forward)) return;
    if (!walk_crossings({530, {1,16,7}}, chest, backward)) return;

    const Arrival origin{chain_room, chest_approach};
    baked_nav::BrowseRoute browse;
    const auto final = follow_leg(journey, origin, receipts, {chest}, {}, &browse);
    check(browse.direct && final.path.success && final.path.next_map_id == 0 && final.path.step_count == 0 &&
          !final.path.walk_phases.empty() && final.path.walk_phases.back().arrival_direction == 0,
          "the chain lands in front of the selected chest and its interaction faces north");

    const auto exit = spot(528, {1,10,19});
    const std::array return_to_entry{
        Crossing{23, chain_room, chest_approach, {0,27,12}, 1},
        Crossing{17, chain_room, {0,10,15}, {0,11,10}, 0},
        Crossing{18, chain_room, {0,12,7}, {0,11,3}, 0},
        Crossing{8, 528, {0,9,2}, {1,10,19}}};
    if (!walk_crossings(origin, exit, return_to_entry)) return;
    cross({chain_room, {0,23,12}}, spot(chain_room, {0,24,4}),
          {25, chain_room, {0,23,12}, {0,24,4}, 0});
    cross({chain_room, {0,24,4}}, spot(chain_room, {0,23,12}),
          {22, chain_room, {0,24,4}, {0,23,12}, 3});
    cross({chain_room, {0,19,12}}, spot(chain_room, {0,20,4}),
          {20, chain_room, {0,19,12}, {0,20,4}, 0});
}

void audit_antlion_rescue()
{
    using baked_route::Cell;
    struct RescueStep { int actor, receipt; Cell contact; Cell ready; };
    constexpr std::array steps{
        RescueStep{65, 341, {1,14,15}, {1,14,15}}, // first approach to the rope
        RescueStep{21, 342, {1,15,12}, {1,15,13}}, // Faris lowers the rope
        RescueStep{18, 343, {1,15,12}, {1,15,13}}, // step back after the first climb
        RescueStep{19, 344, {1,15,12}, {1,16,12}}, // Faris and Boko move into place
        RescueStep{20, 132, {1,15,12}, {1,121,89}} // the exit restores Boko on the world map
    };
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 132, 1);
    const Journey journey{132, {408, {1,14,18}}}; // sc_e_0131_2 restores control here.
    auto origin = journey.start;
    const int base = static_cast<int>(ObjectiveId::Ff5Scenario);
    for (const auto& step : steps) {
        const auto stage = ff5_stage(receipts, origin.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + 132 &&
            stage.objective->map == 408 && stage.objective->contacts[0] == step.actor;
        check(selected, "each Death Valley receipt selects the current live rescue contact");
        if (!selected) return;
        if (step.actor == 21) {
            auto retired = *stage.objective;
            retired.contacts[0] = 65;
            const Arrival logged{408, {1,13,15}};
            const auto old_route = follow_leg(journey, logged, receipts, contacts(retired, logged.map));
            check(!old_route.path.success, "the old request after the approach tries a hidden actor");
            const auto new_route = follow_leg(journey, logged, receipts, contacts(*stage.objective, logged.map));
            check(new_route.path.success && !new_route.path.walk_phases.empty() &&
                  !new_route.path.walk_phases.back().cells.empty() &&
                  new_route.path.walk_phases.back().cells.back() == step.contact,
                  "the reported mid-rescue position has a route to the live rope scene");
        }
        const auto result = follow_leg(journey, origin, receipts, contacts(*stage.objective, origin.map));
        const auto& path = result.path;
        std::printf("Death Valley rescue %d from %d,%d: %d steps, map %d | %ls %ls\n",
                    step.actor, origin.cell.x, origin.cell.y, path.step_count, path.next_map_id,
                    path.reason.c_str(), path.error.c_str());
        const bool reached = path.success && !path.npc_approach && !path.walk_phases.empty() &&
            !path.walk_phases.back().cells.empty() && path.walk_phases.back().cells.back() == step.contact;
        check(reached, "the previous Death Valley scene leaves a physical approach to the active contact");
        if (!reached) return;
        receipts[step.receipt] = 1;
        origin.cell = step.ready;
    }
    // The last rope script passes through 407. The baked edge follows its
    // immediate continuation to the playable world arrival aboard Boko.
    const Arrival restored{19, origin.cell, 9};
    const auto& pit = baked::grids(*baked::submap_by_map_id(408)).objects;
    const auto transfer = std::find_if(pit.begin(), pit.end(), [&](const auto& object) {
        return object.type == baked::ObjType::Warp && object.entity_id() == 20 && object.a == restored.map;
    });
    const auto& world = baked::grids(*baked::submap_by_map_id(restored.map)).objects;
    check(transfer != pit.end() && std::any_of(world.begin(), world.end(), [&](const auto& landing) {
        return landing.type == baked::ObjType::PointIn && landing.a == transfer->b &&
            Cell{landing.layer, landing.tx, landing.ty} == restored.cell;
    }), "the final rescue uses the verified playable world transfer and landing");
    const auto next = ff5_stage(receipts, restored.map);
    const bool recovered = next.objective && static_cast<int>(next.objective->id) == base + 133;
    check(recovered, "the native return to the world selects the next destination");
    if (recovered) {
        const auto onward = follow_leg({133, restored}, restored, receipts, contacts(*next.objective, restored.map));
        const auto& phases = onward.path.walk_phases;
        std::printf("Death Valley world return: %d steps, contact %d | %ls %ls\n", onward.path.step_count,
                    onward.goal.entity_id, onward.path.reason.c_str(), onward.path.error.c_str());
        check(onward.path.success && onward.goal.entity_id == 700 && !phases.empty() && !phases.back().cells.empty() &&
              phases.back().cells.back() == onward.goal.cell,
              "the native world arrival reaches Ghido's mounted entrance");
    }
}

void audit_branches()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    const auto objective_for = [&](BranchId id, int map = 19) {
        const auto options = ff5_branches(receipts, map);
        const auto selected = std::find_if(options.begin(), options.end(),
                                           [id](const auto& option) { return option.id == id; });
        return selected == options.end() ? std::optional<Objective>{} : selected->stage.objective;
    };
    std::fill_n(receipts.begin(), 137, 1);
    check(objective_for(BranchId::Pyramid, 410).has_value() && !objective_for(BranchId::RescueLenna),
          "the Pyramid tablet has its own selection before the post-tablet rescue");
    receipts[137] = 1;
    check(objective_for(BranchId::RescueLenna).has_value() && !objective_for(BranchId::RecoverAirship),
          "only recovering the Pyramid tablet opens the Guardian Tree rescue");
    receipts[138] = 1;
    check(objective_for(BranchId::RecoverAirship).has_value() && !objective_for(BranchId::RescueCid),
          "the ship recovery has its own selection before the optional branches open");
    std::fill_n(receipts.begin(), 140, 1);
    BranchSelection selection;
    const auto initial = ff5_branches(receipts, 19);
    auto pick = selection.resolve(initial);
    check(pick.total == 6 && pick.ordinal == 1 && pick.branch_number == 0 &&
          selection.id == BranchId::Campaign && pick.branch && pick.branch->stage.objective &&
          pick.branch->stage.objective->id == kFf5RiftEntrance,
          "the main story heads for the Rift and the five optional choices remain available");
    pick = selection.resolve(initial, -1);
    check(pick.branch && pick.ordinal == 6 && pick.branch_number == 5 &&
          selection.id == BranchId::IstoryFalls && pick.branch->stage.objective &&
          static_cast<int>(pick.branch->stage.objective->id) == static_cast<int>(ObjectiveId::Ff5Scenario) + 141,
          "backward browse wraps to Istory and follows the earliest reachable prerequisite");
    check(objective_for(BranchId::ForkTower) == objective_for(BranchId::RescueCid) &&
          objective_for(BranchId::RescueCid) == objective_for(BranchId::IslandShrine),
          "Fork Tower and Cid have separate selections while they share the initial shrine approach");
    std::fill_n(receipts.begin(), 146, 1);
    const auto cid = objective_for(BranchId::RescueCid);
    check(cid && cid->map == 292 && !objective_for(BranchId::ForkTower) &&
          cid == objective_for(BranchId::GreatSeaTrench) && cid == objective_for(BranchId::IstoryFalls),
          "the tower completion retires its branch and makes Cid the next step for both tablets");

    std::fill_n(receipts.begin(), 147, 1);
    const auto upgraded = ff5_branches(receipts, 29);
    pick = selection.resolve(upgraded);
    check(pick.branch && selection.id == BranchId::IstoryFalls && pick.branch->stage.objective &&
          static_cast<int>(pick.branch->stage.objective->id) == static_cast<int>(ObjectiveId::Ff5Scenario) + 149,
          "the same branch skips the unfinished Trench when Cid has upgraded the airship");
    check(!objective_for(BranchId::RescueCid), "the native upgrade receipt retires the Cid destination");
    receipts[150] = 1;
    const auto finished = ff5_branches(receipts, 484);
    pick = selection.resolve(finished);
    check(pick.notice == L"Storyline destination complete" && selection.id == BranchId::Campaign,
          "finishing a selected tablet retires its branch and selects the campaign");

    check(walk_story({138, {410, {2,25,21}}, Arrival{19, {1,87,105}, 17}, {262}},
                     BranchId::RescueLenna), "the Guardian Tree choice reaches Lenna after the Pyramid tablet");
    check(walk_story({139, {19, {1,58,121}}, Arrival{19, {1,87,105}, 17}, {262}},
                     BranchId::RecoverAirship), "the airship choice boards the released ship after Lenna rejoins");
    check(walk_story({143, {442, {1,16,9}}, Arrival{19, {1,125,155}, 7}, {167,262,263,999}},
                     BranchId::ForkTower), "the independent tower choice leaves the shrine and takes the native entrance");
    check(walk_story({146, {19, {1,206,202}}, Arrival{19, {1,206,201}, 7}, {999,1000}},
                     BranchId::RescueCid), "the independent Cid choice uses the native Catapult entrance after Fork Tower");
    check(walk_story({153, {19, {1,174,46}, 7}, {}, {999}, 142}, BranchId::Campaign),
          "the main story reaches the Rift flight trigger without the shrine tablet");
    check(walk_story({144, {444, {2,19,46}}, {}, {228,231,234,237}}, BranchId::Campaign),
          "switching to the main story during the split guides through the required tower exit");
    check(walk_story({149, {29, kFf5TrenchDive, 13}, {}, {999,1000}, 148}, BranchId::IstoryFalls),
          "Istory is directly reachable underwater before the Great Sea Trench tablet");
    check(walk_story({147, {29, kFf5IstorySurfacing, 13}, {}, {149,150,999,1000}}, BranchId::GreatSeaTrench),
          "the Great Sea Trench remains reachable underwater after Istory");
    check(walk_story({147, {484, {0,12,33}}, Arrival{29,kFf5IstorySurfacing,13}, {149,150,265,999}},
                     BranchId::GreatSeaTrench), "the Trench branch leaves the Istory tablet room by its actual return");
    check(walk_story({153, {474, {1,10,15}}, Arrival{29,kFf5TrenchDive,13}, {264,999,1000}, 150,
                      false, {1,0,1}}, BranchId::Campaign), "the main story can leave the Trench while Istory is unfinished");
}

void audit_merged(int receipt)
{
    if (receipt == 0) audit_branches();
    if (receipt == 0 || receipt == 156) {
        audit_rift_chain_return();
        audit_rift_ruins_chest();
    }
    if (receipt == 0 || receipt == 132) audit_antlion_rescue();
    if (receipt == 0 || receipt == 134) {
        Ff5Receipts receipts;
        receipts.fill(0);
        std::fill_n(receipts.begin(), 134, 1);
        const Arrival roof{274, {2,12,9}};
        const auto stage = ff5_stage(receipts, roof.map);
        if (stage.objective) {
            const auto old_route = follow_leg({134, roof}, roof, receipts, contacts(*stage.objective, 19));
            check(!old_route.path.success, "the roof cannot use the old direct world target");
            const auto exit = contacts(*stage.objective, roof.map);
            check(exit.size() == 1 && exit.front().goal.map_id == 272 && exit.front().goal.entity_id == 24,
                  "the Library roof uses its actual scripted exit before the world route");
        } else {
            check(false, "the Library roof retains the next Storyline objective");
        }
    }
    const Journey chapter[] = {
        {127, {19, {1,183,137}}, {}, {}, 126},   // after the world's native merge
        {127, {73, {1,19,10}}},                 // after Tycoon's welcome scene
        {129, {70, {1,35,20}}, {}, {}, 128},     // the scripted step after talking to Krile
        {129, {73, {1,20,16}}, {}, {}, 128},     // return through the east side door
        {129, {73, {1,14,24}}},                 // morning in Tycoon
        {130, {19, {1,184,133}}},               // after the bridge conversation
        {131, {19, {1,165,116}, 9}},            // Boko has been mounted
        {131, {19, {1,121,89}, 9}},             // last mounted approach to the valley
        {131, {407, {1,17,9}}},                 // the north entrance to the valley
        {133, {19, {1,121,89}, 9}},             // after Faris rescues the party
        {133, {368, {1,17,23}}},                // Ghido's outer cave
        {133, {630, {1,10,37}}},                // entry to Ghido's cave
        {134, {273, {1,10,15}}},                // after Ghido's library scene
        {134, {274, {2,14,9}}},                 // roof stair landing
        {134, {274, {2,12,9}}},                 // near the scholar on the roof
        {134, {19, {1,79,120}}},                // Library's merged-world exit
        {134, {409, {1,33,18}}},                // east entrance to the Guardian Tree
        {136, {409, {1,19,18}}, {}, {}, 135},    // after the tree's world history scene
        {136, {19, {1,54,121}}, {}, {}, 135},   // west exit of the Guardian Tree
        {136, {19, {1,50,121}}},                // quicksand stops
        {137, {410, {2,25,48}}, {}, {}, 0, true}, // pass to the Pyramid route fixture
        {138, {410, {2,25,21}}, Arrival{19, {1,87,105}, 17}, {262}}, // first tablet and native ship release
        {138, {409, {1,6,14}}, {}, {262}},       // return to the tree from its western side
        {139, {19, {1,58,121}}, Arrival{19, {1,87,105}, 17}, {262}}, // Lenna rejoins at the Guardian Tree
        {141, {19, {1,174,46}, 7}, {}, {262,999}}, // the recovered airship takes flight
        {141, {427, {1,8,13}}, {}, {262,999}},  // Island Shrine entrance
        {142, {427, {1,8,13}}, {}, {262,999}},  // after the Shrine guardian
        {142, {427, {1,8,11}}, {}, {240,262,439,999}}, // Shrine door and collision opening
        {142, {428, {1,22,33}}, {}, {240,262,439,999}}, // native landing inside the Shrine door
        {142, {429, {1,6,7}}, {}, {240,262,439,999}}, // the first vent's doorway
        {142, {430, {1,7,7}}, {}, {240,262,439,999}}, // first lever
        {142, {430, {1,7,7}}, {}, {167,168,240,439}}, // second lever left on
        {142, {430, {1,7,7}}, {}, {167,240,439,999}}, // selected vent to the onward branch
        {142, {433, {1,11,12}}, {}, {167,240,439,999}}, // native vent landing
        {142, {434, {0,7,14}}, {}, {167,240,439,999}}, // continue to the tablet
        {143, {442, {1,16,9}}, Arrival{19, {1,125,155}, 7}, {167,262,263,999}}, // second tablet
        {143, {19, {1,132,155}}, Arrival{19, {1,125,155}, 7}, {262,263,988,999}}, // recover the Shrine approach's aircraft
        {143, {19, {1,125,155}, 7}, {}, {262,263,988,999}}, // aboard the recovered airship
        {143, {19, {1,206,202}}, Arrival{19, {1,206,202}, 7}, {262,263,988,999}}, // landed near the entrance
        {143, {443, {1,13,22}}}, // native party split
        {144, {444, {2,19,46}}, {}, {228,231,234,237}}, // first playable split party
        {145, {453, {2,27,46}}, {}, {228,231,234,237}}, // entry to the second tower
        {145, {452, {1,10,12}}, {}, {228,231,234,237}}, // final spell
        {146, {19, {1,206,202}}, Arrival{19, {1,206,201}, 7}, {999,1000}}, // tower disappears
        {147, {19, {1,206,200}, 19}, {}, {999,1000}}, // Cid's airship upgrade
        {147, {19, kFf5TrenchDive, 18}, {}, {999,1000}}, // native water landing
        {147, {29, kFf5TrenchDive, 13}, {}, {999,1000}}, // native dive arrival
        {147, {624, {1,7,9}}, {}, {999,1000}}, // from the submarine vestibule
        {147, {462, {2,11,5}}, {}, {999,1000}}, // first playable Trench entrance
        {148, {462, {2,16,23}}, {}, {999,1000}}, // Great Sea Trench guardian falls
        {148, {463, {2,5,13}}, {}, {999,1000}},  // after the first Trench stair
        {148, {464, {1,5,5}}, {}, {999,1000}},   // onward from the second stair
        {148, {465, {2,11,8}}, {}, {999,1000}},  // the ordinary first corridor control
        {148, {465, {2,11,11}}, {}, {999,1000}, 0, false, {0,0,1}}, // first corridor control opens the route
        {149, {474, {1,10,15}}, {}, {264,999,1000}}, // third tablet
        {149, {473, {2,17,4}}, {}, {195,264,999,1000}, 0, false, {1,0,1}}, // chest and skull passage remain open
        {149, {472, {1,15,6}}, {}, {195,264,999,1000}, 0, false, {1,0,1}}, // return through the Trench stairs
        {149, {468, {2,39,22}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {467, {1,26,16}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {466, {2,24,27}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {465, {2,22,5}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {464, {1,5,12}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {463, {2,42,22}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {462, {2,16,22}}, {}, {195,264,999,1000}, 0, false, {1,0,1}},
        {149, {624, {1,7,6}}, {}, {195,264,999,1000}},
        {149, {29, {1,232,168}, 13}, {}, {264,999,1000}}, // from the Trench back into the submarine
        {149, {475, {1,10,6}}, {}, {264,999,1000}}, // seabed cave leads to the shore
        {150, {476, {1,21,40}}, {}, {264,999,1000}}, // Istory entrance guardian falls
        {150, {476, {1,21,35}}, {}, {264,293,999,1000}}, // seal opens behind the guardian
        {150, {476, {1,17,29}}, {}, {264,293,999,1000}}, // the main current crosses to the west bank
        {150, {477, {1,10,15}}, {}, {264,293,999,1000}}, // upper hall entrance
        {150, {478, {0,24,2}}, {}, {264,293,999,1000}}, // actual left waterfall entrance
        {150, {479, {1,31,13}}, {}, {264,293,999,1000}}, // after the upper waterfall exit
        {150, {483, {1,13,15}}, {}, {264,293,999,1000}}, // reach the last spike-room control
        {150, {483, {1,4,19}}, {}, {293,404,999,1000}}, // the exit drop opens
        {150, {484, {1,12,36}}, {}, {293,404,999,1000}}, // lower cavern after the drop
        {153, {484, {0,12,33}}, Arrival{19, {1,57,44}, 19}, {265,999,1000}, 151}, // fourth tablet, before the optional battle
        {153, {19, {1,57,44}}, Arrival{29, kFf5IstorySurfacing, 13}, {265,999,1000}}, // airship still below the sea
        {153, {475, {1,19,12}}, Arrival{29, kFf5IstorySurfacing, 13}, {265,999,1000}}, // retrace into the seabed cave
        {153, {620, {1,7,6}}, Arrival{29, kFf5IstorySurfacing, 13}, {265,999,1000}}, // submarine interaction
        {153, {29, kFf5IstorySurfacing, 13}, {}, {265,999,1000}}, // surface in open water
        {153, {19, kFf5IstorySurfacing, 18}, {}, {265,999,1000}}, // take off and enter the Rift
        {154, {606, {1,13,4}}, {}, {978,999,1000}}, // entering the Rift
        {156, {525, {1,53,14}}},                // after the greeting in the Rift desert
        {156, {526, {1,4,8}}},                  // after the Rift desert exit
        {156, {527, {1,4,6}}},                  // after the chain descent
        {156, {531, {1,4,8}}},                  // the native ascent chain
        {156, {532, {1,4,7}}},                  // above the chain
        {156, {543, {1,9,40}}},                 // first approach in the Rift forest
        {156, {543, {1,51,42}}, {}, {}, 0, false, {}, true}, // after the tree interaction
        {156, {543, {1,52,43}}, {}, {413}, 0, false, {}, true}, // Calofisteri opens the forest exit
        {156, {544, {1,3,6}}, {}, {413}},        // continue from the native forest exit
        {157, {551, {1,6,7}}, {}, {206}},       // after Apanda
        {158, {560, {1,7,8}}, {}, {206}},       // after Catastrophe's scene
        {158, {553, {1,22,50}}, {}, {206}},     // return to the Rift castle exterior
        {158, {563, {1,5,6}}, {}, {206}},       // royal chamber approach
        {159, {563, {1,10,5}}, {}, {206}},      // after Halicarnassus
        {159, {564, {1,4,8}}, {}, {206}},       // corridor leading to the second roof copy
        {159, {652, {1,22,34}}, {}, {206}},     // arrive on Twintania's actual roof
        {161, {553, {1,22,30}}, {}, {206}, 160}, // Twintania, before the final area
        {161, {652, {1,22,30}}, {}, {206}, 160}, // same throne-route roof after Twintania
        {161, {565, {2,22,19}}, {}, {206}},    // Gilgamesh releases the portal
    };
    audit_journeys(chapter, receipt);
    if (receipt == 0 || receipt == 161) {
        Ff5Receipts ending;
        ending.fill(0);
        std::fill_n(ending.begin(), 162, 1);
        const auto stage = ff5_stage(ending, 569);
        check(stage.complete && !stage.objective, "the final native battle receipt completes Storyline");
    }
}
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 2) return 2;
    const bool merged = argc == 2 && std::string_view(argv[1]) == "merged";
    const int receipt = argc == 2 && !merged ? std::atoi(argv[1]) : 0;
    if (argc == 2 && !merged && (receipt < 103 || receipt > 161 || receipt == 126)) return 2;
    const auto read = [](const char* path) {
        std::ifstream stream(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    const auto maps = read("data/ff5/maps.bin");
    if (!baked::load(maps.data(), maps.size()) ||
        !json::parse(read("data/ff5/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(merged || receipt >= 127 ? audit_merged : audit_following_bal, receipt);
    worker.join();
    if (!merged && receipt == 0)
        check(fixture::completed.size() == 6, "the six Surgate approaches reach owner-side readout checks");
    for (auto& publish : fixture::completed) publish();
    std::printf("FFV %s: %d production route legs, %d unresolved contacts\n",
                merged || receipt >= 127 ? "merged world" : "after Bal",
                exdeath_routes::legs, exdeath_routes::failures);
    std::printf("FFV route worker: %d owner-only calls\n", fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
