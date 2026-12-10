// FFIII and FFV use separate terrain and transportation rules on each map.
// The native command preserves the craft's exact tile. The worker proves
// both sides and publishes the first manual transfer with the real goal kept.
// Included after the ordinary planner, before route_to_goal's publication owner.
struct NautilusJourney {
    bool found=false;
    int next_map=0,total=0,entity=-300020;
    Cell crossing,arrival;
    std::vector<Phase> phases;
};

NautilusJourney submersible_world_journey(const MapGoal& goal, SubmersibleMaps pair, bool ff5,
                                         bool airborne_goal=false, bool use_ff5_flight=false) {
    NautilusJourney result;
    if(!g_route_snapshot)return result;
    const int origin_map=g_route_snapshot->map_id;
    const auto current=planning_vehicle();
    const bool flying_to_seabed=ff5&&origin_map==19&&goal.map_id==29&&current.valid&&current.id==19;
    if(!pair.surface||
       (!g_route_snapshot->vehicle_shortcuts&&!flying_to_seabed&&
        !(ff5&&current.valid&&(current.id==pair.sailing||current.id==pair.submerged)))||
       (goal.map_id!=pair.seabed&&goal.map_id!=pair.surface)||
       (origin_map!=pair.seabed&&origin_map!=pair.surface))return result;
    const auto* surface=baked::submap_by_map_id(pair.surface);
    const auto* water=baked::submap_by_map_id(pair.seabed);
    if(!surface||!water||!surface->world||!water->world||surface->width!=256||surface->height!=256||
       water->width!=surface->width||water->height!=surface->height)return result;
    const bool merged_dive = ff5 && origin_map==19 && goal.map_id==pair.seabed &&
        g_route_snapshot->state.scenario_value(146)==1;
    bool flying_to_dive = flying_to_seabed;
    Cell origin=cell_of(*g_route_snapshot->submap,snapshot_position(),1);
    std::vector<Phase> prefix;
    if(origin_map==pair.seabed) {
        if(!current.valid||current.id!=pair.submerged)return result;
    } else if(!flying_to_dive&&(!current.valid||current.id!=pair.sailing)) {
        // A real captured upgraded Nautilus must be reachable first, possibly
        // through another captured craft. Never infer its unlock or position.
        const auto candidates=journey_vehicles();
        const auto ship=std::find_if(candidates.begin(),candidates.end(),[&](const auto& v) {
            return v.transportation_id==pair.sailing || (merged_dive && v.transportation_id==19);
        });
        if(ship==candidates.end())return result;
        const auto at=cell_of(*surface,ship->pos,1);
        auto request=walk_request(*surface,origin);world_mode(request);
        const auto live=live_blockers(*surface,baked::grids(*surface),{});
        request.blocked=live.hard();request.directional=live.directional;live.apply_transport(request);
        request.live_hazards=request.live_traps=true;request.hazards=live.triggers;request.traps=live.traps;
        request.goals_open=false;request.terminal_goal=true;
        if (ff5) {
            const auto& grid=baked::grids(*surface);
            const auto* model=baked::transport(ship->transportation_id);
            if(!model)return result;
            auto foot=request;
            foot.vehicle_group=foot.vehicle_type=foot.landing_group=foot.transportation_id=0;
            const auto approach=vehicle_board_approach(foot,grid,*model,at);
            if(request.vehicle_group>0) {
                if(!merged_dive || current.id!=kFf5BlackChocobo)return result;
                // Dismount at a legal forest cell with a walking approach
                // to the observed airship. The bird itself cannot dive.
                if(approach.found && !approach.cells.empty() && origin!=at &&
                   baked::group_lands(request.landing_group,baked_route::terrain_at(request,grid,origin.x,origin.y)) &&
                   baked_route::safe_landing(foot,grid,origin)) {
                    Phase dismount;
                    dismount.cells=approach.cells;
                    dismount.transportation_id=current.id;
                    dismount.action_cell=origin;
                    dismount.vehicle_before=route_progress::VehicleAction::ConfirmLand;
                    dismount.action_before=T(L"dismount");
                    prefix.push_back(std::move(dismount));
                } else {
                    std::vector<Cell> contacts;
                    constexpr int sides[][2]={{0,-1},{1,0},{0,1},{-1,0}};
                    for(const auto& side:sides) {
                        const Cell candidate{at.layer,(at.x+side[0]+grid.width)%grid.width,
                                             (at.y+side[1]+grid.height)%grid.height};
                        if(boarding_approach::allowed(foot,*model,candidate,at) &&
                           !baked_route::terminal_transition(foot,grid,candidate))contacts.push_back(candidate);
                    }
                    if(contacts.empty()||!boarding_route(*surface,grid,request,contacts,prefix)||prefix.empty())return result;
                }
            } else {
                if(!approach.found||approach.cells.empty())return result;
                Phase walk;walk.cells=approach.cells;walk.movement_transportation_id=0;
                prefix.push_back(std::move(walk));
            }
            if(prefix.back().cells.empty())return result;
            const auto stance=prefix.back().cells.back();
            flying_to_dive=model->id==19;
            if(stance==at) {
                if(!flying_to_dive||!boarding_approach::center_allowed(foot,grid,at))return result;
            } else if(!boarding_approach::allowed(foot,*model,stance,at))return result;
            Phase board;
            board.cells=flying_to_dive?std::vector{at}:std::vector{stance,at};
            board.transportation_id=board.movement_transportation_id=model->id;
            board.vehicle_before=flying_to_dive?route_progress::VehicleAction::ConfirmBoard:
                route_progress::VehicleAction::WalkOn;
            describe_boarding(board,grid,stance,at,planning_vehicle_name(model->id,model->type,baked::str(model->message)));
            prefix.push_back(std::move(board));
        } else {
            const air_transitions::Rule upgraded{4,0,0,L"",1u<<9};
            if(!vehicle_journey_route(*surface,baked::grids(*surface),request,{at},prefix,&upgraded))return result;
        }
        origin=at;
    }
    const bool flying = flying_to_dive || use_ff5_flight;
    if(!baked::in_bounds(baked::grids(*surface),origin.x,origin.y))return result;
    std::array<baked_route::Request,2> modes;
    const baked::Submap* maps[2]={surface,water};
    for(int mode=0;mode<2;++mode) {
        auto& request=modes[mode];request=walk_request(*maps[mode],origin);
        if(ff5)apply_ff5_world_terrain(request,&g_route_snapshot->state);
        const auto* row=baked::transport(mode==0?(flying?19:pair.sailing):pair.submerged);if(!row)return result;
        request.vehicle_group=row->group;request.vehicle_type=row->type;request.landing_group=row->landing_group;
        request.transportation_id=row->id;request.goals_open=false;
        if(maps[mode]==g_route_snapshot->submap&&!g_route_snapshot->projected_origin) {
            const auto live=live_blockers(*maps[mode],baked::grids(*maps[mode]),{});
            request.blocked=live.hard();request.directional=live.directional;live.apply_transport(request);
            request.live_hazards=request.live_traps=true;request.hazards=live.triggers;request.traps=live.traps;
        } else map_state::add_obstacles(g_route_snapshot->state,*maps[mode],request,true,false,false);
    }
    const int target_mode=goal.map_id==pair.surface?0:1,initial_mode=origin_map==pair.surface?0:1;
    auto target_cells=goal.cells;
    if(target_cells.empty())target_cells={goal.cell};
    if(target_cells.empty())return result;
    // Surface town doors need a legal ordinary landing and walking approach.
    // Underwater script entrances explicitly permit submarine entry instead.
    auto foot=modes[0];foot.vehicle_group=foot.vehicle_type=foot.landing_group=foot.transportation_id=0;
    foot.auto_groups=planning_auto_groups();foot.goals=target_cells;foot.goals_open=true;
    baked_route::Reach final_walk;
    std::vector<int> ff5_walk;
    if(target_mode==0&&!airborne_goal&&ff5) {
        // Only reverse legal walking edges. The final walk can start beside
        // the boat on shore, and its destination can itself be a terminal exit.
        const auto& grid=baked::grids(*surface);
        foot.allow_trap_goal=std::all_of(target_cells.begin(),target_cells.end(),[&](const Cell& at){
            return std::any_of(grid.objects.begin(),grid.objects.end(),[&](const auto& object){
                return (object.type==baked::ObjType::GotoMap||baked::world_exit(object))&&
                    object.contains(at.x,at.y)&&planning_object_active(*surface,object);
            });
        });
        ff5_walk.assign(grid.width*grid.height,-1);
        std::vector<Cell> queue;
        for(const auto& at:target_cells)if(baked::in_bounds(grid,at.x,at.y)) {
            auto& distance=ff5_walk[at.y*grid.width+at.x];
            if(distance<0){distance=0;queue.push_back(at);}
        }
        for(size_t head=0;head<queue.size();++head) {
            if(planning_cancelled())return {};
            const auto at=queue[head];
            std::array<Cell,8> before;
            const auto count=baked_route::world_predecessors(foot,at,before);
            for(size_t i=0;i<count;++i) {
                const auto cell=before[i];
                auto& distance=ff5_walk[cell.y*grid.width+cell.x];
                if(distance>=0)continue;
                distance=ff5_walk[at.y*grid.width+at.x]+1;queue.push_back(cell);
            }
        }
    } else if(target_mode==0&&!airborne_goal) {
        // Reverse seeds must be able to leave their native town terminal.
        // Match boarding_route: these seeds are not forward request goals.
        auto reverse=foot;reverse.goals.clear();
        final_walk=baked_route::flood(reverse,target_cells);
    }
    if(target_mode==1) {
        modes[1].goals=target_cells;
        const auto& grid=baked::grids(*water);
        if(!ff5||std::all_of(target_cells.begin(),target_cells.end(),[&](const Cell& at){
            return std::any_of(grid.objects.begin(),grid.objects.end(),[&](const auto& object){
                return baked::submarine_entry(object)&&object.contains(at.x,at.y)&&planning_object_active(*water,object);
            });
        }))modes[1].goals_open=modes[1].allow_trap_goal=true;
    }
    if(target_mode==0&&airborne_goal) {modes[0].goals=target_cells;modes[0].terminal_goal=true;modes[0].allow_trap_goal=true;}
    constexpr int area=256*256;
    const int stages=initial_mode==target_mode?3:2;
    // At most two manual map changes: fly/dive/enter, or dive/tunnel/surface.
    // A user can still select a dungeon directly underwater for its slower
    // ordinary route. Prefer fewer underwater tiles, then fewer actions and
    // physical steps, without pretending these are measured animation times.
    struct Cost {int water=INT_MAX,actions=INT_MAX,steps=INT_MAX,walk=INT_MAX;};
    const auto less=[&](const Cost& a,const Cost& b) {
        if(ff5) {
            if(a.walk!=b.walk)return a.walk<b.walk;
            if(a.steps!=b.steps)return a.steps<b.steps;
            return a.actions<b.actions;
        }
        return a.water<b.water||(a.water==b.water&&(a.actions<b.actions||
            (a.actions==b.actions&&a.steps<b.steps)));
    };
    const auto mode_of=[&](int stage){return (initial_mode+stage)%2;};
    std::array<std::unordered_set<int>,2> completed;
    if(g_pending&&g_pending->valid&&g_pending->goal.map_id==g_route_snapshot->goal.map_id&&
       g_pending->goal.cell==g_route_snapshot->goal.cell&&g_pending->goal.entity_id==g_route_snapshot->goal.entity_id&&
       g_pending->goal.raw_name==g_route_snapshot->goal.raw_name)
        for(const auto& used:g_pending->completed_transitions) {
            if(used.entity_id!=-300020||used.x<0||used.x>=256||used.y<0||used.y>=256)continue;
            if(used.map_id==pair.surface&&used.destination==pair.seabed)completed[0].insert(used.y*256+used.x);
            if(used.map_id==pair.seabed&&used.destination==pair.surface)completed[1].insert(used.y*256+used.x);
        }
    const auto cell_of_index=[](int index){return Cell{1,index%256,(index%area)/256};};
    const auto blocked=[](const baked_route::Request& request,const Cell& at) {
        const auto& grid=baked::grids(*request.submap);
        return baked_route::transport_rule_at(request,grid,at,baked_route::TransportRules::Gate)||
            baked_route::transport_rule_at(request,grid,at,baked_route::TransportRules::Solid)||
            std::any_of(request.blocked.begin(),request.blocked.end(),[&](const Cell& c) {
            return c.x==at.x&&c.y==at.y&&(c.layer<0||c.layer==at.layer);
        });
    };
    // Collapse the first mode into one ordinary flood. Reverse search then
    // starts at the real destination, rather than exhaust every zero-water
    // flight state before considering a short underwater tunnel.
    // Keep the same world layer and goal predicates as the staged graph.
    // This is its unweighted first-mode component, not a separately normalized
    // generic flood or another native pathfinder.
    std::vector<int> initial(area,-1),frontier;
    frontier.reserve(area);const int source=origin.y*256+origin.x;
    initial[source]=0;frontier.push_back(source);
    for(size_t cursor=0;cursor<frontier.size();++cursor) {
        if(planning_cancelled())return {};
        const int index=frontier[cursor];std::array<Cell,8> next;
        const auto count=baked_route::successors(modes[initial_mode],cell_of_index(index),next);
        for(size_t i=0;i<count;++i) {
            const int target=next[i].y*256+next[i].x;
            if(initial[target]>=0)continue;
            initial[target]=initial[index]+1;frontier.push_back(target);
        }
    }
    const auto initial_distance=[&](const Cell& at){return initial[at.y*256+at.x];};
    if(planning_cancelled())return {};
    std::array<std::vector<uint8_t>,2> pairs;
    for(auto& values:pairs)values.assign(area,255);
    const auto crossing=[&](int from,const Cell& at) {
        auto& cached=pairs[from][at.y*256+at.x];
        if(cached!=255)return cached!=0;
        cached=!completed[from].contains(at.y*256+at.x)&&
            baked_route::terrain_at(modes[0],baked::grids(*surface),at.x,at.y)==16&&
            baked::group_lands(modes[1].landing_group,baked::attribute(baked::grids(*water),at.x,at.y))&&
            (!flying||baked_route::transport_layer_open(modes[0],baked::grids(*surface),
                baked::transport(pair.sailing)->group,at.x,at.y))&&
            baked_route::open(modes[1-from],baked::grids(*maps[1-from]),at)&&
            !blocked(modes[0],at)&&!blocked(modes[1],at)&&
            !baked_route::terminal_transition(modes[0],baked::grids(*surface),at)&&
            !baked_route::terminal_transition(modes[1],baked::grids(*water),at);
        return cached!=0;
    };
    int first_water=INT_MAX;
    for(int y=0;y<256;++y) {
        if(planning_cancelled())return {};
        for(int x=0;x<256;++x) {
            const Cell at{1,x,y};const int distance=initial_distance(at);
            if(distance<0||!crossing(initial_mode,at))continue;
            first_water=std::min(first_water,initial_mode==1?distance:0);
            if(first_water==0)break;
        }
        if(first_water==0)break;
    }
    if(first_water==INT_MAX)return result;
    struct Item {Cost estimate,cost;int index;};
    const auto later=[&](const Item& a,const Item& b){return less(b.estimate,a.estimate);};
    std::priority_queue<Item,std::vector<Item>,decltype(later)> queue(later);
    std::vector<Cost> nodes(area*stages);
    const auto add=[&](int index,Cost cost) {
        if(!less(cost,nodes[index]))return;
        nodes[index]=cost;
        const int stage=index/area;const auto at=cell_of_index(index);
        auto estimate=cost;estimate.actions+=stage;
        if(initial_mode==1)estimate.water+=first_water;
        else if(initial_distance(at)<0||(stage==1&&!crossing(0,at)))++estimate.water;
        const int dx=std::abs(at.x-origin.x),dy=std::abs(at.y-origin.y);
        estimate.steps+=std::min(dx,256-dx)+std::min(dy,256-dy);
        queue.push({estimate,cost,index});
    };
    const int last=stages-1;
    if(target_mode==1||airborne_goal) {
        for(const auto& at:target_cells)if(baked::in_bounds(baked::grids(*maps[target_mode]),at.x,at.y))
            add(last*area+at.y*256+at.x,{0,0,0,0});
    } else for(int y=0;y<256;++y) {
        if(planning_cancelled())return {};
        for(int x=0;x<256;++x) {
            const Cell at{1,x,y};const int walk=ff5?ff5_walk[y*256+x]:final_walk.distance(at);
            if(walk<0)continue;
            const auto& grid=baked::grids(*surface);
            if(ff5&&!flying) {
                if(!baked::group_lands(modes[0].landing_group,baked_route::terrain_at(foot,grid,x,y))||
                   !baked_route::open(foot,grid,at)||blocked(foot,at)||baked_route::terminal_transition(foot,grid,at))continue;
                std::array<Cell,8> predecessors;
                const auto count=baked_route::world_predecessors(foot,at,predecessors);
                for(size_t i=0;i<count;++i) {
                    const auto berth=predecessors[i];
                    if(baked_route::open(modes[0],grid,berth)&&!blocked(modes[0],berth)&&
                       !baked_route::terminal_transition(modes[0],grid,berth))
                        add(last*area+berth.y*256+berth.x,{0,0,walk+1,walk+1});
                }
                continue;
            }
            if(baked::attribute(grid,x,y)!=16&&
               baked::group_lands(modes[0].landing_group,baked::attribute(grid,x,y))&&
               baked_route::open(foot,grid,at)&&!blocked(foot,at)&&!baked_route::terminal_transition(foot,grid,at))
                add(last*area+y*256+x,{0,0,walk,walk});
        }
    }
    bool found=false;Cell entry;Cost best;
    while(!queue.empty()) {
        if(planning_cancelled())return {};
        const auto item=queue.top();queue.pop();
        if(less(nodes[item.index],item.cost))continue;
        if(found&&!less(item.estimate,best))break;
        const int stage=item.index/area,mode=mode_of(stage);
        const Cell at=cell_of_index(item.index);
        if(stage==1&&crossing(initial_mode,at)) {
            const int distance=initial_distance(at);
            if(distance>=0) {
                auto cost=item.cost;++cost.actions;cost.steps+=distance;
                if(initial_mode==1)cost.water+=distance;
                if(less(cost,best)){best=cost;entry=at;found=true;}
            }
        }
        std::array<Cell,8> next;
        const auto count=baked_route::world_predecessors(modes[mode],at,next);
        for(size_t i=0;i<count;++i) {
            auto cost=item.cost;++cost.steps;if(mode==1)++cost.water;
            add(stage*area+next[i].y*256+next[i].x,cost);
        }
        if(stage>1&&crossing(mode_of(stage-1),at)) {
            auto cost=item.cost;++cost.actions;
            add((stage-1)*area+at.y*256+at.x,cost);
        }
    }
    if(!found||planning_cancelled())return result;
    if(use_ff5_flight&&initial_mode==0&&!flying_to_dive) {
        auto sailing=modes[0];const auto* model=baked::transport(pair.sailing);
        sailing.transportation_id=model->id;sailing.vehicle_group=model->group;
        sailing.vehicle_type=model->type;sailing.landing_group=model->landing_group;
        if(!ff5_sailing_takeoff(sailing))return result;
        if(prefix.empty()) {
            Phase before;before.cells={origin};before.transportation_id=before.movement_transportation_id=pair.sailing;
            prefix.push_back(std::move(before));
        }
        prefix.back().action_after=T(L"take off");prefix.back().manual_after=true;
        result.found=true;result.total=phase_steps(prefix)+best.steps;result.phases=std::move(prefix);
        return result;
    }
    std::vector<Cell> path{entry};
    while(!(path.back()==origin)) {
        if(planning_cancelled())return {};
        const auto at=path.back();const int distance=initial_distance(at);
        std::array<Cell,8> before;
        const auto count=baked_route::world_predecessors(modes[initial_mode],at,before);
        bool advanced=false;
        for(size_t i=0;i<count;++i)if(initial_distance(before[i])==distance-1) {
            path.push_back(before[i]);advanced=true;break;
        }
        if(!advanced||path.size()>area)return {};
    }
    std::reverse(path.begin(),path.end());
    Phase phase;phase.transportation_id=phase.movement_transportation_id=modes[initial_mode].transportation_id;
    phase.cells=std::move(path);
    if(phase.cells.empty())return result;
    if(flying_to_dive)phase.action_after=T(L"land")+L", ";
    phase.action_after+=T(initial_mode==0?L"dive here":L"surface here");phase.manual_after=true;
    result.found=true;result.next_map=initial_mode==0?pair.seabed:pair.surface;result.crossing=phase.cells.back();
    result.arrival=result.crossing;
    result.total=phase_steps(prefix)+best.steps;result.phases=std::move(prefix);result.phases.push_back(std::move(phase));
    return result;
}

NautilusJourney nautilus_world_journey(const MapGoal& goal,bool airborne_goal=false) {
    if(!game::is(game::Id::FF3))return {};
    return submersible_world_journey(goal,{4,3,9,14},false,airborne_goal);
}

NautilusJourney ff5_submersible_world_journey(const MapGoal& goal,SubmersibleMaps pair) {
    auto journey=submersible_world_journey(goal,pair,true);
    if(!journey.found&&pair.surface==19&&g_route_snapshot&&
       g_route_snapshot->state.scenario_value(125)==1&&g_route_snapshot->state.scenario_value(146)==1)
        return submersible_world_journey(goal,pair,true,false,true);
    return journey;
}
