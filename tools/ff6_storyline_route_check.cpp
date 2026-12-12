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
    if (receipts[25] == 1) flags.scenario[3 * 256 + 206] = 1; // The Figaro escape sets this field marker.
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
            // These three actors walk in from their staging cells during
            // the preceding event. Capture their displayed blocking poses.
            static constexpr std::array imperial_party{
                std::pair{277, Cell{1,29,27}}, std::pair{278, Cell{1,27,27}},
                std::pair{279, Cell{1,28,28}}
            };
            if (origin.map == 21 && receipts[17] == 1 && receipts[20] == 0)
                observations.npc_positions = imperial_party;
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
    if (chapter.receipt == 20) --origin.cell.y; // Return one tile north after speaking with Kefka.
    if (chapter.receipt == 25) receipts[24] = 1; // The castle submerges during the escape.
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
        Chapter{25,21,262,Arrival{1,{1,65,77},3}},
        Chapter{26,328,1,{}}
    };
    for (const auto& chapter : chapters) {
        const bool reached = advance(receipts, origin, chapter);
        exdeath_routes::check(reached, "FFVI reaches the next Figaro contact from the preceding scene");
        if (!reached) return;
    }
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
    std::thread worker([] { narshe_opening(); after_moogle_defense(); figaro_native_contacts(); figaro_entrance_states(); });
    worker.join();
    std::printf("FFVI Storyline: %d checks, %d production legs, %d failures, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures, fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 1 : 0;
}
