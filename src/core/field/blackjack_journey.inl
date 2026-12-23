// Exact native BJoutboard fly branch. The ordinary cross-floor graph must
// never use World PointIn1 (Narshe) for OnTheVehicle4. Prove the continuation
// from an owned saved pose, then publish only the reachable manual control.
// From a cabin, publish the next native door toward the helm. Prove the
// airborne route once the actual flight deck and saved aircraft pose are ready.
bool try_blackjack_journey(const MapGoal& goal,TargetKind kind,const std::wstring& name,PathInfo& out,bool from_cabin) {
    if(!game::is(game::Id::FF6)||!g_route_snapshot||!g_route_snapshot->vehicle_shortcuts||
       (goal.map_id>=119&&goal.map_id<=124)||goal.avoid_other_events)return false;
    auto& snapshot=*g_route_snapshot;
    const bool on_deck=snapshot.map_id==119;
    if(!on_deck&&(!from_cabin||snapshot.map_id<120||snapshot.map_id>124))return false;
    const auto* there=baked::submap_by_map_id(goal.map_id);
    const auto* deck=baked::submap_by_map_id(119);
    if(!deck||!there||(!there->world&&!goal.allow_world_transit))return false;
    out={};out.error=T(L"No path found");
    if(planning_cancelled())return true;
    const baked::Object* flight=nullptr;
    for(const auto& object:baked::grids(*deck).objects)
        if(object.type==baked::ObjType::Warp&&(object.d&baked::kBlackjackSavedFlight)&&
           snapshot.state.active(*deck,object)&&!snapshot.state.consumed(*deck,object))flight=&object;
    if(!flight) {
        // After the Sealed Gate, the grounded Blackjack's cabin stairs
        // lead to a native cargo exit. They have no active flight control.
        if (!on_deck || (snapshot.state.scenario_value(226) == 1 && snapshot.state.scenario_value(282) == 0)) {
            out = {};
            return false;
        }
        return true;
    }
    MapGoal control;control.map_id=119;control.entity_id=flight->entity_id();
    control.cell={flight->layer,flight->tx,flight->ty};control.raw_name=baked::object_identifier(*flight);
    if (!on_deck) {
        // Use the existing indoor route and preserve used door stamps under
        // the temporary control goal. Restore the real objective alongside
        // the returned door receipt so arrival continues in Storyline.
        remember_destination(goal, kind, name);
        g_pending->goal = control;
        g_pending->kind = TargetKind::Interact;
        const auto original = std::exchange(snapshot.goal, control);
        route_to_goal(nullptr, nullptr, control, TargetKind::Interact, name, out);
        snapshot.goal = original;
        if (g_pending->valid) {
            g_pending->goal = goal;
            g_pending->kind = kind;
        }
        if (out.success && snapshot.active.valid) {
            snapshot.active.target = goal.cell;
            snapshot.active.goal_map_id = goal.map_id;
            snapshot.active.allow_world_transit = goal.allow_world_transit;
        }
        return true;
    }
    const auto owned=snapshot.state.treasure_value(903),continent=snapshot.state.scenario_value(284);
    if(!owned)return true;
    const bool guest=*owned==0;
    Cell arrival{1,22,93};
    if(!guest) {
        if(!continent)return true;
        const auto saved=std::find_if(snapshot.saved_vehicles.begin(),snapshot.saved_vehicles.end(),
            [](const auto& value){return value.id==4&&value.map==1;});
        if(saved==snapshot.saved_vehicles.end())return true;
        arrival={1,static_cast<int>(saved->cell.x),static_cast<int>(saved->cell.y)};
        if(!baked::in_bounds(baked::grids(*baked::submap_by_map_id(1)),arrival.x,arrival.y))return true;
    }
    PathInfo after;
    {
        FutureWorldScope future(1,arrival,4);
        SnapshotScope scope(future.snapshot);
        if(!route_to_goal(nullptr,nullptr,goal,kind,name,after)||!after.success) {
            out.reason=after.reason;return true;
        }
    }
    if(planning_cancelled())return true;
    const auto original=snapshot.goal;snapshot.goal=control;
    const bool planned=route_to_goal(nullptr,nullptr,control,TargetKind::Interact,name,out);
    snapshot.goal=original;
    if(!planned||!out.success||snapshot.active.phases.empty())return true;
    auto phases=snapshot.active.phases;
    auto& last=phases.back();last.manual_after=true;
    // The normal choice reader speaks the helm's options after interaction.
    last.action_after=T(L"Interact to fly the airship.");
    set_active(119,goal.cell,goal.map_id,phases,1);fill_result(*snapshot.submap,phases,out);out.next_map_id=1;
    remember_destination(goal,kind,name);
    if(g_pending) {
        g_pending->incoming_trap.reset();
        g_pending->incoming_transition=TrapVisit{119,flight->entity_id(),1,flight->tx,flight->ty,
            last.cells.back(),arrival};
    }
    return true;
}
