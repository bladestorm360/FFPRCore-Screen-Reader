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
    std::optional<Cell> airship;
    bool mini = false;
    std::optional<exdeath_routes::ParkedVehicle> ship;
    int magic_keys = 0;
    bool thief = false;
    std::array<bool,13> unlocked_doors{};
    bool unei_following = false;
    std::optional<exdeath_routes::ParkedVehicle> spare_craft;

    void park_transport(int id, Cell at)
    {
        auto& parked = spare_craft &&
            baked_nav::journey_vehicle_family(id) == baked_nav::journey_vehicle_family(spare_craft->id)
            ? spare_craft : ship;
        parked = exdeath_routes::ParkedVehicle{id,map,at};
    }
};

std::optional<int> key_receipt(const baked::Submap& room, const route_progress::InteractionTarget& door)
{
    const auto* map = fixture::records.get(baked::name_of(room));
    const auto* gates = map ? map->get(L"key_gates") : nullptr;
    if (!gates || door.object_type != int(baked::ObjType::Entity)) return {};
    for (const auto& gate : gates->arr) {
        const auto* id = gate.get(L"id");
        const auto* cell = gate.get(L"cell");
        const auto* receipt = gate.get(L"receipt");
        if (id && id->n == door.entity_id && receipt && receipt->n >= 205 && receipt->n <= 217 &&
            cell && cell->arr.size() == 3 && cell->arr[0].n == door.cell.layer &&
            cell->arr[1].n == door.cell.x && cell->arr[2].n == door.cell.y)
            return int(receipt->n);
    }
    return {};
}

map_state::Flags quest_state(const Ff3Receipts& receipts, const baked::Submap& room, bool mini)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.local.fill(0);
    flags.area.fill(0);
    flags.treasure.fill(0);
    for (size_t i = 0; i < receipts.size(); ++i) flags.scenario[i] = receipts[i];
    flags.scenario[918] = receipts[0]; // The opening continuation enables the rock scene.
    flags.scenario[903] = receipts[16]; // The Djinn's aftermath loads the king's reward.
    flags.scenario[901] = receipts[17]; // The king gives the automatic canoe with his reward.
    flags.scenario[921] = receipts[24]; // The Dragon's Peak arrival enables the north contact.
    flags.scenario[922] = receipts[25] == 1 && receipts[28] == 0; // Bahamut's aftermath resets this marker.
    flags.scenario[937] = receipts[66]; // The Amur inn continuation sets ScenarioFlag4 169.
    flags.scenario[942] = receipts[73]; // The crash continuation enables Saronia's next scene state.
    flags.scenario[941] = receipts[75]; // Garuda's aftermath enables the castle engineers.
    flags.scenario[967] = receipts[85]; // Doga's Manor continuation opens the Grotto.
    flags.scenario[970] = receipts[96]; // The World of Darkness continuation enables its routes.
    flags.treasure[427] = receipts[84]; // Hecatoncheir's award collects the Fang of Earth.
    flags.treasure[422] = flags.treasure[423] = receipts[87]; // Both keys from the Doga cave scenes.
    flags.party_mini = mini ? 1 : 0;
    flags.current_map_id = room.first_map_id;
    const auto* record = fixture::records.get(baked::name_of(room));
    if (const auto* area = record ? record->get(L"area_id") : nullptr) flags.current_area_id = int(area->n);
    return flags;
}

bool scripted_arrival(Arrival& party, const Ff3Receipts& receipts, int map, int point)
{
    const auto* room = baked::submap_by_map_id(map);
    if (!room) return false;
    map_state::Resolver state(quest_state(receipts,*room,party.mini),fixture::records);
    const auto* entry = baked_nav::point_in(*room,point,state);
    if (!entry) return false;
    party.map = map;
    party.cell = {room->world ? 1 : entry->layer,entry->tx,entry->ty};
    party.vehicle = 1;
    return true;
}

std::optional<Arrival> replay(const Ff3Receipts& receipts, Arrival here, const Objective& objective)
{
    const std::array canoe{baked::transport(2)->group};
    const auto automatic = std::span<const int>{canoe}.first(receipts[17] == 1 ? 1 : 0);
    const int objective_flag = static_cast<int>(objective.id)-static_cast<int>(ObjectiveId::Ff3Scenario);
    const bool may_unlock = objective_flag == 72 || objective_flag == 79;
    std::set<std::tuple<int, int, int, int, int>> visited;
    baked_nav::Pending pending;
    bool pirate_moved = false;
    size_t tavern_step = 0;
    constexpr std::array<Cell,3> tavern_patrol{{{1,20,23},{1,21,23},{1,21,24}}};
    for (int leg = 0; leg < 48; ++leg) {
        const auto paid_doors=static_cast<int>(std::count(here.unlocked_doors.begin(),here.unlocked_doors.end(),true));
        if (!visited.emplace(here.map, here.cell.layer, here.cell.x, here.cell.y, paid_doors).second) return {};
        const auto* room = baked::submap_by_map_id(here.map);
        const auto candidates = contacts(objective, here.map);
        if (!room || candidates.size() != 1) return {};
        const auto& target = candidates.front();
        auto state = quest_state(receipts, *room, here.mini);
        if (here.map == 142) state.local[1] = here.unei_following ? 1 : 0;
        if (may_unlock) {
            state.magic_keys = here.magic_keys;
            state.party_thief = here.thief;
        }
        for (size_t i=0;i<here.unlocked_doors.size();++i)
            if (here.unlocked_doors[i]) state.scenario[205+i] = 1;
        exdeath_routes::RouteObservations observations{automatic};
        observations.pending = &pending;
        if (here.airship) observations.additional_vehicle = exdeath_routes::ParkedVehicle{3, 1, *here.airship};
        if (here.ship) observations.additional_vehicle = here.ship;
        observations.second_vehicle = here.spare_craft;
        if (here.map == 51 && receipts[34] == 0)
            observations.wandering_npc = std::pair{11, pirate_moved ? Cell{1,33,15} : Cell{1,33,16}};
        if (here.map == 115 && receipts[74] == 0)
            observations.wandering_npc = std::pair{29,tavern_patrol[tavern_step]};
        const auto planned = exdeath_routes::route(here.map, here.cell, state, target.goal, target.kind,
                                                   false, here.vehicle, {}, {}, {}, {}, 4, {}, observations);
        const auto& path = planned.path;
        std::printf("%s from %d/L%d,%d,%d -> %d, %d steps | %s %s\n", text::to_utf8(objective.label).c_str(),
                    here.map, here.cell.layer, here.cell.x, here.cell.y, path.next_map_id,
                    path.step_count, text::to_utf8(path.reason).c_str(), text::to_utf8(path.error).c_str());
        if (room->world) {
            if (here.airship) std::printf("  transport %d, parked aircraft at %d,%d\n", here.vehicle, here.airship->x, here.airship->y);
            for (const auto& part : path.walk_phases) {
                if (part.cells.empty()) continue;
                std::printf("  vehicle action %d, transport %d, movement %d, phase end %d,%d\n",
                            int(part.vehicle_before), part.transportation_id, part.movement_transportation_id,
                            part.cells.back().x, part.cells.back().y);
            }
        }
        if (!path.success || path.required_trap || path.walk_phases.empty()) return {};
        const auto& phase = path.walk_phases.back();
        if (phase.cells.empty()) return {};
        const Cell end = phase.cells.back();
        if (may_unlock && !room->world && !path.next_map_id && planned.active && planned.active->key_approach) {
            const auto& door = phase.arrival_interaction;
            const auto receipt = door ? key_receipt(*room,*door) : std::nullopt;
            if (!door || !receipt || !door->continue_route || phase.arrival_direction < 0 ||
                baked_route::direction_towards(end,door->cell,room->width,room->height) != phase.arrival_direction ||
                end.layer != door->cell.layer || std::abs(end.x-door->cell.x)+std::abs(end.y-door->cell.y) != 1)
                return {};
            const size_t index = *receipt - 205;
            if (here.unlocked_doors[index] || (!here.thief && here.magic_keys == 0)) return {};
            if (!here.thief) --here.magic_keys;
            here.unlocked_doors[index] = true;
            here.cell = end;
            pending = planned.pending;
            continue;
        }
        if (path.npc_approach) {
            std::printf("  NPC approach to L%d,%d,%d; waits for native movement %d\n",
                        end.layer,end.x,end.y,phase.wait_for_npc);
            if (here.map == 115 && receipts[74] == 0 && phase.wait_for_npc &&
                tavern_step+1 < tavern_patrol.size() && end == Cell{1,20,24-int(tavern_step)}) {
                // East and south are legal native patrol steps. The first
                // still overlaps the route, so prove the second wait as well.
                const auto before = tavern_patrol[tavern_step];
                const auto after = tavern_patrol[tavern_step+1];
                const auto& grid = baked::grids(*room);
                const bool in_move_area = std::any_of(grid.objects.begin(),grid.objects.end(),[&](const auto& actor) {
                    return actor.type == baked::ObjType::MoveArea && actor.entity_id() == 31 &&
                        actor.contains(after.x,after.y);
                });
                const auto movement = baked_nav::walk_request(*room,before);
                if (!in_move_area || !baked_route::open(movement,grid,after) ||
                    !baked_route::edge_allowed(movement,grid,before,after)) return {};
                ++tavern_step;
                here.cell = end;
                continue;
            }
            // Actor 11 starts in the single-tile passage. Its authored
            // move area admits a one-tile shift north onto the wider floor.
            // First prove the wait at the choke point, then use that legal
            // live position in the next route snapshot.
            if (here.map != 51 || pirate_moved || receipts[34] != 0 ||
                !phase.wait_for_npc || end != Cell{1,33,17}) return {};
            pirate_moved = true;
            here.cell = end;
            continue;
        }
        if (room->world) for (const auto& part : path.walk_phases) {
            if (part.vehicle_before == route_progress::VehicleAction::ConfirmLand && part.transportation_id == 3) {
                if (!part.action_cell) return {};
                here.airship = *part.action_cell;
                here.vehicle = 1;
            }
            if (part.movement_transportation_id == 3) here.vehicle = 3;
            const auto campaign_craft = [](int id) {
                return id == 5 || baked_route::enterprise_pair(id) || id == 8 || id == 9 || id == 10 || id == 14;
            };
            if (part.vehicle_before == route_progress::VehicleAction::WalkOff && campaign_craft(part.transportation_id))
                here.vehicle = 1;
            const int movement = part.movement_transportation_id;
            if (campaign_craft(movement)) {
                here.vehicle = movement;
                if (!part.cells.empty()) here.park_transport(movement, part.cells.back());
            }
            if (part.vehicle_before == route_progress::VehicleAction::ConfirmLand && campaign_craft(part.transportation_id)) {
                if (!part.action_cell) return {};
                here.vehicle = 1;
                here.park_transport(part.transportation_id, *part.action_cell);
            }
        }
        if (path.next_map_id) {
            const auto& crossing = planned.pending.incoming_transition;
            if (!crossing || crossing->destination != path.next_map_id || crossing->random_transfer || crossing->entry != end) {
                std::printf("  Incorrect crossing receipt: path end L%d,%d,%d, map %d, observed %d\n",
                            end.layer,end.x,end.y,path.next_map_id,crossing.has_value());
                return {};
            }
            pending = planned.pending;
            pending.completed_transitions.push_back(*crossing);
            pending.incoming_transition.reset();
            here.map = crossing->destination;
            here.cell = crossing->arrival;
            if (room->world && baked::submap_by_map_id(here.map)->world &&
                (here.vehicle == 6 || here.vehicle == 15)) {
                // The native border callback carries the flying Enterprise
                // at the new position, with the model for the destination world.
                here.vehicle = here.map == 2 ? 15 : 6;
                here.ship = exdeath_routes::ParkedVehicle{here.vehicle,here.map,here.cell};
            }
            if (room->first_map_id == 4 && here.map == 3) {
                here.vehicle = 14; // The native dive conversion retains the Nautilus and its position.
                here.ship = exdeath_routes::ParkedVehicle{14,3,here.cell};
            }
            if (room->first_map_id == 242 && crossing->entity_id == 2350 && here.map == 3) {
                // The Temple exit continuation places and boards the
                // submarine, independently of which entrance was used.
                here.cell = {1,44,139};
                here.vehicle = 14;
                here.ship = exdeath_routes::ParkedVehicle{14,3,here.cell};
            }
            if (room->first_map_id == 3 && here.map == 4) {
                here.vehicle = 9;
                here.ship = exdeath_routes::ParkedVehicle{9,4,here.cell};
            }
            continue;
        }
        if (here.map != target.goal.map_id || planned.goal.entity_id != target.goal.entity_id) return {};
        if (target.kind == TargetKind::Interact) {
            const auto& actor = phase.arrival_interaction;
            if (!actor || actor->entity_id != target.goal.entity_id || actor->cell != target.goal.cell) return {};
            const bool cabin_helm = here.map == 143 && objective.map != 143 && actor->entity_id == 0;
            auto type = cabin_helm ? baked::ObjType::Warp : objective.object_type;
            if (type == baked::ObjType::Warp) {
                const auto& grid = baked::grids(*room);
                const auto edge = std::find_if(grid.objects.begin(), grid.objects.end(), [&](const auto& object) {
                    return object.type == type && object.entity_id() == actor->entity_id &&
                           object.layer == actor->cell.layer && object.contains(actor->cell.x, actor->cell.y);
                });
                const auto* contact = edge == grid.objects.end() ? nullptr : baked_nav::manual_warp_actor(grid, *edge);
                if (!contact) return {};
                type = contact->type;
            }
            if (actor->object_type != static_cast<int>(type)) return {};
            if (cabin_helm) {
                if (!here.ship || here.ship->id != 10 || here.ship->map != 4) return {};
                // sc_ship_0008 takes control at the existing craft location.
                here.map = 4;
                here.cell = here.ship->cell;
                here.vehicle = 10;
                pending = {};
                continue;
            }
        } else if (end != target.goal.cell) {
            return {};
        }
        here.cell = end;
        return here;
    }
    return {};
}

void audit_crystal_tower(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {92,93,94,351,96,97,98,99,100,101,102,103,104,105}) {
        const auto stage = ff3_stage(receipts,party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected,"the Earth Crystal, tower and darkness objectives follow their native receipts");
        if (!selected) return;
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached && reached->map == stage.objective->map,
              "the previous ready field state reaches the next finale contact");
        if (!reached || reached->map != stage.objective->map) return;
        party = *reached;
        receipts[receipt] = 1;
        switch (receipt) {
        case 92:
            party.cell = {party.cell.layer,10,14}; // Titan victory places the leader south of the Crystal.
            break;
        case 351:
            if (!scripted_arrival(party,receipts,314,1)) {
                check(false,"the mirror sequence reaches the top floor's native entry");
                return;
            }
            party.cell = {party.cell.layer,16,30}; // Last mirror continuation, before player control.
            break;
        case 96:
            if (!scripted_arrival(party,receipts,325,1)) {
                check(false,"Xande's aftermath reaches the actual World of Darkness arrival");
                return;
            }
            party.cell = {party.cell.layer,20,17};
            break;
        case 97: case 99: case 101: case 103:
            party.cell = {party.cell.layer,9,14}; // Each guardian scene moves the leader one tile north.
            break;
        default:
            break;
        }
    }
    check(ff3_stage(receipts,341).complete,"the ending receipt completes the audited FFIII campaign");
}

void audit_unei(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {80,81,81,82,83}) {
        const auto stage = ff3_stage(receipts,party.map,party.unei_following ? 1 : 0);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base+receipt;
        check(selected,"Unei and the Ancient Ruins follow the native campaign receipts");
        if (!selected) return;
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(),"the previous playable state reaches the next Unei interaction or scene");
        if (!reached) return;
        party = *reached;
        if (receipt == 81 && !party.unei_following) {
            check(stage.objective->contacts[0] == 4 && stage.objective->kind == TargetKind::Interact,
                  "the awake Unei is a separate native conversation before the Fang scene");
            party.unei_following = true; // sc_e_0318 sets the map-local joining result.
            continue;
        }
        if (receipt == 81)
            check(stage.objective->contacts[0] == 7,"the Fang scene activates after Unei begins following");
        receipts[receipt] = 1;
    }
    const bool boarded = scripted_arrival(party,receipts,143,1);
    check(boarded,"the Invincible boarding scene transfers the party to its native cabin");
    if (!boarded) return;
    check(party.ship && party.ship->id == 9 && party.ship->map == 4,
          "the surfaced Nautilus remains at its last native berth");
    party.spare_craft = party.ship;
    // The continuation parks the Invincible before entering the cabin. The
    // cabin scene walks the leader to x10 and leaves them on row 19.
    party.ship = exdeath_routes::ParkedVehicle{10,4,{1,47,59}};
    party.cell = {0,10,19};
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base+84,
          "the Invincible acquisition selects the Cave of Shadows guardian");
    if (!onward.objective) return;
    const auto fang = replay(receipts,party,*onward.objective);
    check(fang && fang->map == 290,"the first controllable cabin pose reaches the Cave of Shadows guardian");
    if (!fang || fang->map != 290) return;

    receipts[84] = 1;
    party = *fang;
    party.cell = {party.cell.layer,11,25}; // The award moves the leader within the same layer.
    for (const int receipt : {85,86,87}) {
        const auto next = ff3_stage(receipts,party.map);
        check(next.objective && static_cast<int>(next.objective->id) == base+receipt,
              "the Fang of Earth leads to Doga and Unei in story order");
        if (!next.objective) return;
        const auto reached = replay(receipts,party,*next.objective);
        check(reached.has_value(),"the previous playable state reaches the next Doga cave objective");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 85) {
            const bool transferred = scripted_arrival(party,receipts,291,1);
            check(transferred,"Doga's Manor scene leads to the actual Grotto entrance");
            if (!transferred) return;
            party.cell = {party.cell.layer,30,8};
        }
    }

    for (const int receipt : {88,89,90,91}) {
        const auto next = ff3_stage(receipts,party.map);
        check(next.objective && static_cast<int>(next.objective->id) == base+receipt,
              "the four Fang statues follow the native receipt order");
        if (!next.objective) return;
        const auto reached = replay(receipts,party,*next.objective);
        check(reached && reached->map == 4 && reached->vehicle == 1,
              "the party reaches the next statue on foot through the real entrances");
        if (!reached || reached->map != 4) return;
        party = *reached;
        receipts[receipt] = 1;
        ++party.cell.y; // Each statue scene backs the leader one cell south.
    }
    audit_crystal_tower(receipts,party);
}

void audit_magic_circle(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    using baked::ObjType;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    const auto stage = ff3_stage(receipts,party.map);
    const bool selects_wall = stage.objective && static_cast<int>(stage.objective->id) == base+198 &&
        stage.objective->object_type == ObjType::Entity;
    check(selects_wall,"Storyline selects the wall switch before the magic circle");
    if (!selects_wall) return;
    const auto switch_stance = replay(receipts,party,*stage.objective);
    check(switch_stance.has_value(),"the first playable position after meeting Doga reaches the wall switch");
    if (!switch_stance) return;
    party = *switch_stance;
    receipts[198] = 1;
    const auto opening = ff3_stage(receipts,party.map);
    const bool selects_opening = opening.objective && static_cast<int>(opening.objective->id) == base+195 &&
        !opening.objective->instruction.empty();
    check(selects_opening,"after opening the wall Storyline explains Mini and selects the small opening");
    if (!selects_opening) return;
    party.mini = true; // The native Mini spell is applied to the active party before using the opening.
    const auto entrance_stance = replay(receipts,party,*opening.objective);
    check(entrance_stance.has_value(),"the opened wall exposes the Mini entrance for examination");
    if (!entrance_stance) return;
    party = *entrance_stance;
    receipts[195] = 1;
    const bool entered = scripted_arrival(party,receipts,238,1);
    check(entered,"examining the Mini opening leads to the actual grotto entrance");
    if (!entered) return;
    const auto circle = ff3_stage(receipts,party.map);
    const bool selected = circle.objective && static_cast<int>(circle.objective->id) == base+78;
    check(selected,"Storyline selects the upgrade scene after entering the grotto");
    if (!selected) return;
    const auto reached = replay(receipts,party,*circle.objective);
    check(reached.has_value(),"the grotto's playable floors lead to Doga's circle trigger");
    if (!reached) return;
    party = *reached;
    receipts[78] = 1;
    const bool returned = scripted_arrival(party,receipts,4,15);
    check(returned,"the circle returns to the correct Surface World PointIn");
    if (!returned) return;
    const auto onward = ff3_stage(receipts,party.map);
    const bool temple_selected = onward.objective && static_cast<int>(onward.objective->id) == base+79 &&
        onward.objective->map == 3;
    check(temple_selected,"the Nautilus upgrade selects the real underwater entrance to the Temple of Time");
    const bool parked = party.ship && party.ship->id == 8 && party.ship->map == 4;
    check(parked,"the original Nautilus remains at the native landing used to reach the manor");
    if (!temple_selected || !parked) return;
    // The native remodel keeps the parked position and changes the model.
    party.ship->id = 9;
    for (const int door : {4,5}) {
        auto entrance = *onward.objective;
        entrance.contacts = {door,-1,-1};
        const auto reached_door = replay(receipts,party,entrance);
        check(reached_door && reached_door->vehicle == 14,
              "the upgraded Nautilus can board, dive and reach the chosen native underwater entrance");
        if (!reached_door) continue;
        auto inside = *reached_door;
        inside.vehicle = 1;
        const bool entered_temple = scripted_arrival(inside,receipts,242,1);
        check(entered_temple,"the native underwater entrance leads to the Temple of Time");
        if (!entered_temple) continue;
        const auto temple = ff3_stage(receipts,inside.map);
        const bool lute_selected = temple.objective && static_cast<int>(temple.objective->id) == base+79 &&
            temple.objective->map == 252;
        check(lute_selected,"Storyline advances to Noah's Lute once inside the temple");
        if (!lute_selected || door != 4) continue;
        auto locked = inside;
        locked.thief = false;
        locked.magic_keys = 0;
        check(!replay(receipts,locked,*temple.objective),"the temple gates remain closed without keys or a Thief");
        const auto lute = replay(receipts,inside,*temple.objective);
        check(lute.has_value(),"an active Thief reaches Noah's Lute through the actual temple locks");
        if (!lute) continue;
        const auto count = [](const Arrival& at) {
            return static_cast<int>(std::count(at.unlocked_doors.begin(),at.unlocked_doors.end(),true));
        };
        locked.magic_keys = count(*lute)-count(inside);
        const auto with_keys = replay(receipts,locked,*temple.objective);
        check(with_keys && with_keys->magic_keys==0,"the same temple journey can spend the verified number of Magic Keys");
        auto lute_obtained = receipts;
        lute_obtained[79] = 1;
        audit_unei(lute_obtained,*lute);
    }
}

void audit_saronia(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {73,128,74,75,76,77}) {
        const auto stage = ff3_stage(receipts,party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected,"Saronia and Doga follow the native campaign receipts");
        if (!selected) return;
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(),"the actual party position reaches the next Saronia or Doga contact");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 73) {
            const bool in_flight = party.vehicle == 6;
            check(in_flight,"the released Enterprise activates Saronia's scene while flying");
            if (!in_flight) return;
            party.vehicle = 1;
            party.ship.reset();
            const bool landed = scripted_arrival(party,receipts,105,1);
            check(landed,"the native crash continuation restores control on foot in Castle Saronia");
            if (!landed) return;
            party.cell = {party.cell.layer,22,21};
        }
        if (receipt == 74) party.cell = {party.cell.layer,8,11};
        if (receipt == 75) {
            const bool arrived = scripted_arrival(party,receipts,106,1);
            check(arrived,"the guard and Garuda scene leave the party in the royal chamber");
            if (!arrived) return;
            party.cell = {party.cell.layer,9,9};
        }
        if (receipt == 76) party.ship = exdeath_routes::ParkedVehicle{8,4,{1,83,62}};
    }
    // Doga's scene leaves the controlled leader one tile south of its contact.
    party.cell = {party.cell.layer,7,10};
    audit_magic_circle(receipts,party);
}

void audit_amur(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    // The restored world still has the chained Enterprise. It is not a
    // usable vehicle until Goldor's scene swaps it for the free model.
    party.ship.reset();
    for (const int receipt : {68,69,70,71}) {
        const auto stage = ff3_stage(receipts,party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected,"Amur and its sewer contacts follow the native receipts");
        if (!selected) return;
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(),"the previous playable state reaches the next Amur interaction");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 68) party.cell = {party.cell.layer,23,26};
        if (receipt == 69 || receipt == 71) {
            const bool returned = scripted_arrival(party,receipts,97,1);
            check(returned,"the native conversation returns the party to the verified Amur entry");
            if (!returned) return;
            party.cell = receipt == 69 ? Cell{party.cell.layer,31,13} : Cell{party.cell.layer,21,30};
        }
        if (receipt == 70) party.cell = {1,16,9};
    }
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 72,
          "the Levigrass Shoes advance Storyline to Goldor's Manor");
    if (!onward.objective || static_cast<int>(onward.objective->id) != base + 72) return;
    check(!replay(receipts,party,*onward.objective),"Goldor's locked approaches require a key or an active Thief");
    for (const bool thief : {false,true}) {
        auto approach = party;
        approach.thief = thief;
        approach.magic_keys = thief ? 0 : 1;
        const auto reached = replay(receipts,approach,*onward.objective);
        check(reached && std::count(reached->unlocked_doors.begin(),reached->unlocked_doors.end(),true) == 1 &&
              reached->magic_keys == 0,"a Magic Key or Thief opens one actual door and continues to Goldor");
        if (thief && reached) {
            // Goldor's victory swaps the chained vehicle for the original
            // restored-world Enterprise at the same authored berth.
            auto after = *reached;
            after.cell = {1,9,12};
            after.ship = exdeath_routes::ParkedVehicle{13,4,{1,170,177}};
            auto victorious = receipts;
            victorious[72] = 1;
            audit_saronia(victorious,after);
        }
    }
}

void audit_water_crystal(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    check(party.ship && party.ship->id == 5 && party.cell == Cell{1,26,13},
          "Cid receives the Wheel of Time from the southern stance and retains the actual ship berth");
    if (!party.ship) return;
    const auto wreck = ff3_stage(receipts,party.map).objective;
    if (wreck) check(!replay(receipts,party,*wreck), "the unmodified Enterprise cannot reach the flooded world");
    party.ship->id = 13; // RemodelEnterprise replaces the old ship model without moving the berth.
    for (const int receipt : {63,64,65,66}) {
        const auto stage = ff3_stage(receipts,party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "Aria and the Water Crystal follow their native receipts");
        if (!selected) return;
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(), "the actual party position connects to the next Water Crystal contact");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 63) {
            check(party.ship && party.ship->map == 2 && party.ship->id == 16,
                  "the Enterprise crosses from the Floating Continent and lands as the flooded-world ship");
            // The accepted potion sequence moves the leader west one,
            // then south two and east one before Aria joins.
            party.cell.y += 2;
        }
        if (receipt == 64) party.cell = {1,8,9}; // Aria's shard scene walks the leader here.
        if (receipt == 66) {
            const bool landed = scripted_arrival(party,receipts,100,1);
            check(landed, "the restored-world continuation arrives at the actual Amur inn");
            if (!landed) return;
            party.cell = {1,8,8}; // The last controlled pose in sc_e_0067_3.
        }
    }
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 68,
          "the Water Crystal continuation selects the four men in Amur");
    if (onward.objective && static_cast<int>(onward.objective->id) == base + 68)
        audit_amur(receipts,party);
}

void audit_hein(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {54,55,56,59,61,62}) {
        const auto stage = ff3_stage(receipts,party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "Tokkul, Castle Hein and Argus follow their native receipts");
        if (!selected) return;
        if (receipt == 56) party.mini = true; // The player casts Mini before confirming the hole.
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(), "the current party position connects to the next Castle Hein chapter contact");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 54 || receipt == 56) {
            const bool landed = scripted_arrival(party,receipts,receipt == 54 ? 194 : 195,1);
            check(landed, "the Tokkul capture and Mini hole arrive at their native PointIn");
            if (!landed) return;
            if (receipt == 56) party.mini = false;
        }
        if (receipt == 59) {
            // Hein's battle continuation plays the Living Woods scene and
            // writes both flags before it returns control on the world map.
            receipts[60] = 1;
            const bool returned = scripted_arrival(party,receipts,1,26);
            check(returned && party.cell == Cell{1,41,66}, "the Elder Tree uses the native world entrance for its continuation");
            if (!returned) return;
            // sc_e_0061_1 places the controlled leader after loading PointIn 26.
            party.cell = {1,42,65};
        }
    }
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 63,
          "Cid's Enterprise upgrade advances Storyline to the Wrecked Ship");
    if (onward.objective && static_cast<int>(onward.objective->id) == base + 63)
        audit_water_crystal(receipts,party);
}

void audit_fire_crystal(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {46,48,49,50,199,51,52,53}) {
        const auto stage = ff3_stage(receipts, party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "the Underground Lake and Fire Crystal objectives follow their native receipts");
        if (!selected) return;
        if (stage.advice) {
            const auto advice = replay(receipts,party,*stage.advice);
            check(advice.has_value(), "the dwarf clue about Gutsco is reachable before the Molten Cave");
            if (!advice) return;
        }
        if (receipt == 199) {
            const auto beyond_door = ff3_stage(receipts,192).objective;
            check(beyond_door && static_cast<int>(beyond_door->id) == base + 51,
                  "a party beyond the Molten Cave door can still go directly to the Salamander");
            if (!beyond_door) return;
            check(!replay(receipts,party,*beyond_door), "the former Salamander route fails with the rock door closed");
            Arrival local = party;
            local.map = 191;
            local.cell = {1,8,25}; // Owner's recorded B3 starting position.
            check(replay(receipts,local,*stage.objective).has_value(), "the Rock is reachable from the reported B3 position");
        }
        const auto reached = replay(receipts,party,*stage.objective);
        check(reached.has_value(), "the native arrival connects to the next Underground Lake or Fire Crystal contact");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 46) {
            const bool landed = scripted_arrival(party,receipts,185,1);
            check(landed, "the Frog dive lands at the actual Underground Lake entrance");
            if (!landed) return;
        }
        if (receipt == 48) receipts[47] = 1; // The victory awards the horn and adds the trailing shadow.
        if (receipt == 49) --party.cell.y;   // Returning the horn moves the controlled leader one tile north.
    }
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 54,
          "the dwarf's warning advances the Storyline to Tokkul");
    if (onward.objective && static_cast<int>(onward.objective->id) == base + 54) {
        --party.cell.x; // The warning scene moves the controlled leader one tile west.
        audit_hein(receipts,party);
    }
}

void audit_owen(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    party.mini = false;
    // The Tozus patient places the Enterprise at this berth. All previous
    // verified travel was on foot, so the ship is still there.
    party.ship = exdeath_routes::ParkedVehicle{5,1,{1,81,79}};
    for (const int receipt : {38,39,40,41,42,225,43,44}) {
        const auto stage = ff3_stage(receipts, party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "the next Tower of Owen objective follows the prior native receipt");
        if (!selected) return;
        if (receipt == 225) {
            const auto beyond_wall = ff3_stage(receipts,180).objective;
            check(beyond_wall && static_cast<int>(beyond_wall->id) == base + 43,
                  "a native arrival beyond the hidden wall can still go straight to Medusa");
            if (!beyond_wall) return;
            check(!replay(receipts,party,*beyond_wall), "the old Medusa route fails with the wall closed");
        }
        const auto reached = replay(receipts, party, *stage.objective);
        check(reached.has_value(), "the actual prior arrival connects to the Gulgan or Tower objective");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        if (receipt == 39) {
            // Casting Toad makes the crossing available. The waterway
            // transfers to 175, PointIn 1, even on return visits.
            const bool landed = scripted_arrival(party,receipts,175,1);
            check(landed, "the Frog waterway lands at the native Tower entrance");
            if (!landed) return;
        }
        if (receipt == 42) --party.cell.y; // The fifth-floor scene leaves the leader one tile north.
        if (receipt == 44) {
            party.map = 1;
            party.cell = {1,64,32}; // The engine scene's world return, PointIn 22.
        }
    }
    const auto onward = ff3_stage(receipts,party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 46,
          "Owen's world return advances to the Underground Lake");
    if (onward.objective && static_cast<int>(onward.objective->id) == base + 46)
        audit_fire_crystal(receipts,party);
}

void audit_dragon_and_nepto(Ff3Receipts receipts, Arrival party)
{
    using exdeath_routes::check;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    for (const int receipt : {24,25,28,29,30,31,33,34}) {
        const auto stage = ff3_stage(receipts, party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "the Dragon's Peak to Nepto receipt selects the actual next objective");
        if (!selected) return;
        if (stage.advice) {
            const auto advice = replay(receipts, party, *stage.advice);
            check(advice.has_value(), "the optional Tozus explanation is reachable after obtaining Mini");
            if (!advice) return;
        }
        if (receipt == 29) {
            auto normal = party;
            normal.mini = false;
            check(!replay(receipts, normal, *stage.objective), "the Tozus world contact stays closed without Mini");
        }
        if (receipt == 29 || receipt == 31) {
            // At Nepto the party can walk up to the statue without Mini.
            // Its native interaction checks Mini before transferring to 170.
            party.mini = true;
        }
        const auto reached = replay(receipts, party, *stage.objective);
        check(reached.has_value(), "the actual prior arrival routes to the next native contact");
        if (!reached) return;
        party = *reached;
        receipts[receipt] = 1;
        switch (receipt) {
        case 24:
            // The world scene owns the transfer and places the party at the
            // bottom of Dragon's Peak after the camera returns to the leader.
            party = {165, {1,13,35}};
            break;
        case 25:
            // The north contact's callback changes map to 166, PointIn 1.
            // The ensuing scene leaves the controlled leader at (17,13).
            party = {166, {1,17,13}};
            break;
        case 28:
            // The summit aftermath runs the intro and battle before awarding
            // Mini. Its last controlled leader position is on the world map.
            receipts[26] = receipts[27] = 1;
            party = {1, {1,91,80}};
            break;
        case 31: {
            const bool landed = scripted_arrival(party,receipts,170,1);
            check(landed, "the Nepto statue's opening leads to its real native arrival");
            if (!landed) return;
            break;
        }
        case 33:
            receipts[32] = 1;
            party.cell = {0,13,8};
            break;
        default:
            break;
        }
    }
    const auto onward = ff3_stage(receipts, party.map);
    check(onward.objective && static_cast<int>(onward.objective->id) == base + 38,
          "the statue's native reward retires the Nepto chapter and selects the Gulgan");
    if (onward.objective && static_cast<int>(onward.objective->id) == base + 38)
        audit_owen(receipts,party);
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
    for (const int receipt : {1, 2, 6, 8, 9, 10, 11, 194, 12, 224, 14, 16, 17, 18, 19, 20}) {
        const auto stage = ff3_stage(receipts, party.map);
        const bool selected = stage.objective && static_cast<int>(stage.objective->id) == base + receipt;
        check(selected, "the prior FFIII receipt selects the actual next objective");
        if (!selected) return;
        if (receipt == 224) {
            const auto beyond_wall = ff3_stage(receipts, 163).objective;
            const bool sara = beyond_wall && static_cast<int>(beyond_wall->id) == base + 14;
            check(sara, "a native arrival past the wall can still approach Sara");
            if (!sara) return;
            check(!replay(receipts, party, *beyond_wall), "the old direct route from Sasune fails with the wall closed");
        }
        if (stage.advice) {
            const auto clue = replay(receipts, party, *stage.advice);
            check(clue.has_value(), "the optional dialogue is reachable from the same active chapter");
            if (!clue) return;
        }
        if (receipt == 20) {
            const bool parked = party.airship.has_value();
            check(parked, "the native landing retained Cid's aircraft for the boulder route");
            if (!parked) return;
            auto on_foot = party;
            on_foot.airship.reset();
            check(!replay(receipts, on_foot, *stage.objective), "walking onto the boulder cannot start the aircraft scene");
            const Arrival mounted{1, *party.airship, 3, party.airship};
            const auto direct = replay(receipts, mounted, *stage.objective);
            check(direct && direct->vehicle == 3, "the same boulder route works when already aboard the airship");
        }
        const auto reached = replay(receipts, party, *stage.objective);
        check(reached.has_value(), "the native arrival connects to the intended FFIII interaction or trigger");
        if (!reached) return;
        receipts[receipt] = 1;
        party = *reached;
        if (receipt == 1) party.cell = {1,15,14}; // sc_e_0002 places the leader in front of the rock.
        if (receipt == 6) party.cell = {1,10,16}; // The Land Turtle's victory continuation restores the leader here.
        if (receipt == 8) party.cell = {1,10,12}; // The Wind Crystal's continuation regathers the party here.
        if (receipt == 194) party = {1, {1,91,58}, 3, Cell{1,91,58}}; // sc_e_0333_1 owns the board and world placement.
        if (receipt == 12) party.cell = {0,11,8}; // The king's audience returns control in front of the throne.
        if (receipt == 14) party.cell = {1,12,9}; // Sara's scene places the leader beside her.
        if (receipt == 16) {
            // The victory sequence visits the Crystal and returns to map 26, PointIn 1.
            receipts[15] = 1;
            party.map = 26;
            party.cell = {0,11,15};
        }
        if (receipt == 17) party.cell = {0,11,8};
        if (receipt == 18) party.cell = {1,15,23};
        if (receipt == 19) party.cell = {1,10,12};
        if (receipt == 20) {
            check(party.vehicle == 3, "the reinforced airship reaches the boulder in flight");
            if (party.vehicle != 3) return;
            party = {1, {1,84,47}}; // sc_e_0021 lands the party and destroys vehicle 3.
        }
    }
    const auto next = ff3_stage(receipts, party.map);
    check(next.objective && static_cast<int>(next.objective->id) == base + 21,
          "the next objective after the boulder is Caanan");
    if (!next.objective) return;
    const auto caanan = replay(receipts, party, *next.objective);
    check(caanan.has_value(), "the actual boulder aftermath connects on foot to the Caanan scene");
    if (!caanan) return;
    receipts[21] = 1;
    // The scene moves the leader to the dancer's tile and one step north.
    audit_dragon_and_nepto(receipts, {36, {1,25,23}});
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
    std::printf("FFIII Storyline replay: %d checks, %d production legs, %d unresolved, %d worker-native calls\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures, fixture::wrong_owner.load());
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
