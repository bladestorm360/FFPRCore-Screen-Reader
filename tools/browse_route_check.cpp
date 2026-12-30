// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Production browse worker against real bakes; fake native boundaries flag worker reads.
#define main existing_route_worker_main
#include "route_worker_check.cpp"
#undef main
#include "../src/core/field/target_kind.h"
#include "../src/core/fieldnav/autowalk_route.h"

namespace {
template<class Expect> void check_manual_readout(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    expect(!ui::prefs::full_route_readout() && ui::prefs::route_legs_per_readout() == 3,
           "Manual directions default to three-leg chunks without saved options");
    Phase phase;
    phase.cells = {{1,0,0},{1,0,1},{1,0,2},{1,1,2},{1,2,2},{1,3,2},
                   {1,3,3},{1,3,4},{1,3,5},{1,3,6},{1,4,6}};
    phase.action_after = L"Operate the control";
    phase.manual_after = true;
    const std::vector<Phase> phases{phase};
    PathInfo chunk;
    expect(describe_phases(phases,true,nullptr,ui::prefs::route_legs_per_readout(),&chunk)==L"2 South, 3 East, 4 South",
           "Three direction runs are read exactly, without later movement or the final action");
    expect(chunk.readout_limited && chunk.readout_cells.size()==10 &&
           chunk.readout_cells.back()==Cell{1,3,6},"The announced route owns its exact final walking tile");
    PathInfo full;
    expect(describe_phases(phases,true,nullptr,4,&full)==describe_phases(phases,true,nullptr) &&
           !full.readout_limited && full.readout_cells.empty(),
           "The last chunk includes the reachable action and has no additional progress trigger");
    using route_progress::ChunkProgress;
    using route_progress::advance_chunk;
    size_t cursor=0;
    expect(advance_chunk(chunk.readout_cells,cursor,{1,0,0})==ChunkProgress::Unchanged &&
           advance_chunk(chunk.readout_cells,cursor,{1,1,2})==ChunkProgress::Advanced &&
           advance_chunk(chunk.readout_cells,cursor,{1,9,9})==ChunkProgress::Deviated &&
           advance_chunk(chunk.readout_cells,cursor,{1,3,4})==ChunkProgress::Advanced &&
           advance_chunk(chunk.readout_cells,cursor,{1,3,6})==ChunkProgress::Completed,
           "Only actual progress through the issued cells can complete the chunk");
    Phase first;
    first.cells={{1,0,0},{1,0,1}};
    first.action_after=L"Operate the control";
    first.manual_after=true;
    Phase second;
    second.cells={{1,0,1},{1,1,1}};
    PathInfo boundary;
    expect(describe_phases({first,second},true,nullptr,1,&boundary)==L"1 South, Operate the control" &&
           boundary.readout_limited && boundary.readout_cells.empty(),
           "An interaction at the chunk boundary is voiced and must complete before any continuation");
    Phase long_route;
    long_route.cells.push_back({1,0,0});
    for (int leg=0;leg<8;++leg) for (int step=0;step<5;++step) {
        auto at=long_route.cells.back();
        at.x+=leg%2; at.y+=1-leg%2;
        long_route.cells.push_back(at);
    }
    PathInfo legacy;
    legacy.success=true;
    legacy.walk_phases={long_route};
    const auto old_description=describe_phases(legacy.walk_phases,false,nullptr);
    legacy.description=old_description;
    apply_manual_readout(legacy,0,false,nullptr);
    expect(legacy.description==old_description && legacy.readout_cells.empty(),
           "Full directions keep the original summary with automatic continuation off");
    apply_manual_readout(legacy,0,true,nullptr);
    expect(legacy.description==old_description && legacy.readout_limited &&
           legacy.readout_cells.size()==31 && legacy.readout_cells.back()==long_route.cells[30],
           "With auto on, the unchanged legacy summary can advance after its spoken prefix");
}

template<class Expect> void check_ff5_water_pushbacks(Expect expect)
{
    using namespace field;
    using baked_route::Cell;
    int contacts = 0;
    int falls_b1 = 0, falls_b2 = 0;
    for (const int map_id : {48, 54, 112, 261, 268, 476, 478, 545}) {
        const auto* map = baked::submap_by_map_id(map_id);
        if (!map) { expect(false, "Missing FFV current map"); continue; }
        const auto& grid = baked::grids(*map);
        for (const auto& object : grid.objects) {
            if (object.type != baked::ObjType::Event) continue;
            const bool pushback = baked::current_pushback(grid, object.layer, object.tx, object.ty);
            const bool b1_current = map_id == 476 && (object.a == 2132 || object.a == 2136 || object.a == 2137);
            const bool b2_current = map_id == 478 && (object.a == 2340 || object.a == 2341);
            if (b1_current || b2_current) {
                falls_b1 += b1_current;
                falls_b2 += b2_current;
                const auto* crossing = baked::world_exit_at(grid, object.entity_id(),
                    baked::object_identifier(object), object.tx, object.ty);
                expect(!pushback && crossing && crossing->layer == object.layer && (crossing->d & baked::kAutomaticCurrent),
                       "An Istory Falls current retains its native onward crossing");
            }
            if (!pushback) continue;
            ++contacts;
            const Cell contact{object.layer, object.tx, object.ty};
            baked_route::Request request;
            request.submap = map;
            request.goals = {contact};
            request.goals_open = request.ignore_hazards = true;
            for (const Cell offset : {Cell{0, 1, 0}, Cell{0, -1, 0}, Cell{0, 0, 1}, Cell{0, 0, -1}}) {
                const Cell neighbor{contact.layer, contact.x + offset.x, contact.y + offset.y};
                if (baked::in_bounds(grid, neighbor.x, neighbor.y))
                    expect(!baked_route::edge_allowed(request, grid, neighbor, contact),
                           "A real pushback cannot be entered even as a goal with event hazards ignored");
            }
        }
    }
    expect(contacts == 36, "All remaining FFV pushbacks retain their native layers");
    expect(falls_b1 == 43 && falls_b2 == 6, "All Istory Falls currents remain distinct from pushbacks");
}

template<class Expect> void check_ff5_flight_landings(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* world = baked::submap_by_map_id(1);
    if (!world) { expect(false, "FFV first world is available"); return; }
    const auto& grid = baked::grids(*world);
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.scenario[37]=flags.scenario[47]=flags.scenario[53]=1;
    flags.scenario[989]=flags.scenario[991]=flags.scenario[992]=1;
    flags.current_map_id=flags.current_area_id=1;
    struct ExitCase { int actor; Cell from, to; };
    const ExitCase exits[]{{73,{1,36,38},{1,36,41}},{1,{1,99,192},{1,226,39}}};
    std::thread worker([&] {
        for (const auto& [actor, from, to] : exits) {
            const auto* entrance=baked_by_entity_id(grid,actor,baked::ObjType::GotoMap,to);
            if (!entrance) { expect(false, "recorded FFV world exit exists"); continue; }
            for (int id : {5,6,7}) {
                const auto* row=baked::transport(id);
                RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
                snapshot.submap=world;snapshot.map_id=snapshot.layer=1;
                snapshot.position=world_of_cell(*world,from);
                snapshot.vehicle={true,id,row->type,{}};
                snapshot.goal={1,to,false,{},0,actor,baked::object_identifier(*entrance)};
                snapshot.goal.moving_flight_directions=true;
                snapshot.kind=TargetKind::Transition;snapshot.locale=L"en";
                const auto started=std::chrono::steady_clock::now();
                const auto result=plan_snapshot(snapshot);
                const auto elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
                const auto landing=planned_landing(result);
                std::printf("FFV flight %d to (%d,%d): %.3f ms, %d steps, landing %d,%d\n",
                            id,to.x,to.y,elapsed,result.path.step_count,landing?landing->x:-1,landing?landing->y:-1);
                expect(landing && result.flight_to_landing && result.path.next_map_id==0 &&
                       result.path.walk_phases.back().cells.back()==to &&
                       baked::group_lands(row->landing_group,baked_route::terrain_at(*result.flight_to_landing,grid,landing->x,landing->y)),
                       "FFV airship and flying chocobo keep their own legal direct dismount and selected exit");
                if (id==5 && actor==73) expect(landing==Cell{1,36,40}&&result.path.step_count==3,
                                               "Istory reaches the confirmed grassland landing with a shortest approach");
            }
        }
        const Cell north_of_istory{1,36,38}, park{1,36,40}, istory{1,36,41};
        if (const auto* entrance = baked_by_entity_id(grid, 73, baked::ObjType::GotoMap, istory)) {
            RouteSnapshot occupied(map_state::Resolver(flags,fixture::records));
            occupied.submap = world;
            occupied.map_id = occupied.layer = 1;
            occupied.position = world_of_cell(*world,north_of_istory);
            occupied.vehicle = {true,6,baked::transport(6)->type,{}};
            occupied.vehicles = {{nullptr,baked::transport(7)->type,7,L"Wind Drake",world_of_cell(*world,park)}};
            occupied.goal = {1,istory,false,{},0,73,baked::object_identifier(*entrance)};
            occupied.kind = TargetKind::Transition;
            occupied.locale = L"en";
            const auto result = plan_snapshot(occupied);
            const auto landing = planned_landing(result);
            expect(landing && *landing != park && result.path.walk_phases.back().cells.back() == istory,
                   "the Airship takes a different legal landing and still reaches its entrance when the Wind Drake occupies the preferred cell");
        }

        const Cell airship_at{1,175,143}; // World Map arrival outside Tycoon Meteorite.
        RouteSnapshot board(map_state::Resolver(flags,fixture::records));
        board.submap = world;
        board.map_id = board.layer = 1;
        board.position = world_of_cell(*world, airship_at);
        board.vehicle = {true,1,1,{}};
        board.vehicles = {{nullptr,baked::transport(6)->type,6,L"",board.position}};
        board.vehicle_names[6] = L"Airship";
        board.goal = {1,airship_at,false,{},6};
        board.kind = TargetKind::Spot;
        board.locale = L"en";
        const auto direct = plan_snapshot(board);
        expect(direct.path.success && direct.path.step_count == 0 && direct.path.description == L"board the Airship",
               "a directly selected parked Airship speaks its same-tile Confirm action with no extra movement or turn");
        const Cell bird_at{1,212,209}; // Real Crescent forest arrival after meeting the Black Chocobo.
        board.position = world_of_cell(*world,bird_at);
        board.vehicles = {{nullptr,baked::transport(5)->type,5,L"",board.position}};
        board.vehicle_names[5] = L"Black Chocobo";
        board.goal = {1,bird_at,false,{},5};
        const auto bird = plan_snapshot(board);
        expect(bird.path.success && bird.path.step_count == 0 && bird.path.description == L"board the Black Chocobo" &&
               bird.path.walk_phases.size() == 2 &&
               bird.path.walk_phases.back().vehicle_before == route_progress::VehicleAction::ConfirmBoard &&
               bird.path.walk_phases.back().transportation_id == 5 &&
               bird.path.walk_phases.back().action_cell == bird_at &&
               !bird.path.walk_phases.back().manual_after,
               "directly selecting the parked Black Chocobo publishes a same-tile native boarding phase");
    });
    worker.join();
}

template<class Expect> void check_ff5_parked_bird_shortcut(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* map = baked::submap_by_map_id(19);
    const auto* airship = baked::transport(19);
    const auto* bird = baked::transport(5);
    if (!map || !airship || !bird) { expect(false,"the reported FFV world and vehicles exist"); return; }
    const Cell bird_at{1,210,209};
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.scenario[125] = flags.scenario[139] = flags.scenario[145] = flags.scenario[146] = 1;
    flags.current_map_id = 19;
    std::thread worker([&] {
      for (const Cell origin : {Cell{1,112,102},Cell{1,108,116}}) {
        const bool reachable_on_foot = origin == Cell{1,108,116};
        const Cell airship_at = reachable_on_foot ? origin : Cell{1,111,102};
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.map_id = 19;
        snapshot.submap = map;
        snapshot.layer = 1;
        snapshot.position = world_of_cell(*map,origin);
        snapshot.vehicle = {true,1,1,{}};
        snapshot.locale = L"en";
        snapshot.goal = {19,bird_at,false,{},5};
        snapshot.kind = TargetKind::Spot;
        snapshot.vehicles = {{nullptr,airship->type,19,{},world_of_cell(*map,airship_at)},
                             {nullptr,bird->type,5,{},world_of_cell(*map,bird_at)}};
        snapshot.vehicle_names[19] = L"Airship";
        snapshot.vehicle_names[5] = L"Black Chocobo";
        const auto walking = plan_snapshot(snapshot);
        snapshot.vehicle_shortcuts = true;
        const auto browse = plan_browse_snapshot(snapshot);
        const auto flight = plan_snapshot(snapshot);
        const auto& phases = flight.path.walk_phases;
        const auto land = std::find_if(phases.begin(),phases.end(),[](const auto& p) {
            return p.transportation_id == 19 && p.vehicle_before == route_progress::VehicleAction::ConfirmLand;
        });
        std::printf("FFV bird approach: walk %d/%d, shortcut %d/%d, %zu phases, %ls\n",walking.path.success,
                    walking.path.step_count,flight.path.success,flight.path.step_count,phases.size(),browse.route.reason.c_str());
        for (const auto& phase : phases)
            std::printf("  mode%d action%d cells%zu %ls\n",phase.transportation_id,int(phase.vehicle_before),
                        phase.cells.size(),phase.action_before.c_str());
        const bool saves_walk = !reachable_on_foot || (walking.path.success && flight.path.step_count < walking.path.step_count);
        expect(saves_walk && flight.path.success &&
               land != phases.end() && land->action_cell && *land->action_cell != bird_at &&
               !phases.empty() && phases.back().transportation_id == 5 &&
               phases.back().vehicle_before == route_progress::VehicleAction::ConfirmBoard &&
               browse.route.reason.find(L"board the Airship") != std::wstring::npos,
               "walking to the selected Black Chocobo compares the nearby owned airship, lands clear of the bird, and ends with native Confirm");
        snapshot.position = world_of_cell(*map,airship_at);
        snapshot.vehicle = {true,19,airship->type,{}};
        const auto mounted = plan_snapshot(snapshot);
        const auto& mounted_phases = mounted.path.walk_phases;
        expect(mounted.path.success && std::any_of(mounted_phases.begin(),mounted_phases.end(),[&](const auto& p) {
                   return p.vehicle_before == route_progress::VehicleAction::ConfirmLand && p.action_cell && *p.action_cell != bird_at;
               }) && mounted_phases.back().transportation_id == 5 &&
               mounted_phases.back().vehicle_before == route_progress::VehicleAction::ConfirmBoard,
               "an airborne player also lands before reaching the selected Black Chocobo");
      }
    });
    worker.join();
}

template<class Expect> void check_ff5_merged_flight_autowalk(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    using ffpr::fieldnav::autowalk::Route;
    using ffpr::fieldnav::autowalk::Result;
    const auto* world = baked::submap_by_map_id(19);
    if (!world) { expect(false,"FFV merged world is available"); return; }
    const auto& grid = baked::grids(*world);
    const auto* airship = baked::transport(7);
    map_state::Flags flags;
    flags.scenario.fill(0);
    for (const int bit : {125,127,137,139,987,988,999}) flags.scenario[bit] = 1;
    flags.current_map_id = 19;
    flags.current_area_id = 1;
    std::ifstream records("data/ff5/mapstate.json",std::ios::binary);
    json::Value map_state;
    if (!airship || !json::parse(std::string(std::istreambuf_iterator<char>(records),{}),map_state)) {
        expect(false,"merged FFV airship and map state are available");return;
    }
    struct Trip { Cell from,to; };
    constexpr Trip trips[]{{{1,130,88},{1,216,201}},{{1,130,96},{1,58,196}},
                            {{1,158,54},{1,219,77}},{{1,113,102},{1,216,201}}};
    for (const auto& [from,to] : trips) {
        const auto entrance=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& actor) {
            return actor.type==baked::ObjType::GotoMap&&actor.contains(to.x,to.y);
        });
        if (entrance==grid.objects.end()) {expect(false,"reported FFV destination entrance exists");continue;}
        RouteSnapshot snapshot(map_state::Resolver(flags,map_state));
        snapshot.submap=world;snapshot.map_id=19;snapshot.layer=1;snapshot.locale=L"en";
        snapshot.position=world_of_cell(*world,from);
        snapshot.vehicle={true,airship->id,airship->type,{}};
        snapshot.goal={19,to,false,{},0,entrance->entity_id(),baked::object_identifier(*entrance)};
        snapshot.kind=TargetKind::Transition;
        Planned plan;
        std::thread worker([&]{ plan=plan_snapshot(snapshot); });worker.join();
        const auto& p=plan.path;
        expect(p.success&&p.step_count >= (to.x==219?79:172) && p.walk_phases.size()==2,
               "the production airship route keeps the full flight and landing");
        if(!p.success||p.walk_phases.size()!=2)continue;
        fixture::current_map=19;fixture::captured_map_state=flags;fixture::observed_vehicle=snapshot.vehicle;
        fixture::capture_ready=fixture::probe_walk_edge=true;
        const auto previous_checks=fixture::walk_edge_queries;
        Route route;
        route.set(p.walk_phases,p.map_width,p.map_height,p.wraps,p.loop_axes,true);
        const auto& flight=p.walk_phases.front();
        const auto first_step=route.next(from);
        std::printf("FFV merged flight %d,%d toward %d,%d: %d steps, first %d,%d, terrain %d\n",
            from.x,from.y,to.x,to.y,p.step_count,first_step.next.x,first_step.next.y,
            baked::attribute(grid,first_step.next.x,first_step.next.y));
        for(size_t i=1;i<flight.cells.size();++i) {
            const auto at=flight.cells[i-1];
            fixture::current_position=world_of_cell(*world,at);
            const auto step=route.next(at);
            if(step.result!=Result::Move||step.next!=flight.cells[i]||
                !walk_edge(nullptr,reinterpret_cast<void*>(1),at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id)) {
                std::printf("Rejected flight edge %zu: (%d,%d) to (%d,%d), move %d\n",i,at.x,at.y,step.next.x,step.next.y,int(step.result));
                expect(false,"Autowalk accepts each adjacent native flight step without a total-distance limit");
                break;
            }
        }
        expect(fixture::walk_edge_queries==previous_checks+flight.cells.size()-1,
               "each airborne FFV movement retains the native position check");
        fixture::walk_edge_allowed=false;
        expect(!walk_edge(nullptr,reinterpret_cast<void*>(1),from,first_step.next,false) &&
               fixture::walk_edge_queries==previous_checks+flight.cells.size(),"an airborne movement still honors a native veto");
        fixture::walk_edge_allowed=true;
        fixture::capture_ready=fixture::probe_walk_edge=false;fixture::current_map=0;fixture::observed_vehicle={};
    }

    const Cell tower{1,186,88};
    const auto phoenix = std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& actor) {
        return actor.type==baked::ObjType::GotoMap&&actor.contains(tower.x,tower.y);
    });
    if (phoenix==grid.objects.end()) {expect(false,"Phoenix Tower's native map entrance exists");return;}
    std::thread worker([&] {
        RouteSnapshot site(map_state::Resolver(flags,map_state));
        site.submap=world;site.map_id=19;site.layer=1;site.locale=L"en";
        site.position=world_of_cell(*world,{1,165,76});
        site.goal={19,tower,false,{},0,phoenix->entity_id(),baked::object_identifier(*phoenix)};
        site.kind=TargetKind::Transition;
        site.vehicle={true,airship->id,airship->type,{}};
        expect(!plan_snapshot(site).path.success,"the airship cannot land with a walking connection to Phoenix Tower");
        const auto* bird=baked::transport(5);
        if(!bird){expect(false,"the Black Chocobo is present");return;}
        site.vehicle={true,bird->id,bird->type,{}};
        site.active={};site.pending={};
        const auto via_forest=plan_snapshot(site);
        const auto landing=planned_landing(via_forest);
        expect(via_forest.path.success&&landing&&!via_forest.path.walk_phases.back().cells.empty()&&
               via_forest.path.walk_phases.back().cells.back()==tower&&
               baked::group_lands(bird->landing_group,baked::attribute(grid,landing->x,landing->y)),
               "the Black Chocobo lands in the reachable forest and the party walks to Phoenix Tower");

        const auto* first_floor=baked::submap_by_map_id(phoenix->a);
        const auto* second_floor=baked::submap_by_map_id(496);
        if (!first_floor || !second_floor) {expect(false,"Phoenix Tower's first two floors exist");return;}
        const auto check_local=[&](const baked::Submap& floor,int arrival,int actor_id,TargetKind kind) {
            auto local_flags=flags;
            local_flags.current_map_id=floor.first_map_id;
            local_flags.current_area_id=72;
            RouteSnapshot local(map_state::Resolver(local_flags,map_state));
            const auto* start=point_in(floor,arrival,local.state);
            const auto& objects=baked::grids(floor).objects;
            const auto goal=std::find_if(objects.begin(),objects.end(),[actor_id](const auto& actor) {
                return actor.entity_id()==actor_id;
            });
            if (!start || goal==objects.end()) return false;
            local.map_id=floor.first_map_id;local.submap=&floor;local.layer=start->layer;
            local.position=world_of_cell(floor,{start->layer,start->tx,start->ty});
            local.locale=L"en";local.kind=kind;
            local.goal={local.map_id,{goal->layer,goal->tx,goal->ty},false,{},0,actor_id,baked::object_identifier(*goal)};
            const auto path=plan_snapshot(local).path;
            if (!path.success || path.walk_phases.empty() || path.walk_phases.back().cells.empty()) return false;
            const auto end=path.walk_phases.back().cells.back();
            return kind==TargetKind::Interact ? end.layer==goal->layer &&
                std::abs(end.x-goal->tx)+std::abs(end.y-goal->ty)==1 : end==local.goal.cell;
        };
        expect(phoenix->a==495 && phoenix->b==1 && check_local(*first_floor,phoenix->b,1,TargetKind::Transition),
               "the native Phoenix Tower arrival can reach the return door on foot");
        expect(check_local(*first_floor,phoenix->b,6,TargetKind::Interact),
               "the native first-floor arrival has a walkable interaction approach to the stair control");
        expect(check_local(*second_floor,1,2,TargetKind::Transition),
               "the second floor's native arrival reaches its own upward stair contact");
    });
    worker.join();
}

template<class Expect> void check_ff5_rift_autowalk(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* world=baked::submap_by_map_id(19);
    const auto* scene=baked::submap_by_map_id(601);
    if (!world || !scene) { expect(false,"the Rift flight and first scene maps are available"); return; }
    const auto& grid=baked::grids(*world);
    map_state::Flags flags;
    flags.scenario.fill(0);
    for (int bit : {125,127,137,139}) flags.scenario[bit]=1;
    flags.current_map_id=19;flags.current_area_id=1;
    // Nearest whole tile to the bearings in the failed owner log.
    const Cell start{1,151,82};
    std::vector<PathInfo> paths;
    std::thread worker([&] {
        for (const auto& contact : grid.objects) {
            if (contact.type != baked::ObjType::Event || !air_transitions::rift_entry(5,19,contact)) continue;
            const Cell at{contact.layer,contact.tx,contact.ty};
            const auto raw=baked::object_identifier(contact);
            RouteSnapshot request(map_state::Resolver(flags,fixture::records));
            request.map_id=19;request.submap=world;request.layer=start.layer;request.locale=L"en";
            request.position=world_of_cell(*world,start);
            request.vehicle={true,19,baked::transport(19)->type,{}};
            request.goal={19,at,false,{},0,contact.entity_id(),raw};
            request.kind=navigation_target_kind(Kind::Event,Category::Events);
            auto plan=plan_snapshot(request);
            expect(plan.kind==TargetKind::AirshipTransition && plan.path.success && plan.path.walk_phases.size()==1 &&
                   plan.path.walk_phases.back().transportation_id==19,
                   "a selected Rift Events row produces one airborne phase on the upgraded Airship");
            const auto* warp=baked_by_entity_id(grid,contact.entity_id(),baked::ObjType::Warp,at,raw);
            expect(air_transitions::rift_flight_contact(5,19,19,at.x,at.y) && warp && warp->a==601 &&
                   point_in(*scene,warp->b,request.state),"each endpoint has its native entry into the first Rift scene");
            if (plan.path.success && plan.path.walk_phases.size()==1) paths.push_back(std::move(plan.path));
        }
        const auto* target=baked_by_entity_id(grid,761,baked::ObjType::Event,{1,182,135});
        if (!target) { expect(false,"the logged Rift contact exists"); return; }
        for (const auto [vehicle, released, works] : std::array<std::tuple<int,bool,bool>,4>{{
            {7,true,true},{5,true,false},{1,true,false},{19,false,false}}}) {
            auto state=flags;state.scenario[139]=released;
            RouteSnapshot request(map_state::Resolver(state,fixture::records));
            request.map_id=19;request.submap=world;request.layer=1;request.locale=L"en";
            request.position=world_of_cell(*world,start);
            request.vehicle={true,vehicle,baked::transport(vehicle)->type,{}};
            request.goal={19,{1,182,135},false,{},0,761,baked::object_identifier(*target)};
            request.kind=TargetKind::Infer;
            expect(plan_snapshot(request).path.success==works,"Rift flight respects the exact aircraft and native progression gate");
        }
        for (const auto [map,actor,arrival,exit_map,exit_point] : std::array<std::tuple<int,int,int,int,int>,3>{{
            {606,6,3,19,27},{622,63,3,29,43},{624,63,3,29,44}}}) {
            const auto* room=baked::submap_by_map_id(map);
            const auto* outside=baked::submap_by_map_id(exit_map);
            if (!room || !outside) { expect(false,"the returned vehicle controls have their native maps"); continue; }
            auto state=flags;state.current_map_id=map;
            RouteSnapshot request(map_state::Resolver(state,fixture::records));
            const auto cell=map==606 ? Cell{1,13,5} : Cell{1,7,10};
            const auto& local=baked::grids(*room);
            const auto* from=point_in(*room,arrival,request.state);
            const auto* control=baked_by_entity_id(local,actor,baked::ObjType::Entity,cell);
            const auto* transfer=baked_by_entity_id(local,actor,baked::ObjType::Warp,cell);
            if (!from || !control || !transfer) { expect(false,"the vehicle control and arrival exist"); continue; }
            expect(transfer->a==exit_map && transfer->b==exit_point && point_in(*outside,exit_point,request.state),
                   "each vehicle control uses its native return landing");
            request.map_id=map;request.submap=room;request.layer=from->layer;request.locale=L"en";
            request.position=world_of_cell(*room,{from->layer,from->tx,from->ty});
            request.goal={map,cell,false,{},0,actor,baked::object_identifier(*control)};
            request.goal.object_type=static_cast<int>(control->type);
            request.kind=navigation_target_kind(Kind::Event,Category::Vehicles);
            const auto path=plan_snapshot(request).path;
            expect(path.success && !path.walk_phases.empty() && path.walk_phases.back().arrival_interaction &&
                   path.walk_phases.back().arrival_interaction->entity_id==actor,
                   "the Airship and both Submarines route to their own native Confirm interaction");
        }
    });
    worker.join();
    expect(paths.size()==16,"all sixteen visible contacts route to the Rift");
    if (paths.empty()) return;
    const auto& path=paths.front();
    const auto& cells=path.walk_phases.front().cells;
    if (cells.size()<2) { expect(false,"the logged approach includes actual flight movement"); return; }
    const auto end=cells.back();
    expect(std::all_of(paths.begin(),paths.end(),[&](const auto& option) {
        return option.walk_phases.front().cells==cells;
    }),"inner and outer rows reach the same first native contact");
    expect(air_transitions::rift_flight_contact(5,19,19,end.x,end.y) &&
        std::none_of(cells.begin(),std::prev(cells.end()),[](const auto& cell) {
            return air_transitions::rift_flight_contact(5,19,19,cell.x,cell.y);
        }),"the first Rift tile is the final movement edge");

    fixture::current_map=19;fixture::capture_ready=fixture::probe_walk_edge=true;
    fixture::observed_vehicle={true,19,baked::transport(19)->type,{}};
    ffpr::fieldnav::autowalk::Route route;
    route.set(path.walk_phases,path.map_width,path.map_height,path.wraps,path.loop_axes,true);
    bool follows=true;
    auto* player=reinterpret_cast<void*>(1);
    for (size_t i=1; i<cells.size() && follows; ++i) {
        const auto& at=cells[i-1];
        fixture::current_position=world_of_cell(*world,at);
        const auto step=route.next(at);
        follows=step.result==ffpr::fieldnav::autowalk::Result::Move && step.next==cells[i] &&
            walk_edge(nullptr,player,at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id);
    }
    expect(follows,"each planned Rift step passes Autowalk's real movement edge check");
    const auto& last_approach=cells[cells.size()-2];
    expect(!walk_edge(nullptr,player,last_approach,end,false) &&
           walk_edge(nullptr,player,last_approach,end,true),"Autowalk enters a Rift tile only as its final step");
    fixture::walk_edge_allowed=false;
    expect(!walk_edge(nullptr,player,last_approach,end,true),"the native collision query can still veto the Rift edge");
    fixture::walk_edge_allowed=true;
    fixture::capture_ready=fixture::probe_walk_edge=false;fixture::current_map=0;fixture::observed_vehicle={};
}

template<class Expect> void check_ff5_rift_desert_walk(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* room=baked::submap_by_map_id(525);
    if (!room) { expect(false,"the Rift desert is available"); return; }
    const auto& grid=baked::grids(*room);
    const Cell end{1,53,14};
    const auto* event=baked_by_entity_id(grid,10,baked::ObjType::Event,end);
    if (!event) { expect(false,"the native Rift greeting is available"); return; }
    std::ifstream state_source("data/ff5/mapstate.json",std::ios::binary);
    json::Value records;
    if (!json::parse(std::string(std::istreambuf_iterator<char>(state_source),{}),records)) {
        expect(false,"the desert's native group predicates load");
        return;
    }
    map_state::Flags flags;
    flags.scenario.fill(0);
    for (int bit : {125,137,139,153}) flags.scenario[bit]=1;
    flags.current_map_id=525;flags.current_area_id=74;
    const auto sand = [&](Cell cell) { return baked::current_bits(grid,cell.layer,cell.x,cell.y)&15; };
    expect(sand({1,16,24})==1 && sand({1,28,15})==4 && sand({1,27,15})==1,
           "the native sand includes both reported pushbacks and the adjacent northbound lane");
    std::vector<PathInfo> paths;
    std::vector<Cell> starts{{1,11,15},{1,16,19},{1,16,23},{1,24,24},{1,28,16},{1,28,19},{1,28,15}};
    std::thread worker([&] {
        for (size_t index=0; index<starts.size(); ++index) {
            const auto start=starts[index];
            RouteSnapshot request(map_state::Resolver(flags,records));
            request.map_id=525;request.submap=room;request.layer=start.layer;request.locale=L"en";
            request.position=world_of_cell(*room,start);
            request.vehicle={true,1,1,{}};
            request.goal={525,end,false,{},0,10,baked::object_identifier(*event)};
            request.kind=navigation_target_kind(Kind::Event,Category::Events);
            NativeObstacle observed;
            observed.type=static_cast<int>(event->type);observed.id=event->entity_id();
            observed.cell=end;observed.raw_name=request.goal.raw_name;observed.trigger=true;
            request.obstacles.push_back(std::move(observed));
            auto plan=plan_snapshot(request);
            if (!plan.path.success || plan.path.walk_phases.size()!=1 || plan.path.walk_phases.front().manual_after)
                std::printf("FFV desert from (%d,%d): success %d, phases %zu, %ls / %ls\n",
                    start.x,start.y,plan.path.success,plan.path.walk_phases.size(),plan.path.reason.c_str(),plan.path.error.c_str());
            expect(plan.path.success && plan.path.walk_phases.size()==1 && !plan.path.walk_phases.front().manual_after,
                   "the normal scene event route needs only native walking");
            if (!plan.path.success || plan.path.walk_phases.size()!=1) continue;
            const auto& cells=plan.path.walk_phases.front().cells;
            expect(!cells.empty() && cells.front()==start && cells.back()==end,
                   "the route reaches the exact greeting from the observed start");
            if (start==Cell{1,28,16})
                expect(cells.size()>1 && cells[1]==Cell{1,27,16},"the 25-step stall goes west into the usable lane");
            for (size_t i=1; i+1<cells.size(); ++i)
                if (sand(cells[i-1]) && !sand(cells[i]) && std::find(starts.begin(),starts.end(),cells[i])==starts.end())
                    starts.push_back(cells[i]);
            paths.push_back(std::move(plan.path));
        }
    });
    worker.join();
    fixture::current_map=525;fixture::capture_ready=fixture::probe_walk_edge=true;
    fixture::observed_vehicle={true,1,1,{}};
    for (const auto& path : paths) {
        ffpr::fieldnav::autowalk::Route route;
        route.set(path.walk_phases,path.map_width,path.map_height,path.wraps,path.loop_axes,true);
        const auto& cells=path.walk_phases.front().cells;
        bool follows=!cells.empty();
        if (!follows) continue;
        fixture::current_position=world_of_cell(*room,cells.front());
        fixture::current_position.x+=3.f;fixture::current_position.y-=5.f;
        for (size_t i=1; i<cells.size() && follows; ++i) {
            const auto at=cell_of(*room,fixture::current_position,1);
            const auto step=route.next(at);
            unity::Vec2 axis{};
            follows=step.result==ffpr::fieldnav::autowalk::Result::Move && step.next==cells[i] &&
                walk_edge(nullptr,reinterpret_cast<void*>(1),at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id,&axis);
            if (!follows) break;
            // FFV's ground key controller rounds position plus 16 times axis.
            // Feed that result back to the next input rather than supplying the next baked cell.
            fixture::current_position.x=std::round(fixture::current_position.x+16.f*axis.x);
            fixture::current_position.y=std::round(fixture::current_position.y+16.f*axis.y);
            const auto expected=world_of_cell(*room,step.next);
            follows=fixture::current_position.x==expected.x && fixture::current_position.y==expected.y &&
                fixture::walk_edge_position.x==expected.x && fixture::walk_edge_position.y==expected.y;
            // Stepping onto sand hands movement to the game. Execute each
            // native forced direction without a second Autowalk input.
            const size_t entry=i;
            while (follows && i+1<cells.size() && sand(cells[i])) {
                auto landing=cells[i];
                const int direction=sand(landing);
                landing.x+=(direction==2)-(direction==8);
                landing.y+=(direction==4)-(direction==1);
                follows=landing==cells[++i];
                fixture::current_position=world_of_cell(*room,landing);
            }
            if (follows && entry!=i && i+1<cells.size()) {
                const auto source=std::find_if(paths.begin(),paths.end(),[&](const auto& rest) {
                    return rest.walk_phases.front().cells.front()==cells[i];
                });
                follows=source!=paths.end(); // the owner can request the next route from this native landing
                auto remaining=path.walk_phases;
                remaining.front().cells.erase(remaining.front().cells.begin(),remaining.front().cells.begin()+i);
                route.set(std::move(remaining),path.map_width,path.map_height,path.wraps,path.loop_axes,true);
            }
        }
        expect(follows && cell_of(*room,fixture::current_position,1)==end &&
               route.next(end).result==ffpr::fieldnav::autowalk::Result::Arrived,
               "normal steps and native sand rides reach the exact scene trigger");
    }
    fixture::capture_ready=fixture::probe_walk_edge=false;fixture::current_map=0;fixture::observed_vehicle={};
}

template<class Expect> void check_ff5_phantom_village_and_boko(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    namespace contacts = field::ff5_merged_world;
    const auto* world = baked::submap_by_map_id(contacts::map);
    const auto* village = baked::submap_by_map_id(contacts::phantom_village);
    const auto* airship = baked::transport(7);
    const auto* boko = baked::transport(9);
    map_state::Flags flags;
    flags.scenario.fill(0);
    for (const int bit : {125,127,137,139,987,988,999}) flags.scenario[bit] = 1;
    flags.current_map_id = contacts::map;
    flags.current_area_id = 1;
    std::ifstream source("data/ff5/mapstate.json",std::ios::binary);
    json::Value records;
    if (!world || !village || !airship || !boko ||
        !json::parse(std::string(std::istreambuf_iterator<char>(source),{}),records)) {
        expect(false,"FFV merged-world contact fixtures load");
        return;
    }
    const auto& grid = baked::grids(*world);
    const auto populate = [&](RouteSnapshot& snapshot, Cell origin, VehicleState vehicle) {
        snapshot.submap=world;
        snapshot.map_id=contacts::map;
        snapshot.layer=1;
        snapshot.locale=L"en";
        snapshot.position=world_of_cell(*world,origin);
        snapshot.vehicle=vehicle;
    };
    const auto foot_trigger = [](int id, Cell at, std::wstring raw) {
        NativeObstacle observed;
        observed.cell={-1,at.x,at.y};
        observed.type=int(baked::ObjType::Event);
        observed.id=id;
        observed.raw_name=std::move(raw);
        observed.trigger=true;
        observed.transportation_restricted=true;
        observed.transportation_ids=baked_route::transportation_bit(1);
        return observed;
    };
    const Cell quelb_start{1,83,148}, quelb_entrance{1,83,147}, parked_airship{1,113,102};
    Planned boko_plan;
    Planned phoenix_boarded;
    std::thread worker([&] {
        for (const auto& layout : contacts::village_layouts) {
            std::vector<NativeObstacle> observed;
            std::vector<ExitTarget> targets;
            for (size_t i=0;i<layout.size();++i) {
                const Cell cell{1,layout[i],232+int(i)};
                const int id=contacts::village_actors[i];
                const auto* exit=baked::world_exit_at(grid,id,std::wstring(contacts::village_identifier),cell.x,cell.y);
                expect(exit && exit->a==contacts::phantom_village && exit->b==1,
                       "each actual Phantom Village actor is recognized as the same map exit at its current coordinates");
                observed.push_back(foot_trigger(id,cell,std::wstring(contacts::village_identifier)));
                targets.push_back({world_of_cell(*world,cell),contacts::map,contacts::phantom_village,cell});
            }
            for (const bool flying : {false,true}) {
                const auto vehicle=flying?VehicleState{true,airship->id,airship->type,{}}:VehicleState{};
                ExitSnapshot capture(true,map_state::Resolver(flags,records));
                populate(capture.route,flying?parked_airship:Cell{1,172,230},vehicle);
                capture.route.obstacles=observed;
                const auto distances=exit_distances(capture,targets,{});
                const auto closest=std::min_element(distances.begin(),distances.end(),[](int a,int b) {
                    return a>=0 && (b<0 || a<b);
                });
                const bool listed=closest!=distances.end() && *closest>=0;
                expect(listed,"Phantom Village remains in Map Exits in every layout, including aboard the airship");
                if (!listed) continue;
                const auto index=static_cast<size_t>(closest-distances.begin());
                auto& snapshot=capture.route;
                snapshot.goal={contacts::map,targets[index].cell,false,{},0,observed[index].id,observed[index].raw_name};
                snapshot.kind=TargetKind::Transition;
                const auto planned=plan_snapshot(snapshot);
                const auto& p=planned.path;
                const bool arrival=p.success && !p.event_on_route && !p.walk_phases.empty() &&
                    !p.walk_phases.back().cells.empty() && p.walk_phases.back().cells.back()==targets[index].cell &&
                    (!flying || (planned_landing(planned) && p.walk_phases.back().movement_transportation_id==0));
                expect(arrival,"Phantom Village directions reach the listed foot trigger after any required landing");
                if (!arrival)
                    std::printf("Village: layout %d/%d/%d from %s, contact %d,%d, success %d phases %zu / %ls %ls\n",
                        layout[0],layout[1],layout[2],flying?"airship":"foot",targets[index].cell.x,targets[index].cell.y,
                        p.success,p.walk_phases.size(),p.reason.c_str(),p.error.c_str());
            }
        }
        const Cell tower{1,186,88}, reported_origin{1,205,200};
        const MapGoal phoenix{contacts::map,tower,false,{},0,64,L"10:フェニックスの塔"};
        const auto* flying_bird = baked::transport(5);
        RouteSnapshot flight(map_state::Resolver(flags,records));
        populate(flight,reported_origin,{true,airship->id,airship->type,{}});
        flight.goal=phoenix;
        flight.kind=TargetKind::Transition;
        const auto& layout=contacts::village_layouts.back();
        for (size_t i=0;i<layout.size();++i)
            flight.obstacles.push_back(foot_trigger(contacts::village_actors[i],{1,layout[i],232+int(i)},
                                                    std::wstring(contacts::village_identifier)));
        const auto to_village=plan_snapshot(flight);
        const auto& first=to_village.path;
        const bool through_village=first.success && first.next_map_id==contacts::phantom_village &&
            planned_landing(to_village) && to_village.pending.valid &&
            to_village.pending.goal.cell==tower && to_village.pending.incoming_transition;
        expect(through_village,"Phoenix Tower from the reported airship position directs the player to the live Phantom Village entrance");
        if (through_village) {
            auto pending=to_village.pending;
            auto arrival=*pending.incoming_transition;
            bool boards=false;
            // The east entrance and western paddock are separated by the
            // village's buildings. Replay each actual doorway on the route.
            std::set<std::tuple<int,int,int,int>> entered;
            for (int leg=0;leg<12 && arrival.destination>=177 && arrival.destination<=186;++leg) {
                const auto* room=baked::submap_by_map_id(arrival.destination);
                if (!room || !entered.emplace(arrival.destination,arrival.arrival.layer,
                                              arrival.arrival.x,arrival.arrival.y).second) break;
                auto town_flags=flags;
                town_flags.current_map_id=arrival.destination;
                town_flags.current_area_id=73;
                RouteSnapshot town(map_state::Resolver(town_flags,records));
                town.submap=room;
                town.map_id=arrival.destination;
                town.locale=L"en";
                town.layer=arrival.arrival.layer;
                town.position=world_of_cell(*room,arrival.arrival);
                town.goal=phoenix;
                town.kind=TargetKind::Transition;
                town.pending=pending;
                for (const auto& object:baked::grids(*room).objects) {
                    if (!town.state.active(*room,object)) continue;
                    const auto pose=town.state.effective(*room,object);
                    NativeObstacle actor;
                    actor.id=object.entity_id();
                    actor.type=int(object.type);
                    actor.cell={pose.layer,pose.tx,pose.ty};
                    actor.raw_name=baked::object_identifier(object);
                    actor.npc=object.type==baked::ObjType::NPC || object.type==baked::ObjType::ShopNPC;
                    actor.trigger=baked_route::step_event(object);
                    actor.collider=object.type==baked::ObjType::CollisionEntity;
                    actor.collision=object.a;
                    town.obstacles.push_back(std::move(actor));
                }
                const auto bird_route=plan_snapshot(town);
                const auto& bird_path=bird_route.path;
                std::printf("Phoenix from Village %d/L%d,%d,%d: success %d next %d phases %zu / %ls %ls\n",
                    arrival.destination,arrival.arrival.layer,arrival.arrival.x,arrival.arrival.y,
                    bird_path.success,bird_path.next_map_id,bird_path.walk_phases.size(),
                    bird_path.reason.c_str(),bird_path.error.c_str());
                if (!bird_path.success || bird_path.walk_phases.empty() || !bird_route.pending.valid ||
                    bird_route.pending.goal.cell!=tower) break;
                pending=bird_route.pending;
                if (bird_path.next_map_id==contacts::map) {
                    const auto& end=bird_path.walk_phases.back();
                    boards=end.field_action_script==L"sc_e_0277" && end.arrival_interaction &&
                        end.arrival_interaction->entity_id==80 && end.arrival_interaction->continue_route;
                    break;
                }
                if (!pending.incoming_transition || pending.incoming_transition->destination!=bird_path.next_map_id) break;
                arrival=*pending.incoming_transition;
            }
            expect(boards,"after the actual village arrival the retained destination directs the player to the real Black Chocobo interaction");
            if (boards && flying_bird) {
                auto released=flags;
                released.scenario[256+21]=1;
                RouteSnapshot mounted(map_state::Resolver(released,records));
                populate(mounted,{1,173,234},{true,flying_bird->id,flying_bird->type,{}});
                mounted.goal=phoenix;
                mounted.kind=TargetKind::Transition;
                mounted.pending=pending;
                phoenix_boarded=plan_snapshot(mounted);
                const auto landing=planned_landing(phoenix_boarded);
                const auto& path=phoenix_boarded.path;
                expect(path.success && landing && !path.walk_phases.empty() &&
                       !path.walk_phases.back().cells.empty() && path.walk_phases.back().cells.back()==tower &&
                       baked::group_lands(flying_bird->landing_group,baked::attribute(grid,landing->x,landing->y)),
                       "the native boarding scene resumes Phoenix Tower and lands the Black Chocobo in the connected forest");
            }
        }
        if (flying_bird) {
            auto released=flags;
            released.scenario[256+21]=1;
            RouteSnapshot parked(map_state::Resolver(released,records));
            populate(parked,reported_origin,{true,airship->id,airship->type,{}});
            parked.goal=phoenix;
            parked.kind=TargetKind::Transition;
            parked.vehicles.push_back({nullptr,flying_bird->type,flying_bird->id,{},world_of_cell(*world,{1,172,230})});
            const auto route=plan_snapshot(parked);
            const auto& phases=route.path.walk_phases;
            expect(route.path.success && !route.path.next_map_id && phases.size()>=3 &&
                   std::any_of(phases.begin(),phases.end(),[](const auto& phase) {
                       return phase.vehicle_before==route_progress::VehicleAction::ConfirmBoard && phase.transportation_id==5;
                   }) &&
                   !phases.back().cells.empty() && phases.back().cells.back()==tower,
                   "the airship can transfer to an observed parked Black Chocobo without revisiting the village");
        }
        RouteSnapshot snapshot(map_state::Resolver(flags,records));
        populate(snapshot,quelb_start,{true,boko->id,boko->type,{}});
        snapshot.obstacles.push_back(foot_trigger(91,quelb_entrance,L"19:ケルプの村"));
        snapshot.goal={contacts::map,parked_airship};
        snapshot.kind=TargetKind::Spot;
        boko_plan=plan_snapshot(snapshot);
    });
    worker.join();
    if (phoenix_boarded.path.success && !phoenix_boarded.path.walk_phases.empty()) {
        const auto* flying_bird=baked::transport(5);
        fixture::current_map=contacts::map;
        fixture::captured_map_state=flags;
        fixture::captured_map_state.scenario[256+21]=1;
        fixture::observed_vehicle={true,flying_bird->id,flying_bird->type,{}};
        fixture::capture_ready=fixture::probe_walk_edge=true;
        ffpr::fieldnav::autowalk::Route route;
        const auto& p=phoenix_boarded.path;
        route.set(p.walk_phases,p.map_width,p.map_height,p.wraps,p.loop_axes,true);
        const auto& flight=p.walk_phases.front();
        bool follows=flight.cells.size()>1;
        for (size_t i=1;i<flight.cells.size();++i) {
            const auto at=flight.cells[i-1];
            fixture::current_position=world_of_cell(*world,at);
            const auto step=route.next(at);
            follows=step.result==ffpr::fieldnav::autowalk::Result::Move && step.next==flight.cells[i] &&
                walk_edge(nullptr,reinterpret_cast<void*>(1),at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id);
            if (!follows) {
                std::printf("Rejected Black Chocobo flight edge (%d,%d) to (%d,%d)\n",at.x,at.y,step.next.x,step.next.y);
                break;
            }
        }
        expect(follows,"the Black Chocobo flight from Phantom Village passes every Autowalk edge check");
        fixture::capture_ready=fixture::probe_walk_edge=false;
        fixture::current_map=0;
        fixture::observed_vehicle={};
    }
    expect(!baked::world_exit_at(grid,110,std::wstring(contacts::village_identifier),175,232),
           "an unreviewed actor pose cannot create a Phantom Village exit");
    const auto& phases=boko_plan.path.walk_phases;
    const bool mounted=boko_plan.path.success && phases.size()==1 && phases.front().cells.size()>2 &&
        phases.front().cells[1]==quelb_entrance && phases.front().cells.back()==parked_airship;
    expect(mounted,"the reported route north of Quelb continues from the logged tile while mounted on Boko");
    if (!mounted) return;
    fixture::current_map=contacts::map;
    fixture::captured_map_state=flags;
    fixture::observed_vehicle={true,boko->id,boko->type,{}};
    fixture::capture_ready=fixture::probe_walk_edge=true;
    ffpr::fieldnav::autowalk::Route route;
    const auto& p=boko_plan.path;
    route.set(phases,p.map_width,p.map_height,p.wraps,p.loop_axes,true);
    bool complete=true;
    for (size_t i=1;i<phases.front().cells.size();++i) {
        const auto at=phases.front().cells[i-1];
        fixture::current_position=world_of_cell(*world,at);
        const auto step=route.next(at);
        complete=step.result==ffpr::fieldnav::autowalk::Result::Move && step.next==phases.front().cells[i] &&
            walk_edge(nullptr,reinterpret_cast<void*>(1),at,step.next,step.goal_edge,step.vehicle_action,step.transportation_id);
        if (!complete) {
            std::printf("Rejected Boko edge %zu: (%d,%d) to (%d,%d)\n",i,at.x,at.y,step.next.x,step.next.y);
            break;
        }
    }
    expect(complete,"every step of the reported mounted route passes Autowalk's native edge check");
    fixture::capture_ready=fixture::probe_walk_edge=false;
    fixture::current_map=0;
    fixture::observed_vehicle={};
}

template<class Expect> void check_ff5_ronka_landing_event(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    using namespace filter_worker;
    const auto* world = baked::submap_by_map_id(ronka_routes::kLandingWorld);
    const auto* aircraft = baked::transport(kFf5PostRonkaAirship);
    if (!world || !aircraft) { expect(false, "FFV temporary airship and world bake load"); return; }
    std::ifstream source("data/ff5/mapstate.json", std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(source), {});
    json::Value records;
    if (!json::parse(bytes, records)) { expect(false, "FFV post-Ronka initializer data loads"); return; }
    std::thread worker([&] {
        map_state::Flags flags;
        flags.current_map_id = flags.current_area_id = ronka_routes::kLandingWorld;
        std::fill_n(flags.scenario.begin(), 429, 0);
        std::fill_n(flags.scenario.begin(), 75, 1);
        flags.scenario[993] = flags.scenario[994] = 1; // Gohn's native terrain after Ronka rises.
        flags.scenario[1023] = 0;
        const VehicleState airborne{true, kFf5PostRonkaAirship, aircraft->type, {}};
        const Cell return_position{1,62,163}, landable{1,59,166};
        const auto populate = [&](RouteSnapshot& snapshot, Cell position, const VehicleState& vehicle) {
            snapshot.submap = world;
            snapshot.map_id = ronka_routes::kLandingWorld;
            snapshot.layer = 1;
            snapshot.position = world_of_cell(*world, position);
            snapshot.vehicle = vehicle;
            snapshot.locale = L"en";
        };
        const auto input_at = [&](Cell position, const VehicleState& vehicle, bool reachable_only) {
            FilterInput input;
            input.current_map = ronka_routes::kLandingWorld;
            input.world = true;
            input.reachable_only = reachable_only;
            input.navigation = std::make_shared<ExitSnapshot>(false, map_state::Resolver(flags,records));
            populate(input.navigation->route, position, vehicle);
            auto& hangar = input.rows.emplace_back();
            hangar.category = Category::Events;
            hangar.name = L"Catapult Hangar";
            return input;
        };
        MapGoal goal;
        for (bool reachable_only : {false, true}) {
            auto input = input_at(return_position, airborne, reachable_only);
            const auto started = std::chrono::steady_clock::now();
            const auto rows = build_categories(input);
            const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
            std::printf("FFV post-Ronka landing Events at (%d,%d), reachable %d, steps %d, cell (%d,%d): %.3f ms\n",
                        return_position.x, return_position.y, reachable_only,
                        rows.story_target ? rows.story_target->distance : -1,
                        rows.story_target ? rows.story_target->goal.cell.x : -1,
                        rows.story_target ? rows.story_target->goal.cell.y : -1, elapsed);
            expect(rows.story_target && rows.story_target->name == L"Land the airship" &&
                   rows.story_target->goal.cell == Cell{1,59,163} && rows.story_target->distance == 3 &&
                   rows.views[static_cast<size_t>(Category::Events)].order == std::vector<size_t>{0,1} &&
                   rows.views[static_cast<size_t>(Category::MapExits)].order.empty(),
                   "Land the airship is one usable Events row beside Catapult Hangar in both filter modes");
            if (rows.story_target) goal = rows.story_target->goal;
        }
        if (goal.raw_name.empty()) return;
        RouteSnapshot directions(map_state::Resolver(flags,records));
        populate(directions, return_position, airborne);
        directions.goal = goal;
        directions.kind = TargetKind::AirshipTransition;
        const auto from_sea = plan_snapshot(directions).path;
        expect(from_sea.success && from_sea.description == L"3 West, land" &&
               from_sea.walk_phases.size() == 1 && from_sea.walk_phases.front().manual_after,
               "The selected Events row follows the same manual native landing as Storyline");

        populate(directions, landable, airborne);
        const auto over_ground = plan_snapshot(directions).path;
        std::printf("FFV post-Ronka Events directions: %ls / %ls\n",
                    from_sea.description.c_str(), over_ground.description.c_str());
        expect(over_ground.success && over_ground.description == L"land" && over_ground.step_count == 0,
               "An existing Events selection replans to immediate landing after the owner moves over legal ground");
        auto moved = input_at(landable, airborne, true);
        moved.selected_has = true;
        moved.selected_map = directions.map_id;
        moved.selected_category = Category::Events;
        moved.selected_entity_id = goal.entity_id;
        moved.selected_raw = goal.raw_name;
        moved.selected_x = goal.cell.x;
        moved.selected_y = goal.cell.y;
        const auto moved_rows = build_categories(moved);
        expect(moved_rows.story_target && moved_rows.story_target->goal.cell == landable &&
               moved_rows.views[static_cast<size_t>(Category::Events)].restored == 1,
               "The single landing event retains selection when the best landing cell moves");

        auto on_foot = input_at(landable, {true,1,1,{}}, false);
        expect(!build_categories(on_foot).story_target, "The event disappears once the player is on foot");
        auto cancelled = input_at(return_position, airborne, false);
        expect(!air_transition_target(*cancelled.navigation, {}, {}, [] { return true; }, true),
               "Cancelled inventory cannot publish a landing marker");
        auto ocean = input_at({1,0,0}, airborne, false);
        const auto started = std::chrono::steady_clock::now();
        const auto ocean_rows = build_categories(ocean);
        const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
        std::printf("FFV post-Ronka landing over open ocean: %d steps, %.3f ms\n",
                    ocean_rows.story_target ? ocean_rows.story_target->distance : -1, elapsed);
        expect(ocean_rows.story_target && ocean_rows.story_target->distance > 4,
               "Flying over open sea still publishes an Events row at proved navigable land");
        flags.scenario[75] = 1;
        auto complete = input_at(landable, airborne, false);
        expect(!build_categories(complete).story_target, "A completed landing scene hides the marker even with a stale vehicle");
        complete.navigation->route.goal = goal;
        complete.navigation->route.kind = TargetKind::AirshipTransition;
        const auto stale = plan_snapshot(complete.navigation->route).path;
        expect(!stale.success && stale.reason == L"Destination is no longer available",
               "Directions reject a retained landing event after it expires");
        flags.scenario[74] = flags.scenario[75] = 0;
        auto early = input_at(return_position, airborne, false);
        expect(!build_categories(early).story_target, "The landing event cannot reveal itself before the Ronka return");
    });
    worker.join();
}

template<class Expect> void check_ff4_lunar_subterrane_exits(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* map = baked::submap_by_map_id(296);
    if (!map) { expect(false, "Missing Lunar Subterrane B1"); return; }
    RouteSnapshot snapshot(map_state::Resolver(map_state::Flags{}, fixture::records));
    snapshot.submap = map;
    snapshot.map_id = 296;
    snapshot.layer = 0;
    snapshot.position = world_of_cell(*map, {0, 22, 19});
    snapshot.kind = TargetKind::Transition;
    snapshot.locale = L"en";
    std::thread worker([&] {
        int reachable_stairs = 0;
        for (const auto& exit : baked::grids(*map).objects) {
            if (exit.type != baked::ObjType::GotoMap || (exit.a != 154 && exit.a != 296)) continue;
            snapshot.goal = {296, {exit.layer, exit.tx, exit.ty}, false, {}, 0, exit.entity_id()};
            const auto directions = plan_snapshot(snapshot).path;
            if (exit.a == 154) expect(directions.success, "The nearby Crystal Palace exit is reachable");
            if (!directions.success) continue;
            if (exit.a == 296) ++reachable_stairs;
            const auto browse = plan_browse_snapshot(snapshot).route;
            expect(browse.direct || browse.same_floor_detour || browse.via_map_id || !browse.reason.empty(),
                   "A reachable Lunar Subterrane exit has a bearing, a floor or a prerequisite");
        }
        expect(reachable_stairs > 0, "The fixture exercises the real same-map stairs on B1");
    });
    worker.join();
}

template<class Expect> void check_ff4_magnetic_cavern(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* world = baked::submap_by_map_id(1);
    const auto* forest = baked::submap_by_map_id(160);
    const auto& exits = baked::grids(*world).objects;
    const auto cave = std::find_if(exits.begin(), exits.end(), [](const auto& object) {
        return object.type == baked::ObjType::GotoMap && object.entity_id() == 63 && object.a == 192;
    });
    expect(forest && cave != exits.end(), "the real Magnetic Cavern and Black Chocobo forest are baked");
    if (!forest || cave == exits.end()) return;

    const MapGoal goal{1, {cave->layer, cave->tx, cave->ty}, false, {}, 0, 63};
    RouteSnapshot snapshot(map_state::Resolver(map_state::Flags{}, fixture::records));
    snapshot.submap = world;
    snapshot.map_id = snapshot.layer = 1;
    snapshot.position = world_of_cell(*world, {1, 158, 186});
    snapshot.vehicle = {true, 9, 8, {}};
    snapshot.goal = goal;
    snapshot.kind = TargetKind::Transition;
    snapshot.locale = L"en";
    std::thread worker([&] {
        const auto falcon = plan_snapshot(snapshot);
        expect(falcon.path.success && falcon.path.next_map_id == 160 && falcon.pending.goal.cell == goal.cell &&
               falcon.pending.incoming_transition && falcon.pending.incoming_transition->entity_id == 82,
               "the Falcon route leads to the forest without losing the cavern destination");
        expect(falcon.path.description.find(L"Black Chocobo") == std::wstring::npos,
               "the Falcon route gives the forest approach without announcing a later NPC");

        snapshot.vehicle = {};
        snapshot.position = world_of_cell(*world, {1, 45, 41});
        const auto on_foot = plan_snapshot(snapshot);
        expect(on_foot.path.success && on_foot.path.next_map_id == 160,
               "a party already walking near the village can reach the mount without a parked vehicle");

        snapshot.submap = forest;
        snapshot.map_id = 160;
        snapshot.vehicle = {};
        snapshot.goal = goal;
        snapshot.pending = {};
        snapshot.obstacles.clear();
        const auto& objects = baked::grids(*forest).objects;
        const auto bird = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
            return object.type == baked::ObjType::NPC && object.entity_id() == 14;
        });
        if (bird == objects.end()) { expect(false, "the forest has the scripted mount NPC"); return; }
        snapshot.layer = bird->layer;
        snapshot.position = world_of_cell(*forest, {bird->layer, bird->tx - 1, bird->ty});
        NativeObstacle actor;
        actor.type = static_cast<int>(baked::ObjType::NPC);
        actor.id = bird->entity_id();
        actor.cell = {bird->layer, bird->tx, bird->ty};
        actor.raw_name = baked::object_identifier(*bird);
        actor.npc = true;
        snapshot.obstacles.push_back(actor);
        const auto inside = plan_snapshot(snapshot);
        expect(inside.path.success && inside.path.next_map_id == 1 && inside.pending.goal.cell == goal.cell &&
               inside.path.walk_phases.back().native_interaction_prompt && inside.path.walk_phases.back().action_after.empty(),
               "the forest route approaches the live mount NPC and retains the cavern");

        const auto departure = std::find_if(exits.begin(), exits.end(), [](const auto& object) {
            return object.type == baked::ObjType::PointIn && object.a == 32;
        });
        if (departure == exits.end()) { expect(false, "the mount script has its surface arrival"); return; }
        snapshot.submap = world;
        snapshot.map_id = snapshot.layer = 1;
        snapshot.position = world_of_cell(*world, {departure->layer, departure->tx, departure->ty});
        snapshot.vehicle = {true, 7, 10, {}};
        snapshot.obstacles.clear();
        const auto mounted = plan_snapshot(snapshot);
        expect(mounted.path.success && !mounted.path.walk_phases.empty() &&
               mounted.path.walk_phases.back().vehicle_before == route_progress::VehicleAction::ConfirmLand &&
               cave->contains(mounted.path.walk_phases.back().cells.back().x, mounted.path.walk_phases.back().cells.back().y),
               "the ridden Black Chocobo leaves the village, lands legally and reaches the cavern");
    });
    worker.join();
}

template<class Expect> void check_ff4_hovercraft_journey(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* map=baked::submap_by_map_id(1);
    const auto& grid=baked::grids(*map);
    const Cell origin{1,158,186}, parked_hover{1,122,44}, destination{1,224,123}; // Adamant Grotto
    RouteSnapshot snapshot(map_state::Resolver(map_state::Flags{},fixture::records));
    snapshot.submap=map;
    snapshot.map_id=1;
    snapshot.layer=1;
    snapshot.position=world_of_cell(*map,origin);
    snapshot.vehicle={true,10,8,{}};
    snapshot.vehicle_shortcuts=true;
    snapshot.locale=L"en";
    snapshot.goal={1,destination,false};
    snapshot.kind=TargetKind::Transition;
    auto set_parked=[&](Cell at){
        VehicleOnMap model;
        model.transportation_id=2;
        model.type=7;
        model.pos=world_of_cell(*map,at);
        snapshot.vehicles={model};
    };
    std::thread worker([&] {
        SnapshotScope scope(snapshot);
        auto request=walk_request(*map,origin);
        world_mode(request);
        request.goals={destination}; request.goals_open=true;
        snapshot.hovercraft_carried=true;
        const auto started=frame::now();
        auto loaded=hovercraft_directions(request);
        std::printf("FFIV loaded hovercraft: %zu phases, %.2f ms offline\n",loaded.size(),(frame::now()-started)*1000);
        expect(loaded.size()>=5,"Attached hovercraft has a complete release, separate parking, boarding and travel route");
        if (loaded.size()<5) return;
        expect(loaded[0].manual_after && loaded[0].movement_transportation_id==10 &&
               loaded[0].action_after==L"Lower the hovercraft.","Lowering stops the first leg aboard the Enterprise");
        const auto released=loaded[0].cells.back();
        const auto park=loaded[1].cells.back();
        expect((std::abs(park.x-released.x)>1 || std::abs(park.y-released.y)>1) &&
               loaded[2].vehicle_before==route_progress::VehicleAction::ConfirmLand &&
               loaded[2].action_cell==std::optional<Cell>(park) && loaded[2].movement_transportation_id==0 &&
               loaded[3].vehicle_before==route_progress::VehicleAction::ConfirmBoard && loaded[3].transportation_id==2 &&
               baked_route::step_direction(loaded[2].cells.back(),released,grid.width,grid.height)>=0,
               "The Enterprise parks outside the pickup range and the party walks back to the hovercraft");
        expect(released!=destination && loaded[3].cells.size()>1 && loaded.back().cells.back()==destination,
               "Adamant Grotto requires a release away from the entrance and a real hovercraft ride before entry");
        const auto prefix=plan_snapshot(snapshot);
        std::printf("FFIV hovercraft main route: success %d next %d legs %zu pending %d, %s %s\n",
                    prefix.path.success,prefix.path.next_map_id,prefix.path.walk_phases.size(),prefix.pending.valid,
                    text::to_utf8(prefix.path.full_description).c_str(),text::to_utf8(prefix.path.reason).c_str());
        expect(prefix.path.success && prefix.path.next_map_id==1 && prefix.pending.goal.cell==destination &&
               !prefix.path.walk_phases.empty() && prefix.path.walk_phases.back().manual_after,
               "The production snapshot publishes only the safe leg up to release and retains the selected entrance");
        const auto entrance=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
            return object.type==baked::ObjType::GotoMap && object.contains(destination.x,destination.y);
        });
        if (entrance!=grid.objects.end()) {
            ExitSnapshot browse(true,snapshot.state);
            browse.route.submap=map;
            browse.route.map_id=1;
            browse.route.layer=1;
            browse.route.position=world_of_cell(*map,origin);
            browse.route.vehicle={true,10,8,{}};
            browse.route.vehicle_shortcuts=true;
            browse.route.hovercraft_carried=true;
            const auto distances=exit_distances(browse,{{world_of_cell(*map,destination),1,entrance->a,destination}},{});
            expect(distances.size()==1 && distances[0]>0,"The with-vehicles list keeps the hovercraft-only entrance");
        } else expect(false,"The replay uses the real surface entrance");

        snapshot.hovercraft_carried=false;
        set_parked(parked_hover);
        auto pickup=hovercraft_directions(request);
        expect(!pickup.empty() && pickup.front().manual_after && pickup.front().cells.back()==parked_hover &&
               pickup.front().action_after==L"Pick up the hovercraft.","A distant parked hovercraft is collected first");
        const Cell logged_release{1,227,127};
        set_parked(logged_release);
        snapshot.position=world_of_cell(*map,logged_release);
        request.start=logged_release;
        auto lowered=hovercraft_directions(request);
        expect(lowered.size()>=4 && std::none_of(lowered.begin(),lowered.end(),[](const Phase& phase){return phase.manual_after;}) &&
               (std::abs(lowered[0].cells.back().x-logged_release.x)>1 ||
                std::abs(lowered[0].cells.back().y-logged_release.y)>1) &&
               lowered[2].movement_transportation_id==2 && lowered[2].cells.size()>1 &&
               lowered.back().cells.back()==destination,
               "The logged release resumes outside the native pickup area and completes the hovercraft leg");

        snapshot.vehicle={true,9,8,{}};
        expect(!prepare_hovercraft_route(request),"The Falcon cannot manufacture an Enterprise carry action");

        set_parked(parked_hover);
        VehicleOnMap carrier;
        carrier.transportation_id=10; carrier.type=8; carrier.pos=world_of_cell(*map,origin);
        snapshot.vehicles.push_back(carrier);
        snapshot.vehicle={true,1,1,{}};
        snapshot.position=world_of_cell(*map,{1,156,186});
        request=walk_request(*map,{1,156,186});
        world_mode(request);
        request.goals={destination};
        auto ground_start=hovercraft_directions(request);
        expect(ground_start.size()>=6 && ground_start[0].movement_transportation_id==0 &&
               ground_start[1].vehicle_before==route_progress::VehicleAction::ConfirmBoard &&
               ground_start[1].transportation_id==10,
               "Starting on foot first walks to and boards the available Enterprise");

        auto no_parking=std::make_shared<baked_route::TransportRules>();
        for (int y=0;y<grid.height;++y) for (int x=0;x<grid.width;++x)
            if (baked::group_lands(9,baked::attribute(grid,x,y)))
                baked_route::add_transport_cell(*no_parking,baked_route::TransportRules::Gate,*map,{1,x,y},
                                                baked_route::transportation_bit(10));
        snapshot.vehicle={true,10,8,{}};
        snapshot.hovercraft_carried=true;
        snapshot.vehicles.clear();
        request.start=origin;
        request.transport_rules=no_parking;
        request.transport_gates=true;
        expect(!prepare_hovercraft_route(request),"Release without a legal separate Enterprise parking place is unavailable");
    });
    worker.join();
}

template<class Expect> void check_ff4_sealed_cavern(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    std::ifstream input("data/ff4/mapstate.json",std::ios::binary);
    const std::string encoded(std::istreambuf_iterator<char>(input),{});
    json::Value records;
    if (!json::parse(encoded,records)) {
        expect(false,"FFIV Sealed Cavern field state loads");
        return;
    }
    struct Destination { int map; int entity; baked::ObjType type; TargetKind kind; };
    const std::array goals{
        Destination{284,38,baked::ObjType::Event,TargetKind::Transition},
        Destination{286,3,baked::ObjType::TreasureBox,TargetKind::Interact},
        Destination{286,4,baked::ObjType::TreasureBox,TargetKind::Interact},
        Destination{287,5,baked::ObjType::SavePoint,TargetKind::Spot},
    };
    const Cell entry{0,14,8}, rope{0,26,10}, arrival{0,26,29};
    for (const auto& dest : goals) {
        const auto* target_map = baked::submap_by_map_id(dest.map);
        const auto& objects = baked::grids(*target_map).objects;
        const auto target = std::find_if(objects.begin(),objects.end(),[&](const auto& object) {
            return object.type == dest.type && object.entity_id() == dest.entity;
        });
        if (target == objects.end()) {
            expect(false,"Native far-side Sealed Cavern destination is present");
            continue;
        }
        const Cell target_cell{target->layer,target->tx,target->ty};
        for (const auto& [map,start] : std::array{
                 std::pair{271,Cell{0,23,11}},
                 std::pair{279,Cell{0,13,7}}, std::pair{282,Cell{0,15,11}},
                 std::pair{284,entry}, std::pair{284,arrival}}) {
            map_state::Flags flags;
            flags.current_map_id = map;
            flags.current_area_id = 46;
            flags.scenario.fill(0);
            // Entering the save room and descending to B2 need their earlier
            // opened Assault Doors. The B3 side room has its own receipt.
            flags.scenario[264]=flags.scenario[266]=flags.scenario[269]=1;
            const auto observation = [&] {
                RouteSnapshot snapshot(map_state::Resolver(flags,records));
                snapshot.map_id = map;
                snapshot.submap = baked::submap_by_map_id(map);
                snapshot.layer = start.layer;
                snapshot.position = world_of_cell(*snapshot.submap,start);
                snapshot.vehicle = {true,1,1,{}};
                snapshot.locale = L"en";
                snapshot.goal = {dest.map,target_cell,dest.kind==TargetKind::Interact,{},0,dest.entity,baked::object_identifier(*target)};
                snapshot.kind = dest.kind;
                for (const auto& object:baked::grids(*snapshot.submap).objects) {
                    if (object.type!=baked::ObjType::Event || !snapshot.state.active(*snapshot.submap,object)) continue;
                    NativeObstacle contact;
                    contact.cell={object.layer,object.tx,object.ty};
                    contact.type=int(object.type);
                    contact.id=object.entity_id();
                    contact.trigger=true;
                    contact.raw_name=baked::object_identifier(object);
                    snapshot.obstacles.push_back(std::move(contact));
                }
                return snapshot;
            };
            Planned result, blocked;
            std::thread worker([&]{
                auto snapshot=observation();
                result = plan_snapshot(snapshot);
                if (map==282 && dest.map==286) {
                    flags.scenario[269]=0;
                    auto locked=observation();
                    blocked=plan_snapshot(locked);
                }
            });
            worker.join();
            std::printf("Sealed Cavern %d (%d,%d) to %d/%d: success %d next %d, %s %s\n",
                        map,start.x,start.y,dest.map,dest.entity,result.path.success,
                        result.path.next_map_id,text::to_utf8(result.path.full_description).c_str(),
                        text::to_utf8(result.path.reason).c_str());
            expect(result.path.success,"Sealed Cavern far-side destination is reachable");
            if (map==282 && dest.map==286)
                expect(!blocked.path.success && blocked.path.reason==L"Story gated",
                       "The rope route keeps the unopened B3 Assault Door restriction");
            if (start == entry && result.path.success) {
                const auto& receipt = result.pending.incoming_transition;
                const auto& phases = result.path.walk_phases;
                expect(result.path.next_map_id==284 && receipt && receipt->arrival==arrival &&
                       !phases.empty() && !phases.back().cells.empty() && phases.back().cells.back()==rope &&
                       result.pending.goal.map_id==dest.map && result.pending.goal.cell==target_cell,
                       "The B3 rope is an intermediate leg and retains the selected destination");
                g_pending=&result.pending;
                expect(note_trap_start(284,rope),"The native script entry marks the same-map crossing");
                record_map_arrival(284,entry);
                expect(result.pending.incoming_transition.has_value(),"The earlier bank cannot complete the crossing");
                record_map_arrival(284,arrival);
                expect(!result.pending.incoming_transition && result.pending.valid &&
                       result.pending.completed_transitions.size()==1,
                       "The opposite bank completes the leg while preserving the destination");
                g_pending=nullptr;
            }
        }
    }
}

template<class Expect> void check_ff4_moon(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const auto* moon = baked::submap_by_map_id(3);
    if (!moon) { expect(false, "FFIV Moon data loads"); return; }
    map_state::Flags flags;
    flags.current_map_id = 3;
    int entrances = 0;
    for (const auto& entrance : baked::grids(*moon).objects) {
        if (entrance.type != baked::ObjType::GotoMap) continue;
        ++entrances;
        const Cell target{1,entrance.tx,entrance.ty};
        const Cell north{1,target.x,target.y-1}, south{1,target.x,target.y+1};
        baked_route::Request walk;
        walk.submap = moon;
        walk.goals = {target};
        expect(!baked_route::direction_allowed(walk,north,target), "Moon entrance blocks the north-side approach");
        expect(baked_route::direction_allowed(walk,south,target), "Moon entrance accepts the south-side approach");

        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.map_id = 3;
        snapshot.submap = moon;
        snapshot.layer = 1;
        snapshot.vehicle = {true,1,1,{}};
        snapshot.locale = L"en";
        snapshot.goal.map_id = 3;
        snapshot.goal.cell = target;
        snapshot.kind = TargetKind::Transition;
        Planned from_south, from_north, from_air;
        std::thread worker([&] {
            snapshot.position = world_of_cell(*moon,south);
            from_south = plan_snapshot(snapshot);
            snapshot.position = world_of_cell(*moon,north);
            from_north = plan_snapshot(snapshot);
            snapshot.position = world_of_cell(*moon,{1,59,11});
            snapshot.vehicle = {true,11,8,{}};
            from_air = plan_snapshot(snapshot);
        });
        worker.join();
        expect(from_south.path.success && from_south.path.step_count == 1,
               "The real Moon entrance is one step north from its open side");
        expect(!from_north.path.success || from_north.path.step_count > 1,
               "The Moon route never publishes the forbidden south step from the opposite side");
        const auto& phases = from_air.path.walk_phases;
        // The other four contacts are on two plateaus with no legal landing.
        // From the logged flight origin, their first leg uses the lower
        // Western Lunar Path contact and retains the original destination.
        const Cell west_entrance{1,12,32};
        const bool direct = target == west_entrance || target == Cell{1,27,51} || target == Cell{1,55,35};
        const Cell first_entrance = direct ? target : west_entrance;
        const bool legal_air_route = from_air.path.success && phases.size() >= 2 && phases.back().cells.size() >= 2 &&
            phases.back().cells.back() == first_entrance &&
            baked_route::direction_allowed(walk,phases.back().cells[phases.back().cells.size()-2],first_entrance);
        std::printf("Moon contact (%d,%d) -> %d: Lunar Whale success %d, next map %d, phases %zu\n",
                    target.x,target.y,entrance.a,from_air.path.success,from_air.path.next_map_id,phases.size());
        expect(legal_air_route && (direct || (from_air.path.next_map_id == 291 &&
               from_air.pending.goal.map_id == 3 && from_air.pending.goal.cell == target)),
               "Lunar Whale uses a legal direct landing or enters Western Lunar Path first");
    }
    expect(entrances == 7, "All seven native Moon entrances were checked");
}

template<class Expect> void check_ff4_lunar_whale_beds(Expect expect)
{
    using namespace field;
    using namespace baked_nav;
    const Cell bed1{0,4,20}, east{0,5,20};
    for (int map_id : {161,357}) {
        const auto* room = baked::submap_by_map_id(map_id);
        if (!room) { expect(false,"Lunar Whale interior loads"); continue; }
        map_state::Flags flags;
        flags.current_map_id = map_id;
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.submap = room;
        snapshot.map_id = map_id;
        snapshot.layer = 0;
        snapshot.vehicle = {true,1,1,{}};
        snapshot.locale = L"en";
        snapshot.kind = TargetKind::Interact;
        int beds = 0;
        std::thread worker([&] {
            for (const auto& object : baked::grids(*room).objects) {
                if (!baked::stand_on_facing_north(object)) continue;
                ++beds;
                const Cell bed{object.layer,object.tx,object.ty};
                snapshot.goal = {map_id,bed,true};
                snapshot.goal.entity_id = object.entity_id();
                snapshot.goal.raw_name = baked::object_identifier(object);
                snapshot.position = world_of_cell(*room,bed);
                const auto on_bed = plan_snapshot(snapshot);
                expect(on_bed.path.success && on_bed.path.step_count == 0 && on_bed.path.walk_phases.size() == 1 &&
                       on_bed.path.walk_phases.front().cells == std::vector<Cell>{bed} &&
                       on_bed.path.walk_phases.front().arrival_direction == 0 && on_bed.path.description == L"face North",
                       "Standing on each Lunar Whale bed gives only the north facing instruction");
                if (bed != bed1) continue;
                snapshot.position = world_of_cell(*room,east);
                expect(plan_browse_snapshot(snapshot).route.direct,"The Lunar Whale bed is directly reachable from the east");
                const auto from_east = plan_snapshot(snapshot);
                expect(from_east.path.success && from_east.path.step_count == 1 && from_east.path.walk_phases.size() == 1 &&
                       from_east.path.walk_phases.front().cells == std::vector<Cell>{east,bed} &&
                       from_east.path.walk_phases.front().arrival_direction == 0,
                       "Lunar Whale Bed 1 route walks West onto its interaction tile and ends facing North");
                std::printf("Lunar Whale map %d Bed 1 directions: %ls\n",map_id,from_east.path.description.c_str());
                expect(from_east.path.description == L"1 West, face North" &&
                       from_east.path.full_description == L"1 West, face North",
                       "Both direction reads include the walk and the turn for Lunar Whale Bed 1");
            }
        });
        worker.join();
        expect(beds == 6,"All six beds in each Lunar Whale interior use the same approach");
    }
    std::puts("Lunar Whale bed approaches replayed in both interiors.");
}

template<class Expect> void check_ff4_underworld(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    const auto* underworld = baked::submap_by_map_id(2);
    if (!underworld || !underworld->world) {
        expect(false, "FFIV Underworld bake loads as a world map");
        return;
    }
    const Cell wall{1,108,89}, west{1,107,89}, north{1,108,88};
    const auto& grid = baked::grids(*underworld);
    baked_route::Request walking;
    walking.submap = underworld;
    expect(baked_route::open(walking, grid, west), "the west tile passes the foot transportation test");
    expect(!baked_route::edge_allowed(walking, grid, wall, west) &&
           !baked_route::edge_allowed(walking, grid, west, wall),
           "the Underworld partial wall blocks the reported west edge in both directions");
    expect(baked_route::edge_allowed(walking, grid, wall, north), "the Underworld north step remains open");
    walking.start = wall;
    walking.goals = {north};
    const auto north_route = baked_route::find(walking);
    expect(north_route.cells == std::vector<Cell>{wall, north}, "the planner still routes one step north from the wall");
    {
        map_state::Flags flags;
        flags.current_map_id=2;flags.scenario.fill(1);flags.global.fill(0);
        std::ifstream source("data/ff4/mapstate.json",std::ios::binary);
        const std::string text(std::istreambuf_iterator<char>(source),{});
        json::Value records;
        expect(json::parse(text,records),"Underworld map-state data loads");
        RouteSnapshot snapshot(map_state::Resolver(flags,records));
        snapshot.submap=underworld;snapshot.map_id=2;snapshot.layer=1;
        snapshot.position=world_of_cell(*underworld,{1,112,88});
        snapshot.vehicle={true,9,8,{}};snapshot.locale=L"en";
        snapshot.kind=TargetKind::Transition;
        int entries=0;
        for (const auto& object:grid.objects) {
            if (object.type!=baked::ObjType::GotoMap||object.a!=118) continue;
            ++entries;
            snapshot.goal={2,{object.layer,object.tx,object.ty},false,{},0,object.entity_id(),baked::object_identifier(object)};
            const auto result=plan_snapshot(snapshot);
            std::printf("Dwarven Castle Falcon entry %d (%d,%d): success %d, steps %d, %ls\n",
                        object.entity_id(),object.tx,object.ty,result.path.success,result.path.step_count,result.path.reason.c_str());
            expect(result.path.success&&result.path.reason!=L"Story gated","each Dwarven Castle entrance can use the same legal Falcon arrival");
        }
        expect(entries==4,"the Underworld bake contains all four equivalent Dwarven Castle entrances");

        const Cell parked{1,114,128};
        VehicleOnMap falcon;
        falcon.transportation_id=9;falcon.type=8;falcon.pos=world_of_cell(*underworld,parked);
        snapshot.vehicle={true,1,1,{}};
        snapshot.vehicles={falcon};snapshot.kind=TargetKind::Spot;
        snapshot.goal={2,parked,false,{},9};
        for (const Cell start : {Cell{1,113,130},Cell{1,114,130},Cell{1,114,129}}) {
            snapshot.position=world_of_cell(*underworld,start);
            const auto result=plan_snapshot(snapshot);
            std::printf("Parked Falcon from (%d,%d): success %d, steps %d, %ls\n",start.x,start.y,
                        result.path.success,result.path.step_count,result.path.reason.c_str());
            expect(result.path.success&&result.path.reason!=L"Requires vehicle"&&
                   result.path.next_map_id==(start.y==130?149:0),
                   "The parked Falcon route uses the Smithy return when its entrance blocks the direct approach");
            if(start.x!=113) continue;
            const auto* smithy=baked::submap_by_map_id(149);
            if(!smithy||!result.pending.incoming_transition) {
                expect(false,"The first leg records its exact Smithy arrival");
                continue;
            }
            const auto hop=*result.pending.incoming_transition;
            auto inside_flags=flags;
            inside_flags.current_map_id=149;
            RouteSnapshot inside(map_state::Resolver(inside_flags,records));
            inside.submap=smithy;inside.map_id=149;inside.layer=hop.arrival.layer;
            inside.position=world_of_cell(*smithy,hop.arrival);
            inside.vehicle=snapshot.vehicle;inside.locale=L"en";
            inside.goal=result.pending.goal;inside.kind=result.pending.kind;inside.pending=result.pending;
            {
                SnapshotScope scope(inside);
                note_trap_start(2,hop.entry);
                record_map_arrival(149,hop.arrival);
            }
            const auto return_route=plan_snapshot(inside);
            std::printf("Falcon return from Smithy (%d,%d) L%d: success %d, next %d, steps %d, %ls %ls\n",
                        hop.arrival.x,hop.arrival.y,hop.arrival.layer,return_route.path.success,return_route.path.next_map_id,
                        return_route.path.step_count,return_route.path.reason.c_str(),return_route.path.error.c_str());
            expect(return_route.path.success&&return_route.path.next_map_id==2&&return_route.pending.incoming_transition,
                   "Inside the Smithy, the kept Falcon route leads back to the Underworld");
            inside.pending=return_route.pending;
            expect(plan_snapshot(inside).path.success,"The kept Falcon destination can be requested again from inside the Smithy");
            inside.pending={};
            expect(!plan_snapshot(inside).path.success,"An unrelated indoor request cannot assume an off-map Falcon is parked");
            if(return_route.pending.incoming_transition) {
                auto returned=snapshot;
                returned.pending=return_route.pending;
                returned.position=world_of_cell(*underworld,return_route.pending.incoming_transition->arrival);
                const auto final_leg=plan_snapshot(returned);
                expect(final_leg.path.success&&final_leg.path.step_count==1&&final_leg.path.next_map_id==0,
                       "On return, the live Falcon model is one legal step away");
                returned.vehicles.clear();
                expect(!plan_snapshot(returned).path.success,"On return, an absent Falcon cannot use its old position");
            }
        }
    }
    auto flying = walking;
    flying.vehicle_group = 4;
    flying.vehicle_type = 3;
    flying.transportation_id = 4;
    expect(baked_route::open(flying, grid, west) && baked_route::edge_allowed(flying, grid, wall, west),
           "flight does not inherit the ground wall");

    std::ifstream stream("data/ff4/mapstate.json", std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(stream), {});
    json::Value records;
    if (!json::parse(bytes, records)) {
        expect(false, "FFIV Underworld initializer data loads");
        return;
    }
    map_state::Flags flags;
    flags.current_map_id = 2;
    flags.current_area_id = 2;
    flags.scenario.fill(0);
    flags.global.fill(0);
    flags.local.fill(0);
    flags.scenario[44] = 1;
    flags.scenario[45] = 1;
    flags.scenario[46] = 1;
    std::thread worker([&] {
        for (const Cell start : {Cell{1,110,89}, wall, north}) {
            for (const auto& [goal, entity] : {std::pair{Cell{1,65,26}, 40},
                     std::pair{Cell{1,64,23}, 33}, std::pair{Cell{1,61,22}, 124}}) {
                RouteSnapshot snapshot(map_state::Resolver(flags, records));
                snapshot.submap = underworld;
                snapshot.map_id = 2;
                snapshot.position = world_of_cell(*underworld, start);
                snapshot.vehicle = {true,1,1,{},1};
                snapshot.goal.map_id = 2;
                snapshot.goal.cell = goal;
                snapshot.goal.entity_id = entity;
                snapshot.locale = L"en";
                const auto began = std::chrono::steady_clock::now();
                const auto path = plan_snapshot(snapshot).path;
                const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count();
                bool illegal_step = false;
                for (const auto& phase : path.walk_phases) {
                    for (size_t i = 1; i < phase.cells.size(); ++i)
                        if (!baked_route::direction_allowed(walking, phase.cells[i-1], phase.cells[i])) illegal_step = true;
                }
                std::printf("Underworld from (%d,%d) to (%d,%d): success %d steps %d blocked step %d %.3f ms %ls %ls\n",
                            start.x, start.y, goal.x, goal.y, path.success, path.step_count, illegal_step, elapsed,
                            path.reason.c_str(), path.error.c_str());
                expect(path.reason != L"Destination is no longer available", "the logged scene trigger is active in the replay");
                expect(!illegal_step, "the Underworld route never directs the player through a partial wall");
            }
        }
    });
    worker.join();
}

template<class Expect> void check_dwarven_castle(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    std::ifstream stream("data/ff4/mapstate.json",std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(stream),{});
    json::Value records;
    if (!json::parse(bytes,records)) {
        expect(false,"Dwarven Castle initializer data loads");
        return;
    }
    std::thread worker([&] {
        {
            const auto* base=baked::submap_by_map_id(128);
            const auto* throne=baked::submap_by_map_id(120);
            map_state::Flags flags;
            flags.current_map_id=128;flags.current_area_id=40;
            flags.scenario.fill(0);flags.local.fill(0);flags.global.fill(0);
            for (int i:{44,45,46,55}) flags.scenario[i]=1;
            RouteSnapshot snapshot(map_state::Resolver(flags,records));
            snapshot.submap=base;snapshot.map_id=128;snapshot.layer=0;
            snapshot.position=world_of_cell(*base,{0,4,15});
            snapshot.vehicle={true,1,1,{}};snapshot.locale=L"en";
            snapshot.kind=TargetKind::Transition;
            for(const auto& object:baked::grids(*throne).objects)
                if(object.type==baked::ObjType::Event&&object.entity_id()==16)
                    snapshot.goal={120,{object.layer,object.tx,object.ty},false,{},0,16,baked::object_identifier(object)};
            const auto result=plan_snapshot(snapshot);
            std::printf("Dwarven Base to throne scene: success %d next %d steps %d %ls %ls\n",result.path.success,
                        result.path.next_map_id,result.path.step_count,result.path.reason.c_str(),result.path.error.c_str());
            expect(result.path.success&&result.path.next_map_id==127,"Dwarven Base can route toward the active throne-room scene through B2");
        }
        for (int story : {0,1}) {
            for (const auto [floor,start] : {std::pair{119,Cell{0,4,7}},std::pair{119,Cell{0,4,9}},
                 std::pair{121,Cell{0,17,13}},std::pair{121,Cell{0,17,11}},std::pair{121,Cell{0,9,5}}}) {
                for (int target : {125,123}) {
                    map_state::Flags flags;
                    flags.current_map_id=floor;
                    flags.current_area_id=39;
                    flags.scenario.fill(0);
                    flags.global.fill(0);
                    flags.local.fill(0);
                    flags.scenario[46]=story;
                    RouteSnapshot snapshot(map_state::Resolver(flags,records));
                    snapshot.submap=baked::submap_by_map_id(floor);
                    snapshot.map_id=floor;
                    snapshot.layer=start.layer;
                    snapshot.position=world_of_cell(*snapshot.submap,start);
                    snapshot.vehicle={true,1,1,{}};
                    snapshot.kind=TargetKind::Interact;
                    snapshot.locale=L"en";
                    snapshot.goal={target,target==125?Cell{0,26,5}:Cell{0,9,11},true,{},0,target==125?12:5};
                    for (const auto& object : baked::grids(*snapshot.submap).objects) {
                        if (!snapshot.state.active(*snapshot.submap,object)) continue;
                        const bool npc=object.type==baked::ObjType::NPC||object.type==baked::ObjType::ShopNPC;
                        const bool chest=object.type==baked::ObjType::TreasureBox;
                        if (!npc&&!chest) continue;
                        NativeObstacle actor;
                        actor.type=int(object.type);
                        actor.id=object.entity_id();
                        actor.cell={object.layer,object.tx,object.ty};
                        actor.npc=npc;
                        actor.chest=chest;
                        actor.solidity_known=true;
                        actor.solid=chest||(object.d&1);
                        actor.raw_name=baked::object_identifier(object);
                        snapshot.obstacles.push_back(std::move(actor));
                    }
                    auto route=plan_snapshot(snapshot);
                    std::printf("Dwarven story %d from %d (%d,%d) to %d: success %d next %d steps %d %ls %ls\n",
                                story,floor,start.x,start.y,target,route.path.success,route.path.next_map_id,route.path.step_count,
                                route.path.reason.c_str(),route.path.error.c_str());
                    if (story==0)
                        expect(!route.path.success&&route.path.reason==L"Story gated"&&!route.pending.valid,
                               "The guarded chest clears the destination without an inn/1F round trip");
                    else
                        expect(route.path.success&&route.path.next_map_id==(floor==119?121:target==123?122:125),
                               "The chest route uses the inn stairs after the native guard group is removed");
                }
            }
        }
    });
    worker.join();
}

template<class Expect> void check_tomra_shop(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    const auto* town=baked::submap_by_map_id(144);
    if(!town) { expect(false,"Tomra's town geometry loads");return; }
    json::Value records;
    RouteSnapshot snapshot(map_state::Resolver({},records));
    snapshot.submap=town;snapshot.map_id=144;snapshot.layer=0;
    snapshot.position=world_of_cell(*town,{0,17,11});
    snapshot.vehicle={true,1,1,{}};snapshot.locale=L"en";
    snapshot.kind=TargetKind::Transition;
    int doors=0;
    for(const auto& object:baked::grids(*town).objects) {
        if(object.type!=baked::ObjType::GotoMap||object.a!=147)continue;
        ++doors;
        snapshot.goal={144,{object.layer,object.tx,object.ty},false,{},0,object.entity_id(),baked::object_identifier(object)};
        const auto result=plan_snapshot(snapshot);
        std::printf("Tomra shop door %d (point %d): success %d, %d steps, via %d, %ls\n",object.entity_id(),object.b,
                    result.path.success,result.path.step_count,result.path.next_map_id,result.path.reason.c_str());
        expect(result.path.success&&result.path.next_map_id==0&&!result.path.walk_phases.empty()&&
               result.path.walk_phases.back().cells.back()==snapshot.goal.cell,
               "Both Tomra shop doors use their own town-side approach");
        if(object.b==2) {
            NativeObstacle dwarf;
            dwarf.type=int(baked::ObjType::NPC);dwarf.id=27;dwarf.cell={0,17,12};
            dwarf.npc=true;dwarf.solidity_known=true;dwarf.solid=true;dwarf.movement_known=true;dwarf.wanders=true;
            snapshot.obstacles.push_back(dwarf);
            const auto wait=plan_snapshot(snapshot);
            expect(wait.path.success&&wait.path.npc_approach&&wait.path.next_map_id==0,
                   "A dwarf in the alcove gives a wait at the local Tomra door route");
            snapshot.obstacles.clear();
        }
    }
    expect(doors==2,"Tomra has two separate shop arrivals");
}

template<class Expect> void check_baron_walk_open_doors(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    std::ifstream stream("data/ff4/mapstate.json",std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(stream),{});
    json::Value records;
    const auto* map=baked::submap_by_map_id(4);
    if(!map||!json::parse(bytes,records)) { expect(false,"Baron geometry and initializer load");return; }
    const auto& grid=baked::grids(*map);
    map_state::Flags flags;
    flags.current_map_id=4;flags.current_area_id=3;
    flags.scenario.fill(0);flags.local.fill(0);
    flags.scenario[280]=1; // the player is inside the front gate in the log
    // The native live actor list owns the engineers on the loaded courtyard.
    // Its presence can be newer than the initializer's saved story branch.
    std::thread worker([&] {
        auto populate_snapshot=[&](RouteSnapshot& snapshot,bool powered) {
            snapshot.map_id=4;snapshot.submap=map;snapshot.layer=0;
            snapshot.position=world_of_cell(*map,{0,20,30});
            snapshot.locale=L"en";snapshot.vehicle={true,1,1,{}};
            snapshot.kind=TargetKind::Interact;
            for(const auto& o:grid.objects) {
                if(!snapshot.state.active(*map,o)&&!(o.type==baked::ObjType::NPC&&baked::str(o.group)==L"ev_e_0055"))continue;
                const bool npc=o.type==baked::ObjType::NPC;
                const bool gate=o.type==baked::ObjType::Entity&&(o.d&1);
                const bool contact=baked_route::step_event(o);
                if(!npc&&!gate&&!contact)continue;
                NativeObstacle actor;
                actor.id=o.entity_id();actor.type=int(o.type);actor.cell={o.layer,o.tx,o.ty};
                actor.raw_name=baked::object_identifier(o);
                actor.npc=npc;actor.solidity_known=npc;actor.solid=(o.d&1)!=0;
                actor.trigger=contact&&powered;
                snapshot.obstacles.push_back(std::move(actor));
            }
        };
        std::vector<StoryTarget> targets;
        for(int id:{56,57}) {
            RouteSnapshot snapshot(map_state::Resolver(flags,records));
            populate_snapshot(snapshot,true);
            const auto o=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
                return object.type==baked::ObjType::NPC&&object.entity_id()==id;
            });
            if(o==grid.objects.end()) {expect(false,"the two real Baron engineers exist");return;}
            snapshot.goal={4,{o->layer,o->tx,o->ty},false,{},0,id,baked::object_identifier(*o)};
            targets.push_back({snapshot.goal, snapshot.kind});
            auto browse=plan_browse_snapshot(snapshot);
            expect(browse.route.reason!=L"Story gated"&&(browse.route.direct||browse.route.via_map_id==5),
                   "the engineer is listed as reachable through the ordinary Castle Baron door");
            const auto plan=plan_snapshot(snapshot);
            const auto& path=plan.path;
            bool used_opening=false;
            for(const auto& phase:path.walk_phases)for(size_t i=1;i<phase.cells.size();++i) {
                const auto from=phase.cells[i-1],to=phase.cells[i];
                if((to.x==19||to.x==20)&&to.layer==0&&to.y==19)
                    used_opening|=from==Cell{0,to.x,20};
            }
            std::printf("Baron engineer %d: %d steps, direct %d, next map %d, rear opening %d, %ls %ls\n",
                        id,path.step_count,browse.route.direct,path.next_map_id,used_opening,path.reason.c_str(),path.error.c_str());
            expect(path.success&&(path.next_map_id==0||path.next_map_id==5)&&!path.event_on_route&&used_opening,
                   "Castle Baron engineer directions walk onto the rear gate's native opening contact");
        }
        for(bool powered:{false,true}) {
            ExitSnapshot exits(false,map_state::Resolver(flags,records));
            populate_snapshot(exits.route,powered);
            const auto hidden=story_gate_mask(exits,targets,{});
            expect(hidden==std::vector<bool>(2,!powered),
                   "story filtering requires a powered native walk-open contact");
        }
        RouteSnapshot live(map_state::Resolver(flags,records));
        populate_snapshot(live,true);
        SnapshotScope scope(live);
        auto projected=walk_request(*map,{0,20,30});
        map_state::add_obstacles(live.state,*map,projected);
        expect(std::any_of(projected.walk_open_doors.begin(),projected.walk_open_doors.end(),[](const auto& door) {
            return door.cell==Cell{0,20,19}&&door.contact==Cell{0,20,20};
        })&&std::none_of(projected.walk_open_doors.begin(),projected.walk_open_doors.end(),[](const auto& door) {
            return door.cell==Cell{0,20,19}&&door.contact==Cell{0,20,18};
        }),"remote courtyard uses only the authored rear gate opening contacts");
    });
    worker.join();
}

template<class Expect> void check_baron_gate(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    std::ifstream stream("data/ff4/mapstate.json",std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(stream),{});
    json::Value records;
    if(!json::parse(bytes,records)) { expect(false,"Baron initializer data loads");return; }
    const auto* exterior=baked::submap_by_map_id(4);
    if(!exterior) { expect(false,"Baron courtyard bake loads");return; }
    const auto& grid=baked::grids(*exterior);
    const auto object=[&](int id)->const baked::Object*{
        for(const auto& o:grid.objects)if(o.entity_id()==id&&o.type!=baked::ObjType::PointIn&&o.type!=baked::ObjType::Warp)return &o;
        return nullptr;
    };
    std::thread worker([&]{
        for (int map:{4,9})for(int opened:{0,1}) {
            map_state::Flags flags;flags.current_map_id=map;flags.current_area_id=3;
            flags.scenario.fill(0);flags.global.fill(0);flags.local.fill(0);
            flags.scenario[280]=opened;flags.scenario[281]=opened;
            auto* gate=object(49);
            auto* exit=object(1);
            if(!gate||!exit) { expect(false,"Baron gate and exit identities load");return; }
            for (auto* target:{gate,exit}) {
                const bool to_gate=target==gate;
                RouteSnapshot snapshot(map_state::Resolver(flags,records));
                snapshot.map_id=map;snapshot.submap=baked::submap_by_map_id(map);snapshot.layer=0;
                snapshot.locale=L"en";snapshot.vehicle={true,1,1,{}};
                snapshot.position=world_of_cell(*snapshot.submap,map==4?Cell{0,16,33}:Cell{0,3,3});
                snapshot.goal={4,{target->layer,target->tx,target->ty},to_gate,{},0,target->entity_id(),baked::object_identifier(*target)};
                snapshot.kind=to_gate?TargetKind::Infer:TargetKind::Transition;
                if(map==4)for(const auto& o:grid.objects){
                    if(o.type!=baked::ObjType::Entity&&o.type!=baked::ObjType::Event)continue;
                    if((o.entity_id()<42||(o.entity_id()>50&&o.entity_id()!=142&&o.entity_id()!=143))||
                       !snapshot.state.active(*exterior,o))continue;
                    NativeObstacle seen;seen.id=o.entity_id();seen.type=int(o.type);seen.raw_name=baked::object_identifier(o);seen.cell={o.layer,o.tx,o.ty};
                    seen.trigger=o.type==baked::ObjType::Event;snapshot.obstacles.push_back(std::move(seen));
                }
                auto route=plan_snapshot(snapshot);
                if(to_gate) {
                    expect(snapshot.state.active(*exterior,*target)==!opened,
                           "Baron gate uses persistent receipt across the hall transition");
                    expect(route.path.success==!opened,"Baron gate remains available only until opened");
                } else {
                    expect(route.path.success,"Baron exit routes from both logged floors");
                    if(!opened&&route.path.next_map_id>0) {
                        expect(route.pending.valid && route.pending.goal.entity_id==1 &&
                               route.pending.goal.map_id==4 && route.pending.incoming_transition,
                               "Baron exit retains its destination through the gate approach floor change");
                    }
                }
            }
        }
    });worker.join();
}
template<class Expect> void check_baron_stair_chest(Expect expect)
{
    using namespace field;
    using namespace field::baked_nav;
    const Cell stair{0,2,6}, off_stair{0,2,5};
    const MapGoal goal{17,{0,2,5},false,{},0,9};
    auto make_snapshot = [&](int map, Cell position) {
        map_state::Flags flags;
        flags.current_map_id = map;
        RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
        snapshot.submap = baked::submap_by_map_id(map);
        snapshot.map_id = map;
        snapshot.layer = position.layer;
        snapshot.position = world_of_cell(*snapshot.submap, position);
        snapshot.locale = L"en";
        snapshot.kind = TargetKind::Interact;
        snapshot.goal = goal;
        for (const auto& object : baked::grids(*snapshot.submap).objects) {
            if (object.type != baked::ObjType::TreasureBox) continue;
            NativeObstacle actor;
            actor.cell = {object.layer,object.tx,object.ty};
            actor.type = int(object.type);
            actor.id = object.entity_id();
            actor.chest = true;
            actor.raw_name = baked::object_identifier(object);
            snapshot.obstacles.push_back(std::move(actor));
        }
        return snapshot;
    };
    std::thread worker([&] {
        for (Cell start : {Cell{0,6,7},Cell{0,4,5},Cell{0,8,5}}) {
            auto tower = make_snapshot(17,start);
            auto browse = plan_browse_snapshot(tower);
            expect(!browse.route.direct && browse.route.via_map_id == 20,
                   "Baron west chest browsing identifies the basement detour");
            auto route = plan_snapshot(tower);
            expect(route.path.success && route.path.next_map_id == 20 && !route.path.event_on_route &&
                   !route.path.required_trap && route.pending.incoming_transition &&
                   route.pending.incoming_transition->arrival == stair,
                   "Baron west chest from each logged start uses the real B1 arrival");
        }
        auto basement = make_snapshot(20,stair);
        const auto initial = plan_snapshot(basement);
        expect(initial.path.success && initial.path.next_map_id == 17 && initial.path.walk_phases.size() == 1 &&
               initial.path.walk_phases.front().cells == std::vector<Cell>{stair,off_stair,stair} &&
               initial.pending.incoming_transition && initial.pending.incoming_transition->arrival == stair,
               "Baron B1 return steps North then South to re-enter the stair");
        basement.previous_active = initial.active;
        basement.pending = initial.pending;
        const auto repeated = plan_snapshot(basement);
        expect(repeated.path.success && repeated.path.step_count == 2 && repeated.path.next_map_id == 17,
               "Baron B1 repeated directions retain the first step before leaving the stair");
        CornerSnapshot corner{initial.active,basement.submap,stair,goal.cell,20,17};
        const auto index = build_corner(corner);
        const auto* beacon = index.index.find(stair);
        expect(beacon && !beacon->arrived && beacon->steps_to_corner == 1 && beacon->steps_left == 2,
               "Baron B1 beacon points to the step off the stair");
        auto returned = make_snapshot(17,stair);
        const auto final = plan_snapshot(returned);
        expect(final.path.success && final.path.next_map_id == 0 && final.path.step_count == 0 &&
               final.path.walk_phases.size() == 1 && final.path.walk_phases.front().arrival_direction == 0,
               "Baron 1F return arrives at the chest and directs the player to face North");
        auto sibling = make_snapshot(17,{0,6,7});
        sibling.goal.cell = {0,3,5};
        sibling.goal.entity_id = 10;
        const auto sibling_route = plan_snapshot(sibling);
        expect(sibling_route.path.success && sibling_route.path.next_map_id == 0,
               "Baron neighboring chest still uses the direct same-floor route");
    });
    worker.join();
    std::puts("Baron East Tower chest, basement return, repeat and beacon replayed.");
}
}

namespace {
bool check_indoor_route_reuse()
{
    using namespace field;
    using namespace baked_nav;
    for (int i = 0; i < baked::submap_count(); ++i) {
        const auto* room = baked::submap_at(i);
        if (room->world || room->first_map_id <= 0) continue;
        const auto& grid = baked::grids(*room);
        const auto at = std::find_if(grid.objects.begin(), grid.objects.end(), [](const baked::Object& object) {
            return object.type == baked::ObjType::PointIn;
        });
        if (at == grid.objects.end()) continue;

        RouteSnapshot snapshot(map_state::Resolver(map_state::Flags{}, fixture::records));
        snapshot.submap = room;
        snapshot.map_id = room->first_map_id;
        snapshot.layer = at->layer;
        snapshot.position = world_of_cell(*room, {at->layer, at->tx, at->ty});
        snapshot.locale = L"en";
        SnapshotScope context(snapshot);
        for (const auto& edge : edges_of(grid, snapshot.map_id)) {
            const auto* next = baked::submap_by_map_id(edge.dest_map_id);
            if (!next || next == room || next->world || edge.warp) continue;
            const auto* landing = point_in(*next, edge.dest_point, snapshot.state);
            if (!landing) continue;
            MapGoal goal;
            goal.map_id = edge.dest_map_id;
            goal.cell = {landing->layer, landing->tx, landing->ty};
            const auto separate = find_across(nullptr, nullptr, goal);
            if (!separate.found || separate.next_map_id != edge.dest_map_id) continue;

            IndoorRouteFloods shared;
            const auto first = find_across(nullptr, nullptr, goal);
            const auto arrivals = shared.arrivals.size();
            const auto repeat = find_across(nullptr, nullptr, goal, true, true);
            std::printf("FF%d indoor cache: map %d to %d, %zu distinct floods, %d steps\n",
                baked::game_number(), snapshot.map_id, repeat.next_map_id, arrivals, repeat.steps_total);
            return arrivals >= 2 && shared.arrivals.size() == arrivals && first.found && repeat.found &&
                repeat.next_map_id == separate.next_map_id && first.steps_total == separate.steps_total &&
                repeat.steps_total == separate.steps_total && repeat.cells == separate.cells &&
                std::any_of(shared.arrivals.begin(), shared.arrivals.end(), [](const auto& entry) {
                    return !entry.second.edge_distances.empty();
                });
        }
    }
    return false;
}
}

int main() {
    using namespace field::baked_nav;
    int failures=0, direct_games=0, detours=0;
    double worst_ms=0;
    auto expect=[&](bool ok,const char* reason){if(!ok){++failures;std::printf("FAIL %s\n",reason);}};
    check_manual_readout(expect);
    std::vector<std::string> storage;storage.reserve(6);
    for(int number=1;number<=6;++number) {
        fixture::game_id=static_cast<game::Id>(number);
        std::ifstream input("data/ff"+std::to_string(number)+"/maps.bin",std::ios::binary);
        storage.emplace_back(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
        expect(field::baked::load(storage.back().data(),storage.back().size()),"real game bake loads");
        for(int i=0;i<field::baked::submap_count();++i)field::baked::grids(*field::baked::submap_at(i));
        g_loaded=true;g_prepared=true;
        bool indoor_ok = false;
        std::thread indoor_worker([&] { indoor_ok = check_indoor_route_reuse(); });
        indoor_worker.join();
        expect(indoor_ok, "each game reuses native indoor landings with identical route geometry");
        if(number==5) { check_ff5_water_pushbacks(expect); check_ff5_flight_landings(expect); check_ff5_parked_bird_shortcut(expect); check_ff5_ronka_landing_event(expect); check_ff5_merged_flight_autowalk(expect); check_ff5_rift_autowalk(expect); check_ff5_rift_desert_walk(expect); check_ff5_phantom_village_and_boko(expect); }
        if(number==4) {
            check_ff4_lunar_subterrane_exits(expect);
            check_ff4_underworld(expect);
            check_ff4_moon(expect);
            check_ff4_lunar_whale_beds(expect);
            check_ff4_sealed_cavern(expect);
            check_ff4_hovercraft_journey(expect);
            check_ff4_magnetic_cavern(expect);
            check_dwarven_castle(expect);
            check_tomra_shop(expect);
            check_baron_gate(expect);
            check_baron_walk_open_doors(expect);
            check_baron_stair_chest(expect);
            const auto* jail=field::baked::submap_by_map_id(42);
            RouteSnapshot room(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
            room.submap=jail;room.map_id=42;room.layer=0;room.position=world_of_cell(*jail,{0,6,5});room.locale=L"en";
            room.goal.map_id=42;room.goal.cell={0,5,10};room.kind=field::TargetKind::Transition;
            Planned jail_route;std::thread worker([&]{jail_route=plan_snapshot(room);});worker.join();
            expect(jail_route.path.success&&!jail_route.path.walk_phases.empty()&&jail_route.path.walk_phases.front().cells.size()>1&&
                jail_route.path.walk_phases.front().cells[1]==field::baked_route::Cell{0,6,6},"actual Damcyan planner starts South around the reported wall");
            const auto* tower=field::baked::submap_by_map_id(55);
            const Cell landing{0,5,6}, upper_stair{0,5,5}, lower_stair{0,5,7};
            auto tower_route=[&](Cell start,Cell end,int entity,field::TargetKind kind) {
                RouteSnapshot snapshot(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                snapshot.submap=tower;snapshot.map_id=55;snapshot.layer=0;snapshot.locale=L"en";
                snapshot.position=world_of_cell(*tower,start);
                snapshot.goal.map_id=55;snapshot.goal.cell=end;snapshot.goal.entity_id=entity;snapshot.kind=kind;
                for(const auto& object:field::baked::grids(*tower).objects) {
                    const bool npc=object.type==field::baked::ObjType::NPC;
                    const bool chest=object.type==field::baked::ObjType::TreasureBox;
                    if((!npc&&!chest)||object.tx<0||field::baked::str(object.group)!=L"entity_default")continue;
                    NativeObstacle actor;
                    actor.cell={object.layer,object.tx,object.ty};actor.type=int(object.type);
                    actor.id=object.entity_id();actor.npc=npc;actor.chest=chest;
                    actor.raw_name=field::baked::object_identifier(object);
                    snapshot.obstacles.push_back(std::move(actor));
                }
                Planned result;std::thread worker([&]{result=plan_snapshot(snapshot);});worker.join();
                return result.path;
            };
            for(const auto& [target,entity]:{std::pair{Cell{0,11,6},6},std::pair{Cell{0,10,4},7}}) {
                for(const Cell start:{upper_stair,landing,lower_stair}) {
                    const auto path=tower_route(start,target,entity,field::TargetKind::Interact);
                    expect(path.success&&path.next_map_id==0&&path.walk_phases.size()==1,
                           "Fabul 2F NPC stays on its floor from the landing and both arrivals");
                    if(path.walk_phases.size()!=1)continue;
                    const auto& cells=path.walk_phases.front().cells;
                    const size_t turn=start==landing?0:1;
                    expect(cells.size()>turn+1&&cells[turn]==landing&&cells[turn+1]==Cell{0,6,6},
                           "the Fabul stairs are left through the central east turn");
                    expect(std::none_of(cells.begin()+std::min<size_t>(1,cells.size()),cells.end(),
                                       [&](Cell at){return at==upper_stair||at==lower_stair;}),
                           "the rest of the Fabul 2F NPC route avoids both stair triggers");
                }
            }
            for(const auto& [stair,entity]:{std::pair{upper_stair,4},std::pair{lower_stair,2}}) {
                const auto path=tower_route(landing,stair,entity,field::TargetKind::Transition);
                expect(path.success&&path.walk_phases.size()==1&&path.walk_phases.front().cells.size()==2&&
                       path.walk_phases.front().cells.back()==stair,"the selected Fabul stair remains an intentional exit");
            }
            // Native Hovercraft2/type7, the actual Antlion entrance173. Start
            // on the nearest hovercraft-only terrain so there is a real flight
            // before landing, rather than a zero-distance label-only fixture.
            const auto* craft=field::baked::transport(2);bool checked=false;
            for(int i=0;i<field::baked::submap_count()&&!checked;++i) {
                const auto* world=field::baked::submap_at(i);if(!world->world)continue;
                for(const auto& exit:field::baked::grids(*world).objects) {
                    if(exit.type!=field::baked::ObjType::GotoMap||exit.a!=173)continue;
                    field::baked_route::Cell start{1,-1,-1};
                    const auto& grid=field::baked::grids(*world);
                    for(int radius=1;radius<=16&&start.x<0;++radius)for(int dy=-radius;dy<=radius&&start.x<0;++dy)
                        for(int dx=-radius;dx<=radius;++dx) {
                            if(std::abs(dx)+std::abs(dy)!=radius)continue;
                            const int x=exit.tx+dx,y=exit.ty+dy;
                            if(field::baked::vehicle_open(grid,craft->group,x,y)&&!field::baked::vehicle_open(grid,1,x,y)) {start={1,x,y};break;}
                        }
                    if(start.x<0)continue;
                    RouteSnapshot hover(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                    hover.submap=world;hover.map_id=world->first_map_id;hover.layer=1;hover.locale=L"en";
                    hover.position=world_of_cell(*world,start);hover.vehicle={true,2,7,L""};
                    hover.goal.map_id=hover.map_id;hover.goal.cell={1,exit.tx,exit.ty};hover.goal.entity_id=exit.entity_id();hover.kind=field::TargetKind::Transition;
                    BrowsePlanned result;std::thread flight([&]{result=plan_browse_snapshot(hover);});flight.join();
                    expect(!result.route.reason.starts_with(L"Fly ")&&
                        (result.route.direct||result.route.same_floor_detour||result.route.via_map_id>0||!result.route.reason.empty()),
                        "Antlion hovercraft listing gives a bearing or brief prerequisite without flight directions");
                    std::printf("FF4 Hovercraft Antlion from %d,%d: %ls\n",start.x,start.y,result.route.reason.c_str());checked=true;break;
                }
            }
            expect(checked,"actual hovercraft-only origin and Antlion landing exercised");
        }
        // Actual route worker: distinct selected town triggers must not collapse
        // to a sibling endpoint. Exercise a real entrance in every world bake.
        int explicit_exits=0;
        for(int i=0;i<field::baked::submap_count();++i) {
            const auto* map=field::baked::submap_at(i);if(!map->world)continue;
            const auto& grid=field::baked::grids(*map);
            field::baked_route::Request walking;walking.submap=map;
            for(const auto& object:grid.objects) {
                if(object.type!=field::baked::ObjType::GotoMap)continue;
                Cell target{1,object.tx,object.ty};
                if(field::baked_route::goals_for(walking,target,field::baked_route::GoalKind::Transition).cells.empty())continue;
                for(const auto& delta:{Cell{1,0,-1},Cell{1,1,0},Cell{1,0,1},Cell{1,-1,0}}) {
                    Cell start{1,(target.x+delta.x+grid.width)%grid.width,(target.y+delta.y+grid.height)%grid.height};
                    if(!field::baked_route::open(walking,grid,start))continue;
                    // This assertion covers the exact adjacent approach. A
                    // blocked world face instead belongs to the detour cases.
                    if(map->collision_off[1] && !field::baked_route::direction_allowed(walking,start,target))continue;
                    RouteSnapshot snapshot(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                    snapshot.submap=map;snapshot.map_id=map->first_map_id;snapshot.layer=1;snapshot.position=world_of_cell(*map,start);
                    snapshot.goal.map_id=snapshot.map_id;snapshot.goal.cell=target;snapshot.kind=field::TargetKind::Transition;snapshot.locale=L"en";
                    Planned planned;std::thread worker([&]{planned=plan_snapshot(snapshot);});worker.join();
                    const bool found=planned.path.success&&!planned.path.walk_phases.empty()&&!planned.path.walk_phases.back().cells.empty();
                    if(!found)continue;
                    const auto end=planned.path.walk_phases.back().cells.back();
                    expect(end.x==target.x&&end.y==target.y,"actual all-six explicit route ends at selected exit rather than sibling");
                    ++explicit_exits;break;
                }
            }
            if(number==1) {
                // Six actual Cornelia triggers flank x145, at x144/146,y154..156.
                // The central corridor is not itself an entrance.
                int cornelia_count=0;
                for(const auto& object:grid.objects) {
                    if(object.type!=field::baked::ObjType::GotoMap||object.a!=4||
                        (object.tx!=144&&object.tx!=146)||object.ty<154||object.ty>156)continue;
                    RouteSnapshot cornelia(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                    cornelia.submap=map;cornelia.map_id=map->first_map_id;cornelia.layer=1;
                    cornelia.position=world_of_cell(*map,{1,145,object.ty});cornelia.goal.map_id=cornelia.map_id;
                    cornelia.goal.cell={1,object.tx,object.ty};cornelia.kind=field::TargetKind::Transition;cornelia.locale=L"en";
                    Planned planned;std::thread worker([&]{planned=plan_snapshot(cornelia);});worker.join();
                    expect(planned.path.success&&planned.path.step_count==1&&planned.path.description==(object.tx==146?L"1 East":L"1 West"),
                        "each Cornelia entrance one tile east/west announces the selected direction and endpoint");
                    ++cornelia_count;
                }
                expect(cornelia_count==6,"all six real Cornelia entrance triggers are replayed");

            }
        }
        expect(explicit_exits>0,"each game exercises actual worker routes to real world exits");
        std::printf("FF%d: %d world exit objectives verified through actual route worker\n",number,explicit_exits);
        bool checked=false;
        for(int i=0;i<field::baked::submap_count()&&!checked;++i) {
            const auto* sm=field::baked::submap_at(i);if(sm->world||sm->first_map_id<=0)continue;
            field::baked_route::Request movement;movement.submap=sm;
            for(int layer=0;layer<3&&!checked;++layer)for(int y=1;y<sm->height-1&&!checked;++y)for(int x=1;x<sm->width-2&&!checked;++x) {
                const Cell from{layer,x,y},to{layer,x+1,y};
                if(!field::baked_route::open(movement,field::baked::grids(*sm),from)||!field::baked_route::open(movement,field::baked::grids(*sm),to))continue;
                RouteSnapshot snapshot(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                snapshot.submap=sm;snapshot.map_id=sm->first_map_id;snapshot.layer=layer;snapshot.position=world_of_cell(*sm,from);
                snapshot.goal.map_id=sm->first_map_id;snapshot.goal.cell=to;snapshot.kind=field::TargetKind::Spot;snapshot.locale=L"en";
                BrowsePlanned result;
                std::thread worker([&] {
                    ActiveRoute active;active.valid=true;active.map_id=987;
                    Pending pending;pending.valid=true;pending.goal.map_id=876;
                    g_active=&active;g_pending=&pending;
                    const auto began=std::chrono::steady_clock::now();result=plan_browse_snapshot(snapshot);
                    worst_ms=std::max(worst_ms,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count());
                    expect(g_active==&active&&active.map_id==987&&g_pending==&pending&&pending.goal.map_id==876,
                        "browsing preserves active route and remembered destination on its worker");
                    g_active=nullptr;g_pending=nullptr;
                });worker.join();
                if(result.route.direct){checked=true;++direct_games;}
            }
        }
        expect(checked,"each game supplies a direct reachable browsing fixture");
        if(number!=2)continue;
        const auto* shop=field::baked::submap_by_name(L"Map_20011_11");
        expect(shop!=nullptr,"Fynn shop exists");
        if(shop) {
            RouteSnapshot snapshot(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
            snapshot.submap=shop;snapshot.map_id=shop->first_map_id;snapshot.layer=0;snapshot.position=world_of_cell(*shop,{0,8,15});
            snapshot.goal.map_id=shop->first_map_id;snapshot.goal.cell={0,8,8};snapshot.kind=field::TargetKind::Spot;snapshot.locale=L"en";
            for(int x=0;x<shop->width;++x){NativeObstacle event;event.type=2;event.trigger=true;event.cell={-1,x,12};snapshot.obstacles.push_back(event);}
            BrowsePlanned result;std::thread worker([&]{result=plan_browse_snapshot(snapshot);});worker.join();
            expect(!result.route.direct&&!result.route.via_map_id,"live event barrier suppresses steps without inventing a floor");
            snapshot.obstacles.clear();snapshot.epoch=std::make_shared<std::atomic<uint64_t>>(1);
            std::thread cancelled([&]{result=plan_browse_snapshot(snapshot);});cancelled.join();
            expect(!result.route.direct,"cancelled browse cannot claim a direct route");
        }
        // Find a disconnected Deist section using its actual entry points and
        // objects, rather than assuming every same-floor target is reachable.
        for(int floor_id=183;floor_id<=187&&!detours;++floor_id) {
            const auto* floor=field::baked::submap_by_map_id(floor_id);if(!floor)continue;
            const auto& grid=field::baked::grids(*floor);
            for(const auto& start:grid.objects) {
                if(start.type!=field::baked::ObjType::PointIn||detours)continue;
                for(const auto& object:grid.objects) {
                    if(detours)break;
                    if(object.type!=field::baked::ObjType::TreasureBox&&object.type!=field::baked::ObjType::Entity&&object.type!=field::baked::ObjType::GotoMap)continue;
                    RouteSnapshot snapshot(field::map_state::Resolver(field::map_state::Flags{},fixture::records));
                    snapshot.submap=floor;snapshot.map_id=floor_id;snapshot.layer=start.layer;snapshot.position=world_of_cell(*floor,{start.layer,start.tx,start.ty});
                    snapshot.goal.map_id=floor_id;snapshot.goal.cell={object.layer,object.tx,object.ty};snapshot.locale=L"en";
                    snapshot.kind=object.type==field::baked::ObjType::TreasureBox?field::TargetKind::Interact:field::TargetKind::Infer;
                    BrowsePlanned result;std::thread worker([&]{result=plan_browse_snapshot(snapshot);});worker.join();
                    if(result.route.via_map_id>0){expect(!result.route.direct,"real same-floor detour cannot announce steps");++detours;
                        std::printf("Deist map %d object (%d,%d), entry (%d,%d): first required map %d\n",floor_id,object.tx,object.ty,start.tx,start.ty,result.route.via_map_id);}
                }
            }
        }
    }
    expect(direct_games==6&&detours>0,"all-six direct and real Deist cross-floor detour cases exercised");
    expect(fixture::wrong_owner==0,"browse compute never resolves or reads native APIs");
    std::printf("Browse routes: %d direct games, %d real detours; worst direct compute %.3f ms; %d failures\n",direct_games,detours,worst_ms,failures);
    return failures?1:0;
}
