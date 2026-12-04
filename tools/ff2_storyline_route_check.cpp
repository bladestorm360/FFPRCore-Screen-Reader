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
    state.current_map_id = room.first_map_id;
    const auto* record = fixture::records.get(baked::str(room.name));
    const auto* area = record ? record->get(L"area_id") : nullptr;
    state.current_area_id = room.world ? 1 : area ? static_cast<int>(area->n) : 0;
    return state;
}

std::optional<Arrival> replay(const Ff2Receipts& receipts, Arrival from, const Objective& objective)
{
    const std::array canoe{baked::transport(2)->group};
    const exdeath_routes::RouteObservations observations{
        receipts[9] == 1 ? std::span<const int>{canoe} : std::span<const int>{}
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
            if (from.map != objective.map || !actor || actor->entity_id != result.goal.entity_id ||
                actor->cell != result.goal.cell || actor->object_type != static_cast<int>(objective.object_type)) return {};
            return Arrival{from.map, end};
        }
        const auto& transfer = result.pending.incoming_transition;
        if (!transfer || transfer->destination != path.next_map_id || transfer->random_transfer ||
            transfer->entry != phase.cells.back()) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id,
                    transfer->arrival.layer, transfer->arrival.x, transfer->arrival.y);
        from = {transfer->destination, transfer->arrival};
    }
    return {};
}

void audit_mythril()
{
    using exdeath_routes::check;
    constexpr int receipt_base = static_cast<int>(ObjectiveId::Ff2Scenario);
    constexpr int keyword_base = static_cast<int>(ObjectiveId::Ff2Keyword);
    constexpr std::array sequence{keyword_base, receipt_base + 4, receipt_base + 5, receipt_base + 6,
                                  keyword_base + 1, receipt_base + 8, receipt_base + 9,
                                  receipt_base + 11, receipt_base + 12, receipt_base + 13, receipt_base + 14};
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
    }
    const auto next = ff2_stage(receipts, learned);
    check(next.objective && static_cast<int>(next.objective->id) == keyword_base + 2,
          "the mythril handover selects the next native Dreadnought word");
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
    std::thread worker(audit_mythril);
    worker.join();
    const int failures = exdeath_routes::failures;
    std::printf("FFII opening through Mythril: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
