// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Actual guide/planner on captured native quest receipts and physical rooms.
#define main floating_fixture_entry
#include "floating_continent_route_check.cpp"
#undef main
namespace south_figaro {
using namespace floating_fixture;
map_state::Flags initial(){auto f=flags();f.scenario.fill(0);for(int i=0;i<=51;++i)f.scenario[size_t(i)]=1;f.scenario[98]=1;f.global[0]=1;f.current_map_id=38;return f;}
void context(map_state::Flags& f){const auto* room=baked::submap_by_map_id(f.current_map_id);f.current_area_id=int(fixture::records.get(baked::str(room->name))->get(L"area_id")->n);}
Cell entrance(int map,int point){for(const auto&o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type==baked::ObjType::PointIn&&o.a==point)return{o.layer,o.tx,o.ty};std::abort();}
ffpr::ff6::story::Plan model(map_state::Flags f,Cell at,bool cider_clue=false){ffpr::ff6::story::Snapshot state;state.map=f.current_map_id;state.flags=f;state.player=at;state.locale=L"en";state.south_figaro_cider_clue=cider_clue;return ffpr::ff6::story::plan(state);}
map_state::Resolver observed_state(const map_state::Flags& f){
 if(f.current_map_id!=1)return map_state::Resolver(f,fixture::records);
 // The native world initializer's51 branch emits this exact SetEntities.
 // Production captures that observation even when earlier native world calls
 // make pure initializer projection unknown. A Flags-only fake omits it.
 fixture::captured_map_state=f;fixture::observed_group_map=1;
 fixture::observed_map_groups={f.scenario[51]==1?L"ev_e_0066_1":L"ev_e_0066"};
 return map_state::Resolver();
}
void observed_obstacles(RouteSnapshot& s){
 if(!s.submap->world){obstacles(s);return;}
 for(const auto& source:baked::grids(*s.submap).objects){
  if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||source.type==baked::ObjType::Warp)continue;
  const std::wstring group=baked::str(source.group);
  if(!group.empty()&&group!=L"entity_default"&&!fixture::observed_map_groups.count(group))continue;
  if(!s.state.active(*s.submap,source,true))continue;
  const auto o=s.state.effective(*s.submap,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);
 }
}
bool follow(map_state::Flags& f,Cell& at,int expected,int& hops,bool cider_clue=false){
 for(int leg=0;leg<24;++leg){context(f);const auto* room=baked::submap_by_map_id(f.current_map_id);RouteSnapshot s(observed_state(f));s.map_id=f.current_map_id;s.submap=room;s.layer=room->world?1:at.layer;s.position=world_of_cell(*room,at);s.locale=L"en";s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;observed_obstacles(s);Planned p;ffpr::ff6::story::Plan advice;
  std::thread worker([&]{advice=model(f,at,cider_clue);if(advice.supported&&!advice.unknown&&!advice.finished){s.candidates=advice.targets;p=plan_snapshot(s);}});worker.join();
  std::printf("South guide map%d at%d,%d,%d walk%d expected%d chose%d targetmap%d success%d next%d npc%d unknown%d note%s reason%s\n",s.map_id,at.layer,at.x,at.y,baked::walkable(baked::grids(*room),at.layer,at.x,at.y,true),expected,p.goal.entity_id,p.goal.map_id,p.path.success,p.path.next_map_id,p.path.npc_approach,advice.unknown,text::to_utf8(advice.note).c_str(),text::to_utf8(p.path.reason).c_str());
  if(!advice.supported||advice.unknown||advice.finished||!p.path.success||p.path.required_trap)return false;
  if (p.goal.prefer_cardinal) {
   for (const auto* compass : {L"Northeast",L"Northwest",L"Southeast",L"Southwest",L"together"})
    if (p.path.full_description.find(compass) != std::wstring::npos) return false;
  }
  if(!p.path.next_map_id){if(p.path.npc_approach||p.goal.entity_id!=expected)return false;for(const auto& phase:p.path.walk_phases)if(!phase.cells.empty())at=phase.cells.back();return true;}
  const auto receipt=p.pending.incoming_transition;if(!receipt)return false;++hops;f.current_map_id=receipt->destination;at=receipt->arrival;f.local.fill(0);
  if(expected<0&&f.current_map_id==p.goal.map_id)return at==p.goal.cell;
 }return false;
}

bool weapon_shop_route(int door_x, bool passage_open)
{
    auto flags = initial();
    flags.scenario[52] = 1;  // The reported save has the merchant outfit.
    if (passage_open) for (int receipt = 53; receipt <= 57; ++receipt) flags.scenario[receipt] = 1;
    if (passage_open) flags.scenario[53] = 0;
    flags.current_map_id = passage_open ? 38 : 62;
    Cell from = passage_open ? entrance(38,7) : Cell{2,9,13};
    Pending pending;
    MapGoal goal;
    goal.map_id = 38;
    goal.cell = {1,door_x,17};
    const auto& town = baked::grids(*baked::submap_by_map_id(38));
    const auto door = std::find_if(town.objects.begin(),town.objects.end(),[&](const auto& object){
        return object.type == baked::ObjType::GotoMap && object.a == 59 && object.contains(door_x,17);
    });
    if (door == town.objects.end()) return false;
    goal.entity_id = door->entity_id();
    goal.raw_name = baked::object_identifier(*door);
    goal.object_type = int(door->type);
    std::set<std::tuple<int,int,int,int,int,int,int>> transfers;
    for (int step = 0; step < 12; ++step) {
        context(flags);
        const auto* room = baked::submap_by_map_id(flags.current_map_id);
        RouteSnapshot snapshot(observed_state(flags));
        snapshot.map_id = flags.current_map_id;
        snapshot.submap = room;
        snapshot.layer = from.layer;
        snapshot.position = world_of_cell(*room,from);
        snapshot.vehicle = {true,1,1,{}};
        snapshot.locale = L"en";
        snapshot.goal = goal;
        snapshot.kind = TargetKind::Transition;
        snapshot.pending = pending;
        observed_obstacles(snapshot);
        Planned route;
        std::thread worker([&]{
            route = plan_snapshot(snapshot);
            snapshot.pending = route.pending;
            if (const auto receipt = snapshot.pending.incoming_transition) {
                SnapshotScope scope(snapshot);
                note_trap_start(snapshot.map_id,receipt->entry);
                record_map_arrival(receipt->destination,receipt->arrival);
            }
        });
        worker.join();
        const auto hop = route.pending.incoming_transition;
        std::printf("Shop%d %d/%d,%d,L%d -> %d, %d steps, finished transitions%zu, reason %s\n",
                    door_x,snapshot.map_id,from.x,from.y,from.layer,route.path.next_map_id,route.path.step_count,
                    snapshot.pending.completed_transitions.size(),text::to_utf8(route.path.reason).c_str());
        if (!passage_open && route.path.npc_approach) {
            // The castle-town guard lane is still occupied at this point
            // in Locke's scenario. Ordinary directions can approach the
            // obstruction, but must stop before triggering an interaction.
            return snapshot.map_id == 38 && !hop && route.path.next_map_id == 0 &&
                snapshot.pending.completed_transitions.size() >= 2 && !route.path.reason.empty() &&
                !route.path.walk_phases.empty() &&
                !route.path.walk_phases.back().arrival_interaction &&
                route.path.walk_phases.back().action_after == L"Blocked by an NPC";
        }
        if (!route.path.success) return false;
        if (!hop) return route.path.next_map_id == 0 && flags.current_map_id == 38 && !route.path.npc_approach &&
            !route.path.walk_phases.empty() && !route.path.walk_phases.back().cells.empty() &&
            route.path.walk_phases.back().cells.back() == goal.cell;
        if (!transfers.emplace(hop->map_id,from.layer,from.x,from.y,hop->x,hop->y,hop->destination).second) return false;
        flags.current_map_id = hop->destination;
        flags.local.fill(0);
        from = hop->arrival;
        pending = snapshot.pending;
    }
    return false;
}
}
int main(int argc,char**argv){using namespace south_figaro;int failures=0,cases=0,hops=0;std::setvbuf(stdout,nullptr,_IONBF,0);auto expect=[&](bool ok,const char*why){++cases;if(!ok){++failures;std::printf("FAIL %s\n",why);}};const auto read=[](const char*p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records)||!json::parse(read("data/ff6/puzzles.json"),fixture::guide_recipes))return 2;fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
 if(argc==2&&std::string(argv[1])=="--geometry"){
  for(int map:{38,60,61}){const auto* room=baked::submap_by_map_id(map);const auto& grid=baked::grids(*room);std::printf("ROOM%d %dx%d\n",map,room->width,room->height);
   for(const auto&o:grid.objects)if(o.type==baked::ObjType::PointIn||o.type==baked::ObjType::GotoMap)std::printf("LINK%d type%d entity%d at%d,%d,%d a%d b%d\n",map,int(o.type),o.entity_id(),o.layer,o.tx,o.ty,o.a,o.b);
   if(map==38)continue;
   for(int layer:{1,2}){std::printf("LAYER%d\n",layer);for(int y=5;y<std::min<int>(room->height,28);++y){std::printf("%02d ",y);for(int x=0;x<room->width;++x){char ch=baked::walkable(grid,layer,x,y,true)?'.':'#';for(const auto&o:grid.objects)if(o.layer==layer&&o.tx==x&&o.ty==y){if(o.type==baked::ObjType::NPC)ch='N';else if(o.type==baked::ObjType::GotoMap)ch='E';else if(o.type==baked::ObjType::PointIn)ch='I';}std::putchar(ch);}std::putchar('\n');}}
  }return 0;
 }
 if(argc==2&&std::string(argv[1])=="--world"){
  auto f=initial();for(int i=54;i<=62;++i)f.scenario[size_t(i)]=1;f.current_map_id=1;context(f);const auto* room=baked::submap_by_map_id(1);map_state::Resolver state(f,fixture::records);const auto& grid=baked::grids(*room);auto at=entrance(1,5);
  for(const auto&o:grid.objects)if(o.type==baked::ObjType::GotoMap&&(o.a==333||o.a==630))std::printf("CAVE EDGE%d destination%d point%d active%d consumed%d at%d,%d native group%s\n",o.entity_id(),o.a,o.b,state.active(*room,o,true),state.consumed(*room,o),o.tx,o.ty,text::to_utf8(baked::str(o.group)).c_str());
  for(int y=at.y-1;y<=at.y+1;++y)for(int x=at.x-1;x<=at.x+1;++x)std::printf("WORLD cell%d,%d attr%d foot%d\n",x,y,baked::attribute(grid,x,y),baked::group_crosses(1,baked::attribute(grid,x,y)));
  std::printf("FOOT id1 type%d group%d\n",baked::transport(1)->type,baked::transport(1)->group);
  int hops=0;follow(f,at,7,hops);return 0;
 }
 if(argc==2){json::Value cases;if(!json::parse(read(argv[1]),cases))return 2;return floating_fixture::scenario(cases);}
 // Exact final player pose of sc_e_0066_1, rather than a generic town entry
 // whose arrival is outside this locked-down scenario's accessible pocket.
 auto f=initial();Cell at{1,47,43};
 {
  context(f);
  const auto* town = baked::submap_by_map_id(38);
  RouteSnapshot request(observed_state(f));
  request.map_id = 38; request.submap = town; request.layer = 1;
  request.position = world_of_cell(*town,at); request.locale = L"en"; request.vehicle = {true,1,1,{}};
  observed_obstacles(request);
  const auto guide = model(f,at);
  expect(guide.targets.size() == 1 && guide.targets.front().goal.prefer_cardinal,
         "Locke's first guide request carries the cardinal routing rule");
  if (guide.targets.size() == 1) {
   request.candidates = guide.targets;
   Planned result;
   std::thread worker([&]{ result = plan_snapshot(request); });
   worker.join();
   expect(result.path.success && result.path.next_map_id == 62 && result.path.walk_phases.size() == 1,
          "the exact scenario start still reaches the Item Shop entry");
   if (result.path.success && result.path.walk_phases.size() == 1) {
    const auto runs = baked_route::legs(result.path.walk_phases.front().cells);
    std::printf("Item Shop direction runs %zu: %s\n",runs.size(),text::to_utf8(result.path.full_description).c_str());
    expect(std::any_of(runs.begin(),runs.end(),[](const auto& run){return run.dir < 4 && run.count >= 3;}) &&
           result.path.full_description.find(L"Northeast") == std::wstring::npos,
           "the full Item Shop approach uses grouped runs and names actual key combinations");
   }
  }
 }
 struct Step {int target,receipt;};
 bool cider_clue=false;
 for(const auto step:{Step{8,52},Step{0,0},Step{8,0},Step{103,53},Step{108,54},Step{7,55},Step{8,0},Step{1,56},Step{1,57},Step{7,0},Step{19,-1},Step{1,58},Step{11,59},Step{6,60},Step{1,61},Step{1,62},Step{7,582},Step{21,583},Step{2,63},Step{3,64}}){
  const bool ok=follow(f,at,step.target,hops,cider_clue);expect(ok,"full native sequence reaches the next real operation");if(!ok)break;
  if(step.receipt>0){f.scenario[size_t(step.receipt)]=1;if(step.receipt==52){f.scenario[53]=0;f.local[1]=1;}if(step.receipt==53)f.scenario[52]=0;if(step.receipt==59)f.scenario[52]=f.scenario[53]=0;}
  else if(step.receipt<0)f.scenario[52]=f.scenario[53]=0;
  else if(step.target==8)f.local[1]=1;
  else if(step.target==0)cider_clue=true;
  else if(step.target==7)f.local[1]=1;
  // Merchant44's reviewed battle script independently gives costume52; the
  // cider callback then gives55 and leaves the player at native6,12/Upper.
  if(step.receipt==55){f.scenario[52]=1;f.scenario[53]=0;at={2,6,12};}
  // Uncostumed sc_e_0078_2 finishes its native jump24,15/layer2=Ground.
  if(step.receipt==58){f.current_map_id=48;at={1,24,15};f.local.fill(0);}
 }
 {auto unknown=initial();unknown.scenario[52].reset();expect(model(unknown,entrance(38,1)).unknown,"unknown disguise never certifies an outfit");auto retry=initial();retry.scenario[55]=retry.scenario[56]=1;retry.current_map_id=38;auto p=model(retry,entrance(38,13));expect(p.supported&&!p.unknown&&p.targets.size()==1&&p.targets[0].goal.map_id==60&&p.targets[0].goal.entity_id==1,"wrong-password return resumes second option without repeating completed cider/disguise steps");}
 {auto retry=initial();retry.current_map_id=62;retry.local[1]=1;auto pos=Cell{2,5,9};expect(follow(retry,pos,8,hops),"failed merchant Steal leaves and re-enters the native room before retrying");}
 {auto retry=initial();retry.scenario[52]=1;retry.current_map_id=38;retry.local[1]=retry.local[2]=1;auto pos=Cell{2,10,19};expect(follow(retry,pos,8,hops,true),"both defeated green soldiers lead through a real floor reset, never a missing NPC");retry.local[1]=1;expect(follow(retry,pos,103,hops,true),"green soldier is reachable again after actual town reload");}
 {auto retry=initial();retry.scenario[53]=retry.scenario[54]=retry.scenario[55]=1;retry.current_map_id=43;auto pos=Cell{2,6,12};expect(follow(retry,pos,12,hops),"saved cider without a stolen outfit reaches the alternative merchant");auto p=model(retry,pos);expect(p.targets.size()==1&&p.targets[0].instruction.starts_with(L"Talk to "),"soldier recovery gives the contact without a battle solution");retry.scenario[52]=1;retry.scenario[53]=0;retry.local[1]=1;expect(follow(retry,pos,8,hops),"recovered merchant costume reaches the return boy");retry.local[1]=1;expect(follow(retry,pos,1,hops),"recovered cider state reaches the old man without repeating cider battle");}
 {auto retry=initial();retry.scenario[54]=retry.scenario[55]=retry.scenario[56]=1;retry.current_map_id=38;auto pos=entrance(38,13);expect(follow(retry,pos,1,hops),"actual wrong-password return with no outfit physically reaches password retry");}
 {
  auto returned = initial();
  returned.scenario[52] = returned.scenario[54] = returned.scenario[55] = 1;
  returned.current_map_id = 43;
  Cell from{2,6,12};
  const auto first = model(returned,from);
  expect(first.targets.size() == 1 && first.targets.front().goal.map_id == 60 &&
         first.targets.front().goal.cell == entrance(60,3), "after cider, Storyline selects the boy's house first");
  expect(follow(returned,from,8,hops) && returned.current_map_id == 60,
         "the actual pub position reaches the boy without contacting the Magitek soldier");
  returned.local[1] = 1;
  const auto passage = model(returned,from);
  expect(passage.targets.size() == 1 && passage.targets.front().goal.map_id == 61 &&
         passage.targets.front().goal.cell == entrance(61,2), "after talking to the boy, the inside doorway is selected");
  expect(follow(returned,from,1,hops) && returned.current_map_id == 61,
         "the inside passage reaches the old man after the boy moves");
 }
 for (Cell from : {Cell{2,11,10},Cell{2,10,11}}) {
  auto returned = initial();
  returned.scenario[52] = returned.scenario[54] = returned.scenario[55] = 1;
  returned.current_map_id = 60;
  context(returned);
  const auto* room = baked::submap_by_map_id(60);
  RouteSnapshot request(observed_state(returned));
  request.map_id = 60; request.submap = room; request.layer = 2;
  request.position = world_of_cell(*room,from); request.locale = L"en"; request.vehicle = {true,1,1,{}};
  request.candidates = model(returned,from).targets;
  observed_obstacles(request);
  Planned route;
  std::thread worker([&]{ route = plan_snapshot(request); });
  worker.join();
  const auto spoken = from.x == 11 ? L"2 South, face West" : L"1 South, face West";
  std::printf("Boy from %d,%d: %s\n", from.x, from.y, text::to_utf8(route.path.full_description).c_str());
  expect(route.path.success && route.goal.entity_id == 8 && !route.path.walk_phases.empty() &&
         route.path.walk_phases.back().cells.back() == Cell{2,9,12} && route.path.full_description == spoken,
         "the boy's stairs use Down inputs and give the final West facing");
 }
 {auto saved=initial();for(int i=54;i<=63;++i)saved.scenario[size_t(i)]=1;saved.current_map_id=626;auto pos=entrance(626,2);expect(follow(saved,pos,3,hops),"saved final cave warning bypasses suppressed earlier noises");auto p=model(saved,pos);expect(p.finish_on_scenario==64,"only actual boss interaction arms final64");saved.scenario[63].reset();expect(model(saved,pos).unknown,"unknown cave warning cannot select a completed phase");}
 {auto unknown=initial();unknown.current_map_id=60;unknown.scenario[52]=1;unknown.local[1].reset();expect(model(unknown,entrance(60,1)).unknown,"unknown current boy pose never certifies an open passage");auto inactive=initial();inactive.current_map_id=1;inactive.scenario[50]=0;auto p=model(inactive,entrance(1,5));expect(!p.supported&&p.note==L"No puzzle guide for this map","ordinary world requests retain an explicit inactive response");}
 for (int door : {29,35}) {
  expect(weapon_shop_route(door,false),"the reported shop route stops at the actual obstruction before accessing the northern town pocket");
  expect(weapon_shop_route(door,true),"both Weapon and Armor Shop entrances are reachable from the unlocked north passage");
 }
 std::printf("South Figaro:%d assertions/%d native continuations/%d failures/owner%d\n",cases,hops,failures,fixture::wrong_owner.load());return failures||fixture::wrong_owner?1:0;
}
