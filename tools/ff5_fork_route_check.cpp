// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp field/storyline.cpp json.cpp text.cpp
#define FFPR_ROUTE_FIXTURE_ONLY
#include "route_worker_check.cpp"
#include "../src/games/ff5/mechanics_model.cpp"
#include "../src/core/field/storyline.h"
namespace fork_routes {
using namespace field;using namespace baked_nav;
int cases=0,errors=0,legs=0;
void check(bool v,const char* why){++cases;if(!v){++errors;if(errors<20)std::printf("FAIL %s\n",why);}}
map_state::Flags flags(int assigned=0,int choices=0,int phase=0){map_state::Flags f;f.scenario.fill(0);f.treasure.fill(0);f.global.fill(0);f.area.fill(0);f.local.fill(0);f.scenario[142]=1;f.scenario[143]=1;f.scenario[144]=phase;for(int i=0;i<assigned;++i){f.scenario[228+3*i]=1;f.scenario[229+3*i+((choices>>i)&1)]=1;}return f;}
ff5::library::Plan advice(int map,Cell at,map_state::Flags f,puzzle_policy::Policy policy={true,true}){ff5::mechanics::Snapshot s;s.map=map;s.flags=f;s.flags.current_map_id=map;s.player=at;s.locale=L"en";s.policy=policy;return ff5::mechanics::plan(s,fixture::guide_recipes);}
Planned route(int map,Cell at,map_state::Flags f,const std::vector<GuideTarget>& targets){f.current_map_id=map;const auto* sm=baked::submap_by_map_id(map);f.current_area_id=map==443?66:(map<=452||map==648||map==649)?67:68;RouteSnapshot s(map_state::Resolver(f,fixture::records));s.map_id=map;s.submap=sm;s.layer=at.layer;s.position=world_of_cell(*sm,at);s.vehicle={true,1,baked::transport(1)->type,{}};s.vehicle_shortcuts=false;s.locale=L"en";s.candidates=targets;
 for(const auto& source:baked::grids(*sm).objects){if(source.type==baked::ObjType::PointIn||source.type==baked::ObjType::GotoMap||source.type==baked::ObjType::Warp||!s.state.active(*sm,source,true))continue;const auto o=s.state.effective(*sm,source);NativeObstacle n;n.type=int(o.type);n.id=o.entity_id();n.raw_name=baked::object_identifier(source);n.cell={o.layer,o.tx,o.ty};n.npc=o.type==baked::ObjType::NPC||o.type==baked::ObjType::ShopNPC;n.chest=o.type==baked::ObjType::TreasureBox;n.trigger=baked_route::step_event(o);n.collider=o.type==baked::ObjType::CollisionEntity;n.collision=o.a;s.obstacles.push_back(n);}
 ++legs;return plan_snapshot(s);}
storyline::Stage stage(int map, const map_state::Flags& flags)
{
    storyline::Ff5Receipts receipts;
    std::copy_n(flags.scenario.begin(), receipts.size(), receipts.begin());
    std::fill_n(receipts.begin(), 142, 1);
    return storyline::ff5_stage(receipts, map);
}

std::vector<GuideTarget> story_contacts(int map, const map_state::Flags& flags)
{
    const auto current = stage(map, flags);
    if (!current.objective || !current.instruction.empty()) return {};
    check(!storyline::ff5_local_guide(current.objective->id, map), "Fork Tower Storyline does not call the puzzle guide");
    return storyline::contacts(*current.objective, map);
}

int verify()
{
    auto f = flags();
    f.scenario[143] = 0;
    const auto start = story_contacts(443, f);
    check(start.size() == 1 && start.front().goal.entity_id == 1, "Storyline targets the real party-split contact");
    auto r = route(443, {1,13,22}, f, start);
    check(r.path.success && !r.path.required_trap && !r.path.walk_phases.empty() &&
          !r.path.walk_phases.back().cells.empty() && r.path.walk_phases.back().cells.back() == Cell{1,13,18},
          "the setup route steps onto its actual event");

    const auto* base = baked::submap_by_map_id(443);
    const auto& base_objects = baked::grids(*base).objects;
    for (int assigned = 0; assigned < 4; ++assigned) {
        for (int mask = 0; mask < (1 << assigned); ++mask) {
            f = flags(assigned, mask);
            check(stage(443, f).instruction == L"Choose Left or Right in Events.", "Storyline leaves the side choice to the player");
            for (int side = 0; side < 2; ++side) {
                if (assigned == 3 && mask == (side ? 7 : 0)) continue;
                auto event = std::find_if(base_objects.begin(), base_objects.end(), [side](const auto& actor) {
                    return actor.type == baked::ObjType::Event && actor.entity_id() == 10 + side;
                });
                if (event == base_objects.end()) return 3;
                GuideTarget contact;
                contact.kind = TargetKind::Spot;
                contact.goal.map_id = 443;
                contact.goal.entity_id = event->entity_id();
                contact.goal.raw_name = baked::object_identifier(*event);
                contact.goal.cell = {event->layer, event->tx, event->ty};
                r = route(443, {1,13,13}, f, {contact});
                check(r.path.success && !r.path.walk_phases.empty() && !r.path.walk_phases.back().cells.empty() &&
                      r.path.walk_phases.back().cells.back() == contact.goal.cell,
                      "every legal choice reaches its real step event");
            }
        }
    }

    int tower_entries = 0;
    for (int mid = 443; mid <= 651; ++mid) {
        if (mid > 461 && mid < 648) continue;
        const auto* floor = baked::submap_by_map_id(mid);
        if (!floor) return 4;
        const bool right_tower = (mid >= 453 && mid <= 461) || mid >= 650;
        const int phase = right_tower || mid == 452 ? 1 : 0;
        f = flags(4, 12, phase);
        for (auto policy : {puzzle_policy::Policy{true,true}, {true,false}, {false,true}, {false,false}}) {
            check(!advice(mid, {1,13,13}, f, policy).supported && !ff5::mechanics::types(mid),
                  "Fork Tower has no puzzle producer even when puzzle settings are enabled");
        }
        if (mid == 443 || mid == 452) continue;
        const auto targets = story_contacts(mid, f);
        const int destination = right_tower ? 461 : 649;
        check(targets.size() == 1 && targets.front().goal.map_id == destination && targets.front().instruction.empty(),
              "manual and automatic Storyline select the same native contact without battle advice");
        for (const auto& door : baked::grids(*floor).objects) {
            if (door.type != baked::ObjType::PointIn || door.a < 1) continue;
            const Cell at{door.layer, door.tx, door.ty};
            r = route(mid, at, f, targets);
            ++tower_entries;
            check(r.path.success, "Storyline produces a physical route from the native tower entry");
            if (!r.path.success)
                std::printf("phase%d map%d point%d at%d,%d,%d %ls/%ls\n", phase, mid, door.a, at.layer, at.x, at.y,
                            r.path.error.c_str(), r.path.reason.c_str());
        }
    }

    f = flags(4, 12, 1);
    const auto final = story_contacts(452, f);
    r = route(452, {1,10,12}, f, final);
    check(final.size() == 1 && final.front().goal.map_id == 452 && final.front().kind == TargetKind::Interact &&
          final.front().goal.cell == Cell{1,10,11} && r.path.success,
          "the actual final-spell landing preserves its one-tile interaction");
    f.scenario[145] = 1;
    const auto after = stage(19, f);
    check(after.objective && after.objective->map == 292, "receipt145 on return to the world selects the Catapult");

    const auto warp = std::find_if(base_objects.begin(), base_objects.end(), [](const auto& actor) {
        return actor.type == baked::ObjType::Warp && actor.entity_id() == 1;
    });
    if (warp == base_objects.end()) return 5;
    f = flags();
    f.scenario[143] = 0;
    check(map_state::Resolver(f, fixture::records).consumed(*base, *warp), "initial split does not fabricate a world exit");
    f.scenario[143] = 1;
    check(!map_state::Resolver(f, fixture::records).consumed(*base, *warp), "regroup confirmation keeps the real world exit");
    f.scenario[142] = f.scenario[143] = 0;
    GuideTarget beyond;
    beyond.kind = TargetKind::Spot;
    beyond.goal.map_id = 443;
    beyond.goal.cell = {1,13,13};
    const auto locked = route(443, {1,13,22}, f, {beyond});
    check(!locked.path.success && locked.path.reason == L"Story gated", "the pre-tablet barrier blocks onward travel");
    for (const auto& actor : base_objects) {
        if (actor.type != baked::ObjType::Event || actor.entity_id() < 28 || actor.entity_id() > 32) continue;
        GuideTarget contact;
        contact.kind = TargetKind::Spot;
        contact.goal.map_id = 443;
        contact.goal.entity_id = actor.entity_id();
        contact.goal.raw_name = baked::object_identifier(actor);
        contact.goal.cell = {actor.layer, actor.tx, actor.ty};
        check(route(443, {1,13,22}, f, {contact}).path.success, "each barrier contact remains accessible");
    }
    f.scenario[142].reset();
    check(!route(443, {1,13,22}, f, {beyond}).path.success, "an unknown tablet receipt keeps onward travel gated");
    f.scenario[142] = 1;
    check(route(443, {1,13,22}, f, {beyond}).path.success, "the tablet unlocks the route");

    std::printf("Fork production: %d assertions, %d physical legs, %d tower entries, %d failures\n",
                cases, legs, tower_entries, errors);
    return errors ? 6 : fixture::wrong_owner ? 7 : 0;
}
}
int main(){using namespace fork_routes;std::setvbuf(stdout,nullptr,_IONBF,0);const auto read=[](const char* p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};const auto bytes=read("data/ff5/maps.bin");if(!baked::load(bytes.data(),bytes.size())||!json::parse(read("data/ff5/mapstate.json"),fixture::records)||!json::parse(read("data/ff5/puzzles.json"),fixture::guide_recipes))return 2;fixture::game_id=game::Id::FF5;g_loaded=g_prepared=true;int result=2;std::thread worker([&]{result=verify();});worker.join();return result;}
