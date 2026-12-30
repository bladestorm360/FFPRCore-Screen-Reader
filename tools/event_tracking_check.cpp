// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// All baked master-map roots and native state projections; real logged FFII route replay.
#define main existing_route_worker_main
#include "route_worker_check.cpp"
#undef main
#include <map>
#include <set>
#include <tuple>
#include <cstring>

int main() {
    using namespace field;using namespace field::baked_nav;
    int failures=0,total_events=0,total_roots=0,scripted_returns=0;
    auto expect=[&](bool ok,const char* reason){if(!ok){++failures;std::printf("FAIL %s\n",reason);}};
    std::vector<std::string> storage;storage.reserve(6);
    for(int number=1;number<=6;++number) {
        fixture::game_id=static_cast<game::Id>(number);
        std::ifstream file("data/ff"+std::to_string(number)+"/maps.bin",std::ios::binary);
        storage.emplace_back(std::istreambuf_iterator<char>(file),std::istreambuf_iterator<char>());
        auto& bytes=storage.back();expect(baked::load(bytes.data(),bytes.size()),"actual game bake loads");
        int baked_rows=0,unmapped=0,cancel_map=0;
        for(int i=0;i<baked::submap_count();++i) {
            const auto* sm=baked::submap_at(i);baked_rows+=static_cast<int>(baked::grids(*sm).objects.size());
            if(sm->first_map_id<=0)++unmapped;
            else if(!sm->world&&!cancel_map)cancel_map=sm->first_map_id;
        }
        g_loaded=true;g_prepared=true;
        std::ifstream state_file("data/ff"+std::to_string(number)+"/mapstate.json",std::ios::binary);
        std::string state_bytes((std::istreambuf_iterator<char>(state_file)),{});
        json::Value records;expect(json::parse(state_bytes,records),"actual initializer programs load");
        uint32_t offset=0,count=0;std::memcpy(&offset,bytes.data()+32,4);std::memcpy(&count,bytes.data()+36,4);
        using Identity=std::tuple<int,int,int,int,int,int,std::wstring>;
        std::set<Identity> checked_events;
        int roots=0,projections=0,rows=0,largest=0;double worst=0;
        auto identity=[](const RemoteObject& r){return Identity{r.map_id,static_cast<int>(r.type),r.cell.layer,r.cell.x,r.cell.y,r.entity_id,r.group};};
        std::thread worker([&] {
            for(int state=0;state<3;++state)for(uint32_t i=0;i<count;++i) {
                int map=0;std::memcpy(&map,bytes.data()+offset+i*8,4);
                const auto* source=baked::submap_by_map_id(map);if(!source||source->world)continue;
                if(!state)++roots;
                map_state::Flags flags;
                if(state<2){for(auto& v:flags.scenario)v=state;for(auto& v:flags.treasure)v=state;for(auto& v:flags.global)v=state;}
                map_state::Resolver resolver(flags,records);
                const auto started=std::chrono::steady_clock::now();
                const auto objects=connected_objects_snapshot(map,resolver);
                worst=std::max(worst,std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count());
                ++projections;largest=std::max(largest,static_cast<int>(objects.size()));
                std::set<Identity> actual;
                std::map<Identity,int> world_exits;
                for(const auto& object:objects)if(object.world_exit) {
                    // These are raw travel candidates. The scanner separately
                    // publishes same-floor actions as events or objects.
                    const auto* destination=baked::submap_by_map_id(
                        object.dest_map_id==-1 ? object.map_id : object.dest_map_id);
                    const auto* floor=baked::submap_by_map_id(object.map_id);
                    const bool branching=object.dest_map_id==0&&floor&&baked::branching_world_exit_at(
                        baked::grids(*floor),object.entity_id,object.raw_name,object.cell.x,object.cell.y);
                    const auto* native_branch=number==6&&floor
                        ?ff6_scripted_exits::branch(floor->first_map_id,object.entity_id,object.raw_name):nullptr;
                    const bool matching_branch=native_branch&&object.dest_map_id==
                        native_branch->destination(resolver.scenario_value(native_branch->receipt));
                    expect(object.event_type.empty()&&(native_branch?matching_branch:(destination||branching)),
                        "reviewed physical travel retains its destination or its proved native branch");
                    if(object.redundant_return) {
                        ++scripted_returns;
                        expect(destination==source,"only returns to the occupied floor carry the list suppression flag");
                    }
                    world_exits.emplace(identity(object),object.dest_map_id);
                }
                for(const auto& object:objects)if(!object.event_type.empty()) {
                    ++rows;actual.insert(identity(object));
                    expect(object.type!=baked::ObjType::ToLayer&&object.type!=baked::ObjType::TelepoPoint,
                        "layer markers and native non-entity Teleport-cache markers never become remote objectives");
                    const auto* floor=baked::submap_by_map_id(object.map_id);
                    expect(floor&&floor!=source,"every remote event retains its real different-floor map");
                    if(checked_events.insert(identity(object)).second) {
                        const auto category=object.event_type==L"Interactive Object"||object.event_type==L"Interactive"?Category::Objects:Category::Events;
                        filter_worker::FilterInput input;input.current_map=map;input.category=category;
                        input.selected_has=true;input.selected_map=object.map_id;input.selected_category=category;
                        input.selected_entity_id=object.entity_id;input.selected_x=object.cell.x;input.selected_y=object.cell.y;
                        input.continued_goal=true;input.continued_map=object.map_id;input.continued_entity_id=object.entity_id;
                        input.continued_x=object.cell.x;input.continued_y=object.cell.y;
                        filter_worker::FilterRow target;target.kind=Kind::Event;target.category=category;
                        target.remote_map=object.map_id;target.entity_id=object.entity_id;target.cell_x=object.cell.x;target.cell_y=object.cell.y;
                        auto wrong=target;wrong.entity_id=object.entity_id+100000;wrong.index=0;target.index=1;
                        input.rows={wrong,target};const auto filtered=filter_worker::build(input);
                        expect(filtered.restored==1&&filtered.continued==1,"every projected event survives selection and continuation without jumping to a collocated event");
                    }
                }
                // Audit every active row on the floors offered by Current Map.
                // Routes may cross additional travel scenes beyond that inventory.
                for(const auto& floor:connected_floors(source,map,resolver,{},true))for(const auto& original:baked::grids(*floor.submap).objects) {
                    const auto object=resolver.effective(*floor.submap,original);
                    if (number==5&&original.type==baked::ObjType::Entity) {
                        const auto* chest=ff5_istory_b5::chest(number,floor.map_id,original.entity_id(),baked::object_identifier(original));
                        if (chest) {
                            const bool opened=istory_b5_opened(*floor.submap,resolver,*chest).value_or(false);
                            const auto entry=std::find_if(objects.begin(),objects.end(),[&](const auto& row) {
                                return row.map_id==floor.map_id&&row.entity_id==original.entity_id();
                            });
                            const bool selected=(original.entity_id()==chest->opened_actor)==opened;
                            expect(selected ? entry!=objects.end()&&entry->type==baked::ObjType::TreasureBox&&
                                              entry->cell==chest->cell&&entry->content_id==chest->content : entry==objects.end(),
                                "Istory B5 projects the current chest actor once at its real placement");
                            continue;
                        }
                    }
                    if(object.type==baked::ObjType::AnimEntity&&!(object.d&12)){
                        expect(!actual.contains(Identity{floor.map_id,static_cast<int>(object.type),object.layer,object.tx,object.ty,object.entity_id(),baked::str(object.group)}),
                            "decorative animation without an action/script remains excluded on every connected floor");
                        continue;
                    }
                    const bool event=((object.type==baked::ObjType::Entity||object.type==baked::ObjType::AnimEntity)&&(object.d&12))||
                        ((object.type==baked::ObjType::Event||object.type==baked::ObjType::RandomEvent||object.type==baked::ObjType::SwitchEvent||object.type==baked::ObjType::TransportationEventAction)&&(object.a||object.b));
                    if(!event||!resolver.active(*floor.submap,original)||resolver.consumed(*floor.submap,original))continue;
                    const auto& grid=baked::grids(*floor.submap);
                    if(object.tx>=grid.width||object.ty>=grid.height||object.tx+object.tw<=0||object.ty+object.th<=0)continue;
                    const auto raw=baked::object_identifier(object);
                    const Identity key{floor.map_id,static_cast<int>(object.type),object.layer,
                                       object.tx,object.ty,object.entity_id(),baked::str(object.group)};
                    if(number==6) {
                        if(object.type==baked::ObjType::Entity) {
                            const auto chest_state=ff6_narshe::chest_state(number,floor.map_id,object.entity_id(),
                                raw,object.layer,object.tx,object.ty);
                            const bool train_chest=ff6_phantom_train::scripted_chest(number,floor.map_id,object.entity_id(),raw);
                            if(chest_state!=ff6_narshe::ChestState::Other||train_chest) {
                                const auto chest=std::find_if(objects.begin(),objects.end(),[&](const auto& row) {
                                    return row.map_id==floor.map_id&&row.entity_id==object.entity_id()&&
                                           row.cell==Cell{object.layer,object.tx,object.ty}&&row.type==baked::ObjType::TreasureBox;
                                });
                                expect(chest!=objects.end()&&chest->event_type.empty()&&
                                       chest->opened==(chest_state==ff6_narshe::ChestState::Open)&&
                                       chest->locked_chest==(chest_state==ff6_narshe::ChestState::Locked),
                                       "scripted chest actors appear with the current treasure state");
                                continue;
                            }
                        }
                        namespace gate=ffpr::ff6::sealed_gate;
                        const int type=static_cast<int>(object.type);
                        const bool approach=gate::gate_trigger(floor.map_id,object.entity_id(),type);
                        if(approach||gate::gate_barrier(floor.map_id,object.entity_id(),type)) {
                            const bool expected=approach?resolver.scenario_value(gate::gate_scene)!=1
                                                        :object.entity_id()==gate::blocked_gate;
                            expect(actual.contains(key)==expected,"Sealed Gate projects only the current approach or physical barrier");
                            continue;
                        }
                        const auto* branch=ff6_scripted_exits::branch(floor.submap->first_map_id,object.entity_id(),raw);
                        if(branch&&baked::world_exit_at(grid,object.entity_id(),raw,object.tx,object.ty,branch->before)) {
                            const auto exit=world_exits.find(key);
                            expect(exit!=world_exits.end()&&exit->second==branch->destination(resolver.scenario_value(branch->receipt)),
                                   "native branching travel retains the state-selected destination on other floors");
                            continue;
                        }
                    }
                    const auto* arc=baked::world_exit_at(grid,object.entity_id(),raw,object.tx,object.ty);
                    const bool branching=baked::branching_world_exit_at(grid,object.entity_id(),raw,object.tx,object.ty);
                    bool kuza_exit=false;
                    if (number==5&&object.type==baked::ObjType::Event) {
                        const auto* passage=ff5_kuza::passage(floor.map_id,object.entity_id());
                        const auto sealed_destination=ff5_kuza::sealed_room_destination([&](int flag) {
                            return resolver.scenario_value(flag);
                        });
                        kuza_exit=(passage&&object.a==passage->script)||
                                  (ff5_kuza::sealed_room_exit(floor.map_id,object.entity_id())&&
                                   object.a==ff5_kuza::sealed_room_script&&sealed_destination.value_or(0)>0);
                    }
                    if ((arc&&!(arc->d&baked::kAutomaticCurrent))||branching||kuza_exit) {
                        const bool present=world_exits.contains(key);
                        if(!present&&failures<10)std::printf("Missing scripted exit root%d state%d source%d type%d id%d L%d (%d,%d) dest%d action%d script%d\n",map,state,floor.map_id,int(object.type),object.entity_id(),object.layer,object.tx,object.ty,arc?arc->a:0,object.b,object.a);
                        expect(present,
                            "all active manual travel edges remain in the raw travel projection");
                        continue;
                    }
                    const bool present=actual.contains(key);
                    if(!present&&failures<10)std::printf("Missing event root%d state%d source%d type%d id%d L%d (%d,%d)\n",map,state,floor.map_id,int(object.type),object.entity_id(),object.layer,object.tx,object.ty);
                    expect(present,
                        "all active scripted/actionable connected-floor events reach the projection");
                }
            }
        });worker.join();
        map_state::Resolver cancelled(map_state::Flags{},records);int checks=0;
        const auto empty=connected_objects_snapshot(cancel_map,cancelled,[&]{++checks;return true;});
        expect(empty.empty()&&checks==1,"cancelled mapped-floor projection returns no partial list and stops at its first cancellation check");
        expect(!checked_events.empty(),"each game's actual bakes exercise other-floor event tracking");
        total_events+=static_cast<int>(checked_events.size());total_roots+=roots;
        std::printf("FF%d event audit: %d bake objects, %d unmapped submaps; %d master roots, %d state projections, %zu unique projected event identities, %d event rows; largest list %d; worst projection %.3f ms\n",number,baked_rows,unmapped,roots,projections,checked_events.size(),rows,largest,worst);
        if(number==6)std::thread([&]{
            for(const int root:{544,546}) {
                map_state::Resolver state(map_state::Flags{},records);const auto all=connected_objects_snapshot(root,state);
                const int source=root==544?546:544,id=root==544?12:13;
                const auto found=std::find_if(all.begin(),all.end(),[&](const auto& row){return row.map_id==source&&row.entity_id==id&&row.type==baked::ObjType::Entity;});
                expect(found!=all.end()&&found->world_exit&&found->dest_map_id==root&&found->event_type.empty(),"each reviewed Kefka roller/duct projects as the actual exit from its other floor");
                expect(std::none_of(all.begin(),all.end(),[&](const auto& row){return row.map_id==source&&row.entity_id==id&&!row.event_type.empty();}),"Kefka manual transfers do not duplicate ordinary event rows");
            }
        }).join();
        if(number!=2)continue;
        map_state::Flags flags;for(auto& v:flags.scenario)v=0;for(auto& v:flags.treasure)v=0;for(auto& v:flags.global)v=0;
        std::thread replay([&] {
            MapGoal goal;goal.map_id=184;goal.cell={1,35,18};goal.entity_id=32;
            Pending pending;
            const int maps[]{184,183,184};const Cell starts[]{{0,8,32},{0,8,29},{0,33,16}};
            const int next[]{183,184,0};
            for(int leg=0;leg<3;++leg) {
                const auto* sm=baked::submap_by_map_id(maps[leg]);
                RouteSnapshot snapshot(map_state::Resolver(flags,records));snapshot.submap=sm;snapshot.map_id=maps[leg];snapshot.layer=0;
                snapshot.position=world_of_cell(*sm,starts[leg]);snapshot.goal=goal;snapshot.kind=TargetKind::Infer;snapshot.locale=L"en";
                snapshot.name=L"Conversation (Deist Cavern B2)";snapshot.pending=pending;
                for(const auto& object:baked::grids(*sm).objects)if(object.type==baked::ObjType::TreasureBox||object.entity_id()==32) {
                    NativeObstacle observed;observed.cell={object.layer,object.tx,object.ty};observed.type=static_cast<int>(object.type);
                    observed.id=object.entity_id();observed.chest=object.type==baked::ObjType::TreasureBox;snapshot.obstacles.push_back(observed);
                }
                auto planned=plan_snapshot(snapshot);
                expect(planned.path.success&&planned.path.next_map_id==next[leg],"logged B2-B1-B2 route reaches the original event instead of planning a loop");
                if(leg<2){expect(planned.pending.valid&&planned.pending.goal.entity_id==32&&planned.pending.goal.map_id==184,"each leg retains the original event identity/floor");pending=planned.pending;goal=pending.goal;}
                else expect(!planned.pending.valid&&planned.path.step_count<=5,"return through the upper B2 entrance finishes beside the event");
                std::printf("Conversation replay leg %d: map%d (%d,%d), %d steps, next map%d, success%d\n",leg+1,maps[leg],starts[leg].x,starts[leg].y,planned.path.step_count,planned.path.next_map_id,planned.path.success);
            }
            map_state::Resolver active(flags,records);const auto objects=connected_objects_snapshot(183,active);
            expect(std::any_of(objects.begin(),objects.end(),[](const auto& row){return row.entity_id==32&&row.map_id==184&&row.event_type==L"Interactive Object";}),"Conversation remains browsable on B1 with B2 as its floor");
            flags.scenario[43]=1;map_state::Resolver retired(flags,records);
            const auto after=connected_objects_snapshot(183,retired);
            expect(std::none_of(after.begin(),after.end(),[](const auto& row){return row.entity_id==32&&row.map_id==184;}),"completed native story state retires the event from projection");
            RouteSnapshot gone(map_state::Resolver(flags,records));gone.submap=baked::submap_by_map_id(183);gone.map_id=183;gone.layer=0;
            gone.position=world_of_cell(*gone.submap,{0,8,29});gone.goal=goal;gone.kind=TargetKind::Infer;gone.locale=L"en";gone.pending=pending;
            const auto unavailable=plan_snapshot(gone);
            expect(!unavailable.path.success&&!unavailable.pending.valid&&unavailable.path.reason==L"Destination is no longer available","completed event stops tracking instead of routing to stale coordinates");
        });replay.join();
    }
    expect(fixture::wrong_owner==0,"projection, matching and route replay make zero native API reads on workers");
    expect(scripted_returns>0,"real redundant scripted returns remain in the raw travel inventory");
    std::printf("Raw travel retained %d scripted returns tagged for pathfinder suppression\n",scripted_returns);
    std::printf("Event tracking: %d master roots, %d projected event identities; %d failures\n",total_roots,total_events,failures);
    return failures?1:0;
}
