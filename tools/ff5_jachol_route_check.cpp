// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Exact current Jachol physical routes. Native timing is qualified separately;
// this capped fixture cannot certify audible/game response.
#define main retained_jachol_floating_main
#include "floating_continent_route_check.cpp"
#undef main
#include "../src/games/ff5/jachol_model.cpp"
namespace jachol_fixture {
using namespace floating_fixture;
int errors=0,checks=0;
bool door_open=false;
void check(bool ok,const char* why){++checks;if(!ok){++errors;std::printf("FAIL %s\n",why);}}
Cell entry(int map,int point=1){for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type==baked::ObjType::PointIn&&o.a==point)return{o.layer,o.tx,o.ty};std::abort();}
Planned route(map_state::Flags f,Cell at,int map,int id,std::optional<Cell> moving={}){
 RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";
 s.goal.map_id=map;s.goal.entity_id=id;s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;
 for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type!=baked::ObjType::Warp&&o.type!=baked::ObjType::PointIn&&o.entity_id()==id){s.goal.cell={o.layer,o.tx,o.ty};s.goal.raw_name=baked::object_identifier(o);s.kind=o.type==baked::ObjType::GotoMap?TargetKind::Transition:baked_route::step_event(o)?TargetKind::Spot:TargetKind::Interact;break;}
 obstacles(s);if(door_open&&s.map_id==284)s.obstacles.erase(std::remove_if(s.obstacles.begin(),s.obstacles.end(),[](const auto& o){return o.id==6||o.id==7;}),s.obstacles.end());
 if(moving){s.obstacles.erase(std::remove_if(s.obstacles.begin(),s.obstacles.end(),[](const auto& o){return o.id==8;}),s.obstacles.end());NativeObstacle o;o.type=int(baked::ObjType::Entity);o.id=8;o.cell=*moving;o.raw_name=s.goal.raw_name;o.collision=1;s.obstacles.push_back(o);}
 Planned p;std::thread t([&]{p=plan_snapshot(s);});t.join();std::printf("Jachol %d from%d,%d,%d ->%d/%d live%d success%d next%d %s %s\n",f.current_map_id,at.layer,at.x,at.y,map,id,moving.has_value(),p.path.success,p.path.next_map_id,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());return p;
}
ff5::library::Plan advice(const map_state::Flags& f,Cell at,bool fresh=true,bool hidden=false){ff5::jachol::Snapshot s;s.map=f.current_map_id;s.flags=f;s.player=at;s.locale=L"en";s.fresh=fresh;s.skull_hidden=hidden;s.chest_door_hidden=door_open;return ff5::jachol::plan(s,fixture::guide_recipes);}
Planned escape_plan(map_state::Flags flags, int map, Cell start, const MapGoal& goal, TargetKind kind,
                    bool parked_bird = true)
{
 flags.current_map_id=map;
 flags.current_area_id=map==1?1:map==112?30:78;
 RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
 snapshot.map_id=map;
 snapshot.submap=baked::submap_by_map_id(map);
 snapshot.layer=start.layer;
 snapshot.position=world_of_cell(*snapshot.submap,start);
 snapshot.vehicle={true,1,baked::transport(1)->type,{}};
 snapshot.vehicle_shortcuts=goal.storyline;
 snapshot.goal=goal;
 snapshot.kind=kind;
 snapshot.locale=L"en";
 if(map==1&&parked_bird) snapshot.vehicles.push_back({nullptr,10,5,{},world_of_cell(*snapshot.submap,{1,99,192})});
 obstacles(snapshot);
 Planned result;
 std::thread worker([&]{result=plan_snapshot(snapshot);});
 worker.join();
 std::printf("Jachol route from %d/%d,%d to %d/%d: success %d, next %d, %s %s\n",map,start.x,start.y,
             goal.map_id,goal.entity_id,result.path.success,result.path.next_map_id,
             text::to_utf8(result.path.reason).c_str(),text::to_utf8(result.path.full_description).c_str());
 return result;
}

void verify_town_currents(const map_state::Flags& flags)
{
 const auto& room=*baked::submap_by_map_id(112);
 const auto& grid=baked::grids(room);
 const struct Contact { int id, script; Cell tile, approach; } contacts[]{
     {72,1025,{0,25,18},{0,25,19}}, // owner's recorded north approach
     {62,1025,{0,25,23},{0,25,24}},
     {61,1024,{0,25,22},{0,25,21}},
 };
 for(const auto& contact:contacts) {
  const auto* event=baked_by_entity_id(grid,contact.id,baked::ObjType::Event,contact.tile);
  if(!event) {check(false,"the native Jachol waterfall contact exists");continue;}
  check(event->a==contact.script&&event->layer==contact.tile.layer&&!baked::is_trap(*event)&&
        baked::current_pushback(grid,event->layer,event->tx,event->ty),
        "a Jachol waterfall contact remains a walking boundary with water semantics");
  baked_route::Request walk;
  walk.submap=&room;walk.start=contact.approach;walk.goals={contact.tile};walk.ignore_hazards=true;
  check(!baked_route::edge_allowed(walk,grid,contact.approach,contact.tile),
        "an ordinary route cannot cross an automatic water contact");
  const MapGoal goal{112,contact.tile,false,{},0,contact.id,baked::object_identifier(*event)};
  const auto route=escape_plan(flags,112,contact.approach,goal,TargetKind::Infer);
  check(route.path.success&&route.path.step_count==1&&!route.path.required_trap&&!route.path.event_on_route&&
        !route.path.walk_phases.empty()&&route.path.walk_phases.back().cells.back()==contact.tile,
        "the explicitly selected water contact can be entered only at its actual level");
 }
}

void verify_escape(map_state::Flags flags)
{
 const auto& room=*baked::submap_by_map_id(284);
 const auto& grid=baked::grids(room);
 const auto* event=baked_by_entity_id(grid,4,baked::ObjType::Event,{1,12,9});
 if(!event) {check(false,"the real B1 world exit exists");return;}
 const auto raw=baked::object_identifier(*event);
 check(!baked::world_exit_at(grid,4,raw,12,9)&&baked::branching_world_exit_at(grid,4,raw,12,9),
       "both native world branches constitute one physical map exit");
 check(!baked::branching_world_exit_at(grid,4,raw,13,9),"the neighboring switch is not a map exit");
 const auto* first=baked::world_exit_at(grid,4,raw,12,9,1);
 const auto* merged=baked::world_exit_at(grid,4,raw,12,9,19);
 if(!first||!merged) {check(false,"the exact guarded world arrivals exist");return;}
 flags.current_map_id=284;
 flags.current_area_id=78;
 flags.scenario[407]=0;
 flags.scenario[408]=1;
 for(int state : {0,1}) {
  flags.scenario[125]=state;
  map_state::Resolver resolver(flags,fixture::records);
  check(resolver.consumed(room,*first)==(state!=0)&&resolver.consumed(room,*merged)==(state==0),
        "the real world flag selects only the native branch");
 }
 flags.scenario[125]=0;
 MapGoal exit{284,{1,12,9},false,{},0,4,raw};
 auto remote_state=flags;
 remote_state.current_map_id=285;
 map_state::Resolver resolver(remote_state,fixture::records);
 const auto listed=connected_objects_snapshot(285,resolver);
 check(std::count_if(listed.begin(),listed.end(),[](const auto& row) {
     return row.map_id==284&&row.entity_id==4&&row.world_exit&&row.dest_map_id==0;
 })==1,"B2's remote map-exit inventory has one branching world exit");
 const auto endpoint=[](const Planned& plan,Cell at) {
  return plan.path.success&&!plan.path.walk_phases.empty()&&!plan.path.walk_phases.back().cells.empty()&&
      plan.path.walk_phases.back().cells.back()==at&&!plan.path.required_trap;
 };
 const auto first_switch=escape_plan(flags,284,entry(284,2),exit,TargetKind::Transition);
 check(endpoint(first_switch,{1,17,18})&&first_switch.path.walk_phases.back().manual_after,
       "B1's far side guides to the southern face of the real opening switch");
 const auto stairs=escape_plan(flags,285,entry(285,1),exit,TargetKind::Transition);
 check(endpoint(stairs,{1,40,55})&&stairs.path.next_map_id==284&&stairs.pending.incoming_transition&&
       stairs.pending.incoming_transition->arrival==entry(284,2),"B2 leads to the verified B1 staircase arrival");
 flags.scenario[407]=1;
 flags.scenario[408]=0;
 const auto reset=escape_plan(flags,284,{1,17,18},exit,TargetKind::Transition);
 check(endpoint(reset,{1,13,10})&&reset.path.walk_phases.back().manual_after,
       "opened crossover leads to the southern face of the exit switch");
 flags.scenario[407]=0;
 const auto going_out=escape_plan(flags,284,{1,13,10},exit,TargetKind::Transition);
 check(endpoint(going_out,{1,12,9})&&going_out.path.step_count==2,
       "reset passage leaves two safe steps to the actual world exit");
 const MapGoal town{1,{1,58,196},false,{},0,85};
 const MapGoal bird{1,{1,99,192},false,{},5};
 for(const auto& goal : {town,bird}) {
  const auto kind=goal.transportation_id?TargetKind::Interact:TargetKind::Transition;
  const auto from_east=escape_plan(flags,1,{1,84,176},goal,kind);
  check(endpoint(from_east,{1,84,175})&&from_east.path.next_map_id==285&&
        from_east.pending.incoming_transition&&from_east.pending.incoming_transition->arrival==entry(285,1),
        "east world landing returns through B2 for a confirmed west-side goal");
  const auto return_stairs=escape_plan(flags,285,entry(285,1),goal,kind);
  check(endpoint(return_stairs,{1,40,55})&&return_stairs.path.next_map_id==284,
        "the retained west-side goal continues from B2 to B1");
  const auto return_switch=escape_plan(flags,284,entry(284,2),goal,kind);
  check(endpoint(return_switch,{1,17,18})&&return_switch.path.walk_phases.back().manual_after,
        "the retained west-side goal stages at the B1 crossover switch");
  const auto west_exit=escape_plan(flags,284,{1,13,10},goal,kind);
  check(endpoint(west_exit,{1,12,9})&&west_exit.path.next_map_id==1&&west_exit.pending.incoming_transition&&
        west_exit.pending.incoming_transition->arrival==Cell{1,76,178},"the cave route uses the west world arrival");
 }
 // The owner's world-map failure occurred on the isolated east landing.
 // The modeled parking cell is the same verified west-side forest used above.
 flags.scenario[47]=flags.scenario[56]=flags.scenario[364]=flags.scenario[415]=1;
 const auto* library_contact=baked_by_entity_id(baked::grids(*baked::submap_by_map_id(1)),
     32,baked::ObjType::Event,{1,79,119});
 check(library_contact!=nullptr,"the actual Library world return contact exists");
 if(!library_contact)return;
 MapGoal library{1,{1,79,119},false,{},0,32,baked::object_identifier(*library_contact)};
 library.storyline=true;
 library.allow_world_transit=true;
 const auto start=escape_plan(flags,1,{1,84,176},library,TargetKind::Infer);
 check(endpoint(start,{1,84,175})&&start.path.next_map_id==285,
       "after the B2 climb, Storyline uses the cave return if the Black Chocobo is reachable from the west");
 const auto stairs_to_library=escape_plan(flags,285,entry(285,1),library,TargetKind::Infer);
 check(endpoint(stairs_to_library,{1,40,55})&&stairs_to_library.path.next_map_id==284,
       "the Library objective follows the native staircase back to B1");
 const auto switch_to_library=escape_plan(flags,284,entry(284,2),library,TargetKind::Infer);
 check(endpoint(switch_to_library,{1,17,18})&&switch_to_library.path.walk_phases.back().manual_after,
       "the Library route gives the B1 switch as its next action");
 const auto west_to_library=escape_plan(flags,284,{1,13,10},library,TargetKind::Infer);
 check(endpoint(west_to_library,{1,12,9})&&west_to_library.path.next_map_id==1&&
       west_to_library.pending.incoming_transition&&west_to_library.pending.incoming_transition->arrival==Cell{1,76,178},
       "the Library route leaves B1 at the verified western landfall");
 const auto fly=escape_plan(flags,1,{1,76,178},library,TargetKind::Infer);
 check(endpoint(fly,{1,79,119})&&std::any_of(fly.path.walk_phases.begin(),fly.path.walk_phases.end(),[](const auto& phase) {
   return phase.vehicle_before==route_progress::VehicleAction::ConfirmBoard&&phase.transportation_id==5;
 }),"on the west the route boards the Black Chocobo and lands for the Library scene");
 const auto without_bird=escape_plan(flags,1,{1,84,176},library,TargetKind::Infer,false);
 check(!without_bird.path.success||without_bird.path.next_map_id!=285,
       "without a proved onward trip, Storyline does not send the party into the Jachol return loop");
}
bool journey(map_state::Flags& f,Cell& at,int expected,std::optional<Cell> skull={}){
 const auto p=advice(f,at);if(p.unknown||p.targets.empty())return false;
 for(int leg=0;leg<12;++leg){RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.locale=L"en";s.vehicle_shortcuts=false;s.candidates=p.targets;obstacles(s);
  if(door_open&&s.map_id==284)s.obstacles.erase(std::remove_if(s.obstacles.begin(),s.obstacles.end(),[](const auto& o){return o.id==6||o.id==7;}),s.obstacles.end());
  if(skull&&s.map_id==284){s.obstacles.erase(std::remove_if(s.obstacles.begin(),s.obstacles.end(),[](const auto& o){return o.id==8;}),s.obstacles.end());NativeObstacle o;o.type=int(baked::ObjType::Entity);o.id=8;o.cell=*skull;o.raw_name=p.targets.front().goal.raw_name;o.collision=1;s.obstacles.push_back(o);}
  Planned got;std::thread worker([&]{got=plan_snapshot(s);});worker.join();std::printf("Jachol guide map%d from%d,%d,%d selected%d success%d next%d %s %s\n",f.current_map_id,at.layer,at.x,at.y,got.goal.entity_id,got.path.success,got.path.next_map_id,text::to_utf8(got.path.reason).c_str(),text::to_utf8(got.path.full_description).c_str());
  if(!got.path.success||got.path.required_trap||got.goal.entity_id!=expected)return false;
  if(!follow_guide_walk(got.path,at,walked_tiles))return false;
  if(!got.path.next_map_id)return true;
  if(!got.pending.incoming_transition)return false;f.current_map_id=got.pending.incoming_transition->destination;at=got.pending.incoming_transition->arrival;f.local.fill(0);
 }return false;
}
}
int main(){using namespace jachol_fixture;std::setvbuf(stdout,nullptr,_IONBF,0);const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff5/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff5/mapstate.json"),fixture::records)||!json::parse(read("data/ff5/puzzles.json"),fixture::guide_recipes))return 2;fixture::game_id=game::Id::FF5;g_loaded=g_prepared=true;auto f=flags();f.scenario.fill(0);f.area.fill(0);f.local.fill(0);f.current_map_id=284;f.current_area_id=47;
 for(const auto& o:baked::grids(*baked::submap_by_map_id(284)).objects)if(o.entity_id()>=6&&o.entity_id()<=26)std::printf("OBJECT %d type%d %d,%d,%d\n",o.entity_id(),int(o.type),o.layer,o.tx,o.ty);
 check(route(f,entry(284),284,25).path.success,"fresh entry reaches the physical first wall control");
 f.scenario[407]=1;f.area[1]=1;
 const auto* guide=fixture::guide_recipes.get(L"jachol_guide");const auto* hold=guide->get(L"targets")->get(L"staging");const Cell center{1,int(hold->get(L"x")->n),int(hold->get(L"y")->n)};
 // Do not predict a TileAnimation transform from its rectangle anchor. All
 // route goals below use the actual moved native-object snapshot. Exercise
 // each native random column and the three nearby captured row placements.
 for(int i=0;i<8;++i){f.area[1]=i+1;const int column=int(guide->get(L"skull_columns")->arr[size_t(i)].n);
  for(int y=center.y-1;y<=center.y+1;++y)check(route(f,center,284,8,Cell{1,column,y}).path.success,"loaded real switch uses its actual moved pose");
  Cell nearby{1,column,center.y};check(advice(f,nearby).targets.size()==1&&advice(f,nearby).targets[0].goal.entity_id==8,"fresh nearby column selects the actual real switch");
 }
 check(advice(f,center,false).targets.empty(),"expired phase cannot offer timed movement");check(advice(f,center,true,true).targets.empty(),"hidden real control waits");
 f.area[1]=0;check(advice(f,center,true,true).note==L"Wait for the skull switch to appear.","initial hidden phase can wait before a random column exists");check(advice(f,center).unknown,"visible control with unknown column cannot publish a route");f.area[1]=4;
 f.scenario[407]=0;Cell at=entry(284);check(journey(f,at,25),"full actual entrance reaches the first wall switch");f.scenario[407]=1;check(journey(f,at,-1)&&at==center,"first wall operation reaches real invariant staging floor");
 check(journey(f,at,8,Cell{1,29,center.y}),"real native phase reaches its moved manual control");f.scenario[407]=0;f.scenario[408]=1;check(journey(f,at,6),"successful skull operation reaches the chest-door control");door_open=true;check(journey(f,at,-1)&&f.current_map_id==285,"actual hidden door allows the full second-floor native arrival");
 check(journey(f,at,11),"second-floor arrival reaches its actual scripted chest");f.scenario[435]=1;check(journey(f,at,5),"scripted chest receipt leads to the next real chest");f.treasure[105]=1;check(journey(f,at,6),"first treasure receipt leads to the remaining chest");f.treasure[106]=1;check(journey(f,at,10)&&advice(f,at).finish_map==1,"all actual chest receipts lead to the native first-world climb");f.scenario[125]=1;check(advice(f,at).finish_map==173,"later-world climb retains the full Bal basement return");
 auto unknown=f;unknown.scenario[435].reset();check(advice(unknown,at).unknown,"missing chest receipt cannot skip its operation");check(fixture::wrong_owner==0,"Jachol model/routes stay on owned worker data");
 door_open=false;verify_escape(f);verify_town_currents(f);
 std::printf("Jachol %d checks/%d walked tiles/%d failures\n",checks,walked_tiles,errors);return errors||fixture::wrong_owner?1:0;}
