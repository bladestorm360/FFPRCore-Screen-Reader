// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Real Narshe floor changes, chest routes and the later Locke door checks.
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
namespace narshe {
using namespace field;using namespace baked_nav;
RouteSnapshot capture(const baked::Submap& room,map_state::Flags f,baked_route::Cell start,
                      const baked::Object& target,int target_map=3){
 f.current_map_id=room.first_map_id;
 RouteSnapshot s(map_state::Resolver(f,fixture::records));s.submap=&room;s.map_id=room.first_map_id;s.layer=start.layer;s.position=world_of_cell(room,start);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;
 s.goal.map_id=target_map;s.goal.cell={target.layer,target.tx,target.ty};s.goal.entity_id=target.entity_id();s.goal.raw_name=baked::object_identifier(target);
 s.goal.object_type=static_cast<int>(target.type);
 s.kind=target.type==baked::ObjType::GotoMap?TargetKind::Transition:baked_route::step_event(target)?TargetKind::Spot:TargetKind::Interact;
 s.goal.examine=s.kind==TargetKind::Interact;
 for(const auto& source:baked::grids(room).objects){
  if(source.type==baked::ObjType::Warp||source.type==baked::ObjType::PointIn||!s.state.active(room,source,true))continue;
  const auto o=s.state.effective(room,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.enabled=n.applies=true;
  n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(std::move(n));
 }
 return s;
}

template<class Expect>
void check_post_defense_chests(Expect expect)
{
 const auto* house=baked::submap_by_map_id(17);
 if(!house){expect(false,"Jun's House loads",17);return;}
 map_state::Flags state;
 state.scenario.fill(0);state.treasure.fill(0);
 state.global.fill(0);state.area.fill(0);state.local.fill(0);
 for(const int receipt:{0,1,2,3,4,5,6,9,10,11,12,13,14,24,25,26,37,38,44,50,66,67,68,69,
         85,88,89,90,91,92,93,94,95,97,98,99,104,114,118,121,122,123,124,125,126,128,135,136,137,138})
    state.scenario[receipt]=1;
 state.scenario[3*256+132]=state.scenario[3*256+206]=1;
 state.current_map_id=17;state.current_area_id=7;state.active_party_members=4;
 state.party_locke=false;state.party_gau=false;state.party_terra=false;state.party_cyan=true;
 state.party_edgar=true;state.treasure[10]=1;
 const auto* street=baked::submap_by_map_id(3);
 if(!street){expect(false,"Narshe 1F loads",3);return;}
 for(const auto& entrance:baked::grids(*street).objects) {
   if(entrance.type!=baked::ObjType::Event||entrance.entity_id()!=197)continue;
   auto selected=capture(*street,state,{2,52,39},entrance,3);
   selected.kind=TargetKind::Transition;
   const auto path=plan_snapshot(selected).path;
   expect(path.success&&!path.walk_phases.empty()&&!path.walk_phases.back().cells.empty()&&
       path.walk_phases.back().cells.back()==baked_route::Cell{2,52,37}&&!path.walk_phases.back().manual_after,
       "the labeled treasure-room entrance ends on the reported step-on doorway",197);
 }
 map_state::Resolver remote(state,fixture::records);
 unsigned later_locks=0;
 for(const auto& object:baked::grids(*street).objects){
   if(baked::str(object.group)!=L"ev_e_0703"||object.type!=baked::ObjType::Entity)continue;
   ++later_locks;
   expect(!remote.active(*street,object,true),"unknown wall state cannot add a door from the later ruin chapter",object.entity_id());
 }
 expect(!remote.known(*street)&&later_locks==6,"the unknown map-local wall state still has all six later locks in the bake",3);
 const auto* warehouse=baked::submap_by_map_id(16);
 if (warehouse) for(const auto& chest:baked::grids(*warehouse).objects) {
   if(chest.type!=baked::ObjType::TreasureBox||chest.entity_id()!=5)continue;
   auto ground=capture(*street,state,{1,18,24},chest,16);
   const auto route=plan_snapshot(ground);
   const auto& hop=route.pending.incoming_transition;
   std::printf("Chief's door to the warehouse: %d steps, next %d, trigger %d, arrival L%d %d,%d\n",
      route.path.step_count,route.path.next_map_id,hop?hop->entity_id:0,
      hop?hop->arrival.layer:0,hop?hop->arrival.x:0,hop?hop->arrival.y:0);
   bool wall_crossing=false,used_stair=false;
   for(const auto& phase:route.path.walk_phases)for(size_t step=1;step<phase.cells.size();++step) {
      const auto& at=phase.cells[step];
      if(at!=baked_route::Cell{2,48,26})continue;
      used_stair=true;
      wall_crossing|=phase.cells[step-1]==baked_route::Cell{1,47,26};
   }
   expect(route.path.success&&route.path.next_map_id==16&&hop&&hop->entity_id==197,
       "the warehouse route from the chief's house stays on Narshe streets until the warehouse door",16);
   expect(used_stair&&!wall_crossing,"the street route uses the stair without crossing its solid west face",16);
 }
 if (warehouse) for(const auto& chest:baked::grids(*warehouse).objects) {
   if(chest.type!=baked::ObjType::Entity||chest.entity_id()!=22)continue;
   const auto classification=ff6_narshe::chest_state(6,16,chest.entity_id(),baked::object_identifier(chest),
       chest.layer,chest.tx,chest.ty);
   expect(classification==ff6_narshe::ChestState::Locked &&
       ff6_narshe::chest_state(6,17,20,baked::object_identifier(chest),1,19,8)==ff6_narshe::ChestState::Other,
       "the locked chest identity is specific to the physical treasure-room chest",22);
   auto local=capture(*warehouse,state,{1,7,10},chest,16);
   local.goal.object_type=int(baked::ObjType::TreasureBox);
   const auto route=plan_snapshot(local);
   expect(route.path.success&&!route.path.walk_phases.empty()&&
       route.path.walk_phases.back().arrival_interaction&&route.path.walk_phases.back().arrival_interaction->entity_id==22&&
       route.path.walk_phases.back().arrival_interaction->object_type==int(baked::ObjType::Entity),
       "the treasure category keeps the native scripted chest interaction",22);
 }
 const auto* light=baked::submap_by_map_id(320);
 if(light)for(const auto& demonstration:baked::grids(*light).objects) {
   if(demonstration.type!=baked::ObjType::Event||demonstration.entity_id()!=17)continue;
   auto early=state;
   for(int receipt=67;receipt<=138;++receipt)early.scenario[receipt]=0;
   early.scenario[64]=early.scenario[65]=early.scenario[66]=1;
   constexpr baked_route::Cell from_guard{1,38,55};
   auto closed=capture(*street,early,from_guard,demonstration,320);
   const auto route=plan_snapshot(closed);
   const auto* end=route.path.walk_phases.empty()?nullptr:&route.path.walk_phases.back();
   expect(route.path.success&&end&&end->manual_after&&end->arrival_interaction&&
       end->arrival_interaction->entity_id==132&&route.pending.goal.map_id==320,
       "a light room request first leads to the native rock while the mine entrance is closed",132);
   auto browsed=capture(*street,early,from_guard,demonstration,320);
   const auto browse=plan_browse_snapshot(browsed);
   expect(browse.route.reason==L"Twist the stone to open the mine entrance",
       "the mine destination explains the rock prerequisite while browsing",132);
   if(end&&!end->cells.empty()) {
      early.scenario[67]=1;
      early.local[1]=1;
      auto open=capture(*street,early,end->cells.back(),demonstration,320);
      std::erase_if(open.obstacles,[](const auto& actor){return actor.id==132||actor.id==354;});
      const auto continuation=plan_snapshot(open);
      expect(continuation.path.success&&continuation.path.next_map_id>0&&
          (!continuation.active||!continuation.active->key_approach),
          "after the rock opens, the native cave route takes over",132);
   }
 }
 constexpr baked_route::Cell near_chest{1,7,12}, near_gau{1,18,17}, street_arrival{2,49,14};
 for(const int target_map:{14,16,5}){
   const auto* floor=baked::submap_by_map_id(target_map);
   if(!floor){expect(false,"chest floor loads",target_map);continue;}
   for(const auto& chest:baked::grids(*floor).objects){
     if(chest.type!=baked::ObjType::TreasureBox)continue;
     for(const auto start: {near_chest, near_gau}){
       auto s=capture(*house,state,start,chest,target_map);
       for(auto& npc:s.obstacles){
         if(npc.id!=26&&npc.id!=31)continue;
         npc.movement_known=npc.wanders=true;
         npc.cell=npc.id==26 ? baked_route::Cell{1,18,16} : baked_route::Cell{1,13,17};
       }
       const auto result=plan_snapshot(s);
       auto preview=capture(*house,state,start,chest,target_map);
       preview.obstacles=s.obstacles;
       const auto browse=plan_browse_snapshot(preview).route;
       std::printf("Post-defense chest %d:%d from L%d,%d,%d -> %d %s %s\n",
           target_map,chest.entity_id(),start.layer,start.x,start.y,result.path.next_map_id,
           result.path.success?"ready":"blocked",text::to_utf8(result.path.reason).c_str());
       expect(result.path.success&&result.path.next_map_id==3&&result.pending.valid&&
              result.pending.goal.map_id==target_map&&result.pending.goal.entity_id==chest.entity_id()&&
              !result.path.npc_approach,"chest keeps its destination and leaves through the reachable exit",target_map);
       expect(browse.via_map_id==3&&browse.reason.empty(),"browse gives the same Narshe 1F connection",target_map);
       const auto& front_door=result.pending.incoming_transition;
       expect(front_door&&front_door->entity_id==3&&front_door->arrival==street_arrival,
              "walk to Jun's front door and use its native arrival on Narshe 1F",target_map);
       if(start!=near_chest||!front_door)continue;

       auto pending=result.pending;
       auto arrival=street_arrival;
       auto after_entry=state;
       for(const int next_map : target_map==5 ? std::vector<int>{4,5} : std::vector<int>{target_map}){
         const auto* room=baked::submap_by_map_id(pending.incoming_transition->destination);
         if(!room){expect(false,"intermediate room loads",next_map);break;}
         auto leg=capture(*room,after_entry,arrival,chest,target_map);
         leg.pending=pending;
         {
           SnapshotScope scope(leg);
           note_trap_start(pending.incoming_transition->map_id,pending.incoming_transition->entry);
           record_map_arrival(room->first_map_id,arrival);
         }
         auto resumed=plan_snapshot(leg);
         if(next_map==4){
           // The school introduction is optional during the story. If it was
           // skipped, the Old Man blocks the entrance until his scene sets 79.
           const auto& phases=resumed.path.walk_phases;
           const auto old_man=std::find_if(leg.obstacles.begin(),leg.obstacles.end(),
               [](const auto& actor){return actor.npc&&actor.id==144;});
           const auto end=!phases.empty()&&!phases.back().cells.empty()?phases.back().cells.back():baked_route::Cell{};
           const bool manual=resumed.path.success&&resumed.path.npc_approach&&
              resumed.pending.valid&&!phases.empty()&&!phases.back().cells.empty()&&
              phases.back().manual_after&&phases.back().arrival_direction>=0&&old_man!=leg.obstacles.end()&&
              end.layer==old_man->cell.layer&&std::abs(end.x-old_man->cell.x)+std::abs(end.y-old_man->cell.y)==1;
           expect(manual,"the first school visit asks for the Old Man's actual conversation",3);
           if(!manual)break;
           after_entry.scenario[79]=1;
           arrival=end;
           auto unlocked=capture(*room,after_entry,arrival,chest,target_map);
           unlocked.pending=resumed.pending;
           resumed=plan_snapshot(unlocked);
         }
         const auto& hop=resumed.pending.incoming_transition;
         const bool works=resumed.path.success&&resumed.path.next_map_id==next_map&&
            !resumed.path.npc_approach&&hop&&hop->destination==next_map;
         std::printf("  Resume from %d L%d,%d,%d toward %d:%d: success%d next%d npc%d hop%d, %s %s\n",
            room->first_map_id,arrival.layer,arrival.x,arrival.y,target_map,chest.entity_id(),
            resumed.path.success,resumed.path.next_map_id,resumed.path.npc_approach,hop?hop->destination:0,
            text::to_utf8(resumed.path.reason).c_str(),text::to_utf8(resumed.path.error).c_str());
         expect(works,"autowalk continuation uses the next native entrance",next_map);
         if(!works)break;
         pending=resumed.pending;
         arrival=hop->arrival;
       }
       if(pending.incoming_transition->destination!=target_map)continue;
       auto final_leg=capture(*floor,after_entry,arrival,chest,target_map);
       final_leg.pending=pending;
       {
         SnapshotScope scope(final_leg);
         note_trap_start(pending.incoming_transition->map_id,pending.incoming_transition->entry);
         record_map_arrival(target_map,arrival);
       }
       const auto reached=plan_snapshot(final_leg);
       std::printf("  Arrival in %d L%d,%d,%d at chest %d: success%d next%d npc%d active%d, %s %s\n",
          target_map,arrival.layer,arrival.x,arrival.y,chest.entity_id(),reached.path.success,
          reached.path.next_map_id,reached.path.npc_approach,reached.active!=nullptr,
          text::to_utf8(reached.path.reason).c_str(),text::to_utf8(reached.path.error).c_str());
       const auto& phases=reached.path.walk_phases;
       const auto end=!phases.empty()&&!phases.back().cells.empty()?phases.back().cells.back():baked_route::Cell{};
       expect(reached.path.success&&reached.path.next_map_id==0&&!reached.path.npc_approach&&
              reached.active&&!phases.empty()&&end.layer==chest.layer&&
              std::abs(end.x-chest.tx)+std::abs(end.y-chest.ty)==1&&phases.back().arrival_direction>=0,
              "the final leg reaches the selected chest on its actual floor",target_map);
     }
   }
 }
}
}
int main(){using namespace narshe;int failures=0,cases=0,doors=0;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto expect=[&](bool okay,const char* text,int id){++cases;if(!okay){++failures;std::printf("FAIL Narshe%d %s\n",id,text);}};
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;const auto* room=baked::submap_by_map_id(3);if(!room)return 2;
 map_state::Flags f;f.scenario.fill(1);for(int bit=411;bit<=416;++bit)f.scenario[bit]=0;f.treasure.fill(0);f.global.fill(0);f.global[0]=3;f.global[5]=1;f.area.fill(0);f.local.fill(0);f.current_map_id=3;f.current_area_id=int(fixture::records.get(L"Map_20010")->get(L"area_id")->n);
 const auto& grid=baked::grids(*room);const baked::Object* entry=nullptr;for(const auto& o:grid.objects)if(o.type==baked::ObjType::PointIn&&o.a==1){entry=&o;break;}if(!entry)return 2;
 const baked_route::Cell start{entry->layer,entry->tx,entry->ty};std::printf("Native Narshe entry%d,%d,%d\n",start.layer,start.x,start.y);
 const auto* metadata=fixture::records.get(L"Map_20010")->get(L"party_gates");if(!metadata||metadata->arr.size()!=6)return 2;
 {auto flag=f;flag.party_locke.reset();const auto unknown=map_state::Resolver(flag,fixture::records).signature();flag.party_locke=false;const auto absent=map_state::Resolver(flag,fixture::records).signature();flag.party_locke=true;const auto present=map_state::Resolver(flag,fixture::records).signature();expect(unknown!=absent&&absent!=present&&unknown!=present,"membership changes invalidate cached reachability",0);}
 std::thread worker([&]{
  for(const auto& row:metadata->arr){
   const int id=int(row.get(L"id")->n),bit=int(row.get(L"receipt")->n);const baked::Object* door=nullptr;
   for(const auto& o:grid.objects)if(o.type==baked::ObjType::Entity&&o.entity_id()==id){door=&o;break;}if(!door){expect(false,"exact door resolves",id);continue;}++doors;
   const baked::Object* exit=nullptr;int closest=INT_MAX;
   for(const auto& o:grid.objects)if(o.type==baked::ObjType::GotoMap){const int distance=std::abs(o.tx-door->tx)+std::abs(o.ty-door->ty)+8*(o.layer!=door->layer);if(distance<closest){closest=distance;exit=&o;}}
   // The treasure-house entrance is native Event197, with its entry scene,
   // rather than an ordinary GotoMap. Its exact identity is source-established.
   if(id==114)for(const auto& o:grid.objects)if(o.type==baked::ObjType::Event&&o.entity_id()==197){exit=&o;closest=std::abs(o.tx-door->tx)+std::abs(o.ty-door->ty);}
   std::printf("Door%d L%d at%d,%d exitL%d at%d,%d destination%d distance%d\n",id,door->layer,door->tx,door->ty,exit?exit->layer:-1,exit?exit->tx:-1,exit?exit->ty:-1,exit?exit->a:-1,closest);
   expect(exit&&closest<=2,"real destination exit is immediately behind this door",id);if(!exit||closest>2)continue;
   for(int mode=0;mode<3;++mode){
    f.party_locke=mode==0?std::optional<bool>{}:std::optional<bool>(mode==2);
    if(mode==0){
     auto diagnostic=capture(*room,f,start,*door);SnapshotScope scope(diagnostic);
     const auto goals=goals_for(*room,{door->layer,door->tx,door->ty},TargetKind::Interact);
     std::printf("Door%d diagnostic known%d active%d possible%d startWalk%d goalCount%zu shape%u,%u d%d b%d\n",id,
      diagnostic.state.known(*room),diagnostic.state.active(*room,*door),diagnostic.state.active(*room,*door,true),
      baked::walkable(grid,start.layer,start.x,start.y,true),goals.cells.size(),door->tw,door->th,door->d,door->b);
    }
    auto front=capture(*room,f,start,*door);auto approach=plan_snapshot(front);expect(approach.path.success,"closed door front remains reachable regardless of ability",id);
    auto s=capture(*room,f,start,*exit);const auto p=plan_snapshot(s);
    std::printf("Door%d mode%d success%d manual%d reason%s error%s\n",id,mode,p.path.success,p.active&&p.active->key_approach,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.error).c_str());
    expect(mode==2?p.path.success:!p.path.success&&p.path.reason==L"Story gated","behind-door route respects actual active Locke",id);
    if(mode==2)expect(p.active&&p.active->key_approach&&!p.path.walk_phases.empty()&&p.path.walk_phases.back().manual_after,"valid virtual journey stops for manual native unlocking",id);
    if(mode==2&&!p.path.walk_phases.empty())expect(p.path.walk_phases.back().native_interaction_prompt&&p.path.walk_phases.back().action_after.empty(),"the actual lock supplies the only interaction prompt",id);
    auto browsing=capture(*room,f,start,*exit);const auto b=plan_browse_snapshot(browsing);
    expect(mode==2?b.route.reason!=L"Story gated":!b.route.direct&&b.route.reason==L"Story gated","browse uses the same capability gate",id);
   }
   f.party_locke=false;f.magic_keys=99;f.party_thief=true;auto unrelated=capture(*room,f,start,*exit);expect(!plan_snapshot(unrelated).path.success,"FFIII key/Thief values cannot open an FFVI lock",id);f.magic_keys.reset();f.party_thief.reset();
   f.scenario[bit]=1;auto opened=capture(*room,f,start,*exit);const auto p=plan_snapshot(opened);expect(p.path.success&&(!p.active||!p.active->key_approach),"native opened receipt permits passage without Locke",id);f.scenario[bit]=0;
   // Native353 (the Falcon) enables ev_e_0703's locks. A real pre-collapse
   // profile cannot retain that later receipt while clearing297 alone.
   f.scenario[297]=f.scenario[353]=0;auto early=capture(*room,f,start,*exit);const auto unblocked=plan_snapshot(early);expect(unblocked.path.success&&(!unblocked.active||!unblocked.active->key_approach),"World of Balance houses do not acquire later Locke locks early",id);f.scenario[297]=f.scenario[353]=1;
  }
 check_post_defense_chests(expect);
 });worker.join();expect(doors==6,"all six source locks exercised",0);expect(fixture::wrong_owner==0,"no worker native API/pointer access",0);
 std::printf("Narshe party gates:%d doors/%d cases/%d failures/owner%d\n",doors,cases,failures,fixture::wrong_owner.load());return failures||fixture::wrong_owner?1:0;
}
