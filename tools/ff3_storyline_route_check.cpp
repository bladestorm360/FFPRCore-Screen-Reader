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

map_state::Flags quest_state(const Ff3Receipts& receipts, const baked::Submap& room)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.local.fill(0);
    flags.area.fill(0);
    flags.treasure.fill(0);
    for (size_t i = 0; i < receipts.size(); ++i) flags.scenario[i] = receipts[i];
    flags.scenario[918] = receipts[0]; // The opening continuation enables the rock scene.
    flags.current_map_id = room.first_map_id;
    const auto* record = fixture::records.get(baked::name_of(room));
    if (const auto* area = record ? record->get(L"area_id") : nullptr) flags.current_area_id = int(area->n);
    return flags;
}

std::optional<Arrival> replay(const Ff3Receipts& receipts, Arrival here, const Objective& objective)
{
    std::set<std::tuple<int, int, int, int>> visited;
    for (int leg = 0; leg < 48; ++leg) {
        if (!visited.emplace(here.map, here.cell.layer, here.cell.x, here.cell.y).second) return {};
        const auto* room = baked::submap_by_map_id(here.map);
        const auto candidates = contacts(objective, here.map);
        if (!room || candidates.size() != 1) return {};
        const auto& target = candidates.front();
        const auto state = quest_state(receipts, *room);
        const auto planned = exdeath_routes::route(here.map, here.cell, state, target.goal, target.kind);
        const auto& path = planned.path;
        std::printf("%ls from %d/L%d,%d,%d -> %d, %d steps | %ls %ls\n", objective.label.data(),
                    here.map, here.cell.layer, here.cell.x, here.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || path.required_trap || path.npc_approach || path.walk_phases.empty()) return {};
        const auto& phase = path.walk_phases.back();
        if (phase.cells.empty()) return {};
        const Cell end = phase.cells.back();
        if (path.next_map_id) {
            const auto& crossing = planned.pending.incoming_transition;
            if (!crossing || crossing->destination != path.next_map_id || crossing->random_transfer || crossing->entry != end)
                return {};
            here = {crossing->destination, crossing->arrival};
            continue;
        }
        if (here.map != target.goal.map_id || planned.goal.entity_id != target.goal.entity_id) return {};
        if (target.kind == TargetKind::Interact) {
            const auto& actor = phase.arrival_interaction;
            if (!actor || actor->entity_id != target.goal.entity_id || actor->cell != target.goal.cell ||
                actor->object_type != static_cast<int>(objective.object_type)) return {};
        } else if (end != target.goal.cell) {
            return {};
        }
        return Arrival{here.map, end};
    }
    return {};
}

void audit_opening()
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    Ff3Receipts receipts;
    receipts.fill(0);
    receipts[0] = 1;
    // The opening moves the controlled party from (21,30) six tiles west
    // and one north. The first battle and regroup preserve that position.
    Arrival party{153, {1,15,29}};
    for (const int receipt : {1, 2, 6, 8, 9, 10, 11}) {
        const auto stage = ff3_stage(receipts, party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "the prior FFIII receipt selects the actual next objective");
        if (!selected) return;
        if (stage.advice) {
            const auto clue = replay(receipts, party, *stage.advice);
            check(clue.has_value(), "the optional dialogue is reachable from the same active chapter");
            if (!clue) return;
        }
        const auto reached = replay(receipts, party, *stage.objective);
        check(reached.has_value(), "the native arrival connects to the intended FFIII interaction or trigger");
        if (!reached) return;
        receipts[receipt] = 1;
        party = *reached;
        if (receipt == 1) party.cell = {1,15,14}; // sc_e_0002 places the leader in front of the rock.
        if (receipt == 6) party.cell = {1,10,16}; // The Land Turtle's victory continuation restores the leader here.
        if (receipt == 8) party.cell = {1,10,12}; // The Wind Crystal's continuation regathers the party here.
    }
    const auto next = ff3_stage(receipts, party.map);
    check(next.objective && static_cast<int>(next.objective->id) == base + 194,
          "Cid's native conversation selects his desert airship");
}

std::string contents(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(file), {}};
}
}

int main()
{
    const auto maps = contents("data/ff3/maps.bin");
    if (!baked::load(maps.data(), maps.size()) ||
        !json::parse(contents("data/ff3/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF3;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(audit_opening);
    worker.join();
    std::printf("FFIII opening replay: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures, fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
