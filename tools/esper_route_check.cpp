// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Current guide/native receipts/geometry, including player-operated pit falls.
#define main retained_esper_floating_main
#include "floating_continent_route_check.cpp"
#undef main
namespace esper_fixture {
using namespace floating_fixture;
int cases=0,errors=0,legs=0,falls=0,manuals=0;
void check(bool ok,const char* why){++cases;if(!ok){++errors;std::printf("FAIL %s\n",why);}}
void context(map_state::Flags& f){const auto* m=baked::submap_by_map_id(f.current_map_id);const auto* row=fixture::records.get(baked::str(m->name));if(const auto* a=row?row->get(L"area_id"):nullptr)f.current_area_id=int(a->n);}
Cell entrance(int map,int id){for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type==baked::ObjType::PointIn&&o.a==id)return{o.layer,o.tx,o.ty};std::abort();}
RouteSnapshot chest_snapshot(map_state::Flags flags, Cell from, int map, int id)
{
    context(flags);
    RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
    snapshot.map_id=flags.current_map_id;
    snapshot.submap=baked::submap_by_map_id(snapshot.map_id);
    snapshot.layer=from.layer;
    snapshot.position=world_of_cell(*snapshot.submap,from);
    snapshot.locale=L"en";
    snapshot.vehicle={true,1,baked::transport(1)->type,{}};
    snapshot.vehicle_shortcuts=false;
    snapshot.kind=TargetKind::Interact;
    const auto* target=baked::submap_by_map_id(map);
    for(const auto& object:baked::grids(*target).objects) {
        if(object.type!=baked::ObjType::TreasureBox||object.entity_id()!=id)continue;
        snapshot.goal={map,{object.layer,object.tx,object.ty},true,{},0,id,baked::object_identifier(object)};
        snapshot.goal.object_type=int(baked::ObjType::TreasureBox);
        break;
    }
    obstacles(snapshot);
    return snapshot;
}
bool follow_chest(map_state::Flags flags, Cell at, int map, int id, bool replay_sighting = false)
{
    using namespace ffpr::fieldnav::autowalk;
    struct Scene { std::wstring_view script; int map, receipt; std::optional<Cell> after; };
    constexpr Scene scenes[]{
        {L"sc_e_0541",422,277,{}}, {L"sc_e_0542",424,278,{}},
        {L"sc_e_0546",425,279,Cell{1,15,17}}, {L"sc_e_0547",425,280,Cell{1,16,21}},
    };
    Pending pending;
    int sighting_waits = 0;
    for (int leg=0; leg<24; ++leg) {
        auto snapshot=chest_snapshot(flags,at,map,id);
        snapshot.pending=pending;
        // Live map 424 still had the moving sighting actor at (26,28)
        // immediately after receipt 278 and field handback.
        const bool sighting_blocked = replay_sighting && sighting_waits < 2 &&
            flags.current_map_id==424 && flags.scenario[278]==1 && flags.scenario[279]==0;
        if (sighting_blocked) {
            const auto& actors=baked::grids(*snapshot.submap).objects;
            const auto actor=std::find_if(actors.begin(),actors.end(),[](const auto& object) {
                return object.type==baked::ObjType::NPC && object.entity_id()==20;
            });
            if (actor==actors.end()) return false;
            NativeObstacle observed;
            observed.cell={1,26,28};
            observed.type=int(actor->type);
            observed.id=actor->entity_id();
            observed.raw_name=baked::object_identifier(*actor);
            observed.npc=observed.movement_known=observed.wanders=true;
            snapshot.obstacles.push_back(std::move(observed));
        }
        Planned plan;
        std::thread worker([&] { plan=plan_snapshot(snapshot); });
        worker.join();
        const auto& path=plan.path;
        std::printf("Chest %d/%d leg %d from %d (%d,%d): success %d next %d NPC %d %.2f ms %s %s\n",
            map,id,leg,flags.current_map_id,at.x,at.y,path.success,path.next_map_id,path.npc_approach,plan.compute_ms,
            text::to_utf8(path.reason).c_str(),text::to_utf8(path.error).c_str());
        if (!path.success || path.walk_phases.empty() ||
            plan.goal.map_id!=map || plan.goal.entity_id!=id) return false;
        Route walk;
        walk.set(path.walk_phases,path.map_width,path.map_height,path.wraps,path.loop_axes);
        Step step;
        for (int tile=0; tile<=path.step_count; ++tile) {
            step=walk.next(at);
            if (step.result!=Result::Move) break;
            at=step.next;
        }
        if (sighting_blocked) {
            pending=std::move(plan.pending);
            if (step.result!=Result::Wait || !path.npc_approach || path.next_map_id ||
                path.reason!=L"Wait for the path to clear." ||
                !step.field_action_script.empty() || step.interaction || !plan.active->npc_approach ||
                !plan.active->key_approach || !pending.valid || pending.goal.map_id!=map ||
                pending.goal.entity_id!=id || pending.incoming_transition || pending.incoming_trap) return false;
            ++sighting_waits;
            continue;
        }
        if (path.npc_approach) return false;
        if (step.result!=Result::Action && step.result!=Result::Arrived) return false;
        if (!path.next_map_id && step.field_action_script.empty()) {
            return (!replay_sighting || sighting_waits==2) && flags.current_map_id==map &&
                step.interaction && step.face_direction>=0 &&
                step.interaction->entity_id==id && !step.interaction->continue_route &&
                step.interaction->object_type==int(baked::ObjType::TreasureBox);
        }
        pending=std::move(plan.pending);
        if (!pending.valid || pending.goal.map_id!=map || pending.goal.entity_id!=id) return false;
        if (!step.field_action_script.empty()) {
            const auto s=std::find_if(std::begin(scenes),std::end(scenes),[&](const Scene& scene) {
                return scene.script==step.field_action_script;
            });
            if (s==std::end(scenes) || s->map!=flags.current_map_id || flags.scenario[s->receipt]!=0 ||
                step.result!=Result::Action || step.interaction || !plan.active->key_approach ||
                (s->receipt==280 && flags.scenario[279]!=1)) return false;
            flags.scenario[s->receipt]=1;
            if (s->after) at=*s->after;
            continue;
        }
        const auto hop=pending.incoming_transition ? pending.incoming_transition : pending.incoming_trap;
        if (!hop || hop->destination!=path.next_map_id ||
            std::abs(at.x-hop->entry.x)+std::abs(at.y-hop->entry.y)>1) return false;
        if (hop->map_id==hop->destination && step.result!=Result::Action) return false;
        if (pending.incoming_trap && (hop->map_id!=426 || flags.scenario[280]!=1)) return false;
        auto* previous=g_pending;
        g_pending=&pending;
        note_trap_start(flags.current_map_id,at);
        record_map_arrival(hop->destination,hop->arrival);
        g_pending=previous;
        flags.current_map_id=hop->destination;
        at=hop->arrival;
        flags.local.fill(0);
    }
    return false;
}
ffpr::ff6::story::Plan model(const map_state::Flags& f,Cell at,field::puzzle_policy::Policy policy=field::puzzle_policy::navigation_only(true)){ffpr::ff6::story::Snapshot s;s.map=f.current_map_id;s.flags=f;s.player=at;s.locale=L"en";s.guidance=policy;return ffpr::ff6::story::plan(s);}
bool jump(map_state::Flags f,const baked::Object& arc,Cell landing){
 f.current_map_id=424;context(f);const auto* sm=baked::submap_by_map_id(424);const int delta[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
 for(int side=0;side<4;++side){const Cell from{arc.layer,arc.tx+delta[side][0],arc.ty+delta[side][1]};if(!baked::walkable(baked::grids(*sm),from.layer,from.x,from.y,true))continue;
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=424;s.submap=sm;s.layer=from.layer;s.position=world_of_cell(*sm,from);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.goal.map_id=424;s.goal.cell=landing;s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;s.kind=TargetKind::Spot;obstacles(s);
  Planned p;std::thread worker([&]{p=plan_snapshot(s);});worker.join();const auto r=p.pending.incoming_transition;
  auto at=from;
  if(p.path.success&&r&&r->entity_id==arc.entity_id()&&r->arrival==landing&&!p.path.walk_phases.empty()&&p.path.walk_phases.back().manual_after&&
     follow_guide_walk(p.path,at,walked_tiles)){++legs;++manuals;return true;}
 }
 return false;
}
std::optional<std::pair<int,int>> next(map_state::Flags& f,Cell& at){
 for(int step=0;step<32;++step){context(f);RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;obstacles(s);
  Planned result;ffpr::ff6::story::Plan advice;std::thread worker([&]{advice=model(f,at);if(advice.supported&&!advice.unknown&&!advice.finished&&!advice.targets.empty()){s.candidates=advice.targets;result=plan_snapshot(s);}});worker.join();
  std::printf("Esper map%d from%d,%d,%d goal%d/%d success%d next%d trap%d unknown%d candidates%zu error%s reason%s\n",s.map_id,at.layer,at.x,at.y,result.goal.map_id,result.goal.entity_id,result.path.success,result.path.next_map_id,result.path.required_trap,advice.unknown,advice.targets.size(),text::to_utf8(result.path.error).c_str(),text::to_utf8(result.path.reason).c_str());
  if(!result.path.success||result.path.npc_approach)return {};++legs;if(result.path.required_trap)++falls;
  for(const auto& phase:result.path.walk_phases)if(phase.manual_after)++manuals;
  if(!follow_guide_walk(result.path,at,walked_tiles))return {};
  if(!result.path.next_map_id)return std::pair{result.goal.map_id,result.goal.entity_id};
  auto receipt=result.pending.incoming_transition;if(!receipt)receipt=result.pending.incoming_trap;if(!receipt)return {};
  f.current_map_id=receipt->destination;at=receipt->arrival;f.local.fill(0);
 }
 return {};
}
}
int main(){
 using namespace esper_fixture;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records)||!json::parse(read("data/ff6/puzzles.json"),fixture::guide_recipes))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
 auto f=floating_fixture::flags();f.scenario.fill(0);f.current_map_id=422;context(f);Cell at=entrance(422,1);
 auto p=model(f,at);check(!p.supported&&p.note==L"No puzzle guide for this map","ordinary earlier cave access does not select the later story guide");f.scenario[276]=1;
 const auto navigation=field::puzzle_policy::navigation_only(true);
 const auto initial=model(f,at,navigation);
 check(initial.supported&&initial.targets.size()==1&&initial.targets[0].goal.entity_id==12,
       "Shift+G navigation policy starts at the first reachable cave sighting");
 map_state::Resolver browse(f,fixture::records);
 const auto listed=connected_objects_snapshot(422,browse);
 const auto town_row=[](const RemoteObject& row){return row.map_id>=180&&row.map_id<=187;};
 check(std::none_of(listed.begin(),listed.end(),town_row),"Esper Cave inventory does not cross the later scene transfer to Thamasa");
 check(std::any_of(listed.begin(),listed.end(),[](const RemoteObject& row){return row.map_id==424&&row.entity_id==16;}),
       "the cave's own bridge controls stay in the remote floor inventory");
 check(std::any_of(listed.begin(),listed.end(),[](const RemoteObject& row){return row.map_id==430&&row.entity_id==24;}),
       "the final cave scene remains a destination in the wider cave inventory");
 check(model(f,at,field::puzzle_policy::navigation_only(false)).targets.empty(),
       "the navigation toggle still governs the cave guide");
 auto reported=f;
 reported.scenario[277]=1;reported.treasure[146]=1;
 for(const auto [map,id]:{std::pair{423,8},std::pair{427,4},std::pair{428,4}}) {
     auto snapshot=chest_snapshot(reported,{1,9,23},map,id);
     const auto browse=plan_browse_snapshot(snapshot);
     check(!browse.route.direct && !browse.route.via_map_id &&
           browse.route.reason==L"Continue through the cave scene.","browse reports the actual first gate for the selected chest");
     check(follow_chest(reported,{1,9,23},map,id),"selected chest routes from the reported pose through native actions to the chest Confirm stance");
     check(follow_chest(f,at,map,id),"selected chest routes from the original cave entrance without a prior sighting");
 }
 check(follow_chest(reported,{1,9,23},423,8,true),
       "the selected chest waits for the logged moving actor twice, then resumes through to Confirm");
 auto already_across=reported;
 already_across.current_map_id=427;
 check(follow_chest(already_across,entrance(427,1),427,4),"a reachable chest does not manufacture a previously missed battle prerequisite");
 for(auto [flag,map,id]:{std::tuple{277,422,12},std::tuple{278,424,19},std::tuple{279,425,10},std::tuple{280,425,2}}){
  auto goal=next(f,at);check(goal==std::optional{std::pair{map,id}},"initial sightings/statues/actual Ultros trigger have complete physical routes");if(!goal)break;
  p=model(f,at);if(flag==280){check(p.puzzle_types==1&&p.targets.size()==1&&p.targets[0].instruction.find(L"Sketch")==std::wstring::npos,"the navigation guide reaches the battle without revealing its solution");}
  f.scenario[size_t(flag)]=1;
 }
 if(f.scenario[280]==1){
  check(!model(f,at).finished,"native battle280 does not finish before the actual Esper meeting");
  for(auto [flag,map]:{std::pair{148,427},std::pair{149,428}}){auto goal=next(f,at);check(goal==std::optional{std::pair{map,4}},"both pit-branch treasure chests are included before the meeting");if(!goal)break;f.treasure[size_t(flag)]=1;}
  if(f.treasure[149]==1){auto goal=next(f,at);check(goal==std::optional{std::pair{430,24}},"third branch reaches the actual Espers rather than stopping at a pit");p=model(f,at);check(!p.finished&&p.finish_on_scenario==281,"full native return281 owns completion");f.scenario[281]=1;check(model(f,at).finished,"actual full Esper-return receipt completes the journey");}
 }
 f.scenario[281]=0;f.scenario[277]=f.scenario[278]=0;f.scenario[279]=1;f.scenario[280]=0;p=model(f,at);check(p.targets.size()==1&&p.targets[0].goal.map_id==425&&p.targets[0].goal.entity_id==2,"missed optional sightings cannot send a later player backwards after statue279");
 for(int entity:{16,17,18}){
  const auto* sm=baked::submap_by_map_id(424);const auto& grid=baked::grids(*sm);std::vector<const baked::Object*> arcs;for(const auto& o:grid.objects)if(o.type==baked::ObjType::Warp&&o.entity_id()==entity)arcs.push_back(&o);
  check(arcs.size()==1&&(arcs[0]->d&255)==2&&arcs[0]->a==-1,"each manual bridge control has one same-floor native crossing");
  if(arcs.size()==1){const auto land=entrance(424,arcs[0]->b);check(land.layer==1&&baked::walkable(grid,land.layer,land.x,land.y,true),"native final jump landing is on the current ground geometry");check(jump(f,*arcs[0],land),"each real bridge jump is routed from an accessible side through its own manual receipt to the exact native landing");}
 }
 for(int entity:{10,11,12}){const auto& grid=baked::grids(*baked::submap_by_map_id(426));std::vector<const baked::Object*> arcs;for(const auto& o:grid.objects)if(o.type==baked::ObjType::Warp&&o.entity_id()==entity)arcs.push_back(&o);check(arcs.size()==1&&arcs[0]->a==424,"each real return pit has exactly one destination");if(arcs.size()==1){auto land=entrance(424,arcs[0]->b);check(baked::walkable(baked::grids(*baked::submap_by_map_id(424)),land.layer,land.x,land.y,true),"post-fall eight-step landing is on real geometry");}}
 check(fixture::wrong_owner==0,"guide and route workers own no native API/pointer");
 std::printf("Esper:%d assertions/%d real legs/%d walked tiles/%d trap legs/%d manual phases/%d failures\n",cases,legs,walked_tiles,falls,manuals,errors);return errors?1:0;
}
