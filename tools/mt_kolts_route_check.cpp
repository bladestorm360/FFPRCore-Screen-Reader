// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Mt. Kolts guide eligibility and exact native Vargas placement. Production
// Storyline routes to both story contacts are exercised by ff6_storyline_route_check.
#define main retained_kolts_floating_main
#include "floating_continent_route_check.cpp"
#undef main
namespace kolts_fixture {
using namespace floating_fixture;
int errors=0,cases=0;
void check(bool ok,const char* why){++cases;if(!ok){++errors;std::printf("FAIL %s\n",why);}}
Cell entry(int map,int point=1){for(const auto& o:baked::grids(*baked::submap_by_map_id(map)).objects)if(o.type==baked::ObjType::PointIn&&o.a==point)return{o.layer,o.tx,o.ty};std::abort();}
void context(map_state::Flags& f){const auto* row=fixture::records.get(baked::name_of(*baked::submap_by_map_id(f.current_map_id)));if(const auto* a=row?row->get(L"area_id"):nullptr)f.current_area_id=int(a->n);}
ffpr::ff6::story::Plan model(map_state::Flags f,Cell at,field::puzzle_policy::Policy policy={}){context(f);ffpr::ff6::story::Snapshot s;s.map=f.current_map_id;s.flags=f;s.player=at;s.locale=L"en";s.guidance=policy;return ffpr::ff6::story::plan(s);}
}
int main(){using namespace kolts_fixture;std::setvbuf(stdout,nullptr,_IONBF,0);
 const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff6/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records)||!json::parse(read("data/ff6/puzzles.json"),fixture::guide_recipes))return 2;
 fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;auto f=floating_fixture::flags();f.scenario.fill(0);f.current_map_id=334;context(f);Cell at=entry(334);
 for(int map=334;map<=343;++map){
  f.current_map_id=map;
  for(int seen:{0,1}){
   f.scenario[40]=seen;
   check(model(f,at,{true,false}).targets.empty(),"mountain story triggers stay outside Puzzle Guide before and after the sighting");
  }
 }
 f.current_map_id=343;f.scenario[40]=1;
 {const auto* sm=baked::submap_by_map_id(343);map_state::Resolver state(f,fixture::records);const baked::Object* boss=nullptr;for(const auto& o:baked::grids(*sm).objects)if(o.type==baked::ObjType::NPC&&o.entity_id()==2)boss=&o;
  check(boss&&state.effective(*sm,*boss).layer==1&&state.effective(*sm,*boss).tx==23&&state.effective(*sm,*boss).ty==32,"actual40 projects native Ground23,32 rather than off-map Upper home");
  auto early=f;early.scenario[40]=0;map_state::Resolver before(early,fixture::records);check(boss&&before.effective(*sm,*boss).layer==boss->layer&&before.effective(*sm,*boss).tx==boss->tx,"native initial off-map pose is preserved before the sighting");
  json::Value invalid;json::parse(R"({"entry":0,"code":[[10,0,2,1,23,32,3],[11,0],[6]]})",invalid);check(!map_state::project(invalid,f).known,"invalid fourth layer cannot grant a projected placement");}
 check(fixture::wrong_owner==0,"model and route work use owned state");std::printf("Mt. Kolts:%d assertions/%d failures\n",cases,errors);return errors||fixture::wrong_owner?1:0;
}
