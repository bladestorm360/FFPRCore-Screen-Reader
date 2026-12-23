// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
// Actual story model/route consumer and real Opera geometry. Native scenes are
// represented by their reviewed phase receipts and player endpoint facts only.
#define main retained_opera_route_main
#include "route_worker_check.cpp"
#undef main
#include "../src/games/ff6/story_model.h"
namespace field {std::wstring safe_event_label(const std::wstring& s,const std::wstring&,int,int,int){return s;}}
int main() {
    using namespace field;using namespace baked_nav;
    std::setvbuf(stdout,nullptr,_IONBF,0);
    const auto read=[](const char* path){std::ifstream f(path,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
    json::Value puzzles;const auto bytes=read("data/ff6/maps.bin");
    if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff6/mapstate.json"),fixture::records)||
       !json::parse(read("data/ff6/puzzles.json"),puzzles))return 2;
    fixture::records.obj[L"story_guides"]=*puzzles.get(L"story_guides");
    fixture::game_id=game::Id::FF6;g_loaded=g_prepared=true;
    int failures=0;
    const auto expect=[&](bool pass,const char* why){if(!pass){++failures;std::printf("FAIL %s\n",why);}};
    const auto object=[](int map,int id,const wchar_t* group=nullptr)->const baked::Object* {
        const auto* room=baked::submap_by_map_id(map);if(!room)return nullptr;
        for(const auto& o:baked::grids(*room).objects)if(o.entity_id()==id&&
            o.type!=baked::ObjType::Warp&&o.type!=baked::ObjType::PointIn&&
            (!group||baked::str(o.group)==group))return &o;
        return nullptr;
    };
    const auto cell=[](const baked::Object& o){return Cell{o.layer,o.tx,o.ty};};
    std::thread worker([&] {
        for(int episode=0;episode<8;++episode) {
            map_state::Flags flags;flags.scenario.fill(0);flags.treasure.fill(0);flags.global.fill(0);flags.area.fill(0);flags.local.fill(0);
            flags.scenario[156]=flags.scenario[157]=1;flags.global[5]=1;
            if(episode)for(int bit:{158,159,160})flags.scenario[static_cast<size_t>(bit)]=1;
            if(episode==2||episode==3||episode>=5)flags.scenario[161]=flags.scenario[162]=1;
            if(episode==3||episode>=6)flags.scenario[163]=1;
            if(episode>=4)flags.scenario[165]=flags.scenario[174]=1;
            if(episode==5)flags.scenario[164]=1; // prior lyric retry, then a timed failure
            if(episode==7){flags.area[6]=1;for(int local:{2,3,4,5})flags.area[static_cast<size_t>(local)]=1;}
            int map=episode==7?114:112,hops=0,actions=0,rats=0;
            map_state::Resolver initial(flags,fixture::records);
            // Area-local6 is cleared by the failure trip through the world.
            // A retained6=1 is a valid resume only after the director has
            // already moved the player inside at114/PointIn5.
            const auto* entrance=point_in(*baked::submap_by_map_id(map),episode==7?5:1,initial);
            expect(entrance!=nullptr,"Opera exterior native entrance exists");if(!entrance)continue;
            Cell at=cell(*entrance);std::optional<MapGoal> pending;
            std::optional<Cell> stagehand;
            bool score_offered=false;
            std::set<std::tuple<int,int,int,int,uint32_t,bool>> visited;
            for(int leg=0;leg<128&&flags.scenario[177]!=1;++leg) {
                uint32_t progress=0;for(int bit=156;bit<=177;++bit)progress|=static_cast<uint32_t>(flags.scenario[static_cast<size_t>(bit)].value_or(0))<<(bit-156);
                if(!visited.insert({map,at.layer,at.x,at.y,progress,score_offered}).second){std::printf("Opera cycle case%d map%d at%d,%d\n",episode,map,at.x,at.y);break;}
                if(flags.current_map_id!=map){flags.local.fill(0);stagehand.reset();}
                flags.current_map_id=map;flags.current_area_id=39;
                ffpr::ff6::story::Snapshot state;state.map=map;state.player=at;state.flags=flags;state.locale=L"en";
                state.offer_opera_score=episode==0&&!score_offered;
                const auto guide=ffpr::ff6::story::plan(state);
                expect(guide.finish_on_scenario==177,"every playable Opera phase retains its actual completion receipt");
                if(guide.targets.empty()){std::printf("Opera no target case%d map%d note%s\n",episode,map,text::to_utf8(guide.note).c_str());break;}
                RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));snapshot.submap=baked::submap_by_map_id(map);
                snapshot.map_id=map;snapshot.layer=at.layer;snapshot.position=world_of_cell(*snapshot.submap,at);snapshot.locale=L"en";snapshot.vehicle={true,1,1,{}};
                snapshot.candidates=guide.targets;
                if(pending) {
                    const auto same=std::find_if(snapshot.candidates.begin(),snapshot.candidates.end(),[&](const auto& target){return target.goal.map_id==pending->map_id&&target.goal.entity_id==pending->entity_id&&target.goal.raw_name==pending->raw_name;});
                    if(same!=snapshot.candidates.end())std::rotate(snapshot.candidates.begin(),same,std::next(same));
                }
                map_state::Resolver observed(flags,fixture::records);
                for(const auto& original:baked::grids(*snapshot.submap).objects) {
                    if(original.type==baked::ObjType::Warp||original.type==baked::ObjType::PointIn||original.type==baked::ObjType::TransitionHelper||!observed.active(*snapshot.submap,original,true))continue;
                    const auto o=observed.effective(*snapshot.submap,original);
                    if(map==117&&o.type==baked::ObjType::NPC&&o.entity_id()>=9&&o.entity_id()<=13&&flags.scenario[static_cast<size_t>(182-o.entity_id())]==1)continue;
                    NativeObstacle raw;raw.id=o.entity_id();raw.type=static_cast<int>(o.type);raw.raw_name=baked::object_identifier(o);raw.cell=cell(o);
                    if(map==115&&raw.id==9&&o.type==baked::ObjType::NPC&&stagehand)raw.cell=*stagehand;
                    raw.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;raw.chest=o.type==baked::ObjType::TreasureBox;
                    raw.trigger=baked_route::step_event(o)&&!observed.consumed(*snapshot.submap,original);
                    raw.collider=o.type==baked::ObjType::CollisionEntity;raw.collision=o.a;raw.enabled=true;raw.solidity_known=true;raw.solid=(o.d&1)!=0;
                    raw.transportation_ids=observed.transportation_mask(*snapshot.submap,original);raw.transportation_restricted=raw.transportation_ids!=~uint64_t(0);
                    raw.applies=(raw.transportation_ids&baked_route::transportation_bit(1))!=0;snapshot.obstacles.push_back(std::move(raw));
                }
                const auto out=plan_snapshot(snapshot);
                std::printf("Opera case%d map%d at%d,%d L%d target%d:%d success%d next%d npc%d reason%s\n",episode,map,at.x,at.y,at.layer,out.goal.map_id,out.goal.entity_id,out.path.success,out.path.next_map_id,out.path.npc_approach,text::to_utf8(out.path.reason+L" / "+out.path.error).c_str());
                if(!out.path.success)break;
                if(out.path.guidance_index>=0)pending=snapshot.candidates[static_cast<size_t>(out.path.guidance_index)].goal;
                if(out.path.next_map_id>0) {
                    const auto transfer=out.pending.incoming_trap?out.pending.incoming_trap:out.pending.incoming_transition;
                    expect(transfer.has_value(),"every Opera transfer retains its actual arrival");if(!transfer)break;
                    map=transfer->destination;at=transfer->arrival;++hops;continue;
                }
                if(!out.path.walk_phases.empty()&&!out.path.walk_phases.back().cells.empty())at=out.path.walk_phases.back().cells.back();
                int actor=out.goal.entity_id;
                if(actor<0){++actions;continue;} // reached the authored room-entry waypoint; recapture its actual locals
                if(out.path.npc_approach) {
                    const auto& phase=out.path.walk_phases.back();int matches=0;
                    const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};
                    for(const auto& raw:snapshot.obstacles)if(raw.npc&&raw.cell.layer==at.layer) {
                        const bool aimed=phase.arrival_direction>=0&&phase.arrival_direction<4?
                            raw.cell.x==at.x+dx[phase.arrival_direction]&&raw.cell.y==at.y+dy[phase.arrival_direction]:raw.cell==at;
                        if(aimed){actor=raw.id;++matches;}
                    }
                    expect(matches==1,"a native NPC interaction prefix identifies one actual contact from its facing");if(matches!=1)break;
                }
                ++actions;
                if(map==112&&actor==21) {
                    flags.scenario[158]=1;map=114;const auto* manager=object(114,10,L"ev_e_0330");expect(manager!=nullptr,"Impresario anchor exists");if(!manager)break;
                    at=cell(*manager);++at.x;hops+=4; // sc_e_0315_4: Locke18,46/Ground
                } else if(map==112&&(actor==20||actor==19||actor==18)) {
                    if(actor==20)flags.scenario[161]=1;
                    if(actor==20)flags.area[7]=1;else flags.area[6]=1;
                    for(int local:{2,3,4,5})flags.area[static_cast<size_t>(local)]=1;
                    map=114;map_state::Resolver current(flags,fixture::records);const auto* entry=point_in(*baked::submap_by_map_id(map),5,current);
                    expect(entry!=nullptr,"retry scene ends at actual PointIn5");if(!entry)break;at=cell(*entry);hops+=2;
                } else if(map==113&&(actor==6||actor==12)) {
                    flags.scenario[static_cast<size_t>(actor==6?159:164)]=1;
                    const auto* celes=object(113,actor);expect(celes!=nullptr,"Celes's native rehearsal position exists");if(!celes)break;at=cell(*celes);
                } else if(map==113&&actor==1) {
                    expect(episode==0&&!score_offered&&out.path.walk_phases.back().arrival_interaction.has_value(),
                           "Autowalk can stop at a real reading stance before the stage");
                    // A new Autowalk request can continue without reading or changing any native flag.
                    score_offered=true;
                    pending.reset();
                } else if(map==113&&actor==7) {
                    expect(episode!=0||score_offered,"the first Autowalk reaches the score before the stage");
                    // Actual lyric/action producer is checked separately. The
                    // successful scene returns98,10/Ground and sets165, not160.
                    flags.scenario[165]=1;const auto* stage=object(113,7);if(!stage)break;at=cell(*stage);++at.x;at.layer=1;hops+=2;
                } else if(map==113&&actor==13)flags.scenario[166]=1;
                else if(map==112&&actor==17)flags.scenario[175]=1;
                else if(map==114&&(actor==10||actor==9)) {
                    const bool reprise=flags.scenario[175]==1;
                    flags.scenario[167]=1;if(reprise)flags.scenario[176]=1;
                    flags.area[2]=flags.area[3]=flags.area[4]=flags.area[5]=0;
                    const auto* manager=object(114,actor);if(!manager)break;at=cell(*manager);--at.y;hops+=reprise?2:4;
                } else if(map==115&&actor==6)flags.scenario[168]=1;
                else if(map==115&&actor==9) {
                    // Native sc_e_0331 pauses dialogue's timer, moves the man
                    // east to X119 and sets map-local2. The player stays put.
                    const auto* man=object(115,9);if(!man)break;stagehand=cell(*man);++stagehand->x;flags.local[2]=1;
                }
                else if(map==117&&actor>=9&&actor<=13){flags.scenario[static_cast<size_t>(182-actor)]=1;++rats;}
                else if(map==117&&actor==5) {
                    // The winning native continuation visits118,114,123,120;
                    // sc_e_0344_5 alone sets the final completion flag177.
                    flags.scenario[177]=1;map=120;hops+=4;
                } else {expect(false,"every selected Opera action has its reviewed native effect");break;}
            }
            expect(flags.scenario[177]==1,"the complete Opera phase/route consumer reaches its actual final story receipt");
            std::printf("Opera episode%d actions%d hops%d rats%d final%d\n",episode,actions,hops,rats,flags.scenario[177].value_or(-1));
        }
        map_state::Flags flags;
        flags.scenario.fill(0);flags.global.fill(0);flags.local.fill(0);flags.area.fill(0);
        flags.scenario[178]=1;flags.global[5]=1;
        const auto route=[&](int map,Cell from,const MapGoal& goal,TargetKind kind){
            flags.current_map_id=map;
            flags.current_area_id=map>=268?5:map==1?1:3;
            RouteSnapshot snapshot(map_state::Resolver(flags,fixture::records));
            snapshot.submap=baked::submap_by_map_id(map);
            snapshot.map_id=map;snapshot.layer=from.layer;
            snapshot.position=world_of_cell(*snapshot.submap,from);
            snapshot.locale=L"en";snapshot.vehicle={true,1,1,{}};
            snapshot.goal=goal;snapshot.kind=kind;
            return plan_snapshot(snapshot);
        };
        const auto action=[&](int map,int entity,const wchar_t* group,Cell from){
            const auto* target=object(map,entity,group);
            expect(target!=nullptr,"airship interaction has a native contact in the bake");
            if (!target) return;
            MapGoal goal;goal.map_id=map;goal.entity_id=entity;
            goal.raw_name=baked::object_identifier(*target);goal.cell=cell(*target);
            goal.object_type=static_cast<int>(target->type);
            const auto result=route(map,from,goal,TargetKind::Interact);
            std::printf("Ship interaction map%d/%d from %d,%d L%d to %d,%d L%d: success%d next%d: %s\n",
                map,entity,from.x,from.y,from.layer,goal.cell.x,goal.cell.y,goal.cell.layer,result.path.success,
                result.path.next_map_id,text::to_utf8(result.path.reason+L" / "+result.path.error).c_str());
            expect(result.path.success&&!result.path.next_map_id&&!result.path.walk_phases.empty()&&
                result.path.walk_phases.back().arrival_interaction.has_value(),"airship action reaches a Confirm stance");
        };
        action(1,216,L"ev_e_0347",{1,138,203});
        flags.current_map_id=119;flags.current_area_id=3;
        const auto* helm=object(119,9,L"ev_e_0421");
        expect(helm && !map_state::Resolver(flags,fixture::records).active(*baked::submap_by_map_id(119),*helm),
               "the Blackjack has no active helm before the factory escape");
        flags.scenario[194]=1;
        expect(helm && map_state::Resolver(flags,fixture::records).active(*baked::submap_by_map_id(119),*helm),
               "the Blackjack initializer exposes the helm after the factory escape");
        action(119,9,L"ev_e_0421",{2,14,6});
        flags.scenario[286]=1;
        flags.current_map_id=268;flags.current_area_id=5;
        map_state::Resolver falcon_state(flags,fixture::records);
        for(const int id:{1,2}){
            const auto* arrival=point_in(*baked::submap_by_map_id(268),id,falcon_state);
            expect(arrival!=nullptr,"Falcon deck has the native stair and boarding arrivals");
            if(arrival)action(268,4,L"entity_default",cell(*arrival));
        }

        const auto check_formation = [&](int deck, Cell from, int floor, int event, int character) {
            auto formation = flags;
            auto& corps = formation.airship_active_characters;
            auto& roster = formation.airship_owned_characters;
            const auto bit = 1u << character;
            corps = ((1u << 1) | (1u << 2) | (1u << 5) | (1u << 6)) & ~bit;
            roster = (1u << 15) - 2;
            formation.current_map_id = deck;
            formation.current_area_id = deck == 119 ? 3 : 5;
            const auto group = L"ev_e_0" + std::to_wstring(event);
            const auto find_contact = [&](const auto& rows) {
                return std::find_if(rows.begin(), rows.end(), [&](const auto& row) {
                    return row.map_id == floor && row.group == group;
                });
            };
            const auto collect = [&] {
                map_state::Resolver state(formation, fixture::records);
                return connected_objects_snapshot(deck, state);
            };
            const auto rows = collect();
            const auto npc = find_contact(rows);
            expect(npc != rows.end() && npc->type == baked::ObjType::NPC && npc->scripted &&
                npc->event_type.empty(), "available formation contact is a scripted NPC in Current Map");
            if (npc == rows.end()) return;

            MapGoal goal;
            goal.map_id = floor;
            goal.cell = npc->cell;
            goal.entity_id = npc->entity_id;
            goal.raw_name = npc->raw_name;
            goal.object_type = static_cast<int>(npc->type);
            Pending pending;
            int map = deck;
            for (int leg = 0; leg < 6; ++leg) {
                formation.current_map_id = map;
                RouteSnapshot snapshot(map_state::Resolver(formation, fixture::records));
                snapshot.submap = baked::submap_by_map_id(map);
                snapshot.map_id = map;
                snapshot.locale = L"en";
                snapshot.layer = from.layer;
                snapshot.position = world_of_cell(*snapshot.submap, from);
                snapshot.kind = TargetKind::Interact;
                snapshot.goal = goal;
                snapshot.pending = pending;
                if (map == floor) {
                    for (const auto& actor : baked::grids(*snapshot.submap).objects) {
                        if ((actor.type != baked::ObjType::NPC && actor.type != baked::ObjType::ShopNPC) ||
                            !snapshot.state.active(*snapshot.submap, actor)) continue;
                        NativeObstacle observed;
                        observed.npc = true;
                        observed.id = actor.entity_id();
                        observed.raw_name = baked::object_identifier(actor);
                        observed.cell = cell(actor);
                        snapshot.obstacles.push_back(std::move(observed));
                    }
                    auto missing = snapshot;
                    std::erase_if(missing.obstacles, [&](const auto& actor) { return actor.raw_name == goal.raw_name; });
                    expect(!plan_snapshot(missing).path.success, "the loaded room requires the selected live NPC");
                }
                const auto result = plan_snapshot(snapshot);
                if (map == floor) {
                    const auto& phases = result.path.walk_phases;
                    expect(result.path.success && result.goal.cell == goal.cell && !result.path.next_map_id &&
                        !phases.empty() && phases.back().arrival_interaction.has_value(),
                        "formation route ends at the correct live NPC in talk range");
                    break;
                }
                pending = result.pending;
                const auto& transfer = pending.incoming_transition;
                expect(result.path.success && pending.valid && transfer && result.path.next_map_id > 0 &&
                    pending.goal.raw_name == goal.raw_name, "ship doors preserve the selected NPC through the next native arrival");
                if (!transfer || result.path.next_map_id <= 0) break;
                map = result.path.next_map_id;
                from = transfer->arrival;
            }
            expect(map == floor, "complete route reaches the formation contact's room");
            formation.current_map_id = deck;
            *corps |= bit;
            auto absent = collect();
            expect(find_contact(absent) == absent.end(), "active party member is absent from the reserve NPC list");
            *corps &= ~bit;
            if (deck == 268 || character == 12) {
                *roster &= ~bit;
                absent = collect();
                expect(find_contact(absent) == absent.end(), "the native ownership gate withholds an unavailable character");
            }
        };
        flags.scenario[203] = flags.scenario[215] = 1;
        check_formation(119, {2,14,6}, 121, 414, 12); // logged deck origin
        check_formation(119, {2,14,6}, 121, 420, 1);
        flags.scenario[258] = flags.scenario[284] = 1;
        check_formation(119, {2,14,6}, 121, 561, 7);
        if (const auto* arrival = point_in(*baked::submap_by_map_id(268), 1, falcon_state)) {
            check_formation(268, cell(*arrival), 269, 712, 14);
            check_formation(268, cell(*arrival), 270, 721, 10);
        }
        if (const auto* arrival = point_in(*baked::submap_by_map_id(268), 2, falcon_state))
            check_formation(268, cell(*arrival), 271, 722, 3);

        // From the room's approach in the latest log the scripted door
        // should carry progression into the engine room exactly once.
        const auto* engine=baked::submap_by_map_id(122);
        const auto* door=object(121,9,L"entity_default");
        flags.current_map_id=121;flags.current_area_id=3;
        map_state::Resolver engine_state(flags,fixture::records);
        const auto* engine_entry=point_in(*engine,1,engine_state);
        expect(door&&engine_entry,"engine room has the native door and landing");
        if(door&&engine_entry){
            MapGoal goal;goal.map_id=121;goal.cell=cell(*door);goal.entity_id=9;
            goal.raw_name=baked::object_identifier(*door);goal.object_type=int(door->type);
            const auto result=route(121,{2,8,12},goal,TargetKind::Transition);
            const auto& transfer=result.pending.incoming_transition;
            std::printf("Engine door at %d,%d L%d: success%d next%d source%d dest%d: %s\n",
                goal.cell.x,goal.cell.y,goal.cell.layer,result.path.success,result.path.next_map_id,
                transfer?transfer->entity_id:-1,transfer?transfer->destination:-1,
                text::to_utf8(result.path.reason+L" / "+result.path.error).c_str());
            const auto& phases=result.path.walk_phases;
            expect(result.path.success && !phases.empty() && !phases.back().cells.empty() &&
                   phases.back().cells.back()==goal.cell && (!transfer || (transfer->destination==122 &&
                   transfer->entity_id==9 && transfer->arrival==cell(*engine_entry))),
                   "the selected engine-room exit reaches its native threshold");
        }
    });worker.join();
    expect(!fixture::wrong_owner,"Opera phase and route consumers invoke no native API on workers");
    std::printf("Opera route check: %d failures\n",failures);return failures?1:0;
}
