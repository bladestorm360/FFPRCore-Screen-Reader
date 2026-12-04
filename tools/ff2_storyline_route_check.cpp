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
    state.scenario[110] = receipts[32]; // The Kashuan exit also starts the Dreadnought pursuit.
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
    const exdeath_routes::RouteObservations observations{
        std::span<const int>{automatic}.first(owned)
    };
    std::set<std::tuple<int, int, int, int>> visited;
    for (int leg = 0; leg < 32; ++leg) {
        if (!visited.emplace(from.map, from.cell.layer, from.cell.x, from.cell.y).second) return {};
        const auto* room = baked::submap_by_map_id(from.map);
        if (!room) return {};
        const auto targets = contacts(objective, from.map);
        if (targets.size() != 1) return {};
        const auto& target = targets.front();
        const auto state = quest_state(receipts, *room);
        const auto result = exdeath_routes::route(from.map, from.cell, state, target.goal, target.kind,
                                                  false, 1, {}, {}, {}, {}, 4, {}, observations);
        const auto& path = result.path;
        std::printf("%ls from %d/L%d,%d,%d -> %d, %d steps | %ls %ls\n", objective.label.data(),
                    from.map, from.cell.layer, from.cell.x, from.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || path.npc_approach || path.required_trap || path.walk_phases.empty()) return {};
        const auto& phase = path.walk_phases.back();
        if (phase.cells.empty()) return {};
        if (!path.next_map_id) {
            const auto& actor = phase.arrival_interaction;
            const auto end = phase.cells.back();
            std::printf("  endpoint L%d,%d,%d, objective actor %d at L%d,%d,%d\n", end.layer, end.x, end.y,
                        result.goal.entity_id, result.goal.cell.layer, result.goal.cell.x, result.goal.cell.y);
            if (from.map != objective.map) return {};
            if (objective.kind != TargetKind::Interact) {
                if (end != result.goal.cell) return {};
                return Arrival{from.map, end};
            }
            if (!actor || actor->entity_id != result.goal.entity_id ||
                actor->cell != result.goal.cell || actor->object_type != static_cast<int>(objective.object_type)) return {};
            return Arrival{from.map, end};
        }
        const auto& transfer = result.pending.incoming_transition;
        if (!transfer || transfer->destination != path.next_map_id || transfer->random_transfer ||
            transfer->entry != phase.cells.back()) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id,
                    transfer->arrival.layer, transfer->arrival.x, transfer->arrival.y);
        if (objective.kind == TargetKind::Transition && from.map == objective.map &&
            transfer->entity_id == result.goal.entity_id)
            return Arrival{transfer->destination, transfer->arrival};
        from = {transfer->destination, transfer->arrival};
    }
    return {};
}

void audit_dreadnought()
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
                                  receipt_base + 36};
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
    }
    const auto next = ff2_stage(receipts, learned);
    check(next.objective && static_cast<int>(next.objective->id) == keyword_base + 9,
          "the king's scene selects the Dragoons keyword");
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
    std::thread worker(audit_dreadnought);
    worker.join();
    const int failures = exdeath_routes::failures;
    std::printf("FFII opening through the Dreadnought: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
