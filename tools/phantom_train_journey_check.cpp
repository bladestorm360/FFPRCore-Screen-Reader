// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Native-stage witnesses using actual gates, actors, scene endpoints and exits.
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
#include "../src/core/fieldnav/autowalk_route.h"

namespace {
using namespace field;
using namespace baked_nav;

map_state::Flags train_flags(int map, int phase)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.treasure.fill(0);
    flags.global.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    flags.global[5] = 1;
    flags.current_map_id = map;
    constexpr std::array receipts{107,108,109,519,110,111,112,113,114,115};
    for (int i = 0; i < phase; ++i) flags.scenario[receipts[i]] = 1;
    flags.scenario[935] = 1;
    return flags;
}

RouteSnapshot chest_snapshot(int map, Cell start, int phase, int chest_map, int entity,
                             bool side_room_cleared = false)
{
    auto flags = train_flags(map, phase);
    flags.scenario[ff6_phantom_train::chest_scene_done] = side_room_cleared;
    RouteSnapshot snapshot(map_state::Resolver(flags, fixture::records));
    snapshot.submap = baked::submap_by_map_id(map);
    snapshot.map_id = map;
    snapshot.layer = start.layer;
    snapshot.position = world_of_cell(*snapshot.submap, start);
    snapshot.locale = L"en";
    snapshot.vehicle = {true,1,baked::transport(1)->type,{}};
    snapshot.kind = TargetKind::Interact;
    for (const auto& object : baked::grids(*baked::submap_by_map_id(chest_map)).objects) {
        if (object.entity_id() != entity) continue;
        if (object.type != baked::ObjType::TreasureBox &&
            !ff6_phantom_train::scripted_chest(6, chest_map, entity, baked::object_identifier(object))) continue;
        snapshot.goal = {chest_map,{object.layer,object.tx,object.ty},true,{},0,entity,baked::object_identifier(object)};
        snapshot.goal.object_type = int(baked::ObjType::TreasureBox);
        break;
    }
    for (const auto& source : baked::grids(*snapshot.submap).objects) {
        if (source.type == baked::ObjType::PointIn || source.type == baked::ObjType::GotoMap ||
            !snapshot.state.active(*snapshot.submap, source, true)) continue;
        const auto object = snapshot.state.effective(*snapshot.submap, source);
        NativeObstacle actor;
        actor.type = int(object.type);
        actor.id = object.entity_id();
        actor.raw_name = baked::object_identifier(source);
        actor.cell = {object.layer,object.tx,object.ty};
        actor.npc = object.type == baked::ObjType::NPC || object.type == baked::ObjType::ShopNPC;
        actor.chest = object.type == baked::ObjType::TreasureBox;
        actor.trigger = baked_route::step_event(object);
        actor.collider = object.type == baked::ObjType::CollisionEntity;
        actor.collision = object.a;
        if (object.type == baked::ObjType::Warp) {
            if ((object.d & 255) != 1) continue;
            actor.type = 2;
        }
        snapshot.obstacles.push_back(std::move(actor));
    }
    return snapshot;
}

Cell train_arrival(int map, int point, int phase)
{
    map_state::Resolver state(train_flags(map, phase), fixture::records);
    const auto* object = point_in(*baked::submap_by_map_id(map), point, state);
    if (!object) std::abort();
    return {object->layer,object->tx,object->ty};
}

bool follow_chest(int map, Cell cell, int phase, int chest_map, int entity)
{
    using namespace ffpr::fieldnav::autowalk;
    Pending pending;
    for (int leg = 0; leg < 36; ++leg) {
        auto snapshot = chest_snapshot(map, cell, phase, chest_map, entity);
        snapshot.pending = pending;
        Planned planned;
        std::thread worker([&] { planned = plan_snapshot(snapshot); });
        worker.join();
        const auto& path = planned.path;
        if (!path.success || path.walk_phases.empty() || path.required_trap || path.npc_approach) {
            std::printf("Train chest %d/%d failed from %d/%d at (%d,%d): %s %s\n", chest_map, entity, map,
                        phase, cell.x, cell.y, text::to_utf8(path.reason).c_str(), text::to_utf8(path.error).c_str());
            return false;
        }
        const auto& end = path.walk_phases.back();
        if (end.cells.empty() || planned.goal.map_id != chest_map || planned.goal.entity_id != entity) return false;
        pending = planned.pending;

        Route walk;
        walk.set(path.walk_phases,path.map_width,path.map_height,path.wraps,path.loop_axes);
        Step arrival;
        for (int i = 0; i <= path.step_count; ++i) {
            arrival = walk.next(cell);
            if (arrival.result != Result::Move) break;
            cell = arrival.next;
        }
        if ((arrival.result != Result::Arrived && arrival.result != Result::Action) || cell != end.cells.back())
            return false;
        if (phase == 10 && !path.next_map_id) {
            const int native_type = chest_map == 365 && entity == 2 ?
                int(baked::ObjType::Entity) : int(baked::ObjType::TreasureBox);
            return map == chest_map && arrival.interaction && arrival.interaction->entity_id == entity &&
                arrival.interaction->object_type == native_type && !arrival.interaction->continue_route;
        }
        if (pending.goal.map_id != chest_map || pending.goal.entity_id != entity) return false;
        if (arrival.field_action_script.empty()) {
            if (!path.next_map_id || !pending.incoming_transition ||
                pending.incoming_transition->destination != path.next_map_id ||
                pending.incoming_transition->entry != cell) return false;
            map = path.next_map_id;
            cell = pending.incoming_transition->arrival;
            continue;
        }
        if (arrival.result != Result::Action) return false;
        std::printf("Train chest %d/%d phase%d map%d %ls\n", chest_map, entity, phase, map,
                    std::wstring(arrival.field_action_script).c_str());
        if (phase == 9 && map == 624) {
            if (arrival.field_action_script != L"sc_e_0188" || path.next_map_id != 362 || arrival.interaction) return false;
            map = 362;
            cell = train_arrival(362, 1, 9);
            continue;
        }
        constexpr std::array scripts{L"sc_e_0160",L"sc_e_0161",L"sc_e_0163",L"sc_e_1050",L"sc_e_0185",
                                     L"sc_e_0186",L"sc_e_0187",L"sc_e_0188",L"sc_e_0189",L"sc_e_0189"};
        if (phase >= 10 || arrival.field_action_script != scripts[phase]) return false;
        const int interaction = phase == 4 ? 6 : (phase >= 8 ? 20 : -1);
        if (interaction >= 0) {
            if (!arrival.interaction || arrival.interaction->entity_id != interaction ||
                !arrival.interaction->continue_route || arrival.face_direction < 0) return false;
        } else if (arrival.interaction) return false;
        constexpr std::array destinations{0,357,0,0,624,0,0,362,624,0};
        if (path.next_map_id != destinations[phase]) return false;
        ++phase;
        switch (phase) {
        case 2: map = 357; cell = {1,29,11}; break;
        case 5: map = 624; cell = train_arrival(map, 11, phase); break;
        case 6: cell = {1,125,2}; break;
        case 7: cell = {1,97,5}; break;
        case 8: map = 362; cell = train_arrival(map, 1, phase); break;
        case 9: map = 624; cell = train_arrival(map, 12, phase); break;
        }
    }
    return false;
}
}

int main(){
 using namespace field;using namespace baked_nav;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;int failures=0;
 const auto expect=[&](bool pass,const char* why){if(!pass){++failures;std::printf("FAIL %s\n",why);}};
 {
  constexpr std::array chests{std::pair{363,10}, std::pair{365,2}, std::pair{369,7}, std::pair{369,8},
                              std::pair{369,9}, std::pair{369,10}};
  for (const auto [map, entity] : chests) {
   auto snapshot = chest_snapshot(357, {1,17,11}, 3, map, entity);
   Planned result;
   BrowsePlanned browse;
   std::thread worker([&] {
    result = plan_snapshot(snapshot);
    browse = plan_browse_snapshot(snapshot);
   });
   worker.join();
   std::printf("Selected chest %d/%d from first car: route=%d next=%d reason=%s\n",
               map, entity, result.path.success, result.path.next_map_id, text::to_utf8(result.path.reason).c_str());
   expect(result.path.success && !result.path.reason.empty() && result.pending.goal.entity_id == entity &&
          result.pending.goal.map_id == map, "the train chest follows a reachable prerequisite and retains its identity");
   expect(!browse.route.direct && !browse.route.reason.empty(), "chest browsing explains the train prerequisite");
   expect(follow_chest(357,{1,17,11},3,map,entity),
          "autowalk follows the actual train scripts and arrives at the selected chest");
  }
  expect(follow_chest(357,{1,29,11},2,363,10), "autowalk starts the train before routing to a chest");
  expect(follow_chest(360,train_arrival(360,1,3),3,369,10), "the other reported starting car uses the same chest progression");
  for (const bool cleared : {false,true}) {
   const int entity = cleared ? ff6_phantom_train::chest_after_scene : ff6_phantom_train::chest_before_scene;
   auto snapshot = chest_snapshot(365,train_arrival(365,1,10),10,365,entity,cleared);
   Planned contact;
   std::vector<RemoteObject> remote_chests;
   std::thread worker([&] {
    contact = plan_snapshot(snapshot);
    remote_chests = connected_objects_snapshot(364, snapshot.state);
   });
   const int native_type = int(cleared ? baked::ObjType::TreasureBox : baked::ObjType::Entity);
   worker.join();
   expect(contact.path.success && contact.path.next_map_id == 0 && !contact.path.walk_phases.empty() &&
          contact.path.walk_phases.back().arrival_interaction &&
          contact.path.walk_phases.back().arrival_interaction->entity_id == entity &&
          contact.path.walk_phases.back().arrival_interaction->object_type == native_type,
          "the side-room chest uses the real interaction type in either scene state");
   expect(std::count_if(remote_chests.begin(), remote_chests.end(), [&](const auto& row) {
       return row.map_id == 365 && row.type == baked::ObjType::TreasureBox && row.entity_id == entity;
   }) == 1, "the current side-room chest is listed once in the treasure category");
  }
 }
 struct Case{int map,point,phase,goal_map,entity;int engine=-1;};
 for(const auto test:std::array<Case,16>{{{355,1,0,355,1},{355,1,1,355,2},{357,1,2,357,2},{357,1,3,361,8},{361,1,4,361,6},{624,11,5,624,1},{624,11,6,624,2},{624,11,7,624,3},{362,1,8,362,20},{624,12,9,624,22},{362,1,9,362,20},{362,1,10,371,14},{371,1,10,371,10,7},{371,1,10,371,6,1},{371,1,10,356,5,5},{372,1,11,372,1}}}){
  const int map=test.map,phase=test.phase;
  const auto* sm=baked::submap_by_map_id(map);if(!sm)return 2;
  map_state::Flags f;f.scenario.fill(0);f.treasure.fill(0);f.global.fill(0);f.area.fill(0);f.local.fill(0);f.global[5]=1;f.current_map_id=map;
  const int stages[]{107,108,109,519,110,111,112,113,114,115};for(int i=0;i<std::min(phase,10);++i)f.scenario[stages[i]]=1;f.scenario[935]=phase>=2&&phase<11;f.scenario[936]=phase==11;f.scenario[123]=phase==11;
  if(map==371)f.scenario[119]=1; // native0207_1 entrance receipt
  if(test.engine>=0)for(int i=0;i<3;++i)f.scenario[120+i]=(test.engine>>i)&1;
  map_state::Resolver resolver(f,fixture::records);const auto* point=point_in(*sm,test.point,resolver);if(!point)return 2;
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.submap=sm;s.map_id=map;s.layer=point->layer;s.position=world_of_cell(*sm,{point->layer,point->tx,point->ty});s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.kind=TargetKind::Interact;
  if(map==357&&phase==2)s.position=world_of_cell(*sm,{1,29,11}); // final0161_1 player SetPos
  if(map==624&&phase==6)s.position=world_of_cell(*sm,{1,125,2}); //0186 player moves north once from125,3
  if(map==624&&phase==7)s.position=world_of_cell(*sm,{1,97,5}); // actual0187 final player landing, not its old Point11
  for(const auto& o:baked::grids(*baked::submap_by_map_id(test.goal_map)).objects)if(o.type!=baked::ObjType::Warp&&o.type!=baked::ObjType::PointIn&&o.entity_id()==test.entity){s.goal.map_id=test.goal_map;s.goal.entity_id=test.entity;s.goal.raw_name=baked::object_identifier(o);s.goal.cell={o.layer,o.tx,o.ty};s.kind=o.type==baked::ObjType::Entity||o.type==baked::ObjType::NPC?TargetKind::Interact:TargetKind::Spot;}
  for(const auto& source:baked::grids(*sm).objects){
   if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||!s.state.active(*sm,source,true))continue;
   const auto o=s.state.effective(*sm,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;
   if(o.type==baked::ObjType::Warp){if((o.d&255)!=1)continue;n.type=2;}s.obstacles.push_back(n);
  }
  Planned p;std::thread worker([&]{p=plan_snapshot(s);});worker.join();
  expect(p.path.success&&!p.path.required_trap&&!p.path.npc_approach,"each real native stage has an ordinary physical route without a fabricated encounter/fall");
  if(map==357&&phase==3)expect(p.path.next_map_id==624&&p.pending.incoming_transition&&p.pending.incoming_transition->arrival==Cell{1,151,5},"first-car west exit lands at actual624 Point2");
  if(map==357&&phase==2)expect(p.path.step_count==2,"post-boarding player starts29,11 and must actually reach the departure trigger");
  if(map==624&&phase==6)expect(p.path.step_count==6,"after the real pursuit movement, the next jump trigger is six west");
  if(map==357&&phase==3){
   auto state=s.state;const auto floors=connected_floors(sm,map,state);std::printf("First-car graph:");for(const auto& floor:floors)std::printf(" %d",floor.map_id);std::printf("\n");
   for(const auto& o:baked::grids(*sm).objects)if(o.type==baked::ObjType::Warp)std::printf("First-car warp id%d pos%d,%d dest%d point%d active%d consumed%d\n",o.entity_id(),o.tx,o.ty,o.a,o.b,state.active(*sm,o),state.consumed(*sm,o));
  }
  std::printf("Phantom map%d phase%d point%d,%d actors%zu to%d/%d: success%d next%d npc%d reason%s directions%s\n",map,phase,point->tx,point->ty,s.obstacles.size(),test.goal_map,test.entity,p.path.success,p.path.next_map_id,p.path.npc_approach,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
  int legs=0;
  while(p.path.success&&p.path.next_map_id>0&&legs<20){
   const auto receipt=p.pending.incoming_transition;expect(receipt.has_value(),"ordinary continuation retains its exact native arrival");if(!receipt)break;
   auto next_flags=f;next_flags.current_map_id=receipt->destination;next_flags.local.fill(0);
   RouteSnapshot next(map_state::Resolver(next_flags,fixture::records));next.map_id=receipt->destination;next.submap=baked::submap_by_map_id(next.map_id);next.layer=receipt->arrival.layer;next.position=world_of_cell(*next.submap,receipt->arrival);next.locale=L"en";next.vehicle=s.vehicle;next.goal=s.goal;next.kind=s.kind;
   for(const auto& source:baked::grids(*next.submap).objects){
    if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||!next.state.active(*next.submap,source,true))continue;
    const auto o=next.state.effective(*next.submap,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;
    if(o.type==baked::ObjType::Warp){if((o.d&255)!=1)continue;n.type=2;}next.obstacles.push_back(n);
   }
   std::thread continuation([&]{p=plan_snapshot(next);});continuation.join();++legs;
   std::printf("  continuation map%d at%d,%d: success%d next%d npc%d %s %s\n",next.map_id,receipt->arrival.x,receipt->arrival.y,p.path.success,p.path.next_map_id,p.path.npc_approach,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
   expect(p.path.success&&!p.path.required_trap&&!p.path.npc_approach,"complete intermediate-floor continuation remains physically usable");
  }
  expect(p.path.success&&p.path.next_map_id==0&&legs<20,"each stage reaches its final objective rather than only its first exit");
 }
 // Transfer109 availability must never hide the native message event. All
 // four entry sides/landings are source-qualified, not a first-branch guess.
 const auto* first=baked::submap_by_map_id(357);
 for(int value:{0,1}){
  map_state::Flags f;f.scenario.fill(0);f.global.fill(0);f.local.fill(0);f.area.fill(0);f.treasure.fill(0);f.current_map_id=357;f.scenario[108]=1;f.scenario[109]=value;
  map_state::Resolver state(f,fixture::records);int native=0,transfers=0;
  for(const auto& o:baked::grids(*first).objects)if(o.entity_id()==1||o.entity_id()==13||o.entity_id()==16||o.entity_id()==17){
   if(o.type==baked::ObjType::Event){expect(!state.consumed(*first,o),"message-only native door stays available before train start");++native;}
   if(o.type==baked::ObjType::Warp){expect(state.consumed(*first,o)==!value,"only the derived transfer requires actual109");expect(o.a==624&&o.b==(o.tx>20?1:2)&&((o.d>>8)&15)==(o.tx>20?8:2),"four doors retain their real facing, point and approach");++transfers;}
  }
  expect(native==4&&transfers==4,"exact four physical actors and four derived exits");
 }
 expect(!fixture::wrong_owner,"native ownership preserved");std::printf("Phantom stages:16 actual route witnesses/four conditional exits/%d failures/owner%d\n",failures,fixture::wrong_owner.load());return failures?1:0;
}
