// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Paired FFV world maps, observed and native arrivals, and the production worker.
#define main retained_route_worker_main
#include "route_worker_check.cpp"
#undef main

namespace {
using namespace field;
using namespace field::baked_nav;
struct Pose { int map, model; Cell at; };
constexpr Pose moore{12,8,{1,26,116}}, moore_seabed{18,8,{1,26,116}};
constexpr Pose merged{19,18,{1,232,168}}, merged_seabed{29,13,{1,232,168}};
int failures=0, requests=0;
double worker_total=0, worker_peak=0;
void check(bool pass, const char* name) {
    if (!pass) { ++failures; std::printf("FAIL %s\n",name); }
}

RouteSnapshot snapshot(Pose pose, int stage)
{
    map_state::Flags flags;
    flags.scenario.fill(0); flags.global.fill(0); flags.treasure.fill(0);
    std::fill_n(flags.scenario.begin(),stage,1);
    if (stage >= 118) flags.scenario[997] = flags.scenario[998] = 1;
    flags.current_map_id=pose.map; flags.current_area_id=1;
    RouteSnapshot view(map_state::Resolver(flags,fixture::records));
    view.map_id=pose.map; view.submap=baked::submap_by_map_id(pose.map);
    view.position=world_of_cell(*view.submap,pose.at); view.layer=pose.at.layer;
    view.vehicle={true,pose.model,baked::transport(pose.model)->type,{}};
    view.vehicle.map_id=pose.map; view.locale=L"en"; view.vehicle_shortcuts=true;
    return view;
}

MapGoal exit_at(int map, Cell at)
{
    MapGoal goal; goal.map_id=map; goal.cell=at;
    for(const auto& row:baked::grids(*baked::submap_by_map_id(map)).objects)
        if((row.type==baked::ObjType::GotoMap||baked::world_exit(row))&&row.contains(at.x,at.y)) {
            goal.entity_id=row.entity_id(); goal.raw_name=baked::object_identifier(row); break;
        }
    return goal;
}

void check_exit_inventory(Pose pose, int stage, bool local=false)
{
    using namespace filter_worker;
    const auto view=snapshot(pose,stage);
    auto state=std::make_shared<map_state::Resolver>(view.state);
    FilterInput input;
    input.current_map=pose.map;
    input.world=view.submap->world;
    input.player=view.position;
    input.sort=true;
    input.exits=true;
    input.reachable_only=false;
    input.state=state;
    input.navigation=std::make_shared<ExitSnapshot>(true,*state);
    auto& route=input.navigation->route;
    route.map_id=view.map_id;route.submap=view.submap;route.position=view.position;
    route.layer=view.layer;route.vehicle=view.vehicle;route.locale=view.locale;
    // Replay the World Map inventory and grouped exits from the owner log.
    // Local rows are the active baked transfers, standing in for live handles.
    auto objects=local?connected_objects_snapshot(pose.map,*state,{}):world_objects_snapshot(pose.map,*state,{});
    const size_t remote_count=objects.size();
    for (const auto& object:baked::grids(*view.submap).objects) {
        if ((object.type!=baked::ObjType::GotoMap&&!baked::world_exit(object))||
            !state->active(*view.submap,object)||state->consumed(*view.submap,object)) continue;
        RemoteObject row;
        row.map_id=pose.map;row.type=object.type;row.world_exit=true;
        row.dest_map_id=object.a;row.entity_id=object.entity_id();
        row.raw_name=baked::object_identifier(object);row.cell={object.layer,object.tx,object.ty};
        objects.push_back(std::move(row));
    }
    for (const auto& object:objects) {
        if (object.type!=baked::ObjType::GotoMap&&!object.world_exit) continue;
        const auto* map=baked::submap_by_map_id(object.map_id);
        FilterRow row;
        row.index=input.rows.size();row.entity_id=object.entity_id;
        row.kind=Kind::MapExit;row.category=Category::MapExits;row.destination=object.dest_map_id;
        row.remote_map=object.map_id==pose.map?0:object.map_id;
        row.cell_x=object.cell.x;row.cell_y=object.cell.y;row.cell_layer=object.cell.layer;
        row.position=row.numbering_position=world_of_cell(*map,object.cell);
        row.raw_name=row.name=object.raw_name;
        row.cell_valid=true;
        input.rows.push_back(std::move(row));
    }
    const auto started=std::chrono::steady_clock::now();
    const auto output=build_categories(input);
    const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
    const auto& exits=output.views[static_cast<size_t>(Category::MapExits)].order;
    std::printf("World Map grouped exits: map %d, %zu projected actors, %zu exit rows -> %zu visible, %.3fms\n",
                pose.map,remote_count,input.rows.size(),exits.size(),elapsed);
    check(!exits.empty(),"the production list includes exits after the native transition");
    std::map<std::pair<int,int>,int> grouped;
    for (const auto& row:input.rows) if (row.available) ++grouped[{row.remote_map,row.destination}];
    int compared=0;
    for (const auto& row:input.rows) {
        if (!row.available || row.remote_map!=19 || grouped[{row.remote_map,row.destination}]<2) continue;
        const ExitTarget target{row.position,row.remote_map,row.destination,{row.cell_layer,row.cell_x,row.cell_y}};
        const auto independent=exit_distances(*input.navigation,{target},{});
        check(independent.size()==1 && independent.front()==row.route_distance,
              "grouped remote exit distance matches its independent route result");
        ++compared;
    }
    std::printf("Map %d: %d paired surface distances compared against individual route checks\n",pose.map,compared);
}

bool replay(Pose pose, const MapGoal& goal, int stage, int expected_switches, const char* label,
            std::optional<Cell> entrance = {}, std::optional<Pose> parked = {})
{
    const int surface=pose.map==12||pose.map==18?12:19, seabed=surface==12?18:29;
    const int sailing=surface==12?8:18, submerged=surface==12?8:13;
    Pending pending;
    int switches=0;
    std::vector<int> transitions;
    const bool istory = goal.map_id == 19 && goal.entity_id == 35;
    for(int leg=0;leg<12&&switches<=expected_switches;++leg) {
        auto view=snapshot(pose,stage);
        view.goal=goal; view.kind=TargetKind::Transition; view.pending=pending;
        if(parked&&pose.map==parked->map) {
            const auto* vehicle=baked::transport(parked->model);
            view.vehicles.push_back({nullptr,vehicle->type,vehicle->id,{},world_of_cell(*view.submap,parked->at)});
        }
        const auto began=std::chrono::steady_clock::now();
        ++requests; const auto plan=plan_snapshot(view);
        const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
        worker_total+=ms;worker_peak=std::max(worker_peak,ms);
        std::printf("%s: map%d model%d (%d,%d) -> %d, %d steps, %ls\n",label,
            pose.map,pose.model,pose.at.x,pose.at.y,plan.path.next_map_id,plan.path.step_count,plan.path.reason.c_str());
        if(!plan.path.success||plan.path.walk_phases.empty())return false;
        if(pose.model==5&&parked) {
            const auto& phases=plan.path.walk_phases;
            const auto dismount=std::find_if(phases.begin(),phases.end(),[](const auto& phase) {
                return phase.vehicle_before==route_progress::VehicleAction::ConfirmLand && phase.transportation_id==5;
            });
            if(dismount==phases.end()||std::none_of(std::next(dismount),phases.end(),[&](const auto& phase) {
                return phase.transportation_id==parked->model && phase.action_cell &&
                    (phase.vehicle_before==route_progress::VehicleAction::ConfirmBoard ||
                     phase.vehicle_before==route_progress::VehicleAction::WalkOn) &&
                    !phase.cells.empty() && phase.cells.back()==parked->at;
            }))return false;
        }
        const auto& last=plan.path.walk_phases.back();
        if(last.cells.empty())return false;
        if(!plan.path.next_map_id) {
            if(pose.map==19&&pose.model==18&&last.manual_after&&last.action_after==L"take off") {
                pose.model=19;pose.at=last.cells.back();continue;
            }
            return switches==expected_switches&&pose.map==goal.map_id&&last.cells.back()==entrance.value_or(goal.cell)&&
                (!istory||transitions==std::vector{29,620,475,19});
        }
        auto next=plan.pending.incoming_transition;
        const int destination=pose.map==surface?seabed:surface;
        transitions.push_back(plan.path.next_map_id);
        if(switches==expected_switches&&
           ((pose.map!=surface&&pose.map!=seabed)||plan.path.next_map_id!=destination)&&!plan.path.required_trap) {
            // Some surface coasts lead through an ordinary cave. Follow
            // the real entrance/exit receipts, dismounting at the first door.
            if(!next) {
                const auto* room=baked::submap_by_map_id(plan.path.next_map_id);
                const auto& grid=baked::grids(*view.submap);
                const auto at=last.cells.back();
                for(const auto& door:grid.objects)if((door.type==baked::ObjType::GotoMap||baked::world_exit(door))&&
                     door.a==plan.path.next_map_id&&door.contains(at.x,at.y)&&view.state.active(*view.submap,door)) {
                    const auto* entry=room?point_in(*room,door.b,view.state):nullptr;
                    if(entry){next=TrapVisit{pose.map,door.entity_id(),door.a,at.x,at.y,at,{entry->layer,entry->tx,entry->ty}};break;}
                }
            }
            if(!next)return false;
            pose={next->destination,1,next->arrival};pending=plan.pending;continue;
        }
        if(!next||next->destination!=destination||next->arrival!=next->entry||plan.path.next_map_id!=destination||
           last.cells.back()!=next->entry||!last.manual_after||
           last.action_after.find(pose.map==surface?L"dive here":L"surface here")==std::wstring::npos||
           plan.pending.goal.map_id!=goal.map_id||plan.pending.goal.cell!=goal.cell||
           plan.pending.goal.entity_id!=goal.entity_id||plan.pending.goal.raw_name!=goal.raw_name)return false;
        const auto& surface_grid=baked::grids(*baked::submap_by_map_id(surface));
        const auto& sea_grid=baked::grids(*baked::submap_by_map_id(seabed));
        if(baked::attribute(surface_grid,next->entry.x,next->entry.y)!=16||
           !baked::group_lands(baked::transport(submerged)->landing_group,baked::attribute(sea_grid,next->entry.x,next->entry.y)))return false;
        view.pending=plan.pending;
        {
            SnapshotScope scope(view);
            note_trap_start(pose.map,next->entry);
            record_map_arrival(destination,next->arrival);
        }
        pending=view.pending;
        // A new map changes the state signature and can retire earlier
        // geometry receipts. The new arrival must have its own receipt.
        if (!pending.valid||pending.incoming_transition||pending.completed_transitions.empty()||
            pending.completed_transitions.back().destination!=destination||
            pending.completed_transitions.back().arrival!=next->arrival)
            return false;
        pose={destination,destination==surface?sailing:submerged,next->arrival};
        ++switches;
    }
    return false;
}
}

int main(int argc,char** argv)
{
    const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
    const auto maps=read("data/ff5/maps.bin");
    if(!baked::load(maps.data(),maps.size())||!json::parse(read("data/ff5/mapstate.json"),fixture::records))return 2;
    fixture::game_id=game::Id::FF5; g_loaded=g_prepared=true;
    if (argc==2 && std::string_view(argv[1])=="--inventory") {
        std::thread worker([] {
            check_exit_inventory({19,18,{1,196,88}},150);
            check_exit_inventory({29,13,{1,196,88}},150);
            auto view=snapshot({29,13,{1,196,88}},150);
            const auto& doors=baked::grids(*view.submap).objects;
            const auto walse=std::find_if(doors.begin(),doors.end(),[](const auto& object) {
                return baked::world_exit(object) && object.a==622 && object.contains(196,87);
            });
            const auto* dock=walse!=doors.end()?point_in(*baked::submap_by_map_id(622),walse->b,view.state):nullptr;
            check(dock!=nullptr,"the Walse dock has a native entry");
            if (dock) check_exit_inventory({622,1,{dock->layer,dock->tx,dock->ty}},150,true);
        });
        worker.join();
        check(fixture::wrong_owner==0,"inventory worker does not read native objects");
        return failures?3:0;
    }
    std::thread worker([]{
        const Pose surfaced_after_ghido{12,8,{1,112,102}};
        const MapGoal inner_forest=exit_at(12,{1,56,121});
        constexpr Cell forest_entrance{1,35,116};
        auto forest_browse=snapshot(surfaced_after_ghido,118);
        forest_browse.goal=inner_forest; forest_browse.kind=TargetKind::Transition;
        const auto forest_preview=plan_browse_snapshot(forest_browse);
        check(forest_preview.route.via_map_id==18&&forest_preview.route.reason.find(L"would repeat")==std::wstring::npos,
              "browsing the logged Forest of Moore selection shows a usable first leg");
        check(replay(surfaced_after_ghido,inner_forest,118,2,"Forest of Moore",forest_entrance),
              "the selected forest marker dives, surfaces and walks into the active forest entrance");
        check(replay(moore_seabed,inner_forest,118,1,"Submerged Forest of Moore",forest_entrance),
              "an already submerged route surfaces into the Moore basin");
        check(replay({12,1,{1,27,116}},inner_forest,118,0,"Forest of Moore on foot",forest_entrance),
              "walking from the native landing reaches the real entrance");
        check(replay(surfaced_after_ghido,exit_at(12,forest_entrance),118,2,"Forest front entrance"),
              "the front entrance remains selectable on its own");
        check(replay(surfaced_after_ghido,exit_at(12,{1,23,114}),118,2,"Moore village"),
              "the logged Moore village choice survives Dive and Surface through its final door");
        auto front=snapshot({377,1,{1,14,55}},118);
        front.kind=TargetKind::Infer;
        const auto& forest=baked::grids(*front.submap);
        for (const auto& actor : forest.objects) {
            if (actor.type!=baked::ObjType::Event||actor.entity_id()!=45) continue;
            front.goal.map_id=377; front.goal.entity_id=45;
            front.goal.cell={actor.layer,actor.tx,actor.ty};
            front.goal.raw_name=baked::object_identifier(actor);
            break;
        }
        check(front.goal.entity_id==45&&plan_snapshot(front).path.success,
              "the native forest arrival reaches the first event");
        check(replay(moore,exit_at(12,{1,80,135}),118,2,"Moore to Drakenvale"),"logged Drakenvale request dives and surfaces");
        check(replay(moore,exit_at(12,{1,76,110}),118,2,"Moore to Surgate"),"logged Surgate request dives and surfaces");
        check(replay(moore_seabed,exit_at(12,{1,83,147}),118,1,"seabed to Quelb"),"surfacing connects to the Quelb entrance");
        for(const Cell at:{Cell{1,57,65},Cell{1,112,101}})
            check(replay(moore,exit_at(18,at),118,1,"Galuf underwater exit"),"each Galuf seabed entrance is reachable from the surface");
        for(const Cell at:{Cell{1,88,89},Cell{1,57,65},Cell{1,232,167},Cell{1,196,87}})
            check(replay(merged,exit_at(29,at),150,1,"Merged underwater exit"),"each merged seabed entrance is reachable from the sailing craft");
        const auto* trench_dock=baked::submap_by_map_id(624);
        auto trench_state=snapshot({29,13,{1,232,168}},150);
        const auto* trench_arrival=point_in(*trench_dock,3,trench_state.state);
        check(trench_arrival!=nullptr,"the native submarine arrival in the Trench dock exists");
        if (trench_arrival) {
            auto local=snapshot({624,1,{trench_arrival->layer,trench_arrival->tx,trench_arrival->ty}},150);
            const auto& grid=baked::grids(*trench_dock);
            const auto door=std::find_if(grid.objects.begin(),grid.objects.end(),[](const auto& object) {
                return object.type==baked::ObjType::GotoMap && object.entity_id()==2 && object.a==462;
            });
            check(door!=grid.objects.end() && door->b==1,"the Trench dock exit leads to the first room's native point");
            if (door!=grid.objects.end()) {
                local.goal=exit_at(624,{door->layer,door->tx,door->ty});
                local.kind=TargetKind::Transition;
                const auto route=plan_snapshot(local).path;
                check(route.success && route.step_count==4 && !route.walk_phases.empty() &&
                      !route.walk_phases.back().cells.empty() && route.walk_phases.back().cells.back()==local.goal.cell,
                      "the merged-world submarine arrival routes four steps to the actual Trench entrance");
            }
        }
        const auto* dock=baked::submap_by_map_id(622);
        const auto& dock_objects=baked::grids(*dock).objects;
        const auto door=std::find_if(dock_objects.begin(),dock_objects.end(),[](const auto& object) {
            return baked::world_exit(object) && object.entity_id()==44 && object.a==485;
        });
        check(door!=dock_objects.end() && door->b==1,"Walse dock entrance transfers to tower 485 PointIn 1");
        if (door!=dock_objects.end()) {
            for (int arrival : {2,3}) {
                auto flags=snapshot({29,13,{1,196,88}},150);
                const auto* point=point_in(*dock,arrival,flags.state);
                check(point!=nullptr,"the native Walse arrival exists");
                if (!point) continue;
                auto local=snapshot({622,1,{point->layer,point->tx,point->ty}},150);
                local.goal=exit_at(622,{door->layer,door->tx,door->ty});
                local.kind=TargetKind::Transition;
                const auto route=plan_snapshot(local).path;
                check(route.success && !route.walk_phases.empty() && !route.walk_phases.back().cells.empty() &&
                      route.walk_phases.back().cells.back()==local.goal.cell && (arrival!=3 || route.step_count==4),
                      "Pathfinder walks to the tower entrance from the submarine arrival or the tower return");
            }
        }
        check(replay({19,19,{1,232,168}},exit_at(29,{1,232,167}),150,1,"Flying airship to Trench"),"upgraded FFV aircraft lands before diving");
        const auto falls=exit_at(19,{1,56,44});
        check(falls.entity_id==35&&replay({19,19,{1,206,200}},falls,150,1,"Istory from Catapult"),
              "the actual Istory destination holds through the dive, two cave maps, and the final walk");
        check(replay(merged,falls,150,1,"Istory from sailing Airship"),
              "the sailing Airship retains the Falls marker through the native dive");
        const Pose parked_airship{19,19,{1,210,208}};
        const auto& surface_grid = baked::grids(*baked::submap_by_map_id(19));
        check(baked::group_lands(baked::transport(19)->landing_group,
                                 baked::attribute(surface_grid,parked_airship.at.x,parked_airship.at.y)),
              "the observed-airship fixture uses a legal airship parking tile");
        check(replay({19,5,{1,210,209}},falls,150,1,"Istory from Black Chocobo",{},parked_airship),
              "Istory from the Black Chocobo uses a legal dismount and boards the observed airship");
        check(replay({19,5,{1,210,209}},exit_at(29,{1,57,65}),150,1,"Seabed cave from Black Chocobo",{},
                     parked_airship),
              "the actual seabed entrance is selectable from the bird with the upgraded airship nearby");
        const auto upper = exit_at(19,{1,54,42});
        auto foot_at_falls = snapshot({19,1,{1,55,42}},150);
        foot_at_falls.goal = upper;
        foot_at_falls.kind = TargetKind::Transition;
        check(upper.entity_id==765&&!plan_snapshot(foot_at_falls).path.success,
              "the native upper Istory entrance stays listed but cannot be entered on foot");
        check(replay(merged_seabed,exit_at(19,{1,23,114}),150,1,"merged seabed to Moore"),"merged submarine surfaces as the sailing craft");
        auto foot=snapshot({12,1,{1,34,116}},118);
        foot.goal=exit_at(18,{1,112,101}); foot.kind=TargetKind::Transition;
        check(!plan_snapshot(foot).path.success,"surface travel must not invent a missing submarine");
        VehicleOnMap parked; parked.transportation_id=8; parked.type=6; parked.pos=world_of_cell(*foot.submap,moore.at);
        foot.vehicles.push_back(parked);
        const auto boarding=plan_snapshot(foot);
        check(boarding.path.success&&std::any_of(boarding.path.walk_phases.begin(),boarding.path.walk_phases.end(),[](const auto& phase){
            return phase.vehicle_before==route_progress::VehicleAction::WalkOn&&phase.cells.back()==moore.at;
        }),"parked submarine uses an actual shore boarding approach before Dive");
        auto listed=snapshot(moore,118);
        listed.goal=exit_at(12,{1,76,110});listed.kind=TargetKind::Transition;
        const auto browsing=plan_browse_snapshot(listed);
        check(!browsing.route.direct&&browsing.route.via_map_id==18&&
              browsing.route.reason.find(L"dive here")==std::wstring::npos,
              "the Surgate listing names the seabed while explicit navigation supplies the dive");
        auto interior=snapshot(moore,118);
        interior.goal.map_id=618;interior.goal.cell={1,7,10};interior.goal.entity_id=63;
        interior.goal.examine=true;interior.goal.storyline=true;interior.kind=TargetKind::Interact;
        const auto cave=plan_snapshot(interior);
        check(cave.path.success&&cave.path.next_map_id==18&&cave.pending.goal.entity_id==63,
              "the Storyline worker keeps the actual indoor interaction across a dive");
        const auto objects=world_objects_snapshot(listed.map_id,listed.state,{});
        check(std::count_if(objects.begin(),objects.end(),[](const auto& row){return row.map_id==18&&row.world_exit;})==2,
              "World map shows both linked Galuf seabed entrances");
        auto early=snapshot({12,1,{1,34,116}},115);
        const auto locked=world_objects_snapshot(early.map_id,early.state,{});
        check(std::none_of(locked.begin(),locked.end(),[](const auto& row){return row.map_id==18||row.map_id==29;}),
              "the underwater world stays out of the inventory before the submarine is acquired");
    });worker.join();
    check(fixture::wrong_owner==0,"world search performs no native work on the route worker");
    std::printf("FFV submarine: %d replay requests, %d failures, %.3fms total and %.3fms peak owned replay compute\n",
                requests,failures,worker_total,worker_peak);
    return failures?3:0;
}
