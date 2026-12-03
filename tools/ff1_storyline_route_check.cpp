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

bool replay(const Ff1Receipts& receipts, Arrival origin, const Objective& objective)
{
    std::set<std::tuple<int, int, int, int>> visited;
    for (int count = 0; count < 32; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y).second) return false;
        const auto* room = baked::submap_by_map_id(origin.map);
        if (!room) return false;
        auto state = scene_state(receipts, *room);
        state.current_map_id = origin.map;
        Planned leg;
        for (const auto& target : contacts(objective, origin.map)) {
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%ls from %d/L%d,%d,%d -> %d in %d steps | %ls %ls\n", objective.label.data(),
                    origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, path.next_map_id,
                    path.step_count, path.reason.c_str(), path.error.c_str());
        if (!path.success || path.npc_approach || path.required_trap || path.walk_phases.empty()) return false;
        if (!path.next_map_id) {
            const auto& end = path.walk_phases.back().cells;
            if (!end.empty())
                std::printf("  endpoint L%d,%d,%d for map %d actor %d at L%d,%d,%d\n",
                            end.back().layer, end.back().x, end.back().y, leg.goal.map_id, leg.goal.entity_id,
                            leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y);
            return reaches_contact(leg, objective, origin.map);
        }
        const auto& transition = leg.pending.incoming_transition;
        if (!transition || transition->random_transfer || transition->destination != path.next_map_id) return false;
        const auto& cells = path.walk_phases.back().cells;
        if (cells.empty() || cells.back() != transition->entry) return false;
        std::printf("  exit %d, arrival L%d,%d,%d\n", transition->entity_id,
                    transition->arrival.layer, transition->arrival.x, transition->arrival.y);
        origin = {transition->destination, transition->arrival};
    }
    return false;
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
    for (const auto& chapter : chapters) {
        const auto stage = ff1_stage(receipts, chapter.origin.map);
        const bool matches = stage.objective && stage.objective->id == chapter.objective;
        exdeath_routes::check(matches, "the prior native scene selects the expected FF1 objective");
        if (!matches) return;
        if (stage.advice)
            exdeath_routes::check(replay(receipts, chapter.origin, *stage.advice), "the optional Cornelia clue is reachable before the objective");
        exdeath_routes::check(replay(receipts, chapter.origin, *stage.objective), "the FF1 chapter reaches its native interaction or walk trigger");
        receipts[chapter.completion] = 1;
        if (chapter.completion == 2) receipts[3] = 1; // Garland's return completes in the throne room.
        if (chapter.completion == 6) receipts[4] = 1; // The bridge is present on the following route.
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
    std::printf("FFI opening: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, failures, fixture::wrong_owner.load());
    return failures || fixture::wrong_owner ? 3 : 0;
}
