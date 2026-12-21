// Included by the FFVI campaign fixture after its production planner is available.
namespace {

void navigation_latency_cases()
{
    using namespace std::chrono;
    using namespace baked_nav;
    Ff6Receipts receipts;
    receipts.fill(0);
    for (int flag : {0,14,24,41,50,136,137,138,142}) receipts[flag] = 1;
    const Arrival shop{387,{1,9,9}};
    const auto flags = scene_state(receipts,shop);
    map_state::Resolver state(flags,fixture::records);
    const auto inventory = connected_objects_snapshot(shop.map,state,{});
    std::map<std::pair<int,int>,int> groups;
    for (const auto& row : inventory) if (row.type == baked::ObjType::GotoMap || row.world_exit)
        ++groups[{row.map_id,row.dest_map_id}];
    std::vector<ExitTarget> exits;
    for (const auto& row : inventory) {
        if ((row.type != baked::ObjType::GotoMap && !row.world_exit) || groups[{row.map_id,row.dest_map_id}] < 2) continue;
        const auto* floor = baked::submap_by_map_id(row.map_id);
        exits.push_back({world_of_cell(*floor,row.cell),row.map_id,row.dest_map_id,row.cell,TargetKind::Transition});
    }
    const auto elapsed = [](auto start) { return duration<double,std::milli>(steady_clock::now()-start).count(); };
    // The loaded-floor projection and rooftop stair fixes changed the earlier
    // 25-row sample. These 23 distances also match the preceding planner.
    const std::vector<int> baseline{71,113,117,52,-1,80,94,145,171,214,295,242,96,95,94,93,92,91,105,337,337,-1,-1};
    for (int repeat=0;repeat<3;++repeat) {
        ExitSnapshot capture(true,map_state::Resolver(flags,fixture::records));
        auto& route = capture.route;
        route.map_id = shop.map;
        route.submap = baked::submap_by_map_id(shop.map);
        route.layer = shop.cell.layer;
        route.position = world_of_cell(*route.submap,shop.cell);
        route.vehicle = {true,1,1,{}};
        baked_route::reset_work_profile();
        const auto start = steady_clock::now();
        const auto distances = exit_distances(capture,exits,{});
        const double ms = elapsed(start);
        exdeath_routes::check(distances == baseline,"Zozo exit grouping preserves all 23 reference distances");
        std::printf("Latency Zozo grouped exits %zu %.3f ms",exits.size(),ms);
        for (const auto distance : distances) std::printf(" %d",distance);
        std::puts("");
        const auto work=baked_route::work_profile();
        std::printf("  grid work: %d finds %.3f ms, %d floods %.3f ms\n",work.find_calls,work.find_ms,work.flood_calls,work.flood_ms);
    }
    struct Leg { Arrival origin; int next, steps; };
    for (const auto& [origin,next,steps] : {Leg{{23,{2,9,12}},22,5},Leg{{21,{1,28,40}},1,3},Leg{{1,{1,31,50}},383,177}}) {
        const auto objective = ff6_stage(receipts,origin.map).objective;
        if (!objective) continue;
        for (const auto& target : contacts(*objective,origin.map)) {
            baked_route::reset_work_profile();
            const auto start = steady_clock::now();
            const auto planned = exdeath_routes::route(origin.map,origin.cell,scene_state(receipts,origin),target.goal,target.kind);
            const double ms=elapsed(start);
            exdeath_routes::check(planned.path.success&&planned.path.next_map_id==next&&planned.path.step_count==steps,
                "the Figaro to Zozo journey keeps its verified first leg");
            std::printf("Latency Storyline from %d to %d next %d %d steps %.3f ms %d\n",origin.map,target.goal.map_id,
                planned.path.next_map_id,planned.path.step_count,ms,planned.path.success);
            const auto work=baked_route::work_profile();
            std::printf("  grid work: %d finds %.3f ms, %d floods %.3f ms\n",work.find_calls,work.find_ms,work.flood_calls,work.flood_ms);
        }
    }
    const auto chest=std::find_if(inventory.begin(),inventory.end(),[](const auto& row) {
        return row.map_id==386 && row.cell.x==20 && row.cell.y==14 && row.type==baked::ObjType::TreasureBox;
    });
    exdeath_routes::check(chest!=inventory.end(),"the reported Zozo Inn chest is present in the projected list");
    if (chest!=inventory.end()) {
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.map_id=shop.map;
        snapshot.submap=baked::submap_by_map_id(shop.map);
        snapshot.layer=shop.cell.layer;
        snapshot.position=world_of_cell(*snapshot.submap,shop.cell);
        snapshot.vehicle={true,1,1,{}};
        snapshot.projected_origin=true;
        snapshot.goal.map_id=chest->map_id;
        snapshot.goal.cell=chest->cell;
        snapshot.goal.entity_id=chest->entity_id;
        snapshot.goal.raw_name=chest->raw_name;
        snapshot.kind=TargetKind::Interact;
        const auto start=steady_clock::now();
        const auto browse=plan_browse_snapshot(snapshot);
        std::printf("Latency Zozo Inn chest browse %.3f ms, direct %d, via %d, reason %ls\n",
            elapsed(start),browse.route.direct,browse.route.via_map_id,browse.route.reason.c_str());
    }
}

TargetKind audit_target_kind(baked::ObjType type, int mode)
{
    using Type = baked::ObjType;
    switch (type) {
    case Type::GotoMap: return TargetKind::Transition;
    case Type::Warp: return (mode & 255) == 1 ? TargetKind::Transition : TargetKind::Interact;
    case Type::NPC: case Type::ShopNPC: case Type::Entity: case Type::AnimEntity:
        return TargetKind::Interact;
    case Type::TreasureBox: return (mode & 32) ? TargetKind::Infer : TargetKind::Interact;
    case Type::SavePoint: return TargetKind::Spot;
    default: return TargetKind::Infer;
    }
}

bool reaches_audit_contact(const baked_nav::Planned& result, const baked::Object& actor,
                           const baked_nav::MapGoal& goal, TargetKind kind,
                           const baked::Submap& floor, map_state::Resolver& state)
{
    const auto& path = result.path;
    if (!path.success || path.required_trap || path.event_on_route || path.npc_approach ||
        result.goal.entity_id != goal.entity_id || result.goal.raw_name != goal.raw_name) return false;
    if (path.walk_phases.empty())
        return kind == TargetKind::Spot && path.step_count == 0;
    const auto& final = path.walk_phases.back();
    if (final.cells.empty() || final.wait_for_npc) return false;
    const auto at = final.cells.back();
    if (path.next_map_id) {
        using Type = baked::ObjType;
        const auto& pending = result.pending.incoming_transition;
        if (!pending || pending->random_transfer || pending->entity_id != goal.entity_id ||
            pending->entry != at || pending->destination != path.next_map_id) return false;
        const auto* destination = baked::submap_by_map_id(path.next_map_id);
        if (!destination) return false;
        for (const auto& edge : baked::grids(floor).objects) {
            if ((edge.type != Type::GotoMap && edge.type != Type::Warp) ||
                edge.entity_id() != goal.entity_id || baked::object_identifier(edge) != goal.raw_name ||
                edge.layer != actor.layer || edge.tx != actor.tx || edge.ty != actor.ty ||
                !state.active(floor,edge) || state.consumed(floor,edge)) continue;
            // A native trigger and its baked travel edge can describe the
            // same step. Verify the exact edge and arrival before counting it.
            if ((actor.type == Type::GotoMap || actor.type == Type::Warp) &&
                (edge.type != actor.type || edge.a != actor.a || edge.b != actor.b || edge.d != actor.d)) continue;
            const int map = edge.a == -1 ? goal.map_id : edge.a;
            if (map != path.next_map_id) continue;
            if (const auto* arrival = baked_nav::point_in(*destination,edge.b,state))
                if (pending->arrival == baked_route::Cell{arrival->layer,arrival->tx,arrival->ty}) return true;
        }
        return false;
    }
    if (kind == TargetKind::Interact) {
        const auto& interaction = final.arrival_interaction;
        return interaction && interaction->entity_id == goal.entity_id && interaction->cell == goal.cell &&
            interaction->object_type == goal.object_type;
    }
    if (actor.type == baked::ObjType::TransportationEventAction && !final.manual_after) return false;
    if (kind != TargetKind::Spot && path.step_count == 0 && !final.manual_after) return false;
    return at.layer == goal.cell.layer && actor.contains(at.x,at.y);
}

int audit_approaches(const char* geometry, const char* state_report, bool diagnose)
{
    using AuditArrival = ff6_navigation_check::Arrival;
    std::vector<AuditArrival> arrivals;
    std::ifstream gaps(geometry);
    if (!gaps || !ff6_navigation_check::read_arrivals(state_report,arrivals)) return 2;
    std::map<const baked::Submap*,std::vector<const AuditArrival*>> by_floor;
    for (const auto& arrival : arrivals) by_floor[arrival.floor].push_back(&arrival);

    int rows = 0, reached = 0, expired = 0;
    for (std::string line; std::getline(gaps,line); ) {
        if (!line.starts_with("gap,")) continue;
        int map, type, actor, layer, x, y, entries, a, b, d;
        if (sscanf_s(line.c_str(),"gap,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d",
                        &map,&type,&actor,&layer,&x,&y,&entries,&a,&b,&d) != 10) return 2;
        ++rows;
        const auto* floor = baked::submap_by_map_id(map);
        if (!floor) return 2;
        const auto& grid = baked::grids(*floor);
        const auto original = std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
            return int(object.type) == type && object.entity_id() == actor && (floor->world ? 1 : object.layer) == layer &&
                object.tx == x && object.ty == y && object.a == a && object.b == b && object.d == d;
        });
        if (original == grid.objects.end()) return 2;
        const auto found = by_floor.find(floor);
        if (found == by_floor.end()) continue;

        const TargetKind kind = audit_target_kind(original->type,d);
        for (const auto* arrival : found->second) {
            map_state::Resolver resolver(arrival->flags,fixture::records);
            if (!resolver.active(*floor,*original) || resolver.consumed(*floor,*original)) {
                if (diagnose) std::printf("inactive,%d,%d,%d,%d,%d,%d,%d,%d\n",
                    map,type,actor,layer,x,y,arrival->start.x,arrival->start.y);
                continue;
            }
            const auto target = resolver.effective(*floor,*original);
            if (!baked::in_bounds(grid,target.tx,target.ty)) continue;
            if (target.type == baked::ObjType::TransportationEventAction && !baked::vehicle_pad_accepts(target,arrival->vehicle)) continue;
            baked_nav::MapGoal goal;
            goal.map_id = arrival->flags.current_map_id;
            goal.cell = {floor->world ? 1 : target.layer,target.tx,target.ty};
            goal.raw_name = baked::object_identifier(*original);
            goal.entity_id = actor;
            goal.object_type = type;
            // This diagnostic can ask the full planner about hundreds of
            // unknown contacts. Bound each attempt and leave timeouts open.
            using Clock = std::chrono::steady_clock;
            const auto deadline = Clock::now() + std::chrono::milliseconds(125);
            bool cancelled = false;
            exdeath_routes::RouteObservations observations;
            observations.cancelled = [&] { return cancelled = Clock::now() >= deadline; };
            const auto result = exdeath_routes::route(goal.map_id,arrival->start,arrival->flags,goal,kind,false,
                arrival->vehicle,nullptr,std::nullopt,std::nullopt,std::nullopt,4,{},observations);
            if (cancelled) {
                ++expired;
                continue;
            }
            if (!reaches_audit_contact(result,target,goal,kind,*floor,resolver)) {
                if (diagnose) {
                    const auto& path = result.path;
                    std::printf("miss,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%s\n",
                        map,type,actor,layer,x,y,arrival->start.x,arrival->start.y,
                        target.layer,target.tx,target.ty,path.success,path.event_on_route,path.required_trap,
                        path.next_map_id,text::to_utf8(path.success ? path.full_description : path.error).c_str());
                }
                continue;
            }
            ++reached;
            std::printf("production-route,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
                map,type,actor,layer,x,y,arrival->start.x,arrival->start.y,arrival->vehicle,result.path.step_count,a,b,d);
            break;
        }
    }
    std::printf("FFVI production approaches: %d rows, %d exact approaches, %d plans, %d timeouts, %d worker-native calls\n",
        rows,reached,exdeath_routes::legs,expired,fixture::wrong_owner.load());
    return !rows || fixture::wrong_owner ? 2 : 0;
}

void party_scene_contacts()
{
    using exdeath_routes::check;
    const auto eligible = [](const Arrival& origin, const map_state::Flags& flags,
                              int actor, int script, bool navigate) {
        const auto* floor = baked::submap_by_map_id(origin.map);
        const auto& objects = baked::grids(*floor).objects;
        const auto target = std::find_if(objects.begin(),objects.end(),[&](const auto& object) {
            return object.type == baked::ObjType::Event && object.entity_id() == actor && object.a == script;
        });
        if (target == objects.end()) return false;
        map_state::Resolver state(flags,fixture::records);
        if (!state.active(*floor,*target) || state.consumed(*floor,*target)) return false;
        if (!navigate) return true;
        baked_nav::MapGoal goal;
        goal.map_id = origin.map;
        goal.cell = {target->layer,target->tx,target->ty};
        goal.entity_id = actor;
        goal.object_type = int(target->type);
        goal.raw_name = baked::object_identifier(*target);
        const auto route = exdeath_routes::route(origin.map,origin.cell,flags,goal,TargetKind::Infer,false);
        const bool reached = reaches_audit_contact(route,*target,goal,TargetKind::Infer,*floor,state);
        std::printf("Party scene map%d actor%d at%d,%d route%d exact%d %s %s\n",
                    origin.map,actor,origin.cell.x,origin.cell.y,route.path.success,reached,
                    text::to_utf8(route.path.error).c_str(),text::to_utf8(route.path.full_description).c_str());
        return reached;
    };

    Ff6Receipts receipts{};
    for (const int map : {25, 251}) {
        const Arrival bedroom{map,{2,8,24}}; // The ordinary stair's PointIn 1 on both variants.
        auto flags = scene_state(receipts,bedroom);
        flags.scenario[140] = 1;
        flags.scenario[141] = 0;
        flags.party_edgar = true;
        check(!eligible(bedroom,flags,10,56,false),"Figaro exposes one rest variant with active Edgar");
        check(eligible(bedroom,flags,0,305,true),"Figaro reaches the active flashback rest control from its stairs");
        flags.party_edgar = false;
        check(!eligible(bedroom,flags,0,305,false),"reserve Edgar cannot expose the flashback rest control");
        check(eligible(bedroom,flags,10,56,true),"Figaro reaches the ordinary rest control without Edgar");
        flags.party_edgar.reset();
        check(!eligible(bedroom,flags,0,305,false),"unknown Edgar membership cannot expose the flashback");
        flags.party_edgar = true;
        flags.scenario[141] = 1;
        check(eligible(bedroom,flags,10,56,true),"finished flashback leaves ordinary rest reachable");
    }

    const Arrival thamasa{305,{1,23,46}}; // Southern town entrance, PointIn 1.
    receipts[557] = 1;
    auto flags = scene_state(receipts,thamasa);
    for (const int actor : {104, 105}) {
        flags.party_strago = true;
        flags.party_relm = true;
        flags.scenario[457] = 0;
        check(eligible(thamasa,flags,actor,970,true),"both active members expose the real Thamasa scene pad");
        flags.party_strago = false;
        check(!eligible(thamasa,flags,actor,970,false),"reserve Strago leaves the scene pad inactive");
        flags.party_strago = true;
        flags.party_relm = false;
        check(!eligible(thamasa,flags,actor,970,false),"reserve Relm leaves the scene pad inactive");
        flags.party_relm.reset();
        check(!eligible(thamasa,flags,actor,970,false),"unknown Relm membership leaves the scene pad inactive");
        flags.party_relm = true;
        flags.scenario[457] = 1;
        check(!eligible(thamasa,flags,actor,970,false),"the native receipt retires both scene pads");
    }
}

void storyline_character_branches()
{
    using exdeath_routes::check;
    Ff6Receipts receipts;
    receipts.fill(0);
    receipts[0] = receipts[14] = receipts[24] = receipts[41] = receipts[138] = receipts[142] = 1;
    map_state::Ff6ReunionState party;
    party.edgar_active = party.sabin_active = party.locke_active = party.shadow_active = party.strago_active = true;
    const auto stage = [&](BranchId id, int map) {
        const auto branches = ff6_character_scenes(receipts, map, party);
        for (const auto& branch : branches)
            if (branch.id == id) return branch.stage;
        return Stage{};
    };
    const auto reaches = [&](BranchId id, Arrival from, int actor) {
        const auto objective = stage(id, from.map).objective;
        if (!objective) return false;
        auto flags = scene_state(receipts, from);
        flags.party_edgar = party.edgar_active;
        flags.party_sabin = party.sabin_active;
        flags.party_locke = party.locke_active;
        flags.party_strago = party.strago_active;
        flags.party_relm = party.relm_active;
        flags.party_cyan = party.cyan_active;
        flags.active_party_members = party.active_members;
        for (const auto& target : contacts(*objective, from.map)) {
            if (target.goal.entity_id != actor) continue;
            const auto result = exdeath_routes::route(from.map, from.cell, flags, target.goal, target.kind);
            std::printf("Character scene %d from map %d to actor %d: %d %s\n", int(id), from.map, actor,
                result.path.success, text::to_utf8(result.path.error).c_str());
            if (result.path.success) return true;
        }
        return false;
    };

    check(reaches(BranchId::FigaroBrothers, {22,{2,8,14}}, 0), "Figaro routes to the north exit that starts Sabin's visit");
    party.sabin_active = false;
    check(!stage(BranchId::FigaroBrothers, 22).objective, "Figaro's introductory exit requires both brothers");
    receipts[140] = 1;
    check(reaches(BranchId::FigaroBrothers, {25,{2,8,24}}, 0), "the same branch reaches the alternate rest prompt after Sabin leaves");
    party.edgar_active.reset();
    check(!stage(BranchId::FigaroBrothers, 25).objective, "unknown Edgar status cannot offer the alternate rest scene");
    receipts[141] = 1;
    check(stage(BranchId::FigaroBrothers, 25).complete, "the flashback receipt retires only its branch");

    check(reaches(BranchId::LockeMemories, {100,{2,7,16}}, 4), "Locke reaches the flashback contact at Rachel's house");
    check(reaches(BranchId::LockeBasement, {102,{1,12,11}}, 6), "Locke reaches the distinct basement conversation");
    receipts[144] = 1;
    check(stage(BranchId::LockeMemories, 102).complete && stage(BranchId::LockeBasement, 102).objective,
          "Rachel's two scenes have independent completion records");
    party.sabin_active = true;
    check(reaches(BranchId::DuncansWife, {63,{2,5,13}}, 1), "Sabin's South Figaro scene reaches Duncan's wife");
    check(reaches(BranchId::ShadowDreams, {98,{1,14,19}}, 5), "Shadow's optional dream attempt reaches the native innkeeper");

    party.shadow_active = false;
    receipts[103] = 1;
    check(reaches(BranchId::ShadowAtCabin, {73,{1,10,15}}, 20), "the Sabin side story reaches the optional cabin recruitment");
    check(!stage(BranchId::HireShadowKohlingen, 98).objective,
          "the paid hire needs a known party count");
    party.active_members = 3;
    check(reaches(BranchId::HireShadowKohlingen, {98,{1,14,19}}, 2),
          "the Kohlingen side story reaches the native paid hire with a free slot");
    party.active_members = 4;
    check(!stage(BranchId::HireShadowKohlingen, 98).objective, "a full party cannot hire Shadow");
    party.active_members = 3;
    receipts[158] = 1;
    check(!stage(BranchId::HireShadowKohlingen, 98).objective, "the paid offer ends with its native story flag");
    receipts[158] = 0;
    receipts[123] = 1;
    check(!stage(BranchId::ShadowAtCabin, 73).objective, "the cabin actor vanishes once the train is left");
    receipts[123] = 0;
    receipts[71] = receipts[147] = 1;
    check(stage(BranchId::ShadowAtCabin, 73).complete && stage(BranchId::HireShadowKohlingen, 98).complete,
          "both optional joins retire from their own native receipts");

    receipts[297] = receipts[306] = 1;
    party.gau_active = party.relm_active = party.cyan_active = true;
    party.active_members = 4;
    receipts[365] = 1;
    check(reaches(BranchId::GauCottage, {314,{2,9,16}}, 3), "Gau and Sabin can start the full cottage scene");
    check(reaches(BranchId::DuncanTraining, {272,{1,13,13}}, 18), "active Sabin can reach Duncan's training scene");
    check(reaches(BranchId::ThamasaVisit, {305,{1,23,46}}, 105), "Strago and Relm can reach the Thamasa scene");
    check(reaches(BranchId::CyanDream, {300,{1,7,16}}, -1), "the Doma branch stages the party immediately south of the dream trigger");
    party.active_members = 3;
    check(!stage(BranchId::CyanDream, 300).objective, "Doma's dream entrance requires four active party members");
    receipts[435] = receipts[451] = 1;
    check(stage(BranchId::CyanDream, 534).local_guide && stage(BranchId::CyanFamilyMemoryOne, 534).objective &&
          stage(BranchId::CyanFamilyMemoryTwo, 534).objective, "the dream guide and both optional memories remain independent choices");
    receipts[452] = 1;
    check(stage(BranchId::CyanFamilyMemoryOne, 534).complete && stage(BranchId::CyanFamilyMemoryTwo, 534).objective,
          "one optional Doma memory never completes the other");
}

} // namespace
