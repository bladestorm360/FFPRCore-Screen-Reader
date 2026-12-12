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
    std::optional<Cell> hovercraft;
    std::optional<Cell> enterprise;
    std::optional<Cell> black_chocobo;
    bool hovercraft_carried = false;
    std::optional<Cell> falcon;
    std::optional<exdeath_routes::ParkedVehicle> whale;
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
    flags.ff4_door_keys = receipts[31] == 1 ? 1U : 0U;
    flags.scenario[107] = receipts[33]; // The Enterprise boarding continuation also records this receipt.
    flags.scenario[256 + 27] = receipts[38]; // The Earth Crystal audience also sets ScenarioFlag2/27.
    flags.scenario[3 * 256 + 161] = receipts[39] == 1 && receipts[43] != 1 ? 1 : 0;
    flags.scenario[3 * 256 + 179] = receipts[69];
    flags.scenario[3 * 256 + 180] = receipts[66] == 1 && receipts[68] == 0 ? 1 : 0;
    flags.current_map_id = map;
    const auto* room = baked::submap_by_map_id(map);
    const auto* record = room ? fixture::records.get(baked::name_of(*room)) : nullptr;
    if (const auto* area = record ? record->get(L"area_id") : nullptr) flags.current_area_id = int(area->n);
    return flags;
}

std::optional<std::pair<int,Cell>> mysidia_patrol_step(const route_progress::Phase& waiting,
                                                       const map_state::Flags& flags,
                                                       std::span<const std::pair<int,Cell>> poses)
{
    if (flags.current_map_id != 57 || !waiting.wait_for_npc || waiting.cells.empty()) return {};
    const auto at = waiting.cells.back();
    const auto* room = baked::submap_by_map_id(57);
    const auto& objects = baked::grids(*room).objects;
    map_state::Resolver state(flags,fixture::records);
    const auto pose = [&](const baked::Object& object) {
        const auto moved = std::find_if(poses.begin(),poses.end(),[&](const auto& entry) {
            return entry.first == object.entity_id();
        });
        return moved == poses.end() ? Cell{object.layer,object.tx,object.ty} : moved->second;
    };
    const auto adjacent_patrol = [&](const auto& object) {
        const int id = object.entity_id();
        const auto cell = pose(object);
        return object.type == baked::ObjType::NPC && (id == 31 || id == 32 || id == 34) &&
            cell.layer == at.layer && std::abs(cell.x - at.x) + std::abs(cell.y - at.y) == 1 &&
            state.active(*room,object);
    };
    const auto actor = std::find_if(objects.begin(),objects.end(),adjacent_patrol);
    if (actor == objects.end() || std::find_if(std::next(actor),objects.end(),adjacent_patrol) != objects.end()) return {};
    const auto blocked = pose(*actor);
    // These native move_type 2 actors take a single uncontrolled step.
    // Resume from one legal cell after the genuine wait recommendation.
    baked_route::Request movement;
    movement.submap = room;
    movement.start = blocked;
    std::array<Cell,8> next{};
    const auto count = baked_route::successors(movement,blocked,next);
    for (size_t i = 0; i < count; ++i) {
        const auto cell = next[i];
        if (cell == at || cell.layer != blocked.layer || std::abs(cell.x - blocked.x) + std::abs(cell.y - blocked.y) != 1)
            continue;
        if (std::any_of(objects.begin(),objects.end(),[&](const auto& object) {
            return object.type == baked::ObjType::NPC && pose(object) == cell && state.active(*room,object);
        })) continue;
        return std::pair{actor->entity_id(),cell};
    }
    return {};
}

std::optional<Arrival> magnetic_cavern_handoff(const baked_nav::Planned& leg, Arrival origin,
                                               const map_state::Flags& flags)
{
    const bool inbound = leg.goal.map_id == 1 && leg.goal.entity_id == 63;
    const bool outbound = leg.goal.map_id == 192 && leg.goal.entity_id == 3;
    const bool return_to_troia = origin.map == 1 && origin.black_chocobo && flags.scenario[98] == 1 &&
        ((leg.goal.map_id == 100 && leg.goal.entity_id == 10) || (leg.goal.map_id == 98 && leg.goal.entity_id == 36));
    if ((!inbound && !outbound && !return_to_troia) || leg.path.walk_phases.empty()) return {};
    const auto& final = leg.path.walk_phases.back();
    if (final.cells.empty()) return {};
    const auto at = final.cells.back();
    int point = 0;
    if (return_to_troia && !leg.path.next_map_id && final.manual_after && !final.action_after.empty() &&
        final.movement_transportation_id == 0 &&
        std::abs(at.x - origin.black_chocobo->x) + std::abs(at.y - origin.black_chocobo->y) <= 1 &&
        std::none_of(leg.path.walk_phases.begin(), leg.path.walk_phases.end(), [](const auto& phase) {
            return phase.movement_transportation_id == 7;
        })) {
        // The takeoff script owns the return flight. Start the following
        // foot route at the forest's authored world approach.
        origin.vehicle = 1;
        origin.black_chocobo.reset();
        point = 32;
    } else if (outbound && origin.map == 192 && !leg.path.next_map_id && at == leg.goal.cell) {
        const auto* mouth = baked::submap_by_map_id(192);
        const auto& actors = baked::grids(*mouth).objects;
        if (std::none_of(actors.begin(),actors.end(),[&](const auto& object) {
            return object.type == baked::ObjType::GotoMap && object.entity_id() == 3 &&
                object.a == 1 && object.b == 22 && object.contains(at.x,at.y);
        })) return {};
        origin.map = 1;
        point = 22;
    } else if (inbound && origin.map == 160 && leg.path.next_map_id == 1 && !leg.pending.incoming_transition) {
        const auto& action = final.arrival_interaction;
        if (!action || (action->entity_id != 12 && action->entity_id != 14) ||
            action->object_type != int(baked::ObjType::NPC) || !action->continue_route || !final.manual_after)
            return {};
        const auto* forest = baked::submap_by_map_id(160);
        const auto& actors = baked::grids(*forest).objects;
        if (std::none_of(actors.begin(),actors.end(),[&](const auto& object) {
            return object.type == baked::ObjType::NPC && object.entity_id() == action->entity_id &&
                action->cell == Cell{object.layer,object.tx,object.ty};
        })) return {};
        // Both live birds run sc_choco_20220_3 and return aboard model 7.
        origin.map = 1;
        origin.vehicle = 7;
        point = 32;
    } else if (inbound && origin.map == 1 && !leg.path.next_map_id && at == leg.goal.cell) {
        const auto* world = baked::submap_by_map_id(1);
        const auto& actors = baked::grids(*world).objects;
        if (std::none_of(actors.begin(),actors.end(),[&](const auto& object) {
            return object.type == baked::ObjType::GotoMap && object.entity_id() == 63 &&
                object.a == 192 && object.b == 1 && object.contains(at.x,at.y);
        })) return {};
        if (origin.vehicle == 7) {
            if (final.vehicle_before != route_progress::VehicleAction::ConfirmLand ||
                final.movement_transportation_id != 0 || !final.action_cell) return {};
            origin.black_chocobo = final.action_cell;
        }
        origin.map = 192;
        origin.vehicle = 1;
        point = 1;
    }
    if (!point) return {};
    const auto* destination = baked::submap_by_map_id(origin.map);
    map_state::Resolver state(flags,fixture::records);
    const auto* landing = destination ? baked_nav::point_in(*destination,point,state) : nullptr;
    if (!landing) return {};
    origin.cell = {destination->world ? 1 : landing->layer,landing->tx,landing->ty};
    std::printf("  Magnetic Cavern travel enters %d/L%d,%d,%d using movement model %d\n",
                origin.map,origin.cell.layer,origin.cell.x,origin.cell.y,origin.vehicle);
    return origin;
}

std::optional<Arrival> whale_cabin_handoff(const baked_nav::Planned& leg, Arrival origin,
                                          const map_state::Flags& flags)
{
    if (!origin.whale || leg.path.next_map_id || leg.path.walk_phases.empty() || origin.whale->map != origin.map)
        return {};
    const int cabin_map = origin.map == 1 && leg.goal.map_id == 357 && leg.goal.entity_id == 1 ? 357 :
        origin.map == 3 && leg.goal.map_id == 161 && leg.goal.entity_id == 14 ? 161 : 0;
    if (!cabin_map) return {};
    const auto& phase = leg.path.walk_phases.back();
    if (!phase.manual_after || phase.cells.empty()) return {};
    const auto at = phase.cells.back();
    const bool board = origin.vehicle == 1 && phase.action_after.find(L"board the ") != std::wstring::npos &&
        std::abs(at.x - origin.whale->cell.x) + std::abs(at.y - origin.whale->cell.y) <= 1;
    const bool land = origin.vehicle == origin.whale->id && phase.movement_transportation_id == origin.whale->id &&
        phase.action_after == L"land";
    if (!board && !land) return {};
    const auto* cabin = baked::submap_by_map_id(cabin_map);
    map_state::Resolver resolver(flags, fixture::records);
    const auto* entered = cabin ? baked_nav::point_in(*cabin, 1, resolver) : nullptr;
    if (!entered) return {};
    origin.map = cabin_map;
    origin.cell = {entered->layer, entered->tx, entered->ty};
    origin.vehicle = 1;
    std::printf("  native Lunar Whale cabin arrival %d/L%d,%d,%d\n", origin.map,
                origin.cell.layer, origin.cell.x, origin.cell.y);
    return origin;
}

std::optional<Arrival> replay(Ff4Receipts& receipts, Arrival origin, const Objective& objective)
{
    std::set<std::tuple<int,int,int,int,int,int,bool,bool>> visited;
    baked_nav::Pending pending;
    std::vector<std::pair<int,Cell>> moved_npcs;
    int patrol_steps = 0;
    for (int count = 0; count < 40; ++count) {
        if (!visited.emplace(origin.map, origin.cell.layer, origin.cell.x, origin.cell.y, origin.vehicle, patrol_steps,
                             receipts[272] == 1, origin.hovercraft_carried).second) return {};
        const auto state = scene_state(receipts, origin.map);
        const auto targets = contacts(objective, origin.map);
        if (!baked::submap_by_map_id(origin.map) || targets.empty()) return {};
        const int enterprise_model = receipts[50] == 1 ? 10 : 3;
        const int falcon_model = receipts[62] == 1 ? 9 : receipts[57] == 1 ? 8 : 4;
        baked_nav::Planned leg;
        for (const auto& target : targets) {
            exdeath_routes::RouteObservations observations;
            observations.pending = &pending;
            observations.wandering_npcs = moved_npcs;
            if (receipts[50] == 1) observations.hovercraft_carried = origin.hovercraft_carried;
            if (origin.hovercraft && origin.vehicle != 2 && !origin.hovercraft_carried)
                observations.additional_vehicle = exdeath_routes::ParkedVehicle{2,1,*origin.hovercraft};
            if (origin.whale && origin.vehicle != origin.whale->id)
                observations.second_vehicle = origin.whale;
            else if (origin.map == 2 && origin.falcon && origin.vehicle != falcon_model)
                observations.second_vehicle = exdeath_routes::ParkedVehicle{falcon_model,2,*origin.falcon};
            else if (origin.enterprise && origin.vehicle != enterprise_model)
                observations.second_vehicle = exdeath_routes::ParkedVehicle{enterprise_model,1,*origin.enterprise};
            const auto parked_chocobo = origin.vehicle == 7 ? std::optional<Cell>{} : origin.black_chocobo;
            const auto rubicante = origin.map == 239 && target.goal.map_id == 239 && target.goal.entity_id == 10 &&
                receipts[52] == 1 && receipts[53] == 0 ? std::optional{Cell{0,21,16}} : std::nullopt;
            leg = exdeath_routes::route(origin.map, origin.cell, state, target.goal, target.kind,
                                        false, origin.vehicle, {}, rubicante, {}, parked_chocobo, 7, {}, observations);
            if (leg.path.success) break;
        }
        const auto& path = leg.path;
        std::printf("%s from %d/L%d,%d,%d -> %d in %d steps | %s %s\n",
                    text::to_utf8(objective.label).c_str(), origin.map, origin.cell.layer, origin.cell.x,
                    origin.cell.y, path.next_map_id, path.step_count, text::to_utf8(path.reason).c_str(),
                    text::to_utf8(path.error).c_str());
        if (!path.success || path.required_trap || path.walk_phases.empty()) return {};
        const auto& final = path.walk_phases.back();
        if (final.cells.empty()) return {};
        const auto cell = final.cells.back();
        if (path.npc_approach) {
            std::printf("  wait approach L%d,%d,%d\n",cell.layer,cell.x,cell.y);
            if (++patrol_steps > 12) return {};
            const auto moved_npc = mysidia_patrol_step(final,state,moved_npcs);
            if (!moved_npc) return {};
            const auto previous = std::find_if(moved_npcs.begin(),moved_npcs.end(),[&](const auto& entry) {
                return entry.first == moved_npc->first;
            });
            if (previous == moved_npcs.end()) moved_npcs.push_back(*moved_npc);
            else previous->second = moved_npc->second;
            std::printf("  waited for actor %d, now at %d,%d\n",moved_npc->first,moved_npc->second.x,moved_npc->second.y);
            origin.cell = cell;
            continue;
        }
        if (origin.map == 1) for (const auto& phase : path.walk_phases) {
            if (phase.movement_transportation_id == 2 && !phase.cells.empty()) origin.hovercraft = phase.cells.back();
            if (phase.movement_transportation_id == enterprise_model && !phase.cells.empty())
                origin.enterprise = phase.cells.back();
        }
        if (origin.map == 2) for (const auto& phase : path.walk_phases) {
            if (phase.movement_transportation_id == falcon_model && !phase.cells.empty()) origin.falcon = phase.cells.back();
        }
        if (origin.whale && origin.whale->map == origin.map) for (const auto& phase : path.walk_phases) {
            if (phase.movement_transportation_id == origin.whale->id && !phase.cells.empty())
                origin.whale->cell = phase.cells.back();
        }
        if (origin.map == 1 && receipts[98] == 1 && origin.black_chocobo &&
            (int(objective.id) - int(ObjectiveId::Ff4Scenario) == 37 ||
             int(objective.id) - int(ObjectiveId::Ff4Scenario) == 38) &&
            std::any_of(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                return phase.movement_transportation_id == 7;
            })) return {}; // The native return offers no manual flight or landing phase.
        if (const auto onward = magnetic_cavern_handoff(leg,origin,state)) {
            pending = leg.pending;
            origin = *onward;
            continue;
        }
        if (const auto cabin = whale_cabin_handoff(leg, origin, state)) {
            pending = leg.pending;
            origin = *cabin;
            continue;
        }
        if (origin.map == 1 && leg.goal.map_id == 1 && leg.goal.entity_id == 68) {
            if (path.next_map_id == 1 && final.manual_after && final.movement_transportation_id == 10) {
                if (final.action_after == L"Pick up the hovercraft." && !origin.hovercraft_carried &&
                    origin.hovercraft == cell) {
                    origin.hovercraft_carried = true;
                } else if (final.action_after == L"Lower the hovercraft." && origin.hovercraft_carried) {
                    origin.hovercraft = cell;
                    origin.hovercraft_carried = false;
                } else return {};
                std::printf("  %s at %d,%d\n", text::to_utf8(final.action_after).c_str(), cell.x, cell.y);
                pending = leg.pending;
                origin.cell = cell;
                origin.vehicle = 10;
                continue;
            }
            if (!path.next_map_id && cell == leg.goal.cell && final.movement_transportation_id == 0) {
                if (std::none_of(path.walk_phases.begin(), path.walk_phases.end(), [](const auto& phase) {
                    return phase.movement_transportation_id == 2;
                })) return {};
                const auto* world = baked::submap_by_map_id(1);
                const auto& exits = baked::grids(*world).objects;
                const auto entrance = std::find_if(exits.begin(), exits.end(), [&](const auto& object) {
                    return object.type == baked::ObjType::GotoMap && object.entity_id() == leg.goal.entity_id &&
                        object.a == 226 && object.contains(cell.x, cell.y);
                });
                const auto* cave = baked::submap_by_map_id(226);
                map_state::Resolver resolver(state, fixture::records);
                const auto* arrived = entrance == exits.end() ? nullptr : baked_nav::point_in(*cave, entrance->b, resolver);
                if (!arrived) return {};
                origin.map = 226;
                origin.cell = {arrived->layer, arrived->tx, arrived->ty};
                origin.vehicle = 1;
                pending = leg.pending;
                std::printf("  the Eblan cave entrance lands at %d/L%d,%d,%d\n", origin.map, origin.cell.layer,
                            origin.cell.x, origin.cell.y);
                continue;
            }
        }
        if (!path.next_map_id) {
            const auto& action = final.arrival_interaction;
            if (origin.map == 24 && receipts[31] == 1 && receipts[272] == 0 && action && action->entity_id == 67 &&
                action->continue_route && final.manual_after) {
                receipts[272] = 1; // Native Baron Key operation at the Old Waterway door.
                std::printf("  use the Baron Key at the Old Waterway door\n");
                origin.cell = cell;
                continue;
            }
            if (origin.map != leg.goal.map_id) return {};
            std::printf("  contact %d at L%d,%d,%d, approach L%d,%d,%d, interaction %d\n",
                        leg.goal.entity_id, leg.goal.cell.layer, leg.goal.cell.x, leg.goal.cell.y,
                        cell.layer, cell.x, cell.y, action ? action->entity_id : -1);
            if (objective.kind == TargetKind::Interact) {
                // The surface crystal's baked warp represents the scripted
                // travel. The interaction still belongs to its native actor.
                const auto native_type = origin.map == 357 && leg.goal.entity_id == 1 ?
                    baked::ObjType::AnimEntity : objective.object_type;
                if (!action || action->entity_id != leg.goal.entity_id || action->cell != leg.goal.cell ||
                    action->object_type != int(native_type)) return {};
            } else if (cell != leg.goal.cell && (!action || action->entity_id != leg.goal.entity_id)) {
                return {};
            }
            const int vehicle = final.movement_transportation_id > 0 ? final.movement_transportation_id : 1;
            origin.cell = cell;
            origin.vehicle = vehicle;
            return origin;
        }
        const auto& transfer = leg.pending.incoming_transition;
        if (!transfer || transfer->random_transfer || transfer->destination != path.next_map_id ||
            cell != transfer->entry) return {};
        if (origin.map == 56 && origin.cell == Cell{0,5,7} && transfer->entity_id == 2 &&
            (final.cells.size() != 3 || final.cells.front() != cell || final.cells[1] == cell)) return {};
        if (origin.map == 29 && origin.cell == Cell{0,6,6} &&
            (transfer->destination != 24 || transfer->entity_id != 1 || final.cells.size() < 2)) return {};
        std::printf("  exit %d, arrival L%d,%d,%d\n", transfer->entity_id, transfer->arrival.layer,
                    transfer->arrival.x, transfer->arrival.y);
        pending = leg.pending;
        baked_nav::g_pending = &pending;
        baked_nav::record_map_arrival(transfer->destination, transfer->arrival);
        baked_nav::g_pending = nullptr;
        moved_npcs.clear();
        origin.map = transfer->destination;
        origin.cell = transfer->arrival;
        origin.vehicle = 1;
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
    if (!origin.hovercraft) origin.hovercraft = reached->hovercraft;
    if (!origin.enterprise) origin.enterprise = reached->enterprise;
    if (!origin.black_chocobo) origin.black_chocobo = reached->black_chocobo;
    if (!origin.falcon) origin.falcon = reached->falcon;
    if (!origin.whale) origin.whale = reached->whale;
    if (chapter.receipt == 1) origin.cell.y += 2; // Cecil follows Rosa two tiles south.
    // The Underworld arrival dismounts the party and removes the Enterprise.
    if (chapter.receipt == 45) origin.enterprise.reset();
    if (chapter.receipt == 64) origin.whale = exdeath_routes::ParkedVehicle{5,1,{1,156,186}};
    if (chapter.receipt == 108 || chapter.receipt == 68)
        origin.whale = exdeath_routes::ParkedVehicle{11,3,origin.cell};
    return true;
}

void campaign()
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
    constexpr std::array chapters{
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
        Chapter{16,177,11,Arrival{177,{0,14,19}}},
        Chapter{17,37,9,Arrival{37,{0,13,8}}},
        Chapter{18,178,8,Arrival{178,{0,20,24}}},
        Chapter{19,180,6,Arrival{180,{1,22,13}}},
        Chapter{20,47,31,Arrival{48,{0,14,25}}},
        Chapter{21,49,10,Arrival{56,{0,5,7}}},
        Chapter{22,1,148,Arrival{1,{1,150,187}}},
        Chapter{23,58,19,Arrival{58,{0,15,8}}},
        Chapter{24,182,25,Arrival{182,{0,9,27}}},
        Chapter{25,183,5,Arrival{183,{1,21,10}}},
        Chapter{26,185,9,Arrival{185,{1,17,7}}},
        Chapter{27,185,5,Arrival{185,{1,12,7}}},
        Chapter{28,185,4,Arrival{185,{1,9,7}}},
        Chapter{29,58,15,Arrival{58,{0,15,10}}},
        Chapter{30,66,5,Arrival{29,{0,6,6}}},
        Chapter{31,25,19,Arrival{25,{0,21,16}}},
        Chapter{32,5,24,Arrival{5,{0,13,5}}},
        Chapter{33,8,7,Arrival{1,{1,107,142},3}},
        Chapter{34,100,22,{}},
        Chapter{100,192,8,{}},
        Chapter{97,201,5,Arrival{201,{0,12,15}}},
        Chapter{36,201,4,Arrival{201,{0,12,14}}},
        Chapter{98,201,3,{}},
        Chapter{37,100,10,Arrival{100,{0,9,9}}},
        Chapter{38,98,36,{}},
        Chapter{39,1,135,Arrival{202,{0,18,24}}},
        Chapter{40,206,29,{}},
        Chapter{41,208,12,Arrival{208,{0,10,6}}},
        Chapter{42,208,10,Arrival{209,{0,10,9}}},
        Chapter{43,209,35,Arrival{15,{0,17,5},1,{},Cell{1,107,145}}},
        Chapter{44,109,3,Arrival{109,{1,15,11}}},
        Chapter{45,1,1030,Arrival{2,{1,112,88}}},
        Chapter{46,120,17,Arrival{120,{0,11,8}}},
        Chapter{278,125,17,{}},
        Chapter{47,225,6,Arrival{225,{0,26,19}}},
        Chapter{273,220,28,{}},
        Chapter{48,221,2,Arrival{220,{0,21,10}}},
        Chapter{49,210,10,Arrival{1,{1,111,199},3,{},Cell{1,111,199}}},
        Chapter{50,4,58,Arrival{1,{1,107,145},10,{},Cell{1,107,145}}},
        Chapter{51,228,19,Arrival{228,{0,27,9}}},
        Chapter{99,234,9,Arrival{234,{0,37,6}}},
        Chapter{52,239,15,Arrival{239,{0,21,19}}},
        Chapter{53,239,10,Arrival{239,{0,21,17}}},
        Chapter{54,321,6,Arrival{240,{0,13,9}}},
        Chapter{55,242,14,Arrival{2,{1,58,22},4,{}, {}, {},false,Cell{1,58,22}}},
        Chapter{56,120,16,Arrival{120,{0,11,6}}},
        Chapter{57,126,11,Arrival{126,{0,12,7},1,{}, {}, {},false,Cell{1,112,88}}},
        Chapter{58,268,6,{}},
        Chapter{257,269,9,{}},
        Chapter{266,274,32,{}},
        Chapter{270,289,10,{}},
        Chapter{59,290,4,{}},
        Chapter{60,289,5,Arrival{289,{0,16,7}}},
        Chapter{61,268,5,Arrival{268,{0,13,10}}},
        Chapter{62,120,15,Arrival{126,{0,12,7},1,{}, {}, {},false,Cell{1,112,88}}},
        Chapter{63,2,52,Arrival{1,{1,111,199},9}},
        Chapter{64,57,45,Arrival{1,{1,158,186}}},
        Chapter{108,357,1,Arrival{3,{1,59,11},11}},
        Chapter{65,153,12,Arrival{153,{0,15,13}}},
        Chapter{66,161,14,Arrival{243,{1,15,9}}},
        Chapter{67,248,5,Arrival{248,{1,7,15}}},
        Chapter{68,249,3,Arrival{3,{1,13,51}}},
        Chapter{69,154,13,Arrival{296,{0,22,17}}},
        Chapter{70,317,3,{}}
    };
    for (const auto& chapter : chapters) {
        const bool reached = advance(receipts,origin,chapter);
        exdeath_routes::check(reached,"FFIV continues from the preceding native scene to the next contact");
        if (!reached) break;
    }
    exdeath_routes::check(ff4_stage(receipts).complete,
                          "the native ending receipt retires the final Storyline objective");
}

void zot_contact_visibility()
{
    Ff4Receipts receipts;
    receipts.fill(0);
    for (auto flag : {0,14,21,32,33,38}) receipts[flag]=1;
    const Objective objective{static_cast<ObjectiveId>(int(ObjectiveId::Ff4Scenario)+39),
                              L"Travel to the Tower of Zot with Kain", 1, {135,-1,-1},
                              TargetKind::Interact, baked::ObjType::Entity};
    const Arrival after_audience{98,{0,6,17}};
    const auto targets=contacts(objective,after_audience.map);
    exdeath_routes::check(!targets.empty(),"the Zot objective resolves its exact authored world contact");
    if(targets.empty()) return;
    const auto& target=targets.front();
    const auto reached=replay(receipts,after_audience,objective);
    exdeath_routes::check(reached&&reached->map==1&&reached->vehicle==1,
                          "from the actual Troia audience the route reaches the world contact on foot");

    constexpr int hidden_actor[]{135};
    const auto missing=exdeath_routes::route(1,{1,40,70},scene_state(receipts,1),target.goal,target.kind,
                                            false,1,{},{},{},{},4,hidden_actor);
    exdeath_routes::check(!missing.path.success,
                          "the current world must observe Kain's contact before it supplies directions");
    for(const auto completed : {false,true}) {
        receipts[38]=completed?1:0;
        receipts[39]=completed?1:0;
        const auto gated=exdeath_routes::route(after_audience.map,after_audience.cell,
                                               scene_state(receipts,after_audience.map),target.goal,target.kind);
        exdeath_routes::check(!gated.path.success,
                              "an earlier or completed story state cannot project the Zot contact remotely");
    }
}

void baron_west_tower_exit()
{
    Ff4Receipts receipts;
    receipts.fill(0);
    for (const auto flag : {0,14,21,32,33,38,39,40,41,42,43}) receipts[flag] = 1;
    const auto from = Arrival{13, {0,6,5}, 1, {}, Cell{1,107,145}};
    const auto state = scene_state(receipts, from.map);
    const auto* tower = baked::submap_by_map_id(13);
    const auto& objects = baked::grids(*tower).objects;
    const auto exit = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
        return object.type == baked::ObjType::GotoMap && object.entity_id() == 5 && object.a == 4 && object.b == 7;
    });
    exdeath_routes::check(exit != objects.end(), "the west tower has its authored exit to the Castle Baron courtyard");
    if (exit == objects.end()) return;
    baked_nav::MapGoal gate{13, {exit->layer, exit->tx, exit->ty}};
    gate.entity_id = exit->entity_id();
    gate.raw_name = baked::object_identifier(*exit);
    const auto direct = exdeath_routes::route(from.map, from.cell, state, gate, TargetKind::Transition);
    const auto* courtyard = baked::submap_by_map_id(4);
    map_state::Resolver resolver(state, fixture::records);
    const auto* arrival = baked_nav::point_in(*courtyard, exit->b, resolver);
    if (!arrival) return;
    baked_nav::MapGoal yard{4, {arrival->layer, arrival->tx, arrival->ty}};
    yard.storyline = true;
    const auto across = exdeath_routes::route(from.map, from.cell, state, yard, TargetKind::GroundSpot);
    std::printf("  west tower door %d,%d is %d in %d steps and courtyard point %d,%d is %d in %d steps\n",
                exit->tx, exit->ty, direct.path.success, direct.path.step_count, arrival->tx, arrival->ty,
                across.path.success, across.path.step_count);
    exdeath_routes::check(direct.path.success && across.path.success && across.path.next_map_id == 4,
                          "the west tower door and the courtyard arrival work through the production planner");
}

void dwarven_passage_selection()
{
    Ff4Receipts receipts;
    receipts.fill(1);
    receipts[47] = receipts[70] = receipts[278] = 0;
    const auto closed = ff4_stage(receipts).objective;
    exdeath_routes::check(closed && closed->map == 125 && closed->contacts[0] == 17,
                          "the locked passage selects the soldier from the Dwarven Castle throne scene");
    receipts[278] = 1;
    const auto opened = ff4_stage(receipts).objective;
    exdeath_routes::check(opened && opened->map == 225 && opened->contacts[0] == 6,
                          "the native passage receipt resumes the route to Dr. Lugae");
    receipts[278] = 0;
    receipts[47] = receipts[48] = 1;
    receipts[49] = 0;
    const auto past = ff4_stage(receipts).objective;
    exdeath_routes::check(past && past->map == 210 && past->contacts[0] == 10,
                          "a save past Dr. Lugae stays past the passage prerequisite");
}

void sealed_door_selection()
{
    Ff4Receipts receipts;
    receipts.fill(1);
    receipts[257] = receipts[266] = receipts[270] = receipts[59] = receipts[60] = receipts[70] = 0;
    constexpr std::array doors{Chapter{257,269,9,{}}, Chapter{266,274,32,{}}, Chapter{270,289,10,{}}};
    for (const auto& door : doors) {
        const auto active = ff4_stage(receipts).objective;
        exdeath_routes::check(active && active->map == door.map && active->contacts[0] == door.actor,
                              "Sealed Cavern follows the next mandatory closed door");
        receipts[door.receipt] = 1;
    }
    const auto crystal = ff4_stage(receipts).objective;
    exdeath_routes::check(crystal && crystal->map == 290 && crystal->contacts[0] == 4,
                          "the third opened door resumes the Dark Crystal objective");
    receipts[257] = receipts[266] = receipts[270] = 0;
    receipts[59] = 1;
    const auto return_route = ff4_stage(receipts).objective;
    exdeath_routes::check(return_route && return_route->map == 289 && return_route->contacts[0] == 5,
                          "a collected Dark Crystal retires the door objectives on existing saves");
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
    std::thread worker([] {
        campaign();
        zot_contact_visibility();
        baron_west_tower_exit();
        dwarven_passage_selection();
        sealed_door_selection();
    });
    worker.join();
    std::printf("FFIV Storyline: %d checks, %d production legs, %d failures, %d worker-native calls\n",
                exdeath_routes::assertions,exdeath_routes::legs,exdeath_routes::failures,fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 1 : 0;
}
