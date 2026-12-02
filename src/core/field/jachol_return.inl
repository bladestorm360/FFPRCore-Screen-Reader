namespace jachol_return {

// Native return points and switches on the B2 climb, B1 stairs and world exit.
constexpr Cell east_landing{1,84,176}, east_door{1,84,175};
constexpr Cell west_landing{1,76,178}, west_door{1,76,177};
constexpr Cell b2_arrival{1,27,7}, b2_stairs{1,40,55}, b1_arrival{1,29,15};
constexpr Cell b1_exit{1,12,9}, open_switch{1,17,17}, close_switch{1,13,9};

const baked::Object* door_at(const baked::Grids& grid, Cell at, int actor, int map, int point)
{
    const auto door=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
        return object.type==baked::ObjType::GotoMap&&object.entity_id()==actor&&
            object.a==map&&object.b==point&&object.tx==at.x&&object.ty==at.y&&object.tw==1&&object.th==1;
    });
    return door==grid.objects.end()?nullptr:&*door;
}

baked_route::Request movement(const baked::Submap& area, Cell start)
{
    auto request=walk_request(area,start);
    const auto blockers=live_blockers(area,baked::grids(area),{});
    request.blocked=blockers.hard();
    request.directional=blockers.directional;
    blockers.apply_transport(request);
    request.live_hazards=true;
    request.hazards=blockers.triggers;
    request.live_traps=true;
    request.traps=blockers.traps;
    return request;
}

bool library_return(const RouteSnapshot& snapshot)
{
    const auto& goal = snapshot.goal;
    return goal.storyline && goal.map_id == 1 && goal.entity_id == 32 &&
        goal.cell == Cell{1,79,119} && snapshot.kind == TargetKind::Infer &&
        snapshot.state.scenario_value(58) == 0;
}

bool target_from_west(const RouteSnapshot& snapshot)
{
    const auto& goal=snapshot.goal;
    if(goal.map_id!=1) return false;
    if(goal.storyline) return library_return(snapshot);
    if(goal.transportation_id==5) return true;
    return snapshot.kind==TargetKind::Transition&&goal.transportation_id==0&&
        ((goal.entity_id==89&&goal.cell.x==west_door.x&&goal.cell.y==west_door.y)||
         (goal.entity_id==85&&goal.cell.x==58&&goal.cell.y==196));
}

bool can_continue_from_west(RouteSnapshot& snapshot)
{
    auto request=movement(*snapshot.submap,west_landing);
    if(snapshot.goal.transportation_id==5) {
        const auto vehicle=std::find_if(snapshot.vehicles.begin(),snapshot.vehicles.end(),[](const auto& candidate) {
            return candidate.transportation_id==5;
        });
        if(vehicle==snapshot.vehicles.end()) return false;
        const Cell target=cell_of(*snapshot.submap,vehicle->pos,1);
        request.goals={{1,target.x,target.y-1},{1,target.x+1,target.y},
                       {1,target.x,target.y+1},{1,target.x-1,target.y}};
        return baked_route::find(request).found;
    }
    request.goals={{1,snapshot.goal.cell.x,snapshot.goal.cell.y}};
    request.goals_open=true;
    if (baked_route::find(request).found) return true;
    if (!library_return(snapshot)) return false;
    // Reuse the native vehicle phases to prove there is a usable onward
    // route from the west arrival before sending the party through the cave.
    request.terminal_goal = true;
    request.allow_trap_goal = true;
    std::vector<Phase> onward;
    return vehicle_journey_route(*snapshot.submap, baked::grids(*snapshot.submap),
                                 request, request.goals, onward);
}

bool publish(RouteSnapshot& snapshot, PathInfo& path, Phase phase, int next_map=0,
             int actor=-1, Cell contact={}, Cell arrival={})
{
    if(planning_cancelled()||phase.cells.empty()) return false;
    if(next_map) phase.action_after=TF(L"take the exit to {0}",{L"\uE000"+std::to_wstring(next_map)+L"\uE001"});
    const auto end=phase.cells.back();
    std::vector<Phase> phases{std::move(phase)};
    set_active(snapshot.map_id,snapshot.goal.cell,snapshot.goal.map_id,phases,next_map);
    snapshot.active.key_approach=true; // new wall/arrival state requires a fresh route
    path={};
    fill_result(*snapshot.submap,phases,path);
    path.next_map_id=next_map;
    remember_destination(snapshot.goal,snapshot.kind,snapshot.name);
    snapshot.pending.incoming_trap.reset();
    snapshot.pending.incoming_transition.reset();
    if(next_map) snapshot.pending.incoming_transition=TrapVisit{
        snapshot.map_id,actor,next_map,contact.x,contact.y,end,arrival};
    return true;
}

bool prepare(RouteSnapshot& snapshot, PathInfo& path)
{
    if(path.success||!game::is(game::Id::FF5)||(snapshot.map_id!=1&&snapshot.map_id!=284&&snapshot.map_id!=285)||
       !snapshot.vehicle.valid||snapshot.vehicle.id!=1||planning_cancelled()) return false;
    const auto& area=*snapshot.submap;
    const auto& grid=baked::grids(area);
    const Cell start=cell_of(area,snapshot.position,snapshot.layer);
    const auto merged=snapshot.state.scenario_value(125);
    const bool west_goal=target_from_west(snapshot)&&merged==0;

    if(snapshot.map_id==1) {
        const auto* door=door_at(grid,east_door,118,285,1);
        if(!west_goal||start!=east_landing||snapshot.state.scenario_value(407)!=0||
           !door||!snapshot.state.active(area,*door)||!can_continue_from_west(snapshot))
            return false;
        auto request=movement(area,start);
        request.goals={east_door};request.goals_open=true;
        Phase phase;phase.cells=baked_route::find(request).cells;
        return publish(snapshot,path,std::move(phase),285,118,east_door,b2_arrival);
    }

    const auto& goal=snapshot.goal;
    const bool cave_exit=goal.map_id==284&&goal.entity_id==4&&goal.cell==b1_exit;
    if(!cave_exit&&!west_goal) return false;
    auto request=movement(area,start);
    if(snapshot.map_id==285) {
        const auto* door=door_at(grid,b2_stairs,2,284,2);
        if(!door||!snapshot.state.active(area,*door)) return false;
        request.goals={b2_stairs};request.goals_open=true;
        Phase phase;phase.cells=baked_route::find(request).cells;
        return publish(snapshot,path,std::move(phase),284,2,b2_stairs,b1_arrival);
    }

    const auto* source=baked_by_entity_id(grid,4,baked::ObjType::Event,b1_exit);
    if(!source||!snapshot.state.active(area,*source)) return false;
    const auto exit_name=baked::object_identifier(*source);
    if(!baked::branching_world_exit_at(grid,4,exit_name,b1_exit.x,b1_exit.y)) return false;
    auto exit_request=request;
    exit_request.goals={b1_exit};exit_request.goals_open=true;exit_request.allow_trap_goal=true;
    Phase exit_phase;exit_phase.cells=baked_route::find(exit_request).cells;
    if(!exit_phase.cells.empty()) {
        if(cave_exit) return publish(snapshot,path,std::move(exit_phase));
        const auto* arc=baked::world_exit_at(grid,4,exit_name,b1_exit.x,b1_exit.y,1);
        if(!arc||arc->b!=26||!snapshot.state.active(area,*arc)||snapshot.state.consumed(area,*arc)) return false;
        return publish(snapshot,path,std::move(exit_phase),1,4,b1_exit,west_landing);
    }

    const auto opened=snapshot.state.scenario_value(407);
    if(!opened) return false;
    // From the B2 side the lower switch opens the crossover. The switch by
    // the entrance closes it again and clears the actual world-exit collider.
    const int actor=*opened?23:26;
    const Cell control=*opened?close_switch:open_switch;
    const auto* object=baked_by_entity_id(grid,actor,baked::ObjType::Entity,control);
    if(!object||!snapshot.state.active(area,*object)||baked::str(object->group)!=L"entity_default") return false;
    const auto name=baked::object_identifier(*object);
    const bool observed=std::any_of(snapshot.obstacles.begin(),snapshot.obstacles.end(),[&](const auto& item) {
        return item.id==actor&&item.type==int(baked::ObjType::Entity)&&item.cell==control&&
            item.raw_name==name&&item.enabled&&item.applies;
    });
    if(!observed) return false;
    request.goals={{control.layer,control.x,control.y+1}};
    Phase phase;phase.cells=baked_route::find(request).cells;
    phase.action_after=TF(L"Face {0}. Operate the switch.",{T(L"North")});
    phase.manual_after=true;
    phase.arrival_direction=0;
    return publish(snapshot,path,std::move(phase));
}

} // namespace jachol_return
