// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Production planner with exact sealed-gate states and physical actors.
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
#include "../src/games/ff6/sealed_gate_path.h"
int diagnostic(){
 using namespace field;using namespace baked_nav;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;int failures=0;
 const auto* sm=baked::submap_by_map_id(407);
 for(int mode=0;mode<=2;++mode)for(int a=0;a<=1;++a)for(int b=0;b<=1;++b){
  map_state::Flags f;f.scenario.fill(0);f.global.fill(0);f.local.fill(0);f.area.fill(0);f.treasure.fill(0);f.current_area_id=63;f.current_map_id=407;f.global[0]=2;f.global[5]=1;f.local[1]=mode;f.local[2]=a;f.local[3]=b;f.local[4]=mode==2;
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=407;s.submap=sm;s.layer=1;s.position=world_of_cell(*sm,{1,6,3});s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";
  s.goal.map_id=407;s.goal.entity_id=3;s.goal.cell={1,18,15};s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;s.kind=TargetKind::Transition;
  for(const auto& source:baked::grids(*sm).objects){
   if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap)continue;
   const int id=source.entity_id();bool active=s.state.active(*sm,source,true);
   // Exact native callback tables, independently verified against installed
   // metadata. Initializers hide the fall triggers until the first timer tick;
   // a post-tick capture must include the actual new phase's live triggers.
   const std::vector<int> a0{23,24,29,30,31,32,34,35,37,87},a1{20,21,22,25,26,27,28,33,36,86,90};
   const std::vector<int> b0{37,40,41,42,43,49,50,89},b1{36,38,39,44,45,46,47,48};
   const auto has=[&](const auto& v){return std::find(v.begin(),v.end(),id)!=v.end();};
   if(has(a0)||has(a1)||has(b0)||has(b1))active=mode==1?(a?has(a1):has(a0)):mode==2?(b?has(b1):has(b0)):false;
   const std::vector<int> ac0{19,73,74,75,76,77,78,79,80,81},ac1{18,64,65,66,67,68,69,70,71,72,91};
   const std::vector<int> bc0{19,58,59,60,61,62,63,88},bc1{18,51,52,53,54,55,56,57};
   // The native active callback writes shared18/19 after initialization too.
   // Project their actual post-tick Show/Hide, including the active timer's
   // conditional groups; do not inherit the other bridge's last initializer.
   if(mode==1&&(has(ac0)||has(ac1)))active=a?has(ac1):has(ac0);
   if(mode==2&&(has(bc0)||has(bc1)))active=b?has(bc1):has(bc0);
   if(!active)continue;
   const auto o=s.state.effective(*sm,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;
   if(o.type==baked::ObjType::Warp){if((o.d&255)!=1)continue;n.type=2;}s.obstacles.push_back(n);
  }
  Planned p;std::thread worker([&]{
   // The preflight already recorded the whole-floor static-phase failures.
   // This pass exports exact per-phase edges; timed crossings are separate
   // short legs, not repeated expensive impossible whole-floor requests.
   if((mode==0&&a==0&&b==0)||mode>0){
    SnapshotScope scope(s);const auto& grid=baked::grids(*sm);auto req=walk_request(*sm,{1,6,3});
    const auto live=live_blockers(*sm,grid,{});req.blocked=live.hard();req.directional=live.directional;live.apply_transport(req);
    req.live_hazards=req.live_traps=true;req.hazards=live.triggers;req.traps=live.traps;
    req.goals={{1,15,4},{1,18,13},{1,18,15}};
    std::printf("GRID mode%d phase%d/%d %dx%d traps%zu triggers%zu walls%zu\n",mode,a,b,grid.width,grid.height,live.traps.size(),live.triggers.size(),req.blocked.size());
    for(int y=0;y<grid.height;++y){
     std::printf("%02d ",y);
     for(int x=0;x<grid.width;++x){
      const Cell at{1,x,y};char ch=baked_route::open(req,grid,at)?'.':'#';
      for(auto c:req.blocked)if(c==at)ch='X';for(auto c:req.hazards)if(c==at)ch='e';for(auto c:req.traps)if(c==at)ch='!';
      std::printf("%c",ch);
     }
     std::printf("\n");
    }
    for(int y=0;y<grid.height;++y)for(int x=0;x<grid.width;++x)for(auto delta:std::array<std::pair<int,int>,4>{{{0,-1},{1,0},{0,1},{-1,0}}}){
     Cell from{1,x,y},to{1,x+delta.first,y+delta.second};
     if(baked_route::open(req,grid,from)&&baked_route::edge_allowed(req,grid,from,to))
      std::printf("EDGE %d %d %d %d %d %d %d\n",mode,a,b,x,y,to.x,to.y);
    }
   }
  });worker.join();
  std::printf("Sealed bridge phase capture mode%d phase%d/%d complete\n",mode,a,b);
 }
 for(int collapse=0;collapse<=1;++collapse)for(int left=0;left<=1;++left)for(int right=0;right<=1;++right)for(int bridge=0;bridge<=2;++bridge)for(int entity:{38,36,34,17}){
  if(!collapse&&entity!=34)continue;
  map_state::Flags f;f.scenario.fill(0);f.global.fill(0);f.local.fill(0);f.area.fill(0);f.treasure.fill(0);f.current_area_id=63;f.current_map_id=408;f.global[0]=2;f.global[5]=1;
  f.scenario[218]=f.scenario[219]=f.scenario[224]=1;f.local[1]=left;f.local[2]=right;f.local[3]=bridge;f.local[4]=f.local[5]=1;f.local[6]=collapse;
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=408;s.submap=baked::submap_by_map_id(408);s.layer=1;s.position=world_of_cell(*s.submap,collapse?Cell{1,87,18}:Cell{1,83,18});s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";
  s.goal.map_id=408;s.goal.entity_id=entity;s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;s.kind=TargetKind::Interact;
  for(const auto& source:baked::grids(*s.submap).objects){
   if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::Warp||source.type==baked::ObjType::GotoMap)continue;
   if(source.entity_id()==entity){s.goal.cell={source.layer,source.tx,source.ty};s.goal.raw_name=baked::object_identifier(source);}
   if(!s.state.active(*s.submap,source,true))continue;
   const auto o=s.state.effective(*s.submap,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);
  }
  Planned p;std::thread worker([&]{p=plan_snapshot(s);});worker.join();
  if(entity==34&&left==1&&right==0&&bridge==0){
   const auto& grid=baked::grids(*s.submap);
   std::printf("Island toggle native cardinal approaches:");
   for(int layer:{0,1,2})for(auto d:std::array<std::pair<int,int>,4>{{{0,-1},{1,0},{0,1},{-1,0}}})
    std::printf(" L%d/%d,%d=%d",layer,87+d.first,13+d.second,baked::walkable(grid,layer,87+d.first,13+d.second,true));
   std::printf("\n");
  }
  std::printf("Sealed islands collapsed%d local%d/%d/%d to%d: success%d trap%d %s %s\n",collapse,left,right,bridge,entity,p.path.success,p.path.required_trap,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
 }
 if(fixture::wrong_owner)++failures;
 std::printf("Initial sealed-gate physical census: owner%d failures%d; timed/step recipe qualification pending\n",fixture::wrong_owner.load(),failures);return failures?1:0;
}
namespace sealed_fixture {
using namespace field;using namespace baked_nav;
int failures=0,journeys=0,transfers=0;
void expect(bool ok,const char* why){if(!ok){++failures;std::printf("FAIL %s\n",why);}}
bool contains(const std::vector<int>& values,int id){return std::find(values.begin(),values.end(),id)!=values.end();}
void obstacles(RouteSnapshot& s,int mode=0,int a=0,int b=0){
 const std::vector<int> af0{23,24,29,30,31,32,34,35,37,87},af1{20,21,22,25,26,27,28,33,36,86,90},bf0{37,40,41,42,43,49,50,89},bf1{36,38,39,44,45,46,47,48};
 const std::vector<int> ac0{19,73,74,75,76,77,78,79,80,81},ac1{18,64,65,66,67,68,69,70,71,72,91},bc0{19,58,59,60,61,62,63,88},bc1{18,51,52,53,54,55,56,57};
 for(const auto& source:baked::grids(*s.submap).objects){
  if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||source.type==baked::ObjType::Warp)continue;
  const int id=source.entity_id();bool active=s.state.active(*s.submap,source,true);
  if(s.map_id==407&&mode){
   const auto has=[&](const auto& v){return contains(v,id);};
   if(has(af0)||has(af1)||has(bf0)||has(bf1))active=mode==1?(a?has(af1):has(af0)):(b?has(bf1):has(bf0));
   if(mode==1&&(has(ac0)||has(ac1)))active=a?has(ac1):has(ac0);
   if(mode==2&&(has(bc0)||has(bc1)))active=b?has(bc1):has(bc0);
  }
  if(!active)continue;
  const auto o=s.state.effective(*s.submap,source);NativeObstacle n;n.type=int(o.type);n.id=id;n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);
 }
}
map_state::Flags flags(){map_state::Flags f;f.scenario.fill(0);f.treasure.fill(0);f.local.fill(0);f.area.fill(0);f.global.fill(0);f.global[0]=2;f.global[5]=1;f.current_area_id=63;f.current_map_id=408;return f;}
MapGoal actor(int map,int id){
 MapGoal goal;goal.map_id=map;goal.entity_id=id;goal.avoid_other_events=true;goal.allow_scripted_crossings=true;
 for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type!=baked::ObjType::PointIn&&o.type!=baked::ObjType::Warp&&o.entity_id()==id){goal.cell={o.layer,o.tx,o.ty};goal.raw_name=baked::object_identifier(o);return goal;}
 expect(false,"exact native actor exists");return goal;
}
MapGoal entrance(int map,int point,map_state::Flags f){
 map_state::Resolver state(f,fixture::records);const auto* in=point_in(*baked::submap_by_map_id(map),point,state);expect(in!=nullptr,"exact native floor entry exists");
 MapGoal goal;goal.map_id=map;goal.cell=in?Cell{in->layer,in->tx,in->ty}:Cell{};goal.avoid_other_events=true;goal.allow_scripted_crossings=true;return goal;
}
bool follow(map_state::Flags& f,Cell& at,const MapGoal& goal,TargetKind kind,bool expected=true){
 ++journeys;
 for(int leg=0;leg<12;++leg){
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";s.goal=goal;s.kind=kind;
  obstacles(s,s.map_id==407?f.local[1].value_or(0):0,f.local[2].value_or(0),f.local[3].value_or(0));Planned p;std::thread worker([&]{p=plan_snapshot(s);});worker.join();
  std::printf("Sealed route%d leg%d from%d/%d,%d,%d to%d/%d: success%d next%d trap%d %s %s\n",journeys,leg,f.current_map_id,at.layer,at.x,at.y,goal.map_id,goal.entity_id,p.path.success,p.path.next_map_id,p.path.required_trap,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
  if(!expected){expect(!p.path.success,"closed native bridge phase/approach remains unavailable");return !p.path.success;}
  expect(p.path.success&&!p.path.required_trap,"real route reaches its objective without an unrelated trap");if(!p.path.success)return false;
  if(!p.path.next_map_id){for(const auto& phase:p.path.walk_phases)if(!phase.cells.empty())at=phase.cells.back();return true;}
  const auto receipt=p.pending.incoming_transition;expect(receipt.has_value(),"floor/manual continuation supplies a real owned arrival");if(!receipt)return false;
  if(receipt->destination==f.current_map_id&&receipt->entity_id==69)f.local[4]=1;
  else if(receipt->destination!=f.current_map_id)f.local.fill(0);
  f.current_map_id=receipt->destination;at=receipt->arrival;++transfers;
  if(f.current_map_id==411)f.area[1]=1;
 }
 expect(false,"complete journey terminates within twelve floor continuations");return false;
}
void check_chest_directions() {
 using namespace ffpr::ff6::sealed_gate;
 for (int chest : {west_chest, east_chest}) {
     auto selected = actor(bridge_room, chest);
     selected.avoid_other_events = selected.allow_scripted_crossings = false;
     selected.object_type = int(baked::ObjType::TreasureBox);
     auto f = flags();
     auto request = [&](Cell at, bool browse) {
         RouteSnapshot snapshot(map_state::Resolver(f, fixture::records));
         snapshot.map_id = f.current_map_id;
         snapshot.submap = baked::submap_by_map_id(snapshot.map_id);
         snapshot.layer = at.layer;
         snapshot.position = world_of_cell(*snapshot.submap, at);
         snapshot.vehicle = {true, 1, baked::transport(1)->type, {}};
         snapshot.goal = selected;
         snapshot.kind = TargetKind::Interact;
         snapshot.locale = L"en";
         obstacles(snapshot, f.local[1].value_or(0), f.local[2].value_or(0), f.local[3].value_or(0));
         Planned result;
         std::thread worker([&] {
             if (browse) {
                 const auto listing = plan_browse_snapshot(snapshot).route;
                 expect(!listing.direct && listing.reason == L"Timed bridge crossing",
                        "normal B2 treasure browsing identifies the bridge requirement");
             } else result = plan_snapshot(snapshot);
         });
         worker.join();
         return result;
     };
     f.current_map_id = 405;
     const auto first = request(entrance(405,1,f).cell, false);
     expect(first.path.success && first.path.next_map_id == 406 && first.pending.goal.entity_id == chest,
            "1F treasure selection routes to the real B1 stairs");
     f.current_map_id = 406;
     const auto second = request({1,9,7}, false);
     expect(second.path.success && second.path.next_map_id == bridge_room &&
            second.pending.incoming_transition && second.pending.incoming_transition->arrival == Cell{1,6,3},
            "B1 treasure selection routes to the reported B2 entrance");
     f.current_map_id = bridge_room;
     for (int mode : {0, 1}) for (int phase : {0, 1}) {
         f.local[1] = mode;
         f.local[2] = phase;
         request({1,6,3}, true);
     }
     const Cell contact = chest == west_chest ? west_contact : east_shelf;
     f.local[2] = 0;
     const auto final = request(contact, false);
     if (chest == west_chest)
         expect(!final.path.success && final.path.reason.find(L"step east immediately") != std::wstring::npos,
                "temporary west contact provides the exact manual interaction and retreat");
     else
         expect(final.path.success && !final.path.walk_phases.empty() &&
                final.path.walk_phases.back().arrival_interaction &&
                final.path.walk_phases.back().arrival_interaction->entity_id == chest,
                "stable east bank reaches the same native chest interaction");
     f.treasure[chest == west_chest ? 134 : 135] = 1;
     request({1,6,3}, true);
     const auto revisit=request(chest==west_chest?west_chest_shelf:contact,false);
     expect(revisit.path.success&&!revisit.path.walk_phases.empty()&&!revisit.path.walk_phases.back().arrival_interaction,
            "an opened bridge chest remains a reachable location without another Confirm");
 }
}
struct ChestTrip {map_state::Flags flags;Cell at;};
bool travel_to_chest(ChestTrip& trip,int receipt) {
 using namespace ffpr::ff6::sealed_gate;
 auto& f=trip.flags;
 auto& at=trip.at;
 const auto& target=chests[receipt-first_receipt];
 const bool revisit=f.treasure[receipt]==1;
 auto goal=actor(target.map,target.entity);
 goal.avoid_other_events=goal.allow_scripted_crossings=false;
 goal.object_type=int(baked::ObjType::TreasureBox);
 for(int leg=0;leg<80;++leg) {
  if(f.current_map_id==bridge_room) {
   const int contact=target.entity==west_chest&&revisit?west_chest_revisit:target.entity;
   const int destination=target.map==bridge_room?contact:target.map<bridge_room?northward:southward;
   const auto bridge=next_bridge_leg(at,*f.local[1],*f.local[2],*f.local[3],destination);
   if(bridge.cells.empty())return false;
   if(bridge.phase>=0)f.local[*f.local[1]==1?2:3]=bridge.phase;
   if(bridge.control)f.local[1]=bridge.control->mode;
   if(bridge.exit) {
    f.current_map_id=destination==northward?406:408;
    at=destination==northward?Cell{1,12,21}:Cell{2,13,9};
    f.local.fill(0);continue;
   }
   const auto end=bridge.cells.back();
   if(end==at)
    return destination==west_chest&&at==west_contact||
           destination==west_chest_revisit&&at==west_chest_shelf||
           destination==east_chest&&(at==Cell{1,18,6}||at==Cell{1,19,5});
   at=end;continue;
  }
  RouteSnapshot s(map_state::Resolver(f,fixture::records));
  s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);
  s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};
  s.goal=goal;s.kind=TargetKind::Interact;s.locale=L"en";
  obstacles(s);
  Planned request;
  std::thread worker([&]{request=plan_snapshot(s);});worker.join();
  const auto& path=request.path;
  if(!path.success||path.walk_phases.empty()) {
   std::printf("Chest %d stopped in %d at %d,%d,%d: %s\n",receipt,s.map_id,at.layer,at.x,at.y,
               text::to_utf8(path.reason).c_str());
   return false;
  }
  const auto& terminal=path.walk_phases.back();
  if(path.next_map_id) {
   const auto transit=request.pending.incoming_transition;
   if(!transit||path.required_trap)return false;
   at=transit->arrival;f.current_map_id=transit->destination;
   f.local.fill(0);
   if(s.map_id==411&&f.current_map_id==408)f.local[1]=1;
   continue;
  }
  if(terminal.cells.empty())return false;
  at=terminal.cells.back();
  if(!terminal.manual_after) {
   const bool contact=revisit?terminal.arrival_direction>=0&&!terminal.arrival_interaction:
       terminal.arrival_interaction&&terminal.arrival_interaction->entity_id==target.entity;
   return contact&&s.map_id==target.map;
  }
  const int event=terminal.arrival_interaction?terminal.arrival_interaction->entity_id:-1;
  switch(event) {
  case 69:f.local[4]=1;at={1,45,24};break;
  case 65:f.scenario[218]=1;break;
  case 60:f.scenario[219]=1;break;
  case 34:f.local[3]=2;break;
  case 38:f.local[1]=1-*f.local[1];break;
  case 36:f.local[2]=1-*f.local[2];break;
  default:
   if(at==Cell{1,76,29})f.scenario[224]=1;
   else if(at==Cell{1,83,18})f.local[5]=1;
   else if(at==Cell{1,86,18})f.local[6]=1;
   else return false;
  }
 }
 std::printf("Chest %d exceeded its leg bound in %d at %d,%d,%d\n",receipt,trip.flags.current_map_id,at.layer,at.x,at.y);
 return false;
}
void check_cave_treasure() {
 using namespace ffpr::ff6::sealed_gate;
 std::vector<ChestTrip> reached;
 for(int receipt=first_receipt;receipt<first_receipt+static_cast<int>(std::size(chests));++receipt) {
  ChestTrip trip{flags(),{1,6,12}};trip.flags.current_map_id=405;
  const bool found=travel_to_chest(trip,receipt);
  expect(found,"a fresh cave entrance can reach the selected chest");
  if(found){trip.flags.treasure[receipt]=1;reached.push_back(trip);}
 }
 int routes=0;
 for(const auto& origin:reached)
  for(int receipt=first_receipt;receipt<first_receipt+static_cast<int>(std::size(chests));++receipt) {
   if(origin.flags.treasure[receipt]==1)continue;
   auto trip=origin;
   const bool found=travel_to_chest(trip,receipt);
   if(!found)std::printf("Origin %d/%d,%d,%d, target receipt %d\n",origin.flags.current_map_id,
                         origin.at.layer,origin.at.x,origin.at.y,receipt);
   expect(found&&trip.flags.scenario[225]==0,"a selected chest is reachable from every other chest before the scene");
   ++routes;
  }
 std::printf("Cave treasure journey matrix: %zu entrance routes, %d chest-to-chest requests\n",reached.size(),routes);
 int revisits=0;
 for(const auto& origin:reached)
  for(int receipt=first_receipt;receipt<first_receipt+static_cast<int>(std::size(chests));++receipt) {
   auto trip=origin;trip.flags.treasure[receipt]=1;
   const bool found=travel_to_chest(trip,receipt);
   if(!found)std::printf("Opened target %d from %d/%d,%d,%d\n",receipt,origin.flags.current_map_id,
                        origin.at.layer,origin.at.x,origin.at.y);
   expect(found&&trip.flags.scenario[225]==0,"an opened chest can be revisited from every chest contact");
   ++revisits;
  }
 std::printf("Cave opened chest revisits: %d requests\n",revisits);
 auto bridge_fall=flags();bridge_fall.current_map_id=407;
 auto shut_bridge=flags();shut_bridge.local[3]=1;shut_bridge.local[4]=shut_bridge.local[5]=shut_bridge.local[6]=1;
 shut_bridge.scenario[218]=shut_bridge.scenario[219]=shut_bridge.scenario[224]=1;
 auto gate_return=shut_bridge;gate_return.current_map_id=411;gate_return.local.fill(0);gate_return.area[1]=1;
 const ChestTrip fall{bridge_fall,{1,7,8}}, closed{shut_bridge,{1,87,18}}, returning{gate_return,{1,4,22}};
 int resumes=0;
 for(const auto& origin:{fall,closed,returning}) {
  for(int receipt=first_receipt;receipt<first_receipt+static_cast<int>(std::size(chests));++receipt) {
   auto trip=origin;
   expect(travel_to_chest(trip,receipt)&&trip.flags.scenario[225]==0,
          "fall recovery, closed lower bridge and the gate approach retain every optional destination");
   ++resumes;
  }
 }
 std::printf("Cave treasure alternate starts: %d requests\n",resumes);
}
int qualify(bool survey=false){
 std::setvbuf(stdout,nullptr,_IONBF,0);const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
 if(survey) {
  auto f=flags();
  const auto* room=baked::submap_by_map_id(408);
  for(int stage=0;stage<=7;++stage) {
   f.local[4]=stage>=1;f.scenario[218]=stage>=2;f.scenario[219]=stage>=3;
   f.scenario[224]=stage>=4;f.local[5]=stage>=5;f.local[6]=stage>=6;f.local[1]=stage>=7;
   for(auto at:std::array<Cell,7>{{{2,13,9},{1,45,24},{2,51,12},{1,81,27},{1,87,18},{1,108,22},{1,99,6}}}) {
    RouteSnapshot snapshot(map_state::Resolver(f,fixture::records));snapshot.map_id=408;
    snapshot.submap=room;snapshot.locale=L"en";snapshot.vehicle={true,1,baked::transport(1)->type,{}};
    obstacles(snapshot);
    std::thread worker([&] {
     SnapshotScope scope(snapshot);
     const auto& grid=baked::grids(*room);auto request=walk_request(*room,at);
     const auto blockers=live_blockers(*room,grid,{});
     request.blocked=blockers.hard();request.directional=blockers.directional;blockers.apply_transport(request);
     request.live_hazards=request.live_traps=true;request.hazards=blockers.triggers;request.traps=blockers.traps;
     const auto reach=baked_route::flood(request);
     std::printf("Lower %d from %d,%d,%d:",stage,at.layer,at.x,at.y);
     for(int entity:{31,13,33,15,17,69,65,60,40,48,46,34,38,36,23,29,10,9}) {
      const auto goal=actor(408,entity);
      const auto object=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& row) {
       return row.entity_id()==entity&&Cell{row.layer,row.tx,row.ty}==goal.cell;
      });
      if(object==grid.objects.end()||!snapshot.state.active(*room,*object))continue;
      auto local=request;
      const bool target_use=object->type==baked::ObjType::Entity||object->type==baked::ObjType::TreasureBox||
                            (object->type==baked::ObjType::Warp&&(object->d&255)!=1);
      bool can=false;
      if(target_use) {
       const auto goals=baked_route::goals_for(local,goal.cell,baked_route::GoalKind::Interact,&*object);
       for(const auto& c:goals.cells)can|=reach.reachable(c);
      } else {
       const auto c=goal.cell;
       for(const auto& p:std::array<Cell,4>{{{c.layer,c.x-1,c.y},{c.layer,c.x+1,c.y},{c.layer,c.x,c.y-1},{c.layer,c.x,c.y+1}}})
        if(reach.reachable(p)&&baked_route::direction_allowed(local,p,c))can=true;
      }
      if(can)std::printf(" %d",entity);
     }
     std::printf("\n");
    });
    worker.join();
   }
  }
  return failures?1:0;
 }
 check_chest_directions();
 check_cave_treasure();
 const std::vector<std::vector<Cell>> paths{{{1,8,4},{1,9,4},{1,10,4},{1,10,5},{1,10,6}},{{1,10,6},{1,10,7},{1,11,7},{1,12,7}},{{1,12,7},{1,12,6},{1,12,5},{1,13,5},{1,13,4}},{{1,13,4},{1,14,4},{1,15,4}},{{1,16,5},{1,16,6},{1,16,7},{1,16,8}},{{1,16,8},{1,16,9},{1,15,9}},{{1,15,9},{1,15,10},{1,16,10},{1,17,10},{1,18,10},{1,19,10},{1,19,11}},{{1,19,11},{1,19,12},{1,19,13},{1,18,13}}};
 for(size_t i=0;i<paths.size();++i)for(int held:{0,1}){
  const int mode=i<4?1:2,phase=int(i%4%2);auto f=flags();f.current_map_id=407;f.local[1]=mode;f.local[2]=mode==1?phase:held;f.local[3]=mode==2?phase:held;f.local[4]=mode==2;
  auto at=paths[i].front();MapGoal goal;goal.map_id=407;goal.cell=paths[i].back();goal.avoid_other_events=true;follow(f,at,goal,TargetKind::Spot);
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=407;s.submap=baked::submap_by_map_id(407);s.vehicle={true,1,baked::transport(1)->type,{}};obstacles(s,mode,f.local[2].value_or(0),f.local[3].value_or(0));
  std::thread edge_worker([&]{SnapshotScope scope(s);const auto& grid=baked::grids(*s.submap);const auto live=live_blockers(*s.submap,grid,{});auto r=walk_request(*s.submap,paths[i].front());r.blocked=live.hard();r.directional=live.directional;live.apply_transport(r);r.live_hazards=r.live_traps=true;r.hazards=live.triggers;r.traps=live.traps;r.goals={paths[i].back()};for(size_t j=1;j<paths[i].size();++j)expect(baked_route::edge_allowed(r,grid,paths[i][j-1],paths[i][j]),"every spoken preview step retains its exact legal native cardinal edge");});edge_worker.join();
 }
 auto bridge=flags();bridge.current_map_id=407;bridge.local[1]=1;
 Cell pocket=paths[1].back();
 MapGoal wait;wait.map_id=407;wait.avoid_other_events=true;
 // From the known main crossing, the western chest branches into three
 // separate native timer phases. The waiting tiles are open in both phases.
 wait.cell={1,11,9};
 expect(follow(bridge,pocket,wait,TargetKind::Spot)&&pocket==wait.cell,
        "the first bridge phase reaches the western shelf");
 bridge.local[2]=1;wait.cell={1,9,9};
 expect(follow(bridge,pocket,wait,TargetKind::Spot)&&pocket==wait.cell,
        "the next bridge phase reaches the western waiting tile");
 for(int chest:{7,8}){
  auto goal=actor(407,chest);goal.object_type=int(baked::ObjType::TreasureBox);
  bridge.local[2]=chest==7?0:1;
  const Cell from=chest==7?pocket:paths[3].front();
  RouteSnapshot snapshot(map_state::Resolver(bridge,fixture::records));
  snapshot.map_id=407;snapshot.submap=baked::submap_by_map_id(407);snapshot.layer=from.layer;
  snapshot.position=world_of_cell(*snapshot.submap,from);snapshot.locale=L"en";
  snapshot.vehicle={true,1,baked::transport(1)->type,{}};
  snapshot.goal=goal;snapshot.kind=TargetKind::Interact;
  obstacles(snapshot,1,bridge.local[2].value_or(0),0);
  Planned result;std::thread worker([&]{result=plan_snapshot(snapshot);});worker.join();
  const auto& path=result.path;
  const bool safe=path.success&&!path.required_trap&&!path.event_on_route&&!path.next_map_id&&!path.walk_phases.empty();
  const auto contact=safe?path.walk_phases.back().arrival_interaction:std::nullopt;
  expect(contact&&contact->entity_id==chest&&contact->cell==goal.cell&&contact->object_type==goal.object_type,
         "the real timer phase reaches the exact bridge chest interaction");
 }
 auto f=flags();f.current_map_id=405;map_state::Resolver first(f,fixture::records);const auto* in=point_in(*baked::submap_by_map_id(405),1,first);Cell at{in->layer,in->tx,in->ty};follow(f,at,entrance(407,1,f),TargetKind::Spot);
 f=flags();at={2,13,9};follow(f,at,actor(408,69),TargetKind::Interact);
 f.local[4]=1;at={1,45,24};follow(f,at,actor(408,65),TargetKind::Interact);f.scenario[218]=1;
 follow(f,at,actor(408,60),TargetKind::Interact);f.scenario[219]=1;
 for(const auto pair:std::vector<std::pair<int,int>>{{58,220},{57,221},{56,222},{55,223}}){follow(f,at,actor(408,pair.first),TargetKind::Interact);f.scenario[pair.second]=1;}
 follow(f,at,actor(408,40),TargetKind::Spot);f.scenario[224]=1;
 follow(f,at,actor(408,48),TargetKind::Spot);f.local[5]=1;
 auto before_collapse=f;Cell before_at=at;before_collapse.local[3]=1;follow(before_collapse,before_at,actor(408,34),TargetKind::Interact);before_collapse.local[3]=2;follow(before_collapse,before_at,actor(408,46),TargetKind::Spot);
 follow(f,at,actor(408,46),TargetKind::Spot);f.local[6]=1;
 follow(f,at,actor(408,38),TargetKind::Interact);f.local[1]=1;
 follow(f,at,actor(408,17),TargetKind::Interact);f.treasure[140]=1;
 auto right=f;auto right_at=at;right.local[2]=1;follow(right,right_at,entrance(411,1,right),TargetKind::Spot);
 follow(f,at,entrance(411,1,f),TargetKind::Spot);follow(f,at,actor(411,5),TargetKind::Spot);
 auto reset=flags();reset.local[4]=reset.local[5]=reset.local[6]=1;reset.local[3]=1;reset.scenario[218]=reset.scenario[219]=reset.scenario[224]=1;Cell reset_at{1,87,18};follow(reset,reset_at,actor(408,34),TargetKind::Interact,false);follow(reset,reset_at,entrance(410,1,reset),TargetKind::Spot);follow(reset,reset_at,entrance(408,4,reset),TargetKind::Spot);expect(reset.local[3]==0,"native side-room round trip clears the closed bridge state");
 auto story=flags();Cell story_at{2,13,9};
 follow(story,story_at,actor(408,69),TargetKind::Interact);
 story.local[4]=1;story_at={1,45,24};
 follow(story,story_at,actor(408,65),TargetKind::Interact);story.scenario[218]=1;
 follow(story,story_at,actor(408,60),TargetKind::Interact);story.scenario[219]=1;
 follow(story,story_at,actor(408,48),TargetKind::Spot);story.local[5]=1;
 follow(story,story_at,actor(408,46),TargetKind::Spot);story.local[6]=1;
 follow(story,story_at,actor(408,38),TargetKind::Interact);story.local[1]=1;
 const auto gate_trigger=actor(411,5);
 expect(follow(story,story_at,entrance(411,1,story),TargetKind::Spot)&&story.current_map_id==411&&
        follow(story,story_at,gate_trigger,TargetKind::Infer)&&story_at==gate_trigger.cell,
        "native gate approach and scene are reachable before any treasure or optional passage receipt");
 story.scenario[225]=1;
 const auto blocked_gate=actor(411,9);
 // Arrival 2 uses the room's cropped bake coordinates. The native editor
 // places this same point at (10, 29) before the 16-row origin is removed.
 const auto returned=entrance(411,2,story).cell;
 story_at=returned;
 expect(returned.layer==blocked_gate.cell.layer && returned.x==blocked_gate.cell.x &&
        returned.y==blocked_gate.cell.y+1 &&
        follow(story,story_at,blocked_gate,TargetKind::Interact)&&story_at==returned,
        "the post-scene gate is an adjacent interaction with the central barrier");
 map_state::Resolver after_gate(story,fixture::records);
 const auto gate_rows=connected_objects_snapshot(408,after_gate,{});
 int listed_gate=0;
 for (const auto& row : gate_rows) {
  if(row.map_id==411 && (row.entity_id==5||row.entity_id==8||row.entity_id==9||row.entity_id==10)) {
   ++listed_gate;
   expect(row.entity_id==9 && row.event_type==L"Interactive Object",
          "other cave floors list the sealed gate barrier under Objects after the scene");
  }
 }
 expect(listed_gate==1,"one gate destination replaces the retired trigger and duplicate flanks");
 expect(!fixture::wrong_owner,"no native API enters the route worker");std::printf("Sealed Gate physical qualification: %d journeys/%d continuations/%d failures/owner%d\n",journeys,transfers,failures,fixture::wrong_owner.load());return failures?1:0;
}
}
int main(int argc,char** argv){
 const auto mode=argc>1?std::string_view(argv[1]):std::string_view{};
 return mode=="--diagnostic"?diagnostic():sealed_fixture::qualify(mode=="--lower-reach");
}
