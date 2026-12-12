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

map_state::Flags scene_state(const Ff6Receipts& receipts, const Arrival& origin)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.treasure.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    if (receipts[0] == 1) flags.scenario[3 * 256 + 132] = 1; // Narshe's opening script sets this field marker.
    flags.current_map_id = origin.map;
    if (const auto* room = baked::submap_by_map_id(origin.map)) {
        const auto* row = fixture::records.get(baked::name_of(*room));
        const auto* area = row ? row->get(L"area_id") : nullptr;
        if (area) flags.current_area_id = static_cast<int>(area->n);
    }
    return flags;
}

std::optional<Arrival> replay(const Ff6Receipts& receipts, Arrival origin, const Objective& objective)
{
    std::set<std::tuple<int,int,int,int>> visited;
    baked_nav::Pending pending;
    for (int count = 0; count < 24; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y).second) return {};
        const auto state = scene_state(receipts, origin);
        const auto targets = contacts(objective, origin.map);
        if (targets.empty() || !baked::submap_by_map_id(origin.map)) return {};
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
                    text::to_utf8(objective.label).c_str(), origin.map, origin.cell.layer,
                    origin.cell.x, origin.cell.y, path.next_map_id, path.step_count,
                    text::to_utf8(path.reason).c_str(), text::to_utf8(path.error).c_str());
        if (!path.success || path.required_trap || path.walk_phases.empty()) return {};
        const auto& final = path.walk_phases.back();
        if (final.cells.empty() || final.wait_for_npc) return {};
        const auto at = final.cells.back();
        if (!path.next_map_id) {
            if (baked::submap_by_map_id(origin.map) != baked::submap_by_map_id(leg.goal.map_id)) return {};
            const auto& action = final.arrival_interaction;
            std::printf("  contact %d at L%d,%d,%d, approach L%d,%d,%d, interaction %d\n",
                        leg.goal.entity_id, leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y,
                        at.layer, at.x, at.y, action ? action->entity_id : -1);
            if (objective.kind == TargetKind::Interact) {
                if (!action || action->entity_id != leg.goal.entity_id || action->cell != leg.goal.cell ||
                    action->object_type != int(objective.object_type)) return {};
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
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id, transfer->arrival.layer,
                    transfer->arrival.x, transfer->arrival.y);
        pending = leg.pending;
        baked_nav::g_pending = &pending;
        baked_nav::record_map_arrival(transfer->destination, transfer->arrival);
        baked_nav::g_pending = nullptr;
        origin.map = transfer->destination;
        origin.cell = transfer->arrival;
    }
    return {};
}

struct Chapter {
    int receipt;
    int map;
    int actor;
    std::optional<Arrival> scene_end;
};

bool advance(Ff6Receipts& receipts, Arrival& origin, const Chapter& chapter)
{
    const auto goal = ff6_stage(receipts, origin.map).objective;
    const bool matches = goal && goal->map == chapter.map && goal->contacts[0] == chapter.actor &&
        int(goal->id) - int(ObjectiveId::Ff6Scenario) == chapter.receipt;
    if (!matches) {
        std::printf("  receipt %d expects map %d actor %d, stage supplies %d/%d\n", chapter.receipt,
                    chapter.map, chapter.actor, goal ? goal->map : 0, goal ? goal->contacts[0] : -1);
        return false;
    }
    const auto reached = replay(receipts, origin, *goal);
    if (!reached) return false;
    receipts[chapter.receipt] = 1;
    origin = chapter.scene_end.value_or(*reached);
    if (!origin.map) origin.map = reached->map;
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
    const bool reached = advance(receipts, origin, {15,34,19,{}});
    exdeath_routes::check(reached, "the native Moogle Defense return can reach Edgar in Figaro Castle");
}

void figaro_entrance_states()
{
    const auto* world = baked::submap_by_map_id(1);
    const auto& actors = baked::grids(*world).objects;
    const auto is_figaro = [](const auto& actor) {
        return actor.type == baked::ObjType::GotoMap && actor.a == 21 && actor.b == 1 &&
            (actor.entity_id() == 209 || actor.entity_id() == 210);
    };
    exdeath_routes::check(std::count_if(actors.begin(), actors.end(), is_figaro) == 2,
                          "both authored World of Balance Figaro entrances are present");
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
}
}

int main()
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    const auto read = [](const char* path) {
        std::ifstream input(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(input), {});
    };
    const auto maps = read("data/ff6/maps.bin");
    if (!baked::load(maps.data(), maps.size()) || !json::parse(read("data/ff6/mapstate.json"), fixture::records)) return 2;
    fixture::game_id = game::Id::FF6;
    baked_nav::g_loaded = baked_nav::g_prepared = true;
    std::thread worker([] { narshe_opening(); after_moogle_defense(); figaro_entrance_states(); });
    worker.join();
    std::printf("FFVI Storyline: %d checks, %d production legs, %d failures, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures, fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 1 : 0;
}
