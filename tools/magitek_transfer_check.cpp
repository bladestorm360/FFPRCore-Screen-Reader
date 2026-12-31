// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Real factory grids and the production planner; no game loaded/native call.
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
namespace magitek {
using namespace field;using namespace baked_nav;
RouteSnapshot capture(int map,Cell start,Cell goal,bool late=false,int opened=-1,
                      const std::vector<int>& receipts={}){
 map_state::Flags f;f.scenario.fill(1);for(int bit=183;bit<=194;++bit)f.scenario[size_t(bit)]=0;f.scenario[297]=0;f.treasure.fill(0);f.global.fill(0);f.global[0]=2;f.global[5]=1;f.area.fill(0);f.local.fill(0);f.current_map_id=map;
 f.scenario[194]=late?1:0;
 for(const int receipt:receipts)f.scenario[size_t(receipt)]=1;
 if(opened>=0)f.treasure[size_t(opened)]=1;
 const auto* room=baked::submap_by_map_id(map);const auto* meta=fixture::records.get(baked::str(room->name));f.current_area_id=int(meta->get(L"area_id")->n);
 RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=map;s.submap=room;s.layer=start.layer;s.position=world_of_cell(*room,start);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.goal.map_id=map;s.goal.cell=goal;s.kind=TargetKind::Spot;
 for(const auto& source:baked::grids(*room).objects){
  if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||source.type==baked::ObjType::Warp||!s.state.active(*room,source,true))continue;
  const auto o=s.state.effective(*room,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);
 }return s;
}

const baked::Object* find_actor(int map, baked::ObjType type, int id)
{
 const auto& actors=baked::grids(*baked::submap_by_map_id(map)).objects;
 const auto found=std::find_if(actors.begin(),actors.end(),[&](const auto& actor){
  return actor.type==type&&(type==baked::ObjType::PointIn?actor.a:actor.entity_id())==id;
 });
 return found==actors.end()?nullptr:&*found;
}

Planned plan_chest(int map, const baked::Object& entry, const baked::Object& chest, bool late)
{
 const Cell goal{chest.layer,chest.tx,chest.ty};
 auto snapshot=capture(map,{entry.layer,entry.tx,entry.ty},goal,late);
 snapshot.goal.entity_id=chest.entity_id();
 snapshot.goal.raw_name=baked::object_identifier(chest);
 snapshot.goal.object_type=int(chest.type);
 snapshot.kind=TargetKind::Interact;
 Planned planned;
 std::thread worker([&]{planned=plan_snapshot(snapshot);});
 worker.join();
 const auto& path=planned.path;
 std::printf("Factory chest map%d actor%d from%d,%d,%d success%d next%d trap%d event%d\n",
             map,chest.entity_id(),entry.layer,entry.tx,entry.ty,path.success,path.next_map_id,
             path.required_trap,path.event_on_route);
 return planned;
}

void observe_crane(RouteSnapshot& snapshot, int crane_x)
{
 if(!ff6_factory::first_floor(snapshot.map_id))return;
 if(crane_x==0) {
  std::erase_if(snapshot.obstacles,[](const auto& actor){return actor.npc&&actor.id==52;});
  return;
 }
 for(auto& actor:snapshot.obstacles)
  if(actor.npc&&actor.id==52) {
   actor.cell.x=crane_x;
   actor.movement_known=actor.wanders=true;
  }
}

bool crane_arrival(const Phase& phase, const TrapVisit& hop, int observed_x)
{
 const bool west=hop.x==5;
 const Cell stand{1,west?4:9,22};
 const Cell landing{1,west?9:4,22};
 if((!west&&hop.x!=8)||hop.y!=22||hop.entry!=stand||hop.arrival!=landing||
    phase.cells.empty()||phase.cells.back()!=stand||!phase.manual_after||phase.native_interaction_prompt||
    phase.arrival_direction!=(west?1:3)||
    !phase.action_after.starts_with(west?L"Face East.":L"Face West.")||
    phase.action_after.find(L"Wait for the crane to reach your side")==std::wstring::npos)return false;
 const auto& target=phase.arrival_interaction;
 return observed_x==hop.x ? target&&target->entity_id==52&&target->continue_route&&
     target->object_type==int(baked::ObjType::NPC)&&target->cell==Cell{1,hop.x,22} : !target;
}

bool follow_route(int map, Cell at, MapGoal goal, TargetKind kind, int opened = -1,
                  Cell* final_stance = nullptr, int crane_bank = 5, int required_crane_dock = 0)
{
 Pending pending;
 for(int leg=0;leg<12;++leg) {
  auto snapshot=capture(map,at,goal.cell,map==643,opened);
  observe_crane(snapshot,crane_bank);
  snapshot.goal=goal;
  snapshot.kind=kind;
  snapshot.pending=std::move(pending);
  Planned planned;
  std::thread worker([&]{planned=plan_snapshot(snapshot);});
  worker.join();
  const auto& path=planned.path;
  const auto handoff=planned.pending.incoming_transition;
  std::printf("Factory route %d/%d leg%d from%d/%d,%d,%d success%d next%d actor%d trap%d %s\n",
              goal.map_id,goal.entity_id,leg,map,at.layer,at.x,at.y,path.success,path.next_map_id,
              handoff?handoff->entity_id:-1,path.required_trap,text::to_utf8(path.reason).c_str());
  if(!path.success||path.required_trap||path.walk_phases.empty())return false;
  if(map==397)for(const auto& phase:path.walk_phases)
   for(size_t i=1;i<phase.cells.size();++i)
    if(phase.cells[i-1]==Cell{0,10,27}&&phase.cells[i]==Cell{2,9,27})return false;
  if(!path.next_map_id) {
   if(required_crane_dock)return false;
   if(final_stance&&!path.walk_phases.back().cells.empty())*final_stance=path.walk_phases.back().cells.back();
   if(kind==TargetKind::Spot)return map==goal.map_id&&!path.walk_phases.back().cells.empty()&&
                                    path.walk_phases.back().cells.back()==goal.cell;
   const auto& contact=path.walk_phases.back().arrival_interaction;
   const auto* chest=find_actor(goal.map_id,baked::ObjType::TreasureBox,goal.entity_id);
   return map==goal.map_id&&chest&&contact&&contact->entity_id==goal.entity_id&&
          contact->cell==Cell{chest->layer,chest->tx,chest->ty};
  }
  if(!handoff||handoff->destination!=path.next_map_id)return false;
  if(ff6_factory::first_floor(map)&&handoff->entity_id==52) {
   if(!crane_arrival(path.walk_phases.back(),*handoff,crane_bank))return false;
   if(handoff->x==required_crane_dock)required_crane_dock=0;
   crane_bank=13-handoff->x; // simulation of the crossing, not a graph prerequisite
  }
  if(map!=handoff->destination&&ff6_factory::first_floor(handoff->destination))crane_bank=5;
  map=handoff->destination;
  at=handoff->arrival;
  snapshot.pending=std::move(planned.pending);
  {
   SnapshotScope scope(snapshot);
   note_trap_start(handoff->map_id,handoff->entry);
   if(!snapshot.pending.incoming_transition->observed)return false;
   record_map_arrival(map,at);
  }
  pending=std::move(snapshot.pending);
  if(pending.incoming_transition)return false;
 }
 return false;
}

MapGoal chest_goal(int map,const baked::Object& chest)
{
 MapGoal goal;
 goal.map_id=map;
 goal.cell={chest.layer,chest.tx,chest.ty};
 goal.entity_id=chest.entity_id();
 goal.raw_name=baked::object_identifier(chest);
 goal.object_type=int(chest.type);
 return goal;
}

bool follow_factory_pickup(int map, Cell at, const MapGoal& goal, std::vector<int> receipts={}, int crane_x=5)
{
 using Type=baked::ObjType;
 const auto has=[&](int flag){return std::find(receipts.begin(),receipts.end(),flag)!=receipts.end();};
 Pending pending;
 bool conveyor=false;
 bool jumped=false;
 for(int leg=0;leg<18;++leg) {
  auto snapshot=capture(map,at,goal.cell,false,-1,receipts);
  observe_crane(snapshot,crane_x);
  snapshot.goal=goal;
  snapshot.kind=TargetKind::Interact;
  snapshot.pending=std::move(pending);
  if(map==397&&conveyor)
   std::erase_if(snapshot.obstacles,[](const auto& actor){
    return actor.id==42||actor.id==43||actor.id==60||actor.id==63;
   });
  if(map==398&&has(184))
   for(auto& actor:snapshot.obstacles)if(actor.id==14&&actor.type==int(Type::Entity))actor.cell={1,12,9};
  Planned planned;
  std::thread worker([&]{planned=plan_snapshot(snapshot);});
  worker.join();
  const auto& path=planned.path;
  const auto crossing=planned.pending.incoming_transition;
  const auto* end=path.walk_phases.empty()?nullptr:&path.walk_phases.back();
  std::printf("Factory pickup %d/%d leg%d from%d/%d,%d,%d success%d next%d actor%d script%s reason%s\n",
       goal.map_id,goal.entity_id,leg,map,at.layer,at.x,at.y,path.success,path.next_map_id,crossing?crossing->entity_id:-1,
       end?text::to_utf8(end->field_action_script).c_str():"",text::to_utf8(path.reason).c_str());
  if(!path.success||!end||end->cells.empty()||path.required_trap||path.npc_approach||
      path.reason==L"Story gated"||planned.goal.map_id!=goal.map_id||planned.goal.entity_id!=goal.entity_id) return false;
  if(map==397&&conveyor)
   for(const auto& phase:path.walk_phases)
    for(size_t i=1;i<phase.cells.size();++i) {
     const auto from=phase.cells[i-1];
     const bool on_belt=from.layer==1&&((from.x==23&&(from.y==17||from.y==18))||
                           (from.y==17&&from.x>=29&&from.x<=39));
     if(on_belt&&phase.cells[i]!=Cell{1,from.x+1,from.y})return false;
    }
  pending=std::move(planned.pending);
  if(pending.valid&&(pending.goal.map_id!=goal.map_id||pending.goal.entity_id!=goal.entity_id))return false;
  if(map==397&&!has(183)&&std::any_of(end->cells.begin(),end->cells.end(),[](const Cell& cell){
       return cell.layer==1&&cell.y==32&&cell.x>=40&&cell.x<=42;
     })) {
   receipts.push_back(183);
   at={1,39,31};
   pending.incoming_transition.reset();
   continue;
  }
  if(path.next_map_id) {
   if(!crossing||crossing->destination!=path.next_map_id)return false;
   const auto hop=*crossing;
   if(ff6_factory::first_floor(map)&&hop.entity_id==52) {
    if(!crane_arrival(*end,hop,crane_x))return false;
    crane_x=13-hop.x;
   }
   if(map==397&&hop.entity_id==62&&hop.arrival==Cell{1,40,30})jumped=true;
   if(map==397&&hop.destination==398&&(!end->native_interaction_prompt||(conveyor&&!jumped)))return false;
   map=hop.destination;
   at=hop.arrival;
   snapshot.pending=std::move(pending);
   {
    SnapshotScope scope(snapshot);
    note_trap_start(hop.map_id,hop.entry);
    record_map_arrival(map,at);
   }
   pending=std::move(snapshot.pending);
   if(pending.incoming_transition)return false;
   continue;
  }
  const auto& contact=end->arrival_interaction;
  if(map==goal.map_id) {
   const bool ready=map==401?has(190):!has(goal.entity_id==1?190:189);
   return ready&&contact&&contact->cell==goal.cell&&contact->entity_id==goal.entity_id&&
          contact->object_type==goal.object_type;
  }
  if(!contact||!contact->continue_route||!end->manual_after)return false;
  at=end->cells.back();
  if(map==397&&!end->native_interaction_prompt&&end->field_action_script==L"sc_e_0389"&&
     (contact->entity_id==42||contact->entity_id==43)) {
   conveyor=true;
  } else if(map==398&&end->native_interaction_prompt&&contact->entity_id==13&&end->field_action_script==L"sc_e_0394") {
   if(has(184)) receipts.push_back(185);
   else {
    receipts.push_back(184);
    at.x+=5; // The native encounter moves the player east before battle.
   }
  } else if(map==398&&end->native_interaction_prompt&&contact->entity_id==14&&end->field_action_script==L"sc_e_0397") {
   receipts.push_back(186);
  } else if(map==398&&end->native_interaction_prompt&&contact->entity_id==1&&end->field_action_script==L"sc_e_0400") {
   receipts.push_back(190);
  } else return false;
 }
 return false;
}
}
int main(){using namespace magitek;int failures=0,cases=0,arcs=0,approaches=0;std::setvbuf(stdout,nullptr,_IONBF,0);const auto read=[](const char*p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto expect=[&](bool ok,const char* reason,int map,int id){++cases;if(!ok){++failures;std::printf("FAIL map%d control%d %s\n",map,id,reason);}};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
 const auto* research_chest=find_actor(401,baked::ObjType::TreasureBox,6);
 if(!research_chest)return 2;
 const auto research_goal=chest_goal(401,*research_chest);
 for(int crane_x:{5,6,7,8,0}) {
  auto snapshot=capture(396,{1,4,25},research_goal.cell);
  observe_crane(snapshot,crane_x);
  snapshot.goal=research_goal;
  snapshot.kind=TargetKind::Interact;
  BrowsePlanned result;
  std::thread worker([&]{result=plan_browse_snapshot(snapshot);});
  worker.join();
  expect(!result.route.direct&&!result.route.via_map_id&&result.route.reason==L"Passage required",
         "the chest browse row reports a passage while explicit directions retain the crane procedure",396,crane_x);
  expect(follow_factory_pickup(396,{1,4,25},research_goal,{},crane_x),
         "the reported route reaches the Research Facility chest at any sampled pose",396,crane_x);
 }
 expect(follow_factory_pickup(397,{1,22,18},research_goal),"B1 entrance reaches the Research Facility chest",397,6);
 expect(follow_factory_pickup(398,{1,13,10},research_goal,{183,184,185,188}),
        "right doorway needs only its own pickup before the chest route continues",398,6);
 expect(follow_factory_pickup(401,{1,33,10},research_goal,{183,184,185,188,190}),
        "the Facility entrance reaches the chest without a later story receipt",401,6);
 for(int id:{1,11}) {
  const auto* crystal=find_actor(398,baked::ObjType::AnimEntity,id);
  if(!crystal)return 2;
  const auto goal=chest_goal(398,*crystal);
  const std::vector<int> receipts{183,184,185,187,188,id==1?189:190};
  auto snapshot=capture(397,{1,17,28},goal.cell,false,-1,receipts);
  snapshot.goal=goal;snapshot.kind=TargetKind::Interact;
  BrowsePlanned browse;
  std::thread worker([&]{browse=plan_browse_snapshot(snapshot);});worker.join();
  expect(browse.goal.map_id==398&&browse.goal.entity_id==id&&!browse.route.direct&&
         browse.route.reason.find(L"Activate the conveyor")==std::wstring::npos,
         "browsing keeps the crystal’s real floor and leaves the conveyor action to navigation",398,id);
  expect(follow_factory_pickup(397,{1,17,28},goal,receipts),
         "Autowalk returns to the selected crystal from the Hook's exact landing",398,id);
  expect(follow_factory_pickup(398,{1,13,10},goal,receipts),
         "a local crystal approach reaches the native pickup after the battle",398,id);
 }
 for(int map:{396,643}) {
  constexpr Cell east_approach{1,10,22};
  const auto* west_chest=find_actor(map,baked::ObjType::TreasureBox,28);
  if(!west_chest)return 2;
  const auto west_goal=chest_goal(map,*west_chest);
  const MapGoal east_goal{map,east_approach};
  for(int crane_x:{5,6,7,8,0}) {
   Cell west_stance{};
   const bool reached=follow_route(map,east_approach,west_goal,TargetKind::Interact,-1,&west_stance,crane_x,8);
   expect(reached,"westbound crane ride reaches the exact chest after landing",map,crane_x);
   if(reached)
    expect(follow_route(map,west_stance,east_goal,TargetKind::Spot,121,nullptr,crane_x,5),
           "eastbound crane ride returns to the starting approach",map,crane_x);
  }
 }
 {
  struct Control { int map, actor; Cell approach, landing; };
  for(const auto [map,id,start,landing]:{
      Control{396,39,{2,10,52},{1,10,58}},Control{643,39,{2,10,52},{1,10,58}},
      Control{396,45,{1,6,32},{1,6,27}},Control{643,45,{1,6,32},{1,6,27}},
      Control{397,41,{1,41,41},{2,42,38}}}) {
   const auto* source=find_actor(map,baked::ObjType::Entity,id);
   if(!source)return 2;
   const Cell contact{source->layer,source->tx,source->ty};
   auto snapshot=capture(map,start,landing,map==643);
   Planned result;
   std::thread worker([&]{result=plan_snapshot(snapshot);});
   worker.join();
   const auto& path=result.path;
   const auto& receipt=result.pending.incoming_transition;
   expect(path.success&&path.next_map_id==map&&receipt&&receipt->arrival==landing,
          "the lift or escalator is the planned transfer to the real native landing",map,id);
   const auto* phase=path.walk_phases.empty()?nullptr:&path.walk_phases.back();
   expect(phase&&phase->manual_after&&phase->arrival_direction<0&&!phase->cells.empty()&&
          phase->cells.back()==contact&&phase->arrival_interaction&&
          phase->arrival_interaction->entity_id==id&&phase->arrival_interaction->cell==contact,
          "the native Confirm stop is on the control tile and requires no facing",map,id);
  }
  const auto& objects=baked::grids(*baked::submap_by_map_id(396)).objects;
  const auto chest=std::find_if(objects.begin(),objects.end(),[](const auto& object){
   return object.type==baked::ObjType::TreasureBox&&object.tx==7&&object.ty==44;
  });
  expect(chest!=objects.end()&&follow_route(396,{2,10,52},chest_goal(396,*chest),TargetKind::Interact),
         "the recorded stalled escalator approach can continue across the landing to the selected chest",396,39);
 }
 {
  // The user's actual entrance, upper Ether ledge and southern Remedy chest.
  constexpr Cell entry{1,28,8}, ether{2,17,28}, remedy{1,24,52};
  const auto* stairs=find_actor(397,baked::ObjType::PointIn,1);
  if(!stairs)return 2;
  MapGoal main_room;
  main_room.map_id=397;
  main_room.cell={stairs->layer,stairs->tx,stairs->ty};
  for(int map:{396,397})for(const auto& chest:baked::grids(*baked::submap_by_map_id(map)).objects) {
   if(chest.type!=baked::ObjType::TreasureBox)continue;
   const auto goal=chest_goal(map,chest);
   Cell stance{};
   const bool reached=follow_route(396,entry,goal,TargetKind::Interact,-1,&stance);
   expect(reached,"first-visit entrance reaches the exact chest",map,chest.entity_id());
   if(reached)expect(follow_route(map,stance,main_room,TargetKind::Spot),
                     "chest approach can return to the B1 entrance",map,chest.entity_id());
   if(map==396&&(chest.entity_id()==28||chest.entity_id()==9))
    expect(follow_route(396,ether,goal,TargetKind::Interact,122),"reported upper ledge reaches each flagged chest",map,chest.entity_id());
  }
  expect(follow_route(396,remedy,main_room,TargetKind::Spot,125),
         "reported southern chest area exits by its real moving platform",396,40);
  const auto* opened=find_actor(396,baked::ObjType::TreasureBox,7);
  const auto* balcony=find_actor(396,baked::ObjType::TreasureBox,9);
  if(!opened||!balcony)return 2;
  for(int bank:{5,6,7,8}) {
   auto goal=chest_goal(396,*opened);
   // The browse request initially supplies the map's default layer. Native
   // observation must recover the actual upper-layer chest even when open.
   goal.cell.layer=1;
   expect(follow_route(396,remedy,goal,TargetKind::Interact,122,nullptr,bank),
          "reported opened chest stays reachable across crane poses and room reload",396,bank);
  }
  const auto balcony_goal=chest_goal(396,*balcony);
  expect(follow_route(397,{0,9,27},balcony_goal,TargetKind::Interact),
         "reported B1 lower-duct displacement recovers onto the upper stair and reaches 1F",397,94);
  const auto* west_chest=find_actor(397,baked::ObjType::TreasureBox,30);
  if(!west_chest)return 2;
  const auto west_goal=chest_goal(397,*west_chest);
  const auto* b1=baked::submap_by_map_id(397);
  const auto& b1_grid=baked::grids(*b1);
  const Cell duct_west{0,8,27};
  const Cell foot{1,10,28}, stair{2,9,27};
  const auto movement=walk_request(*b1,foot);
  expect(baked_route::layer_after_step(*b1,b1_grid,foot,stair.x,stair.y)==stair.layer&&
         baked_route::edge_allowed(movement,b1_grid,foot,stair),
         "the upper staircase ascends diagonally from its real ground foot",397,94);
  expect(baked_route::layer_after_step(*b1,b1_grid,stair,foot.x,foot.y)==foot.layer&&
         baked_route::edge_allowed(movement,b1_grid,stair,foot),
         "the reverse staircase uses the same upper rail before switching to ground",397,77);
  const Cell upper_turn{2,7,25}, solid_side{2,8,25};
  expect(baked_route::layer_after_step(*b1,b1_grid,upper_turn,solid_side.x,solid_side.y)==2&&
         !baked_route::edge_allowed(movement,b1_grid,upper_turn,solid_side),
         "the overlapping duct switch cannot open the solid side of the catwalk",397,104);
  expect(follow_route(397,{2,12,7},main_room,TargetKind::Spot),
         "the upper B1 door has a complete stair return to the main floor",397,77);
  expect(baked_route::layer_after_step(*b1,b1_grid,duct_west,9,27)==0,
         "the observed eastbound move from the lower west duct stays on the lower plane",397,94);
  for(Cell origin:{Cell{0,9,27},duct_west}) {
   auto snapshot=capture(397,origin,west_goal.cell);
   snapshot.goal=west_goal;
   snapshot.kind=TargetKind::Interact;
   Planned result;
   std::thread walk([&]{result=plan_snapshot(snapshot);});
   walk.join();
   std::printf("B1 west chest from %d,%d,%d",origin.layer,origin.x,origin.y);
   bool phantom_ascent=false;
   for(const auto& phase:result.path.walk_phases) {
    for(size_t i=0;i<phase.cells.size();++i) {
     const auto& cell=phase.cells[i];
     std::printf(" %d,%d,%d",cell.layer,cell.x,cell.y);
     if(i && phase.cells[i-1]==duct_west && cell==Cell{2,9,27})phantom_ascent=true;
    }
   }
   std::printf("\n");
   const auto& phases=result.path.walk_phases;
   const auto approach=phases.empty()?std::optional<route_progress::InteractionTarget>{}:phases.back().arrival_interaction;
   expect(result.path.success&&!result.path.next_map_id&&!phantom_ascent&&approach&&approach->entity_id==30,
          "same-floor chest follows the lower duct's real walking connection",397,30);
  }
  auto inventory=capture(397,main_room.cell,{});
  std::vector<RemoteObject> remote;
  std::thread worker([&]{remote=connected_objects_snapshot(397,inventory.state,{});});
  worker.join();
  int cranes=0;
  for(const auto& actor:remote)if(ff6_factory::crane(actor.map_id,actor.entity_id,actor.raw_name)) {
   ++cranes;
   expect(actor.type==baked::ObjType::NPC,"only the physical crane supplies a destination row",396,52);
  }
  expect(cranes==1,"the two bank arcs do not create a second crane in the cross-floor list",396,52);
 }
 {
  const auto* room=baked::submap_by_map_id(643);
  const auto& grid=baked::grids(*room);
  // The post-194 Vector transfer sc_e_1109 uses PointIn1. This variant
  // omits ladder46 and the stair31 that reach the lower platform.
  const auto entry=std::find_if(grid.objects.begin(),grid.objects.end(),[](const auto& o){
      return o.type==baked::ObjType::PointIn&&o.a==1;
  });
  expect(entry!=grid.objects.end(),"reviewed Vector arrival exists",643,1);
  const auto* second_floor=baked::submap_by_map_id(397);
  const auto& above=baked::grids(*second_floor);
  expect(std::any_of(above.objects.begin(),above.objects.end(),[](const auto& o){
      return o.type==baked::ObjType::GotoMap&&o.a==396&&o.b==2;
  }),"the second-floor return enters the original factory variant",397,2);
  if(entry!=grid.objects.end())for(const int id:{2,10,11,13}){
   const auto exit=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& o){
       return o.type==baked::ObjType::GotoMap&&o.entity_id()==id;
   });
   expect(exit!=grid.objects.end(),"exact exit actor exists in the later variant",643,id);
   if(exit==grid.objects.end())continue;
   auto snapshot=capture(643,{entry->layer,entry->tx,entry->ty},{exit->layer,exit->tx,exit->ty},true);
   snapshot.goal.entity_id=id;
   snapshot.goal.raw_name=baked::object_identifier(*exit);
   snapshot.goal.object_type=int(exit->type);
   snapshot.kind=TargetKind::Transition;
   Planned route;
   std::thread worker([&]{route=plan_snapshot(snapshot);});
   worker.join();
   expect(route.path.success==(id==13),"only the Vector exit is reachable from the late arrival",643,id);
  }
 }
 {
  const auto* early_entry=find_actor(396,baked::ObjType::PointIn,1);
  const auto* late_entry=find_actor(643,baked::ObjType::PointIn,1);
  expect(early_entry&&late_entry,"factory variants retain their native entrance",396,1);
  struct ChestCase { int actor; int flag; int passage; };
  constexpr ChestCase chests[]{{7,122,31},{22,123,46},{24,124,42},{26,125,42}};
  if(early_entry&&late_entry)for(const auto [id,flag,passage]:chests){
   const auto* early=find_actor(396,baked::ObjType::TreasureBox,id);
   const auto* late=find_actor(643,baked::ObjType::TreasureBox,id);
   expect(early&&late,"same treasure actor exists in both factory variants",396,id);
   if(!early||!late)continue;
   expect(early->a==late->a&&early->b==late->b&&early->d==late->d&&
          early->layer==late->layer&&early->tx==late->tx&&early->ty==late->ty,
          "factory variants share the treasure identity, interaction and position",396,id);
   const Cell goal{early->layer,early->tx,early->ty};
   auto before=capture(396,goal,goal,false,flag);
   auto after=capture(643,goal,goal,true,flag);
   expect(before.state.treasure_opened(*before.submap,*early).value_or(false)&&
          after.state.treasure_opened(*after.submap,*late).value_or(false),
          "opening either variant records the same native treasure flag",396,id);
   const auto* arc=find_actor(396,baked::ObjType::Warp,passage);
   const auto* landing=arc?find_actor(396,baked::ObjType::PointIn,arc->b):nullptr;
   expect(landing!=nullptr,"the passage has the exact native landing",396,id);
   if(landing){
    const auto route=plan_chest(396,*landing,*early,false);
    const auto& path=route.path;
    expect(path.success&&!path.required_trap&&!path.event_on_route&&!path.next_map_id&&
           !path.walk_phases.empty()&&path.walk_phases.back().arrival_interaction&&
           path.walk_phases.back().arrival_interaction->entity_id==id&&
           path.walk_phases.back().arrival_interaction->cell==goal&&
           path.walk_phases.back().arrival_interaction->object_type==int(early->type),
           "the native passage landing reaches the exact chest",396,id);
   }
   expect(!plan_chest(643,*late_entry,*late,true).path.success,
          "the later Vector entry cannot reach the lower chest",643,id);
  }
 }
 for(int map:{396,643,397}){const auto* room=baked::submap_by_map_id(map);const auto& grid=baked::grids(*room);
  for(const auto& arc:grid.objects){
   if(arc.type!=baked::ObjType::Warp)continue;const int id=arc.entity_id();
   if(!(map==396&&(id==46||id==57||id==33||id==31||id==29||id==42))&&!(map==643&&(id==57||id==33||id==29))&&!(map==397&&id==62))continue;
   ++arcs;const baked::Object* source=nullptr,*arrival=nullptr;
   for(const auto&o:grid.objects){if(o.type!=baked::ObjType::Warp&&o.type!=baked::ObjType::PointIn&&o.entity_id()==id&&baked::object_identifier(o)==baked::object_identifier(arc))source=&o;if(o.type==baked::ObjType::PointIn&&o.a==arc.b)arrival=&o;}
   expect(source&&arrival,"one actual native control and landing resolve",map,id);if(!source||!arrival)continue;
   const bool manual=source->type==baked::ObjType::Entity;const Cell goal{arrival->layer,arrival->tx,arrival->ty};
   for(int side=0;side<4;++side){if(manual&&!(((arc.d>>8)&15)&(1<<side)))continue;if(!manual&&side)continue;
    constexpr int dx[]{0,1,0,-1},dy[]{-1,0,1,0};Cell start{source->layer,source->tx+(manual?dx[side]:0),source->ty+(manual?dy[side]:0)};
    if(!baked::walkable(grid,start.layer,start.x,start.y,true))continue;++approaches;
    auto snapshot=capture(map,start,goal);Planned plan;std::thread worker([&]{plan=plan_snapshot(snapshot);});worker.join();
    // The existing manual-travel owner uses incoming_trap for a manual warp;
    // its name does not imply that the route requires an actual trap.
    const auto receipt=plan.pending.incoming_transition?plan.pending.incoming_transition:plan.pending.incoming_trap;
    std::printf("Factory arc map%d control%d side%d from%d,%d,%d to%d,%d,%d success%d via%d receipt%d\n",map,id,side,start.layer,start.x,start.y,goal.layer,goal.x,goal.y,plan.path.success,plan.path.next_map_id,receipt?receipt->entity_id:-1);
    expect(plan.path.success&&!plan.path.required_trap,"physical native passage is usable",map,id);
    if(plan.path.next_map_id){expect(receipt&&receipt->destination==map,"continuation retains current native map",map,id);if(receipt)expect(receipt->arrival==goal,"native landing matches destination",map,id);}
    if(manual&&plan.path.success&&plan.path.next_map_id)expect(!plan.path.walk_phases.empty()&&plan.path.walk_phases.back().manual_after,"native action remains manual",map,id);
    if(manual&&receipt&&plan.path.success&&plan.path.next_map_id){
     snapshot.pending=plan.pending;SnapshotScope scope(snapshot);const auto previous=snapshot.pending.completed_transitions.size();
     record_map_arrival(map,goal);expect(snapshot.pending.completed_transitions.size()==previous,"arrival cannot complete an unstarted native action",map,id);
     expect(note_trap_start(map,receipt->entry),"real manual operation marks same-floor crossing started",map,id);
     record_map_arrival(map,goal);expect(snapshot.pending.completed_transitions.size()==previous+1&&!snapshot.pending.incoming_transition,"exact native landing completes one receipt",map,id);
    }
   }
   if(map==396&&id==46){auto before=capture(map,{1,28,8},goal);auto after=capture(map,{1,28,8},goal,true);expect(before.state.active(*room,arc)&&!after.state.active(*room,arc),"native194 removal keeps old ladder unavailable",map,id);}
  }
  if(map==397)continue;
  for(int id:{46,57,33,31,29}){const baked::Object* control=nullptr;for(const auto&o:grid.objects)if(o.type==baked::ObjType::Entity&&o.entity_id()==id){control=&o;break;}if(!control)continue;
   std::printf("Factory map%d control%d at%d,%d,%d mask%d\n",map,id,control->layer,control->tx,control->ty,control->d);
  }
  const auto* meta=fixture::records.get(baked::str(room->name));std::printf("Factory map%d area%d\n",map,int(meta->get(L"area_id")->n));
  Cell entry{};for(const auto&o:grid.objects)if(o.type==baked::ObjType::PointIn&&o.a==1){entry={o.layer,o.tx,o.ty};break;}
  for(Cell goal:{Cell{1,10,45},Cell{1,11,13},Cell{1,11,18},Cell{2,14,51}}){auto s=capture(map,entry,goal);Planned result;std::thread worker([&]{result=plan_snapshot(s);});worker.join();
   std::printf("Factory map%d from%d,%d,%d to%d,%d,%d walk%d known%d success%d next%d reason%s\n",map,entry.layer,entry.x,entry.y,goal.layer,goal.x,goal.y,baked::walkable(grid,goal.layer,goal.x,goal.y,true),s.state.known(*room),result.path.success,result.path.next_map_id,text::to_utf8(result.path.reason).c_str());
  }
 }expect(arcs==12,"all authored native links are covered",0,0);std::printf("Factory:%d arcs/%d approaches/%d assertions/%d failures/owner%d\n",arcs,approaches,cases,failures,fixture::wrong_owner.load());return failures||fixture::wrong_owner?1:0;
}
