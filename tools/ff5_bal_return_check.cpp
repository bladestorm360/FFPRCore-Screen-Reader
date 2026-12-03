// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"

namespace {
using namespace field;
using namespace field::storyline;
using exdeath_routes::check;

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
    std::thread worker(verify_moat_return);
    worker.join();
    std::printf("FFV Castle Bal: %d actual route legs, %d checks, %d failures\n",
                exdeath_routes::legs, exdeath_routes::assertions, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
