namespace sealed_gate_chest_routes {
using namespace ffpr::ff6::sealed_gate;

bool plan(RouteSnapshot& snapshot, PathInfo& path) {
    const auto& selected = snapshot.goal;
    const int receipt = chest_receipt(selected);
    if (!game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact ||
        receipt < 0 || selected.avoid_other_events ||
        snapshot.map_id < 405 || snapshot.map_id > 411) return false;

    const auto opened = snapshot.state.treasure_value(receipt);
    if (opened && *opened) {
        invalidate_active();
        clear_pending();
        path.reason = T(L"Destination is no longer available");
        return true;
    }
    using native_passages::plan_transfer;
    if (snapshot.map_id >= 409 && selected.map_id != snapshot.map_id) {
        switch(snapshot.map_id) {
        case 409: return plan_transfer(snapshot,path,{408,{2,51,12},2});
        case 410: return plan_transfer(snapshot,path,{408,{1,81,27},1});
        case 411: return plan_transfer(snapshot,path,{408,{1,108,22},1});
        }
    }
    if (snapshot.map_id == 408) {
        if(selected.map_id<=bridge_room) {
            if(plan_transfer(snapshot,path,{bridge_room,{1,18,14},23}))return true;
        } else if(selected.map_id==409) {
            if(plan_transfer(snapshot,path,{409,{1,8,16},29}))return true;
        } else if(selected.map_id==410) {
            if(plan_transfer(snapshot,path,{410,{1,8,16},10}))return true;
        } else {
            snapshot.goal.avoid_other_events=true;
            route_to_goal(nullptr,nullptr,selected,snapshot.kind,snapshot.name,path);
            snapshot.goal.avoid_other_events=false;
            if(path.success&&!path.event_on_route&&!path.required_trap&&!path.next_map_id)return true;
        }
        path={};path.reason=T(L"Blocked by a bridge or passage.");
        return true;
    }
    if (snapshot.map_id < bridge_room && selected.map_id >= bridge_room) {
        if (native_passages::plan_transfer(snapshot, path, snapshot.map_id == 405
            ? native_passages::Transfer{406, {1,9,7}, 4}
            : native_passages::Transfer{bridge_room, {1,6,3}, 2})) return true;
        invalidate_active();
        path.reason = T(L"No safe route found");
        return true;
    }
    if(snapshot.map_id!=bridge_room)return false;

    const Cell at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    const int chest = bridge_chest(selected);
    if (selected.map_id<bridge_room) return plan_transfer(snapshot,path,{406,{1,12,21},2});
    if (chest == east_chest && east_bank(at)) return false;

    const auto mode = snapshot.state.local_value(bridge_room, 1);
    const auto phase = snapshot.state.local_value(bridge_room, 2);
    if (chest == west_chest && at == west_contact && mode == 1 && phase == 0) {
        invalidate_active();
        path.reason = T(L"Face south, open the treasure chest, then step east immediately.");
        return true;
    }

    const auto crossing = T(L"Timed bridge crossing. Request directions again.");
    if (west_bank(at) && mode && at != bridge_start) {
        // The control is a step event. The preceding bank is safe in both
        // timer phases, so only offer ordinary Autowalk as far as that control.
        MapGoal start;
        start.map_id = bridge_room;
        start.cell = bridge_start;
        start.entity_id = bridge_trigger;
        start.raw_name = control_identifier(bridge_start, bridge_trigger);
        start.prefer_cardinal = true;
        const native_passages::Action control{bridge_start, bridge_trigger, L"", false};
        if (!start.raw_name.empty() &&
            native_passages::plan_leg(snapshot, path, std::move(start), TargetKind::Infer, &control)) {
            auto& phases = snapshot.active.phases;
            phases.back().action_after = *mode == 1 ? crossing
                : T(L"Step on the bridge control, then request directions again.");
            fill_result(*snapshot.submap, phases, path);
            return true;
        }
    }
    invalidate_active();
    remember_destination(selected, snapshot.kind, snapshot.name);
    snapshot.pending.incoming_transition.reset();
    snapshot.pending.incoming_trap.reset();
    path.reason = crossing;
    return true;
}

bool prepare_lower_passage(RouteSnapshot& snapshot,PathInfo& path) {
    if(path.success||snapshot.map_id!=408||snapshot.kind!=TargetKind::Interact||
        snapshot.goal.avoid_other_events||chest_receipt(snapshot.goal)<0||!game::is(game::Id::FF6))return false;
    const auto& goal=snapshot.goal;
    const auto at=cell_of(*snapshot.submap,snapshot.position,snapshot.layer);
    const auto local=[&](int bit){return snapshot.state.local_value(408,bit);};
    const auto scenario=[&](int bit){return snapshot.state.scenario_value(bit);};
    const auto& objects=baked::grids(*snapshot.submap).objects;
    const auto action=[&](int entity,baked::ObjType type,std::wstring instruction) {
        const auto found=std::find_if(objects.begin(),objects.end(),[&](const auto& row){
            return row.entity_id()==entity&&row.type==type&&snapshot.state.active(*snapshot.submap,row);
        });
        if(found==objects.end())return false;
        const auto object=snapshot.state.effective(*snapshot.submap,*found);
        MapGoal step;
        step.map_id=408;step.entity_id=entity;step.cell={object.layer,object.tx,object.ty};
        step.raw_name=baked::object_identifier(*found);step.object_type=int(type);
        const bool examine=type==baked::ObjType::Entity;
        const native_passages::Action control{step.cell,entity,L"",examine};
        if(!native_passages::plan_leg(snapshot,path,std::move(step),examine?TargetKind::Interact:TargetKind::Infer,&control))
            return false;
        auto& phases=snapshot.active.phases;
        phases.back().action_after=std::move(instruction);
        fill_result(*snapshot.submap,phases,path);
        return true;
    };
    const auto press=[&](int entity) {return action(entity,baked::ObjType::Event,
        T(L"Cross this trigger, then request guidance again."));};
    const auto operate=[&](int entity) {return action(entity,baked::ObjType::Entity,T(L"Operate the switch."));};
    // The door and stairs alter the structure of the room. Try only reachable
    // controls and stop at the native handoff. The chest identity remains held.
    const bool across_islands=at.x>=91 || (goal.map_id==408&&goal.entity_id==17);
    if(across_islands&&at.x>=91&&local(2)==1&&operate(36))return true;
    if(across_islands&&local(1)==0&&operate(38))return true;
    if(across_islands&&local(2)==1&&operate(36))return true;
    if(local(4)==0&&(scenario(218)==0||(goal.map_id==408&&goal.entity_id==13))&&
        action(69,baked::ObjType::Entity,T(L"Press Confirm to cross the unstable bridge.")))return true;
    if(scenario(218)==0&&operate(65))return true;
    if(scenario(218)==1&&scenario(219)==0&&operate(60))return true;
    if(goal.map_id==410&&scenario(224)==0&&press(40))return true;
    if(!across_islands)return false;
    if(local(5)==0&&press(48))return true;
    if(local(3)==1&&local(6)==0&&action(34,baked::ObjType::Entity,
        TF(L"Operate {0}. Choose Flick the switch, then request guidance again.",{T(L"Switch")})))return true;
    if(local(3)==1&&local(6)==1) {
        if(scenario(224)==0&&press(40))return true;
        if(native_passages::plan_transfer(snapshot,path,{410,{1,8,16},10}))return true;
    }
    if(local(6)==0&&local(3)!=1&&press(46))return true;
    return false;
}

void describe_passage(const RouteSnapshot& snapshot, PathInfo& path) {
    // The cave's collision groups are bridge positions, stairs and controls.
    // A gate-free proof removes all of them and cannot identify a story lock.
    if (path.success || !game::is(game::Id::FF6) || snapshot.kind != TargetKind::Interact ||
        snapshot.map_id < 405 || snapshot.map_id > 411 ||
        snapshot.goal.map_id < 405 || snapshot.goal.map_id > 410 ||
        path.reason != T(L"Story gated")) return;
    const auto* room = baked::submap_by_map_id(snapshot.goal.map_id);
    if (!room) return;
    if (baked_by_entity_id(baked::grids(*room), snapshot.goal.entity_id,
        baked::ObjType::TreasureBox, snapshot.goal.cell, snapshot.goal.raw_name))
        path.reason = T(L"Blocked by a bridge or passage.");
}
}
