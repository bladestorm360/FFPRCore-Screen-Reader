// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"
#include "../src/core/fieldnav/autowalk_route.h"
#include "ff6_navigation_arrivals.h"
#include <chrono>
#include <set>
#include <tuple>

namespace {
using namespace field;
using namespace field::storyline;
using baked_route::Cell;
bool print_navigation_states = false;

struct Arrival {
    int map;
    Cell cell;
    int vehicle = 1;
    std::optional<int> local1 = {};
    bool factory_conveyor_active = false;
    std::optional<Cell> parked_blackjack = {};
    bool tomb_turtle_crossed = false;
    std::optional<Cell> parked_falcon = {};
    bool owns_blackjack = false;
};

map_state::Flags scene_state(const Ff6Receipts& receipts, const Arrival& origin)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.treasure.fill(0);
    if (origin.owns_blackjack) flags.treasure[903] = 1;
    flags.area.fill(0);
    flags.local.fill(0);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    if (receipts[0] == 1) flags.scenario[3 * 256 + 132] = 1; // Narshe's opening script sets this field marker.
    if (receipts[24] == 1) flags.scenario[3 * 256 + 206] = 1; // The Figaro escape sets this field marker.
    if (receipts[123] == 1 && origin.map == 372) flags.scenario[3 * 256 + 168] = 1;
    if (receipts[125] == 1 && receipts[126] == 0) flags.scenario[3 * 256 + 171] = 1;
    if (receipts[126] == 1 && receipts[135] == 0) flags.party_gau = true;
    if (receipts[521] == 1 && origin.map == 96) flags.scenario[3 * 256 + 142] = 1;
    if (receipts[178] == 1) flags.scenario[3 * 256 + 148] = 1;
    if (receipts[226] == 1) flags.scenario[3 * 256 + 149] = 1;
    if (receipts[297] == 1) flags.scenario[950] = 1;
    if (receipts[306] == 1) flags.scenario[973] = 1;
    if (receipts[353] == 1) flags.scenario[904] = 1;
    if (receipts[372] == 1 || receipts[373] == 1) flags.scenario[926] = 1;
    if (receipts[336] == 1) {
        flags.scenario[901] = receipts[337] == 0;
        flags.scenario[902] = receipts[337] == 1;
    }
    if (origin.tomb_turtle_crossed && origin.map >= 456 && origin.map <= 468) flags.area[1] = 1;
    if (receipts[207] == 1 && receipts[225] == 0) {
        flags.party_terra = true;
        flags.active_party_members = 3;
    }
    if (origin.local1) flags.local[1] = *origin.local1;
    if (origin.map >= 305 && origin.map <= 311 && receipts[373] == 1 && receipts[378] == 0)
        flags.area[1] = origin.local1.value_or(0);
    if (receipts[391] == 1) flags.party_relm = true;
    flags.current_map_id = origin.map;
    if (const auto* room = baked::submap_by_map_id(origin.map)) {
        const auto* row = fixture::records.get(baked::name_of(*room));
        const auto* area = row ? row->get(L"area_id") : nullptr;
        if (area) flags.current_area_id = static_cast<int>(area->n);
    }
    return flags;
}

std::optional<Arrival> replay(const Ff6Receipts& receipts, Arrival origin, const Objective& objective,
                              std::span<const int> absent_zozo_npcs = {}, int guide_arrival = 0,
                              bool observe_crossings = false)
{
    std::set<std::tuple<int,int,int,int,bool>> visited;
    baked_nav::Pending pending;
    for (int count = 0; count < 24; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y,
                             origin.factory_conveyor_active).second) return {};
        const auto state = scene_state(receipts, origin);
        const auto targets = contacts(objective, origin.map);
        if (targets.empty() || !baked::submap_by_map_id(origin.map)) return {};
        baked_nav::Planned leg;
        const auto started = std::chrono::steady_clock::now();
        for (const auto& target : targets) {
            exdeath_routes::RouteObservations observations;
            observations.pending = &pending;
            if ((origin.map == 1 || origin.map == 119) && origin.parked_blackjack)
                observations.additional_vehicle = exdeath_routes::ParkedVehicle{4, 1, *origin.parked_blackjack};
            if (origin.parked_falcon)
                observations.additional_vehicle = exdeath_routes::ParkedVehicle{5, 2, *origin.parked_falcon};
            // These three actors walk in from their staging cells during
            // the preceding event. Capture their displayed blocking poses.
            static constexpr std::array imperial_party{
                std::pair{277, Cell{1,29,27}}, std::pair{278, Cell{1,27,27}},
                std::pair{279, Cell{1,28,28}}
            };
            if (origin.map == 21 && receipts[17] == 1 && receipts[20] == 0)
                observations.npc_positions = imperial_party;
            if (origin.map == 395) observations.absent_npcs = absent_zozo_npcs;
            std::optional<Cell> observed_target;
            if (origin.map == 398 && target.goal.entity_id == 14 && receipts[184] == 1)
                observed_target = Cell{1,12,9};
            if (origin.map == 1 && target.goal.entity_id == 216 && receipts[282] == 1 && receipts[284] == 0)
                observed_target = Cell{1,249,127};
            static constexpr std::array conveyor_blockers{42, 43, 60, 63};
            const std::span<const int> hidden_entities = origin.factory_conveyor_active ?
                std::span<const int>(conveyor_blockers) : std::span<const int>{};
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind,
                                        false, origin.vehicle, {}, observed_target, {}, {}, 4, hidden_entities, observations);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%s from %d/L%d,%d,%d -> %d in %d steps | %s %s\n",
                    text::to_utf8(objective.label).c_str(), origin.map, origin.cell.layer,
                    origin.cell.x, origin.cell.y, path.next_map_id, path.step_count,
                    text::to_utf8(path.reason).c_str(), text::to_utf8(path.error).c_str());
        if (observe_crossings) {
            const std::chrono::duration<double,std::milli> elapsed = std::chrono::steady_clock::now() - started;
            std::printf("  Storyline planner %.3f ms\n", elapsed.count());
        }
        if (!path.success || path.required_trap || path.walk_phases.empty()) return {};
        if (print_navigation_states) ff6_navigation_check::write_arrival(origin.cell,origin.vehicle,state);
        if (origin.factory_conveyor_active) {
            for (const auto& phase : path.walk_phases) {
                for (size_t index = 1; index < phase.cells.size(); ++index) {
                    const auto from = phase.cells[index - 1];
                    const bool on_belt = from.layer == 1 && ((from.x == 23 && (from.y == 17 || from.y == 18)) ||
                        (from.y == 17 && from.x >= 29 && from.x <= 39));
                    if (on_belt && phase.cells[index] != Cell{1,from.x + 1,from.y}) {
                        std::printf("  attempted to leave the eastbound conveyor from L%d,%d,%d in another direction\n",
                                    from.layer, from.x, from.y);
                        return {};
                    }
                }
            }
        }
        const auto& final = path.walk_phases.back();
        if (final.cells.empty() || final.wait_for_npc) return {};
        const auto at = final.cells.back();
        using VehicleAction = route_progress::VehicleAction;
        if (origin.map == 1 && origin.vehicle == 4) {
            const auto landing = std::find_if(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                return phase.vehicle_before == VehicleAction::BackLand && phase.transportation_id == 4;
            });
            if (landing != path.walk_phases.end()) {
                if (!landing->action_cell || landing->movement_transportation_id != 0) return {};
                origin.parked_blackjack = *landing->action_cell;
            }
        }
        if (origin.map == 1 && origin.vehicle == 1 && origin.parked_blackjack) {
            const auto aboard = std::find_if(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                return phase.vehicle_before == VehicleAction::None && phase.transportation_id == 4 &&
                    phase.movement_transportation_id == 4 && phase.action_cell && !phase.action_before.empty();
            });
            if (aboard != path.walk_phases.end()) {
                // Boarding on the world map runs BJinboard and its deck
                // continuation. Replan once that actual field is ready.
                if (aboard == path.walk_phases.begin() || std::prev(aboard)->cells.empty() ||
                    std::prev(aboard)->cells.back() != *aboard->action_cell) return {};
                const auto* world = baked::submap_by_map_id(1);
                const auto heading = baked_route::step_direction(*aboard->action_cell, *origin.parked_blackjack,
                                                                  world->width, world->height);
                if (*aboard->action_cell != *origin.parked_blackjack && heading != aboard->vehicle_direction) return {};
                std::printf("  board the parked Blackjack, native deck arrival L2,14,6\n");
                pending = leg.pending;
                origin.map = 119;
                origin.cell = {2,14,6};
                continue;
            }
        }
        if (origin.vehicle == 3 && leg.goal.map_id == 328 && origin.map == 1) {
            const auto dismount = std::find_if(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                return phase.vehicle_before == route_progress::VehicleAction::ConfirmLand &&
                    phase.transportation_id == 3 && phase.action_cell && phase.movement_transportation_id == 0;
            });
            if (dismount == path.walk_phases.end() || final.movement_transportation_id != 0) return {};
        }
        if (final.movement_transportation_id >= 0) origin.vehicle = std::max(1, final.movement_transportation_id);
        if (!path.next_map_id) {
            if (baked::submap_by_map_id(origin.map) != baked::submap_by_map_id(leg.goal.map_id)) return {};
            const auto& action = final.arrival_interaction;
            std::printf("  contact %d at L%d,%d,%d, approach L%d,%d,%d, interaction %d\n",
                        leg.goal.entity_id, leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y,
                        at.layer, at.x, at.y, action ? action->entity_id : -1);
            if (origin.map == 397 && !origin.factory_conveyor_active && action && action->continue_route &&
                final.field_action_script == L"sc_e_0389" && (action->entity_id == 42 || action->entity_id == 43)) {
                // The selected native interaction hides both controls and
                // both collision actors and starts the two eastbound belts.
                origin.cell = at;
                origin.factory_conveyor_active = true;
                pending = leg.pending;
                std::printf("  native conveyor control %d, retain contact %d\n", action->entity_id, pending.goal.entity_id);
                if (!pending.valid || pending.goal.map_id != 397 || pending.goal.entity_id != leg.goal.entity_id)
                    return {};
                continue;
            }
            if (objective.kind == TargetKind::Interact) {
                if (!action || action->entity_id != leg.goal.entity_id || action->cell != leg.goal.cell ||
                    action->object_type != int(objective.object_type)) return {};
                const int receipt = int(objective.id) - int(ObjectiveId::Ff6Scenario);
                if (origin.map == 350 && receipt >= 91 && receipt <= 93) {
                    // Cyan accepts an interaction from every side, but his
                    // west-facing player branch exits or plays an extra scene.
                    // The other cardinal approaches dispatch the next battle.
                    const int direction = baked_route::direction_towards(at, action->cell);
                    if (at.layer != action->cell.layer ||
                        std::abs(at.x - action->cell.x) + std::abs(at.y - action->cell.y) != 1 ||
                        direction < 0 || direction == 3 || final.arrival_direction != direction) {
                        std::printf("  Cyan encounter %d took the non-advancing approach, facing %d\n",
                                    receipt, direction);
                        return {};
                    }
                }
            } else if (at != leg.goal.cell && (!action || action->entity_id != leg.goal.entity_id)) {
                const auto* room = baked::submap_by_map_id(origin.map);
                const auto& actors = baked::grids(*room).objects;
                const auto footprint = std::find_if(actors.begin(), actors.end(), [&](const auto& actor) {
                    return actor.entity_id() == leg.goal.entity_id && actor.type == objective.object_type &&
                        actor.layer == at.layer && actor.contains(at.x, at.y) &&
                        baked::object_identifier(actor) == leg.goal.raw_name;
                });
                if (footprint == actors.end()) return {};
            }
            origin.cell = at;
            return origin;
        }
        const auto& transfer = leg.pending.incoming_transition;
        if (!transfer || transfer->random_transfer || transfer->destination != path.next_map_id || at != transfer->entry)
            return {};
        if (observe_crossings && transfer->destination == 20) return {};
        if (origin.map == 17 && objective.map == 23 && objective.contacts[0] == 1 &&
            (transfer->entity_id != 3 || transfer->destination != 3 || transfer->arrival != Cell{2,49,14})) return {};
        if (objective.map == 162 && objective.contacts[0] == 19 && origin.map == 14 &&
            (transfer->entity_id != 1 || transfer->destination != 3 || transfer->arrival != Cell{1,18,24})) return {};
        if (objective.map == 162 && objective.contacts[0] == 19 && origin.map == 3 &&
            (transfer->entity_id != 329 || transfer->destination != 1 || transfer->arrival != Cell{1,84,34})) return {};
        if (origin.map == 21 && receipts[142] == 1 && transfer->destination == 1 &&
            transfer->arrival != Cell{1,31,49}) return {};
        if (objective.map == 263 && origin.map == 248 && receipts[297] == 1 &&
            (transfer->destination != 247 || transfer->entity_id != 0 ||
             (transfer->arrival != Cell{1,28,40} && transfer->arrival != Cell{1,28,31}))) return {};
        if (objective.map == 263 && origin.map == 247 && receipts[337] == 1 &&
            (transfer->destination != 2 || transfer->arrival != Cell{1,53,59})) return {};
        if (origin.map == 124 && receipts[226] == 1 && receipts[282] == 0 && transfer->destination == 1 &&
            (transfer->entity_id != 1 || transfer->arrival != Cell{1,83,239})) return {};
        if (origin.owns_blackjack && objective.map == 162 && origin.map >= 120 && origin.map <= 124) {
            constexpr std::array next_floor{119, 120, 121, 122, 121};
            if (transfer->destination != next_floor[static_cast<size_t>(origin.map - 120)] || final.manual_after ||
                !leg.pending.valid || leg.pending.goal.map_id != 162 || leg.pending.goal.entity_id != 19 ||
                leg.pending.goal.entry_point != 1) return {};
        }
        if (origin.map == 119 && transfer->entity_id == 9 && transfer->destination == 1) {
            // Native takeoff uses the actual ship pose for an owned Blackjack.
            // The first guest departure instead has its own scripted arrival.
            const auto expected = origin.owns_blackjack ? origin.parked_blackjack : std::optional<Cell>(Cell{1,22,93});
            if (transfer->arrival != expected || !final.manual_after || !final.native_interaction_prompt ||
                !final.action_after.empty()) return {};
            if (origin.owns_blackjack && (!leg.pending.valid || leg.pending.goal.map_id != 162 ||
                leg.pending.goal.entity_id != 19 || leg.pending.goal.entry_point != 1)) return {};
            origin.vehicle = 4;
        }
        if (origin.map == 463 && transfer->destination == 463) {
            if (transfer->entity_id == 22 || transfer->entity_id == 23) origin.tomb_turtle_crossed = true;
            if (transfer->entity_id == 20) origin.tomb_turtle_crossed = false;
        }
        if (leg.goal.entry_point > 0 && (leg.pending.goal.entity_id != leg.goal.entity_id ||
            leg.pending.goal.entry_point != leg.goal.entry_point || leg.pending.kind != leg.kind)) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id, transfer->arrival.layer,
                    transfer->arrival.x, transfer->arrival.y);
        pending = leg.pending;
        baked_nav::g_pending = &pending;
        if (observe_crossings || (final.manual_after && transfer->destination == origin.map))
            baked_nav::note_trap_start(origin.map, transfer->entry);
        baked_nav::record_map_arrival(transfer->destination, transfer->arrival);
        baked_nav::g_pending = nullptr;
        if (origin.map != transfer->destination) origin.factory_conveyor_active = false;
        origin.map = transfer->destination;
        origin.cell = transfer->arrival;
        origin.local1.reset();
        if (origin.map == guide_arrival && ff6_stage(receipts, origin.map).local_guide) return origin;
    }
    return {};
}

void narshe_cliff_departure(Ff6Receipts receipts, const Arrival& after_meeting)
{
    // Replay the optional chase receipts after the actual campaign hands back
    // from the elders' meeting. Keep the same world and vehicle snapshot.
    for (int receipt = 208; receipt <= 215; ++receipt) receipts[receipt] = 1;
    const auto objective = ff6_stage(receipts, 20).objective;
    exdeath_routes::check(objective && objective->map == 162 && objective->contacts[0] == 19,
                         "the post-Mog main objective is the Imperial Observation Post");
    if (!objective) return;
    for (Arrival start : {Arrival{20,{1,20,17}}, Arrival{19,{1,20,2}}}) {
        start.parked_blackjack = after_meeting.parked_blackjack;
        const auto reached = replay(receipts, start, *objective, {}, 0, true);
        exdeath_routes::check(reached && reached->map == 162,
                             "the active Storyline route leaves the cliffs and reaches the post with crossing history intact");
    }
}

void blackjack_autowalk_from_narshe()
{
    using namespace ffpr::fieldnav::autowalk;
    using exdeath_routes::check;
    Ff6Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(),208,std::optional{1});
    const auto objective = ff6_stage(receipts,1).objective;
    const auto* world = baked::submap_by_map_id(1);
    const auto* blackjack = baked::transport(4);
    check(objective && objective->map == 162 && world && blackjack,
          "the flown Storyline objective after Narshe is the Observation Post");
    if (!objective || !world || !blackjack) return;
    const auto targets = contacts(*objective,1);
    if (targets.empty()) { check(false,"the active objective yields its native approach"); return; }

    for (const Cell start : {Cell{1,84,34},Cell{1,85,34}}) {
        const auto flags = scene_state(receipts,Arrival{1,start,4});
        baked_nav::Planned planned;
        const auto began = std::chrono::steady_clock::now();
        std::thread worker([&] {
            planned = exdeath_routes::route(1,start,flags,targets.front().goal,targets.front().kind,false,4);
        });
        worker.join();
        const std::chrono::duration<double,std::milli> elapsed = std::chrono::steady_clock::now()-began;
        const auto& path = planned.path;
        std::printf("Blackjack Storyline from %d,%d: %.3f ms, %d steps, next %d\n",
                    start.x,start.y,elapsed.count(),path.step_count,path.next_map_id);
        const bool flies = path.success && path.next_map_id == 162 && path.walk_phases.size() == 2 &&
            path.walk_phases.front().movement_transportation_id == 4 &&
            path.walk_phases.front().cells.size() >= 2 && !path.walk_phases.back().cells.empty() &&
            path.walk_phases.back().vehicle_before == VehicleAction::BackLand;
        check(flies,"the normal Storyline plan has a Blackjack flight and native landing");
        if (!flies) continue;
        const auto& flight = path.walk_phases.front().cells;
        const auto& approach = path.walk_phases.back().cells;
        const auto& transfer = planned.pending.incoming_transition;
        Route route;
        route.set(path.walk_phases,path.map_width,path.map_height,path.wraps,path.loop_axes);
        fixture::current_map = 1;
        fixture::capture_ready = fixture::probe_walk_edge = true;
        fixture::captured_map_state = flags;
        fixture::observed_vehicle = {true,4,blackjack->type,{}};
        auto* player = field::player();
        const auto follows = [&](const std::vector<Cell>& tiles) {
            for (size_t i = 1; i < tiles.size(); ++i) {
                const auto from = tiles[i-1];
                fixture::current_position = baked_nav::world_of_cell(*world,from);
                const auto step = route.next(from);
                if (step.result != Result::Move || step.next != tiles[i] ||
                    !baked_nav::walk_edge(nullptr,player,from,step.next,step.goal_edge,step.vehicle_action,step.transportation_id)) {
                    std::printf("Blackjack rejected edge %zu from %d,%d to %d,%d\n",i,from.x,from.y,tiles[i].x,tiles[i].y);
                    return false;
                }
            }
            return true;
        };
        const bool flight_ok = follows(flight);
        fixture::current_position = baked_nav::world_of_cell(*world,flight.front());
        fixture::walk_edge_allowed = false;
        check(!baked_nav::walk_edge(nullptr,player,flight.front(),flight[1],false),
              "a real native motion veto still stops an otherwise legal flight edge");
        fixture::walk_edge_allowed = true;
        if (flight_ok) {
            check(route.next(flight.back()).vehicle_action == VehicleAction::BackLand,
                  "the follower invokes the normal Back landing at the planned tile");
            route.complete_vehicle_action();
            fixture::observed_vehicle = {true,1,baked::transport(1)->type,{}};
            check(transfer && transfer->destination == 162 && transfer->entry == approach.back() && follows(approach),
                  "after landing the follower walks into the real Observation Post entrance");
        } else check(false,"every planned Blackjack flight edge passes the live Autowalk edge check");
        fixture::capture_ready = fixture::probe_walk_edge = false;
        fixture::current_map = 0;
        fixture::observed_vehicle = {};
    }
}

void blackjack_cabins_and_observation_post()
{
    using exdeath_routes::check;
    Ff6Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(),208,std::optional{1});
    const auto stage = ff6_stage(receipts, 162);
    check(stage.objective && stage.objective->map == 162 && !stage.local_guide,
        "inside the Observation Post, Storyline dispatches its normal route instead of an absent guide");
    if (!stage.objective) return;
    for (auto start : {Arrival{124,{1,7,10}}, Arrival{120,{2,38,18}}, Arrival{119,{2,19,6}}}) {
        start.owns_blackjack = true;
        start.parked_blackjack = Cell{1,84,34};
        const auto reached = replay(receipts, start, *stage.objective, {}, 0, true);
        check(reached && reached->map == 162,
            "the active objective goes through native Blackjack doors and helm, lands and reaches the post event");
    }
    const Arrival post{162,{1,6,17}};
    auto reached = replay(receipts, post, *stage.objective);
    check(reached && reached->map == 162 && reached->cell != post.cell,
        "Storyline from the reported post entrance reaches the actual scene contact");
    const auto targets = contacts(*stage.objective, post.map);
    if (targets.empty()) return;
    for (int condition = 0; condition < 3; ++condition) {
        auto state = scene_state(receipts, post);
        if (condition == 0) state.party_terra = false;
        if (condition == 1) state.active_party_members = 1;
        if (condition == 2) state.party_terra.reset();
        const auto& target = targets.front();
        const auto leg = exdeath_routes::route(post.map, post.cell, state, target.goal, target.kind);
        const auto* expected = condition == 2 ? L"Story guidance is waiting for current game state.":
            L"Bring Terra and at least one other character in the active party.";
        check(!leg.path.success && leg.path.reason == expected,
            "an absent, solo or unknown party receives the verified local prerequisite instead of a path");
    }
}

struct Chapter {
    int receipt;
    int map;
    int actor;
    std::optional<Arrival> scene_end;
};

bool advance(Ff6Receipts& receipts, Arrival& origin, const Chapter& chapter)
{
    const auto goal = ff6_stage(receipts, origin.map, {}, origin.local1).objective;
    const bool matches = goal && goal->map == chapter.map && goal->contacts[0] == chapter.actor &&
        int(goal->id) - int(ObjectiveId::Ff6Scenario) == chapter.receipt;
    if (!matches) {
        std::printf("  receipt %d expects map %d actor %d, stage supplies %d/%d\n", chapter.receipt,
                    chapter.map, chapter.actor, goal ? goal->map : 0, goal ? goal->contacts[0] : -1);
        return false;
    }
    static constexpr std::array zozo_active_party{27, 28, 30, 44};
    const auto reached = chapter.receipt == 155 ? replay(receipts, origin, *goal, zozo_active_party) :
        replay(receipts, origin, *goal);
    if (!reached) return false;
    receipts[chapter.receipt] = 1;
    origin = chapter.scene_end.value_or(*reached);
    if (!origin.map) origin.map = reached->map;
    if (origin.map == reached->map) origin.factory_conveyor_active = reached->factory_conveyor_active;
    origin.parked_blackjack = reached->parked_blackjack;
    if (chapter.receipt == 20) --origin.cell.y; // Return one tile north after speaking with Kefka.
    if (chapter.receipt == 25) receipts[24] = 1; // The castle submerges during the escape.
    if (chapter.receipt == 184) origin.cell.x += 5; // Ifrit's blow drives the leader east before the battle.
    if (chapter.receipt == 198) {
        // The beastman accepts a north- or west-facing approach and Maduin
        // follows the movement specified by that direction branch.
        if (origin.cell != Cell{1,32,12} && origin.cell != Cell{1,33,11}) return false;
        origin.cell.y -= 3;
    }
    if (chapter.receipt == 201) {
        // Madeline's direction branch takes one step toward the middle
        // before the shared two-step departure.
        const int actor_x = 13;
        if (origin.cell.x != actor_x) {
            origin.cell.x = actor_x;
            --origin.cell.y;
        }
        origin.cell.y -= 2;
    }
    return true;
}

void narshe_opening()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    receipts[0] = 1;
    receipts[2 * 256 + 78] = 1;
    Arrival origin{3,{1,38,49},6}; // Last leader motion in sc_e_0001_5, in Magitek armor.
    constexpr std::array chapters{
        Chapter{1,3,177,{}},
        Chapter{2,3,169,{}},
        Chapter{3,3,162,{}},
        Chapter{4,3,155,{}},
        Chapter{5,18,25,{}},
        Chapter{6,18,22,{}},
        Chapter{8,632,13,{}},
        Chapter{9,632,11,Arrival{0,{1,20,10},6}},
        Chapter{10,633,3,Arrival{17,{1,13,10}}},
        Chapter{11,17,15,Arrival{17,{1,16,16}}},
        Chapter{12,3,145,{}},
        Chapter{13,637,14,Arrival{318,{1,14,15}}}
    };
    for (const auto& chapter : chapters) {
        const bool reached = advance(receipts, origin, chapter);
        exdeath_routes::check(reached, "FFVI reaches the next Narshe contact from the preceding scene");
        if (!reached) return;
    }
    const auto defense = ff6_stage(receipts, origin.map);
    exdeath_routes::check(defense.objective && defense.objective->map == 318 && defense.local_guide,
                          "the cave escape hands the ready field to the Moogle Defense guide");
}

void after_moogle_defense()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 15, std::optional{1});
    // The guard victory's final town continuation walks Terra to the exit.
    Arrival origin{3,{1,38,60}};
    constexpr std::array chapters{
        Chapter{15,34,19,Arrival{34,{1,10,21}}},
        Chapter{16,27,23,Arrival{27,{2,8,18}}},
        Chapter{17,34,18,Arrival{21,{1,28,22}}},
        Chapter{18,21,277,{}},
        Chapter{19,21,278,{}},
        Chapter{20,21,279,{}},
        Chapter{21,21,304,Arrival{21,{1,28,16}}},
        Chapter{22,28,-1,{}},
        Chapter{23,30,27,Arrival{21,{1,28,26}}},
        Chapter{24,21,262,Arrival{1,{1,65,77},3}},
        Chapter{26,328,1,Arrival{328,{1,14,9}}},
        Chapter{40,343,1,{}},
        Chapter{41,343,2,Arrival{343,{1,20,34}}},
        Chapter{101,67,27,Arrival{67,{1,23,19},1,1}},
        Chapter{42,71,8,Arrival{68,{1,9,10}}},
        Chapter{43,68,1,{}},
        Chapter{44,67,32,{}},
        Chapter{45,71,11,{}},
        Chapter{46,67,29,Arrival{67,{1,10,22},1,1}},
        Chapter{47,66,1,Arrival{72,{1,6,8}}}
    };
    for (const auto& chapter : chapters) {
        const bool reached = advance(receipts, origin, chapter);
        exdeath_routes::check(reached, "FFVI reaches each Returners chapter contact from the preceding scene");
        if (!reached) return;
        if (chapter.receipt == 101) {
            const Arrival reentered{67,{1,10,27},1,0};
            const auto repeat = ff6_stage(receipts, reentered.map, {}, reentered.local1).objective;
            const bool escort = repeat && repeat->contacts[0] == 27 && replay(receipts, reentered, *repeat);
            exdeath_routes::check(escort, "re-entry before Banon reaches the guard again if his room local reset");
        }
    }
    const auto river = ff6_stage(receipts, origin.map);
    const auto raft = river.objective ? replay(receipts, origin, *river.objective) : std::nullopt;
    exdeath_routes::check(raft && raft->map == 345 && ff6_stage(receipts, raft->map).local_guide,
                          "Banon's acceptance reaches the first raft and hands off to the native Lethe guide");
}

void scenario_choice()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    receipts[0] = receipts[50] = 1;
    const Arrival choice{584,{1,16,9}};
    constexpr std::array actors{62,58,61};
    constexpr std::array completions{64,69,135};
    constexpr std::array ids{BranchId::LockeScenario, BranchId::BanonScenario, BranchId::SabinScenario};
    for (unsigned completed = 0; completed < 8; ++completed) {
        for (size_t index = 0; index < completions.size(); ++index)
            receipts[completions[index]] = (completed >> index) & 1;
        const auto branches = ff6_branches(receipts, choice.map, {});
        exdeath_routes::check(branches.size() == actors.size(), "scenario selection retains each independent branch record");
        if (branches.size() != actors.size()) return;
        for (size_t index = 0; index < actors.size(); ++index) {
            const auto& branch = branches[index];
            const bool done = (completed >> index) & 1;
            exdeath_routes::check(branch.id == ids[index] && branch.public_name && !branch.name_key.empty(),
                                  "a scenario is named independently of spoiler mode");
            if (done) {
                exdeath_routes::check(branch.stage.complete && !branch.stage.objective, "the native receipt retires only its own scenario");
            } else {
                const auto& goal = branch.stage.objective;
                exdeath_routes::check(goal && goal->contacts[0] == actors[index] && replay(receipts, choice, *goal),
                                      "each remaining branch reaches its real contact in every completion order");
            }
        }
    }
    receipts[64].reset();
    const auto unknown = ff6_branches(receipts, choice.map, {});
    exdeath_routes::check(!unknown.empty() && !unknown.front().stage.objective && !unknown.front().stage.complete,
                          "unknown completion does not offer a potentially hidden actor");
    receipts[136] = 1;
    exdeath_routes::check(ff6_branches(receipts, choice.map, {}).empty(), "later reuse of the room does not present the scenarios");

}

void baren_falls_return()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    receipts[124] = 1;
    const Arrival entrance{375,{1,16,20}}; // Native PointIn 1 from the mountain trail.
    const auto* floor = baked::submap_by_map_id(entrance.map);
    const auto& actors = baked::grids(*floor).objects;
    const auto is_return = [](const auto& actor) {
        return actor.type == baked::ObjType::Event && actor.a == 297 && actor.b == 2;
    };
    const auto active_count = [&](const Ff6Receipts& progression) {
        map_state::Resolver state(scene_state(progression, entrance), fixture::records);
        return std::count_if(actors.begin(), actors.end(), [&](const auto& actor) {
            return is_return(actor) && state.active(*floor, actor);
        });
    };
    exdeath_routes::check(active_count(receipts) == 0, "Baren Falls cannot take the return jump before the first encounter");
    receipts[125] = 1;
    exdeath_routes::check(active_count(receipts) == 7, "Baren Falls initially exposes its seven return jump triggers");
    const bool reaches_jump = std::any_of(actors.begin(), actors.end(), [&](const auto& actor) {
        if (!is_return(actor)) return false;
        const Objective jump{ObjectiveId::Ff6Scenario, L"Reach the return jump at Baren Falls", entrance.map,
            {actor.entity_id(), -1, -1}, TargetKind::Infer, baked::ObjType::Event};
        auto reached = replay(receipts, entrance, jump);
        return reached && reached->map == entrance.map && actor.contains(reached->cell.x, reached->cell.y);
    });
    exdeath_routes::check(reaches_jump, "Baren Falls reaches an active return-visit jump trigger from its native entrance");
    const auto* world = baked::submap_by_map_id(1);
    const Arrival world_arrival{1,{1,0,0}};
    map_state::Resolver state(scene_state(receipts, world_arrival), fixture::records);
    exdeath_routes::check(world && baked_nav::point_in(*world, 37, state),
                          "Baren Falls confirmation has its scripted World of Balance arrival point");
}

void scenario_approaches()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    constexpr int openings[]{0,1,2,3,4,5,6,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,
                             24,25,26,40,41,101,42,43,44,45,46,47,48,50,51};
    for (const int flag : openings) receipts[flag] = 1;
    const Arrival locke{38,{1,47,43}};
    const auto disguise = ff6_stage(receipts, locke.map);
    exdeath_routes::check(disguise.local_guide && disguise.objective && disguise.objective->contacts[0] == 108,
                          "Locke's native scenario arrival delegates the disguise sequence to the South Figaro guide");

    receipts[64] = receipts[65] = 1;
    Arrival banon{1,{1,93,42}};
    const bool guards = advance(receipts, banon, {66,3,135,Arrival{3,{1,38,55}}});
    exdeath_routes::check(guards,
                          "Banon's native world-map arrival reaches the Narshe guard scene");
    if (guards) {
        const bool stone = advance(receipts, banon, {67,3,132,{}});
        exdeath_routes::check(stone, "the Narshe guard scene leaves a walkable approach to the stone");
        if (stone) {
            banon.local1 = 1; // Twisting the stone opens the native door on this map visit.
            const auto light = ff6_stage(receipts, banon.map).objective;
            const auto reached = light ? replay(receipts, banon, *light) : std::nullopt;
            exdeath_routes::check(reached && reached->map == 320 && ff6_stage(receipts, reached->map).local_guide,
                                  "the opened mine door supplies the real light path entrance");
            if (reached && reached->map == 320) {
                // The light-path replay validates the puzzle and its north
                // exit. Resume at that exit's PointIn 3 after its receipts.
                receipts[68] = receipts[558] = receipts[559] = 1;
                banon = {317,{1,7,25}};
                const bool arvis = advance(receipts, banon, {69,17,13,Arrival{584,{1,16,9}}});
                exdeath_routes::check(arvis, "the north exit from the light path reaches Arvis and completes Banon's scenario");
            }
        }
    }

    receipts[69] = receipts[103] = 1;
    Arrival sabin{1,{1,161,37}};
    constexpr std::array camp{
        Chapter{72,350,13,Arrival{75,{1,33,49}}},
        Chapter{81,75,69,Arrival{350,{1,36,3}}},
        Chapter{84,350,25,Arrival{350,{1,39,22}}},
        Chapter{85,350,29,Arrival{350,{1,36,22}}},
        Chapter{86,350,30,{}},
        Chapter{87,350,30,{}},
        Chapter{88,350,38,Arrival{75,{2,28,19}}},
        Chapter{89,76,1,Arrival{83,{2,10,13}}},
        Chapter{90,76,12,Arrival{350,{1,9,28}}},
        Chapter{91,350,95,{}},
        Chapter{92,350,302,{}},
        Chapter{93,350,305,Arrival{350,{1,14,30}}},
        Chapter{94,350,77,{}},
        Chapter{95,350,81,Arrival{350,{1,36,30}}},
        Chapter{96,350,85,{}},
        Chapter{97,350,88,Arrival{1,{1,179,71}}}
    };
    for (const auto& chapter : camp) {
        if (chapter.receipt == 91) {
            const Arrival after_shove{350,{1,5,25}};
            const auto retry = ff6_stage(receipts, after_shove.map).objective;
            exdeath_routes::check(retry && replay(receipts, after_shove, *retry),
                "Storyline recovers after Cyan shoves Sabin away");
        }
        const bool reached = advance(receipts, sabin, chapter);
        exdeath_routes::check(reached, "Sabin's scenario reaches the next native Imperial Camp or Doma contact");
        if (!reached) return;
    }
    const auto train = ff6_stage(receipts, sabin.map);
    const auto board = train.objective ? replay(receipts, sabin, *train.objective) : std::nullopt;
    exdeath_routes::check(board && board->map == 355 && ff6_stage(receipts, board->map).local_guide,
                          "the escape through the forest reaches the real Phantom Train boarding scene");
    if (!board || board->map != 355) return;
    // The existing train journey replay verifies its local sequence. Resume
    // at the native platform with the victory and arrival receipts.
    receipts[123] = 1;
    const Arrival platform{372,{2,13,9}};
    const auto cyan = ff6_stage(receipts, platform.map).objective;
    const auto farewell = cyan ? replay(receipts, platform, *cyan) : std::nullopt;
    exdeath_routes::check(farewell && farewell->map == 372, "the train arrival reaches Cyan's departure scene");
    if (!farewell) return;
    sabin = {1,{1,178,94}};
    const bool falls = advance(receipts, sabin, {124,375,43,Arrival{375,{1,13,10}}});
    exdeath_routes::check(falls, "the forest's world return reaches the Baren Falls introduction");
    if (!falls) return;
    const bool jumped = advance(receipts, sabin, {125,375,27,Arrival{376,{1,17,13}}});
    exdeath_routes::check(jumped, "the introduction leaves an approach to the Baren Falls jump scene");
    if (!jumped) return;
    const auto buy = ff6_stage(receipts, sabin.map, false).objective;
    const auto shop = buy ? replay(receipts, sabin, *buy) : std::nullopt;
    exdeath_routes::check(shop && shop->map == 87, "the Baren Falls landing reaches the actual Mobliz item shop");
    if (!shop || shop->map != 87) return;
    const auto offer = ff6_stage(receipts, shop->map, true).objective;
    const auto veldt = offer ? replay(receipts, *shop, *offer) : std::nullopt;
    const auto* world = baked::submap_by_map_id(1);
    exdeath_routes::check(veldt && veldt->map == 1 &&
        baked::attribute(baked::grids(*world), veldt->cell.x, veldt->cell.y) == 31,
        "with dried meat, the item shop departure reaches an actual Veldt encounter area for Gau");
    if (!veldt || veldt->map != 1) return;
    receipts[126] = 1; // The native Veldt encounter recruits Gau after using the meat.
    const auto helmet = ff6_stage(receipts, veldt->map).objective;
    const auto crescent = helmet ? replay(receipts, *veldt, *helmet) : std::nullopt;
    exdeath_routes::check(crescent && crescent->map == 378 && ff6_stage(receipts, crescent->map).local_guide,
                          "Gau's recruitment reaches the actual Crescent Mountain guide entrance");
    if (!crescent || crescent->map != 378) return;

    // The existing Crescent replay owns the helmet and timed crossings.
    // The native arrival scene at Nikeah supplies 521 before the ferry.
    receipts[133] = receipts[521] = 1;
    sabin = {96,{2,24,11}};
    const bool ferry = advance(receipts, sabin, {135,96,6,{}});
    exdeath_routes::check(ferry, "the native Nikeah arrival reaches the sailor and offers the ferry");
    if (!ferry) return;

    // All three scenarios are complete. The reunion script resumes in
    // Narshe after the meeting and supplies the next campaign receipt.
    receipts[136] = 1;
    Arrival balance{19,{1,20,9}};
    const bool formed = advance(receipts, balance, {137,19,23,Arrival{19,{1,20,9}}});
    const auto defense = ff6_stage(receipts, balance.map);
    exdeath_routes::check(formed && defense.local_guide && defense.objective && defense.objective->contacts[0] == 25,
                          "the reunion reaches party formation and hands off to the Narshe defense guide");
    if (!formed) return;

    // The defense replay owns the battle phases. Its native victory script
    // transfers the party back into Arvis's house at PointIn 3.
    receipts[138] = 1;
    balance = {17,{1,12,18}};
    constexpr std::array balance_start{
        Chapter{142,23,1,Arrival{23,{2,9,12}}},
        Chapter{148,383,141,{}},
        Chapter{149,395,1,Arrival{395,{1,17,15}}},
        Chapter{150,395,21,Arrival{395,{1,17,15}}},
        Chapter{151,395,22,{}},
        Chapter{152,395,23,{}},
        Chapter{153,395,24,{}},
        Chapter{155,395,26,Arrival{383,{1,57,45}}},
        Chapter{156,611,7,{}},
        Chapter{157,611,1,Arrival{611,{1,25,23}}}
    };
    for (const auto& chapter : balance_start) {
        if (chapter.receipt == 155) {
            const auto regroup = ff6_stage(receipts, balance.map).objective;
            static constexpr std::array other_party{26, 27, 28, 29};
            const bool different_group = regroup && replay(receipts, balance, *regroup, other_party);
            exdeath_routes::check(different_group, "the party can regroup when Gau and three other contacts are off the map");
            const Arrival tower{383,{1,30,22}};
            const bool from_tower = regroup && replay(receipts, tower, *regroup, other_party);
            exdeath_routes::check(from_tower, "regrouping retains the room entrance and switches to an observed contact after loading");
        }
        const bool reached = advance(receipts, balance, chapter);
        exdeath_routes::check(reached, "the resumed Balance campaign reaches the next native contact from the preceding scene");
        if (!reached) return;
    }
    const auto opera = ff6_stage(receipts, balance.map);
    const auto theater = opera.objective ? replay(receipts, balance, *opera.objective) : std::nullopt;
    exdeath_routes::check(theater && theater->map == 112 && ff6_stage(receipts, theater->map).local_guide,
                          "the Impresario's letter leads to the real Opera House guide entrance");
    if (!theater || theater->map != 112) return;

    // The separate Opera replay ends with Ultros defeated and the native
    // continuation moving the party onto the Blackjack's deck.
    receipts[177] = 1;
    Arrival factory{120,{1,10,14}};
    const bool setzer = advance(receipts, factory, {178,120,9,Arrival{1,{1,137,203}}});
    exdeath_routes::check(setzer, "the real post-Opera arrival reaches Setzer and continues to the Empire");
    if (!setzer) return;

    const auto infiltration = ff6_stage(receipts, factory.map);
    const auto crate_guide = infiltration.objective ? replay(receipts, factory, *infiltration.objective, {}, 143) : std::nullopt;
    const bool entered_vector = crate_guide && crate_guide->map == 143 && crate_guide->cell == Cell{1,32,61};
    exdeath_routes::check(entered_vector && receipts[180] == 0,
                          "the continental route reaches the Vector guide with the optional healer untouched");
    const Arrival albrook{129,{2,20,24}};
    const auto from_port = infiltration.objective ? replay(receipts, albrook, *infiltration.objective, {}, 143) : std::nullopt;
    exdeath_routes::check(from_port && from_port->map == 143 && from_port->cell == Cell{1,32,61} &&
                          ff6_stage(receipts, from_port->map).local_guide,
                          "the logged Albrook room reaches the native Vector guide landing through the world map");
    if (!entered_vector) return;

    // The Vector guide replay separately reaches the old man, exercises
    // native Yes and the usable crate. Its landing grants receipt 523.
    receipts[523] = 1;
    factory = {143,{1,57,34},1,1};
    const auto after_crate = ff6_stage(receipts, factory.map);
    const auto first_floor = after_crate.objective ? replay(receipts, factory, {
        after_crate.objective->id, L"Enter the Magitek Factory", 396, {-1},
        TargetKind::Spot, baked::ObjType::PointIn, Cell{1,28,8}}) : std::nullopt;
    const bool entered = after_crate.local_guide && first_floor && first_floor->map == 396;
    exdeath_routes::check(entered, "the guide remains active at the crate landing and uses the real factory entrance");
    if (!entered) return;
    factory = *first_floor;
    constexpr std::array factory_steps{
        Chapter{183,397,32,Arrival{397,{1,39,31}}},
        Chapter{184,398,13,{}},
        Chapter{185,398,13,{}},
        Chapter{186,398,14,{}},
        Chapter{189,398,11,{}},
        Chapter{190,398,1,{}},
        Chapter{191,402,1,{}},
        Chapter{192,403,7,Arrival{403,{0,13,15}}},
        Chapter{193,403,3,Arrival{404,{1,12,10}}},
        Chapter{194,404,1,Arrival{143,{1,56,13}}},
        Chapter{195,143,54,Arrival{156,{1,12,13}}}
    };
    for (const auto& chapter : factory_steps) {
        if (chapter.receipt == 185) {
            auto shiva_first = receipts;
            auto authored = receipts;
            authored[185] = 1;
            const auto shiva = ff6_stage(authored, factory.map).objective;
            const auto first = shiva ? replay(shiva_first, factory, *shiva) : std::nullopt;
            shiva_first[187] = 1;
            const auto ifrit = ff6_stage(shiva_first, factory.map).objective;
            const auto second = first && ifrit ? replay(shiva_first, *first, *ifrit) : std::nullopt;
            shiva_first[188] = 1;
            const auto pickup = ff6_stage(shiva_first, factory.map).objective;
            exdeath_routes::check(second && pickup && pickup->contacts[0] == 11 && replay(shiva_first, *second, *pickup),
                                  "talking to Shiva first reaches the same available magicite after Ifrit's farewell");
        }
        const bool reached = advance(receipts, factory, chapter);
        exdeath_routes::check(reached, "the factory replay reaches the next real door or interaction");
        if (!reached) return;
    }
    constexpr std::array memory_steps{
        Chapter{196,155,32,Arrival{160,{1,17,20}}},
        Chapter{197,160,5,Arrival{156,{1,9,13}}},
        Chapter{198,155,3,{}},
        Chapter{199,161,8,Arrival{160,{1,18,15}}},
        Chapter{200,160,7,{}},
        Chapter{201,160,6,{}},
        Chapter{202,155,35,Arrival{161,{1,15,29}}},
        // The player puppet changes coordinates on the same Upper layer
        // reached through the native Blackjack PointIn 1.
        Chapter{203,161,3,Arrival{119,{2,16,6}}},
        // The elder's scene enters at the Upper PointIn 1 and keeps
        // that layer when it sets the final playable coordinates.
        Chapter{207,3,126,Arrival{14,{2,10,15}}},
        // From the west entrance, actor 19 is approached facing north.
        // The native scene preserves that cell when returning control.
        Chapter{217,162,19,{}}
    };
    for (const auto& chapter : memory_steps) {
        const bool reached = advance(receipts, factory, chapter);
        exdeath_routes::check(reached, "Maduin's memory reaches the next native scene from the previous playable position");
        if (!reached) return;
        if (chapter.receipt == 207) narshe_cliff_departure(receipts, factory);
    }
    const auto cave = ff6_stage(receipts, factory.map);
    const auto at_cave = cave.objective ? replay(receipts, factory, *cave.objective) : std::nullopt;
    const bool reaches_gate_guide = at_cave && at_cave->map == 405 && at_cave->cell == Cell{1,6,12} &&
        ff6_stage(receipts, 405).local_guide;
    exdeath_routes::check(reaches_gate_guide,
        "after the Observation Post scene, Storyline reaches the first playable cave entrance and guide");
    if (!reaches_gate_guide) return;

    // The Sealed Gate guide's independently replayed inner route finishes
    // at the final trigger. Its cutscene returns to PointIn 2 before 225.
    receipts[225] = 1;
    Arrival after_gate{411,{1,10,13}};
    const bool reaches_deck = advance(receipts, after_gate, {226,162,15,Arrival{119,{2,16,6}}});
    exdeath_routes::check(reaches_deck, "Sealed Gate exit reaches the native scene that brings the party back to the Blackjack");
    if (!reaches_deck) return;

    const auto palace = ff6_stage(receipts, after_gate.map);
    const auto invited = palace.objective ? replay(receipts, after_gate, *palace.objective) : std::nullopt;
    const bool reaches_palace = invited && invited->map == 165 && !ff6_stage(receipts, 165).local_guide;
    exdeath_routes::check(reaches_palace,
        "the grounded Blackjack's cargo door reaches the Imperial Palace invitation without a guide handoff");
    if (!reaches_palace) return;

    receipts[227] = receipts[228] = 1;
    auto palace_visit = *invited;
    const bool emperor = advance(receipts, palace_visit, {229,176,15,{}});
    exdeath_routes::check(emperor, "ordinary Storyline reaches the Emperor after the escort scene");
    if (emperor) {
        const auto tour = ff6_stage(receipts, palace_visit.map);
        exdeath_routes::check(!tour.local_guide && tour.objective && tour.objective->map == 176 &&
            tour.objective->contacts[0] == 17 && replay(receipts, palace_visit, *tour.objective),
            "the native tour exit question is reachable without a required soldier route");
    }
    receipts[229] = receipts[255] = 1;
    const auto questions = ff6_stage(receipts, 177);
    exdeath_routes::check(!questions.local_guide && !questions.instruction.empty(),
        "the native banquet dialogue never delegates to puzzle guidance");
    receipts[256] = 1;
    const auto resume = ff6_stage(receipts, 177);
    exdeath_routes::check(!resume.local_guide && resume.objective && resume.objective->map == 177 &&
        resume.objective->contacts[0] == 13, "the native break receipt selects the ordinary resume contact");
    receipts[257] = 1;
    const auto reward = ff6_stage(receipts, 177);
    exdeath_routes::check(!reward.local_guide && reward.objective && reward.objective->map == 166 &&
        reward.objective->contacts[0] == 41, "after the banquet, Storyline selects the verified reward scene");

    // The native reward scene leaves the leader here when it writes 258.
    receipts[257] = receipts[258] = 1;
    Arrival voyage{166,{1,20,9}};
    constexpr std::array voyage_steps{
        Chapter{263,131,5,Arrival{131,{2,15,15},1,1}},
        Chapter{264,130,9,Arrival{130,{2,9,13}}},
        Chapter{265,131,5,Arrival{623,{2,13,11}}},
        Chapter{266,623,16,Arrival{623,{2,15,11}}},
        Chapter{267,623,3,{}},
        Chapter{268,623,19,Arrival{1,{1,232,150}}},
        Chapter{271,185,11,Arrival{180,{1,29,15}}}
    };
    for (const auto& chapter : voyage_steps) {
        const bool reached = advance(receipts, voyage, chapter);
        exdeath_routes::check(reached, "the Albrook voyage reaches the next actual contact from the previous scene");
        if (!reached) return;
    }
    constexpr std::array fire_steps{
        Chapter{272,184,11,Arrival{180,{1,12,21}}},
        Chapter{273,180,95,Arrival{412,{1,6,14}}}
    };
    for (const auto& chapter : fire_steps) {
        const bool reached = advance(receipts, voyage, chapter);
        exdeath_routes::check(reached, "the Thamasa fire sequence reaches its actual contact");
        if (!reached) return;
    }
    exdeath_routes::check(ff6_stage(receipts, voyage.map).local_guide,
                          "the fire scene transfers Storyline to the Burning House guide");

    // The rescue continuation puts the player in Thamasa's storage room.
    receipts[274] = receipts[275] = 1;
    const Arrival inside_strago_house{185, {2,6,21}};
    baked_nav::MapGoal strago_door;
    strago_door.map_id = 185;
    strago_door.cell = {2,6,22};
    strago_door.entity_id = 10;
    strago_door.raw_name = L"GotoMapとインイベントsc_e_0540用トリガー";
    auto door_receipts = receipts;
    for (int shadow_scene_done : {0, 1}) {
        door_receipts[276] = shadow_scene_done;
        const auto door = exdeath_routes::route(inside_strago_house.map, inside_strago_house.cell,
            scene_state(door_receipts, inside_strago_house), strago_door, TargetKind::Transition);
        exdeath_routes::check(door.path.success && !door.path.walk_phases.empty() &&
            !door.path.walk_phases.back().cells.empty() && door.path.walk_phases.back().cells.back() == strago_door.cell,
            "the named Strago house exit reaches its physical threshold before and after the Shadow scene");
    }
    Arrival after_fire{186,{1,12,9}};
    const bool shadow_scene = advance(receipts, after_fire, {276,185,10,Arrival{180,{1,27,17}}});
    exdeath_routes::check(shadow_scene, "the Burning House aftermath reaches Shadow's native scene through the house");
    if (!shadow_scene) return;
    const auto esper = ff6_stage(receipts, after_fire.map);
    const auto in_cave = esper.objective ? replay(receipts, after_fire, *esper.objective) : std::nullopt;
    const bool cave_guide = in_cave && ff6_stage(receipts, in_cave->map).local_guide;
    exdeath_routes::check(cave_guide, "the route reaches the native Esper Cave contact and guide");
    if (!cave_guide) return;

    // After the Esper Cave return scene, Leo's controllable body starts
    // at the point occupied by the actor at the end of the choreography.
    receipts[281] = 1;
    Arrival after_espers{180,{1,22,23}};
    constexpr std::array airship_steps{
        Chapter{282,180,50,Arrival{1,{1,249,128}}},
        Chapter{284,1,216,Arrival{119,{2,16,6}}},
        Chapter{286,119,9,Arrival{431,{2,4,19}}}
    };
    for (const auto& chapter : airship_steps) {
        const bool reached = advance(receipts, after_espers, chapter);
        exdeath_routes::check(reached, "Thamasa returns to the real Blackjack contact and Floating Continent control");
        if (!reached) return;
    }
    exdeath_routes::check(ff6_stage(receipts, after_espers.map).local_guide,
                          "the actual Floating Continent arrival enters the local guide");
}

void figaro_native_contacts()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 16, std::optional{1});
    const Arrival throne{34, {1,10,21}};
    const auto* room = baked::submap_by_map_id(throne.map);
    const auto& actors = baked::grids(*room).objects;
    const auto edgar = std::find_if(actors.begin(), actors.end(), [](const auto& actor) {
        return actor.type == baked::ObjType::NPC && actor.entity_id() == 18;
    });
    const auto shown = [&] {
        map_state::Resolver state(scene_state(receipts, throne), fixture::records);
        return edgar != actors.end() && state.active(*room, *edgar);
    };
    exdeath_routes::check(!shown(), "Edgar's second conversation is unavailable before the matron");
    receipts[16] = 1;
    exdeath_routes::check(shown(), "the matron's receipt enables the second conversation with Edgar");
    receipts[16] = 0;
    receipts[17] = 1;
    const auto later_save = ff6_stage(receipts, 21).objective;
    exdeath_routes::check(later_save && later_save->contacts[0] == 277,
                          "an existing save past the second Edgar conversation skips the matron");

    const auto* guest_room = baked::submap_by_map_id(28);
    const auto& guest_actors = baked::grids(*guest_room).objects;
    const auto point = std::find_if(guest_actors.begin(), guest_actors.end(), [](const auto& actor) {
        return actor.type == baked::ObjType::PointIn && actor.a == 1;
    });
    std::fill_n(receipts.begin(), 22, std::optional{1});
    const auto rest = ff6_stage(receipts, 21).objective;
    const auto targets = rest ? contacts(*rest, 21) : std::vector<baked_nav::GuideTarget>{};
    exdeath_routes::check(point != guest_actors.end() && targets.size() == 1 &&
        targets.front().goal.cell == Cell{point->layer, point->tx, point->ty},
        "the guest room Storyline destination uses the native door's arrival tile");
}

void figaro_chocobo_after_battle()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 24, std::optional{1});
    const auto fire = ff6_stage(receipts, 21).objective;
    exdeath_routes::check(fire && fire->map == 21 && fire->contacts[0] == 262,
                          "before the castle sinks, Storyline still targets the Figaro Soldier");

    // File 2 and the automatic handoff have the same map, rider and flags.
    // The escape sets receipt 24 and the battle subsequently clears slot 25.
    receipts[24] = 1;
    receipts[79] = receipts[580] = receipts[590] = 1;
    const Arrival departure{1, {1,65,77}, 3};
    const auto cave = ff6_stage(receipts, departure.map).objective;
    const bool correct = cave && cave->map == 328 && cave->contacts[0] == 1;
    exdeath_routes::check(correct,
                          "the ready chocobo save uses the cave guard with the battle flag cleared");
    if (!correct) return;
    const auto arrival = replay(receipts, departure, *cave);
    exdeath_routes::check(arrival && arrival->map == 328 && arrival->vehicle == 1,
                          "from the saved chocobo position, dismount and reach the guard on foot");
    receipts[26] = 1;
    const auto mount = ff6_stage(receipts, 328).objective;
    exdeath_routes::check(mount && mount->map == 343,
                          "speaking to the cave guard advances Storyline to Mount Kolts");
}

void figaro_entrance_states()
{
    const auto* world = baked::submap_by_map_id(1);
    const auto& actors = baked::grids(*world).objects;
    const auto is_figaro = [](const auto& actor) {
        return actor.type == baked::ObjType::GotoMap && actor.a == 21 && actor.b == 1 &&
            (actor.entity_id() == 209 || actor.entity_id() == 210);
    };
    exdeath_routes::check(std::count_if(actors.begin(), actors.end(), is_figaro) == 4,
                          "both native positions of the two Figaro entrances are baked");
    const auto verify = [&](int submerged, int defended, bool expected) {
        Ff6Receipts receipts;
        receipts.fill(0);
        receipts[0] = receipts[14] = 1;
        receipts[24] = submerged;
        receipts[138] = defended;
        const Arrival after_narshe{1, {1,84,34}};
        map_state::Resolver state(scene_state(receipts, after_narshe), fixture::records);
        const auto active = std::count_if(actors.begin(), actors.end(), [&](const auto& actor) {
            return is_figaro(actor) && state.active(*world, actor);
        });
        exdeath_routes::check(active == (expected ? 2 : 0),
                              "Figaro's entrance follows the native surface, submerge and return selections");
    };
    verify(0, 0, true);
    verify(1, 0, false);
    verify(1, 1, true);

    for (const auto& [world_id, castle, receipt, first, east, west] : std::array{
            std::tuple{1,21,142,209,Cell{1,65,76},Cell{1,31,48}},
            std::tuple{2,247,337,154,Cell{1,81,85},Cell{1,52,58}}}) {
        const auto& world_map = *baked::submap_by_map_id(world_id);
        for (int relocated : {0,1}) {
            const Cell door = relocated ? west : east;
            const Arrival arrival{world_id, {1,door.x,door.y+2}};
            Ff6Receipts receipts;
            receipts.fill(0);
            receipts[0] = receipts[14] = receipts[24] = receipts[138] = 1;
            if (world_id == 2) receipts[297] = receipts[306] = receipts[336] = 1;
            receipts[receipt] = relocated;
            const auto flags = scene_state(receipts, arrival);
            map_state::Resolver state(flags, fixture::records);
            const auto check_door = [&](const auto& object) {
                return object.type == baked::ObjType::GotoMap && object.a == castle && object.b == 1 &&
                    (object.entity_id() == first || object.entity_id() == first + 1);
            };
            int active_doors = 0;
            for (const auto& object : baked::grids(world_map).objects) {
                if (!check_door(object) || !state.active(world_map, object)) continue;
                ++active_doors;
                exdeath_routes::check(object.ty == door.y, "Figaro exposes only the doors on its current side");
                baked_nav::MapGoal goal;
                goal.map_id = world_id;
                goal.cell = {1, object.tx, object.ty};
                goal.entity_id = object.entity_id();
                goal.raw_name = baked::object_identifier(object);
                const auto leg = exdeath_routes::route(world_id, arrival.cell, flags, goal, TargetKind::Transition);
                exdeath_routes::check(leg.path.success, "the world map can route directly into the selected Figaro entrance");
            }
            exdeath_routes::check(active_doors == 2, "both current-side Figaro entrance tiles are active");
        }
    }
}

void blackjack_cargo_exit_states()
{
    constexpr Arrival cargo{124,{1,12,8}};
    struct Phase {
        int opera, factory, returned, thamasa, exit_point;
    };
    constexpr std::array phases{
        Phase{0,0,0,0,0}, Phase{1,0,0,0,23}, Phase{1,1,0,0,0},
        Phase{1,1,1,0,42}, Phase{1,1,1,1,0}
    };
    for (const auto& phase : phases) {
        Ff6Receipts receipts;
        receipts.fill(0);
        receipts[178] = phase.opera;
        receipts[194] = phase.factory;
        receipts[226] = phase.returned;
        receipts[282] = phase.thamasa;
        for (const auto& [point, cell] : std::array{std::pair{23, Cell{1,137,203}}, std::pair{42, Cell{1,83,239}}}) {
            baked_nav::MapGoal goal;
            goal.map_id = 1;
            goal.cell = cell;
            const auto leg = exdeath_routes::route(cargo.map, cargo.cell, scene_state(receipts, cargo),
                                                   goal, TargetKind::Spot);
            const auto& transfer = leg.pending.incoming_transition;
            const bool reached = leg.path.success && !leg.path.required_trap && transfer &&
                transfer->entity_id == 1 && transfer->destination == 1 && transfer->arrival == cell;
            exdeath_routes::check(reached == (phase.exit_point == point),
                "the Blackjack cargo door follows its native flight and landing branches");
        }
    }
}

void ruin_entry()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    for (const int flag : {0,50,136,286,297,300}) receipts[flag] = 1;
    // The island cutscene's playable Celes position is relative to the
    // same cabin crop used by the other native routes in this room.
    const Arrival cabin{191,{1,9,10}};
    const auto island = ff6_stage(receipts,cabin.map);
    const auto cid = island.objective ? replay(receipts,cabin,*island.objective) : std::nullopt;
    exdeath_routes::check(island.local_guide && cid && cid->map == 191,
        "the Floating Continent escape reaches the first native cabin contact and guide");

    // Both raft outcomes use the same final world landing. The local
    // Solitary Island fixture verifies their different cabin and cliff legs.
    receipts[306] = 1;
    const Arrival mainland{2,{1,146,212}};
    const auto gerad = ff6_stage(receipts,mainland.map);
    const auto pub = gerad.objective ? replay(receipts,mainland,*gerad.objective) : std::nullopt;
    exdeath_routes::check(pub && pub->map == 217 && ff6_stage(receipts,217).local_guide,
        "the raft's landing reaches the genuine Nikeah pub and Gerad guide on foot");

    // The local Gerad fixture independently reaches the engine control.
    // The surfacing continuation then sets the leader at native 9,34.
    for (int flag = 322; flag <= 336; ++flag) receipts[flag] = 1;
    Arrival surfaced{249,{2,9,12}};
    const auto before = ff6_stage(receipts,surfaced.map);
    if (before.objective && before.objective->map == 263) {
        const auto skipped_relocation = replay(receipts,surfaced,*before.objective);
        std::printf("  unrelocated Figaro direct Setzer route %d\n", bool(skipped_relocation));
    }
    const auto return_to_castle = before.objective ? replay(receipts,{2,{1,82,86}},*before.objective) : std::nullopt;
    exdeath_routes::check(return_to_castle && return_to_castle->map == 249,
        "a player outside Figaro can re-enter the Ruin castle and reach the quartermaster");
    const bool relocated = advance(receipts,surfaced,{337,249,5,Arrival{249,{2,9,12}}});
    exdeath_routes::check(relocated,"after surfacing, Storyline reaches the quartermaster's Kohlingen choice");
    if (!relocated) return;
    receipts[338] = 0;
    const bool met_setzer = advance(receipts,surfaced,{339,263,1,Arrival{262,{2,16,25}}});
    exdeath_routes::check(met_setzer,
        "the relocated castle exits on the Kohlingen side and reaches Setzer in the pub");
    if (!met_setzer) return;
    const bool tomb_opened = advance(receipts,surfaced,{340,455,17,{}});
    exdeath_routes::check(tomb_opened && surfaced.cell == Cell{1,14,11},
        "Setzer's recruitment leads to the actual Darill's Tomb entrance trigger");
    if (!tomb_opened) return;
    const auto first_sluice = ff6_stage(receipts,surfaced.map);
    const auto sluice = first_sluice.objective ? replay(receipts,surfaced,*first_sluice.objective) : std::nullopt;
    exdeath_routes::check(sluice && sluice->map == 458,
        "the open tomb's native floors lead from the entrance to its first sluice");
}

void ruin_figaro_exit_states()
{
    const auto* exterior = baked::submap_by_map_id(247);
    const auto& objects = baked::grids(*exterior).objects;
    for (const std::optional<int> state : {std::optional<int>{}, std::optional{0}, std::optional{1}}) {
        Ff6Receipts receipts;
        receipts.fill(0);
        receipts[297] = receipts[336] = 1;
        receipts[337] = state;
        map_state::Resolver resolver(scene_state(receipts,{247,{1,28,42}}),fixture::records);
        int east = 0, west = 0;
        for (const auto& object : objects) {
            if (!baked::world_exit(object) || object.a != 2 || !resolver.active(*exterior,object)) continue;
            east += object.b == 8;
            west += object.b == 28;
        }
        exdeath_routes::check(east == (state == 0 ? 202 : 0) && west == (state == 1 ? 202 : 0),
            "all Ruin Figaro border exits use the actual relocation state");
    }
}

void scripted_world_exit_states()
{
    using exdeath_routes::check;
    for (const auto& [inside,outside] : {std::pair{22,21},std::pair{248,247}}) {
        Ff6Receipts flags;
        flags.fill(0);
        for (int receipt = 0; receipt <= 14; ++receipt) flags[receipt] = 1;
        if (inside == 248) flags[297] = flags[336] = 1;
        for (const auto& [start, trigger, arrival] : {
                 std::tuple{Cell{2,8,8},Cell{2,8,6},Cell{1,28,31}},
                 std::tuple{Cell{2,8,14},Cell{2,8,15},Cell{1,28,40}}}) {
            baked_nav::MapGoal goal;
            goal.map_id = outside;
            goal.cell = arrival;
            const auto leg = exdeath_routes::route(inside,start,scene_state(flags,{inside,start}),goal,TargetKind::Spot);
            const auto& transfer = leg.pending.incoming_transition;
            check(leg.path.success && transfer && transfer->destination == outside &&
                  transfer->x == trigger.x && transfer->y == trigger.y && transfer->arrival == arrival,
                  "both Figaro cellars route through each native door to the corresponding exterior entrance");
        }
    }

    struct Border { int map, first, last, balance_point, ruin_point; std::wstring_view name; Cell start; };
    constexpr std::array borders{
        Border{3,324,352,1,20,L"EventGotoMap",{1,40,51}},
        Border{383,148,153,21,13,L"ゾゾからワールドマップへのGoto",{1,57,45}}
    };
    for (const auto& border : borders) {
        const auto* room = baked::submap_by_map_id(border.map);
        for (const std::optional<int> ruin : {std::optional<int>{}, std::optional{0}, std::optional{1}}) {
            Ff6Receipts flags;
            flags.fill(0);
            for (const int receipt : {0,1,2,3,4,5,6,9,10,11,12,13,14,66,68,69,148,155}) flags[receipt] = 1;
            flags[297] = ruin;
            const Arrival origin{border.map,border.start};
            auto state = scene_state(flags, origin);
            map_state::Resolver resolver(state, fixture::records);
            const int world = ruin == 1 ? 2 : 1;
            const int entry = ruin == 1 ? border.ruin_point : border.balance_point;
            int active = 0;
            for (const auto& arc : baked::grids(*room).objects) {
                if (!baked::world_exit(arc) || arc.entity_id() < border.first || arc.entity_id() > border.last ||
                    baked::object_identifier(arc) != border.name || !resolver.active(*room, arc)) continue;
                if (arc.a == world && arc.b == entry) ++active;
            }
            check(active == (ruin ? border.last - border.first + 1 : 0),
                  "each Narshe and Zozo border tile projects only its native world and arrival");
            if (!ruin) continue;
            const auto* point = baked_nav::point_in(*baked::submap_by_map_id(world), entry, resolver);
            if (!point) { check(false, "world border has its native landing point"); continue; }
            baked_nav::MapGoal goal;
            goal.map_id = world;
            goal.cell = {1,point->tx,point->ty};
            const auto leg = exdeath_routes::route(origin.map, origin.cell, state, goal, TargetKind::Spot);
            const auto& transfer = leg.pending.incoming_transition;
            check(leg.path.success && transfer && transfer->destination == world && transfer->arrival == goal.cell &&
                  transfer->entity_id >= border.first && transfer->entity_id <= border.last,
                  "a playable departure reaches the verified world landing through the promoted exit");
        }
    }

    for (const auto& [map,world,receipt,first,last,original,moved] : std::array{
            std::tuple{21,1,142,344,545,2,38}, std::tuple{247,2,337,52,253,8,28}}) {
        const auto* floor = baked::submap_by_map_id(map);
        for (int relocation : {0,1}) {
            Ff6Receipts flags;
            flags.fill(0);
            flags[0] = flags[14] = 1;
            if (world == 2) flags[297] = flags[336] = 1;
            flags[receipt] = relocation;
            const Arrival origin{map,{1,28,42}};
            const auto state = scene_state(flags,origin);
            map_state::Resolver resolver(state,fixture::records);
            const int point = relocation ? moved : original;
            const auto& actors = baked::grids(*floor).objects;
            int exits = 0;
            for (const auto& actor : actors) {
                if (baked::world_exit(actor) && actor.a == world && actor.b == point &&
                    actor.entity_id() >= first && actor.entity_id() <= last && resolver.active(*floor,actor)) ++exits;
            }
            check(exits == last - first + 1,"the castle border exposes one native destination for this relocation state");
            const auto* arrival = baked_nav::point_in(*baked::submap_by_map_id(world),point,resolver);
            if (!arrival) { check(false,"Figaro's border has its native landing"); continue; }
            baked_nav::MapGoal goal;
            goal.map_id = world;
            goal.cell = {1,arrival->tx,arrival->ty};
            const auto leg = exdeath_routes::route(map,origin.cell,state,goal,TargetKind::Spot);
            const auto& transfer = leg.pending.incoming_transition;
            check(leg.path.success && transfer && transfer->destination == world && transfer->arrival == goal.cell &&
                  transfer->entity_id >= first && transfer->entity_id <= last,
                  "Figaro reaches its correct World of Balance or World of Ruin landing before and after relocation");
        }
    }

    const auto* forest = baked::submap_by_map_id(353);
    for (const std::optional<int> completed : {std::optional<int>{},std::optional{0},std::optional{1}}) {
        Ff6Receipts flags;
        flags.fill(0);
        for (int receipt=0; receipt<123; ++receipt) flags[receipt] = 1;
        flags[123] = completed;
        const Arrival origin{353,{1,15,7}};
        const auto state = scene_state(flags, origin);
        map_state::Resolver resolver(state, fixture::records);
        const int dest = completed == 1 ? 1 : 354;
        const int entry = completed == 1 ? 13 : 1;
        const auto& grid = baked::grids(*forest);
        const auto* exit = baked::world_exit_at(grid,5,L"迷いの森3から迷いの森4orワールドマップへのGoto",16,7,dest);
        const auto* other = baked::world_exit_at(grid,5,L"迷いの森3から迷いの森4orワールドマップへのGoto",16,7,dest == 1 ? 354 : 1);
        check(exit && other && resolver.active(*forest,*exit) == completed.has_value() &&
              !resolver.active(*forest,*other), "Phantom Forest selects exactly the native train-dependent exit");
        if (!completed) continue;
        const auto* point = baked_nav::point_in(*baked::submap_by_map_id(dest),entry,resolver);
        if (!point) { check(false,"the Phantom Forest exit has its native arrival"); continue; }
        baked_nav::MapGoal goal;
        goal.map_id = dest;
        goal.cell = {point->layer ? point->layer : 1,point->tx,point->ty};
        const auto leg = exdeath_routes::route(origin.map,origin.cell,state,goal,TargetKind::Spot);
        const auto& transfer = leg.pending.incoming_transition;
        check(leg.path.success && transfer && transfer->destination == dest && transfer->entity_id == 5 &&
              transfer->arrival == goal.cell, "Phantom Forest reaches the correct native landing in each playable state");
    }

    const auto* world = baked::submap_by_map_id(1);
    for (const int aftermath : {0, 1}) {
        Ff6Receipts flags;
        flags.fill(0);
        flags[0] = 1;
        flags[226] = aftermath;
        const int destination = aftermath ? 149 : 143;
        const auto* castle = baked::submap_by_map_id(165);
        const auto& castle_grid = baked::grids(*castle);
        map_state::Resolver castle_state(scene_state(flags,{165,{1,15,29}}),fixture::records);
        for (int actor = 59; actor <= 67; ++actor) {
            const auto raw = L"帝国城から帝国首都ベクタへのGotoMap";
            const int x = actor - 48;
            const auto* active = baked::world_exit_at(castle_grid,actor,raw,x,30,destination);
            const auto* inactive = baked::world_exit_at(castle_grid,actor,raw,x,30,aftermath ? 143 : 149);
            check(active && inactive && active->b == 7 && castle_state.active(*castle,*active) && !castle_state.active(*castle,*inactive),
                  "every Imperial Palace exit selects the correct native version of Vector");
        }
        const auto* exit_point = baked_nav::point_in(*baked::submap_by_map_id(destination),7,castle_state);
        if (exit_point) {
            baked_nav::MapGoal gate;
            gate.map_id = destination;
            gate.cell = {exit_point->layer,exit_point->tx,exit_point->ty};
            const Cell origin{1,15,29};
            const auto result = exdeath_routes::route(165,origin,scene_state(flags,{165,origin}),gate,TargetKind::Spot);
            const auto& hop = result.pending.incoming_transition;
            check(result.path.success && hop && hop->destination == destination && hop->arrival == gate.cell &&
                  (hop->entity_id >= 59 && hop->entity_id <= 67) && result.path.full_description.find(L"warp") == std::wstring::npos,
                  "Palace to Vector reaches the native landing and speaks the ordinary exit action");
        } else check(false,"Palace has the native arrival point in both versions of Vector");
        for (const int id : {220, 221}) {
            const auto& grid = baked::grids(*world);
            const auto* arc = baked::world_exit_at(grid, id, L"帝国首都ベクタへのGotoMap", id == 220 ? 120 : 121, 187,
                                                   destination);
            if (!arc) { check(false, "Vector has both named native approach tiles"); continue; }
            const auto state = scene_state(flags, {1,{1,arc->tx,arc->ty}});
            map_state::Resolver resolver(state, fixture::records);
            check(resolver.active(*world,*arc) && resolver.transportation_mask(*world,*arc) == (uint64_t{1} << 1),
                  "Vector's active native arrival preserves the foot-only requirement");
            baked_nav::MapGoal goal;
            goal.map_id = 1;
            goal.cell = {1,arc->tx,arc->ty};
            goal.entity_id = id;
            goal.raw_name = baked::object_identifier(*arc);
            const auto approaches = std::array{
                Cell{1,arc->tx - 1,arc->ty}, Cell{1,arc->tx + 1,arc->ty},
                Cell{1,arc->tx,arc->ty - 1}, Cell{1,arc->tx,arc->ty + 1}
            };
            const bool reachable = std::any_of(approaches.begin(), approaches.end(), [&](Cell start) {
                const auto leg = exdeath_routes::route(1,start,state,goal,TargetKind::Transition);
                return leg.path.success && !leg.path.event_on_route && !leg.path.walk_phases.empty() &&
                       !leg.path.walk_phases.back().cells.empty() && leg.path.walk_phases.back().cells.back() == goal.cell;
            });
            check(reachable, "either version of Vector is reachable on foot without a separate event at its entrance");
        }
        if (aftermath) for (const Cell start_cell : {Cell{1,93,189}, Cell{1,120,188}, Cell{1,121,188}}) {
            const Arrival start{1,start_cell};
            auto after_crash=scene_state(flags,start);
            baked_nav::MapGoal palace;
            palace.map_id=165;
            palace.cell={1,8,18};
            palace.storyline=true;
            const auto first=exdeath_routes::route(start.map,start.cell,after_crash,palace,TargetKind::Interact);
            const auto& entrance=first.pending.incoming_transition;
            check(first.path.success && entrance && entrance->destination==149 &&
                  (entrance->entity_id==220 || entrance->entity_id==221),
                  "the reported post-crash route reaches the correct version of Vector through its own entrance");
            if (entrance) {
                const Arrival town{entrance->destination,entrance->arrival};
                const auto second=exdeath_routes::route(town.map,town.cell,scene_state(flags,town),palace,TargetKind::Interact);
                const auto& arrival=second.pending.incoming_transition;
                check(second.path.success && arrival && arrival->destination==165,
                      "Vector's north stairs complete the second leg to the palace after the crash");
                const auto* vector = baked::submap_by_map_id(town.map);
                const auto& exits = baked::grids(*vector).objects;
                const bool walks_north = !second.path.walk_phases.empty() &&
                    second.path.walk_phases.front().cells.size() > 1 &&
                    second.path.walk_phases.front().cells[1] == Cell{1,32,60};
                const bool takes_world_exit = std::any_of(second.path.walk_phases.begin(), second.path.walk_phases.end(),
                    [&](const auto& phase) {
                        return std::any_of(phase.cells.begin(), phase.cells.end(), [&](const auto& tile) {
                            return std::any_of(exits.begin(), exits.end(), [&](const auto& object) {
                                return object.type == baked::ObjType::GotoMap && object.a == 1 &&
                                    object.layer == tile.layer && object.contains(tile.x,tile.y);
                            });
                        });
                    });
                check(town.cell == Cell{1,32,61} && walks_north && !takes_world_exit,
                      "from either Vector entrance, the first walking step is north and the route avoids every south exit");
            }
        }
    }
}

void ruin_tomb()
{
    Ff6Receipts receipts;
    receipts.fill(0);
    for (const int flag : {0,50,136,297,300,306,336,337,339,340,341}) receipts[flag] = 1;
    Arrival tombstone{458,{1,7,11}};
    // Each native sluice updates the subsequent routing. None requires the
    // optional epitaph, its chest, or the lower-water receipt.
    constexpr std::array tomb_steps{
        Chapter{342,459,1,{}}, Chapter{343,463,24,{}},
        Chapter{344,463,1,{}}, Chapter{352,468,4,{}}
    };
    for (const auto& chapter : tomb_steps) {
        const bool reached = advance(receipts,tombstone,chapter);
        exdeath_routes::check(reached,"the required sluices and turtle lead to Dullahan with optional tasks open");
        if (!reached) return;
    }
    exdeath_routes::check(tombstone.tomb_turtle_crossed,
        "the Dullahan route performs the native turtle crossing before the boss");
    const auto follow_setzer = ff6_stage(receipts,tombstone.map);
    const auto marker = follow_setzer.objective ? replay(receipts,tombstone,*follow_setzer.objective) : std::nullopt;
    exdeath_routes::check(marker && marker->map == 468 && marker->cell == Cell{1,15,7},
        "Dullahan's actual exit leads to Setzer's memory scene");

    // Arrival in the memory is still before receipt 353. The moving
    // contact and later poses belong to the independently replayed guide.
    const auto memory = ff6_stage(receipts,577);
    exdeath_routes::check(memory.local_guide && memory.objective && memory.objective->map == 468,
        "Storyline hands off to the local guide throughout Setzer's memory");

    // The two last keyframes of the first Falcon flight set its transform
    // to x=-968,y=-968. Its native disembark command opens party selection.
    const auto& world = *baked::submap_by_map_id(2);
    const Cell flight_end = baked_nav::cell_of(world,{-968,-968,0},1);
    receipts[353] = 1;
    const Arrival falcon{2,flight_end,5,1};
    const auto tower_stage = ff6_stage(receipts,falcon.map);
    const auto pads = tower_stage.objective ? contacts(*tower_stage.objective,falcon.map) :
        std::vector<baked_nav::GuideTarget>{};
    bool reached_pad = false;
    if (pads.size() == 1 && pads.front().goal.entity_id == 162) {
        const auto& pad = pads.front();
        const auto approach = exdeath_routes::route(falcon.map,falcon.cell,scene_state(receipts,falcon),
                                                    pad.goal,pad.kind,false,falcon.vehicle);
        const auto& phases = approach.path.walk_phases;
        reached_pad = approach.path.success && !approach.path.required_trap && !phases.empty() &&
            !phases.back().cells.empty() && phases.back().cells.back() == Cell{1,137,198} &&
            phases.back().manual_after && phases.back().action_after == L"land";
        std::printf("  Falcon tower approach %d steps, success %d, land %d\n", approach.path.step_count,
                    approach.path.success, reached_pad);
    }
    exdeath_routes::check(flight_end == Cell{1,67,188} && reached_pad,
        "the Falcon's first flight reaches the exact Tower pad and gives the landing action");
    receipts[473] = 1;
    const auto tower = ff6_stage(receipts,542);
    exdeath_routes::check(tower.local_guide && tower.objective && tower.objective->map == 570,
        "the native three-party drop resumes Storyline under the Tower guide");
    receipts[591] = 1;
    exdeath_routes::check(ff6_stage(receipts,570).complete,
        "the native final battle receipt completes Storyline");
}
}

namespace {
void ruin_branches()
{
    using exdeath_routes::check;
    Ff6Receipts receipts;
    receipts.fill(0);
    for (const auto receipt : {0,1,2,3,4,5,6,9,10,11,12,13,14,50,66,67,68,69,136,137,138,
                                147,148,154,155,158,203,207,297,306}) receipts[receipt] = 1;
    map_state::Ff6ReunionState state;
    state.active_members = 3;
    const auto branch = [&](BranchId id, int map) {
        const auto options = ff6_branches(receipts, map, state);
        const auto found = std::find_if(options.begin(), options.end(), [id](const auto& entry) { return entry.id == id; });
        return found == options.end() ? Stage{} : found->stage;
    };
    check(branch(BranchId::Sabin, 2).objective && branch(BranchId::Terra, 2).objective,
          "early World of Ruin offers the two initial reunion journeys before the Falcon");
    check(!branch(BranchId::Locke, 2).objective && !branch(BranchId::KefkasTower, 2).objective,
          "the two native Falcon landing contacts require the Falcon");
    for (const auto receipt : {336,337,339,340,341,342,343,344,352,353}) receipts[receipt] = 1;
    const Arrival falcon{2,{1,67,188},5};
    {
        const auto& world = *baked::submap_by_map_id(falcon.map);
        int pads = 0;
        for (const auto& pad : baked::grids(world).objects) {
            if (pad.type != baked::ObjType::TransportationEventAction || (pad.a != 820 && pad.a != 994)) continue;
            ++pads;
            baked_nav::MapGoal goal;
            goal.map_id = falcon.map;
            goal.cell = {1,pad.tx,pad.ty};
            goal.entity_id = pad.entity_id();
            goal.object_type = int(pad.type);
            goal.raw_name = baked::object_identifier(pad);
            const auto result = exdeath_routes::route(falcon.map,falcon.cell,scene_state(receipts,falcon),
                goal,TargetKind::Infer,false,falcon.vehicle);
            const auto& phases = result.path.walk_phases;
            const bool success = baked::vehicle_pad_accepts(pad,falcon.vehicle) && result.path.success &&
                !result.path.next_map_id && !result.path.required_trap && !phases.empty() &&
                !phases.back().cells.empty() && phases.back().cells.back() == goal.cell &&
                phases.back().manual_after && phases.back().action_after == L"land";
            std::printf("  Falcon landing actor %d at %d,%d: %d\n",pad.entity_id(),pad.tx,pad.ty,success);
            check(success,"each distinct Falcon landing pad reaches its own native action");
        }
        check(pads == 30,"both full native Phoenix Cave and Kefka's Tower landing footprints are covered");

        const Arrival town{201,{1,0,0}};
        map_state::Resolver projection(scene_state(receipts,town),fixture::records);
        const auto world_rows = baked_nav::world_objects_snapshot(town.map,projection);
        int remote_pads = 0;
        for (const auto& row : world_rows) {
            if (row.map_id != 2 || row.type != baked::ObjType::TransportationEventAction) continue;
            ++remote_pads;
            check(row.world_exit && (row.dest_map_id == 497 || row.dest_map_id == 542) && row.event_type.empty(),
                  "remote world inventory publishes landing pads only as Map Exits");
        }
        check(remote_pads == 30,"World of Ruin inventory from town contains both complete landing footprints");
    }
    for (const auto& [id, expected] : {std::pair{BranchId::Sabin,201}, {BranchId::Terra,207},
                                    {BranchId::Cyan,278}, {BranchId::Relm,488}, {BranchId::Strago,488}}) {
        const auto stage = branch(id, falcon.map);
        const auto reached = stage.objective ? replay(receipts, falcon, *stage.objective) : std::nullopt;
        check(reached && reached->map == expected, "the Falcon reaches the branch's real first recruitment action");
    }
    const auto follow_reunion = [&](BranchId id, Arrival origin, std::initializer_list<int> next_maps) {
        for (const int next_map : next_maps) {
            const auto stage = branch(id, origin.map);
            const auto reached = stage.objective ? replay(receipts, origin, *stage.objective) : std::nullopt;
            if (!reached || reached->map != next_map || reached->vehicle > 1) return std::optional<Arrival>{};
            origin = *reached;
        }
        return std::optional{origin};
    };
    // Both branches must traverse the same real entrances and end at the
    // approach from which Confirm can interact with Mog's visible actor.
    const auto joined_mog = follow_reunion(BranchId::Mog, falcon, {3,637,318,319,319});
    const auto umaro_needs_mog = follow_reunion(BranchId::Umaro, falcon, {3,637,318,319,319});
    check(joined_mog && joined_mog->cell == Cell{1,30,11}, "Mog is reachable from the first Falcon flight");
    check(umaro_needs_mog && umaro_needs_mog->cell == Cell{1,30,11},
        "Umaro stays selected while guiding to the real Mog recruitment action");
    check(!branch(BranchId::Shadow, 2).objective, "Shadow cannot be recruited if he was left on the Floating Continent");
    receipts[298] = 1;
    const auto shadow = branch(BranchId::Shadow, 2);
    const auto rescued = shadow.objective ? replay(receipts, falcon, *shadow.objective) : std::nullopt;
    check(rescued && rescued->map == 488, "a saved Shadow first routes to the actual Veldt cave trigger");
    const auto relm = branch(BranchId::Relm, 2);
    const auto house = relm.objective ? replay(receipts, falcon, *relm.objective) : std::nullopt;
    check(house && house->map == 442, "Relm's Jidoor entrance is available when Shadow was saved");
    receipts[371] = receipts[533] = receipts[372] = 1;
    state.has_ichigeki = state.ichigeki_chest_open = false;
    // Both native rescue flights place the Falcon near Thamasa before
    // returning field control on the inn's upper floor.
    const Arrival inn{311,{2,14,9},1,1,false,{},false,Cell{1,250,231}};
    const auto approach = [&](BranchId id, Arrival origin, int destination) {
        const auto stage = branch(id, origin.map);
        const auto reached = stage.objective ? replay(receipts, origin, *stage.objective) : std::nullopt;
        return reached && reached->map == destination ? reached : std::nullopt;
    };
    const auto chest = approach(BranchId::Shadow, inn, 491);
    check(chest.has_value(), "from Thamasa's rescue return, Shadow can reach the actual Ichigeki chest");
    state.has_ichigeki = state.ichigeki_chest_open = true;
    const auto wager = branch(BranchId::Shadow, falcon.map);
    check(wager.objective && wager.objective->instruction == L"Wager Ichigeki and win the battle." &&
          approach(BranchId::Shadow, falcon, 279), "Shadow reaches the actual Coliseum wager contact with Ichigeki");
    receipts[375] = 1;
    check(branch(BranchId::Shadow, 279).complete, "the Coliseum victory receipt completes Shadow");

    receipts[298] = receipts[372] = 0;
    receipts[373] = 1;
    state.area_one = 1;
    const auto exterior = approach(BranchId::Relm, inn, 2);
    check(exterior.has_value(), "Relm leaves the World of Ruin Thamasa to reset the inn conversation");
    state.area_one = 0;
    check(exterior && approach(BranchId::Relm, *exterior, 305), "Relm returns to the actual Thamasa innkeeper");
    receipts[378] = 1;
    check(approach(BranchId::Relm, falcon, 442).has_value(), "the innkeeper unlocks Relm's mansion approach");
    receipts[379] = 1;
    const auto mansion = branch(BranchId::Relm, 442);
    check(mansion.local_guide && mansion.objective,
          "Relm's initial mansion scene hands off to the mansion guide before the final join");
    for (const auto id : {BranchId::Gau, BranchId::Gogo, BranchId::Locke, BranchId::KefkasTower}) {
        const auto stage = branch(id, falcon.map);
        const auto targets = stage.objective ? contacts(*stage.objective, falcon.map) : std::vector<baked_nav::GuideTarget>{};
        bool arrived = false;
        for (const auto& target : targets) {
            const auto landing = exdeath_routes::route(falcon.map, falcon.cell, scene_state(receipts, falcon),
                                                        target.goal, target.kind, false, falcon.vehicle);
            const auto& phases = landing.path.walk_phases;
            std::printf("  branch %d contact %d: %d steps, success %d | %s\n", static_cast<int>(id),
                        target.goal.entity_id, landing.path.step_count, landing.path.success,
                        text::to_utf8(landing.path.reason).c_str());
            if (!landing.path.success || phases.empty() || phases.back().cells.empty() ||
                phases.back().cells.back() != target.goal.cell) continue;
            const auto& last = phases.back();
            std::printf("  final vehicle %d, movement %d, action %s\n", last.transportation_id,
                        last.movement_transportation_id, text::to_utf8(last.action_after).c_str());
            if (id == BranchId::Gau || id == BranchId::Gogo) {
                const int foot = baked::attribute(baked::grids(*baked::submap_by_map_id(2)),
                                                  target.goal.cell.x, target.goal.cell.y);
                arrived = (foot == (id == BranchId::Gau ? 32 : 28)) && last.movement_transportation_id <= 1;
            } else {
                arrived = last.manual_after && last.action_after == L"land";
            }
            if (arrived) break;
        }
        check(arrived, "the Falcon reaches the verified field or landing input for Gau, Gogo, Locke or Kefka");
    }
    receipts[393] = receipts[391] = 1;
    state.active_members = 4;
    state.mog_active = state.relm_active = false;
    check(!branch(BranchId::Umaro, 2).instruction.empty() && !branch(BranchId::Strago, 2).instruction.empty() &&
          !branch(BranchId::Gau, 2).instruction.empty(), "the three native active-party gates give the pending action");
    state.mog_active = state.relm_active = true;
    check(approach(BranchId::Strago, falcon, 476).has_value(),
          "the Falcon reaches a real tower recruitment trigger with Relm in the active party");
    const auto from_air = follow_reunion(BranchId::Umaro, falcon, {3,18,19,20});
    const auto from_mog = joined_mog ? follow_reunion(BranchId::Umaro, *joined_mog, {3,18,19,20}) : std::nullopt;
    check(from_air && from_air->cell == Cell{1,35,30}, "Umaro reaches the real north-cliff arrival from the Falcon");
    check(from_mog && from_mog->cell == Cell{1,35,30}, "Umaro reaches the real north-cliff arrival from Mog's cave");
    const auto esper = from_air ? follow_reunion(BranchId::Umaro, *from_air, {20}) : std::nullopt;
    check(esper && esper->cell == Cell{1,19,14}, "Umaro hands off at the frozen esper's native battle trigger");
    receipts[395] = 1;
    const auto jump = branch(BranchId::Umaro, 20);
    check(jump.local_guide && jump.objective && jump.objective->contacts[0] == 26,
        "defeating the frozen esper hands off to the real Yeti's Cave entry choice");
    receipts[398] = 1;
    check(branch(BranchId::Umaro, 496).complete, "Umaro stays available until his native join receipt");
    receipts[398] = 0;
    receipts[370] = 1;
    check(branch(BranchId::Umaro, 20).local_guide && branch(BranchId::Strago, 476).instruction.empty() &&
          branch(BranchId::Gau, 2).complete, "a native join removes its choice while other prerequisites advance");
    receipts[392] = receipts[408] = receipts[410] = 1;
    check(branch(BranchId::Strago, 476).complete && branch(BranchId::Locke, 262).complete &&
          branch(BranchId::Gogo, 507).complete, "the tower, Kohlingen and Gogo native receipts retire their own branches");

    const auto lola = approach(BranchId::Cyan, falcon, 278);
    receipts[357] = 1;
    const auto letter = lola ? approach(BranchId::Cyan, *lola, 278) : std::nullopt;
    receipts[529] = 1;
    check(letter && approach(BranchId::Cyan, *letter, 278), "Cyan's branch reaches the letter and lets Lola retry a refusal");
    receipts[358] = 1;
    const auto pigeon = lola ? approach(BranchId::Cyan, *lola, 274) : std::nullopt;
    check(pigeon.has_value(), "Cyan's accepted letter returns to the actual Maranda pigeon");
    receipts[359] = 1;
    const auto zozo = approach(BranchId::Cyan, falcon, 383);
    check(zozo && branch(BranchId::Cyan, 383).local_guide,
          "the delivered letter reaches the Zozo entrance and hands off to the bird and Rust Rid guide");
    receipts[361] = 1;
    check(branch(BranchId::Cyan, 383).local_guide, "buying Rust Rid retains the local locked door handoff");
    receipts[362] = 1;
    check(branch(BranchId::Cyan, 474).local_guide, "the same guide reaches Cyan on the summit after unlocking the door");
    receipts[365] = 1;
    check(branch(BranchId::Cyan, 474).complete, "Cyan's join completes Storyline before the optional key and treasure");
}
}

#include "ff6_navigation_approaches.inl"

int main(int argc, char** argv)
{
    print_navigation_states = argc == 2 && std::string_view(argv[1]) == "--navigation-states";
    const bool diagnose = argc == 5 && std::string_view(argv[4]) == "--diagnose";
    const bool audit = (argc == 4 || diagnose) && std::string_view(argv[1]) == "--navigation-approaches";
    const bool latency = argc == 2 && std::string_view(argv[1]) == "--latency";
    if (argc != 1 && !print_navigation_states && !audit && !latency) return 2;
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const auto read = [](const char* path) {
        std::ifstream input(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input), {});
    };
    const auto maps = read("data/ff6/maps.bin");
    if (!baked::load(maps.data(), maps.size()) || !json::parse(read("data/ff6/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF6;
    baked_nav::prepare_floating_connections();
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    if (latency) {
        std::thread worker(&navigation_latency_cases);
        worker.join();
        return fixture::wrong_owner || exdeath_routes::failures ? 1 : 0;
    }
    if (audit) {
        int status = 2;
        std::thread worker([&] { status = audit_approaches(argv[2],argv[3],diagnose); });
        worker.join();
        return status;
    }
    std::thread worker([] {
        narshe_opening();
        after_moogle_defense();
        figaro_native_contacts();
        figaro_chocobo_after_battle();
        figaro_entrance_states();
        blackjack_cargo_exit_states();
        scenario_choice();
        scenario_approaches();
        baren_falls_return();
        ruin_entry();
        ruin_figaro_exit_states();
        scripted_world_exit_states();
        ruin_tomb();
        ruin_branches();
        party_scene_contacts();
        storyline_character_branches();
        blackjack_cabins_and_observation_post();
    });
    worker.join();
    blackjack_autowalk_from_narshe();
    std::printf("FFVI Storyline: %d checks, %d production legs, %d failures, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures, fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 1 : 0;
}
