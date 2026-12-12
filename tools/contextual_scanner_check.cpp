// check-sources: field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp field/field_refs.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp json.cpp text.cpp
// Real reviewed records through the production native detector and remote
// publication builder. Native route stubs do not certify physical reachability.
#define main retained_contextual_scanner_main
#include "entity_scanner_check.cpp"
#undef main
#include "../src/core/field/target_kind.h"
int main(int argc,char** argv){
 using namespace field;
 const bool before=argc>1&&std::strcmp(argv[1],"--before")==0;
 const auto read=[](const std::string& p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
 json::Value reviews;if(!json::parse(read("tools/world_event_reviews.json"),reviews))return 2;
 int failures=0,checked=0,transfers=0,mechanisms=0;
 const auto expect=[&](bool okay,const char* why){if(!okay){++failures;std::printf("FAIL %s\n",why);}};
 fixture::real_event_labels=fixture::capture_cells=true;
 fixture::captured_object_type=2;fixture::captured_class="EventTriggerEntity";fixture::captured_go_name=L"Event";
 for(int n=1;n<=6;++n){
  const auto prefix="data/ff"+std::to_string(n)+"/";
  const auto archived="build_check/silent_context_20261029/before/ff"+std::to_string(n)+"_";
  const auto bytes=read((before?archived:prefix)+"maps.bin");if(!baked::load(bytes.data(),bytes.size()))return 2;
  if(!json::parse(read((before?archived:prefix)+"eventlabels.json"),fixture::event_metadata))return 2;
  fixture::selected_game=static_cast<game::Id>(n);
  for(const auto& row:reviews.arr){
   const auto* grammar=row.get(L"review_grammar");if(int(row.get(L"game")->n)!=n||!grammar||!grammar->s.starts_with(L"contextual_"))continue;
   const int prior_failures=failures;
   const auto* map=baked::submap_by_name(row.get(L"submap")->s);if(!map)return 2;
   const auto& grid=baked::grids(*map);const baked::Object* source=nullptr;
   for(const auto& object:grid.objects)if(object.type==baked::ObjType::Event&&object.entity_id()==int(row.get(L"entity_id")->n)&&
       baked::object_identifier(object)==row.get(L"raw")->s&&baked::str(object.group)==row.get(L"group")->s)source=&object;
   if(!source)return 2;
   fixture::map=map->first_map_id;fixture::talk.id=source->entity_id();fixture::talk.name=row.get(L"raw")->s;
   fixture::talk.script=int(row.get(L"script_id")->n);fixture::talk.action=int(row.get(L"action_id")->n);
   fixture::pose={float(source->tx),float(source->ty),0};
   const auto* expected_exit=baked::world_exit_at(grid,source->entity_id(),fixture::talk.name,source->tx,source->ty);
   // Pyramid quicksand is a trap, even though its earlier functional review
   // pinned an ordinary transfer. The physical bake guard proves its landing.
   const bool quicksand=n==5&&map->first_map_id==411&&source->entity_id()==19&&
       row.get(L"script_name")->s==L"sc_e_0290";
   const bool same_floor=expected_exit&&(expected_exit->a<0||expected_exit->a==map->first_map_id);
   const bool current=expected_exit&&(expected_exit->d&baked::kAutomaticCurrent);
   const bool world_branch=baked::branching_world_exit_at(grid,source->entity_id(),fixture::talk.name,source->tx,source->ty);
   const bool transfer=!same_floor&&!current&&((grammar->s==L"contextual_transfer"&&!quicksand)||
       (grammar->s==L"contextual_conditional"&&(expected_exit||world_branch)));
   fixture::captured_cell_layer=source->layer;
   auto native=convert(&fixture::object);
   if (const auto* marker=ff5_boko_lap::checkpoint(fixture::map,fixture::talk.id); marker&&!before) {
    expect(!native,"the off-route Boko checkpoint is hidden before native placement");
    fixture::captured_cell_layer=marker->at.layer;
    fixture::pose={float(marker->at.x),float(marker->at.y),0};
    native=convert(&fixture::object);
   }
   expect(native!=nullptr,"real reviewed event survives the actual native detector chain");
   if(native){
    expect(native->kind==(transfer?Kind::MapExit:Kind::Event),"native detector publishes the correct event/exit type");
    expect(native->category()==(transfer?Category::MapExits:Category::Events),"native event is in exactly its proper destination category");
    if(transfer&&world_branch)expect(native->branching_world_exit&&native->dest_map_id==0&&native->name==L"Exit to World Map",
                       "native branching contact speaks its physical exit without assuming a world branch");
    else if(transfer)expect(expected_exit&&native->dest_map_id==expected_exit->a,
                       "native exit retains its independently verified playable destination");
    else expect(native->name==row.get(L"label")->s,"native event speaks the source-reviewed functional label");
   }
   baked_nav::RemoteObject remote;remote.map_id=map->first_map_id;remote.type=source->type;
   remote.entity_id=source->entity_id();remote.raw_name=fixture::talk.name;remote.cell={source->layer,source->tx,source->ty};remote.event_type=L"Event";
   const auto* exit=baked::world_exit_at(grid,remote.entity_id,remote.raw_name,source->tx,source->ty);
   remote.world_exit=world_branch||(exit&&!(exit->d&baked::kAutomaticCurrent));remote.dest_map_id=exit&&remote.world_exit?exit->a:0;
   RemoteBuilder builder({remote});builder.step();auto published=build_remote(builder.input);
   expect(published.size()==1,"actual remote publication retains the reviewed destination");
   if(published.size()==1){
    expect(published[0]->category()==(transfer?Category::MapExits:Category::Events),"remote category agrees with the native detector");
    if(transfer&&world_branch)expect(published[0]->branching_world_exit&&published[0]->dest_map_id==0&&
                          published[0]->name==L"Exit to World Map","remote branching contact publishes one world-map exit");
    else if(transfer)expect(expected_exit&&published[0]->dest_map_id==expected_exit->a,"remote exit retains the same playable destination");
    else expect(published[0]->name==row.get(L"label")->s,"remote functional label agrees with native output");
   }
   if(n==5&&map->first_map_id==1&&fixture::talk.id==32){
    expect(expected_exit&&expected_exit->a==272&&expected_exit->b==1,
           "Library contact keeps the same native doorway");
    const std::wstring_view name=L"Exit to Library of the Ancients";
    expect(native&&native->name==name&&published.size()==1&&published[0]->name==name,
           "Library entrance speaks the actual exit name on both producers");
   }
   if(n==5&&map->first_map_id==70&&fixture::talk.id==167){
    expect(expected_exit&&expected_exit->tx==32&&expected_exit->ty==23&&
           expected_exit->a==72&&expected_exit->b==1,
           "Tycoon courtyard doorway keeps its contact tile and 1F entrance");
    const std::wstring_view name=L"Exit to Castle Tycoon 1F";
    expect(native&&native->name==name&&published.size()==1&&published[0]->name==name,
           "Tycoon doorway speaks the 1F exit name on both producers");
   }
   if(n==5&&map->first_map_id==284&&fixture::talk.id==4&&!before)
    expect(world_branch,"Jachol's B1 trigger has two guarded transfers to world maps");
   if(failures!=prior_failures)std::printf("FF%d map %d entity %d: native kind %d destination %d, baked exit %d\n",
       n,map->first_map_id,source->entity_id(),native?int(native->kind):-1,native?native->dest_map_id:0,expected_exit?expected_exit->a:0);
   ++checked;if(transfer)++transfers;else ++mechanisms;
  }
 }
 const auto ff5=read("data/ff5/maps.bin");if(!baked::load(ff5.data(),ff5.size()))return 2;
 if(!json::parse(read("data/ff5/eventlabels.json"),fixture::event_metadata))return 2;
 fixture::selected_game=game::Id::FF5;
 int hangar_pads=0;
 for(int map:{1,19}) {
  fixture::map=map;
  const auto& grid=baked::grids(*baked::submap_by_map_id(map));
  for(const auto& pad:grid.objects) {
   if(pad.type!=baked::ObjType::TransportationEventAction ||
      baked::object_identifier(pad)!=L"カタパルトに入る")continue;
   fixture::talk.id=pad.entity_id();fixture::talk.name=baked::object_identifier(pad);
   fixture::talk.action=2;fixture::talk.script=map==1?1035:1156;
   fixture::captured_object_type=int(pad.type);fixture::pose={float(pad.tx),float(pad.ty),0};
   const auto native=convert(&fixture::object);
   expect(native&&native->kind==Kind::Event&&native->category()==Category::Events&&
          native->name==L"Catapult Hangar","Catapult aircraft-only contacts speak the hangar under Events");
   baked_nav::RemoteObject remote;remote.map_id=map;remote.type=pad.type;
   remote.entity_id=pad.entity_id();remote.raw_name=fixture::talk.name;remote.event_type=L"Event";
   remote.cell={pad.layer,pad.tx,pad.ty};
   RemoteBuilder builder({remote});builder.step();const auto published=build_remote(builder.input);
   expect(published.size()==1&&published[0]->category()==Category::Events&&
          published[0]->name==L"Catapult Hangar","other-floor publication uses the same hangar label");
   ++hangar_pads;
  }
 }
 expect(hangar_pads==18,"all nine Catapult entrance contacts in each of the two worlds are covered");
 fixture::map=296;fixture::talk.id=44;fixture::talk.name=L"ワールドマップ";
 fixture::talk.script=1107;fixture::talk.action=2;fixture::pose={35,5,0};
 fixture::captured_object_type=5;fixture::manual_object=true;
 fixture::captured_class="FieldMapObjectDefault";fixture::captured_go_name=L"FieldMapObjectDefault";
 const auto airship=convert(&fixture::object);
 const auto manual_airship=[](const EntityPtr& row) {
  return row&&row->name==L"Airship"&&row->category()==Category::Vehicles&&
      row->kind==Kind::Event&&row->transportation_id==0&&
      navigation_target_kind(row->kind,row->category())==TargetKind::Interact;
 };
 expect(manual_airship(airship),"the live hangar launch control is Airship under Vehicles and routes to manual interaction");
 baked_nav::RemoteObject control;control.map_id=296;control.type=baked::ObjType::Entity;control.entity_id=44;
 control.event_type=L"Interactive Object";control.raw_name=fixture::talk.name;control.cell={1,35,5};
 RemoteBuilder control_builder({control});control_builder.step();const auto remote_airship=build_remote(control_builder.input);
 expect(remote_airship.size()==1&&manual_airship(remote_airship[0]),"the remote Airship row keeps its manual activation");
 fixture::manual_object=false;
 fixture::selected_game=game::Id::FF5;fixture::map=g_last_scanned_map_id=1;
 fixture::filter_mode=ui::prefs::kFilterCurrentMap;
 fixture::pose={32,0,0};g_view_origin=Vec3{0,0,0};
 g_views_ready=g_navigation_filtered=true;
 for(int id:{5,6,7}){
  fixture::vehicle_id=g_view_vehicle=id;g_category=Category::NPCs;
  const auto generation=g_filter_generation;const auto jobs=fixture::tasks.size();bool spoke=false;
  scanner::set_category(Category::MapExits);
  scanner::when_filter_ready([&]{spoke=true;});
  expect(spoke&&g_views_ready&&generation==g_filter_generation&&jobs==fixture::tasks.size(),
         "FFV flying inventory can change category after movement without capture or reachability work");
 }
 expect(checked>=368,"all current contextual reviews exercise both production producers");
 expect(fixture::wrong_owner==0,"all native observation stays on its owner");
 std::printf("Contextual scanner %s: %d records/%d transfers/%d mechanisms, %d failures, owner%d; physical routing separately verified\n",
  before?"before":"after",checked,transfers,mechanisms,failures,fixture::wrong_owner);
 return failures?1:0;
}
