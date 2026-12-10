// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"
#include <set>
#include <tuple>

namespace {
using namespace field;
using namespace field::storyline;
using baked_route::Cell;

struct Arrival {
    int map;
    Cell cell;
    std::optional<Cell> ship{};
    int vehicle = 1;
    std::optional<Cell> airship{};
};

map_state::Flags quest_state(const Ff2Receipts& receipts, const baked::Submap& room)
{
    map_state::Flags state;
    state.scenario.fill(0);
    state.treasure.fill(0);
    state.global.fill(0);
    state.area.fill(0);
    state.local.fill(0);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.treasure[501] = receipts[5]; // Scott's ring.
    state.treasure[500] = receipts[9]; // Minwu's Canoe.
    state.treasure[38] = receipts[13]; // Semitt Falls chest.
    state.treasure[41] = receipts[17]; // Bafsk pass.
    state.treasure[37] = receipts[23]; // Snowcraft.
    state.treasure[234] = receipts[25]; // Goddess's Bell.
    state.treasure[65] = receipts[30]; // Egil's Torch chest.
    state.treasure[502] = receipts[31]; // Sunfire.
    state.treasure[235] = receipts[43]; // The wyvern pendant.
    state.treasure[503] = receipts[44]; // The wyvern egg.
    state.treasure[28] = receipts[57]; // The White Mask chest.
    state.treasure[509] = receipts[60]; // The Black Mask.
    state.treasure[123] = receipts[62]; // The crystal rod chest.
    state.treasure[504] = receipts[72]; // The Ultima Tome.
    state.treasure[505] = receipts[73]; // The mirror summons the wyvern.
    state.scenario[110] = receipts[32]; // The Kashuan exit also starts the Dreadnought pursuit.
    state.scenario[116] = receipts[44]; // The wyvern's exchange enables the Life Spring sequence.
    state.scenario[120] = receipts[75]; // The Cyclone victory activates its aftermath.
    state.scenario[769] = receipts[77] == 1 && receipts[78] == 0; // Palamecia's entrance-to-pit sequence.
    state.scenario[927] = receipts[77] == 1 && receipts[79] == 0; // The party is still inside Palamecia.
    state.scenario[924] = receipts[80];
    state.scenario[925] = receipts[81];
    state.current_map_id = room.first_map_id;
    const auto* record = fixture::records.get(baked::str(room.name));
    const auto* area = record ? record->get(L"area_id") : nullptr;
    state.current_area_id = room.world ? 1 : area ? static_cast<int>(area->n) : 0;
    return state;
}

std::optional<Arrival> replay(const Ff2Receipts& receipts, Arrival from, const Objective& objective)
{
    const std::array automatic{baked::transport(2)->group, baked::transport(5)->group};
    const size_t owned = receipts[23] == 1 ? 2 : receipts[9] == 1 ? 1 : 0;
    std::set<std::tuple<int, int, int, int>> visited;
    for (int leg = 0; leg < 32; ++leg) {
        if (!visited.emplace(from.map, from.cell.layer, from.cell.x, from.cell.y).second) return {};
        const auto* room = baked::submap_by_map_id(from.map);
        if (!room) return {};
        const auto targets = contacts(objective, from.map);
        if (targets.size() != 1) return {};
        const auto& target = targets.front();
        const auto state = quest_state(receipts, *room);
        exdeath_routes::RouteObservations observations{std::span<const int>{automatic}.first(owned)};
        if (from.airship) observations.additional_vehicle = exdeath_routes::ParkedVehicle{3,1,*from.airship};
        const bool followed_child = from.map == 176 && target.goal.map_id == 176 && target.goal.entity_id == 32 &&
                                    receipts[41] == 1 && receipts[42] == 0;
        const std::optional<Cell> observed = followed_child ? std::optional<Cell>{{0,16,14}} : std::nullopt;
        const auto result = exdeath_routes::route(from.map, from.cell, state, target.goal, target.kind,
                                                  false, from.vehicle, {}, observed, {}, from.ship, 4, {}, observations);
        const auto& path = result.path;
        const int receipt = static_cast<int>(objective.id)-static_cast<int>(ObjectiveId::Ff2Scenario);
        std::printf("%ls from %d/L%d,%d,%d -> %d, %d steps | %ls %ls\n", objective.label.data(),
                    from.map, from.cell.layer, from.cell.x, from.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || path.npc_approach || (path.required_trap && receipt!=78) || path.walk_phases.empty()) return {};
        if (room->world) {
            for (const auto& part : path.walk_phases) {
                if (part.cells.empty()) continue;
                if (part.movement_transportation_id == 4) {
                    from.ship = part.cells.back();
                    from.vehicle = 4;
                    std::printf("  ship reaches %d,%d\n", from.ship->x, from.ship->y);
                }
                if (part.vehicle_before == route_progress::VehicleAction::WalkOff) from.vehicle = 1;
                if (part.vehicle_before == route_progress::VehicleAction::ConfirmBoard && part.transportation_id == 3)
                    from.vehicle = 3;
                if (part.vehicle_before == route_progress::VehicleAction::ConfirmLand && part.transportation_id == 3) {
                    if (!part.action_cell) return {};
                    from.airship=*part.action_cell;
                    from.vehicle=1;
                }
            }
        }
        const auto& phase = path.walk_phases.back();
        if (phase.cells.empty()) return {};
        if (receipt == 77 && from.map == 1) {
            // This pad's native landing command starts the scene itself. The
            // planner ends the aircraft phase there with a manual land action.
            if (result.goal.entity_id != 49 || from.vehicle != 3 || phase.movement_transportation_id != 3 ||
                phase.cells.back() != result.goal.cell || !phase.manual_after || phase.action_after != L"land") return {};
            std::printf("  land at the native Palamecia pad, arrival L0,10,29\n");
            return Arrival{276,{0,10,29},from.ship,1,result.goal.cell};
        }
        if (!path.next_map_id) {
            const auto& actor = phase.arrival_interaction;
            const auto end = phase.cells.back();
            std::printf("  endpoint L%d,%d,%d, objective actor %d at L%d,%d,%d\n", end.layer, end.x, end.y,
                        result.goal.entity_id, result.goal.cell.layer, result.goal.cell.x, result.goal.cell.y);
            if (from.map != objective.map) return {};
            if (objective.kind != TargetKind::Interact) {
                if (end != result.goal.cell) return {};
                if (receipt == 78 || receipt == 81) {
                    // A route targeting a step event directly ends on its
                    // trigger. Follow that exact actor's native continuation.
                    const int destination = receipt == 78 ? 282 : 314;
                    const Cell ready = receipt == 78 ? Cell{0,10,6} : Cell{0,9,9};
                    const auto& objects = baked::grids(*room).objects;
                    const auto trigger = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                        return object.type == baked::ObjType::Warp && object.entity_id() == result.goal.entity_id &&
                               object.layer == end.layer && object.contains(end.x, end.y) &&
                               (object.d & 255) == 1 && object.a == destination && object.b == 1;
                    });
                    if (trigger == objects.end() ||
                        !map_state::Resolver(state, fixture::records).active(*room, *trigger)) return {};
                    return Arrival{destination, ready, from.ship, 1, from.airship};
                }
                return Arrival{from.map, end, from.ship, from.vehicle, from.airship};
            }
            if (!actor || actor->entity_id != result.goal.entity_id || actor->cell != result.goal.cell) return {};
            auto expected_type = objective.object_type;
            if (expected_type == baked::ObjType::Warp) {
                // Scripted travel has a physical actor and a baked edge.
                const auto& grid = baked::grids(*room);
                const auto edge = std::find_if(grid.objects.begin(), grid.objects.end(), [&](const auto& object) {
                    return object.type == expected_type && object.entity_id() == actor->entity_id &&
                           object.contains(actor->cell.x, actor->cell.y);
                });
                const auto* physical = edge == grid.objects.end() ? nullptr : baked_nav::manual_warp_actor(grid, *edge);
                if (!physical) return {};
                expected_type = physical->type;
                if (receipt == 80) {
                    if (edge->a != 288 || edge->b != 1 || phase.movement_transportation_id > 1 ||
                        actor->object_type != static_cast<int>(expected_type)) return {};
                    return Arrival{288, {0,11,24}, from.ship, 1, from.airship};
                }
            }
            if (actor->object_type != static_cast<int>(expected_type)) return {};
            return Arrival{from.map, end, from.ship, from.vehicle, from.airship};
        }
        const auto& transfer = path.required_trap ? result.pending.incoming_trap : result.pending.incoming_transition;
        if (!transfer || transfer->destination != path.next_map_id || transfer->random_transfer ||
            transfer->entry != phase.cells.back()) return {};
        if (path.required_trap && (from.map!=280 || transfer->entity_id!=3 || transfer->destination!=282)) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id,
                    transfer->arrival.layer, transfer->arrival.x, transfer->arrival.y);
        if (from.map == objective.map && transfer->entity_id == result.goal.entity_id)
            return Arrival{transfer->destination, transfer->arrival, from.ship,1,from.airship};
        from = {transfer->destination, transfer->arrival, from.ship,1,from.airship};
    }
    return {};
}

void audit_final(Ff2Receipts receipts, Ff2Keywords learned, Arrival party)
{
    using exdeath_routes::check;
    constexpr int base=static_cast<int>(ObjectiveId::Ff2Scenario);
    constexpr int jade_word=static_cast<int>(ObjectiveId::Ff2Keyword)+12;
    constexpr std::array sequence{base+77,base+78,base+79,jade_word,base+80,base+81,base+82};
    party.airship=Cell{1,148,58}; // Cid's native award parks vehicle 3 while the party remains in Paul's house.
    for(const int expected:sequence) {
        const auto stage=ff2_stage(receipts,learned);
        const bool exact=stage.objective&&static_cast<int>(stage.objective->id)==expected;
        check(exact,"the late FFII native receipt selects the actual next storyline contact");
        if(!exact)return;
        const auto reached=replay(receipts,party,*stage.objective);
        check(reached.has_value(),"the previous late-story scene links to the actual next action");
        if(!reached)return;
        party=*reached;
        if(expected==jade_word) {
            learned[12]=true;
            continue;
        }
        const int receipt=expected-base;
        receipts[receipt]=1;
        // Each pose is the ready placement in the named native continuation
        // after confirming the route to its actual initiating contact.
        if (receipt == 77) {
            const bool arrived = party.map == 276 && party.cell == Cell{0,10,29};
            check(arrived, "the real Palamecia landing enters the castle");
            if (!arrived) return;
        }
        if (receipt == 78) {
            check(party.map == 282, "the scripted Palamecia fall lands on 3F");
            if (party.map != 282) return;
            party.cell = {0,10,6};
        }
        if (receipt == 79) party = {40,{0,22,15},party.ship,1,Cell{1,71,81}};
        if (receipt == 80) {
            const bool arrived = party.map == 288 && party.cell == Cell{0,11,24};
            check(arrived, "the Jade Passage entrance returns control inside the cave");
            if (!arrived) return;
        }
        if (receipt == 81) {
            check(party.map == 314, "the Jade Passage exit transfers to Pandaemonium");
            if (party.map != 314) return;
            party.cell = {0,9,9};
        }
    }
    check(ff2_stage(receipts,learned).complete,"the final native receipt completes FFII Storyline");
}

void audit_cyclone()
{
    using exdeath_routes::check;
    constexpr int receipt_base = static_cast<int>(ObjectiveId::Ff2Scenario);
    constexpr int keyword_base = static_cast<int>(ObjectiveId::Ff2Keyword);
    constexpr std::array sequence{keyword_base, receipt_base + 4, receipt_base + 5, receipt_base + 6,
                                  keyword_base + 1, receipt_base + 8, receipt_base + 9,
                                  receipt_base + 11, receipt_base + 12, receipt_base + 13, receipt_base + 14,
                                  keyword_base + 2, receipt_base + 15, receipt_base + 16, receipt_base + 17,
                                  receipt_base + 19, keyword_base + 4, keyword_base + 6, keyword_base + 5,
                                  receipt_base + 21, receipt_base + 22, receipt_base + 23, receipt_base + 24,
                                  receipt_base + 25, receipt_base + 26, receipt_base + 27, receipt_base + 28,
                                  receipt_base + 29, receipt_base + 30, receipt_base + 31, receipt_base + 32,
                                  receipt_base + 33, receipt_base + 100, receipt_base + 34, receipt_base + 35,
                                  receipt_base + 36, keyword_base + 9, receipt_base + 39, receipt_base + 40,
                                  receipt_base + 41, receipt_base + 42, keyword_base + 10, receipt_base + 43,
                                  receipt_base + 44, receipt_base + 45, receipt_base + 46, receipt_base + 47,
                                  receipt_base + 48, receipt_base + 49, receipt_base + 50, receipt_base + 51,
                                  receipt_base + 52, keyword_base + 7, keyword_base + 13, keyword_base + 14,
                                  receipt_base + 56, receipt_base + 57, receipt_base + 58, receipt_base + 59,
                                  receipt_base + 60, receipt_base + 61, receipt_base + 62,
                                  receipt_base + 63, receipt_base + 64, receipt_base + 65, receipt_base + 66,
                                  receipt_base + 67, receipt_base + 68, receipt_base + 69, receipt_base + 70,
                                  receipt_base + 71, receipt_base + 72, keyword_base + 11, receipt_base + 73,
                                  receipt_base + 74, receipt_base + 75, receipt_base + 76};
    Ff2Receipts receipts;
    receipts.fill(0);
    Ff2Keywords learned;
    learned.fill(false);
    receipts[0] = 1;
    Arrival party{6, {0,13,19}}; // The native Altair recovery cutscene places the leader here.
    for (const int expected : sequence) {
        const auto stage = ff2_stage(receipts, learned);
        const bool matches = stage.objective && static_cast<int>(stage.objective->id) == expected;
        check(matches, "the preceding FFII receipt or learned word selects the next plot action");
        if (!matches) return;
        if (stage.advice)
            check(replay(receipts, party, *stage.advice).has_value(), "Josef's optional clue is reachable from Altair");
        if (expected == receipt_base + 12) {
            auto before_rescue = receipts;
            before_rescue[11] = 0;
            auto after_victory = receipts;
            after_victory[12] = 1;
            check(!replay(before_rescue, party, *stage.objective) && !replay(after_victory, party, *stage.objective),
                  "the Sergeant encounter exists only between the captive rescue and its victory");
        }
        if (expected == receipt_base + 32) {
            auto before_sunfire = receipts;
            before_sunfire[31] = 0;
            auto after_pursuit = receipts;
            after_pursuit[32] = 1;
            check(!replay(before_sunfire, party, *stage.objective) && !replay(after_pursuit, party, *stage.objective),
                  "the scripted doorway is available only between collecting Sunfire and the pursuit");
        }
        const auto reached = replay(receipts, party, *stage.objective);
        check(reached.has_value(), "the previous scene links to the real interaction");
        if (!reached) return;
        party = *reached;
        if (expected >= keyword_base) {
            learned[expected - keyword_base] = true;
            continue;
        }
        const int receipt = expected - receipt_base;
        receipts[receipt] = 1;
        // Actual placement after the ring, audience, and recruitment scenes.
        if (receipt == 5) party = {27, {0,22,24}};
        if (receipt == 6) party = {6, {0,11,9}};
        if (receipt == 9) party = {6, {0,9,8}};
        if (receipt == 11) party = {132, {0,14,7}};
        if (receipt == 14) party.cell.y += 4; // Tobul's acceptance moves the leader toward the shop exit.
        if (receipt == 16) party = {1, {1,171,53}}; // The launch scene returns to world point 24.
        if (receipt == 22) party = {118, {0,23,7}}; // Josef finishes at the snowcraft passage.
        if (receipt == 24) party = {147, {1,34,29}};
        if (receipt == 25) party = {147, {1,34,27}};
        if (receipt == 28) party = {156, {0,10,8}};
        if (receipt == 29) party = {150, {0,5,14}};
        if (receipt == 31) party = {149, {0,22,17}};
        if (receipt == 32) party = {1, {1,199,109}}; // Kashuan's scripted pursuit, after the native exit.
        if (receipt == 33) {
            ++party.cell.x;
            --party.cell.y; // The accepted pass has a short movement past the guard.
        }
        if (receipt == 34) party = {169, {0,26,28}};
        if (receipt == 35) party = {1, {1,91,118}}; // The destruction scene returns outside Altair.
        if (receipt == 36) party = {325, {0,34,15}}; // The king's scene returns to point 4.
        if (receipt == 39) party = {112, {1,12,27}};
        if (receipt == 40) party = {1, {1,126,129}, Cell{1,126,129}, 4};
        if (receipt == 44) party.cell = {0,9,11};
        if (receipt == 45) party.cell = {1,29,8};
        if (receipt == 48) party = {192, {0,12,26}, party.ship};
        if (receipt == 49) party.cell.y += 2;
        if (receipt == 52) party.cell = {0,24,12};
        if (receipt == 59) party.cell = {0,9,18};
        if (receipt == 63) party = {228, {0,33,30}, party.ship};
        if (receipt == 64) party.cell = {0,27,17};
        if (receipt == 65) party.cell = {0,18,19};
        if (receipt == 66) party = {1, {1,57,133}, Cell{1,57,133}, 4};
        if (receipt == 67) party = {231, {0,22,30}, party.ship};
        if (receipt >= 68 && receipt <= 70) party.cell = {0,7,15};
        if (receipt == 71) party.cell = {0,20,16};
        if (receipt == 72) party.cell = {0,19,18};
        if (receipt == 73) party = {1, {1,71,76}, party.ship};
        if (receipt == 74) party = {265, {0,9,19}, party.ship};
        if (receipt == 75) party = {43, {0,26,12}, party.ship};
        if (receipt == 76) party.cell = {0,15,13};
    }
    const auto next = ff2_stage(receipts, learned);
    check(next.objective && static_cast<int>(next.objective->id) == receipt_base + 77,
          "Cid's airship award selects the native Palamecia landing");
    audit_final(receipts,learned,party);
}

std::string contents(const char* path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), {}};
}
}

int main()
{
    const auto maps = contents("data/ff2/maps.bin");
    if (!baked::load(maps.data(), maps.size()) ||
        !json::parse(contents("data/ff2/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF2;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(audit_cyclone);
    worker.join();
    const int failures = exdeath_routes::failures;
    std::printf("FFII campaign route replay: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
