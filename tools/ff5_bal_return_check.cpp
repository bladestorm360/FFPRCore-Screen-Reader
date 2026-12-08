// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"

namespace {
using namespace field;
using namespace field::storyline;
using exdeath_routes::check;

void verify_moat_treasure()
{
    using baked_route::Cell;
    using baked_nav::MapGoal;
    constexpr Cell courtyard_entry{2,20,50}, pond{2,13,39}, moat{1,12,10};
    constexpr Cell pickup{1,40,19}, approach{1,41,19}, bank{2,14,37};
    const auto& castle = *baked::submap_by_map_id(167);
    const auto& objects = baked::grids(castle).objects;
    const auto treasure = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
        return object.type == baked::ObjType::TreasureBox && object.entity_id() == 117;
    });
    check(treasure != objects.end() && baked::pickup_treasure(*treasure) &&
          Cell{treasure->layer,treasure->tx,treasure->ty} == pickup, "the listed treasure is the loose moat pickup");
    if (treasure == objects.end()) return;
    MapGoal goal;
    goal.map_id = 167;
    goal.cell = pickup;
    goal.examine = true;
    goal.entity_id = treasure->entity_id();
    goal.raw_name = baked::object_identifier(*treasure);
    goal.object_type = int(treasure->type);

    auto state = exdeath_routes::flags(167, 0, 0);
    state.current_area_id = 45;
    for (const int receipt : {102, 118}) {
        state.scenario.fill(0);
        std::fill_n(state.scenario.begin(), receipt, 1);
        state.current_map_id = 167;
        for (const Cell start : {courtyard_entry, bank}) {
            const auto outbound = exdeath_routes::route(167, start, state, goal, TargetKind::Interact);
            const auto& path = outbound.path;
            std::printf("Bal moat receipt %d, L%d (%d,%d): %ls %ls %ls\n", receipt, start.layer,
                        start.x, start.y, path.error.c_str(), path.reason.c_str(), path.full_description.c_str());
            check(path.success && path.next_map_id == 167 && !path.required_trap && !path.trap_repeat_blocked &&
                  !path.walk_phases.empty(), "the courtyard route uses the same-map current");
            if (!path.success || path.walk_phases.empty()) continue;
            const auto& end = path.walk_phases.back();
            const auto& crossing = outbound.pending.incoming_transition;
            check(!end.cells.empty() && end.cells.back() == pond && !end.manual_after &&
                  !end.arrival_interaction && end.action_after == L"Ride the current" &&
                  crossing && crossing->entity_id == 186 && crossing->arrival == moat,
                  "walk onto the native current, then resume at its ground-layer arrival");
            if (!crossing) continue;

            baked_nav::RouteSnapshot arrived(map_state::Resolver(state, fixture::records));
            arrived.pending = outbound.pending;
            {
                baked_nav::SnapshotScope scope(arrived);
                check(baked_nav::note_trap_start(167, pond), "the native script starts a same-map crossing");
                baked_nav::record_map_arrival(167, moat);
            }
            check(arrived.pending.valid && !arrived.pending.incoming_transition &&
                  arrived.pending.completed_transitions.size() == 1 && arrived.pending.goal.entity_id == 117,
                  "the native arrival completes the crossing and retains the selected pickup");
            const exdeath_routes::RouteObservations observations{{}, &arrived.pending, {}};
            const auto outer = exdeath_routes::route(167, moat, state, arrived.pending.goal, arrived.pending.kind,
                false, 1, {}, {}, {}, {}, 4, {}, observations);
            check(outer.path.success && !outer.path.next_map_id && !outer.path.required_trap &&
                  !outer.path.walk_phases.empty(), "the moat route reaches the pickup without returning to the pond");
            if (!outer.path.success || outer.path.walk_phases.empty()) continue;
            const auto& final = outer.path.walk_phases.back();
            if (!final.cells.empty()) {
                const auto& cell = final.cells.back();
                std::printf("Bal moat pickup: L%d (%d,%d), direction %d\n",
                            cell.layer, cell.x, cell.y, final.arrival_direction);
            }
            check(!final.cells.empty() && final.cells.back() == approach && final.arrival_direction == 3,
                  "the pickup is examined from the open tile immediately east of it");
        }
    }

    state.current_map_id = 168;
    const auto shop = exdeath_routes::route(168, {1,13,16}, state, goal, TargetKind::Interact);
    check(shop.path.success && shop.path.next_map_id == 167 && shop.pending.incoming_transition &&
          shop.pending.incoming_transition->arrival == Cell{2,14,26},
          "the adjacent shop floor routes through its ordinary courtyard exit");

    state.current_map_id = 167;
    state.treasure[49] = 1;
    map_state::Resolver collected(state, fixture::records);
    check(collected.treasure_opened(castle, *treasure) == true, "the native pickup flag marks the treasure collected");
    MapGoal back;
    back.map_id = 167;
    back.cell = bank;
    const auto inward = exdeath_routes::route(167, approach, state, back, TargetKind::GroundSpot);
    check(inward.path.success && inward.path.next_map_id == 167 && !inward.path.walk_phases.empty() &&
          inward.path.walk_phases.back().arrival_interaction &&
          inward.path.walk_phases.back().arrival_interaction->entity_id == 185 &&
          inward.pending.incoming_transition && inward.pending.incoming_transition->arrival == bank,
          "after collecting the treasure the manual return switch reaches the inner bank");
}

void verify_moat_return()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 102, 1);
    const auto stage = ff5_stage(receipts);
    check(stage.objective && stage.objective->map == 175 && stage.objective->contacts[0] == 53,
          "the closed-gate scene gives the native Krile bedroom objective");
    if (!stage.objective) return;

    auto state = exdeath_routes::flags(167, 0, 0);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.current_area_id = 45;
    constexpr struct { int map; baked_route::Cell start; int next; } legs[] = {
        {167, {1,15,47}, 167}, // exact post-scene player pose in the outside moat
        {167, {2,14,37}, 171}, // the script sets the player on the inside bank
        {171, {1,10,12}, 174},
        {174, {1,14,15}, 175},
        {175, {1,22,12}, 0},
    };
    for (const auto& leg : legs) {
        state.current_map_id = leg.map;
        const auto targets = contacts(*stage.objective, leg.map);
        check(targets.size() == 1, "the route preserves one native bedroom contact on each leg");
        if (targets.empty()) continue;
        const auto& target = targets.front();
        const auto route = exdeath_routes::route(leg.map, leg.start, state, target.goal, target.kind);
        const auto& path = route.path;
        std::printf("Bal %d L%d (%d,%d) -> %d, %d steps %ls %ls\n", leg.map,
                    leg.start.layer, leg.start.x, leg.start.y, path.next_map_id, path.step_count,
                    path.reason.c_str(), path.full_description.c_str());
        check(path.success && path.next_map_id == leg.next && !path.required_trap && !path.trap_repeat_blocked &&
              !path.walk_phases.empty(), "the actual leg progresses toward Krile without a trap");
        if (!path.success || path.walk_phases.empty()) continue;
        const auto& final = path.walk_phases.back();
        if (leg.start == baked_route::Cell{1,15,47}) {
            check(final.manual_after && final.arrival_interaction && final.arrival_interaction->entity_id == 185 &&
                  path.full_description.find(L"interact to cross") != std::wstring::npos &&
                  route.pending.incoming_transition && route.pending.incoming_transition->arrival == baked_route::Cell{2,14,37},
                  "the first route stops at the real moat passage, requires Confirm, and records the inner bank");
        }
        if (leg.map == 175) {
            check(!final.cells.empty() && final.cells.back() == baked_route::Cell{1,14,10},
                  "the last route reaches Krile's native scene trigger");
        }
    }
}
}

int main(int argc, char** argv)
{
    const auto read = [](const char* path) {
        std::ifstream stream(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    };
    if (argc > 2) return 2;
    const auto maps = read(argc == 2 ? argv[1] : "data/ff5/maps.bin");
    if (!baked::load(maps.data(), maps.size()) ||
        !json::parse(read("data/ff5/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    field::baked_nav::g_loaded = field::baked_nav::g_prepared = true;
    std::thread worker([] {
        verify_moat_treasure();
        verify_moat_return();
    });
    worker.join();
    std::printf("FFV Castle Bal: %d actual route legs, %d checks, %d failures\n",
                exdeath_routes::legs, exdeath_routes::assertions, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
