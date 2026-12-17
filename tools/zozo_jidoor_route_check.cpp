// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Existing production routes for all animated early magicite and the static lamp.
#define main retained_jidoor_floating_main
#include "floating_continent_route_check.cpp"
#undef main
namespace jidoor_fixture {
using namespace floating_fixture;int errors=0,cases=0;
void check(bool ok,const char* why){++cases;if(!ok){++errors;std::printf("FAIL %s\n",why);}}
Cell entry(int map,int point=1){for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type==baked::ObjType::PointIn&&o.a==point)return{o.layer,o.tx,o.ty};std::abort();}
Planned direct(map_state::Flags f,Cell at,int entity,int target_map=0){if(!target_map)target_map=f.current_map_id;const auto* row=fixture::records.get(baked::name_of(*baked::submap_by_map_id(f.current_map_id)));if(const auto* a=row?row->get(L"area_id"):nullptr)f.current_area_id=int(a->n);RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;obstacles(s);for(const auto& o:baked::grids(*baked::submap_by_map_id(target_map)).objects)if(o.entity_id()==entity&&o.type!=baked::ObjType::Warp&&o.type!=baked::ObjType::PointIn){s.goal.map_id=target_map;s.goal.entity_id=entity;s.goal.cell={o.layer,o.tx,o.ty};s.goal.raw_name=baked::object_identifier(o);s.kind=o.type==baked::ObjType::GotoMap?TargetKind::Transition:TargetKind::Interact;break;}Planned p;std::thread w([&]{p=plan_snapshot(s);});w.join();return p;}

void replay_zozo_chest(int origin,Cell start) {
    constexpr int chest_map=391;
    const Cell chest_cell{1,6,9};
    const auto& chests=baked::grids(*baked::submap_by_map_id(chest_map)).objects;
    const auto chest=std::find_if(chests.begin(),chests.end(),[&](const auto& object){
        return object.type==baked::ObjType::TreasureBox&&Cell{object.layer,object.tx,object.ty}==chest_cell;
    });
    if(chest==chests.end()){check(false,"the logged 6F chest matches the actual map bake");return;}
    auto f=floating_fixture::flags();f.global[0]=1;f.scenario[286]=0;f.current_area_id=38;
    int map=origin;
    Cell at=start;
    Pending continuation;
    int moved=0;
    std::vector<int> jumps;
    bool reached=false;
    for(int leg=0;leg<16;++leg){
        f.current_map_id=map;
        RouteSnapshot s(map_state::Resolver(f,fixture::records));
        s.map_id=map;s.submap=baked::submap_by_map_id(map);s.layer=at.layer;
        s.position=world_of_cell(*s.submap,at);s.locale=L"en";
        s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;
        s.goal.map_id=chest_map;s.goal.entity_id=chest->entity_id();s.goal.cell=chest_cell;
        s.goal.raw_name=baked::object_identifier(*chest);s.kind=TargetKind::Interact;
        s.pending=std::move(continuation);
        obstacles(s);
        Planned planned;
        std::thread worker([&]{planned=plan_snapshot(s);});worker.join();
        const auto& path=planned.path;
        const auto receipt=planned.pending.incoming_transition;
        if(!follow_guide_walk(path,at,moved))break;
        if(!path.next_map_id){reached=map==chest_map;break;}
        if(!receipt||receipt->entry!=at)break;
        const bool jump=map==383&&receipt->destination==383;
        if(jump){
            const auto& phase=path.walk_phases.back();
            const auto& grid=baked::grids(*s.submap);
            const auto contact=std::find_if(grid.objects.begin(),grid.objects.end(),[&](const auto& actor){
                return baked_route::step_event(actor)&&actor.entity_id()==receipt->entity_id&&
                       actor.layer==at.layer&&actor.contains(at.x,at.y);
            });
            check(contact!=grid.objects.end()&&!phase.manual_after&&!phase.arrival_interaction,
                  "Autowalk reaches the actual rooftop jump and leaves the jump to native movement");
            jumps.push_back(receipt->entity_id);
        }
        {
            SnapshotScope scope(s);
            s.pending=std::move(planned.pending);
            check(note_trap_start(map,at)==jump,"the actual trigger starts the expected type of handoff");
            map=receipt->destination;at=receipt->arrival;
            record_map_arrival(map,at);
            check(!s.pending.incoming_transition&&!s.pending.completed_transitions.empty(),
                  "the observed landing releases the route for its next leg");
            continuation=std::move(s.pending);
        }
    }
    check(reached,"the ordinary cross-floor route reaches the selected 6F chest");
    check(jumps==std::vector<int>{133,135},"the chest route uses both required lower rooftop jumps");
    std::printf("Zozo 6F chest from %d: %d followed steps, %zu rooftop jumps, reached %d\n",
                origin,moved,jumps.size(),reached);
}

void check_zozo_stairs() {
    const auto* map=baked::submap_by_map_id(383);
    const auto& grid=baked::grids(*map);
    baked_route::Request request;
    request.submap=map;
    // These stair feet expose an extra north opening only after
    // climbing to Upper. Test entry from the north on Ground and the legal
    // approach into the step at the Relic Shop.
    for(const Cell stair:std::array<Cell,9>{{{2,13,38},{2,32,44},{2,32,41},{2,32,38},
                                          {2,35,55},{2,32,23},{2,32,20},{2,31,17},{2,31,14}}}){
        const Cell blocked{1,stair.x,stair.y-1};
        check(!baked_route::edge_allowed(request,grid,blocked,stair),
              "an Upper opening cannot grant entry through the Ground wall");
    }
    check(baked_route::edge_allowed(request,grid,{1,34,55},{2,35,55})&&
          baked_route::edge_allowed(request,grid,{2,35,55},{2,36,54}),
          "the west entry and native diagonal climb outside the Relic Shop remain usable");
}
}
int main(){using namespace jidoor_fixture;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;auto base=floating_fixture::flags();base.global[0]=1;base.scenario[286]=0;base.scenario[148]=base.scenario[149]=1;base.current_map_id=395;
 const auto* floor=baked::submap_by_map_id(395);const auto arrival=entry(395);
 for(unsigned mask=0;mask<16;++mask){auto f=base;for(int i=0;i<4;++i)f.scenario[size_t(150+i)]=(mask>>i)&1;map_state::Resolver state(f,fixture::records);
  for(const auto& object:baked::grids(*floor).objects){if(object.type==baked::ObjType::AnimEntity&&object.entity_id()>=21&&object.entity_id()<=24){const int id=object.entity_id(),bit=id-21;const bool pending=(mask&(1u<<bit))==0;check(state.active(*floor,object)==pending,"each animated pickup uses its own actual saved receipt");if(pending)check(direct(f,arrival,id).path.success,"every remaining animated pickup has a valid loaded-floor route");}if((mask&1)&&object.type==baked::ObjType::NPC&&baked::str(object.group)==L"ev_e_0307"&&(object.entity_id()==44||(object.entity_id()>=26&&object.entity_id()<=30)))check(!state.active(*floor,object)&&state.active(*floor,object,true),"uncertain party NPCs are not certified destinations and remain possible obstacles");}
 }
 for(int id:{21,22,23,24}){auto f=base;f.current_map_id=383;Cell at=entry(383);bool reached=false;
  for(int leg=0;leg<20;++leg){auto p=direct(f,at,id,395);std::printf("Zozo pickup%d map%d next%d success%d reason%s error%s\n",id,f.current_map_id,p.path.next_map_id,p.path.success,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.error).c_str());if(!p.path.success)break;if(!p.path.next_map_id){reached=f.current_map_id==395;break;}const auto receipt=p.pending.incoming_transition;if(!receipt)break;f.current_map_id=receipt->destination;at=receipt->arrival;f.local.fill(0);}
  check(reached,"all four animated pickups have complete remote-floor routes from Zozo entry");
 }
 {auto f=base;f.scenario[149]=0;map_state::Resolver state(f,fixture::records);for(const auto& o:baked::grids(*floor).objects)if(o.type==baked::ObjType::AnimEntity&&o.entity_id()>=21&&o.entity_id()<=24)check(!state.active(*floor,o),"pickups cannot appear before their native149 enabling scene");}
 {auto f=base;f.current_map_id=611;check(direct(f,entry(611),14).path.success,"the earlier message-only lamp painting remains physically approachable");const auto* room=baked::submap_by_map_id(611);bool edge=false;for(const auto& o:baked::grids(*room).objects)if(o.type==baked::ObjType::Warp&&o.entity_id()==14)edge=true;check(!edge,"the earlier lamp painting is not an invented later-mansion entrance");}
 check_zozo_stairs();
 replay_zozo_chest(388,{1,8,11});
 replay_zozo_chest(389,entry(389));
 replay_zozo_chest(383,entry(383,11));
 check(fixture::wrong_owner==0,"all route work uses owned data");std::printf("Zozo/Jidoor:%d assertions/%d failures\n",cases,errors);return errors||fixture::wrong_owner?1:0;
}
