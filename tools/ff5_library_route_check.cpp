// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Native Library ordinary-gate and physical-operation witnesses. The former
// fixture assumed every target was reachable before its shelf was operated.
// Keep those nine static profiles as direct-planning controls, then require
// every same target on a physical native journey from the fresh entrance.
// Source-bearing comparison programs remain external to every Git tree.
#define FFPR_LIBRARY_PRODUCTION_CHECK
#include "ff5_library_policy_check.cpp"
#include "guide_walk_fixture.h"
#include <chrono>
namespace {
int failures=0,cases=0,walked=0;
struct Witness {const char* name;int map,target_map,entity;std::vector<int> completed;bool gated;};
const std::vector<Witness> witnesses{
 {"initial shelf",275,275,20,{},true},
 {"Ifrit after shelf",275,279,4,{396},true},
 {"Ifrit room",279,279,4,{396},false},
 {"return fire seal",279,278,17,{48,396},false},
 {"lower shelf",278,277,31,{48,163,396},false},
 {"lower maze",277,281,16,{48,163,396,397},true},
 {"maze initial control",281,281,16,{48,163,396,397},true},
 {"maze blocking book",281,281,14,{48,163,396,397},true},
 {"Byblos approach",282,283,7,{48,163,396,397},false}
};
void witness(const Witness& spec){
 const auto [name,initial_map,target_map,entity,completed,expected_gate]=spec;int map=initial_map;
 using namespace field;using namespace baked_nav;map_state::Flags flags;flags.scenario.fill(0);flags.local.fill(0);flags.area.fill(0);flags.global.fill(0);flags.treasure.fill(0);
 for(int bit:completed)flags.scenario[bit]=1;flags.current_map_id=map;
 const auto* room=baked::submap_by_map_id(map);const auto* dest=baked::submap_by_map_id(target_map);map_state::Resolver state(flags,fixture::records);
 const auto* entry=point_in(*room,1,state);if(!entry){++failures;return;}
 const auto& objects=baked::grids(*dest).objects;const auto actor=std::find_if(objects.begin(),objects.end(),[&](const auto& o){return o.entity_id()==entity&&o.type!=baked::ObjType::Warp;});
 if(actor==objects.end()){++failures;return;}
 MapGoal goal;goal.map_id=target_map;goal.entity_id=entity;goal.raw_name=baked::object_identifier(*actor);goal.cell={actor->layer,actor->tx,actor->ty};goal.examine=!baked_route::step_event(*actor);
 Cell at{entry->layer,entry->tx,entry->ty};Pending pending;bool reached=false,gated=false;
 for(int hop=0;hop<32;++hop){
  flags.current_map_id=map;RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));snapshot.map_id=map;snapshot.submap=baked::submap_by_map_id(map);snapshot.position=world_of_cell(*snapshot.submap,at);snapshot.layer=at.layer;
  snapshot.vehicle={true,1,1,{}};snapshot.goal=goal;snapshot.kind=goal.examine?TargetKind::Interact:TargetKind::Spot;snapshot.locale=L"en";snapshot.pending=pending;
  for(const auto& original:baked::grids(*snapshot.submap).objects){
   if(original.type==baked::ObjType::Warp||original.type==baked::ObjType::GotoMap||original.type==baked::ObjType::PointIn||!snapshot.state.active(*snapshot.submap,original))continue;
   const auto o=snapshot.state.effective(*snapshot.submap,original);NativeObstacle n;n.id=o.entity_id();n.type=int(o.type);n.raw_name=baked::object_identifier(original);n.cell={o.layer,o.tx,o.ty};n.enabled=n.applies=true;n.trigger=baked_route::step_event(o);
   n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;n.transportation_ids=snapshot.state.transportation_mask(*snapshot.submap,original);n.transportation_restricted=n.transportation_ids!=~uint64_t(0);snapshot.obstacles.push_back(std::move(n));
  }
  PathInfo path;
  std::thread worker([&]{
   SnapshotScope scope(snapshot);
   route_to_goal(nullptr,nullptr,goal,snapshot.kind,{},path);
  });worker.join();
  if(!path.success||path.walk_phases.empty()||path.npc_approach){
   gated=!path.success&&path.reason==T(L"Story gated");
   if(!expected_gate||!gated)std::printf("FAIL %s from%d L%d %d,%d to%d/%d NPC%d: %ls / %ls\n",name,map,at.layer,at.x,at.y,target_map,entity,path.npc_approach,path.reason.c_str(),path.error.c_str());break;
  }
  if(!follow_guide_walk(path,at,walked))break;
  if(map==target_map){reached=true;break;}
  const auto receipt=snapshot.pending.incoming_transition?snapshot.pending.incoming_transition:snapshot.pending.incoming_trap;if(!receipt)break;
  {SnapshotScope scope(snapshot);note_trap_start(receipt->map_id,receipt->entry);record_map_arrival(receipt->destination,receipt->arrival);pending=snapshot.pending;}
  map=receipt->destination;at=receipt->arrival;flags.local.fill(0);
 }
 const bool pass=expected_gate?!reached&&gated:reached;
 std::printf("Library direct geometry %s reached%d gated%d expected-gate%d\n",name,reached,gated,expected_gate);++cases;if(!pass)++failures;
}
bool physical_witnesses(const std::vector<policy::Vertex>& graph){
 using namespace field;using namespace baked_nav;journey::Node fresh;
 fresh.state.flags.scenario.fill(0);fresh.state.flags.local.fill(0);fresh.state.flags.area.fill(0);fresh.state.flags.global.fill(0);fresh.state.flags.treasure.fill(0);
 if(!journey::enter(fresh,275,1))return false;
 const auto identity=journey::identity(fresh);
 const auto root=std::find_if(graph.begin(),graph.end(),[&](const auto& v){return journey::identity(v.node)==identity;});
 if(root==graph.end())return false;
 std::vector<int> depth(graph.size(),-1);std::deque<int> pending{int(root-graph.begin())};depth[size_t(pending.front())]=0;
 std::vector<int> found(witnesses.size(),-1);
 // Only states connected to the genuine fresh entrance qualify. A separately
 // seeded retry state cannot make an otherwise impossible target pass.
 while(!pending.empty()){
  const int index=pending.front();pending.pop_front();const auto& vertex=graph[size_t(index)];
  for(const auto& edge:vertex.edges){
   for(size_t i=0;i<witnesses.size();++i)if(found[i]<0&&vertex.node.map==witnesses[i].target_map&&edge.operation.id==witnesses[i].entity)found[i]=depth[size_t(index)]+1;
   if(depth[size_t(edge.to)]<0){depth[size_t(edge.to)]=depth[size_t(index)]+1;pending.push_back(edge.to);}
  }
 }
 for(size_t i=0;i<witnesses.size();++i){++cases;if(found[i]<0)++failures;std::printf("Library native %s target%d/%d physical-operations%d\n",witnesses[i].name,witnesses[i].target_map,witnesses[i].entity,found[i]);}
 return failures==0;
}

// Keep one selected destination while simulating ordinary Backslash requests.
// The actual first contact and its results are replayed with the external
// native comparison, independent of the shipped layout-effect descriptions.
bool directions(const char* label, journey::Node& node, int target_map, int id, baked::ObjType type,
                bool needs_shelf, double& slowest, int occupied_shelf = -1,
                std::initializer_list<std::pair<int,int>> needed = {}, bool shifted_maze_prop = false) {
 const auto& objects=baked::grids(*baked::submap_by_map_id(target_map)).objects;
 const auto target=std::find_if(objects.begin(),objects.end(),[&](const auto& o){return o.type==type&&o.entity_id()==id;});
 if(target==objects.end())return false;
 const Cell target_cell{target->layer,target->tx,target->ty};
 const auto kind=type==baked::ObjType::TreasureBox||type==baked::ObjType::NPC||type==baked::ObjType::Entity?TargetKind::Interact:
                 baked::transition_bits(*target)?TargetKind::Transition:TargetKind::Spot;
 MapGoal goal;
 goal.map_id=target_map;goal.cell=target_cell;goal.entity_id=id;goal.examine=kind==TargetKind::Interact;
 goal.raw_name=baked::object_identifier(*target);
 std::set<std::wstring> visited;
 Pending pending;
 int shelves=0;
 bool captured_maze=false;
 const auto start_actions=node.actions.size();
 std::printf("Backslash %s:",label);
 for(int hop=0;hop<30&&visited.insert(journey::identity(node)).second;++hop){
  auto snapshot=journey::snapshot(node,{});
  snapshot.goal=goal;snapshot.kind=kind;snapshot.pending=pending;
  if(hop==0&&occupied_shelf>=0)for(auto& actor:snapshot.obstacles)
   if(actor.id==occupied_shelf&&actor.cell==node.state.at)actor.trigger=false;
  if(shifted_maze_prop&&node.map==281){
   const auto prop=std::find_if(snapshot.obstacles.begin(),snapshot.obstacles.end(),[](const auto& actor){
    return actor.id==21&&actor.type==int(baked::ObjType::Entity)&&actor.cell.x<0;
   });
   if(prop!=snapshot.obstacles.end()){
    ++prop->cell.y; // A captured off-map book prop need not occupy its baked pose.
    captured_maze=true;
   }
  }
  const auto began=std::chrono::steady_clock::now();
  const auto route=plan_snapshot(snapshot);
  slowest=std::max(slowest,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-began).count());
  if(!route.path.success||route.path.walk_phases.size()!=1||route.path.npc_approach){
   std::printf(" FAIL %d L%d %d,%d: %ls / %ls\n",node.map,node.state.at.layer,node.state.at.x,node.state.at.y,
               route.path.reason.c_str(),route.path.error.c_str());return false;
  }
  const auto& phase=route.path.walk_phases.front();
  const auto ops=journey::operations(node);
  const journey::Operation* actual=nullptr;
  for(size_t i=1;i<phase.cells.size();++i){
   const auto at=phase.cells[i];
   for(const auto& op:ops)if(op.object&&(op.portal||baked_route::step_event(*op.object))&&
      op.cell.layer==at.layer&&op.object->contains(at.x,at.y)){
    if(i+1!=phase.cells.size())return false; // directions must stop at the first native step trigger
    actual=&op;break;
   }
   if(actual)break;
  }
  if(phase.arrival_interaction&&phase.arrival_interaction->continue_route){
   if(actual)return false;
   for(const auto& op:ops)if(op.object&&op.id==phase.arrival_interaction->entity_id&&op.cell==phase.arrival_interaction->cell){actual=&op;break;}
   if(!actual||!phase.manual_after||phase.arrival_direction<0)return false;
  }
  auto end=node.state.at;
  if(!follow_guide_walk(route.path,end,walked))return false;
  if(hop==0&&occupied_shelf>=0&&(!actual||actual->id!=occupied_shelf||
      phase.cells.size()!=3||end!=node.state.at))return false;
  if(!phase.manual_after&&node.map==target_map&&(!actual||actual->object==&*target)&&
     (end==target_cell||(goal.examine&&baked_route::direction_towards(end,target_cell)==phase.arrival_direction&&
                        std::abs(end.x-target_cell.x)+std::abs(end.y-target_cell.y)==1))){
   node.state.at=end;
   std::printf(" reached %d/%d via %d shelf actions\n",target_map,id,shelves);
   for(const auto& prerequisite:needed)if(std::find(node.actions.begin()+start_actions,node.actions.end(),prerequisite)==node.actions.end()){
    std::printf("FAIL %s missing prerequisite %d/%d\n",label,prerequisite.first,prerequisite.second);return false;
   }
   return (!needs_shelf||shelves>0)&&(!shifted_maze_prop||captured_maze);
  }
  if(!actual||!route.pending.valid||route.pending.goal.map_id!=goal.map_id||route.pending.goal.entity_id!=goal.entity_id){
   std::printf(" FAIL %d no matching action: %ls\n",node.map,route.path.description.c_str());return false;
  }
  if(actual->portal){
   const auto& receipt=route.pending.incoming_transition;
   if(route.path.next_map_id!=actual->object->a||!receipt||receipt->entity_id!=actual->id)return false;
  }else{
   if(!phase.manual_after||phase.action_after.empty()||phase.action_before.size()||!route.path.warning.empty())return false;
   const auto* script=journey::script(node.map,actual->id);
   if(*script&&phase.field_action_script!=script)return false;
   if(phase.action_after==T(L"Examine the bookcase to move the shelves.")||
      phase.action_after==T(L"Follow the route to move the shelves, then wait."))++shelves;
  }
  std::printf(" %d/%d",node.map,actual->id);
  pending=route.pending;
  if(!journey::apply(node,*actual,end))return false;
  if(actual->portal&&node.map==272){
   // The older campaign fixture stops at the exterior. Ordinary selections
   // can continue from the actual stair landing to the world-map door.
   const auto* room=baked::submap_by_map_id(272);
   node.state.flags.current_map_id=272;
   map_state::Resolver state(node.state.flags,fixture::records);
   const auto* landing=point_in(*room,actual->object->b,state);
   if(!landing)return false;
   node.state.at={landing->layer,landing->tx,landing->ty};
   node.state.entities=journey::base(node).entities;
  }
 }
 std::puts(" FAIL repeated layout or route limit");
 return false;
}

journey::Node library_at(int map, int point, std::initializer_list<int> completed) {
 journey::Node node;
 node.state.flags.scenario.fill(0);node.state.flags.local.fill(0);node.state.flags.area.fill(0);
 node.state.flags.global.fill(0);node.state.flags.treasure.fill(0);
 for(int bit:completed)node.state.flags.scenario[bit]=1;
 if(map==272){
  node.map=map;node.state.flags.current_map_id=map;node.state.flags.current_area_id=28;
  const auto* sm=baked::submap_by_map_id(map);
  map_state::Resolver state(node.state.flags,fixture::records);
  const auto* arrival=point_in(*sm,point,state);
  if(!arrival)node.map=0;
  else node.state.at={arrival->layer,arrival->tx,arrival->ty};
  return node;
 }
 if(!journey::enter(node,map,point))node.map=0;
 return node;
}

bool backslash_witnesses() {
 double slowest=0;
 bool pass=true;
 auto exterior=library_at(272,3,{48,49,50,163});
 auto upper=library_at(275,1,{48,49,50,163});
 if(!exterior.map||!upper.map){std::puts("FAIL Library re-entry fixture");return false;}
 // B1 return location from the gameplay log, with the reversible mechanism
 // in the six-gate layout with the (10,12) floor contact and (8,7) bookcase.
 for(int id:{9,10,15,20}){
  const auto controls=journey::operations(upper);
  const auto shelf=std::find_if(controls.begin(),controls.end(),[&](const auto& op){return op.id==id&&!op.portal;});
  if(shelf==controls.end()||!journey::apply(upper,*shelf,shelf->cell)){
   std::printf("FAIL B1 entry shelf fixture %d\n",id);return false;
  }
 }
 upper.state.at={1,10,12};
 pass &= directions("logged B1 return from occupied shelf",upper,275,2,baked::ObjType::GotoMap,true,slowest,14);
 pass &= directions("exterior to encounter floor",exterior,276,5,baked::ObjType::TreasureBox,true,slowest);
 pass &= directions("encounter floor to save point",exterior,282,9,baked::ObjType::SavePoint,true,slowest);
 pass &= directions("deep return to exterior exit",exterior,275,2,baked::ObjType::GotoMap,true,slowest);
 auto first_visit=library_at(272,3,{});
 pass &= directions("first visit to Ifrit",first_visit,279,4,baked::ObjType::Entity,true,slowest);
 pass &= directions("return before beating Ifrit",first_visit,275,2,baked::ObjType::GotoMap,true,slowest);
 pass &= first_visit.state.flags.scenario[48]==0;
 auto before_ifrit=library_at(275,1,{});
 pass &= directions("first visit to Mid",before_ifrit,283,1,baked::ObjType::NPC,true,slowest,-1,
                    {{279,4},{278,17},{283,7}});
 auto before_mid=library_at(281,1,{48,163,396,397});
 pass &= directions("lower maze before Mid",before_mid,282,9,baked::ObjType::SavePoint,true,slowest);
 auto b3=library_at(281,1,{48,49,50,53,163,396});
 auto shelf=b3;
 pass &= directions("B3 entry to examined shelf with displaced prop",shelf,281,16,baked::ObjType::Entity,true,slowest,-1,
                    {{281,13}},true);
 pass &= directions("B3 entry to save point with displaced prop",b3,282,9,baked::ObjType::SavePoint,true,slowest,-1,
                    {{281,13},{281,15},{281,14}},true);
 auto arrival=library_at(280,1,{48,49,50,53,163,396});
 pass &= directions("B3 handoff from passage through to save point",arrival,282,9,baked::ObjType::SavePoint,true,slowest,-1,
                    {{277,30},{281,13},{281,15},{281,14}},true);
 auto upper_return=library_at(275,2,{48,49,50,53,163,396});
 upper_return.state.at={1,18,8};
 baked_route::Request stair;
 stair.submap=baked::submap_by_map_id(275);
 const auto& grid=baked::grids(*stair.submap);
 pass &= baked_route::layer_after(grid,1,18,9)==2 &&
     !baked_route::edge_allowed(stair,grid,{1,18,8},{2,18,9}) &&
     baked_route::edge_allowed(stair,grid,{2,18,9},{1,18,10});
 pass &= directions("B1 blocked stair detour to world exit",upper_return,272,24,baked::ObjType::Warp,true,slowest);
 std::printf("Backslash fixtures: maximum worker planning %.3f ms; owner%d\n",slowest,fixture::wrong_owner.load());
 return pass;
}
}
int main(int argc,char**argv){
 using namespace field;using namespace baked_nav;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff5/maps.bin");
 if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff5/mapstate.json"),fixture::records)||!json::parse(read("../tools/ff5_library_20261101/native_programs.json"),programs))return 2;fixture::game_id=game::Id::FF5;g_loaded=g_prepared=true;
 // Diagnostic only: reproduce the former cover-marker override on the owned
 // offline grids, never native memory. Distinguishes stale witnesses from a
 // regression in the shared physical-wall correction.
 if(argc==2&&std::string(argv[1])=="--legacy-cover") {
  for(int i=0;i<baked::submap_count();++i) {
   auto& grid=const_cast<baked::Grids&>(baked::grids(*baked::submap_at(i)));
   for(int l=0;l<3;++l)if(!grid.passage[l].empty()&&!grid.collision[l].empty())
    for(size_t n=0;n<grid.passage[l].size();++n)if(grid.passage[l][n])grid.collision[l][n]=15;
  }
  std::puts("Diagnostic legacy hidden-cover override enabled on owned grids");
 }else if(argc!=1)return 2;
 for(const auto& spec:witnesses)witness(spec);
 bool backslash=false;std::thread ordinary([&]{backslash=backslash_witnesses();});ordinary.join();
 int native_result=2;std::thread worker([&]{native_result=policy::compile(physical_witnesses);});worker.join();
 std::printf("FFV Library witnesses: %d cases, %d walked tiles, failures%d backslash%d native%d owner%d\n",cases,walked,failures,backslash,native_result,fixture::wrong_owner.load());return failures||!backslash||native_result||fixture::wrong_owner?1:0;
}
