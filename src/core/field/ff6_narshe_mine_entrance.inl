// The rock and collision actor share a tile. Route to the rock from the
// street while the passage actually needs opening and keep the cave target.
bool prepare_narshe_mine_entrance(RouteSnapshot& snapshot, PathInfo& path)
{
    constexpr Cell rock_cell{1,15,56};
    constexpr int rock_id = 132;
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF6) || snapshot.map_id != 3 || goal.map_id < 320 || goal.map_id > 322 ||
        snapshot.state.scenario_value(66) != 1 || snapshot.state.scenario_value(297) != 0 ||
        goal.avoid_other_events || !remote_foot_context(*snapshot.submap)) return false;

    const auto present = [&](const auto& actor, int id, int type) {
        return actor.id == id && actor.type == type && actor.cell == rock_cell && actor.enabled && actor.applies;
    };
    const bool closed = std::any_of(snapshot.obstacles.begin(), snapshot.obstacles.end(), [&](const auto& actor) {
        return present(actor,354,int(baked::ObjType::CollisionEntity));
    });
    const auto rock = std::find_if(snapshot.obstacles.begin(), snapshot.obstacles.end(), [&](const auto& actor) {
        return present(actor,rock_id,kObjEntity) && actor.raw_name == L"sc_e_0089:隠し通路入口";
    });
    if (!closed || rock == snapshot.obstacles.end()) return false;

    auto approach = snapshot;
    approach.active = {};
    approach.previous_active.reset();
    approach.pending = {};
    approach.goal = {3,rock_cell,true,{},0,rock_id,rock->raw_name};
    approach.goal.object_type = kObjEntity;
    approach.kind = TargetKind::Interact;
    {
        SnapshotScope scope(approach);
        route_to_goal(nullptr,nullptr,approach.goal,approach.kind,{},path);
    }
    if (!path.success || path.next_map_id || path.walk_phases.empty() || path.required_trap ||
        path.walk_phases.back().arrival_direction < 0 || path.npc_approach) {
        path = {};
        return false;
    }

    auto& end = path.walk_phases.back();
    end.manual_after = true;
    end.native_interaction_prompt = true;
    end.arrival_interaction = route_progress::InteractionTarget{rock_cell,rock_id,kObjEntity,true};
    path.reason = T(L"Twist the stone to open the mine entrance");
    fill_result(*snapshot.submap,path.walk_phases,path);
    set_active(snapshot.map_id,goal.cell,goal.map_id,path.walk_phases,0);
    snapshot.active.key_approach = true;
    remember_destination(goal,snapshot.kind,snapshot.name);
    snapshot.pending.incoming_transition.reset();
    snapshot.pending.incoming_trap.reset();
    return true;
}
