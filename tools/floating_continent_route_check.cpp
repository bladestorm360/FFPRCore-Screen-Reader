// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Actual authored objectives and production planner on the native map/state.
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
#include "../src/games/ff6/story_model.cpp"
#include "../src/games/ff6/dream_train_maze.cpp"
#include "../src/games/ff6/zone_eater_roof_model.cpp"
#include "../src/games/ff6/sealed_gate_model.cpp"
#include "guide_walk_fixture.h"
// The planner fixture already uses owned raw names. Match the model fixture's
// read-only label facade; names do not substitute for any route/state behavior.
namespace field {std::wstring safe_event_label(const std::wstring& raw,const std::wstring&,int,int,int){return raw;}}
namespace floating_fixture {
using namespace field;using namespace baked_nav;
int walked_tiles=0;
void obstacles(RouteSnapshot& s){
 for(const auto& source:baked::grids(*s.submap).objects){
  if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||source.type==baked::ObjType::Warp||!s.state.active(*s.submap,source,true))continue;
  const auto o=s.state.effective(*s.submap,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);
 }
}
map_state::Flags flags(){map_state::Flags f;f.scenario.fill(0);f.treasure.fill(0);f.local.fill(0);f.area.fill(0);f.global.fill(0);f.global[0]=2;f.global[5]=1;f.scenario[286]=1;f.current_map_id=431;f.current_area_id=58;return f;}
void probe(map_state::Flags f,Cell at,int id){
 RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";s.goal.map_id=s.map_id;s.goal.entity_id=id;s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;
 for(const auto& source:baked::grids(*s.submap).objects)if(source.type!=baked::ObjType::Warp&&source.type!=baked::ObjType::PointIn&&source.entity_id()==id){const auto o=s.state.effective(*s.submap,source);s.goal.cell={o.layer,o.tx,o.ty};s.goal.raw_name=baked::object_identifier(source);s.kind=baked_route::step_event(o)?TargetKind::Spot:TargetKind::Interact;break;}
 obstacles(s);Planned p;std::thread worker([&]{p=plan_snapshot(s);});worker.join();
 const auto& g=baked::grids(*s.submap);
 std::printf("Floating map%d area1=%d/2=%d/3=%d/4=%d/5=%d story292=%d from%d,%d,%d walk%d to%d success%d next%d trap%d reason%s %s\n",s.map_id,f.area[1].value_or(-1),f.area[2].value_or(-1),f.area[3].value_or(-1),f.area[4].value_or(-1),f.area[5].value_or(-1),f.scenario[292].value_or(-1),at.layer,at.x,at.y,baked::walkable(g,at.layer,at.x,at.y,true),id,p.path.success,p.path.next_map_id,p.path.required_trap,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
}
void apply(map_state::Flags& f,const json::Value* values){
 if(!values)return;
 const auto bank=[&](const wchar_t* name,auto& into){if(const auto* rows=values->get(name))for(const auto& r:rows->arr){if(r.arr.size()!=2)std::abort();const int i=int(r.arr[0].n);if(i<0||i>=int(into.size()))std::abort();into[size_t(i)]=int(r.arr[1].n);}};
 bank(L"scenario",f.scenario);bank(L"area",f.area);bank(L"local",f.local);bank(L"treasure",f.treasure);bank(L"global",f.global);
}

bool check_blackjack_inventory()
{
    const auto* continent = baked::submap_by_map_id(431);
    if (!continent) return false;
    bool return_filtered = false, save_room_browsable = false;
    for (const auto& edge : edges_of(baked::grids(*continent), 431)) {
        if (edge.dest_map_id == 119 && edge.object->entity_id() == 155)
            return_filtered = ff6_inventory_boundary(431, edge) && ff6_inventory_boundary(631, edge);
        if (edge.dest_map_id == 432 && edge.object->entity_id() == 72)
            save_room_browsable = !ff6_inventory_boundary(431, edge) && !ff6_inventory_boundary(631, edge);
    }
    std::printf("Floating Continent inventory: return excluded %d, save room included %d\n",
                return_filtered, save_room_browsable);
    return return_filtered && save_room_browsable;
}
bool follow(map_state::Flags& f,Cell& at,int id,bool guided=false,int selected_chest=0){
 for(int leg=0;leg<16;++leg){
  RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=f.current_map_id;s.submap=baked::submap_by_map_id(s.map_id);s.layer=at.layer;s.position=world_of_cell(*s.submap,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";s.goal.map_id=s.map_id;s.goal.entity_id=id;s.goal.avoid_other_events=true;s.goal.allow_scripted_crossings=true;
  for(const auto& source:baked::grids(*s.submap).objects)if(source.type!=baked::ObjType::Warp&&source.type!=baked::ObjType::PointIn&&source.entity_id()==id){const auto o=s.state.effective(*s.submap,source);s.goal.cell={o.layer,o.tx,o.ty};s.goal.raw_name=baked::object_identifier(source);s.kind=baked_route::step_event(o)?TargetKind::Spot:TargetKind::Interact;break;}
  obstacles(s);Planned p;std::thread worker([&]{
   if(guided){
    ffpr::ff6::story::Snapshot input;input.map=f.current_map_id;input.flags=f;input.player=at;input.locale=L"en";
    auto advice=selected_chest ? ffpr::ff6::story::plan_floating_continent_chest(input,selected_chest)
                               : ffpr::ff6::story::plan(input);
    if(!advice.supported||advice.unknown||advice.finished||advice.targets.empty())return;
    s.candidates=std::move(advice.targets);
   }
   p=plan_snapshot(s);
  });worker.join();
  std::printf("Floating journey map%d stage%d from%d,%d,%d to%d leg%d success%d next%d trap%d %s %s\n",f.current_map_id,f.area[1].value_or(-1),at.layer,at.x,at.y,id,leg,p.path.success,p.path.next_map_id,p.path.required_trap,text::to_utf8(p.path.reason).c_str(),text::to_utf8(p.path.full_description).c_str());
  if(!p.path.success||p.path.required_trap)return false;
  if(guided&&p.goal.entity_id!=id){std::printf("FAIL authored guide chose%d rather than expected%d\n",p.goal.entity_id,id);return false;}
  if(!p.path.next_map_id && ffpr::ff6::floating_continent::passage_switch(s.map_id,id)) {
   // Native zero-mask Confirm only succeeds with the party on the control.
   // Apply the following receipt only after the walker offers that action.
   constexpr std::array controls{std::pair{135,Cell{2,36,36}},std::pair{96,Cell{2,59,47}},
                                 std::pair{87,Cell{2,52,32}},std::pair{80,Cell{2,82,38}}};
   const auto native=std::ranges::find_if(controls,[id](const auto& control){return control.first==id;});
   const auto& phases=p.path.walk_phases;
   if(native==controls.end()||phases.empty()||phases.back().cells.empty()||
      phases.back().cells.back()!=native->second||!phases.back().manual_after||
      !phases.back().native_interaction_prompt||!phases.back().action_after.empty()||phases.back().arrival_interaction) {
    std::printf("FAIL switch %d did not leave the prompt to the native marker at its own tile\n",id);
    return false;
   }
   if(id==135&&at==Cell{2,36,37}&&p.path.step_count!=1)return false;
  }
  if(!p.path.next_map_id && selected_chest==id) {
   const auto& phases=p.path.walk_phases;
   if(phases.empty()||!phases.back().arrival_interaction||
      phases.back().arrival_interaction->entity_id!=id||
      phases.back().arrival_interaction->object_type!=int(baked::ObjType::TreasureBox)) {
    std::printf("FAIL selected chest %d did not publish its native interaction\n",id);
    return false;
   }
  }
  if(!follow_guide_walk(p.path,at,walked_tiles))return false;
  if(!p.path.next_map_id)return true;
  const auto receipt=p.pending.incoming_transition;if(!receipt)return false;
  f.current_map_id=receipt->destination;at=receipt->arrival;
  if(guided&&id<0&&f.current_map_id==p.goal.map_id){
   if(!(at==p.goal.cell)){std::printf("FAIL native waypoint arrival%d,%d,%d differs from%d,%d,%d\n",at.layer,at.x,at.y,p.goal.cell.layer,p.goal.cell.x,p.goal.cell.y);return false;}
   return true;
  }
  if(receipt->entity_id==52||receipt->entity_id==53)f.area[1]=5;
 }
 return false;
}
int scenario(const json::Value& cases){
 if(cases.arr.empty()||cases.arr.size()>64)return 2;int failures=0,steps=0;
 for(const auto& row:cases.arr){
  auto f=flags();if(const auto* m=row.get(L"map"))f.current_map_id=int(m->n);apply(f,row.get(L"initial"));
  const auto* start=row.get(L"start"),*list=row.get(L"steps");if(!start||start->arr.size()!=3||!list||list->arr.size()>128)return 2;
  Cell at{int(start->arr[0].n),int(start->arr[1].n),int(start->arr[2].n)};
  const auto* guide=row.get(L"guide");
  const auto* selected=row.get(L"selected_chest");
  for(const auto& step:list->arr){++steps;const auto* e=step.get(L"entity");if(!e)return 2;const bool ok=follow(f,at,int(e->n),guide&&guide->b,selected?int(selected->n):0);const auto* wanted=step.get(L"reachable");const bool expected=!wanted||wanted->b;
   if(ok!=expected){++failures;std::printf("FAIL expected reachability%d\n",expected);break;}
   apply(f,step.get(L"after"));if(const auto* pos=step.get(L"landing")){if(pos->arr.size()!=3)return 2;at={int(pos->arr[0].n),int(pos->arr[1].n),int(pos->arr[2].n)};}
  }
 }
 std::printf("Floating sequential cases:%zu cases/%d steps/%d walked tiles/%d failures/owner%d\n",cases.arr.size(),steps,walked_tiles,failures,fixture::wrong_owner.load());return failures||fixture::wrong_owner?1:0;
}

int burning_house()
{
 auto f=flags();
 f.current_map_id=412;
 f.current_area_id=56;
 f.scenario[271]=f.scenario[272]=f.scenario[273]=1;
 f.scenario[286]=0;
 Cell at{1,6,14};
 constexpr std::array expected_maps{413,414,415,417,419,420};
 struct FlameMove {int map,id;Cell before,after;};
 constexpr std::array flame_moves{
  FlameMove{413,1,{1,6,15},{1,7,15}},
  FlameMove{413,3,{1,4,13},{1,5,13}},
  FlameMove{414,1,{1,11,19},{1,11,20}},
  FlameMove{414,2,{1,5,15},{1,4,15}},
  FlameMove{414,3,{1,4,10},{1,5,10}},
  FlameMove{414,4,{1,10,9},{1,10,10}},
  FlameMove{415,2,{1,7,9},{1,7,10}},
  FlameMove{417,2,{1,7,9},{1,7,10}}
 };
 std::array<bool,flame_moves.size()> moved{};
 size_t transfers=0;
 for(int leg=1;leg<=20;++leg) {
  RouteSnapshot s(map_state::Resolver(f,fixture::records));
  s.map_id=f.current_map_id;
  s.submap=baked::submap_by_map_id(s.map_id);
  s.layer=at.layer;
  s.position=world_of_cell(*s.submap,at);
  s.vehicle={true,1,baked::transport(1)->type,{}};
  s.locale=L"en";
  obstacles(s);
  const auto& grid=baked::grids(*s.submap);
  baked_route::Request movement;
  movement.submap=s.submap;
  for(size_t i=0;i<flame_moves.size();++i) {
   const auto& move=flame_moves[i];
   if(s.map_id!=move.map)continue;
   // A legal one-tile movement observation stays within the native MoveArea
   // and leaves the flame active for the next planner snapshot.
   const auto actor=std::ranges::find_if(s.obstacles,[&](const auto& npc) {
    return npc.npc && npc.id==move.id && npc.cell==move.before;
   });
   if(actor==s.obstacles.end())return 1;
   actor->movement_known=actor->wanders=true;
   if(!moved[i])continue;
   if(!baked_route::edge_allowed(movement,grid,move.before,move.after) ||
      !std::ranges::any_of(grid.objects,[&](const auto& area) {
       return area.type==baked::ObjType::MoveArea && area.contains(move.after.x,move.after.y);
      }))return 1;
   actor->cell=move.after;
  }
  ffpr::ff6::story::Snapshot input;
  input.map=s.map_id;input.flags=f;input.player=at;input.locale=L"en";
  Planned p;
  std::thread worker([&] {
   auto advice=ffpr::ff6::story::plan(input);
   if(advice.supported&&!advice.unknown&&!advice.finished&&!advice.targets.empty()) {
    s.candidates=std::move(advice.targets);
    p=plan_snapshot(s);
   }
  });
  worker.join();
  std::printf("Burning House map%d from%d,%d,%d leg%d success%d next%d %s %s\n",s.map_id,
    at.layer,at.x,at.y,leg,p.path.success,p.path.next_map_id,text::to_utf8(p.path.reason).c_str(),
    text::to_utf8(p.path.full_description).c_str());
  if(!p.path.success||p.path.required_trap||p.path.walk_phases.empty())return 1;
  const auto& end=p.path.walk_phases.back();
  if(end.cells.empty())return 1;
  if(s.map_id==412&&f.scenario[274]==0) {
   // The first room's automatic urgency scene does not move the leader.
   constexpr Cell trigger{1,6,13};
   namespace walk=ffpr::fieldnav::autowalk;
   walk::Route follower;
   follower.set(p.path.walk_phases,p.path.map_width,p.path.map_height,p.path.wraps,p.path.loop_axes);
   const auto first=follower.next(at);
   if(first.result!=walk::Result::Move||first.x!=0||first.y!=1||first.next!=trigger)return 1;
   at=first.next;
   ++walked_tiles;
   f.scenario[274]=1;
   continue;
  }
  if(!follow_guide_walk(p.path,at,walked_tiles))return 1;
  if(end.wait_for_npc) {
   bool advanced=false;
   for(size_t i=0;i<flame_moves.size();++i) {
    const auto& move=flame_moves[i];
    if(moved[i] || s.map_id!=move.map || at.layer!=move.before.layer ||
       std::abs(at.x-move.before.x)+std::abs(at.y-move.before.y)!=1)continue;
    moved[i]=advanced=true;
    std::printf("  observe flame%d move from %d,%d to %d,%d\n",move.id,
                move.before.x,move.before.y,move.after.x,move.after.y);
    break;
   }
   if(!advanced)return 1;
   continue;
  }
  if(!p.path.next_map_id) {
   if(s.map_id!=420||p.goal.map_id!=420||p.goal.entity_id!=1||at!=Cell{2,9,19}||
      !moved[0]||!moved[2]||transfers!=expected_maps.size()||fixture::wrong_owner.load())return 1;
   std::printf("Burning House: %d production legs, %d walked tiles, six native transfers, flame wait/replan, exact boss trigger\n",leg,walked_tiles);
   return 0;
  }
  const auto receipt=p.pending.incoming_transition;
  if(!receipt||transfers>=expected_maps.size()||receipt->destination!=expected_maps[transfers++])return 1;
  f.current_map_id=receipt->destination;
  at=receipt->arrival;
 }
 return 1;
}

bool chest_gates()
{
 using namespace ffpr::ff6;
 const auto* map=baked::submap_by_map_id(floating_continent::first_map);
 if(!map)return false;
 std::vector<int> chests;
 for(const auto& object:baked::grids(*map).objects)
    if(object.type==baked::ObjType::TreasureBox)chests.push_back(object.entity_id());
 std::sort(chests.begin(),chests.end());
 if(chests!=std::vector{6,8,10,154})return false;
 story::Snapshot state;
 state.map=floating_continent::first_map;
 state.flags=flags();
 const auto early=story::plan_floating_continent_chest(state,floating_continent::escape_chest);
 state.flags.scenario[292]=1;
 state.flags.area[1]=11;
 const auto late=story::plan_floating_continent_chest(state,floating_continent::escape_chest);
 state.flags.treasure[152]=1;
 const auto opened=story::plan_floating_continent_chest(state,floating_continent::escape_chest);
 if(!early.finished||!early.targets.empty()||early.note!=L"Story gated"||
    !late.finished||!late.targets.empty()||late.note!=floating_continent::escape_cut_off||
    !opened.finished||!opened.targets.empty()||!opened.note.empty())return false;
 const std::vector<StoryTarget> targets{
     {{.map_id=431,.cell={2,98,39},.entity_id=8,.object_type=int(baked::ObjType::TreasureBox)},TargetKind::Interact},
     {{.map_id=431,.cell={2,103,20},.entity_id=10,.object_type=int(baked::ObjType::TreasureBox)},TargetKind::Interact},
     {{.map_id=631,.cell={2,103,21},.entity_id=10,.object_type=int(baked::ObjType::TreasureBox)},TargetKind::Interact}
 };
 for (const int started : {0,1}) {
    auto live=flags();
    live.scenario[292]=started;
    ExitSnapshot input(false,map_state::Resolver(live,fixture::records));
    auto& route=input.route;
    route.map_id=431;route.submap=map;route.layer=2;route.position=world_of_cell(*map,{2,48,24});
    std::vector<bool> hidden;
    std::thread worker([&]{hidden=story_gate_mask(input,targets,{});});
    worker.join();
    if(hidden!=std::vector<bool>{false,started==0,started==0})return false;
 }
 std::puts("Floating Continent: four baked chests, story-gate filter, escape cutoff, opened receipt");
 return true;
}

bool save_point_browse()
{
    // The player log supplied this successful same-map detour. Replay the
    // browse projection separately from path search using the logged result.
    const MapGoal goal{.map_id=431,.cell={2,7,20},.entity_id=4,.object_type=int(baked::ObjType::SavePoint)};
    PathInfo directions;
    directions.success=true;
    directions.step_count=136;
    directions.next_map_id=431;
    directions.description=L"2 West, 1 South, 1 West, 2 South, 6 West, 2 North, and 32 more";
    BrowseRoute browse;
    browse_route_summary(directions,goal,true,browse);
    std::printf("Floating save point browse: bearing %d, explicit steps %d\n",
                browse.same_floor_detour,directions.step_count);
    return browse.same_floor_detour && browse.reason.empty() && !directions.description.empty();
}
}
int main(int argc,char** argv){using namespace floating_fixture;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records)||!json::parse(read("data/ff6/puzzles.json"),fixture::guide_recipes))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
 if(!check_blackjack_inventory()||!chest_gates()||!save_point_browse())return 1;
 if(argc==2&&std::string(argv[1])=="--burning-house")return burning_house();
 if(argc==1||(argc==2&&std::string(argv[1])!="--diagnostic")){json::Value cases;if(!json::parse(read(argc==1?"tools/floating_continent_cases.json":argv[1]),cases))return 2;return scenario(cases);}
 auto f=flags();for(Cell at:{Cell{2,4,19},Cell{2,4,9}})for(int id:{157,151,135,96,87,80,71,160})probe(f,at,id);
 f.scenario[287]=f.scenario[288]=1;for(int area=0;area<=4;++area){f.area[1]=area;for(int i=2;i<=6;++i)f.area[i]=1;for(int id:{135,96,87,80,71,160})probe(f,{2,4,19},id);}
 auto escape=flags();escape.current_map_id=631;escape.scenario[292]=1;escape.scenario[291]=1;for(int area=4;area<=11;++area){escape.area[1]=area;for(int id:{52,43,40,35,32,31,29,21,17,11})probe(escape,{2,67,24},id);}
 std::printf("Floating initial physical diagnostic: owner%d; no guide-completeness claim\n",fixture::wrong_owner.load());return fixture::wrong_owner?1:0;
}
