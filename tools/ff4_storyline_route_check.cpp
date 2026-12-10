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
    int vehicle = 1;
};

map_state::Flags scene_state(const Ff4Receipts& receipts, int map)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.treasure.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    for (size_t i = 0; i < receipts.size(); ++i) flags.scenario[i] = receipts[i];
    flags.current_map_id = map;
    const auto* room = baked::submap_by_map_id(map);
    const auto* record = room ? fixture::records.get(baked::name_of(*room)) : nullptr;
    if (const auto* area = record ? record->get(L"area_id") : nullptr) flags.current_area_id = int(area->n);
    return flags;
}

std::optional<Arrival> replay(const Ff4Receipts& receipts, Arrival origin, const Objective& objective)
{
    std::set<std::tuple<int,int,int,int>> visited;
    baked_nav::Pending pending;
    for (int count = 0; count < 40; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y).second) return {};
        const auto state = scene_state(receipts, origin.map);
        const auto targets = contacts(objective, origin.map);
        if (!baked::submap_by_map_id(origin.map) || targets.empty()) return {};
        baked_nav::Planned leg;
        for (const auto& target : targets) {
            exdeath_routes::RouteObservations observations;
            observations.pending = &pending;
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind,
                                        false, origin.vehicle, {}, {}, {}, {}, 4, {}, observations);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%s from %d/L%d,%d,%d -> %d in %d steps | %s %s\n",
                    text::to_utf8(objective.label).c_str(), origin.map, origin.cell.layer, origin.cell.x,
                    origin.cell.y, path.next_map_id, path.step_count, text::to_utf8(path.reason).c_str(),
                    text::to_utf8(path.error).c_str());
        if (!path.success || path.required_trap || path.npc_approach || path.walk_phases.empty()) return {};
        const auto& final = path.walk_phases.back();
        if (final.cells.empty()) return {};
        const auto cell = final.cells.back();
        if (!path.next_map_id) {
            if (origin.map != leg.goal.map_id) return {};
            const auto& action = final.arrival_interaction;
            std::printf("  contact %d at L%d,%d,%d, approach L%d,%d,%d, interaction %d\n",
                        leg.goal.entity_id, leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y,
                        cell.layer, cell.x, cell.y, action ? action->entity_id : -1);
            if (objective.kind == TargetKind::Interact) {
                if (!action || action->entity_id != leg.goal.entity_id || action->cell != leg.goal.cell ||
                    action->object_type != int(objective.object_type)) return {};
            } else if (cell != leg.goal.cell && (!action || action->entity_id != leg.goal.entity_id)) {
                return {};
            }
            return Arrival{origin.map,cell};
        }
        const auto& transfer = leg.pending.incoming_transition;
        if (!transfer || transfer->random_transfer || transfer->destination != path.next_map_id ||
            cell != transfer->entry) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id, transfer->arrival.layer,
                    transfer->arrival.x, transfer->arrival.y);
        pending = leg.pending;
        baked_nav::g_pending = &pending;
        baked_nav::record_map_arrival(transfer->destination, transfer->arrival);
        baked_nav::g_pending = nullptr;
        origin = {transfer->destination,transfer->arrival};
    }
    return {};
}

struct Chapter {
    int receipt;
    int map;
    int actor;
    std::optional<Arrival> scene_end;
};

bool advance(Ff4Receipts& receipts, Arrival& origin, const Chapter& chapter)
{
    const auto objective = ff4_stage(receipts).objective;
    const bool matches = objective && objective->map == chapter.map && objective->contacts[0] == chapter.actor &&
                         int(objective->id) - int(ObjectiveId::Ff4Scenario) == chapter.receipt;
    if (!matches) {
        std::printf("  receipt %d expects map %d actor %d, stage supplies %d/%d\n", chapter.receipt,
                    chapter.map, chapter.actor, objective ? objective->map : 0, objective ? objective->contacts[0] : -1);
        return false;
    }
    const auto reached = replay(receipts,origin,*objective);
    if (!reached) return false;
    receipts[chapter.receipt] = 1;
    origin = chapter.scene_end.value_or(*reached);
    if (chapter.receipt == 1) origin.cell.y += 2; // Cecil follows Rosa two tiles south.
    return true;
}

void opening()
{
    Ff4Receipts receipts;
    receipts.fill(0);
    receipts[0] = 1;
    Arrival origin{6,{0,25,8}}; // Last leader placement of sc_e_0001_12.
    constexpr Chapter rosa{1,9,7,{}};
    constexpr Chapter cid{2,4,76,{}};
    constexpr Chapter rest{3,14,5,{}};
    const bool opened = advance(receipts,origin,rosa) && advance(receipts,origin,cid) && advance(receipts,origin,rest);
    exdeath_routes::check(opened,"Baron Castle opening reaches the attendant in Cecil's room");
    if (!opened) return;
    constexpr Chapter departure{5,14,6,Arrival{1,{1,107,145}}};
    if (advance(receipts,origin,departure)) receipts[4] = 1;
    exdeath_routes::check(receipts[5] == 1,"Cecil's rest is followed by the real castle departure scene");
    if (receipts[5] != 1) return;
    constexpr std::array waterway{
        Chapter{6,162,22,Arrival{162,{0,34,5}}},
        Chapter{7,67,33,Arrival{1,{1,108,106}}},
        Chapter{8,32,40,Arrival{34,{0,24,8}}},
        Chapter{9,37,14,Arrival{37,{0,15,6}}},
        Chapter{10,163,20,{}},
        Chapter{11,166,6,Arrival{166,{0,4,7}}},
        Chapter{96,169,20,{}},
        Chapter{12,170,5,Arrival{171,{0,14,11}}},
        Chapter{13,172,12,Arrival{172,{0,20,8}}},
        Chapter{14,1,160,Arrival{1,{1,124,54}}},
        Chapter{15,41,31,Arrival{1,{1,122,44},2}},
        Chapter{16,177,11,Arrival{177,{0,14,19}}}
    };
    for (const auto& chapter : waterway) {
        const bool reached = advance(receipts,origin,chapter);
        exdeath_routes::check(reached,"FFIV continues from the preceding native scene to the next contact");
        if (!reached) break;
    }
}
}

int main()
{
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read = [](const char* path) {
        std::ifstream input(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input),{});
    };
    const auto maps = read("data/ff4/maps.bin");
    if (!baked::load(maps.data(),maps.size()) || !json::parse(read("data/ff4/mapstate.json"),fixture::records)) return 2;
    fixture::game_id = game::Id::FF4;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker(opening);
    worker.join();
    std::printf("FFIV Storyline: %d checks, %d production legs, %d failures, %d worker-native calls\n",
                exdeath_routes::assertions,exdeath_routes::legs,exdeath_routes::failures,fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 1 : 0;
}
