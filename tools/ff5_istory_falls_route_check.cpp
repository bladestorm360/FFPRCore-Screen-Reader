// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main

namespace falls_routes {
using namespace field;
using namespace baked_nav;
using exdeath_routes::route;
using exdeath_routes::check;

map_state::Flags flags(int map, int mask, int timer = 0) {
    auto value = exdeath_routes::flags(map,0,0);
    value.current_area_id = 69;
    for (int receipt : {125,139,146,149}) value.scenario[receipt] = 1;
    value.scenario[293] = 1;
    value.scenario[358] = timer;
    for (int i = 0; i < 3; ++i) value.scenario[402+i] = (mask >> i) & 1;
    return value;
}

MapGoal goal(int map, int entity, Cell cell, std::wstring raw, bool strict) {
    MapGoal result;
    result.map_id = map;
    result.entity_id = entity;
    result.cell = cell;
    result.raw_name = std::move(raw);
    result.avoid_other_events = strict;
    result.allow_scripted_crossings = true;
    return result;
}

bool replay_ether(int map, Cell start, const MapGoal& target)
{
    Pending pending;
    for (int i=0;i<16;++i) {
        exdeath_routes::RouteObservations observations;
        observations.pending = &pending;
        const auto leg = route(map,start,flags(map,4),target,TargetKind::Interact,
                               false,1,{},{},{},{},4,{},observations);
        if (!leg.path.success || leg.path.walk_phases.empty()) return false;
        if (!leg.path.next_map_id) {
            const auto& action = leg.path.walk_phases.back().arrival_interaction;
            return map == 476 && action && action->entity_id == target.entity_id &&
                action->cell == target.cell;
        }
        const auto crossing = leg.pending.incoming_transition;
        if (!crossing || crossing->destination != leg.path.next_map_id) return false;
        map = crossing->destination;
        start = crossing->arrival;
        pending = leg.pending;
    }
    return false;
}

bool replay_current_route(int map, Cell start, const MapGoal& target, TargetKind kind, bool require_crossing = false) {
    RouteSnapshot replay(map_state::Resolver(flags(map,0),fixture::records));
    bool crossed = false;
    for (int i=0; i<12; ++i) {
        exdeath_routes::RouteObservations observations;
        observations.pending = &replay.pending;
        const auto step = route(map,start,flags(map,0),target,kind,false,1,{},{},{},{},4,{},observations);
        const auto& path = step.path;
        if (!path.success || path.required_trap || path.walk_phases.empty()) return false;
        const auto& last = path.walk_phases.back();
        if (last.cells.empty()) return false;
        const auto crossing = step.pending.incoming_transition;
        if (!crossing) {
            return (!require_crossing || crossed) && !path.next_map_id && map == target.map_id &&
                last.cells.back() == target.cell && (kind != TargetKind::Infer ||
                    (last.cells.size() >= 2 && last.action_after == L"Ride the current" && !last.manual_after));
        }
        if (crossing->destination != path.next_map_id || crossing->entry != last.cells.back()) return false;
        const bool same_floor = crossing->destination == map;
        if (same_floor && (crossing->arrival == start || last.action_after != L"Ride the current")) return false;
        replay.pending = step.pending;
        {
            SnapshotScope scope(replay);
            if (note_trap_start(map,crossing->entry) != same_floor) return false;
            record_map_arrival(crossing->destination,crossing->arrival);
        }
        if (replay.pending.incoming_transition || replay.pending.completed_transitions.empty()) return false;
        crossed |= same_floor;
        map = crossing->destination;
        start = crossing->arrival;
    }
    return false;
}

void verify_current_routes() {
    const Cell ledge{1,6,21};
    const auto state = flags(476,0);
    const auto b2 = goal(476,6,{1,14,10},L"GotoMap",false);
    const auto exit = goal(476,2,{1,21,42},L"GotoMap",false);
    check(replay_current_route(476,ledge,b2,TargetKind::Transition,true),
          "the reported B1 chest ledge can ride out and reach the B2 stairs");
    check(replay_current_route(476,ledge,exit,TargetKind::Transition,true),
          "the B1 chest ledge can also return to the dungeon entrance via the lower banks");

    const auto* floor = baked::submap_by_map_id(476);
    const auto& grid = baked::grids(*floor);
    int found = 0, reachable = 0;
    map_state::Resolver resolver(state,fixture::records);
    for (const auto& current : grid.objects) {
        if (current.type != baked::ObjType::Warp || !(current.d & baked::kAutomaticCurrent)) continue;
        ++found;
        const Cell at{current.layer,current.tx,current.ty};
        const auto name = baked::object_identifier(current);
        const auto target = goal(476,current.entity_id(),at,name,false);
        const auto* arrival = point_in(*floor,current.b,resolver);
        check(arrival && arrival->layer == at.layer && arrival->tx == at.x &&
              arrival->ty > at.y && arrival->ty <= at.y+3,"B1 current landing is on the native Ground bank to the south");
        // Each start is an ordinary floor pose reached by entering or exiting B1,
        // or the exact pose reported beside the chest.
        const bool approached = replay_current_route(476,ledge,target,TargetKind::Infer) ||
            replay_current_route(476,{1,21,41},target,TargetKind::Infer) ||
            replay_current_route(476,{1,14,11},target,TargetKind::Infer);
        if (!approached)
            std::printf("B1 actor %d has no replayed approach from an anchor\n",current.entity_id());
        reachable += approached;
    }
    std::printf("B1 currents: %d baked, %d approached from the three anchor poses\n",found,reachable);
    check(found == 43 && reachable == found,"all B1 currents have a native landing and an actual route from at least one anchor");

    for (const int id : {29,30}) {
        const auto current = std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
            return object.type == baked::ObjType::Event && object.entity_id() == id;
        });
        if (current == grid.objects.end()) {
            check(false,"the native ledge current exists");
            continue;
        }
        const auto target = goal(476,id,{current->layer,current->tx,current->ty},baked::object_identifier(*current),false);
        BrowseRoute browse;
        exdeath_routes::RouteObservations observations;
        observations.browse = &browse;
        const auto step = route(476,ledge,state,target,TargetKind::Infer,false,1,{},{},{},{},4,{},observations);
        check(browse.direct && step.path.success && step.path.description.find(L"Ride the current") != std::wstring::npos,
              "browsing either ledge current reports it directly reachable and directions say to ride it");
    }

    const auto& lower = baked::grids(*baked::submap_by_map_id(478));
    const std::pair<int,Cell> approaches[] = {{37,{1,16,10}},{38,{1,8,8}},{41,{0,20,11}},
                                            {42,{0,16,13}},{43,{0,12,11}},{44,{0,9,10}}};
    for (const auto& [id,approach] : approaches) {
        const auto actor = std::find_if(lower.objects.begin(),lower.objects.end(),[&](const auto& object) {
            return object.type == baked::ObjType::Event && object.entity_id() == id;
        });
        if (actor == lower.objects.end()) {
            check(false,"the native B2 current exists");
            continue;
        }
        const auto target = goal(478,id,{actor->layer,actor->tx,actor->ty},baked::object_identifier(*actor),false);
        // Native field selection reports Ground coordinates before planning
        // resolves the B2 actor's actual layer from its immutable identity.
        auto live_target = target;
        live_target.cell.layer = 1;
        BrowseRoute browse;
        exdeath_routes::RouteObservations observations;
        observations.browse = &browse;
        const auto local = route(478,approach,flags(478,0),live_target,TargetKind::Infer,false,1,{},{},{},{},4,{},observations);
        check(browse.direct && local.path.success && !local.path.next_map_id && !local.path.walk_phases.empty() &&
              local.path.walk_phases.back().cells.back() == target.cell &&
              local.path.walk_phases.back().action_after == L"Ride the current",
              "B2 browsing and directions use the native layer of the selected current");
        if (id == 37) {
            check(replay_current_route(476,{1,14,11},target,TargetKind::Infer),
                  "selecting a B2 current from B1 routes through the native stairs to its actual approach");
        }
        if (id == 38) {
            const auto stopped = route(478,approach,flags(478,0,1),target,TargetKind::Infer);
            check(!stopped.path.success && stopped.path.reason == L"Destination is no longer available",
                  "the B2 switch temporarily removes the exact timed current from routing");
        }
    }
}

void verify_tablet_route() {
    const auto tablet = goal(484,4,{0,12,32},L"sc_e_0150:第四の石板を取る",false);
    const MapGoal drops[] = {goal(483,22,{1,8,22},L"sc_e_0321_1",false),
                             goal(483,23,{1,7,23},L"sc_e_0321_1",false)};
    const auto beside = [](const Cell& at,const Cell& hole) {
        return at.layer == hole.layer && std::abs(at.x-hole.x) + std::abs(at.y-hole.y) == 1;
    };
    for (int mask=0; mask<8; ++mask) for (const Cell start : {Cell{1,13,15},Cell{1,19,13},Cell{1,6,18}}) {
        const auto state = flags(483,mask);
        const auto verify = [&](const MapGoal& target, TargetKind kind) {
            BrowseRoute browse;
            exdeath_routes::RouteObservations observations;
            observations.browse = &browse;
            const auto step = route(483,start,state,target,kind,false,1,{},{},{},{},4,{},observations);
            const auto& path = step.path;
            if (!path.success || path.required_trap || path.walk_phases.empty() || path.walk_phases.back().cells.empty()) {
                std::printf("B5 (%d,%d) mask%d actor%d: %ls / %ls\n",start.x,start.y,mask,target.entity_id,
                            path.reason.c_str(),path.error.c_str());
                return false;
            }
            const auto& end = path.walk_phases.back();
            const auto at = end.cells.back();
            const bool wants_tablet = kind == TargetKind::Interact;
            if (!(mask & 4)) {
                const bool approach = wants_tablet ? beside(at,drops[0].cell) || beside(at,drops[1].cell) : beside(at,target.cell);
                return approach && !path.next_map_id && !step.pending.incoming_transition && !end.arrival_interaction &&
                    end.manual_after && path.warning == L"Raised spikes cover the holes." && browse.reason == path.warning;
            }
            if (end.manual_after || end.action_after != L"Step into the hole." || !path.warning.empty()) return false;
            if (!wants_tablet) return at == target.cell;
            const auto crossing = step.pending.incoming_transition;
            return crossing && path.next_map_id == 484 && crossing->destination == 484 &&
                crossing->arrival == Cell{1,12,36} && crossing->entry == at &&
                (at == drops[0].cell || at == drops[1].cell);
        };
        check(verify(tablet,TargetKind::Interact),"tablet directions warn at the spikes or continue through an opened hole");
        for (auto drop : drops) {
            drop.storyline = true;
            check(verify(drop,TargetKind::Transition),"each hole supports the same native approach when selected as a Storyline contact");
        }
    }
    const auto earlier = route(481,{1,12,23},flags(481,0),tablet,TargetKind::Interact);
    check(earlier.path.success && earlier.path.next_map_id == 483 && earlier.pending.incoming_transition &&
          earlier.pending.incoming_transition->arrival == Cell{1,13,15} && earlier.pending.goal.entity_id == tablet.entity_id,
          "B4 retains the tablet across the native B5 entrance even with spikes raised");
    const auto lower = route(484,{1,12,36},flags(484,4),tablet,TargetKind::Interact);
    const auto interaction = lower.path.walk_phases.empty() ? std::nullopt : lower.path.walk_phases.back().arrival_interaction;
    check(lower.path.success && !lower.path.next_map_id && interaction && interaction->entity_id == tablet.entity_id &&
          interaction->cell == tablet.cell,"the B6 landing leads to the real tablet interaction");
}

int verify() {
    verify_current_routes();
    verify_tablet_route();
    const auto exit = goal(478,7,{1,5,22},L"Event",false);
    const auto ring = goal(478,12,{1,10,8},L"まもりのゆびわ",false);
    for (int timer : {0,1}) for (const Cell start : {Cell{0,24,2},Cell{1,16,2},Cell{1,3,8}}) {
        const auto state = flags(478,0,timer);
        const auto onward = route(478,start,state,exit,TargetKind::Transition);
        if (!onward.path.success || onward.path.required_trap)
            std::printf("Istory exit timer%d from L%d (%d,%d): %ls / %ls\n",timer,start.layer,start.x,start.y,
                        onward.path.reason.c_str(),onward.path.error.c_str());
        check(onward.path.success && !onward.path.required_trap,"both native entrances and the switch approach can reach the normal exit");
        const auto chest = route(478,start,state,ring,TargetKind::Interact);
        if (timer == 0) {
            check(!chest.path.success && chest.path.reason == L"Event required","running water makes the exact chest event gated");
        } else {
            if (!chest.path.success || chest.path.required_trap)
                std::printf("Istory chest from L%d (%d,%d): %ls / %ls\n",start.layer,start.x,start.y,
                            chest.path.reason.c_str(),chest.path.error.c_str());
            check(chest.path.success && !chest.path.required_trap,"stopping the current opens the optional chest approach");
        }
    }
    const auto first = route(478,{1,16,2},flags(478,0),exit,TargetKind::Transition);
    std::printf("Istory first: success%d next%d %ls / %ls / %ls\n",first.path.success,first.path.next_map_id,
                first.path.reason.c_str(),first.path.error.c_str(),first.path.description.c_str());
    check(first.path.description.find(L"Ride the current") != std::wstring::npos,"ordinary directions stop their walking count at the real current");
    check(first.pending.incoming_transition && first.pending.incoming_transition->destination == 478 &&
          first.pending.incoming_transition->arrival == Cell{0,16,13},"ground current 37 uses the native Bottom landing");
    auto unavailable = flags(478,0);
    unavailable.scenario[358].reset();
    const auto unknown_chest = route(478,{1,3,8},unavailable,ring,TargetKind::Interact);
    check(!unknown_chest.path.success && unknown_chest.path.reason == L"Navigation data is loading",
          "unknown timer cannot permit directions through the waterfall");
    const auto* map = baked::submap_by_map_id(478);
    const std::pair<int,Cell> landings[] = {{37,{0,16,13}},{38,{0,9,10}},{41,{0,20,11}},
                                           {42,{0,16,13}},{43,{0,12,11}},{44,{0,9,10}}};
    int checked_arcs = 0;
    for (const auto& [id,cell] : landings) {
        for (const auto& object : baked::grids(*map).objects) {
            if (object.type != baked::ObjType::Warp || object.entity_id() != id) continue;
            ++checked_arcs;
            map_state::Resolver running(flags(478,0),fixture::records);
            const auto* arrival = point_in(*map,object.b,running);
            check((object.d & baked::kAutomaticCurrent) && baked::world_exit(object) && object.a == -1,
                  "exact current arc represents ordinary forced movement on the same floor");
            check(arrival && Cell{arrival->layer,arrival->tx,arrival->ty} == cell,"all six arc landings match the native motion and layer contacts");
            map_state::Resolver stopped(flags(478,0,1),fixture::records);
            auto incomplete = flags(478,0);
            incomplete.scenario[358].reset();
            map_state::Resolver unknown(incomplete,fixture::records);
            check(!running.consumed(*map,object) && stopped.consumed(*map,object) == (id==38) &&
                  unknown.consumed(*map,object) == (id==38),"only the exact timed current is guarded against a stopped or unknown timer");
            check(route(478,cell,flags(478,0),exit,TargetKind::Transition).path.success,"routing can resume from each actual waterfall landing");
        }
    }
    check(checked_arcs == 6,"six exact native actors have one scripted movement arc each");
    const auto control = goal(483,20,{1,4,18},L"sc_e_0320",true);
    const auto drop = goal(483,22,{1,8,22},L"sc_e_0321_1",true);
    for (int mask = 0; mask < 8; ++mask) {
        int control_routes = 0, drop_routes = 0;
        for (const Cell start : {Cell{1,13,15},Cell{1,19,13},Cell{1,6,18}}) {
            const auto state = flags(483,mask);
            control_routes += route(483,start,state,control,TargetKind::Interact).path.success;
            drop_routes += route(483,start,state,drop,TargetKind::Spot).path.success;
        }
        check(control_routes == 3,"ordinary exit switch is reachable from all three native entries in every layout");
        check(drop_routes == ((mask & 4) ? 3 : 0),"only the third switch gates the exit, independently of the other two");
    }
    for (auto chest : {goal(483,5,{1,8,23},L"きょじんのおの",false),
                              goal(483,34,{1,16,8},L"sc_e_0453",false),
                              goal(483,35,{1,4,10},L"sc_e_0457",false)}) {
        chest.object_type = ff5_istory_b5::destination_type(5,483,chest.entity_id,chest.raw_name);
        for (int mask=0; mask<8; ++mask) {
            const auto leg = route(483,{1,20,7},flags(483,mask),chest,TargetKind::Interact);
            const auto& phases = leg.path.walk_phases;
            const auto end = phases.empty() || phases.back().cells.empty() ? Cell{} : phases.back().cells.back();
            std::printf("B5 actor %d mask %d success%d land %d,%d: %ls / %ls\n", chest.entity_id,mask,
                        leg.path.success,end.x,end.y,leg.path.reason.c_str(),leg.path.description.c_str());
            if (chest.entity_id == 5 && !(mask&4)) {
                check(leg.path.success && !leg.path.required_trap && !phases.empty() &&
                      phases.back().manual_after && phases.back().native_interaction_prompt && phases.back().action_after.empty() &&
                      leg.path.reason == L"Spikes block the chest","raised spikes route to the native switch");
            } else {
                const auto action = phases.empty() ? std::nullopt : phases.back().arrival_interaction;
                const bool safe = chest.entity_id == 5 ||
                    (end == Cell{1,chest.cell.x,chest.cell.y+1} && phases.back().arrival_direction == 0);
                check(leg.path.success && !leg.path.required_trap && safe && action &&
                      action->entity_id == chest.entity_id && action->object_type == chest.object_type,
                      "the route faces and interacts with the physical chest from an allowed side");
            }
        }
    }
    map_state::Resolver peek(flags(482,0),fixture::records);
    const auto remote = connected_objects_snapshot(482,peek);
    int chests=0, duplicates=0;
    for (const auto& row : remote) if (row.map_id == 483) {
        chests += row.type == baked::ObjType::TreasureBox;
        duplicates += (row.entity_id==34 || row.entity_id==35 || row.entity_id==43 || row.entity_id==44) &&
            !row.event_type.empty();
    }
    check(chests==3 && duplicates==0,"B4 sees three B5 chests and no copy in Objects");

    auto ether = goal(476,18,{1,7,21},L"エーテル",false);
    ether.object_type = int(baked::ObjType::TreasureBox);
    ether.allow_scripted_crossings = false;
    check(replay_ether(476,{1,21,41},ether),"the B1 entrance reaches the chest through its actual waterfall landing");
    check(replay_ether(483,{1,4,19},ether),"the route from B5 reaches the real B1 chest interaction");
    const auto lamp = goal(484,21,{0,12,7},L"魔法のランプ入手/回復：sc_e_0524",false);
    const auto upper = goal(19,765,{1,54,42},L"sc_e_0153:次元のはざまへ移動",false);
    BrowseRoute entrance;
    exdeath_routes::RouteObservations entrance_observations;
    entrance_observations.browse = &entrance;
    const auto riding = route(19,{1,153,54},flags(19,0),upper,TargetKind::Transition,false,9,{},{},{},{},4,{},entrance_observations);
    std::printf("Boko entrance success%d next%d %ls / %ls\n",riding.path.success,riding.path.next_map_id,
                riding.path.reason.c_str(),riding.path.description.c_str());
    check(riding.path.success && riding.path.next_map_id==484 && riding.pending.incoming_transition &&
          riding.pending.incoming_transition->arrival == Cell{0,12,5},"Boko enters B6 at the upper native landing");
    check(!entrance.via_map_id && entrance.same_floor_detour && entrance.reason.empty(),
          "Boko's selected B6 entrance lists its bearing without its landing as a prerequisite");
    check(!riding.path.description.empty() && !riding.path.walk_phases.empty() &&
          riding.path.walk_phases.back().action_after == L"take the exit",
          "the explicit route gives mounted directions to the entrance");
    const auto lamp_leg = route(484,{0,12,5},flags(484,0),lamp,TargetKind::Interact);
    check(lamp_leg.path.success && !lamp_leg.path.next_map_id,"the upper landing reaches the actual Lamp on foot");
    const auto return_leg = route(483,{1,4,19},flags(483,4),lamp,TargetKind::Interact);
    std::printf("Lamp from B5 success%d next%d %ls / %ls\n",return_leg.path.success,return_leg.path.next_map_id,
                return_leg.path.reason.c_str(),return_leg.path.description.c_str());
    check(!return_leg.path.success && return_leg.path.reason == L"Requires Boko",
          "the lower dungeon reports the Lamp entrance's actual mount prerequisite");
    const auto walking = route(19,{1,55,42},flags(19,0),upper,TargetKind::Transition);
    check(!walking.path.success && walking.path.reason == L"Requires Boko","the upper entrance requires Boko");
    for (const int map : {620,624}) {
        auto submarine = goal(map,63,{1,7,10},L"海底へ",false);
        submarine.object_type = int(baked::ObjType::Entity);
        const auto leg = route(map,{1,9,12},flags(map,0),submarine,TargetKind::Interact);
        const auto action = leg.path.walk_phases.empty() ? std::nullopt : leg.path.walk_phases.back().arrival_interaction;
        check(leg.path.success && action && action->entity_id == 63 && action->cell == submarine.cell &&
              action->object_type == submarine.object_type,"each cave reaches its actual submarine control for Confirm");
    }
    for (const auto& [id,model,raw] : {std::tuple{66,1,L"11:ギードの祠"},
                                      std::tuple{700,9,L"11:ギードの祠(チョコボに乗ったまま入る)"}}) {
        const auto* world = baked::submap_by_map_id(19);
        const auto* cave = baked::world_exit_at(baked::grids(*world),id,raw,112,101,368);
        const auto entry = goal(19,id,{1,112,101},raw,false);
        const auto leg = route(19,{1,112,102},flags(19,0),entry,TargetKind::Transition,false,model);
        check(cave && leg.path.success && !leg.path.walk_phases.empty() &&
              leg.path.walk_phases.back().cells.back()==entry.cell,
              "Ghido's Cave uses a real Map Exit approach on foot and on Boko");
    }
    std::printf("Istory Falls production: %d assertions, %d route legs, %d failures\n",
                exdeath_routes::assertions,exdeath_routes::legs,exdeath_routes::failures);
    return fixture::wrong_owner || exdeath_routes::failures ? 3 : 0;
}
}

int main(int argc, const char* argv[]) {
    using namespace falls_routes;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read = [](const char* path) {
        std::ifstream stream(path,std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(stream),{});
    };
    const auto bytes = read(argc == 2 ? argv[1] : "data/ff5/maps.bin");
    if (!baked::load(bytes.data(),bytes.size()) || !json::parse(read("data/ff5/mapstate.json"),fixture::records)) return 2;
    fixture::game_id = game::Id::FF5;
    g_loaded = g_prepared = true;
    int result = 2;
    std::thread worker([&] { result = verify(); });
    worker.join();
    return result;
}
