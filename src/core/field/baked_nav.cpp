// The game-side glue of the baked-map router: see baked_nav.h.
//
// Cells: the game's MapRouteSearcher cell space, cx = floor(w/2 + x/16), cy = floor(h/2 - y/16)
// (FF1 FindPathTo; w, h = the sub-map's size in tiles), the player's layer = its game object's
// Unity layer - 9 (Bottom 0, Ground 1, Upper 2). A world map has no collision grid: the baked
// sub-map's size is used (the live IMapAccessor reports no collision size there).
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <climits>
#include <atomic>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <queue>
#include <tuple>
#include <utility>
#include "baked_nav.h"
#include "ff6_factory.h"
#include "../../games/ff6/floating_continent_chests.h"
#include "ff5_istory_b5.h"
#include "storyline.h"
#include "current_directions.h"
#include "airship_transitions.h"
#include "nautilus_surface.h"
#include "world_landmarks.h"
#include "party_entities.h"
#include "floating_border.h"
#include "baked_map.h"
#include "field_internal.h"
#include "ff5_flight.h"
#include "ff5_boko_lap.h"
#include "ff6_scripted_exits.h"
#include "ff6_phantom_train.h"
#include "ff6_narshe_chest.h"
#include "../../games/ff6/sealed_gate_chests.h"
#include "ff5_merged_world_contacts.h"
#include "ff5_submarine_pair.h"
#include "ronka_routes.h"
#include "forest_routes.h"
#include "pyramid_routes.h"
#include "exdeath_floor.h"
#include "map_names.h"
#include "ff6_narshe_arrivals.h"
#include "map_state.h"
#include "kuza_navigation.h"
#include "entity_filter.h"
#include "save_points.h"
#include "entity_translator.h"
#include "../game.h"
#include "../hooks.h"
#include "../log.h"
#include "../frame.h"
#include "../background.h"
#include "../worker_job.h"
#include "capture_budget.h"
#include "npc_route.h"
#include "remote_exit_policy.h"
#include "beacon_route_index.h"
#include "precision_passages.h"
#include "boarding_approach.h"
#include "../system/system.h"
#include "../modtext.h"
#include "../say.h"
#include "../text.h"
#include "../fieldnav/move_state.h"
#include "../fieldnav/vehicle_landing.h"
#include "../ui/preferences.h"

namespace field::baked_nav {
namespace {

using baked_route::Cell;
using unity::Vec3;

constexpr int kDrakenvalePassageFlag = 256 + 101;
constexpr int kDrakenvaleSwitchCave = 338;
constexpr int kDrakenvaleLowerCave = 339;
constexpr Cell kDrakenvaleSwitch{1, 11, 6};

bool scene_transfer(const baked::Object& object)
{
    constexpr int kSceneTransfer = 1 << 26; // reviewed scene owns its eventual transfer
    return object.type == baked::ObjType::Warp && (object.d & kSceneTransfer);
}

struct ActiveRoute {
    bool valid = false;
    int map_id = 0;               // the map the route was planned on (the player's)
    Cell target;                  // the target cell the route was planned to (x, y)
    int goal_map_id = 0;          // the target's map: map_id, or another floor (route_to_goal)
    int next_map_id = 0;          // the route goes on there after its last leg (0 = ends at the target)
    int transportation_id = 0;
    std::vector<Phase> phases;
    bool requires_trap = false;
    bool ends_at_exit_scene = false; // local World Map exit is fulfilled by a native story transfer
    int blocking_party = -1; // partial approaches are replanned, never kept as completed goals
    bool npc_approach = false;
    bool key_approach = false; // replan after native unlock; never reuse this terminal prefix
    bool hovercraft_handoff = false;
    int target_vehicle=0;
    bool vehicle_shortcuts=false; // captured filter policy; invalidates a kept route on change
    bool allow_world_transit=false; // authored fetch/return policy is part of kept-route identity
    bool ground_spot=false; // A flight ending above the same tile is a different route.
    Cell observed_target; // native sprite tile; vehicle geometry uses its model tile
};

struct TrapVisit {
    int map_id = 0, entity_id = 0, destination = 0, x = 0, y = 0;
    Cell entry, arrival;
    bool observed = false;
    bool random_transfer = false;
};

struct Pending {
    bool valid = false;
    MapGoal goal;
    TargetKind kind = TargetKind::Infer;
    std::wstring name;
    std::vector<TrapVisit> completed_traps;
    std::optional<TrapVisit> incoming_trap;
    std::vector<TrapVisit> completed_transitions;
    std::optional<TrapVisit> incoming_transition;
    uint64_t state_signature = 0;
    uint64_t progression_signature = 0;
    int state_map = 0;
    bool unfinished_readout = false;
};
thread_local Pending* g_pending = nullptr;
Pending* g_preview_pending = nullptr; // native-owner receipt for the latest guide/follower request
std::shared_ptr<const ActiveRoute> g_published_route; // native-owner handle to immutable worker data

struct RouteSnapshot;
thread_local RouteSnapshot* g_route_snapshot = nullptr;
const baked::Submap* snapshot_submap();
int planning_map_id();
int snapshot_layer();
Vec3 snapshot_position();
VehicleState planning_vehicle();
std::vector<int> planning_auto_groups();
std::vector<VehicleOnMap> planning_vehicles();
int journey_vehicle_family(int);
std::vector<VehicleOnMap> journey_vehicles();
int phase_steps(const std::vector<Phase>&);
std::wstring planning_vehicle_name(int id, int type, const std::wstring& message);
map_state::Resolver planning_state();
bool planning_object_active(const baked::Submap&,const baked::Object&);
void cancel_route_work();
void current_relays(const baked::Submap&, baked_route::Request&);
void prepare_floating_connections(); // immutable graph facts, existing Data owner
bool try_world_journey(const MapGoal&,TargetKind,const std::wstring&,PathInfo&);
bool try_blackjack_journey(const MapGoal&,TargetKind,const std::wstring&,PathInfo&,bool from_cabin=false);
std::shared_ptr<const baked::TransitionGrid> current_transitions(const baked::Submap&);
void cancel_follow_work();
void cancel_quick_work();
bool planning_cancelled();
void prepare_mountain_phases(const baked::Submap&,std::vector<Phase>&);
struct ShipGoal { uint64_t ids=0; const baked::Object* source=nullptr; bool transition=false; };
std::optional<ShipGoal> ship_goal_at(const baked::Submap&,const Cell&);
bool quick_query(unity::Vec3 from, unity::Vec3 to, void* map, void* player, TargetKind kind, bool with_vehicles, PathInfo& out);
bool live_interaction(const baked::Submap& sm, const Cell& target, TargetKind kind, baked::Object& out);


constexpr float kTile = 16.0f;
constexpr int kLongRouteSpeechThreshold = 31; // speech brevity only; searches have no distance cap
constexpr size_t kMaxSpokenLegs = 6;
constexpr int kTransportContent = 5;   // auto-ridden vehicles (canoe, snowcraft)
constexpr int kTransportShip = 2;
ref::Class kCollider{"Last.Entity.Field", "FieldColliderEntity"};
ref::Field fColliderEnable{kCollider, "enable"};
ref::Field fColliderId{kCollider, "collisionId"};
ref::Class kTrigger{"Last.Entity.Field", "EventTriggerEntity"};
ref::Field fTriggerPower{kTrigger, "<TriggerPower>k__BackingField"};
// FieldCharaEntity.CanEnter reads this collider and permits passage when it is
// absent or a trigger. Capture the same facts on the native owner, never workers.
ref::Class kCharaCollision{"Last.Entity.Field", "FieldCharaEntity"};
ref::Field fCharaBox{kCharaCollision, "boxCollider2D"};
ref::Class kBoxCollision{"UnityEngine", "Collider2D"};
ref::Method mBoxTrigger{kBoxCollision, "get_isTrigger", 0};
ref::Class kNpcMovement{"Last.Map","PropertyNpc"};
ref::Field fNpcMoveType{kNpcMovement,"<MoveType>k__BackingField"};
ref::Field fNpcMoveStep{kNpcMovement,"<MoveStep>k__BackingField"};
// Only these versions publish RoutePuppet102. That marker survives a completed
// one-shot program, so inspect its current owned controller before saying Wait.
ref::Class kRoutineController{"Last.Map","FieldController",game::kFF3|game::kFF5|game::kFF6};
ref::Field fRoutineManager{kRoutineController,"nonPlayerControllerManager"};
ref::Class kRoutineManager{"Last.Map","FieldNonPlayerControllerManager",game::kFF3|game::kFF5|game::kFF6};
ref::Field fRoutineControllers{kRoutineManager,"nonPlayerControllerList"};
ref::Class kRoutineBase{"Last.Map","FieldNonPlayerController",game::kFF3|game::kFF5|game::kFF6};
ref::Field fRoutineActor{kRoutineBase,"nonPlayerEntity"};
ref::Class kRoutine{"Last.Map","FieldNonPlayerRouteMoveInstructionController",game::kFF3|game::kFF5|game::kFF6};
ref::Field fRoutineCurrent{kRoutine,"currentInstruction"};
ref::Field fRoutineList{kRoutine,"instructionList"};
ref::Field fRoutineIndex{kRoutine,"instructionIndex"};
ref::Field fRoutineLoop{kRoutine,"loop"};
ref::Class kRoutineMove{"Last.Map","MoveToInstruction",game::kFF3|game::kFF5|game::kFF6};
ref::Class kRoutineLerp{"Last.Map","MoveLerpInstruction",game::kFF3|game::kFF5|game::kFF6};
void invalidate_active();
constexpr int kTransportSubmarine = 6;

std::atomic<bool> g_prepared{false};
bool g_load_started = false; // boot/main-thread request only; all decoding belongs to worker
bool g_loaded = false;
std::string* g_blob = nullptr;   // the embedded resource bytes: the reader keeps the pointer
std::unordered_map<int, bool>* g_size_warned = nullptr;

bool ensure_loaded()
{
    return g_prepared.load(std::memory_order_acquire) && g_loaded;
}

const baked::Submap* current_submap(void* map_handle)
{
    if (g_route_snapshot) return snapshot_submap();
    if (!ensure_loaded()) return nullptr;
    const int map_id = planning_map_id();
    if (map_id <= 0) return nullptr;
    const baked::Submap* sm = baked::submap_by_map_id(map_id);
    if (!sm) return nullptr;
    // The live map's collision size must agree (a stale map handle, or the wrong sub-map).
    if (map_handle && !sm->world) {
        const int w = call_virtual_int(r::mGetCollisionLayerWidth, map_handle);
        const int h = call_virtual_int(r::mGetCollisionLayerHeight, map_handle);
        if (w > 0 && h > 0 && (w != sm->width || h != sm->height)) {
            if (!g_size_warned) g_size_warned = new std::unordered_map<int, bool>();
            if (!(*g_size_warned)[map_id]) {
                (*g_size_warned)[map_id] = true;
            LOGF("[BakedMap] map %d: live size %dx%d, baked %ls %dx%d: navigation data mismatch", map_id, w, h,
                     baked::name_of(*sm).c_str(), sm->width, sm->height);
            }
            return nullptr;
        }
    }
    return sm;
}

Cell cell_of(const baked::Submap& sm, Vec3 world, int layer)
{
    // Live world entities can occupy another visual copy of the looping map.
    // Normalize at the shared conversion boundary so goals, parked vehicles,
    // origins, blockers and beacon tracking all identify the same physical tile.
    // Maps retain bounds on each non-looping axis; invalid observations never wrap into a
    // plausible destination or reach an undefined floating-to-integer cast.
    const double x=std::floor(sm.width*0.5f+world.x/kTile);
    const double y=std::floor(sm.height*0.5f-world.y/kTile);
    if(!std::isfinite(x)||!std::isfinite(y)||x<INT_MIN||x>INT_MAX||y<INT_MIN||y>INT_MAX)
        return Cell{layer,-1,-1};
    Cell c{layer,static_cast<int>(x),static_cast<int>(y)};
    if(baked::wrap_width(sm)>0)c.x=(c.x%sm.width+sm.width)%sm.width;
    if(baked::wrap_height(sm)>0)c.y=(c.y%sm.height+sm.height)%sm.height;
    return c;
}

Vec3 world_of_cell(const baked::Submap& sm, const Cell& c)
{
    return Vec3{(c.x - sm.width * 0.5f) * kTile + kTile * 0.5f, (sm.height * 0.5f - c.y) * kTile - kTile * 0.5f, 0};
}

int player_layer(void* player, const baked::Submap& map)
{
    if (g_route_snapshot) return snapshot_layer();
    const int layer = game_object_layer(player) - 9;
    // Both 7F entrances and its only walkable grid are on Upper.
    if (map.first_map_id == exdeath_floor::map && game::is(game::Id::FF5)) return 2;
    return layer < 0 || layer > 2 ? 1 : layer;
}

const wchar_t* direction_key(int dir)
{
    switch (dir) {
    case 0: return L"North";
    case 1: return L"East";
    case 2: return L"South";
    case 3: return L"West";
    case 4: return L"Northeast";
    case 5: return L"Southeast";
    case 6: return L"Southwest";
    default: return L"Northwest";
    }
}

void world_mode(baked_route::Request& req);

baked_route::GoalKind goal_kind(TargetKind kind)
{
    switch (kind) {
    case TargetKind::Interact: return baked_route::GoalKind::Interact;
    case TargetKind::Transition: return baked_route::GoalKind::Transition;
    case TargetKind::Spot: case TargetKind::GroundSpot: return baked_route::GoalKind::Spot;
    default: return baked_route::GoalKind::Infer;
    }
}

bool ff5_catapult_pad(const baked::Object& object)
{
    return game::is(game::Id::FF5) && object.type == baked::ObjType::TransportationEventAction &&
           (object.a == 1035 || object.a == 1156);
}

const baked::Object* vehicle_pad_at(const baked::Submap& sm,const Cell& target) {
    if(!sm.world)return nullptr;
    const auto& grid=baked::grids(sm);
    const auto found=grid.vehicle_pads.find(target.y*grid.width+target.x);
    if(found==grid.vehicle_pads.end())return nullptr;
    for(size_t index:found->second) {
        const auto& object=grid.objects[index];
        if(planning_object_active(sm,object))return &object;
    }
    return nullptr;
}
void vehicle_pad_terminal(Phase& phase,const baked::Object* pad) {
    // A mounted step event activates on contact. Only native action pads
    // pause at the end of a leg for a separate vehicle command.
    if(!pad||pad->type!=baked::ObjType::TransportationEventAction)return;
    phase.manual_after=true; // native vehicle action/landing owns activation
    const bool xezat_fleet = game::is(game::Id::FF5) && planning_map_id() == 12 &&
        pad->a == 390 && pad->entity_id() == 71;
    // Both Falcon sites call the native landing script from their approach pads.
    const bool falcon_landing = game::is(game::Id::FF6) && planning_map_id() == 2 &&
        (pad->a == 820 || pad->a == 994);
    if ((game::is(game::Id::FF2) && pad->a == 134) || ff5_catapult_pad(*pad) || xezat_fleet || falcon_landing)
        phase.action_after = T(L"land");
}
/// The goals for `target` under the player's movement rules now (baked_router.h goals_for).
const baked::Object* observed_village_exit(const baked::Submap&, const Cell&, int entity_id = -1);

baked_route::Goals goals_for(const baked::Submap& sm, const Cell& target, TargetKind kind, const baked_route::Request* copied = nullptr)
{
    baked_route::Request movement;
    if (copied) { movement.live_relays=copied->live_relays; movement.relays=copied->relays; movement.transitions=copied->transitions; }
    else current_relays(sm,movement);
    movement.submap = &sm;
    movement.passages = game::flags().has_hidden_passages;
    world_mode(movement);
    if(kind==TargetKind::AirshipTransition) { baked_route::Goals goals;goals.cells.push_back(target);return goals; }
    if(kind == TargetKind::Transition && observed_village_exit(sm,target)) {
        movement.vehicle_group = movement.vehicle_type = movement.landing_group = 0;
        movement.transportation_id = 0;
        baked_route::Goals goals;
        if(baked_route::transition_enterable(movement,baked::grids(sm),target.x,target.y))
            goals.cells.push_back(target);
        return goals;
    }
    if(kind==TargetKind::Infer)if(const auto* pad=vehicle_pad_at(sm,target)) {
        // A transportation action is reached aboard its allowed vehicle. Its
        // tile can be closed to walking/ordinary landing (Palamecia mountains).
        // Define the actual mounted footprint; full planning still proves
        // ownership, boarding, terrain and every intervening edge.
        baked_route::Goals goals;
        for(const auto& row:baked::transports())if(row.type!=1&&row.type!=kTransportContent&&baked::vehicle_pad_accepts(*pad,row.id)) {
            auto ride=movement;ride.vehicle_group=row.group;ride.vehicle_type=row.type;ride.landing_group=row.landing_group;
            if(baked_route::open(ride,baked::grids(sm),target)) {goals.cells.push_back(target);break;}
        }
        return goals;
    }
    // A reviewed sea scene has a Ship footprint, just as a town has a walking
    // footprint. Goal discovery does not assert ownership/reachability: the
    // normal mounted/boarding planner must still prove every legal route leg.
    const auto ship_goal=(kind==TargetKind::Infer||kind==TargetKind::Transition)?ship_goal_at(sm,target):std::nullopt;
    const bool ship_entry=ship_goal.has_value()||(sm.world&&std::any_of(baked::grids(sm).objects.begin(),baked::grids(sm).objects.end(),
        [&](const baked::Object& object){return baked::ship_entry(object)&&object.contains(target.x,target.y);}));
    const bool submarine_entry=sm.world&&std::any_of(baked::grids(sm).objects.begin(),baked::grids(sm).objects.end(),
        [&](const baked::Object& object){return baked::submarine_entry(object)&&object.contains(target.x,target.y);});
    if(ship_goal&&!ship_goal->ids)return {};
    if(ship_entry)for(const auto& row:baked::transports())if(row.type==kTransportShip&&
        (!ship_goal||(ship_goal->ids&baked_route::transportation_bit(row.id)))) {
        movement.vehicle_group=row.group;movement.vehicle_type=row.type;movement.landing_group=row.landing_group;break;
    }
    if(submarine_entry)for(const auto& row:baked::transports())if(row.type==kTransportSubmarine) {
        movement.vehicle_group=row.group;movement.vehicle_type=row.type;movement.landing_group=row.landing_group;break;
    }
    // Land destinations are reached after legally leaving the current vehicle.
    // Determine their actual walking footprint rather than a ship's fallback tile.
    if (!ship_entry && !submarine_entry && sm.world && movement.vehicle_group > 0 && !baked_route::native_ground_entry(movement.vehicle_type) &&
        (kind == TargetKind::Transition || !baked::group_crosses(movement.vehicle_group,baked_route::terrain_at(movement,baked::grids(sm),target.x,target.y)))) {
        movement.vehicle_group = 0;
    }
    if (sm.world && kind == TargetKind::GroundSpot)
        movement.vehicle_group = movement.vehicle_type = movement.landing_group = 0;
    baked::Object actor{};
    const auto* interaction = live_interaction(sm, target, kind, actor) ? &actor : nullptr;
    auto goals = baked_route::goals_for(movement, target, goal_kind(kind), interaction);
    if(sm.world && movement.vehicle_group>0 && goals.face) {
        // Ordinary examined objects/NPCs need their ground interaction approach,
        // not an arbitrary adjacent airspace cell. Vehicle-action pads returned
        // above retain their separate mounted contract. All-six world talk
        // placements have no vehicle restriction or explicitly require foot/1.
        movement.vehicle_group=movement.vehicle_type=movement.landing_group=0;
        goals=baked_route::goals_for(movement,target,goal_kind(kind),interaction);
    }
    // Entity filtering asks for Infer, which recognizes GotoMap only inside
    // goals_for. A mount may cross the town's terrain while native transitions
    // still require leaving it. Retry that empty footprint as walking, just as
    // an explicit Transition request does, then use the legal landing flood.
    if (goals.cells.empty() && sm.world && movement.vehicle_group > 0 && kind == TargetKind::Infer) {
        movement.vehicle_group = 0;
        movement.vehicle_type = movement.landing_group = 0;
        goals = baked_route::goals_for(movement, target, goal_kind(kind), interaction);
    }
    if(goals.cells.empty()&&sm.world&&kind==TargetKind::Spot) {
        // A parked ship's water is closed to walking. The owned vehicle snapshot
        // proves this exact goal; the normal boarding planner still must find
        // a real legal shore and native boarding edge. Never relax arbitrary spots.
        for(const auto& vehicle:planning_vehicles()) {
            const auto* row=baked::transport(vehicle.transportation_id);
            const Cell parked=cell_of(sm,vehicle.pos,1);
            if(row&&row->type!=kTransportContent&&row->type!=1&&parked.x==target.x&&parked.y==target.y&&
               baked_route::transport_layer_open(movement,baked::grids(sm),row->group,parked.x,parked.y)&&
               baked::group_crosses(row->group,baked_route::terrain_at(movement,baked::grids(sm),parked.x,parked.y))) {
                goals.cells.push_back(parked);break;
            }
        }
    }
    return goals;
}

/// Direction to the interaction from the route's arrival cell.
std::wstring facing_text(const std::vector<Cell>& cells, const baked_route::Goals& goals)
{
    const int dir = cells.empty() ? -1 : baked_route::facing_direction(cells.back(), goals);
    if (dir < 0) return L"";
    return TF(L"face {0}", {T(direction_key(dir))});
}

void annotate_facing(Phase& phase, const baked_route::Goals& goals)
{
    phase.arrival_direction = phase.cells.empty() ? -1 : baked_route::facing_direction(phase.cells.back(), goals);
    phase.arrival_facing = facing_text(phase.cells, goals);
    phase.announce_arrival_facing = goals.arrival_facing >= 0;
}

bool interaction_object_type(int type)
{
    using baked::ObjType;
    switch (static_cast<ObjType>(type)) {
    case ObjType::Entity: case ObjType::AnimEntity: case ObjType::NPC:
    case ObjType::ShopNPC: case ObjType::TreasureBox:
        return true;
    default:
        return false;
    }
}

const baked::Object* manual_warp_actor(const baked::Grids& grid, const baked::Object& warp)
{
    if (warp.type != baked::ObjType::Warp || (warp.d & 255) == 1) return nullptr;
    // A Warp is a graph edge. Confirm the physical actor with the same
    // source identity, never the synthetic edge.
    const auto matches = [&](const baked::Object& native) {
        const bool at_source = native.tx == warp.tx && native.ty == warp.ty;
        const bool crane = (warp.d & baked::kFactoryCrane) && native.type == baked::ObjType::NPC;
        return interaction_object_type(int(native.type)) && native.entity_id() == warp.entity_id() &&
            native.name == warp.name && native.group == warp.group && native.layer == warp.layer &&
            (at_source || crane);
    };
    const auto actor = std::find_if(grid.objects.begin(), grid.objects.end(), matches);
    return actor != grid.objects.end() && std::none_of(std::next(actor), grid.objects.end(), matches) ? &*actor : nullptr;
}

/// Live obstacles for an explicit route, by what they are (user, 2026-10-11: say why a route
/// is blocked): a chest is a wall; a collision entity or a collision object that is active now
/// can be a story gate (FF1's bridge before it is built, a locked door). A proved
/// step-on opener gives its door an approach edge. A stationary NPC is a wall; a wandering NPC is a
/// passing obstacle. Cells the route may end on are never obstacles. World maps: gates only.
struct Blockers {
    std::vector<Cell> chests, gates, fixed_npcs, moving_npcs, triggers, traps;
    struct Party {Cell cell;int slot;};
    std::vector<Party> parties;
    std::vector<npc_route::Actor> actors;
    std::vector<baked_route::Request::Directional> directional;
    std::vector<baked_route::Request::WalkOpenDoor> walk_open_doors;
    std::shared_ptr<const baked_route::TransportRules> transport_rules;
    void apply_transport(baked_route::Request& request,bool gates=true) const {
        request.transport_rules=transport_rules;request.transport_gates=gates;
        if(!walk_open_doors.empty())request.walk_open_doors=walk_open_doors;
    }
    bool has_gates() const {
        if(!gates.empty()||!directional.empty())return true;
        if(!transport_rules)return false;
        if(!transport_rules->directional.empty())return true;
        for(const auto& plane:transport_rules->cells[baked_route::TransportRules::Gate])if(!plane.empty())return true;
        return false;
    }
    std::vector<Cell> hard(bool with_gates = true,bool with_parties = true,bool with_npcs = true) const
    {
        std::vector<Cell> out = chests;
        if (with_gates) out.insert(out.end(), gates.begin(), gates.end());
        if(with_npcs) {
            out.insert(out.end(), fixed_npcs.begin(), fixed_npcs.end());
            out.insert(out.end(), moving_npcs.begin(), moving_npcs.end());
        }
        if(with_parties)for(const auto& party:parties)out.push_back(party.cell);
        return out;
    }
};
struct NativeObstacle {
    Cell cell;
    int type = 0, id = 0, collision = -1; // enabled object0 and unknown are solid; terrain0 is separate
    bool collider = false, applies = true, enabled = true, trigger = false;
    uint64_t transportation_ids=~uint64_t(0); // null list allows all; empty allows none
    bool transportation_restricted=false,transportation_complete=true;
    bool chest = false, npc = false;
    bool navigation_available = true; // actual native NPC admission, not solidity
    bool solidity_known = false, solid = true; // native collider observation, conservative when unavailable
    bool movement_known = false, wanders = false; // authored routine, never instantaneous motion
    bool party = false;
    int party_slot = -1;
    std::wstring raw_name;
    const baked::Object* fixed_border=nullptr; // immutable bake only, never an engine object
};
// Exact keys for one owned current-world observation. No hash collision, game
// pointer, cross-request reuse or goal/history assumption enters this cache.
struct WorldOriginKey {
    const void* owner=nullptr;
    const baked::Submap* submap=nullptr;
    const NativeObstacle* observations=nullptr;size_t count=0;
    Vec3 position;VehicleState vehicle;
    bool gates=true,npcs=true,shortcuts=false;
    struct Model {int id=0,type=0;Vec3 position;};
    std::vector<Model> models;
    std::vector<int> automatic;
    bool operator==(const WorldOriginKey& other) const {
        const auto same=[](const Vec3& a,const Vec3& b){return a.x==b.x&&a.y==b.y&&a.z==b.z;};
        if(owner!=other.owner||submap!=other.submap||observations!=other.observations||count!=other.count||
           !same(position,other.position)||vehicle.valid!=other.vehicle.valid||vehicle.id!=other.vehicle.id||vehicle.type!=other.vehicle.type||
           gates!=other.gates||npcs!=other.npcs||shortcuts!=other.shortcuts||automatic!=other.automatic||models.size()!=other.models.size())return false;
        for(size_t i=0;i<models.size();++i)if(models[i].id!=other.models[i].id||models[i].type!=other.models[i].type||
            !same(models[i].position,other.models[i].position))return false;
        return true;
    }
};
struct WorldOriginEntry {WorldOriginKey key;std::shared_ptr<const baked_route::Reach> reach;};
struct RouteSnapshot {
    std::optional<bool> hovercraft_carried;
    double requested_at = 0, captured_at = 0;
    double native_ms = 0;
    unsigned capture_slices = 0;
    unsigned fixed_border_reads = 0;
    unsigned routine_work = 0; // total extra owner-side reads across this capture
    unsigned routine_actors = 0; // invalid/empty registries must also consume a budget
    int map_id = 0, layer = 1;
    const baked::Submap* submap = nullptr; // immutable prepared bake, process lifetime
    Vec3 position;
    VehicleState vehicle;
    std::vector<int> auto_groups;
    std::vector<VehicleOnMap> vehicles; // every .game is null before handoff
    std::vector<SavedWorldVehicle> saved_vehicles; // ready native save values, not engine objects
    std::unordered_map<int, std::wstring> vehicle_names;
    std::vector<NativeObstacle> obstacles;
    // One owned world1 capture serves several searches/vehicle legs. Its
    // blocker classification is independent of the destination and riding mode;
    // exact selectors are evaluated by each leg. Never reuse across captures,
    // changed vectors or a projected future-world origin.
    std::shared_ptr<const Blockers> floating_blockers;
    const NativeObstacle* floating_blockers_data=nullptr;
    size_t floating_blockers_size=0;
    std::vector<WorldOriginEntry> world_origins; // at most4 policies/poses, worker only
    std::shared_ptr<const baked::TransitionGrid> live_transitions; // per worker scope, rebuilt from captured triggers
    std::shared_ptr<const baked_route::TransportRules> transport_rules;
    bool transport_rules_prepared=false;
    std::optional<baked_route::Request> flight_to_landing;
    map_state::Resolver state;
    std::shared_ptr<const map_state::Flags> anticipated_release;
    std::wstring locale;
    MapGoal goal;
    Cell observed_goal;
    std::vector<GuideTarget> candidates;
    std::optional<DefenseContext> defense;
    TargetKind kind = TargetKind::Infer;
    std::wstring name;
    ActiveRoute active;
    std::shared_ptr<const ActiveRoute> previous_active;
    Pending pending;
    bool keep_destination = true;
    bool auto_readout = false;
    bool vehicle_shortcuts = false;
    bool projected_origin = false; // worker-only future arrival; no live actor inventory exists there
    bool protect_forest_chests = false; // private to a chest or its prerequisite route
    bool forest_first_passage_closed = false;
    std::shared_ptr<std::atomic<uint64_t>> epoch;
    uint64_t generation = 0;
    std::function<bool()> cancelled;
    explicit RouteSnapshot(map_state::Resolver copied) : state(std::move(copied)) {}
};
WorldOriginKey world_origin_key(const RouteSnapshot& snapshot,bool gates,bool npcs) {
    WorldOriginKey key;key.owner=&snapshot;key.submap=snapshot.submap;key.observations=snapshot.obstacles.data();key.count=snapshot.obstacles.size();
    key.position=snapshot.position;key.vehicle=snapshot.vehicle;key.gates=gates;key.npcs=npcs;key.shortcuts=snapshot.vehicle_shortcuts;
    key.automatic=snapshot.auto_groups;
    for(const auto& model:snapshot.vehicles)key.models.push_back({model.transportation_id,model.type,model.pos});
    return key;
}
// A moving unit's identity survives displacement; its baked home does not.
// This runs only on owned snapshots. Keep the native capture authoritative on
// the loaded floor, and retain immutable bake metadata for masks/identity.
const NativeObstacle* selected_live_npc(const RouteSnapshot& snapshot) {
    // A parked vehicle can be a native NPC. Its Spot target is not a talk
    // interaction and must not inherit an all-layer (-1) collision footprint.
    if(snapshot.kind==TargetKind::Spot||snapshot.kind==TargetKind::Transition)return nullptr;
    if (snapshot.goal.map_id != snapshot.map_id || snapshot.goal.entity_id < 0) return nullptr;
    const NativeObstacle* found = nullptr;
    for (const auto& actor : snapshot.obstacles) {
        if (!actor.npc || actor.party || actor.id != snapshot.goal.entity_id ||
            (!snapshot.goal.raw_name.empty() && actor.raw_name != snapshot.goal.raw_name)) continue;
        if (found) return nullptr; // ambiguous identities must not redirect a route
        found = &actor;
    }
    return found;
}
struct ObservedObject {const NativeObstacle* actor;const baked::Object* source;};
std::optional<ObservedObject> selected_live_object(RouteSnapshot& snapshot) {
    // Scripted manual objects can move too (the dream-train feeding chest is
    // staged outside the map). Consume the same owned capture as NPC routing;
    // never infer a future pose or dereference an entity on the worker.
    if(snapshot.kind!=TargetKind::Interact||snapshot.goal.map_id!=snapshot.map_id||
       snapshot.goal.entity_id<0||snapshot.goal.raw_name.empty()||!snapshot.submap)return {};
    const auto& grid=baked::grids(*snapshot.submap);const baked::Object* source=nullptr;
    for(const auto& object:grid.objects) {
        if((object.type!=baked::ObjType::Entity&&object.type!=baked::ObjType::AnimEntity&&object.type!=baked::ObjType::TreasureBox)||
           object.entity_id()!=snapshot.goal.entity_id||baked::object_identifier(object)!=snapshot.goal.raw_name)continue;
        if(source)return {};source=&object;
    }
    // Wide objects require their rectangle anchor, not an assumed center tile.
    // Their existing projected-geometry path remains authoritative.
    if(!source||source->tw!=1||source->th!=1||snapshot.state.consumed(*snapshot.submap,*source))return {};
    const NativeObstacle* found=nullptr;
    for(const auto& actor:snapshot.obstacles) {
        if(actor.npc||actor.party||actor.type!=static_cast<int>(source->type)||actor.id!=source->entity_id()||
           actor.raw_name!=snapshot.goal.raw_name||actor.cell.layer<0||actor.cell.layer>2||
           !baked::in_bounds(grid,actor.cell.x,actor.cell.y))continue;
        if(found)return {};found=&actor;
    }
    return found?std::optional<ObservedObject>{{found,source}}:std::nullopt;
}
bool live_interaction(const baked::Submap& sm, const Cell& target, TargetKind kind, baked::Object& out) {
    if (!g_route_snapshot || kind != TargetKind::Interact) return false;
    const auto* actor = g_route_snapshot->submap == &sm ? selected_live_npc(*g_route_snapshot) : nullptr;
    if(!actor&&g_route_snapshot->submap==&sm)if(const auto object=selected_live_object(*g_route_snapshot)) {
        if(object->actor->cell.x==target.x&&object->actor->cell.y==target.y) {
            out=*object->source;out.tx=static_cast<int16_t>(target.x);out.ty=static_cast<int16_t>(target.y);
            out.layer=static_cast<uint8_t>(object->actor->cell.layer);return true;
        }
    }
    if (!actor) {
        // Coordinate-only inference can select an overlapping actor on another
        // layer (Goddess has Ground and Upper interactions at the same XY).
        // A selected manual object's exact identity/layer owns its approach.
        // Keep the existing live-pose NPC path below; this uses owned metadata.
        const auto& goal=g_route_snapshot->goal;
        if(goal.entity_id<0||baked::submap_by_map_id(goal.map_id)!=&sm)return false;
        auto& state=g_route_snapshot->state;
        for(const auto& object:baked::grids(sm).objects) {
            if(object.type!=baked::ObjType::Entity&&object.type!=baked::ObjType::AnimEntity&&
               object.type!=baked::ObjType::TreasureBox)continue;
            if(object.entity_id()!=goal.entity_id||object.layer!=goal.cell.layer||
               (!goal.raw_name.empty()&&baked::object_identifier(object)!=goal.raw_name)||
               !state.active(sm,object)||state.consumed(sm,object))continue;
            auto selected=state.effective(sm,object);
            if(!selected.contains(target.x,target.y))continue;
            out=selected;return true;
        }
        return false;
    }
    if (actor->cell.x != target.x || actor->cell.y != target.y) return false;
    out.type = baked::ObjType::NPC; out.b = 15; out.tw = out.th = 1;
    for (const auto& object : baked::grids(sm).objects)
        if ((object.type == baked::ObjType::NPC || object.type == baked::ObjType::ShopNPC) &&
            object.entity_id() == actor->id && baked::object_identifier(object) == actor->raw_name) {
            out = object;
            // A route/polyline link is not a counter; a real counter approach
            // remains valid only while a stationary NPC is still at its home.
            if ((object.d & 16) || object.tx != actor->cell.x || object.ty != actor->cell.y) out.a = 0;
            break;
        }
    out.layer = static_cast<uint8_t>(actor->cell.layer < 0 ? target.layer : actor->cell.layer);
    out.tx = static_cast<int16_t>(actor->cell.x); out.ty = static_cast<int16_t>(actor->cell.y);
    return true;
}
const baked::Submap* snapshot_submap() { return g_route_snapshot->submap; }
bool planning_object_active(const baked::Submap& sm,const baked::Object& object) {
    // Quick owner-thread queries address a live observed entity. Avoid reading
    // the native flag store there; worker snapshots own their projected state.
    if(!g_route_snapshot)return true;
    if(air_transitions::saronia_entry(static_cast<int>(game::current()),g_route_snapshot->map_id,object)) {
        // The native world initializer activates this exact scene solely while
        // scenario73 is clear. A later additive-group observation is not a
        // complete group inventory and must not erase that known prerequisite.
        // Read the already copied bit here; no worker/native read or gate write.
        if(const auto complete=g_route_snapshot->state.scenario_value(73))return *complete==0;
    }
    if(air_transitions::rift_entry(static_cast<int>(game::current()),sm.first_map_id,object)) {
        // The native water update is opaque to the general initializer
        // projector. The later Rift group has two known scenario guards.
        const auto tablet=g_route_snapshot->state.scenario_value(137);
        const auto airship=g_route_snapshot->state.scenario_value(139);
        if(tablet&&airship)return *tablet!=0&&*airship==1;
    }
    if (sm.first_map_id == 19 && object.a == 1156 && ff5_catapult_pad(object)) {
        // The merged world's terrain update is opaque to the group projector.
        // Its later hangar group is selected solely by the fourth tablet receipt.
        if (const auto tablet = g_route_snapshot->state.scenario_value(145)) return *tablet == 1;
    }
    return g_route_snapshot->state.active(sm,object);
}
int planning_map_id() { return g_route_snapshot ? g_route_snapshot->map_id : field::current_map_id(); }
int snapshot_layer() { return g_route_snapshot->layer; }
Vec3 snapshot_position() { return g_route_snapshot->position; }
VehicleState planning_vehicle() { return g_route_snapshot ? g_route_snapshot->vehicle : field::current_vehicle(); }
std::vector<int> planning_auto_groups() { return g_route_snapshot ? g_route_snapshot->auto_groups : field::owned_auto_vehicle_groups(); }
std::vector<VehicleOnMap> planning_vehicles() { return g_route_snapshot ? g_route_snapshot->vehicles : field::vehicles_on_map(); }
std::vector<Cell> occupied_landing_cells(const baked::Submap& map, int aircraft, int layer)
{
    std::vector<Cell> occupied;
    if (!g_route_snapshot || g_route_snapshot->submap != &map || !map.world) return occupied;
    const auto& grid = baked::grids(map);
    for (const auto& model : g_route_snapshot->vehicles) {
        const auto* row = baked::transport(model.transportation_id);
        if (!row || row->id == aircraft || row->type <= 1 || row->type == 4 || row->type == kTransportContent) continue;
        const auto at = cell_of(map, model.pos, layer);
        if (baked::in_bounds(grid, at.x, at.y)) occupied.push_back(at);
    }
    return occupied;
}
std::wstring planning_vehicle_name(int id, int type, const std::wstring& message) {
    if (!g_route_snapshot) return field::vehicle_display_name(id, type, message);
    const auto name = g_route_snapshot->vehicle_names.find(id);
    return name == g_route_snapshot->vehicle_names.end() ? std::wstring() : name->second;
}
struct WhaleBoarding { int world, transport; };

std::optional<WhaleBoarding> lunar_whale_storyline(const MapGoal& goal, int map)
{
    if (!game::is(game::Id::FF4) || !goal.storyline || map == goal.map_id) return {};
    // Each cabin's crystal is reached through its own native craft and world.
    if (goal.map_id == 357 && goal.entity_id == 1) return WhaleBoarding{1, 5};
    if (goal.map_id == 161 && goal.entity_id == 14 && (map == 3 || map == 291 || map == 292))
        return WhaleBoarding{3, 11};
    return {};
}

bool ff5_galuf_submarine_goal(const MapGoal& goal) {
    return game::is(game::Id::FF5) && goal.map_id == storyline::kFf5GalufSurface &&
        goal.transportation_id == storyline::kFf5GalufSubmarine;
}

// Native owner only, shared by list descriptions and explicit direction jobs.
// Workers receive identical owned names and never invoke game localization.
void capture_vehicle_names(RouteSnapshot& snapshot) {
    snapshot.auto_groups = field::owned_auto_vehicle_groups();
    snapshot.vehicles = field::vehicles_on_map();
    if (game::is(game::Id::FF4) && snapshot.map_id==1 && snapshot.vehicle_shortcuts)
        snapshot.hovercraft_carried=ffpr::fieldnav::vehicle_landing::hovercraft_carried();
    const auto* destination=baked::submap_by_map_id(snapshot.goal.map_id);
    const bool world_scope=settings::get_int(ui::prefs::kPathfindingFilterMode,-1)==ui::prefs::kFilterWorldMap||
        (snapshot.submap->world&&destination&&snapshot.goal.map_id!=snapshot.map_id);
    if(world_scope&&snapshot.vehicle_shortcuts&&game::is(game::Id::FF3))snapshot.saved_vehicles=field::saved_world_vehicles();
    if (game::is(game::Id::FF5) && snapshot.vehicle_shortcuts && snapshot.goal.map_id == 1 &&
        snapshot.map_id >= 244 && snapshot.map_id <= 249 && snapshot.state.scenario_value(74) == 0)
        snapshot.saved_vehicles = field::saved_world_vehicles();
    if(game::is(game::Id::FF6)&&snapshot.map_id==119&&snapshot.vehicle_shortcuts)
        snapshot.saved_vehicles=field::saved_world_vehicles();
    if (const auto whale = lunar_whale_storyline(snapshot.goal, snapshot.map_id); whale && snapshot.map_id != whale->world)
        snapshot.saved_vehicles=field::saved_world_vehicles();
    if (snapshot.map_id != storyline::kFf5GalufSurface &&
        (ff5_galuf_submarine_goal(snapshot.goal) ||
         std::any_of(snapshot.candidates.begin(), snapshot.candidates.end(), [](const GuideTarget& target) {
             return ff5_galuf_submarine_goal(target.goal);
         })))
        snapshot.saved_vehicles = field::saved_world_vehicles();
    for (auto& vehicle : snapshot.vehicles) {
        vehicle.game = nullptr;
        snapshot.vehicle_names.emplace(vehicle.transportation_id,
            field::vehicle_display_name(vehicle.transportation_id, vehicle.type, vehicle.message_id));
    }
    for (const auto& row : baked::transports())
        if (std::find(snapshot.auto_groups.begin(), snapshot.auto_groups.end(), row.group) != snapshot.auto_groups.end())
            snapshot.vehicle_names.emplace(row.id, field::vehicle_display_name(row.id, row.type, baked::str(row.message)));
    for(const auto& saved:snapshot.saved_vehicles)if(!snapshot.vehicle_names.contains(saved.id))
        if(const auto* row=baked::transport(saved.id))snapshot.vehicle_names.emplace(saved.id,
            field::vehicle_display_name(row->id,row->type,baked::str(row->message)));
}
map_state::Resolver planning_state() { return g_route_snapshot ? g_route_snapshot->state : map_state::Resolver(); }
void current_relays(const baked::Submap& sm, baked_route::Request& request) {
    if (g_route_snapshot) {
        map_state::add_relays(g_route_snapshot->state,sm,request);
        request.transitions=current_transitions(sm);
        request.transport_rules=g_route_snapshot->submap==&sm?g_route_snapshot->transport_rules:nullptr;
    }
}
bool planning_cancelled() {
    return g_route_snapshot && ((g_route_snapshot->epoch &&
        g_route_snapshot->epoch->load() != g_route_snapshot->generation) ||
        (g_route_snapshot->cancelled && g_route_snapshot->cancelled()));
}

baked_route::Request phase_movement(const baked_route::Request& root,const Phase& phase) {
    auto movement=root;
    if(phase.movement_transportation_id<0)return movement;
    movement.transportation_id=phase.movement_transportation_id;
    movement.vehicle_group=movement.vehicle_type=movement.landing_group=0;
    if(const auto* row=baked::transport(phase.movement_transportation_id)) {
        movement.vehicle_group=row->type==5||row->type==1?0:row->group;
        movement.vehicle_type=row->type;movement.landing_group=row->landing_group;
    }
    return movement;
}

bool event_on_route(const std::vector<Cell>& cells, const std::vector<Cell>& triggers, const std::vector<Cell>& selected_event = {},
                    const baked_route::Request* movement=nullptr) {
    std::vector<Cell> other;
    for (const auto& trigger : triggers) {
        const bool selected = std::any_of(selected_event.begin(), selected_event.end(), [&](const auto& cell) {
            return cell.x == trigger.x && cell.y == trigger.y && (trigger.layer < 0 || cell.layer == trigger.layer);
        });
        if (!selected) other.push_back(trigger);
    }
    if(baked_route::crosses_event(cells,other))return true;
    if(movement&&movement->transport_rules&&movement->submap)for(size_t i=1;i<cells.size();++i) {
        const auto& cell=cells[i];
        if(std::any_of(selected_event.begin(),selected_event.end(),[&](const auto& selected){
            return cell.x==selected.x&&cell.y==selected.y&&(movement->submap->world||cell.layer==selected.layer);
        }))continue;
        if(baked_route::transport_rule_at(*movement,baked::grids(*movement->submap),cell,baked_route::TransportRules::Hazard))return true;
    }
    return false;
}
std::wstring route_warning(const PathInfo& path, const MapGoal& /*goal*/) {
    // The owner requests short notices before turn-by-turn directions. A trap
    // has the same notice for every goal, so no destination-object scan is needed.
    if(path.required_trap)return T(L"Trap required");
    return path.event_on_route ? T(L"Event required") : std::wstring();
}
constexpr int kObjCollisionEntity = 19, kObjEntity = 5, kObjAnimEntity = 10;   // MapConstants.ObjectType
constexpr int kFlagCollision = 1, kFlagWanders = 16;                           // bake field d

const baked::Object* baked_by_entity_id(const baked::Grids& g, int entity_id, baked::ObjType type, const Cell& live,
                                      const std::wstring& raw_name = {})
{
    if (entity_id < 0) return nullptr;
    const baked::Object* best = nullptr;
    int nearest = INT_MAX;
    const auto consider=[&](const baked::Object& o) {
        if (o.type == type && o.entity_id() == entity_id &&
            (raw_name.empty() || baked::object_identifier(o) == raw_name) &&
            (entity_id != 0 || !raw_name.empty() || o.contains(live.x,live.y))) {
            // Conditional companions share the native actor ID/cell. Loaded
            // terminal masks must use its currently selected branch, rather
            // than match the consumed first companion and lose the boundary.
            if(type==baked::ObjType::Warp&&g_route_snapshot&&g_route_snapshot->submap&&
               &baked::grids(*g_route_snapshot->submap)==&g&&g_route_snapshot->state.consumed(*g_route_snapshot->submap,o))return;
            const int d = std::abs(o.tx - live.x) + std::abs(o.ty - live.y);
            if (d < nearest) { best = &o; nearest = d; }
        }
    };
    if(g.entity_index_prepared) {
        const auto found=g.objects_by_entity.find(entity_id);
        if(found!=g.objects_by_entity.end())for(size_t index:found->second)consider(g.objects[index]);
    } else for(const auto& object:g.objects)consider(object); // original/synthetic grid compatibility
    return best;
}

const baked::Object* observed_village_exit(const baked::Submap& sm, const Cell& target, int entity_id)
{
    if (!g_route_snapshot || g_route_snapshot->submap != &sm || g_route_snapshot->map_id != ff5_merged_world::map ||
        !sm.world || !game::is(game::Id::FF5) || target.y < 232 || target.y > 234 || target.x < 171 || target.x > 175)
        return nullptr;
    const auto& grid = baked::grids(sm);
    for (const auto& observed : g_route_snapshot->obstacles) {
        if (observed.trigger && observed.cell.x == target.x && observed.cell.y == target.y &&
            (entity_id < 0 || observed.id == entity_id) &&
            observed.raw_name == ff5_merged_world::village_identifier)
            return baked::world_exit_at(grid,observed.id,observed.raw_name,target.x,target.y,ff5_merged_world::phantom_village);
    }
    return nullptr;
}

// Worker-owned goal semantics, not a new native query. Native Ship-only triggers
// are reached aboard their allowed model; town landing policy cannot rank them.
// An empty mask is a known ship goal with no legal/verified current model.
std::optional<ShipGoal> ship_goal_at(const baked::Submap& sm,const Cell& target) {
    if(!sm.world||!g_route_snapshot||g_route_snapshot->submap!=&sm)return {};
    const auto& grid=baked::grids(sm);if(!baked::in_bounds(grid,target.x,target.y))return {};
    uint64_t ships=0,legal=0;const int attribute=baked::attribute(grid,target.x,target.y);
    for(const auto& row:baked::transports())if(row.type==kTransportShip) {
        const auto bit=baked_route::transportation_bit(row.id);ships|=bit;
        if(baked::group_crosses(row.group,attribute)&&baked::vehicle_open(grid,row.group,target.x,target.y))legal|=bit;
    }
    if(!ships)return {};
    auto& snapshot=*g_route_snapshot;
    for(const auto& object:grid.objects)if(baked::ship_entry(object)&&object.contains(target.x,target.y)) {
        uint64_t ids=snapshot.state.transportation_mask(sm,object);
        const auto name=baked::object_identifier(object);
        for(const auto& raw:snapshot.obstacles)if((raw.type==2||raw.type==28)&&raw.id==object.entity_id()&&raw.raw_name==name) {
            ids=!raw.transportation_complete?0:raw.transportation_restricted?raw.transportation_ids:~uint64_t(0);break;
        }
        return ShipGoal{ids&legal,&object,true};
    }
    std::optional<ShipGoal> found;
    for(const auto& raw:snapshot.obstacles) {
        if(planning_cancelled())return {};
        if(!raw.trigger||(raw.type!=2&&raw.type!=28)||raw.cell.x!=target.x||raw.cell.y!=target.y||
           !raw.transportation_restricted||!raw.transportation_complete||!raw.transportation_ids||
           (raw.transportation_ids&~ships))continue;
        const auto* source=baked_by_entity_id(grid,raw.id,raw.type==2?baked::ObjType::Event:baked::ObjType::RandomEvent,raw.cell,raw.raw_name);
        if(!source||source->a<=0||!baked_route::step_event(*source)||baked::is_trap(*source)||snapshot.state.consumed(sm,*source)||
           baked::world_exit_at(grid,source->entity_id(),baked::object_identifier(*source),source->tx,source->ty))continue;
        // Conflicting current actors at one point are not evidence that the
        // selected script accepts the union of their different vehicle lists.
        if(found&&found->source!=source)return ShipGoal{};
        found=ShipGoal{raw.transportation_ids&legal,source,false};
    }
    return found;
}

std::shared_ptr<const baked::TransitionGrid> current_transitions(const baked::Submap& sm)
{
    if(!g_route_snapshot)return {};
    auto& snapshot=*g_route_snapshot;
    const bool native_world1=game::is(game::Id::FF3)&&snapshot.map_id==1&&snapshot.submap==&sm&&!snapshot.projected_origin;
    const auto projected=snapshot.state.transitions(sm,native_world1);
    if(snapshot.submap!=&sm)return projected;
    if(snapshot.live_transitions)return snapshot.live_transitions;
    // The loaded floor already has authoritative powered-trigger observations.
    // Unknown future variants are conservative only on remote, unloaded floors.
    auto mask=std::make_shared<baked::TransitionGrid>(*projected);
    for(auto& layer:*mask)for(auto& bits:layer)bits&=1;
    const auto& grid=baked::grids(sm);
    for(const auto& raw:snapshot.obstacles)if(raw.trigger) {
        if(raw.transportation_restricted)continue; // evaluated by each leg's owned selector mask
        const auto* warp=baked_by_entity_id(grid,raw.id,baked::ObjType::Warp,raw.cell,raw.raw_name);
        if(!warp||!(baked::transition_bits(*warp)&2)||snapshot.state.consumed(sm,*warp))continue;
        const int layer=sm.world?0:raw.cell.layer;
        if(layer<0||layer>2)continue;
        auto& cells=(*mask)[layer];if(cells.empty())cells.assign(static_cast<size_t>(grid.width)*grid.height,0);
        const int x0=warp->tw==1&&warp->th==1?raw.cell.x:warp->tx;
        const int y0=warp->tw==1&&warp->th==1?raw.cell.y:warp->ty;
        for(int y=std::max(0,y0);y<std::min(grid.height,y0+warp->th);++y)
            for(int x=std::max(0,x0);x<std::min(grid.width,x0+warp->tw);++x)
                cells[static_cast<size_t>(y)*grid.width+x]|=2;
    }
    snapshot.live_transitions=mask;return mask;
}

Blockers live_blockers(const baked::Submap& sm, const baked::Grids& g, const std::vector<Cell>& goals)
{
    Blockers out;
    auto is_goal = [&](int x, int y) {
        for (const Cell& c : goals)
            if (c.x == x && c.y == y) return true;
        return false;
    };
    auto add_footprint = [&](std::vector<Cell>& into, const baked::Object* o, const Cell& live, bool exclude_goals = true) {
        if (!o) {
            if (!exclude_goals || !is_goal(live.x, live.y)) into.push_back(live);
            return;
        }
        for (int y = o->ty; y < o->ty + o->th; ++y)
            for (int x = o->tx; x < o->tx + o->tw; ++x)
                if (!exclude_goals || !is_goal(x, y)) into.push_back(Cell{live.layer, x, y});
    };
    if (g_route_snapshot) {
        // Classification, bake matching and footprints are pure worker computation.
        using Rules=baked_route::TransportRules;
        auto& snapshot=*g_route_snapshot;
        const bool reuse=game::is(game::Id::FF3)&&snapshot.map_id==1&&snapshot.submap==&sm&&
            !snapshot.projected_origin&&!snapshot.anticipated_release&&g.entity_index_prepared;
        if(reuse&&snapshot.floating_blockers&&snapshot.floating_blockers_data==snapshot.obstacles.data()&&
           snapshot.floating_blockers_size==snapshot.obstacles.size())return *snapshot.floating_blockers;
        std::vector<const baked::Object*> ordinary_contacts;
        std::vector<const baked::Object*> auto_blockers;
        const auto observed_at = [&](const baked::Object& object, bool contact) {
            const Cell cell{object.layer,object.tx,object.ty};
            return std::any_of(snapshot.obstacles.begin(), snapshot.obstacles.end(), [&](const NativeObstacle& raw) {
                return raw.id == object.entity_id() && raw.type == int(object.type) && raw.cell == cell &&
                    raw.enabled && raw.applies && !raw.transportation_restricted && (!contact || raw.trigger) &&
                    baked_by_entity_id(g,raw.id,object.type,cell,raw.raw_name) == &object;
            });
        };
        if (!snapshot.anticipated_release) for (const auto& entry : snapshot.state.walk_open_contacts(sm)) {
            const auto* source = entry.contact;
            if (!observed_at(*source,true) || snapshot.state.consumed(sm,*source)) continue;
            ordinary_contacts.push_back(source);
            for (const auto* door : entry.blockers) if (observed_at(*door,false)) {
                auto_blockers.push_back(door);
                out.walk_open_doors.push_back({{door->layer,door->tx,door->ty},{source->layer,source->tx,source->ty}});
            }
        }
        std::shared_ptr<Rules> prepared;
        for (const auto& raw : g_route_snapshot->obstacles) {
            if(g_route_snapshot->anticipated_release &&
               (raw.type==kObjEntity||raw.type==kObjAnimEntity||raw.type==11||raw.type==kObjCollisionEntity))continue;
            Cell c = raw.cell;
            const auto mark=[&](Rules::Kind kind,const Cell& cell) {
                if(snapshot.transport_rules_prepared||!raw.transportation_ids)return;
                if(!prepared)prepared=std::make_shared<Rules>();
                baked_route::add_transport_cell(*prepared,kind,sm,cell,raw.transportation_ids);
            };
            const auto append=[&](std::vector<Cell>& cells,const Cell& cell,Rules::Kind kind) {
                if(raw.transportation_restricted)mark(kind,cell);else cells.push_back(cell);
            };
            const auto footprint=[&](std::vector<Cell>& cells,const baked::Object* object,Rules::Kind kind) {
                std::vector<Cell> owned;add_footprint(owned,object,c,false);
                for(const auto& cell:owned)append(cells,cell,kind);
            };
            if(raw.trigger&&raw.transportation_restricted) {
                const auto* warp=baked_by_entity_id(g,raw.id,baked::ObjType::Warp,c,raw.raw_name);
                if(warp&&baked::transition_bits(*warp)&&!snapshot.state.consumed(sm,*warp)) {
                    const auto kind=(baked::transition_bits(*warp)&2)?Rules::Terminal:Rules::GroundTerminal;
                    if(warp->tw==1&&warp->th==1)mark(kind,c);
                    else {std::vector<Cell> cells;add_footprint(cells,warp,c,false);for(const auto& cell:cells)mark(kind,cell);}
                }
            }
            if(raw.party) {
                if(!sm.world)out.parties.push_back({c,raw.party_slot});
                continue; // synthetic party properties cannot inherit a baked gate/NPC identity
            }
            if (raw.type == kObjCollisionEntity) {
                if (!raw.enabled) continue;
                // Collider names in the bake hold transportation IDs, rather
                // than the native developer name; position disambiguates ID 0.
                const auto* o = baked_by_entity_id(g, raw.id, baked::ObjType::CollisionEntity, c);
                const int collision = raw.collider ? raw.collision : (o ? o->a : -1);
                std::vector<Cell> cells; add_footprint(cells, o, c, false);
                for (const Cell& at : cells) {
                    if(raw.transportation_restricted) {
                        if(!snapshot.transport_rules_prepared&&raw.transportation_ids) {
                            if(!prepared)prepared=std::make_shared<Rules>();
                            baked_route::add_transport_collision(*prepared,sm,at,collision,raw.transportation_ids);
                        }
                    } else if(raw.applies)baked_route::add_collision(out.gates,out.directional,at,collision);
                }
            } else if (raw.trigger) {
                // Native transition helpers share an exit's cell but are not
                // independent scene hazards, even in a fresh live snapshot.
                if(baked::transition_helper_at(g,raw.id,raw.raw_name,c.x,c.y))continue;
                if(const auto* exit=baked::world_exit_at(g,raw.id,raw.raw_name,c.x,c.y)) {
                    // Exact current/conditional-scene companions are travel
                    // only when their native guard grants that branch. Before
                    // then retain the real scene contact as an event hazard.
                    if(!(exit->d&(baked::kAutomaticCurrent|baked::kConditionalSceneExit))||!snapshot.state.consumed(sm,*exit)) {
                        append(out.traps,c,Rules::Trap);continue;
                    }
                }
                if(baked::branching_world_exit_at(g,raw.id,raw.raw_name,c.x,c.y)) {
                    append(out.traps,c,Rules::Trap);
                    continue;
                }
                const auto* o = raw.fixed_border?raw.fixed_border:baked_by_entity_id(g, raw.id, static_cast<baked::ObjType>(raw.type), c, raw.raw_name);
                if (!o) o = baked_by_entity_id(g, raw.id, baked::ObjType::Warp, c, raw.raw_name);
                if (o&&g_route_snapshot->state.consumed(sm,*o)) continue;
                if (o && save_points::passable_tutorial(g, *o, baked::game_number())) continue;
                if (std::find(ordinary_contacts.begin(),ordinary_contacts.end(),o)!=ordinary_contacts.end()) continue;
                if(o&&snapshot.state.story_barrier(sm,*o)&&!is_goal(c.x,c.y))append(out.gates,c,Rules::Gate);
                // A completed scene may move its still-powered trigger away
                // instead of destroying it (FF6 Ymir: native SetPos after the
                // battle). A one-tile trigger owns its captured current cell;
                // resurrecting the baked home produces a phantom route warning.
                const auto add_trigger=[&](std::vector<Cell>& cells,Rules::Kind kind) {
                    if(o&&o->tw==1&&o->th==1)append(cells,c,kind);
                    else footprint(cells,o,kind);
                };
                add_trigger(out.triggers,Rules::Hazard);
                if (o && baked::is_trap(*o)) add_trigger(out.traps,Rules::Trap);
            } else if (raw.type == kObjEntity || raw.type == kObjAnimEntity || raw.type == 11) {
                // Type11 uses the native effect's collision role. Capture has
                // already observed its ordinary Show/Hide lifecycle; it remains
                // excluded from the display-only destination detector chain.
                const auto* o = baked_by_entity_id(g, raw.id, static_cast<baked::ObjType>(raw.type), c, raw.raw_name);
                if (o && (o->d & kFlagCollision) && !snapshot.state.can_unlock(sm,*o)) {
                    if (c==Cell{o->layer,o->tx,o->ty}&&
                        std::find(auto_blockers.begin(),auto_blockers.end(),o)!=auto_blockers.end()) continue;
                    // Scripted single-tile walls/rocks can move without a map
                    // reload. Their current native tile, including ID zero,
                    // owns collision; the baked home must not remain closed.
                    if (o->tw == 1 && o->th == 1)append(out.gates,c,Rules::Gate);
                    else footprint(out.gates,o,Rules::Gate);
                    // A native locked-door label can sit above its lower
                    // collision/opening plane. Preserve the copied live pose,
                    // adding only source-qualified counterpart planes.
                    const unsigned layers=snapshot.state.collision_layers(sm,*o);
                    for(int layer=0;layer<3;++layer)if(layer!=c.layer&&(layers&(1u<<layer))) {
                        Cell extra=c;extra.layer=layer;
                        if(o->tw==1&&o->th==1)append(out.gates,extra,Rules::Gate);
                        else {std::vector<Cell> cells;add_footprint(cells,o,extra,false);for(const auto& cell:cells)append(out.gates,cell,Rules::Gate);}
                    }
                }
            } else if (!sm.world && raw.chest)append(out.chests,c,Rules::Solid);
            else if (!sm.world && raw.npc) {
                const auto* o = baked_by_entity_id(g, raw.id, baked::ObjType::NPC, c, raw.raw_name);
                if (!o) o = baked_by_entity_id(g, raw.id, baked::ObjType::ShopNPC, c, raw.raw_name);
                if(raw.solidity_known ? !raw.solid : (o && !(o->d & kFlagCollision)))continue;
                if (o && (o->d & 2)) c.layer = -1;
                if(o&&snapshot.state.story_barrier(sm,*o)) {
                    append(out.gates,c,Rules::Gate);continue;
                }
                const bool wanders=raw.movement_known?raw.wanders:(o&&(o->d&kFlagWanders)!=0);
                append((!o || wanders)?out.moving_npcs:out.fixed_npcs,c,Rules::Solid);
                baked::Object interaction{};
                if(o)interaction=*o;
                else {interaction.type=baked::ObjType::NPC;interaction.b=15;interaction.tw=interaction.th=1;interaction.c=raw.id;}
                // A displaced patrol cannot inherit its home's counter relay.
                if(!o || wanders || (o->d&kFlagWanders) || o->tx!=c.x || o->ty!=c.y)interaction.a=0;
                interaction.tx=static_cast<int16_t>(c.x);interaction.ty=static_cast<int16_t>(c.y);
                interaction.layer=static_cast<uint8_t>(c.layer<0?g_route_snapshot->layer:c.layer);
                if(raw.applies)out.actors.push_back({c,interaction,raw.raw_name,wanders});
            }
        }
        if(!snapshot.transport_rules_prepared) {
            snapshot.transport_rules=std::move(prepared);snapshot.transport_rules_prepared=true;
        }
        out.transport_rules=snapshot.transport_rules;
        if(g_route_snapshot->anticipated_release) {
            // Leaving a pressure plate changes native geometry before the next
            // action. Project only those gates; keep captured NPCs at their real
            // positions. Hidden gates which the release shows must reappear too.
            baked_route::Request predicted;predicted.submap=&sm;
            map_state::add_obstacles(g_route_snapshot->state,sm,predicted,true,true);
            out.gates.insert(out.gates.end(),predicted.blocked.begin(),predicted.blocked.end());
            out.directional.insert(out.directional.end(),predicted.directional.begin(),predicted.directional.end());
            out.walk_open_doors.insert(out.walk_open_doors.end(),predicted.walk_open_doors.begin(),predicted.walk_open_doors.end());
            if(predicted.transport_rules) {
                auto combined=out.transport_rules?std::make_shared<Rules>(*out.transport_rules):std::make_shared<Rules>();
                baked_route::merge_transport_rules(*combined,*predicted.transport_rules);
                out.transport_rules=std::move(combined);
            }
        }
        if(reuse) {
            snapshot.floating_blockers=std::make_shared<const Blockers>(out);
            snapshot.floating_blockers_data=snapshot.obstacles.data();snapshot.floating_blockers_size=snapshot.obstacles.size();
        }
        return out;
    }
    // Live capture belongs to request_route; worker callers always have a snapshot.

    return out;
}

// --- reachability cache (Quick mode) --------------------------------------------------------
struct ReachCache {
    const baked::Submap* submap = nullptr;
    Cell start;
    bool passages = false;
    int vehicle_group = 0;
    int transportation_id=0;
    bool transport_gates=true;
    std::shared_ptr<const baked_route::TransportRules> transport_rules;
    std::vector<int> auto_groups;
    baked_route::Reach reach;
};
thread_local ReachCache* g_cache = nullptr;

const baked_route::Reach& cached_flood(const baked_route::Request& req)
{
    if (!g_cache) g_cache = new ReachCache();
    if (g_cache->submap != req.submap || !(g_cache->start == req.start) || g_cache->passages != req.passages ||
        g_cache->vehicle_group != req.vehicle_group || g_cache->auto_groups != req.auto_groups||
        g_cache->transportation_id!=req.transportation_id||g_cache->transport_rules!=req.transport_rules||g_cache->transport_gates!=req.transport_gates) {
        g_cache->submap = req.submap;
        g_cache->start = req.start;
        g_cache->passages = req.passages;
        g_cache->vehicle_group = req.vehicle_group;
        g_cache->transportation_id=req.transportation_id;g_cache->transport_rules=req.transport_rules;g_cache->transport_gates=req.transport_gates;
        g_cache->auto_groups = req.auto_groups;
        g_cache->reach = baked_route::flood(req);
    }
    return g_cache->reach;
}

/// A goal counts as reached when the flood reaches it or a cell beside it: a goal cell closed
/// on the grid (a town tile, an exit on a wall) is entered from its neighbour, as the router
/// enters it, and the cached flood was made for another target's goals.
bool any_reachable(const baked_route::Reach& reach, const std::vector<Cell>& goals)
{
    static const int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
    for (const Cell& goal : goals) {
        if (reach.reachable(goal)) return true;
        for (const auto& s : kSide)
            if (reach.reachable(Cell{goal.layer, goal.x + s[0], goal.y + s[1]})) return true;
    }
    return false;
}

void apply_ff5_world_terrain(baked_route::Request& request, const map_state::Resolver* state)
{
    if (!request.submap->world || !game::is(game::Id::FF5)) return;
    const int map = request.submap->first_map_id;
    if (map != 1 && map != 12 && map != 19) return;
    const auto flag = [state](int id) { return state ? state->scenario_value(id) : map_state::scenario_flag(id); };
    const auto end = flag(1023);
    // MapAssetLoader.CreateMapFootInfo resolves story-dependent foot
    // IDs from serial_misc_assets before testing movement/landing permissions.
    // The loader also recalculates these collision tiles from the converted
    // foot ID. Every other native transport tile and story gate still applies.
    const auto resolve_terrain = [&](int raw, std::optional<int> active, uint8_t before, uint8_t after) {
        if (active && (*active == 0 || end == 0))
            request.world_terrain[raw - 33] = *active == 0 ? before : after;
    };
    if (map == 12) {
        if (flag(103) != 1) return;
        // The native World 2 foot table changes Ghido's island to sea when
        // it sinks and changes the Barrier Tower footprint after its fall.
        const auto island_sank = flag(997);
        resolve_terrain(43, island_sank, 6, 16);
        resolve_terrain(44, island_sank, 3, 16);
        resolve_terrain(47, island_sank, 20, 16);
        resolve_terrain(50, island_sank, 7, 16);
        resolve_terrain(51, island_sank, 8, 16);
        resolve_terrain(61, island_sank, 28, 16);
        resolve_terrain(48, flag(998), 20, 28);
        return;
    }
    if (map == 19) {
        // The merged world's bridge and Void terrain come from this separate
        // table. Unconverted IDs leave the native ship approach disconnected.
        resolve_terrain(63, flag(988), 19, 6);
        constexpr uint8_t before[]{6, 0, 0, 6, 20, 0, 0, 7, 8, 19, 19, 7, 7, 8, 20, 6};
        constexpr uint8_t after[]{16, 0, 0, 3, 16, 0, 0, 16, 16, 3, 16, 3, 6, 3, 3, 3};
        const auto void_state = flag(999);
        resolve_terrain(36, void_state, 19, 6);
        for (int index = 0; index < static_cast<int>(std::size(before)); ++index)
            if (before[index] != 0) resolve_terrain(43 + index, void_state, before[index], after[index]);
        const auto fork = flag(1000);
        resolve_terrain(59, fork, 20, 16);
        resolve_terrain(60, fork, 15, 16);
        resolve_terrain(64, fork, 15, 6);
        return;
    }
    resolve_terrain(62, flag(989), 20, 16); // Fire-Powered Ship contact becomes water.
    resolve_terrain(42, flag(990), 6, 20);  // Walse Meteorite.
    resolve_terrain(48, flag(992), 20, 6);  // Karnak Castle footprint.
    resolve_terrain(49, flag(996), 6, 20);  // The warp point lights after the four meteorites.
    const auto sunk = flag(991);
    if (sunk && (*sunk == 0 || end == 0)) {
        constexpr std::array<uint8_t, 5> before{6, 3, 6, 6, 20}, after{16, 16, 16, 3, 16};
        const auto& terrain = *sunk == 0 ? before : after;
        std::copy(terrain.begin(), terrain.end(), request.world_terrain.begin() + (43 - 33));
    }
    // The painted ground around Gohn and Ronka carries story-dependent foot
    // IDs too. Before the rise, raw ID 34 is the walkable doorway into Gohn.
    const auto risen = flag(993);
    constexpr std::array<uint8_t, 7> gohn{6, 2, 19, 19, 27, 27, 27};
    constexpr std::array<uint8_t, 7> ronka{15, 15, 15, 6, 6, 15, 19};
    for (size_t index = 0; index < gohn.size(); ++index)
        resolve_terrain(33 + static_cast<int>(index), risen, gohn[index], ronka[index]);

    const auto changed = flag(994);
    if (changed == 0) {
        request.world_terrain[40 - 33] = 6;
        request.world_terrain[41 - 33] = 19;
    } else if (changed == 1 && end == 0) {
        const auto meteorite = flag(995);
        if (meteorite) {
            request.world_terrain[40 - 33] = *meteorite == 0 ? 15 : 20;
            request.world_terrain[41 - 33] = *meteorite == 0 ? 6 : 15;
        }
    }
}

/// The player's movement rules on a world map now: riding a vehicle (its group) or walking
/// with the owned auto-vehicles.
void world_mode(baked_route::Request& req)
{
    req.vehicle_group = 0;
    req.vehicle_type = req.landing_group = 0;
    req.transportation_id = 0;
    req.auto_groups.clear();
    if (!req.submap || !req.submap->world) {
        req.transportation_id=g_route_snapshot&&g_route_snapshot->vehicle.valid?g_route_snapshot->vehicle.id:1;
        return;
    }
    apply_ff5_world_terrain(req, g_route_snapshot ? &g_route_snapshot->state : nullptr);
    req.auto_groups = planning_auto_groups();
    VehicleState v = planning_vehicle();
    if (v.valid && v.type != 1 && v.type != 0) {
        if (const baked::TransportRow* row = baked::transport(v.id)) {
            if (row->type != kTransportContent) {
                req.vehicle_group = row->group;
                req.transportation_id = row->id;
                req.vehicle_type = row->type; req.landing_group = row->landing_group;
                return;
            }
        }
    }
}

// Ordinary entries, interactions and ground landmarks require a foot approach. Vehicle
// pads, reviewed ship scenes, arbitrary spots and other step events keep their own rules.
bool mounted_foot_target(const baked_route::Request& req, const Cell& target, TargetKind kind, bool face) {
    if(!req.submap||!req.submap->world||req.vehicle_group<=0)return false;
    // The Death Valley entrance runs its dismount continuation after Boko
    // steps onto the trigger. The ordinary town-entry rule would land first.
    if (kind == TargetKind::Transition && baked_route::boko_scripted_entry(req, target)) return false;
    if(kind==TargetKind::GroundSpot)return true;
    // After the meteorite briefing, World 1 Event138 transfers the party only
    // on foot. A flight to its coordinates cannot complete the destination.
    if(game::is(game::Id::FF5) && req.submap->first_map_id==1 &&
       target==Cell{1,146,115} && (kind==TargetKind::Infer || kind==TargetKind::Transition))return true;
    // Ghido's Island starts its sinking scene when the party steps onto
    // the shore contact. The wind drake has to land on the nearby ground.
    if (game::is(game::Id::FF5) && req.submap->first_map_id == 12 && req.transportation_id == 4 &&
        target == Cell{1,112,101} && (kind == TargetKind::Infer || kind == TargetKind::Transition)) return true;
    if (kind == TargetKind::Transition && observed_village_exit(*req.submap,target)) return true;
    if(baked_route::native_ground_entry(req.vehicle_type))return false;
    // An explicitly selected parked Ship needs its real boarding shore. Merely
    // hovering over its water tile cannot complete a pickup from the Airship.
    if(g_route_snapshot&&game::is(game::Id::FF1)&&g_route_snapshot->goal.transportation_id==4&&req.transportation_id!=4)return true;
    if (g_route_snapshot && game::is(game::Id::FF5) && kind == TargetKind::Spot &&
        g_route_snapshot->goal.transportation_id == kFf5BlackChocobo && req.transportation_id != kFf5BlackChocobo)
        return true;
    if(face||kind==TargetKind::Interact)return true;
    if(kind==TargetKind::Spot)return false;
    const auto& g=baked::grids(*req.submap);
    return std::any_of(g.objects.begin(),g.objects.end(),[&](const baked::Object& o){
        return !baked::ship_entry(o)&&!baked::submarine_entry(o)&&(o.type==baked::ObjType::GotoMap||baked::world_exit(o))&&o.contains(target.x,target.y);
    });
}

bool ff5_phoenix_target(const MapGoal& goal, TargetKind kind)
{
    return game::is(game::Id::FF5) && kind == TargetKind::Transition &&
        goal.map_id == ff5_merged_world::map && goal.cell == Cell{1,186,88} &&
        (goal.entity_id < 0 || goal.entity_id == 64) && !goal.transportation_id;
}

bool ff5_pirate_cave_target(const MapGoal& goal, TargetKind kind)
{
    return game::is(game::Id::FF5) && kind == TargetKind::Transition &&
        goal.map_id == ff5_merged_world::map && goal.cell == Cell{1,166,106} &&
        goal.entity_id == 87 && !goal.transportation_id;
}

bool magnetic_cavern_target(const MapGoal& goal, TargetKind kind)
{
    if (!game::is(game::Id::FF4) || goal.map_id != 1 || goal.transportation_id ||
        (kind != TargetKind::Transition && kind != TargetKind::Infer)) return false;
    const auto* world = baked::submap_by_map_id(1);
    if (!world) return false;
    const auto& exits = baked::grids(*world).objects;
    return std::any_of(exits.begin(), exits.end(), [&](const auto& exit) {
        return exit.type == baked::ObjType::GotoMap && exit.entity_id() == 63 && exit.a == 192 &&
            exit.layer == goal.cell.layer && exit.contains(goal.cell.x, goal.cell.y);
    });
}

/// Test hypothetical terrain access from an actually missing vehicle group,
/// cheapest first. Owned vehicles cannot explain a missing prerequisite; their
/// boarding/landing failures have separate constraints. Unknown future vehicles
/// retain the existing generic wording.
std::wstring vehicle_required(const baked::Grids& g, const baked_route::Request& req)
{
    std::vector<int> owned = planning_auto_groups();
    // A mounted vehicle can have no separate live parked entity. Its current
    // movement group is also positive ownership evidence from the snapshot.
    if (req.vehicle_group > 1) owned.push_back(req.vehicle_group);
    for (const VehicleOnMap& v : planning_vehicles())
        if (const baked::TransportRow* row = baked::transport(v.transportation_id)) owned.push_back(row->group);
    auto rank = [](int type) {
        switch (type) {
        case kTransportContent: return 0;
        case kTransportShip: return 1;
        case kTransportSubmarine: return 2;
        default: return 3;
        }
    };
    std::vector<const baked::TransportRow*> rows;
    for (const baked::TransportRow& row : baked::transports())
        if (row.type != 0 && row.type != 1 && row.group > 1 && row.group <= static_cast<int>(g.transport.size()))
            rows.push_back(&row);
    std::stable_sort(rows.begin(), rows.end(), [&](const baked::TransportRow* a, const baked::TransportRow* b) {
        return rank(a->type) < rank(b->type);
    });
    std::vector<int> tried;
    for (const baked::TransportRow* row : rows) {
        if (std::find(tried.begin(), tried.end(), row->group) != tried.end()) continue;
        tried.push_back(row->group);
        if (std::find(owned.begin(),owned.end(),row->group)!=owned.end()) continue;
        baked_route::Request with = req;
        with.blocked.clear();with.transport_gates=false;
        with.auto_groups.push_back(row->group);
        if (any_reachable(baked_route::flood(with), req.goals)) {
            return T(L"vehicle"); // unknown future identity; never blame an owned ship
        }
    }
    return L"";
}

/// Why no route was found, when the router knows: the story gates alone in the way, else the
/// NPCs that stand still, else (a world map) the vehicle that would reach the target.
std::optional<Phase> party_approach(const baked_route::Request& req,const Blockers& live,int& slot) {
    if(live.parties.empty())return {};
    auto without=req;without.blocked=live.hard(true,false);
    // A marker whose slot changed during capture is still solid. Never let a
    // named later blocker create a prefix which walks through that unknown one.
    for(const auto& party:live.parties)if(party.slot<0)without.blocked.push_back(party.cell);
    without.ignore_hazards=true;
    if(game::flags().has_hidden_passages)without.passages=true;
    const auto clear=baked_route::find(without);if(!clear.found)return {};
    for(size_t i=1;i<clear.cells.size();++i)for(const auto& party:live.parties) {
        const auto& cell=clear.cells[i];const auto& before=clear.cells[i-1];
        if(party.slot<0||cell.x!=party.cell.x||cell.y!=party.cell.y||(party.cell.layer>=0&&cell.layer!=party.cell.layer))continue;
        // A party advisory belongs to an actual next walking step, never a
        // distant/scripted landing or a general unreachable-target message.
        if(cell.layer!=before.layer||std::abs(cell.x-before.x)+std::abs(cell.y-before.y)!=1)return {};
        Phase prefix;prefix.cells.assign(clear.cells.begin(),clear.cells.begin()+static_cast<ptrdiff_t>(i));
        prefix.action_after=TF(L"Blocked by Party {0}.",{std::to_wstring(party.slot+1)});
        prefix.manual_after=true;slot=party.slot;return prefix;
    }
    return {};
}
// Build a wait/interaction prefix only from a demonstrated obstruction. Both
// ordinary directions and cross-floor routes share this owned-snapshot adapter.
std::optional<Phase> npc_approach(baked_route::Request request,const Blockers& live,
                                const std::vector<Cell>& proof) {
    request.blocked=live.hard();request.directional=live.directional;live.apply_transport(request);
    request.ignore_hazards=true;
    if(game::flags().has_hidden_passages)request.passages=true;
    auto approach=npc_route::approach(request,live.actors,proof);
    if(!approach)return {};
    const auto& named_actor=live.actors[approach->actor];
    auto label=npc_display_label_snapshot(translate_entity_name_snapshot(named_actor.raw_name,planning_map_id(),named_actor.interaction.entity_id())).base;
    if(label.empty())label=T(L"NPC");
    const bool heavy_armor = game::is(game::Id::FF6) && planning_map_id() == 38 &&
        (named_actor.raw_name == L"sc_e_0068:NPC13魔導アーマー帝国兵" ||
         named_actor.raw_name == L"sc_e_0070:NPC11魔導アーマー帝国兵" ||
         named_actor.raw_name == L"sc_e_0146:NPC12魔導アーマー帝国兵");
    if (heavy_armor && !approach->phase.wait_for_npc) {
        // These incidental blockers start Heavy Armor encounters. The route
        // stops at the obstruction and hands control back to the player.
        approach->phase.action_after = T(L"Blocked by an NPC");
        approach->phase.arrival_interaction.reset();
        approach->phase.arrival_direction = -1;
    } else {
        approach->phase.action_after = TF(approach->phase.wait_for_npc ?
            L"Wait for {0} to move." : L"Interact: {0}", {label});
        approach->phase.native_interaction_prompt = !approach->phase.wait_for_npc;
    }
    const auto& actor=live.actors[approach->actor];
    LOGF("[BakedNav] NPC %s: id %d at (%d,%d) L%d; %zu legal prefix cells",
        approach->phase.wait_for_npc?"wait":"approach",actor.interaction.entity_id(),
        actor.cell.x,actor.cell.y,actor.cell.layer,approach->phase.cells.size());
    if(approach->phase.arrival_direction>=0)
        approach->phase.arrival_facing=TF(L"face {0}",{T(direction_key(approach->phase.arrival_direction))});
    return std::move(approach->phase);
}
bool owned_vehicle_goal_reachable(const baked_route::Request& movement);
std::wstring no_route_reason(const baked::Submap& sm, const baked::Grids& g, const baked_route::Request& req, const Blockers& live)
{
    // A route obtained by ignoring the factory's solid rollers and railings
    // cannot establish a story lock. Keep their physical collision in routes.
    if (ff6_factory::local_route(sm.first_map_id, sm.first_map_id) && baked::game_number() == 6) return {};
    if (live.has_gates() || !live.fixed_npcs.empty() || !live.moving_npcs.empty()) {
        baked_route::Request without = req;
        without.blocked = live.hard(false);
        live.apply_transport(without,false);
        without.directional.clear();
        if (live.has_gates() && (baked_route::find(without).found ||
            (sm.world && owned_vehicle_goal_reachable(without)))) return T(L"Story gated");
    }
    if (sm.world && req.vehicle_group == 0) {
        const std::wstring vehicle = vehicle_required(g, req);
        if (!vehicle.empty()) return TF(L"Requires {0}", {vehicle});
    }
    return L"";
}

std::vector<Vec3> world_path_of(const baked::Submap& sm, const std::vector<Cell>& cells)
{
    std::vector<Vec3> out;
    out.reserve(cells.size());
    for (const Cell& c : cells) out.push_back(world_of_cell(sm, c));
    return out;
}

// Only the bake's reviewed cardinal Ice passage uses sub-tile movement.
// Ordinary paths and their trap masks are unchanged. Both directions retain
// actual gates/actors and require safe ordinary routes to/from the endpoints.
bool precision_route(const baked_route::Request& request,std::vector<Phase>& phases) {
    if(!request.submap)return false;
    const auto authored=precision_passages::read(*request.submap);
    if(!authored||!precision_passages::clear(request,*authored))return false;
    auto direct=request;direct.ignore_hazards=false;
    const auto* sm=request.submap;
    const auto pose=snapshot_position();const auto zero=world_of_cell(*sm,{0,0,0});
    const double x2=(pose.x-zero.x)/8.,y2=(zero.y-pose.y)/8.;
    bool on_passage=false;
    for(size_t i=1;i<authored->size();++i) {
        const auto a=(*authored)[i-1],b=(*authored)[i];const double dx=b.x2-a.x2,dy=b.y2-a.y2;
        const double t=std::clamp(((x2-a.x2)*dx+(y2-a.y2)*dy)/(dx*dx+dy*dy),0.,1.);
        on_passage|=request.start.layer==0&&std::abs(a.x2+t*dx-x2)<0.03&&std::abs(a.y2+t*dy-y2)<0.03;
    }
    if(!on_passage&&baked_route::find(direct).found)return false;
    int best=INT_MAX;
    for(bool reverse:{false,true}) {
        auto points=*authored;if(reverse)std::reverse(points.begin(),points.end());
        auto tail=direct;tail.start=precision_passages::cell(points.back());
        const auto after=baked_route::find(tail);if(!after.found)continue;
        std::vector<route_progress::PrecisionPoint> fine(points.begin(),points.end());
        if(on_passage)for(size_t i=0;i<fine.size();++i)
            if(std::abs(x2-fine[i].x2)<0.03&&std::abs(y2-fine[i].y2)<0.03){fine.erase(fine.begin(),fine.begin()+ptrdiff_t(i));break;}
        if(fine.size()==1&&baked_route::find(direct).found)return false;
        baked_route::Route before;
        if(!on_passage) {auto lead=direct;lead.goals={precision_passages::cell(points.front())};lead.goals_open=false;before=baked_route::find(lead);if(!before.found)continue;}
        Phase precise;precise.cells={{fine.front().layer,(fine.front().x2+1)/2,(fine.front().y2+1)/2},precision_passages::cell(points.back())};
        precise.precision=std::move(fine);
        const int total=(on_passage?0:before.steps())+route_progress::steps(precise)+after.steps();if(total>=best)continue;
        best=total;phases.clear();
        if(!on_passage){Phase p;p.cells=std::move(before.cells);phases.push_back(std::move(p));}
        phases.push_back(std::move(precise));
        Phase end;end.cells=after.cells;phases.push_back(std::move(end));
    }
    return best!=INT_MAX;
}

int precision_goal_distance(const baked_route::Request& request,const baked_route::Reach& reach,const std::vector<Cell>& goals) {
    if(!request.submap)return -1;const auto passage=precision_passages::read(*request.submap);
    if(!passage||!precision_passages::clear(request,*passage))return -1;
    int best=-1;
    for(bool reverse:{false,true}) {
        const auto& entry=reverse?passage->back():passage->front();const auto& exit=reverse?passage->front():passage->back();
        const int first=reach.distance(precision_passages::cell(entry));if(first<0)continue;
        auto tail=request;tail.start=precision_passages::cell(exit);tail.goals=goals;tail.ignore_hazards=false;
        const auto last=baked_route::find(tail);if(!last.found)continue;
        const int total=first+precision_passages::steps(*passage)+last.steps();if(best<0||total<best)best=total;
    }return best;
}

bool ff4_airship(int type) {
    return game::is(game::Id::FF4) && (type==3 || type==8);
}

bool ff6_airship(int type) {
    return game::is(game::Id::FF6) && (type == 3 || type == 8);
}

bool moving_flight(int transportation_id, int type) {
    // Both Black Chocobos use the same owned flight and Confirm dismount
    // phases as the airship reader. Keep ground chocobos out of this path.
    return game::is(game::Id::FF5) ? ff5_flight(transportation_id, type) :
        ff4_airship(type) || (type == 10 && game::is(game::Id::FF4) && transportation_id == 7);
}

const baked::TransportRow* ff5_sailing_takeoff(const baked_route::Request& sailing)
{
    if (!game::is(game::Id::FF5) || !g_route_snapshot || !sailing.submap ||
        !sailing.submap->world || sailing.vehicle_type != kTransportShip) return nullptr;
    const int flight = ff5_sailing_airship_flight(sailing.transportation_id);
    if (!flight) return nullptr;
    const int world = sailing.submap->first_map_id;
    const auto& state = g_route_snapshot->state;
    // The native up script chooses the output model from these receipts.
    // Match the observed sailing form to that branch before offering takeoff.
    int expected = 0;
    if (world == 1) {
        if (state.scenario_value(70) == 0 || state.scenario_value(74) == 1) expected = 6;
        else if (state.scenario_value(70) == 1 && state.scenario_value(74) == 0) expected = 11;
    } else if (world == 19 && state.scenario_value(125) == 1) {
        if (state.scenario_value(146) == 0) expected = 7;
        else if (state.scenario_value(146) == 1) expected = 19;
    }
    const auto* aircraft = flight == expected ? baked::transport(flight) : nullptr;
    if (!aircraft) return nullptr;
    const auto& grid = baked::grids(*sailing.submap);
    return baked_route::open(sailing, grid, sailing.start) &&
           baked_route::transport_layer_open(sailing, grid, aircraft->group, sailing.start.x, sailing.start.y)
        ? aircraft : nullptr;
}

baked_route::Request ff5_takeoff_request(baked_route::Request movement, const baked::TransportRow& aircraft)
{
    movement.transportation_id = aircraft.id;
    movement.vehicle_group = aircraft.group;
    movement.vehicle_type = aircraft.type;
    movement.landing_group = aircraft.landing_group;
    movement.goals_open = false;
    return movement;
}

// Pure worker reachability after legally leaving a vehicle.
// Seed all reachable shores once; never flood the whole map separately per shore.
baked_route::Reach land_after_ride(const baked_route::Request& riding, const baked_route::Reach& ride,
                                 bool after_boarding=false)
{
    if (!riding.submap || !riding.submap->world || riding.vehicle_group <= 0 || !ride.submap) return {};
    if (game::is(game::Id::FF3) && baked_route::enterprise_pair(riding.transportation_id))
        return baked_route::enterprise_route(riding,false).foot;
    const auto& g = baked::grids(*riding.submap);
    auto foot = riding;
    foot.vehicle_group = 0; foot.vehicle_type = foot.landing_group = 0;
    foot.goals.clear();
    const bool sails = riding.vehicle_type == kTransportShip || riding.vehicle_type == kTransportSubmarine;
    const auto occupied = sails ? std::vector<Cell>{} :
        occupied_landing_cells(*riding.submap, riding.transportation_id, riding.start.layer);
    std::vector<Cell> starts;
    std::vector<int> costs;
    constexpr int sides[4][2] = {{0,-1},{1,0},{0,1},{-1,0}};
    for (int y=0; y<g.height; ++y) {
        if (planning_cancelled() || (riding.cancelled && riding.cancelled())) return {};
        for (int x=0; x<g.width; ++x) {
            const Cell shore{riding.start.layer,x,y};
            if (std::find(occupied.begin(), occupied.end(), shore) != occupied.end()) continue;
            if (!baked_route::open(foot,g,shore) ||
                (riding.landing_group > 0 && !baked::group_lands(riding.landing_group,baked_route::terrain_at(riding,g,x,y)))) continue;
            if (std::any_of(foot.blocked.begin(),foot.blocked.end(),[&](const auto& cell) {
                return cell.x==x&&cell.y==y&&(cell.layer<0||cell.layer==shore.layer);
            }) || baked_route::trap_cell(foot,g,shore)) continue;
            if (!foot.ignore_hazards) {
                if (foot.live_hazards) {
                    if (std::any_of(foot.hazards.begin(),foot.hazards.end(),[&](const auto& cell) {
                        return cell.x==x&&cell.y==y&&(cell.layer<0||cell.layer==shore.layer);
                    })) continue;
                } else if (!g.hazard.empty()&&g.hazard[static_cast<size_t>(y)*g.width+x]) continue;
            }
            if(baked_route::terminal_transition(foot,g,shore))continue;
            int cost = !sails ? ride.distance(shore) : -1;
            if(after_boarding&&cost==0&&ff4_airship(riding.vehicle_type))continue;
            if (sails) for (const auto& side : sides) {
                const Cell water{riding.start.layer,(x+side[0]+g.width)%g.width,(y+side[1]+g.height)%g.height};
                const int distance = ride.distance(water);
                if (distance>=0 && baked_route::direction_allowed(foot,water,shore) && (cost<0 || distance+1<cost)) cost=distance+1;
            }
            if (cost>=0) { starts.push_back(shore); costs.push_back(cost); }
        }
    }
    auto landed = baked_route::flood(foot, starts, costs);
    if (const auto* aircraft = ff5_sailing_takeoff(riding)) {
        const auto flight = ff5_takeoff_request(riding, *aircraft);
        auto flown = land_after_ride(flight, baked_route::flood(flight), after_boarding);
        if (!landed.submap) return flown;
        if (!flown.submap || flown.dist[0].size() != landed.dist[0].size()) return landed;
        for (size_t cell = 0; cell < landed.dist[0].size(); ++cell)
            landed.dist[0][cell] = std::min(landed.dist[0][cell], flown.dist[0][cell]);
    }
    return landed;
}

// List preparation needs distances, not a complete route for every exit. Flood
// each reachable parked vehicle and its legal shores once, then keep the best
// owned distance per cell. Memory is bounded by the current baked world grid;
// no live pointers or cross-request cache/invalidation assumptions are involved.
baked_route::Reach parked_vehicle_reach(const baked_route::Request& walking, const baked_route::Reach& walk,
                                       const std::vector<VehicleOnMap>* projected = nullptr) {
    if (!walking.submap || !walking.submap->world || walking.vehicle_group || !walk.submap) return {};
    const auto& sm=*walking.submap;
    const auto& grid=baked::grids(sm);
    const bool chained=game::is(game::Id::FF3)&&g_route_snapshot;
    const auto vehicles = projected ? *projected : chained ? journey_vehicles() : planning_vehicles();
    if(chained&&vehicles.size()>32)return {};
    baked_route::Reach best,combined=walk;
    std::vector<bool> done(vehicles.size(),false);
    constexpr int sides[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
    for(size_t expanded=0;expanded<vehicles.size();++expanded) {
        if(planning_cancelled())return {};
        int chosen=-1,approach=INT_MAX;
        for(size_t index=0;index<vehicles.size();++index) {
            if(done[index])continue;
            const auto* row=baked::transport(vehicles[index].transportation_id);
            if(!row||row->type==kTransportContent||row->type==1||row->group<1||row->group>static_cast<int>(grid.transport.size()))continue;
            if(game::is(game::Id::FF3)&&(row->id==6||row->id==15))continue;
            const auto at=cell_of(sm,vehicles[index].pos,walking.start.layer);
            if(!baked::in_bounds(grid,at.x,at.y))continue;
            const auto& accessible = chained ? combined : walk;
            if (boarding_approach::confirm_on_vehicle(static_cast<int>(game::current()), row->type) &&
                boarding_approach::center_allowed(walking, grid, at)) {
                const int distance = accessible.distance(at);
                if (distance >= 0 && distance < approach) { chosen = static_cast<int>(index); approach = distance; }
            }
            for(const auto& side:sides) {
                const Cell beside{at.layer,(at.x+side[0]+grid.width)%grid.width,(at.y+side[1]+grid.height)%grid.height};
                if(!boarding_approach::allowed(walking,*row,beside,at)||(chained&&baked_route::terminal_transition(walking,grid,beside)))continue;
                const int distance=accessible.distance(beside);
                if(distance>=0&&distance<approach){chosen=static_cast<int>(index);approach=distance;}
            }
        }
        if(chosen<0)break;
        done[static_cast<size_t>(chosen)]=true;
        const auto& vehicle=vehicles[static_cast<size_t>(chosen)];const auto* row=baked::transport(vehicle.transportation_id);
        auto riding=walking;riding.start=cell_of(sm,vehicle.pos,walking.start.layer);riding.goals.clear();riding.goals_open=false;
        riding.vehicle_group=row->group;riding.vehicle_type=row->type;riding.landing_group=row->landing_group;riding.transportation_id=row->id;
        const auto sea=baked_route::flood(riding);const auto land=land_after_ride(riding,sea,true);
        if(planning_cancelled())return {};
        if(!land.submap)continue;
        if(!best.submap) {
            best.submap=&sm;best.width=grid.width;best.height=grid.height;
            best.dist[0].assign(static_cast<size_t>(grid.width)*grid.height,0xffff);
        }
        for(size_t i=0;i<land.dist[0].size();++i) {
            if(planning_cancelled())return {};
            if(land.dist[0][i]==0xffff)continue;
            const auto cost=static_cast<uint16_t>(std::min(0xfffe,approach+1+land.dist[0][i]));
            best.dist[0][i]=std::min(best.dist[0][i],cost);
            if(chained&&i<combined.dist[0].size())combined.dist[0][i]=std::min(combined.dist[0][i],cost);
        }
    }
    return best;
}

// Failure explanations must prove the complete owned journey, not just the
// current movement mode. FF1's closed canal separates a ship's sea regions:
// removing that story collision still requires legal boarding and landing.
// This runs only after a failed explicit/browse route, on the owned worker;
// list-wide story classification already shares these same reach producers.
bool owned_vehicle_goal_reachable(const baked_route::Request& movement) {
    const auto reach=baked_route::flood(movement);
    if(planning_cancelled())return false;
    if(movement.vehicle_group>0)
        return any_reachable(land_after_ride(movement,reach),movement.goals);
    return any_reachable(parked_vehicle_reach(movement,reach),movement.goals);
}

/// Full mode vehicle candidate, for an unreachable target or a shorter legal
/// alternative to walking: board a parked ship, submarine or airship. Walk beside it, ride
/// to a cell from which the target's walkable area is entered (a ship: a water cell beside a
/// land cell of that area the ship may stop at; an airship: a land cell of that area it may
/// land on), then walk. The shortest total over the vehicles the party has on this map.
#include "ff5_flight_landing.inl"

baked_route::Route vehicle_board_approach(baked_route::Request foot, const baked::Grids& grid,
                                        const baked::TransportRow& model, const Cell& center)
{
    foot.goals.clear();
    foot.goals_open = false;
    foot.allow_trap_goal = false;
    if (boarding_approach::confirm_on_vehicle(static_cast<int>(game::current()), model.type) &&
        boarding_approach::center_allowed(foot, grid, center)) {
        foot.goals = {center};
        auto approach = baked_route::find(foot);
        if (approach.found) return approach;
        foot.goals.clear();
    }
    constexpr int sides[][2]{{0,-1},{1,0},{0,1},{-1,0}};
    for (const auto& side : sides) {
        const Cell beside{center.layer, (center.x+side[0]+grid.width)%grid.width,
                         (center.y+side[1]+grid.height)%grid.height};
        if (boarding_approach::allowed(foot, model, beside, center)) foot.goals.push_back(beside);
    }
    return baked_route::find(foot);
}

void describe_boarding(Phase& phase, const baked::Grids& grid, const Cell& approach, const Cell& center,
                       const std::wstring& name)
{
    phase.action_cell = approach;
    phase.vehicle_direction = baked_route::step_direction(approach, center, grid.width, grid.height);
    phase.action_before = TF(L"board the {0}", {name});
    if (phase.vehicle_direction >= 0) phase.action_before += L" " + T(direction_key(phase.vehicle_direction));
}

bool boarding_route(const baked::Submap& sm, const baked::Grids& g, const baked_route::Request& walk,
                    const std::vector<Cell>& goals, std::vector<Phase>& phases,
                    const air_transitions::Rule* aerial=nullptr, bool shortcut=false,
                    const VehicleOnMap* takeoff_model=nullptr)
{
    const bool riding = walk.vehicle_group > 0;
    auto foot = walk;
    foot.vehicle_group = 0; foot.vehicle_type = foot.landing_group = 0;
    foot.transportation_id=0;
    foot.goals_open = true;
    std::vector<VehicleOnMap> vehicles;
    if (takeoff_model) {
        vehicles.push_back(*takeoff_model);
    } else if (riding) {
        const auto current = planning_vehicle();
        VehicleOnMap vehicle;
        vehicle.transportation_id = current.id; vehicle.type = current.type;
        vehicle.message_id = current.message_id; vehicle.pos = snapshot_position();
        if (current.valid) vehicles.push_back(std::move(vehicle));
    } else vehicles = planning_vehicles();
    if (vehicles.empty()) return false;

    const bool ship_scene=!goals.empty()&&std::all_of(goals.begin(),goals.end(),[&](const Cell& cell) {
        return ship_goal_at(sm,cell).has_value()||std::any_of(g.objects.begin(),g.objects.end(),[&](const baked::Object& object) {
            return baked::ship_entry(object)&&object.contains(cell.x,cell.y);
        });
    });
    const bool submarine_scene=!goals.empty()&&std::all_of(goals.begin(),goals.end(),[&](const Cell& cell) {
        return std::any_of(g.objects.begin(),g.objects.end(),[&](const baked::Object& object) {
            return baked::submarine_entry(object)&&object.contains(cell.x,cell.y);
        });
    });
    const auto* action_pad=goals.empty()?nullptr:vehicle_pad_at(sm,goals.front());
    // A sea scene ends aboard; ordinary destinations still need a landing and
    // final walking area. Do not flood a fictitious walking area from the sea.
    baked_route::Request from_target = foot;
    from_target.goals.clear();
    from_target.start = goals.front();
    std::optional<baked_route::Reach> land;

    int best_total = 1 << 30;
    int best_actions=INT_MAX;
    const auto improves=[&](int actions,int total){return actions<best_actions||(actions==best_actions&&total<best_total);};
    std::vector<Phase> best;
    for (const VehicleOnMap& v : vehicles) {
        const baked::TransportRow* row = baked::transport(v.transportation_id);
        if (!row || row->type == kTransportContent || row->type == 1) continue;
        if (shortcut && g_route_snapshot && row->id == g_route_snapshot->goal.transportation_id) continue;
        const bool new_airship=!riding && ff4_airship(row->type) &&
            (!g_route_snapshot || g_route_snapshot->goal.transportation_id!=row->id);
        if(new_airship&&shortcut)continue; // a proved walk outranks optional boarding
        const int eligible_air=row->id==13?6:row->id==16?15:row->id;
        if(aerial&&!air_transitions::accepts(*aerial,eligible_air))continue;
        if(ship_scene&&row->type!=kTransportShip&&!(game::is(game::Id::FF3)&&baked_route::enterprise_pair(row->id)))continue;
        if(ship_scene&&std::any_of(goals.begin(),goals.end(),[&](const Cell& cell){
            const auto goal=ship_goal_at(sm,cell);
            const int id=game::is(game::Id::FF3)&&baked_route::enterprise_pair(row->id)?
                (row->id==15||row->id==16?16:13):row->id;
            return goal&&!(goal->ids&baked_route::transportation_bit(id));
        }))continue;
        if(submarine_scene&&row->type!=kTransportSubmarine)continue;
        if(action_pad&&!baked::vehicle_pad_accepts(*action_pad,row->id))continue;
        // Native NotPossibleVoluntaryGetOffTable contains Boko/Magitek. Their
        // map-entry trigger tables permit ordinary doors while still mounted;
        // do not fabricate a generic landing action for a failed direct route.
        if(riding&&(row->type==11||row->type==12))continue;
        const int group = row->group;
        if (group < 1 || group > static_cast<int>(g.transport.size())) continue;
        const bool sails = row->type == kTransportShip || row->type == kTransportSubmarine;
        Cell vcell = cell_of(sm, v.pos, walk.start.layer);
        if (!baked::in_bounds(g, vcell.x, vcell.y)) continue;

        // Confirm mounts use the occupied interaction tile when reachable.
        // Walk-on craft retain their actual adjacent shore and movement edge.
        static const int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
        baked_route::Route leg1;
        if (!riding) {
            leg1 = vehicle_board_approach(foot, g, *row, vcell);
            if (!leg1.found) continue;
        }

        // The selected parked boat can itself be the destination. The general
        // transfer planner below requires a walkable area after landing; applying
        // that requirement to the boat's water tile falsely reports a missing
        // Canoe even when its owned auto-use group reaches the boarding shore.
        // Use the same native WalkOn edge as an ordinary transfer, then stop at
        // this exact boat position without inventing a ride/landing round trip.
        if (!aerial && !riding && sails && std::find(goals.begin(),goals.end(),vcell)!=goals.end() &&
            std::find(walk.blocked.begin(),walk.blocked.end(),vcell)==walk.blocked.end()) {
            const auto approach=leg1.cells.back();
            if (!baked_route::direction_allowed(foot,approach,vcell)) continue;
            const int total=leg1.steps()+1;
            if(!improves(0,total))continue;
            auto name=planning_vehicle_name(v.transportation_id,v.type,v.message_id);
            if(name.empty())name=T(L"Vehicle");
            Phase before;before.cells=leg1.cells;
            Phase board;board.cells={approach,vcell};board.action_cell=approach;
            before.movement_transportation_id=0;board.movement_transportation_id=v.transportation_id;
            board.transportation_id=v.transportation_id;
            board.vehicle_before=route_progress::VehicleAction::WalkOn;
            board.vehicle_direction=baked_route::step_direction(approach,vcell,g.width,g.height);
            board.action_before=TF(L"board the {0}",{name})+L" "+T(direction_key(board.vehicle_direction));
            best_actions=0;best_total=total;best={std::move(before),std::move(board)};
            continue;
        }

        // The observed upgraded Enterprise identity alone authorizes its ordered
        // flight conversions. Parked flight decks retain the existing manual path.
        if(game::is(game::Id::FF3)&&baked_route::enterprise_pair(row->id)&&!action_pad&&
           (riding||sails)) {
            auto request=walk; request.start=vcell;request.goals=goals;request.transportation_id=row->id;
            // The final foot or ship-scene goal has its own entry policy; the
            // original air movement deliberately keeps town goals closed.
            // Airborne triggers use actual flight terrain; the ordinary
            // goal-open override applies ground/ship entry rules instead.
            request.goals_open=!aerial;
            auto route=baked_route::enterprise_route(request,true,ship_scene,aerial!=nullptr);
            if(route.steps<0||route.segments.empty())continue;
            const int total=leg1.steps()+route.steps+(riding?0:1);
            if(!improves(0,total))continue;
            std::vector<Phase> candidate;
            if(!riding) { Phase before;before.cells=leg1.cells;before.movement_transportation_id=0;candidate.push_back(std::move(before)); }
            const int ship=(row->id==15||row->id==16)?16:13, air=ship==13?6:15;
            for(size_t i=0;i<route.segments.size();++i) {
                const auto& segment=route.segments[i]; Phase p;p.cells=segment.cells;
                p.transportation_id=segment.mode==1?air:ship;
                p.movement_transportation_id=segment.mode==3?0:segment.mode==1?air:ship;
                if(i==0&&!riding) {
                    const auto approach=leg1.cells.back();
                    if(!baked_route::direction_allowed(foot,approach,vcell)) { candidate.clear();break; }
                    p.cells.insert(p.cells.begin(),approach);p.action_cell=approach;
                    p.vehicle_before=route_progress::VehicleAction::WalkOn;
                    p.vehicle_direction=baked_route::step_direction(approach,vcell,g.width,g.height);
                    auto name=planning_vehicle_name(v.transportation_id,v.type,v.message_id);if(name.empty())name=T(L"Vehicle");
                    p.action_before=TF(L"board the {0}",{name})+L" "+T(direction_key(p.vehicle_direction));
                } else if(i>0) {
                    const Cell prior=route.segments[i-1].cells.back(); p.action_cell=prior;
                    if(segment.mode==1||segment.mode==2) {
                        p.vehicle_before=route_progress::VehicleAction::ConfirmBoard;
                        p.action_before=T(segment.mode==1?L"take off":L"land on water");
                    } else if(segment.mode==3) {
                        p.cells.insert(p.cells.begin(),prior);
                        p.vehicle_before=route_progress::VehicleAction::WalkOff;
                        p.vehicle_direction=baked_route::step_direction(prior,segment.cells.front(),g.width,g.height);
                        p.action_before=T(L"land")+L" "+T(direction_key(p.vehicle_direction));
                    }
                }
                candidate.push_back(std::move(p));
            }
            if(candidate.empty())continue;
            best_actions=0;best_total=total;best=std::move(candidate);continue;
        }

        // 2. Ride to where the target's area is entered.
        baked_route::Request ride;
        ride.cancelled = walk.cancelled;
        ride.submap = &sm;
        ride.world_terrain = walk.world_terrain;
        ride.transitions=walk.transitions;
        ride.transport_rules=walk.transport_rules;ride.transport_gates=walk.transport_gates;
        ride.vehicle_group = group;
        ride.vehicle_type=row->type;ride.landing_group=row->landing_group;
        ride.transportation_id=row->id;
        ride.start = vcell;
        ride.goals_open = false;
        ride.blocked = walk.blocked; ride.directional = walk.directional;
        ride.live_hazards = walk.live_hazards; ride.hazards = walk.hazards;
        ride.live_traps = walk.live_traps; ride.traps = walk.traps;
        ride.allow_trap_goal = walk.allow_trap_goal;
        ride.terminal_goal = aerial!=nullptr; // keep the exact airborne event endpoint through boarding
        ride.ignore_hazards = walk.ignore_hazards;
        if(ship_scene||submarine_scene||action_pad||aerial) {
            // Reuse the normal native WalkOn boarding edge, then sail all the
            // way to the reviewed trigger. Its script owns the later dismount.
            ride.vehicle_type=row->type;ride.landing_group=row->landing_group;
            ride.goals=goals;ride.goals_open=ship_scene||submarine_scene;
            auto sailing=baked_route::find(ride);
            if(!sailing.found)continue;
            const int total=leg1.steps()+sailing.steps()+(riding?0:1);
            if(!improves(sailing.mountain_actions,total))continue;
            Phase aboard;aboard.cells=std::move(sailing.cells);aboard.transportation_id=v.transportation_id;
            aboard.movement_transportation_id=v.transportation_id;
            vehicle_pad_terminal(aboard,action_pad);
            std::vector<Phase> candidate;
            if(!riding) {
                const auto approach=leg1.cells.back();
                if(sails&&!baked_route::direction_allowed(foot,approach,vcell))continue;
                auto name=planning_vehicle_name(v.transportation_id,v.type,v.message_id);if(name.empty())name=T(L"Vehicle");
                Phase before;before.cells=leg1.cells;before.movement_transportation_id=0;candidate.push_back(std::move(before));
                if(sails)aboard.cells.insert(aboard.cells.begin(),approach);
                const bool deck=boarding_approach::manual_deck(static_cast<int>(game::current()), row->type);
                aboard.vehicle_before=deck?route_progress::VehicleAction::None:sails?route_progress::VehicleAction::WalkOn:route_progress::VehicleAction::ConfirmBoard;
                describe_boarding(aboard, g, approach, vcell, name);
            }
            candidate.push_back(std::move(aboard));best_actions=sailing.mountain_actions;best_total=total;best=std::move(candidate);
            continue;
        }
        baked_route::Route leg2, leg3;
        Cell land_start;
        const auto occupied = sails ? std::vector<Cell>{} : occupied_landing_cells(sm, row->id, ride.start.layer);
        const bool post_flight = ff6_airship(row->type) && sm.first_map_id == 1 && g_route_snapshot &&
            g_route_snapshot->goal.storyline && g_route_snapshot->goal.map_id == 162;
        if (riding && (post_flight || (game::is(game::Id::FF5) && ff5_flight(row->id,row->type))) &&
            foot.goals==goals) {
            // Prove a nearby legal landing before searching the full world.
            const bool ground_spot = g_route_snapshot && g_route_snapshot->kind == TargetKind::GroundSpot;
            if (auto adjacent = adjacent_flight_landing(foot, ride, g, occupied, ground_spot, takeoff_model ? 3072 : 1024)) {
                leg2=std::move(adjacent->flight);
                leg3=std::move(adjacent->walk);
                ride.goals={leg2.cells.back()};
            }
        }
        if (!leg2.found) {
            if (!land) land=baked_route::flood(from_target,goals);
            const auto reachable_ride = baked_route::flood(ride);
            const auto pair=game::is(game::Id::FF5)?ff5_submarine_pair(sm.first_map_id):SubmersibleMaps{};
            const bool prefer_shore=riding&&sm.first_map_id==pair.surface&&row->id==pair.sailing;
            int best_landing = INT_MAX,best_walking=INT_MAX,best_crossings=INT_MAX;
            for (int y = 0; y < g.height; ++y) {
                if (walk.cancelled && walk.cancelled()) return false;
                for (int x = 0; x < g.width; ++x) {
                    Cell here{walk.start.layer, x, y};
                    const int walking=land->distance(here);
                    if(walking<0)continue;
                    if(sails) {
                        if(prefer_shore&&walking>best_walking)continue;
                        // Even before verifying the shore, the final walk and
                        // the ship's walk-off step are part of its cost.
                        if((!prefer_shore||walking==best_walking)&&walking+1>=best_landing)continue;
                    }
                    if (!baked_route::open(foot, g, here)) continue;
                    if(baked_route::terminal_transition(foot,g,here))continue;
                    const int attr = baked_route::terrain_at(foot, g, x, y);
                    if (row->landing_group > 0 && !baked::group_lands(row->landing_group, attr)) continue;
                    if (sails) {
                        // A water cell beside this land cell, where the ship may stop.
                        for (const auto& d : kSide) {
                            Cell w{walk.start.layer, x + d[0], y + d[1]};
                            w.x = (w.x + g.width) % g.width; w.y = (w.y + g.height) % g.height;
                            const int distance = reachable_ride.distance(w);
                            if (distance < 0) continue;
                            const int cost = distance + 1 + walking;
                            if ((!prefer_shore||walking==best_walking)&&cost>=best_landing)continue;
                            if (!baked_route::transport_layer_open(ride,g,group,w.x,w.y)) continue;
                            if (!baked_route::direction_allowed(foot, w, here)) continue;
                            best_walking=walking;best_landing=cost;ride.goals={w};land_start=here;
                        }
                    } else {
                        if (std::find(occupied.begin(), occupied.end(), here) != occupied.end()) continue;
                        const int distance = reachable_ride.distance(here);
                        // Boarding changes the pose to the parked model's cell.
                        // A zero-length flight cannot make that step a shortcut.
                        if (distance < 0 || (new_airship&&distance==0) ||
                            !baked_route::transport_layer_open(ride,g,group,x,y)) continue;
                        const int cost = distance + walking;
                        const int crossings=reachable_ride.crossings(here);
                        // Choose an ordinary-flight landing before a mountain
                        // shortcut. For equal crossing/tile costs prefer the
                        // shortest final walk for aircraft too: scanning west-to-
                        // east must not choose an early landing and a long walk.
                        if(crossings<best_crossings||(crossings==best_crossings&&
                           (cost<best_landing||(cost==best_landing&&walking<best_walking)))) {
                            best_crossings=crossings;
                            best_landing=cost;best_walking=walking;ride.goals={here};land_start=here;
                        }
                    }
                }
            }
            if (ride.goals.empty()) continue;
            leg2 = baked_route::find(ride);
            if (!leg2.found) continue;

            // 3. Walk from the landing to the target. A ship's stop is a water cell: the first step
            //    of this leg walks off it onto the land cell beside it (a start cell is never
            //    tested for openness, only the cells entered).
            baked_route::Request last = foot;
            last.start = land_start;
            leg3 = baked_route::find(last);
            if (!leg3.found) continue;
            if (sails) leg3.cells.insert(leg3.cells.begin(), leg2.cells.back());
        }

        const Cell stop = leg2.cells.back();
        const int total = leg1.steps() + leg2.steps() + leg3.steps();
        if(!improves(leg2.mountain_actions,total))continue;
        best_actions=leg2.mountain_actions;
        best_total = total;
        best.clear();
        std::wstring name = planning_vehicle_name(v.transportation_id, v.type, v.message_id);
        if (name.empty()) name = T(L"Vehicle");
        Phase p1;
        p1.movement_transportation_id=0;
        p1.cells = leg1.cells;
        Phase p2;
        p2.cells = leg2.cells;
        p2.transportation_id=v.transportation_id;
        p2.movement_transportation_id=v.transportation_id;
        if (!riding) {
            // These games board onto an airship deck; reaching the flight controls is manual.
            const bool deck = boarding_approach::manual_deck(static_cast<int>(game::current()), row->type);
            p2.vehicle_before = deck ? route_progress::VehicleAction::None :
                sails ? route_progress::VehicleAction::WalkOn : route_progress::VehicleAction::ConfirmBoard;
            const auto approach = leg1.cells.back();
            describe_boarding(p2, g, approach, vcell, name);
            if (sails) p2.cells.insert(p2.cells.begin(), approach);
        }
        Phase p3;
        p3.cells = leg3.cells;
        p3.action_before = T(row->type==9||row->type==10?L"dismount":L"land");
        p3.transportation_id = v.transportation_id;
        p3.movement_transportation_id=0;
        p3.action_cell = stop;
        p3.vehicle_before = sails ? route_progress::VehicleAction::WalkOff :
            ff6_airship(row->type) ?
                route_progress::VehicleAction::BackLand : route_progress::VehicleAction::ConfirmLand;
        if (sails) {
            int dx = land_start.x - stop.x, dy = land_start.y - stop.y;
            if (std::abs(dx) > 1) dx = dx > 0 ? -1 : 1;
            if (std::abs(dy) > 1) dy = dy > 0 ? -1 : 1;
            p3.vehicle_direction = dy < 0 ? 0 : dx > 0 ? 1 : dy > 0 ? 2 : 3;
            p3.action_before += L" " + T(direction_key(p3.vehicle_direction));
        }
        if (!riding) best.push_back(p1);
        best.push_back(p2);
        best.push_back(p3);
        // Preserve the exact owned flight rules and landing selected above.
        // A newer airborne origin can reuse this endpoint and the foot leg.
        if (riding && !takeoff_model && !walk.ignore_hazards && walk.transport_gates && moving_flight(row->id, row->type) &&
            g_route_snapshot && g_route_snapshot->submap==&sm && g_route_snapshot->goal.moving_flight_directions &&
            g_route_snapshot->goal.map_id==g_route_snapshot->map_id) {
            ride.cancelled={}; // the new owned job supplies its own epoch
            g_route_snapshot->flight_to_landing=std::move(ride);
        }
    }
    if (best.empty()) return false;
    phases = std::move(best);
    prepare_mountain_phases(sm,phases);
    return true;
}

// An observed sailing airship already owns its flying form through the native
// takeoff script. Keep the walk-on shore, takeoff and arrival as separate modes.
bool ff5_sailing_airship_route(const baked::Submap& sm, const baked::Grids& grid,
                              const baked_route::Request& from, const std::vector<Cell>& goals,
                              std::vector<Phase>& phases, const air_transitions::Rule* aerial)
{
    if (!game::is(game::Id::FF5) || !sm.world || !g_route_snapshot ||
        g_route_snapshot->goal.transportation_id > 0 || goals.empty()) return false;
    const bool aboard = from.vehicle_group > 0;
    const auto models = aboard ? std::vector<VehicleOnMap>{{nullptr, from.vehicle_type, from.transportation_id,
        {}, world_of_cell(sm, from.start)}} : planning_vehicles();
    int best_steps = INT_MAX;
    for (const auto& model : models) {
        if (planning_cancelled()) return false;
        if (!ff5_sailing_airship_flight(model.transportation_id)) continue;
        const auto* ship = baked::transport(model.transportation_id);
        if (!ship || ship->type != model.type) continue;
        auto sailing = from;
        sailing.start = cell_of(sm, model.pos, from.start.layer);
        sailing.transportation_id = ship->id;
        sailing.vehicle_group = ship->group;
        sailing.vehicle_type = ship->type;
        sailing.landing_group = ship->landing_group;
        const auto* aircraft = ff5_sailing_takeoff(sailing);
        if (!aircraft) continue;
        baked_route::Route approach;
        if (!aboard) {
            approach = vehicle_board_approach(from, grid, *ship, sailing.start);
            if (!approach.found) continue;
        }
        const auto flight = ff5_takeoff_request(std::move(sailing), *aircraft);
        const VehicleOnMap converted{nullptr, aircraft->type, aircraft->id, {}, model.pos};
        std::vector<Phase> tail;
        if (!boarding_route(sm, grid, flight, goals, tail, aerial, false, &converted) || tail.empty())
            continue;
        const int steps = phase_steps(tail) + (aboard ? 0 : approach.steps() + 1);
        if (steps >= best_steps) continue;
        best_steps = steps;
        phases.clear();
        if (!aboard) {
            Phase walk;
            walk.cells = std::move(approach.cells);
            walk.movement_transportation_id = 0;
            Phase board;
            board.cells = {walk.cells.back(), flight.start};
            board.transportation_id = board.movement_transportation_id = ship->id;
            board.vehicle_before = route_progress::VehicleAction::WalkOn;
            describe_boarding(board, grid, walk.cells.back(), flight.start,
                planning_vehicle_name(ship->id, ship->type, model.message_id));
            phases.push_back(std::move(walk));
            phases.push_back(std::move(board));
        }
        if (ship->id == kFf5DivingSailingAirship) {
            // Confirm opens Take off/Dive. Stop autowalk for the player's
            // choice while keeping the onward flight in the directions.
            if (aboard) {
                Phase menu;
                menu.cells = {flight.start};
                menu.transportation_id = menu.movement_transportation_id = ship->id;
                phases.push_back(std::move(menu));
            }
            phases.back().action_after = T(L"take off");
            phases.back().manual_after = true;
        } else {
            tail.front().vehicle_before = route_progress::VehicleAction::ConfirmBoard;
            tail.front().action_cell = flight.start;
            tail.front().action_before = T(L"take off");
        }
        if (aircraft->id == kFf5RonkaAirship && tail.size() > 1 &&
            tail.back().vehicle_before == route_progress::VehicleAction::ConfirmLand) {
            // The upgraded aircraft can also open Fly higher/Land on arrival.
            auto& before_landing = tail[tail.size() - 2];
            before_landing.action_after = std::move(tail.back().action_before);
            before_landing.manual_after = true;
            tail.back().vehicle_before = route_progress::VehicleAction::None;
        }
        phases.insert(phases.end(), std::make_move_iterator(tail.begin()), std::make_move_iterator(tail.end()));
    }
    return !phases.empty();
}

#include "world_vehicle_journey.inl"
#include "ff4_hovercraft_route.inl"

// A native mountain action skips closed cells. Keep it as a manual boundary,
// never a fictitious sequence of ordinary movement inputs. The following phase
// starts at the real far side; facing, costs, beacon and continuation share it.
void prepare_mountain_phases(const baked::Submap& sm,std::vector<Phase>& phases) {
    if(!sm.world||baked::game_number()!=3)return;
    if(std::none_of(phases.begin(),phases.end(),[](const Phase& phase){
        const int id=phase.movement_transportation_id<0?phase.transportation_id:phase.movement_transportation_id;
        return (id==10||id==11)&&phase.cells.size()>1;
    }))return; // other vehicles/foot routes do not allocate or copy phase data
    const auto& grid=baked::grids(sm);
    std::vector<Phase> prepared;bool changed=false;
    for(const auto& original:phases) {
        const int id=original.movement_transportation_id<0?original.transportation_id:original.movement_transportation_id;
        if((id!=10&&id!=11)||original.cells.size()<2){prepared.push_back(original);continue;}
        const auto* row=baked::transport(id);if(!row){prepared.push_back(original);continue;}
        baked_route::Request movement;movement.submap=&sm;movement.transportation_id=id;
        movement.vehicle_group=row->group;movement.vehicle_type=row->type;
        Phase segment=original;segment.cells={original.cells.front()};
        for(size_t i=1;i<original.cells.size();++i) {
            if(planning_cancelled())return;
            const auto from=original.cells[i-1],to=original.cells[i];
            if(baked_route::step_direction(from,to,sm.width,sm.height)>=0||from==to){segment.cells.push_back(to);continue;}
            const int direction=baked_route::direction_towards(from,to,sm.width,sm.height);
            const auto jump=baked_route::mountain_edge(movement,grid,from,direction);
            if(!jump||!(jump->to==to)){segment.cells.push_back(to);continue;}
            segment.action_after=TF(L"fly over the mountains {0}",{T(direction_key(direction))});
            segment.manual_after=true;segment.wait_for_npc=false;segment.arrival_direction=direction;
            segment.arrival_facing=TF(L"Face {0}",{T(direction_key(direction))});
            segment.manual_displacement_steps=jump->distance;
            prepared.push_back(std::move(segment));changed=true;
            segment=Phase{};segment.cells={to};segment.transportation_id=original.transportation_id;
            segment.movement_transportation_id=id;
        }
        // Only the final segment owns the original terminal interaction/facing.
        segment.action_after=original.action_after;segment.manual_after=original.manual_after;
        segment.native_interaction_prompt=original.native_interaction_prompt;
        segment.arrival_facing=original.arrival_facing;segment.arrival_direction=original.arrival_direction;
        segment.announce_arrival_facing=original.announce_arrival_facing;
        segment.manual_displacement_steps=original.manual_displacement_steps;
        segment.wait_for_npc=original.wait_for_npc;
        prepared.push_back(std::move(segment));
    }
    if(changed)phases=std::move(prepared);
}

int phase_steps(const std::vector<Phase>& phases) {
    int steps=0;
    for(const auto& phase:phases)steps+=route_progress::steps(phase);
    return steps;
}
bool may_shorten_with_vehicle(const baked_route::Request& walking,int steps,int boarding_destination = 0) {
    if(!g_route_snapshot || !g_route_snapshot->vehicle_shortcuts ||
       !walking.submap->world || walking.vehicle_group>0 || steps<15 ||
       g_route_snapshot->goal.transportation_id!=boarding_destination)return false;
    // Human policy: a nearby destination stays on foot when walking is legal.
    // This guard applies only after walking succeeds; required crossings and
    // guidance for a vehicle already being ridden use their existing planners.
    const auto& sm=*walking.submap;
    auto distance=[&](const Cell& a,const Cell& b) {
        const int dx=std::abs(a.x-b.x),dy=std::abs(a.y-b.y);
        return std::min(dx,sm.width-dx)+std::min(dy,sm.height-dy);
    };
    for(const auto& goal:walking.goals)if(distance(walking.start,goal)<15)return false;
    for(const auto& vehicle:g_route_snapshot->vehicles) {
        if(planning_cancelled())return false;
        const auto* row=baked::transport(vehicle.transportation_id);
        if(!row||row->id==boarding_destination||row->type==1||row->type==kTransportContent||ff4_airship(row->type))continue;
        const auto at=cell_of(sm,vehicle.pos,walking.start.layer);
        if(!baked::in_bounds(baked::grids(sm),at.x,at.y))continue;
        // Admissible geometry only: boarding from beside the model can be
        // instantaneous, and all intervening terrain is optimistically open.
        // This prunes provably unhelpful comparisons, never distant routes.
        const int approach=std::max(0,distance(walking.start,at)-1);
        for(const auto& goal:walking.goals)if(approach+distance(at,goal)<steps)return true;
    }
    return false;
}

} // namespace

void preload()
{
    if (g_load_started) return;
    g_load_started = true;
    if (!background::post([] {
        const double started = frame::now();
        data::prepare_game_json();
        field::prepare_entity_translations();
        g_blob = new std::string(data::game_file("maps"));
        g_loaded = !g_blob->empty() && baked::load(g_blob->data(), g_blob->size());
        if (g_loaded) {
            // Decode once here. All readers, including worker projections, then use
            // immutable tables; map transitions never allocate/decode whole grids.
            for (int i = 0; i < baked::submap_count(); ++i) (void)baked::grids(*baked::submap_at(i));
            prepare_floating_connections();
        }
        LOGF("[BakedMap] %s prepared on data worker: %d maps, %.1f ms, loaded=%d",
             game::key(), g_loaded ? baked::submap_count() : 0, (frame::now() - started) * 1000, g_loaded);
        g_prepared.store(true, std::memory_order_release);
    })) {
        LOGF("[BakedMap] cannot start data worker; navigation preparation unavailable");
        g_load_started = false;
    }
}
bool prepared() { return g_prepared.load(std::memory_order_acquire); }
bool available(void* map_handle) { return current_submap(map_handle) != nullptr; }

bool player_cell(void* map_handle, void* player, Cell& out)
{
    const baked::Submap* sm = current_submap(map_handle);
    if (g_route_snapshot) { out = cell_of(*sm, snapshot_position(), snapshot_layer()); return true; }
    if (!sm || !player) return false;
    void* tr = unity::transform(player);
    if (!tr) return false;
    out = cell_of(*sm, unity::local_position(tr), sm->world ? 1 : player_layer(player,*sm));
    return true;
}

bool cell_at(void* map_handle, Vec3 world, Cell& out)
{
    if(!std::isfinite(world.x)||!std::isfinite(world.y))return false;
    const baked::Submap* sm = current_submap(map_handle);
    if (!sm) return false;
    out = cell_of(*sm, world, 1);
    return out.x>=0 && out.y>=0 && out.x<sm->width && out.y<sm->height;
}

Vec3 world_of(void* map_handle, const Cell& cell)
{
    const baked::Submap* sm = current_submap(map_handle);
    return sm ? world_of_cell(*sm, cell) : Vec3{};
}

std::vector<Cell> goal_cells(void* map_handle, Vec3 target)
{
    const baked::Submap* sm = current_submap(map_handle);
    if (!sm) return {};
    return goals_for(*sm, cell_of(*sm, target, 1), TargetKind::Infer).cells;
}

static std::wstring describe_phases(const std::vector<Phase>& phases, bool full, const baked::Submap* map,
                                    int leg_limit = 0, PathInfo* readout = nullptr)
{
    const int width = map ? baked::wrap_width(*map) : 0;
    const int height = map ? baked::wrap_height(*map) : 0;
    const bool cardinal_guide = g_route_snapshot && g_route_snapshot->goal.prefer_cardinal;
    constexpr int stairs = -3;
    constexpr Cell boy_stairs[] = {{2,11,10}, {2,10,11}, {2,9,12}};
    std::vector<std::wstring> parts;
    std::vector<std::vector<baked_route::Leg>> movement;
    std::vector<bool> shore_steps;
    size_t total_legs = 0;
    int total_steps = 0;
    for (const Phase& p : phases) {
        if(planning_cancelled())return {};
        auto legs=current_directions::legs(p.cells,map?&baked::grids(*map):nullptr,width,height,&planning_cancelled);
        // The spoken board/land action already performs this one shore step.
        // Keep physical phase cells intact for native movement and route reuse.
        const bool shore_step = !p.action_before.empty() && p.action_cell && !p.cells.empty() &&
            *p.action_cell==p.cells.front() && !legs.empty() &&
            (p.vehicle_before==route_progress::VehicleAction::WalkOn || p.vehicle_before==route_progress::VehicleAction::WalkOff);
        if (shore_step) {
            if (--legs.front().count==0) legs.erase(legs.begin());
        }
        if (cardinal_guide) {
            std::vector<baked_route::Leg> controls;
            size_t edge = shore_step ? 1 : 0;
            for (const auto& leg : legs) {
                for (int i = 0; i < leg.count; ++i, ++edge) {
                    int input = leg.dir;
                    if (input >= 4) {
                        input = stairs;
                        // Down traverses these two diagonal tile edges in the
                        // boy's house. Keep the cells for native route following.
                        if (map && map->first_map_id == 60) {
                            for (size_t j = 0; j + 1 < std::size(boy_stairs); ++j) {
                                if (p.cells[edge] == boy_stairs[j] && p.cells[edge+1] == boy_stairs[j+1]) input = 2;
                            }
                        }
                    }
                    if (!controls.empty() && controls.back().dir == input) ++controls.back().count;
                    else controls.push_back({input, 1});
                }
            }
            legs = std::move(controls);
        }
        if (readout) shore_steps.push_back(shore_step);
        if(!p.precision.empty())legs.clear();
        total_legs += legs.size()+(!p.precision.empty()?p.precision.size()-1:0)+(p.manual_displacement_steps>0?1:0);
        movement.push_back(std::move(legs));
        total_steps += route_progress::steps(p);
    }
    // Only the short spoken summary is abbreviated after six direction runs.
    // Geometry, full directions and destination reachability remain complete.
    const size_t cap = leg_limit > 0 ? std::min(total_legs, static_cast<size_t>(leg_limit)) :
        !full && total_steps > kLongRouteSpeechThreshold ? kMaxSpokenLegs : total_legs;
    const bool chunked = readout && cap < total_legs;
    if (chunked) readout->readout_limited = true;
    bool observable = chunked;
    size_t spoken = 0;
    for (size_t pi = 0; pi < phases.size(); ++pi) {
        const Phase& p = phases[pi];
        if (chunked && spoken >= cap) break;
        if (!p.action_before.empty()) parts.push_back(p.action_before);
        size_t edges = readout && shore_steps[pi] ? 1 : 0;
        observable = observable && p.precision.empty() && p.action_before.empty() &&
            p.manual_displacement_steps == 0 && !p.cells.empty() &&
            (readout->readout_cells.empty() || readout->readout_cells.back() == p.cells.front());
        bool whole = true;
        if(!p.precision.empty())for(size_t i=1;i<p.precision.size();++i) {
            if(spoken>=cap){ if (chunked) whole = false; break; }
            const auto a=p.precision[i-1],b=p.precision[i];const int dx=b.x2-a.x2,dy=b.y2-a.y2;
            const int halves=std::max(std::abs(dx),std::abs(dy));
            const int dir=baked_route::step_direction({a.layer,0,0},{b.layer,(dx>0)-(dx<0),(dy>0)-(dy<0)});
            const auto amount=(halves&1)?text::num(halves/2)+L".5":text::num(halves/2);
            parts.push_back(amount+L" "+T(direction_key(dir)));++spoken;
        }
        for (const baked_route::Leg& leg : movement[pi]) {
            if (spoken >= cap) {
                whole = false;
                break;
            }
            if (leg.dir == stairs) parts.push_back(T(L"Take the stairs"));
            else if (leg.dir == current_directions::ride) parts.push_back(T(L"Ride the current"));
            else parts.push_back(text::num(leg.count) + L" " + T(direction_key(leg.dir)));
            if (leg.dir == current_directions::ride || leg.dir == stairs) observable = false;
            edges += leg.count;
            ++spoken;
        }
        if (observable && edges < p.cells.size())
            readout->readout_cells.insert(readout->readout_cells.end(),
                p.cells.begin() + (readout->readout_cells.empty() ? 0 : 1), p.cells.begin() + edges + 1);
        if (!whole) break;
        if(p.manual_displacement_steps>0) {
            if(spoken>=cap)break;
            ++spoken; // a manual mountain crossing is one concise route action
        }
        if (!p.action_after.empty()) {
            parts.push_back(p.action_after);
            observable = false; // native action still has to complete
        }
        if (!p.arrival_facing.empty() && (route_progress::at_interaction(phases, pi) ||
            ((p.announce_arrival_facing || cardinal_guide) && pi + 1 == phases.size()))) parts.push_back(p.arrival_facing);
    }
    if (readout && !observable) readout->readout_cells.clear();
    if (parts.empty()) return T(L"No movement needed");
    std::wstring out = text::join(parts, L", ");
    if (!readout && total_legs > spoken) out += L", " + TF(L"and {0} more", {text::num(static_cast<long long>(total_legs - spoken))});
    return out;
}

std::wstring describe(const std::vector<Phase>& phases, bool full)
{
    return describe_phases(phases,full,snapshot_submap());
}

static void apply_manual_readout(PathInfo& path, int limit, bool automatic, const baked::Submap* map)
{
    if (limit < 0 || (limit == 0 && !automatic) || !path.success || path.walk_phases.empty()) return;
    path.readout_limited = false;
    path.readout_cells.clear();
    // The legacy readout can summarize a long route. Keep its existing words
    // and use the exact spoken prefix for auto continuation when opted in.
    const auto chunk = describe_phases(path.walk_phases, limit > 0, map, limit, &path);
    if (limit > 0 && (path.readout_limited || path.description != path.full_description)) path.description = chunk;
}

void invalidate()
{
    if (g_cache) g_cache->submap = nullptr;
    invalidate_active();
    cancel_route_work();
    cancel_follow_work();
    cancel_quick_work();
    cancel_browse_route();
}

void discard_active_route()
{
    invalidate_active();
}

// --- across maps -----------------------------------------------------------------------------
namespace {

/// An exit or warp of a sub-map, as the cross-map graph sees it.
struct Edge {
    const baked::Object* object;
    int dest_map_id;
    int dest_point;
    bool warp;        // a script warp (step-on or examined), else a GotoMap exit
};

std::vector<Edge> edges_of(const baked::Grids& g, int map_id)
{
    std::vector<Edge> out;
    for (const baked::Object& o : g.objects) {
        // OnTheVehicle moves to the saved aircraft, not World PointIn1.
        // The exact reviewed flag is expanded by try_blackjack_journey;
        // no graph consumer may treat its fallback Narshe point as a landing.
        if(o.d&baked::kBlackjackSavedFlight)continue;
        if (o.type == baked::ObjType::GotoMap && o.a > 0) out.push_back(Edge{&o, o.a, o.b, false});
        else if (o.type == baked::ObjType::Warp && (o.a > 0 || o.a == -1)) out.push_back(Edge{&o, o.a == -1 ? map_id : o.a, o.b, true});
    }
    return out;
}

#include "floating_connections.inl"

/// The PointIn of a sub-map with this point id (the arrival cell of an exit), or null.
const baked::Object* point_in(const baked::Submap& sm, int point, map_state::Resolver& state)
{
    const auto& g = baked::grids(sm);
    const baked::Object* first = nullptr;
    for (const baked::Object& o : g.objects) {
        if (o.type != baked::ObjType::PointIn) continue;
        if (!state.active(sm, o)) continue;
        if (o.a == point) return &o;
        if (!first) first = &o;
    }
    return point <= 0 ? first : nullptr;
}

constexpr int kNarsheNorthMines = 18;
constexpr int kNarsheChaseArrival = 1;

bool narshe_chase_approach_pending(const map_state::Resolver& state)
{
    return baked::game_number() == 6 &&
        state.scenario_value(138) == 1 && state.scenario_value(207) == 1 &&
        state.scenario_value(211) == 1 && state.scenario_value(212) == 0 &&
        state.scenario_value(215) == 0 && state.scenario_value(216) == 0 &&
        state.scenario_value(297) == 0;
}

bool istory_current_arc(const baked::Submap& map, const baked::Object& object)
{
    return (map.first_map_id == 476 || map.first_map_id == 478) && baked::game_number() == 5 &&
        object.type == baked::ObjType::Warp && object.a == -1 && (object.d & baked::kAutomaticCurrent);
}

const baked::Object* istory_current(const baked::Submap& map, const MapGoal& goal)
{
    if (baked::game_number() != 5 || (map.first_map_id != 476 && map.first_map_id != 478) ||
        map.first_map_id != goal.map_id) return nullptr;
    const auto& grid = baked::grids(map);
    const auto found = grid.world_exits.find(goal.entity_id);
    if (found == grid.world_exits.end()) return nullptr;
    for (const auto index : found->second) {
        const auto& object = grid.objects[index];
        if (istory_current_arc(map,object) && object.contains(goal.cell.x,goal.cell.y) &&
            (goal.raw_name.empty() || baked::object_identifier(object) == goal.raw_name)) return &object;
    }
    return nullptr;
}

/// Distance from a flood to the nearest cell from which `o` is entered: the object's own
/// cells, or (a closed exit cell, a town tile) a neighbouring open cell plus one.
int distance_to_object(const baked_route::Request& request, const baked_route::Reach& reach, const baked::Object& o, int layer, bool world)
{
    int best = -1;
    if (!request.submap) return best;
    // An examined passage uses its native Confirm position, which can be the
    // control's own tile or a legal stance beside it.
    if(o.type==baked::ObjType::Warp && (o.d&255)!=1) {
        const auto approach=baked_route::goals_for(request,{o.layer,o.tx,o.ty},baked_route::GoalKind::Interact,&o);
        for(const auto& cell:approach.cells) {
            const int distance=reach.distance(cell);
            if(distance>=0&&(best<0||distance<best))best=distance;
        }
        return best;
    }
    const auto& grid=baked::grids(*request.submap);
    const int entry_mask=o.type==baked::ObjType::Warp&&(o.d&255)==1?(o.d>>8)&15:0;
    if(entry_mask) {
        // A shared flood can reach this terminal from another side. Only the
        // reviewed incoming heading selects this particular native landing.
        if((world&&!baked::world_exit(o))||o.tw!=1||o.th!=1)return -1;
        const Cell end{world?layer:o.layer,o.tx,o.ty};if(request.start==end)return -1;
        auto terminal=request;terminal.goals={end};terminal.goal_entry_mask=entry_mask;
        if(world)return baked_route::transition_distance(terminal,reach);
        return baked_route::transition_distance(terminal,reach,baked_route::GoalKind::Infer);
    }
    if (!world) {
        // A reachable neighbor only proves an indoor exit if its exact final
        // step obeys native terrain faces, just like the reconstructed route.
        // Ronka Level 5 has stairs with walkable tiles on their closed sides.
        auto terminal = request;
        terminal.goals.clear();
        terminal.allow_trap_goal = baked::is_trap(o) || baked::world_exit(o);
        const bool current = istory_current_arc(*request.submap,o);
        if (current) {
            terminal.goals_open = false;
            terminal.terminal_goal = true;
        }
        for (int y = o.ty; y < o.ty + o.th; ++y)
            for (int x = o.tx; x < o.tx + o.tw; ++x) {
                const Cell goal{o.layer,x,y};
                if (baked::in_bounds(grid,x,y) &&
                    (terminal.allow_trap_goal || !baked_route::trap_cell(request,grid,goal)))
                    terminal.goals.push_back(goal);
            }
        return baked_route::transition_distance(terminal,reach,current ? baked_route::GoalKind::Infer : baked_route::GoalKind::Transition);
    }
    for (int y = o.ty; y < o.ty + o.th; ++y) {
        for (int x = o.tx; x < o.tx + o.tw; ++x) {
            if (!baked::in_bounds(grid,x,y)) continue;
            const int l = layer;
            bool blocked = false;
            for (const Cell& c : request.blocked)
                if (c.x == x && c.y == y && (c.layer < 0 || c.layer == l)) { blocked = true; break; }
            if (blocked) continue; // A closed exit is enterable; a solid NPC/gate over it is not.
            int d = reach.distance(Cell{l, x, y});
            if (d < 0) {
                static const int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
                for (const auto& s : kSide) {
                    if (!baked_route::direction_allowed(request, Cell{l, x+s[0], y+s[1]}, Cell{l,x,y})) continue;
                    const int dn = reach.distance(Cell{l, x + s[0], y + s[1]});
                    if (dn >= 0 && (d < 0 || dn + 1 < d)) d = dn + 1;
                }
            }
            if (d >= 0 && (best < 0 || d < best)) best = d;
        }
    }
    return best;
}

baked_route::Request walk_request(const baked::Submap& sm, const Cell& start)
{
    baked_route::Request req;
    req.cancelled = &planning_cancelled;
    req.submap = &sm;
    if(g_route_snapshot)req.transitions=current_transitions(sm);
    if(g_route_snapshot)req.prefer_cardinal=g_route_snapshot->goal.prefer_cardinal;
    if(g_route_snapshot&&g_route_snapshot->submap==&sm)req.transport_rules=g_route_snapshot->transport_rules;
    if(!sm.world)req.transportation_id=g_route_snapshot&&g_route_snapshot->vehicle.valid?g_route_snapshot->vehicle.id:1;
    req.start = start;
    req.passages = game::flags().has_hidden_passages;
    if (sm.world) {
        req.auto_groups = planning_auto_groups();
        if (g_route_snapshot) apply_ff5_world_terrain(req, &g_route_snapshot->state);
    }
    return req;
}

constexpr int kMaxVisitedMaps = 400;

constexpr Cell kBaronChest{0,2,5};
constexpr Cell kBaronStair{0,2,6};
constexpr Cell kFabulBedroomDoor{0,5,7};

bool baron_stair_chest(const MapGoal& goal)
{
    return game::is(game::Id::FF4) && goal.map_id == 17 && goal.entity_id == 9 && goal.cell == kBaronChest;
}

bool fire_ship_room(int map)
{
    return (map >= 250 && map <= 271 && map != 267) || (map >= 634 && map <= 638);
}

bool occupied_return_door(const baked::Submap& room, const baked::Object& door, const Cell& entry)
{
    // The king's passage scene ends with control on this same GotoMap tile.
    if (game::is(game::Id::FF4) && room.first_map_id == 56 && entry == kFabulBedroomDoor)
        return door.type == baked::ObjType::GotoMap && door.entity_id() == 2 && door.a == 55 && door.b == 2 &&
            door.layer == entry.layer && door.contains(entry.x,entry.y);
    if (!game::is(game::Id::FF5) || !fire_ship_room(room.first_map_id) ||
        door.type != baked::ObjType::GotoMap || !fire_ship_room(door.a) ||
        door.layer != entry.layer || !door.contains(entry.x, entry.y)) return false;
    const auto& objects = baked::grids(room).objects;
    return std::any_of(objects.begin(), objects.end(), [&](const auto& object) {
        return object.type == baked::ObjType::PointIn && object.a > 0 && object.layer == entry.layer &&
               object.contains(entry.x, entry.y);
    });
}

constexpr Cell kSurgateBarrel{1,31,4};

bool surgate_barrel_goal(const MapGoal& goal)
{
    if (!game::is(game::Id::FF5) || goal.map_id != 160 || goal.cell != kSurgateBarrel) return false;
    return (goal.entity_id == 64 && (goal.raw_name.empty() || goal.raw_name == L"sc_e_0362")) ||
           (goal.entity_id == 67 && (goal.raw_name.empty() || goal.raw_name == L"sc_e_0362：開封後"));
}

bool return_door_plan(const ActiveRoute& route)
{
    if (route.phases.size() != 1) return false;
    const auto& cells = route.phases.front().cells;
    if (cells.size() != 3 || cells.front() != cells.back()) return false;
    if (game::is(game::Id::FF5) && fire_ship_room(route.map_id)) return true;
    if (game::is(game::Id::FF5) &&
        ((route.map_id == 246 && route.next_map_id == 247) || (route.map_id == 247 && route.next_map_id == 246)))
        return true;
    if (game::is(game::Id::FF4) && route.map_id == 56 && cells.front() == kFabulBedroomDoor &&
        (route.next_map_id == 55 || (!route.next_map_id && route.target == kFabulBedroomDoor))) return true;
    return game::is(game::Id::FF4) && route.map_id == 20 && route.goal_map_id == 17 &&
           route.next_map_id == 17 && route.target == kBaronChest && cells.front() == kBaronStair;
}

// Native arrivals can share the outgoing trigger. A return requires stepping
// onto it again, with both cardinal steps validated against the live route.
std::optional<Cell> return_door_step(baked_route::Request request, const Cell& entry, bool scripted_pad = false)
{
    request.goals = {entry};
    request.ignore_hazards = false;
    // The original Event can still be in the live trigger mask. Admit
    // only its explicitly selected return step, like other scripted exits.
    if (scripted_pad) request.allow_trap_goal = true;
    const auto& grid = baked::grids(*request.submap);
    std::array<Cell,8> away{}, back{};
    const auto exits = baked_route::successors(request, entry, away);
    for (size_t i = 0; i < exits; ++i) {
        const auto& at = away[i];
        if (at.layer != entry.layer || std::abs(at.x - entry.x) + std::abs(at.y - entry.y) != 1 ||
            baked_route::terminal_transition(request, grid, at)) continue;
        const auto count = baked_route::successors(request, at, back);
        if (std::find(back.begin(), back.begin() + count, entry) != back.begin() + count) return at;
    }
    return {};
}

bool meteorite_pad_reentry(const baked::Object& pad, const Cell& at)
{
    return pad.type == baked::ObjType::Warp && (pad.d & baked::kMeteoriteTransfer) &&
        at == Cell{pad.layer, pad.tx, pad.ty};
}

// Use the live World 1 model when it is loaded, or the ready saved Wind Drake
// position while inside a meteorite. A different world and a missing/disabled
// craft supply no projected landing range.
void add_meteorite_drake_reach(const baked::Submap& world, const baked_route::Request& request,
                               baked_route::Reach& reach)
{
    if (!reach.submap || !g_route_snapshot || !g_route_snapshot->vehicle_shortcuts) return;
    const auto& snapshot = *g_route_snapshot;
    constexpr int drake = 4;
    std::vector<VehicleOnMap> parked;
    if (snapshot.submap == &world) {
        for (const auto& vehicle : snapshot.vehicles)
            if (vehicle.transportation_id == drake) parked.push_back(vehicle);
    } else {
        for (const auto& saved : snapshot.saved_vehicles) {
            if (saved.map != 1 || saved.id != drake) continue;
            const Cell cell{1, static_cast<int>(saved.cell.x), static_cast<int>(saved.cell.y)};
            if (const auto* type = baked::transport(drake); type &&
                baked::in_bounds(baked::grids(world), cell.x, cell.y))
                parked.push_back({nullptr, type->type, drake, {}, world_of_cell(world, cell)});
        }
    }
    if (parked.size() != 1) return;
    const auto assisted = parked_vehicle_reach(request, reach, &parked);
    if (!assisted.submap || assisted.dist[0].size() != reach.dist[0].size()) return;
    for (size_t i = 0; i < reach.dist[0].size(); ++i) {
        if (planning_cancelled()) return;
        reach.dist[0][i] = std::min(reach.dist[0][i], assisted.dist[0][i]);
    }
}

} // namespace

std::wstring map_name_of(int map_id) {
    // Native map-name resolution is a separate owner continuation. The token is
    // replaced by worker formatting before any route is published or spoken.
    if (g_route_snapshot) return L"\uE000" + std::to_wstring(map_id) + L"\uE001";
    return resolve_map_name_by_id(map_id);
}

static int ronka_chest_sibling(const MapGoal& goal)
{
    if (goal.object_type != static_cast<int>(baked::ObjType::TreasureBox) ||
        !ronka_routes::chest_flag(goal.map_id, goal.entity_id) || !game::is(game::Id::FF5)) return 0;
    const int sibling = ronka_routes::other_copy(goal.map_id);
    for (const int map : {goal.map_id, sibling}) {
        const auto* room = baked::submap_by_map_id(map);
        if (!room) return 0;
        const auto& objects = baked::grids(*room).objects;
        if (std::none_of(objects.begin(), objects.end(), [&](const auto& object) {
            return object.type == baked::ObjType::TreasureBox && object.entity_id() == goal.entity_id &&
                object.layer == goal.cell.layer && object.tx == goal.cell.x && object.ty == goal.cell.y;
        })) return 0;
    }
    return sibling;
}

static bool ronka_crystal_contact(const MapGoal& goal)
{
    return ronka_routes::crystal_floor(goal.map_id) && goal.entity_id == ronka_routes::kCrystalEntrance &&
        goal.cell == ronka_routes::kCrystalContact;
}

static void protect_ronka_treasures(baked_route::Request& request, const MapGoal& goal)
{
    // This one-way scene eventually closes the dungeon. A route can enter it
    // only on an explicit request for this native entrance.
    if (ronka_routes::crystal_floor(request.submap->first_map_id) && game::is(game::Id::FF5) &&
        !ronka_crystal_contact(goal))
        request.blocked.push_back(ronka_routes::kCrystalContact);
}

static void protect_forest_treasures(baked_route::Request& request)
{
    // The fire changes the available treasure. Even a speculative gate-free
    // proof or a baked scene transfer must leave that decision to the player.
    const int map = request.submap->first_map_id;
    if (!g_route_snapshot) return;
    if (g_route_snapshot->protect_forest_chests && (map == 377 || map == 381))
        request.blocked.push_back({1,37,13});
    if (g_route_snapshot->forest_first_passage_closed && map == 377)
        request.blocked.push_back({1,33,33});
}

namespace {
// Ordinary indoor arrivals with the same obstacle policies have the same
// reach in a single snapshot. Share their work between sibling destinations
// and route proofs. Goal-specific geometry uses its own uncached search.
struct IndoorRouteFloods {
    using Key = std::tuple<int,int,int,int,bool,bool>;
    struct Entry {
        baked_route::Request request;
        baked_route::Reach reach;
        std::unordered_map<const baked::Object*,int> edge_distances;
    };
    const RouteSnapshot* owner = g_route_snapshot;
    std::map<Key,Entry> arrivals;
    std::map<std::pair<const baked::Submap*,int>,const baked::Object*> entry_points;
    std::map<const baked::Submap*,std::vector<Edge>> edges;
    std::set<std::tuple<const baked::Object*,bool,bool>> verified_first_exits;
    size_t cells = 0;
    bool distances_only = false;
    IndoorRouteFloods* parent;
    IndoorRouteFloods();
    ~IndoorRouteFloods();
    Entry* keep(const Key& key, const baked_route::Request& request, baked_route::Reach& reach) {
        const auto size = reach.dist[0].size() + reach.dist[1].size() + reach.dist[2].size();
        // Connected areas can include several full town floors. Bound the
        // cached 16-bit distance storage to 4 MiB per owned calculation.
        constexpr size_t max_cells=2*1024*1024;
        if (!reach.submap || planning_cancelled() || arrivals.size() >= 128 || size > max_cells - cells) return nullptr;
        cells += size;
        return &arrivals.emplace(key, Entry{request,std::move(reach),{}}).first->second;
    }
};
thread_local IndoorRouteFloods* g_indoor_floods = nullptr;
IndoorRouteFloods::IndoorRouteFloods() : parent(std::exchange(g_indoor_floods,this)) {}
IndoorRouteFloods::~IndoorRouteFloods() { g_indoor_floods = parent; }
}

CrossLeg find_across(void* map_handle, void* player, const MapGoal& goal, bool with_gates, bool allow_traps, bool with_npcs, bool with_remote_npcs,
    const std::vector<const baked::Object*>* world_targets, std::vector<int>* distances,const baked_route::Reach* current_world_reach,
    bool to_world_departure)
{
    CrossLeg out;
    const baked::Submap* here = current_submap(map_handle);
    const baked::Submap* there = baked::submap_by_map_id(goal.map_id);
    if (!here || !there || (!player && !g_route_snapshot)) return out;
    const bool strict=goal.avoid_other_events;
    if(strict&&(here->world||there->world||goal.allow_world_transit))return out;
    const bool batch=world_targets&&distances;
    if(batch&&(!here->world||here!=there||world_targets->size()>512))return out;
    const bool stair_chest = !batch && baron_stair_chest(goal);
    const int sibling = batch ? 0 : ronka_chest_sibling(goal);
    const bool crystal_contact = !batch && game::is(game::Id::FF5) && ronka_crystal_contact(goal);
    auto* indoor = g_route_snapshot && g_indoor_floods && g_indoor_floods->owner == g_route_snapshot &&
        !g_route_snapshot->projected_origin && !here->world && !there->world && !strict &&
        !goal.allow_world_transit && !to_world_departure && !stair_chest && !crystal_contact
        ? g_indoor_floods : nullptr;
    const auto* target_vehicle=baked::transport(goal.transportation_id);
    const bool parked_airship_goal=there->world&&target_vehicle&&ff4_airship(target_vehicle->type);
    std::vector<int> target_traps;
    if(batch){distances->assign(world_targets->size(),-1);target_traps.assign(world_targets->size(),INT_MAX);}
    return hooks::guarded_r("BakedNav.FindAcross", out, [&] {
        Cell start;
        if (!player_cell(map_handle, player, start)) return out;
        const baked::Grids& gh = baked::grids(*here);
        if (!baked::in_bounds(gh, start.x, start.y)) return out;
        // The live obstacles of this map (only this map has live state): a story gate closes
        // the cells it stands on, and an exit it stands on is sealed (Kashuan Keep's door).
        const Blockers live = live_blockers(*here, gh, {});
        const bool projected=g_route_snapshot&&g_route_snapshot->projected_origin&&!here->world;
        // A world journey can prove an indoor continuation before that room
        // loads. Its initializer projection replaces live observations, which
        // correctly contain no actors for the unloaded room. Keep the same
        // gates, chests, selectors and NPC policy as ordinary later floors.
        baked_route::Request projected_gates;
        if(projected) {
            projected_gates=walk_request(*here,start);
            map_state::add_obstacles(g_route_snapshot->state,*here,projected_gates,true,true,false);
        }
        const auto apply_origin=[&](baked_route::Request& request) {
            if(projected) {
                map_state::add_obstacles(g_route_snapshot->state,*here,request,with_gates,false,with_npcs);
                return;
            }
            request.blocked=live.hard(with_gates,true,with_npcs);
            live.apply_transport(request,with_gates);
            if(with_gates)request.directional=live.directional;
            request.live_hazards=request.live_traps=true;
            request.hazards=live.triggers;request.traps=live.traps;
        };
        const bool shared_world1=g_route_snapshot&&game::is(game::Id::FF3)&&here->world&&
            planning_map_id()==1&&there==here&&gh.entity_index_prepared;
        // On foot, a return to already reachable world terrain cannot improve
        // the first world leg. Preserve vehicle and cross-world planning.
        const auto world_vehicle=here->world?planning_vehicle():VehicleState{};
        const bool ff6_foot_world=g_route_snapshot&&game::is(game::Id::FF6)&&here->world&&
            (!there->world||there==here)&&gh.entity_index_prepared&&
            (!world_vehicle.valid||world_vehicle.type==1)&&
            (!g_route_snapshot->vehicle_shortcuts||g_route_snapshot->vehicles.empty())&&
            !g_route_snapshot->projected_origin&&!g_route_snapshot->anticipated_release;
        const bool bound_world_returns=shared_world1||ff6_foot_world;
        // Retry changes later-floor NPC policy, not copied flags/initializers.
        // Share this worker-owned resolver's pure projection caches within the
        // same world1 request instead of decoding every visited room twice.
        std::optional<map_state::Resolver> copied_state;
        if(!bound_world_returns&&!indoor)copied_state.emplace(planning_state());
        auto& state=(bound_world_returns||indoor)?g_route_snapshot->state:*copied_state;
        const bool drakenvale_switch = !batch && game::is(game::Id::FF5) &&
            goal.map_id == kDrakenvaleSwitchCave && goal.cell == kDrakenvaleSwitch &&
            (goal.entity_id == -1 || goal.entity_id == 6) && state.scenario_value(kDrakenvalePassageFlag) == 0;
        const bool drakenvale_lower_chest = !batch && game::is(game::Id::FF5) &&
            goal.map_id == kDrakenvaleLowerCave && goal.cell == Cell{1,8,9} &&
            (goal.entity_id == -1 || goal.entity_id == 7);
        auto sealed = [&](const baked::Object& o) {
            // A manual ladder/jump is used from its legal approach, never by
            // entering its solid actor tile. The flood/goals already retain
            // every gate on those approaches. Only step-on entries can be
            // sealed by a gate occupying the entry itself.
            if(o.type==baked::ObjType::Warp&&(o.d&255)!=1)return false;
            if(with_gates&&projected) {
                for(const Cell& c:projected_gates.blocked)
                    if((c.layer<0||here->world||c.layer==o.layer)&&o.contains(c.x,c.y))return true;
                const Cell at{here->world?1:o.layer,o.tx,o.ty};
                if(baked_route::transport_rule_at(projected_gates,gh,at,baked_route::TransportRules::Gate))return true;
            }
            if (with_gates) for (const Cell& c : live.gates)
                if ((c.layer<0||here->world||c.layer==o.layer)&&o.contains(c.x, c.y)) return true;
            return false;
        };

        const auto* current_goal = istory_current(*there,goal);
        // The goal's cells on its own map.
        std::vector<Cell> goal_cells = goal.cells;
        if (goal_cells.empty()) {
            const baked::Grids& gt = baked::grids(*there);
            Cell gc = goal.cell;
            if (goal.examine) {
                static const int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
                for (const auto& s : kSide) {
                    Cell c{gc.layer, gc.x + s[0], gc.y + s[1]};
                    if (baked::in_bounds(gt, c.x, c.y)) goal_cells.push_back(c);
                }
            }
            if (goal_cells.empty()) goal_cells.push_back(gc);
            if (there->world)
                for (Cell& c : goal_cells) c.layer = 1;
        }

        // Dijkstra over (sub-map, arrival cell): the whole map is flooded from the arrival once.
        struct State {
            int submap; Cell at; int cost; int parent; const baked::Object* via; int via_dest; int traps;
        };
        std::vector<State> states;
        std::vector<int> order;   // indices sorted by cost on each pop (small graphs)
        states.push_back(State{baked::submap_index(here), start, 0, -1, nullptr, 0, 0});
        std::vector<bool> done;
        int goal_state = -1;
        int goal_steps = 0;
        int visited = 0;
        bool visited_goal_map = false;
        // Only the initial world flood can dominate a later return:
        // it has no extra used transitions/traps and therefore retains every
        // continuation available to that later arrival. Do not compare two
        // later histories or discard a newly reached land pocket (Maze exit).
        baked_route::Reach initial_world_reach;
        const bool cache_origin=bound_world_returns&&!g_route_snapshot->projected_origin&&
            !g_route_snapshot->anticipated_release&&g_route_snapshot->vehicles.size()<=32&&g_route_snapshot->auto_groups.size()<=32;
        // Ignoring later-floor gates cannot alter a current floor with no gate
        // facts at all. Normalize only these proved-identical source policies;
        // an actual gate/directional mask or NPC keeps its separate key.
        const bool source_gates=with_gates&&live.has_gates();
        const bool source_npcs=with_npcs&&(!live.fixed_npcs.empty()||!live.moving_npcs.empty());
        const auto origin_key=cache_origin?world_origin_key(*g_route_snapshot,source_gates,source_npcs):WorldOriginKey{};
        std::shared_ptr<const baked_route::Reach> cached_origin;
        if(cache_origin)for(const auto& entry:g_route_snapshot->world_origins)
            if(entry.key==origin_key){cached_origin=entry.reach;break;}
        while (visited < kMaxVisitedMaps) {
            if (planning_cancelled()) return out;
            // pop the cheapest unfinished state
            int best = -1;
            for (size_t i = 0; i < states.size(); ++i) {
                if (i < done.size() && done[i]) continue;
                if (best < 0 || states[i].traps < states[static_cast<size_t>(best)].traps ||
                    (states[i].traps == states[static_cast<size_t>(best)].traps && states[i].cost < states[static_cast<size_t>(best)].cost)) best = static_cast<int>(i);
            }
            if (best < 0) break;
            if (done.size() < states.size()) done.resize(states.size(), false);
            done[static_cast<size_t>(best)] = true;
            ++visited;out.visited_maps=visited;
            const State cur = states[static_cast<size_t>(best)];
            const baked::Submap* sm = baked::submap_at(cur.submap);
            if (!sm) continue;
            visited_goal_map |= sm == there;
            if (to_world_departure && sm->world) {
                // The first real arrival is enough. Vehicle placement and
                // gate state are checked again after it becomes the origin.
                if (!there->world || sm == there) { goal_state = best; goal_steps = cur.cost; break; }
                continue;
            }
            if(bound_world_returns&&best>0&&sm==here&&initial_world_reach.submap) {
                const int previous=initial_world_reach.distance(cur.at);
                if(previous>=0&&previous<=cur.cost)continue;
            }
            const baked::Grids& g = baked::grids(*sm);
            const IndoorRouteFloods::Key indoor_key{cur.submap,cur.at.layer,cur.at.x,cur.at.y,
                                                    with_gates,sm==here?with_npcs:with_remote_npcs};
            IndoorRouteFloods::Entry* indoor_entry = nullptr;
            if (indoor) {
                const auto cached = indoor->arrivals.find(indoor_key);
                if (cached != indoor->arrivals.end()) indoor_entry = &cached->second;
            }
            auto fresh_request = indoor_entry ? baked_route::Request{} : walk_request(*sm, cur.at);
            auto& req = indoor_entry ? indoor_entry->request : fresh_request;
            if (!indoor_entry) {
                if (sm == here) apply_origin(req);
                else map_state::add_obstacles(state, *sm, req, with_gates, false, with_remote_npcs);
                protect_ronka_treasures(req, goal);
                protect_forest_treasures(req);
                // Keep destinations behind a visible event available; warn on the actual leg.
                req.ignore_hazards = !strict;
                req.avoid_automatic = strict;
            }
            if (crystal_contact && ronka_routes::crystal_floor(sm->first_map_id)) {
                req.goals = {ronka_routes::kCrystalContact};
                req.terminal_goal = true;
            }
            if(strict) {
                // Flood through no unselected event. Reviewed transitions are
                // terminal goals: their actual landing is a separate graph
                // state, never a fictitious walk through a conveyor/reset pad.
                for(const auto& edge:edges_of(g,sm==here?planning_map_id():sm->first_map_id)) {
                    const auto& object=*edge.object;
                    if((baked::is_trap(object)&&!allow_traps)||!state.active(*sm,object)||state.consumed(*sm,object))continue;
                    if(object.type==baked::ObjType::GotoMap||(object.type==baked::ObjType::Warp&&(object.d&255)==1))
                        for(int y=object.ty;y<object.ty+object.th;++y)for(int x=object.tx;x<object.tx+object.tw;++x)
                            req.goals.push_back({object.layer,x,y});
                }
                if(sm==there)req.goals.insert(req.goals.end(),goal_cells.begin(),goal_cells.end());
                req.allow_trap_goal=true;
            }
            const auto* borrowed=current_world_reach?current_world_reach:cached_origin.get();
            const bool reused_origin=bound_world_returns&&best==0&&borrowed&&borrowed->submap==here;
            baked_route::Reach fresh = indoor_entry ? baked_route::Reach{} :
                reused_origin ? *borrowed : baked_route::flood(req);
            if(best==0&&sm->world&&!reused_origin) {
                // A world destination can require entering a dungeon and
                // returning to another land pocket (Crystal Tower beyond the
                // Ancients' Maze). The first graph edge needs the same legal
                // owned aircraft landing/boarding coverage as a local exit.
                const auto vehicle=planning_vehicle();const auto* model=vehicle.valid?baked::transport(vehicle.id):nullptr;
                // Ships and black chocobos in the other games need the same
                // riding/landing reach as their successful local entrance
                // plans. A foot flood seeded in open sea cannot find a town.
                const bool leave_current=model&&(model->type==3||model->type==7||model->type==8||
                    model->type==kTransportShip||model->type==10||
                    (game::is(game::Id::FF3)&&model->type==9));
                if(model&&model->type==kTransportSubmarine) {
                    // Scripted underwater entrances are reached aboard. A
                    // walking flood (or a voluntary landing search) cannot
                    // prove that first leg. Keep the exact riding selectors
                    // for its terminal edge and let reconstruction validate
                    // the native submarine entry/disembark action.
                    world_mode(req);req.goals_open=false;live.apply_transport(req,with_gates);
                    fresh=baked_route::flood(req);
                } else if(model&&baked_route::native_ground_entry(model->type)&&model->type!=5) {
                    // Boko and Magitek enter native ground doors while riding.
                    // Use their actual movement mask, not an assumed foot leg.
                    auto ride=req;world_mode(ride);live.apply_transport(ride,with_gates);
                    fresh=baked_route::flood(ride);
                } else if(leave_current) {
                    auto ride=req;world_mode(ride);live.apply_transport(ride,with_gates);
                    fresh=land_after_ride(ride,baked_route::flood(ride));
                    if(game::is(game::Id::FF3)&&g_route_snapshot&&g_route_snapshot->vehicle_shortcuts&&fresh.submap) {
                        auto foot=req;foot.transportation_id=0;
                        const auto parked=parked_vehicle_reach(foot,fresh);
                        if(parked.submap)for(size_t i=0;i<fresh.dist[0].size()&&i<parked.dist[0].size();++i) {
                            if(planning_cancelled())return out;
                            fresh.dist[0][i]=std::min(fresh.dist[0][i],parked.dist[0][i]);
                        }
                    }
                } else if((!vehicle.valid||(model&&model->type==1))&&g_route_snapshot&&g_route_snapshot->vehicle_shortcuts) {
                    const auto parked=parked_vehicle_reach(req,fresh);
                    // Assistance adds legal landfalls; it must never discard
                    // ordinary walking when no parked craft is usable.
                    if(parked.submap&&fresh.submap)for(size_t i=0;i<fresh.dist[0].size()&&i<parked.dist[0].size();++i) {
                        if(planning_cancelled())return out;
                        fresh.dist[0][i]=std::min(fresh.dist[0][i],parked.dist[0][i]);
                    }
                }
            }
            if (cur.parent >= 0 && sm->world && sm->first_map_id == 1 && game::is(game::Id::FF5) &&
                state.scenario_value(74) == 0 && cur.via && cur.via->type == baked::ObjType::GotoMap) {
                const auto* exit_room = baked::submap_at(states[static_cast<size_t>(cur.parent)].submap);
                if (exit_room && (exit_room->first_map_id == 244 || exit_room->first_map_id == 249))
                    add_meteorite_drake_reach(*sm, req, fresh);
            }
            if (indoor && !indoor_entry) indoor_entry = indoor->keep(indoor_key,req,fresh);
            const auto& reach = indoor_entry ? indoor_entry->reach : fresh;
            if(bound_world_returns&&best==0) {
                initial_world_reach=reach;
                // Traps and remote-NPC retry change graph edges/later floors,
                // never this identical current-floor flood. Keep one bounded
                // copy per exact observation/policy for the whole request.
                if(cache_origin&&!reused_origin&&!planning_cancelled()&&reach.submap==here) {
                    auto& entries=g_route_snapshot->world_origins;
                    if(entries.size()==4)entries.erase(entries.begin());
                    entries.push_back({origin_key,std::make_shared<const baked_route::Reach>(reach)});
                }
            }

            if(batch&&sm==here)for(size_t index=0;index<world_targets->size();++index) {
                if(planning_cancelled())return out;
                const auto* object=(*world_targets)[index];if(!object||sealed(*object)||!state.active(*sm,*object))continue;
                const int d=distance_to_object(req,reach,*object,cur.at.layer,true);if(d<0)continue;
                if(cur.traps<target_traps[index]||(cur.traps==target_traps[index]&&
                    ((*distances)[index]<0||cur.cost+d<(*distances)[index]))) {
                    target_traps[index]=cur.traps;(*distances)[index]=cur.cost+d;
                }
            }
            if (!to_world_departure && stair_chest && sm == there && cur.at == kBaronStair) {
                // The chest's only usable side is occupied by a floor exit.
                // Accept the native arrival there, never a walked approach.
                goal_state = best;
                goal_steps = cur.cost;
                break;
            }
            const bool on_goal_floor = sm == there || (sibling && sm->first_map_id == sibling) ||
                (crystal_contact && ronka_routes::crystal_floor(sm->first_map_id));
            if (!to_world_departure && !batch && on_goal_floor && current_goal) {
                // Adjacency across a waterfall face is not a valid approach.
                const int distance = state.active(*sm,*current_goal) && !state.consumed(*sm,*current_goal) ?
                    distance_to_object(req,reach,*current_goal,cur.at.layer,false) : -1;
                if (distance >= 0) {
                    goal_state = best;
                    goal_steps = cur.cost + distance;
                    break;
                }
            } else if (!to_world_departure && !batch && on_goal_floor && !stair_chest) {
                int d = -1;
                for (const Cell& c : goal_cells) {
                    int dc = reach.distance(c);
                    if (dc < 0 && !goal.examine && !parked_airship_goal && !crystal_contact) {
                        // a closed goal cell (a chest, a switch): from beside it
                        static const int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};
                        for (const auto& s : kSide) {
                            const Cell adjacent{c.layer, c.x + s[0], c.y + s[1]};
                            // On worlds with directional ground faces, a
                            // nearby landing cannot prove the final step into
                            // a closed entrance. Let the cave-route search
                            // continue until it reaches the open side.
                            if (sm->world && sm->collision_off[1] &&
                                !baked_route::direction_allowed(req, adjacent, c)) continue;
                            const int dn = reach.distance(adjacent);
                            if (dn >= 0 && (dc < 0 || dn + 1 < dc)) dc = dn + 1;
                        }
                    }
                    if (dc >= 0 && (d < 0 || dc < d)) d = dc;
                }
                const int precise=precision_goal_distance(req,reach,goal_cells);
                if(precise>=0&&(d<0||precise<d))d=precise;
                if (d >= 0) {
                    goal_state = best;
                    goal_steps = cur.cost + d;
                    break;
                }
            }
            std::vector<Edge> fresh_edges;
            const auto* edges = &fresh_edges;
            const int edge_map = sm == here ? planning_map_id() : sm->first_map_id;
            if (indoor) {
                if (const auto existing=indoor->edges.find(sm); existing!=indoor->edges.end()) {
                    edges = &existing->second;
                } else if (indoor->edges.size()<128) {
                    edges = &indoor->edges.emplace(sm,edges_of(g,edge_map)).first->second;
                }
            }
            if (edges == &fresh_edges) fresh_edges = edges_of(g,edge_map);
            for (const Edge& e : *edges) {
                // A player already on the contact can have flood distance
                // zero even when entering it is blocked. Exclude the scene edge too.
                if (g_route_snapshot && g_route_snapshot->protect_forest_chests && sm->first_map_id == 377 &&
                    e.object->entity_id() == 41 && e.object->tx == 37 && e.object->ty == 13) continue;
                if (e.dest_map_id == ronka_routes::kCrystalChamber &&
                    ronka_routes::crystal_floor(sm->first_map_id) && !crystal_contact && game::is(game::Id::FF5)) continue;
                // From the entry ledge, the scripted fall reaches the lower
                // cave. Its normal west stairs return on the switch side.
                // These two edges can be re-used after the player backtracks.
                // The search still disallows using one pit twice in a plan.
                const bool drakenvale_stairs = drakenvale_switch && sm->first_map_id == kDrakenvaleLowerCave &&
                    e.object->type == baked::ObjType::GotoMap && e.object->entity_id() == 1 &&
                    e.object->tx == 2 && e.object->ty == 8 && e.dest_map_id == kDrakenvaleSwitchCave && e.dest_point == 2;
                if (!batch && !drakenvale_stairs && g_pending && g_pending->goal.map_id == goal.map_id &&
                    g_pending->goal.cell == goal.cell && g_pending->goal.entity_id == goal.entity_id &&g_pending->goal.raw_name==goal.raw_name) {
                    bool repeated = g_pending->completed_transitions.size() >= static_cast<size_t>(kMaxVisitedMaps);
                    for (const auto& used : g_pending->completed_transitions)
                        repeated |= used.map_id == sm->first_map_id && used.entity_id == e.object->entity_id() &&
                            used.x == e.object->tx && used.y == e.object->ty &&
                            baked::submap_by_map_id(used.destination) == baked::submap_by_map_id(e.dest_map_id);
                    if (repeated) { out.transition_repeat_blocked = true; continue; }
                }
                const bool trap = baked::is_trap(*e.object);
                if (trap && !allow_traps) continue;
                if (trap) {
                    bool repeated = false;
                    for (int parent = best; parent >= 0; parent = states[static_cast<size_t>(parent)].parent)
                        repeated |= states[static_cast<size_t>(parent)].via == e.object;
                    const bool drakenvale_drop = (drakenvale_switch || drakenvale_lower_chest) &&
                        sm->first_map_id == kDrakenvaleSwitchCave &&
                        e.object->entity_id() == 7 && e.object->tx == 13 && e.object->ty == 4 &&
                        e.dest_map_id == kDrakenvaleLowerCave && e.dest_point == 2;
                    if (!batch && !drakenvale_drop && g_pending && g_pending->goal.map_id == goal.map_id &&
                        g_pending->goal.cell == goal.cell) {
                        repeated |= g_pending->completed_traps.size() >= static_cast<size_t>(kMaxVisitedMaps);
                        for (const auto& used : g_pending->completed_traps)
                            repeated |= used.map_id == sm->first_map_id && used.entity_id == e.object->entity_id() &&
                                used.x == e.object->tx && used.y == e.object->ty;
                    }
                    if (repeated) { out.trap_repeat_blocked = true; continue; }
                }
                if (!state.active(*sm, *e.object)||state.consumed(*sm,*e.object)) continue;
                const baked::Submap* dest = baked::submap_by_map_id(e.dest_map_id);
                if (!dest) continue;
                // Indoor floor navigation never walks an entire world as a
                // speculative detour. That was both inconsistent with remote
                // discovery and hundreds of redundant floods for a local gate.
                if(!here->world&&!there->world&&dest->world&&!goal.allow_world_transit)continue;
                if (sm == here && sealed(*e.object)) continue;
                const bool pad_reentry = meteorite_pad_reentry(*e.object, cur.at);
                const bool reenter = (stair_chest && sm->first_map_id == 20 && e.object->entity_id() == 3 &&
                    e.dest_map_id == 17 && e.dest_point == 3 && cur.at == kBaronStair) ||
                    occupied_return_door(*sm, *e.object, cur.at) || pad_reentry;
                const auto measure = [&] {
                    return reenter ? (return_door_step(req, cur.at, pad_reentry) ? 2 : -1) :
                        distance_to_object(req, reach, *e.object, cur.at.layer, sm->world);
                };
                int d;
                if (indoor_entry && indoor_entry->edge_distances.size() < 128) {
                    auto [cached,inserted]=indoor_entry->edge_distances.try_emplace(e.object);
                    if (inserted) cached->second=measure();
                    d=cached->second;
                } else d=measure();
                if (d < 0) continue;
                const baked::Object* arrival;
                if (indoor && indoor->entry_points.size() < 512) {
                    auto [cached,inserted]=indoor->entry_points.try_emplace({dest,e.dest_point},nullptr);
                    if (inserted) cached->second=point_in(*dest,e.dest_point,state);
                    arrival=cached->second;
                } else arrival=point_in(*dest,e.dest_point,state);
                if (!arrival) continue;
                Cell at{arrival->layer, arrival->tx, arrival->ty};
                if (dest->world) at.layer = 1;
                const int cost = cur.cost + d + 1;
                const int traps = cur.traps + (trap ? 1 : 0);
                // A complete static over-approximation proves every possible
                // return from this interior already costs at least as much as
                // the initial legal world reach. Preserve all multi-pocket
                // connections whenever any return remains outside that reach.
                if(bound_world_returns&&sm==here&&!dest->world&&
                   floating_connection_dominated(*dest,*there,initial_world_reach,cost))continue;
                // Keep the cheapest arrival with the same room, pose and crossing state.
                bool known = false;
                for (size_t i = 0; i < states.size(); ++i) {
                    if (states[i].submap == baked::submap_index(dest) && states[i].at == at) {
                        known = true;
                        if ((traps < states[i].traps || (traps == states[i].traps && cost < states[i].cost)) && !(i < done.size() && done[i])) {
                            states[i].cost = cost;
                            states[i].parent = best;
                            states[i].via = e.object;
                            states[i].via_dest = e.dest_map_id;
                            states[i].traps = traps;
                        }
                        break;
                    }
                }
                if (!known) states.push_back(State{baked::submap_index(dest), at, cost, best, e.object, e.dest_map_id, traps});
            }
        }
        if(batch) {
            out.incomplete=visited>=kMaxVisitedMaps&&(done.size()<states.size()||std::any_of(done.begin(),done.end(),[](bool value){return !value;}));
            // Match selected routing's one conservative later-floor NPC retry,
            // once for the whole batch rather than one full graph per UI row.
            if(!out.incomplete&&with_remote_npcs&&std::find(distances->begin(),distances->end(),-1)!=distances->end()) {
                std::vector<int> retry;
                const auto second=find_across(map_handle,player,goal,with_gates,allow_traps,with_npcs,false,world_targets,&retry,
                    bound_world_returns?&initial_world_reach:nullptr);
                for(size_t i=0;i<retry.size();++i)if((*distances)[i]<0)(*distances)[i]=retry[i];
                out.incomplete=second.incomplete;
            }
            out.found=std::any_of(distances->begin(),distances->end(),[](int value){return value>=0;});return out;
        }
        if (goal_state < 0) {
            out.incomplete = visited >= kMaxVisitedMaps &&
                (done.size() < states.size() || std::any_of(done.begin(), done.end(), [](bool finished) { return !finished; }));
            // A later-floor NPC is a possible interaction stop, not proof that
            // its whole floor is unreachable. Issue only this floor's legal
            // leg; entry recaptures native actors and the existing NPC approach
            // stops at the real blocker. Keep current NPCs, gates, terrain,
            // trap policy and transition history. One bounded retry only.
            if(!out.incomplete&&with_remote_npcs && !to_world_departure) {
                auto retry=find_across(map_handle,player,goal,with_gates,allow_traps,with_npcs,false,nullptr,nullptr,
                    bound_world_returns?&initial_world_reach:nullptr);
                retry.exhausted_before_goal_map &= !visited_goal_map;
                return retry;
            }
            out.exhausted_before_goal_map = !out.incomplete && !visited_goal_map && !planning_cancelled();
            return out;
        }
        out.requires_trap = states[static_cast<size_t>(goal_state)].traps > 0;

        // Walk back to the first hop taken from the start state.
        int first = goal_state;
        while (first >= 0 && states[static_cast<size_t>(first)].parent > 0) first = states[static_cast<size_t>(first)].parent;
        const auto first_exit_key=std::tuple{states[static_cast<size_t>(first)].via,with_gates,with_npcs};
        if (indoor && indoor->distances_only && goal_state != 0 && indoor->verified_first_exits.contains(first_exit_key)) {
            // The same exact first contact was already reconstructed in this
            // observation. Exit grouping needs only the total proved distance.
            out.steps_total=goal_steps;
            out.found=true;
            return out;
        }
        std::vector<Phase> phases;
        baked_route::Request req = walk_request(*here, start);
        req.avoid_automatic = strict;
        if (goal_state == 0) {
            // On this map: route to the goal itself.
            req.goals = goal_cells;
            req.terminal_goal = crystal_contact || current_goal;
            if (current_goal) req.goals_open = false;
            if (!goal.examine && goal.cells.empty()) {
                std::vector<Cell> around = goals_for(*here, goal.cell, TargetKind::Infer).cells;
                req.goals.insert(req.goals.end(), around.begin(), around.end());
            }
            apply_origin(req);
            protect_ronka_treasures(req, goal);
            protect_forest_treasures(req);
            req.allow_trap_goal = current_goal || std::any_of(gh.objects.begin(), gh.objects.end(), [&](const auto& object) {
                return baked::is_trap(object) && object.contains(goal.cell.x, goal.cell.y);
            });
            baked_route::Route route;
            if(here->world) {
                auto movement=req;world_mode(movement);live.apply_transport(movement,with_gates);
                if(game::is(game::Id::FF4)&&movement.vehicle_group==0)route=baked_route::find(movement);
                if(!route.found&&vehicle_journey_route(*here,gh,movement,req.goals,phases)) {
                    out.on_this_map=true;out.phases=phases;out.description=describe(phases);
                    for(const auto& phase:phases)out.cells.insert(out.cells.end(),phase.cells.begin(),phase.cells.end());
                    out.steps_here=phase_steps(phases);out.steps_total=goal_steps;out.found=true;return out;
                }
            }
            if(!route.found)route=baked_route::find(req);
            if(!route.found&&precision_route(req,phases)) {
                annotate_facing(phases.back(),goals_for(*here,goal.cell,TargetKind::Infer));
                out.on_this_map=true;out.phases=phases;out.description=describe(phases);
                for(const auto& phase:phases)out.cells.insert(out.cells.end(),phase.cells.begin(),phase.cells.end());
                out.steps_here=phase_steps(phases);out.steps_total=goal_steps;out.found=true;return out;
            }
            if (!strict&&!route.found && !req.hazards.empty()) { req.ignore_hazards = true; route = baked_route::find(req); }
            if (!route.found) return out;
            Phase p;
            p.cells = route.cells;
            if (current_goal) p.action_after = T(L"Ride the current");
            else annotate_facing(p, goals_for(*here, goal.cell, TargetKind::Infer));
            phases.push_back(p);
            out.on_this_map = true;
            out.phases = phases;
            out.description = describe(phases);
            out.event_on_route = event_on_route(route.cells, req.hazards, req.allow_trap_goal ? req.goals : std::vector<Cell>{},&req);
            out.cells = route.cells;
            out.steps_here = route.steps();
            out.steps_total = goal_steps;
            out.found = true;
            return out;
        }
        const State& hop = states[static_cast<size_t>(first)];
        if (!hop.via) return out;
        const baked::Object& o = *hop.via;
        out.random_transfer=o.type==baked::ObjType::Warp&&(o.d&(1<<19))!=0;
        out.trap_leg = baked::is_trap(o);
        out.trap_arrival = hop.at;
        out.trap_entity = o.entity_id(); out.trap_x = o.tx; out.trap_y = o.ty;
        const bool examine_warp = o.type == baked::ObjType::Warp && (o.d&255) != 1;
        const auto* interaction_actor = examine_warp ? manual_warp_actor(gh, o) : nullptr;
        req.goal_entry_mask=o.type==baked::ObjType::Warp&&(o.d&255)==1?(o.d>>8)&15:0;
        const auto warp_goals = baked_route::goals_for(req,Cell{o.layer,o.tx,o.ty},baked_route::GoalKind::Interact,&o);
        if (examine_warp) req.goals = warp_goals.cells;
        else for (int y = o.ty; y < o.ty + o.th; ++y)
            for (int x = o.tx; x < o.tx + o.tw; ++x)
                req.goals.push_back(Cell{here->world ? start.layer : o.layer, x, y});
        apply_origin(req);
        protect_ronka_treasures(req, goal);
        protect_forest_treasures(req);
        req.allow_trap_goal = out.trap_leg||baked::world_exit(o);
        if (istory_current_arc(*here,o)) {
            req.goals_open = false;
            req.terminal_goal = true;
        }
        baked_route::Route route = baked_route::find(req);
        if ((stair_chest && here->first_map_id == 20 && o.entity_id() == 3 && hop.via_dest == 17 &&
             o.b == 3 && start == kBaronStair) || occupied_return_door(*here, o, start) ||
            meteorite_pad_reentry(o, start)) {
            const auto step = return_door_step(req, start, meteorite_pad_reentry(o, start));
            if (!step || !route.found) return out;
            route.cells = {start, *step, start};
        }
        if (!strict&&!route.found && !req.hazards.empty()) { req.ignore_hazards = true; route = baked_route::find(req); }
        if(here->world) {
            auto movement=req;world_mode(movement);live.apply_transport(movement,with_gates);
            // Native Player transportation (ID1/type1) is a valid record too.
            // Its proven walking leg must not require boarding a parked craft.
            if(movement.vehicle_group>0||!route.found) {
                if(movement.vehicle_group>0&&baked_route::native_ground_entry(movement.vehicle_type)) {
                    // Match the local entrance planner. These modes enter the
                    // door directly; the generic boarding planner deliberately
                    // has no voluntary landing action for Boko/Magitek.
                    movement.goals_open=true;
                    const auto riding=baked_route::find(movement);
                    if(riding.found) {
                        Phase p;p.cells=riding.cells;p.transportation_id=planning_vehicle().id;
                        phases.push_back(std::move(p));
                    }
                }
                if(phases.empty()&&!vehicle_journey_route(*here,gh,movement,req.goals,phases))return out;
            }
        }
        if(phases.empty()) {
            if (!route.found) {
                return out;
            }
            Phase p;p.cells=route.cells;phases.push_back(std::move(p));
        }
        auto& p=phases.back();
        std::wstring dest_name = map_name_of(hop.via_dest);
        if (baked::game_number() == 6 && o.type == baked::ObjType::GotoMap)
            ff6_narshe::append_arrival(dest_name, ff6_narshe::arrival(planning_map_id(), hop.via_dest, o.b));
        // Bit 26 is set by the bake only after reviewing a story scene that
        // takes over on entry and later supplies a playable map arrival.
        if (scene_transfer(o)) {
            out.event_on_route = true;
        } else if (o.type == baked::ObjType::Warp && !(here->world && baked::world_exit(o) && req.goal_entry_mask)) {
            p.action_after = out.trap_leg ? T(L"step on the trap") : (o.d&255) == 1 ?
                (req.goal_entry_mask?TF(L"Step on {0}.",{T(L"Passage")}):T(L"step on the warp")) :
                (o.d&255) == 2 ? T(L"interact to cross") : T(L"examine the warp");
            p.manual_after = (o.d&255) != 1;
            if (baked::world_exit(o) && !out.trap_leg) {
                if (!examine_warp && !req.goal_entry_mask)
                    p.action_after = dest_name.empty() ? T(L"take the exit") : TF(L"take the exit to {0}", {dest_name});
                else if (interaction_actor)
                    p.action_after = TF(L"Interact: {0}", {translate_entity_name_snapshot(
                        baked::object_identifier(o), here->first_map_id, o.entity_id())});
            }
            if (interaction_actor && baked::game_number() == 5 && here->first_map_id == 352 &&
                (o.entity_id() == 10 || o.entity_id() == 18) && baked::object_identifier(*interaction_actor) == L"蓋（下）")
                p.action_after = TF(L"Interact: {0}", {T(L"Hatch")});
            if(o.d&baked::kAutomaticCurrent)p.action_after=T(L"Ride the current");
            if (ff5_istory_b5::exit_drop(baked::game_number(),here->first_map_id,o.entity_id(),{o.layer,o.tx,o.ty}))
                p.action_after = T(L"Step into the hole.");
            const Cell contact{o.layer,o.tx,o.ty};
            const bool crane = (o.d & baked::kFactoryCrane) != 0;
            // The native loop returns to either bank. A sampled pose gates
            // automatic Confirm, while routing uses the fixed boarding stance.
            const bool crane_docked = crane && g_route_snapshot && !projected &&
                std::any_of(g_route_snapshot->obstacles.begin(), g_route_snapshot->obstacles.end(), [&](const auto& actor) {
                    return actor.npc && actor.enabled && actor.navigation_available && actor.applies && actor.cell == contact &&
                        ff6_factory::crane(here->first_map_id, actor.id, actor.raw_name);
                });
            if (o.d & baked::kFireShipElevator)
                p.action_after = TF(L"Interact: {0}", {T(L"Elevator")});
            if (o.d & baked::kRopeCrossing) {
                // The native rope event moves the party to the opposite bank.
                // Name the next action while retaining the farther destination.
                const auto rope = translate_entity_name_snapshot(baked::object_identifier(o),here->first_map_id,o.entity_id());
                p.action_after = TF(L"Step on {0}.",{rope});
            }
            // This exact Ship Graveyard contact runs its jumps after the
            // native timer. Another step can cancel that timer.
            const bool timed_jump = game::is(game::Id::FF5) && here->first_map_id == 211 &&
                o.entity_id() == 102 && o.a == -1;
            if (timed_jump) p.action_after = T(L"Wait here for the jump.");
            if(o.d&baked::kSerpentRightJunction) {
                p.action_after=TF(L"Step on {0}.",{T(L"Passage")});
                if(o.d&baked::kSerpentDiveChoice)p.action_after+=L" "+T(L"Choose Jump.");
                p.action_after+=L" "+T(L"Choose Right at the junction.");
                p.manual_after=true; // Native menu/timed arrow, no input automation.
            }
            if (examine_warp) {
                annotate_facing(p, warp_goals);
                if (interaction_actor && (!crane || crane_docked) &&
                    (p.arrival_direction >= 0 || baked::stand_on_contact(*interaction_actor)) &&
                    !out.random_transfer && !(o.d & (baked::kRecurringNpcSource | baked::kSerpentRightJunction))) {
                    p.arrival_interaction = route_progress::InteractionTarget{
                        contact, interaction_actor->entity_id(), int(interaction_actor->type), true};
                }
            }
            if (crane) {
                // Confirm still requires a live native target at the bank at
                // the instant it is issued. If it moved, this is the manual
                // instruction for the next visit to the same safe stance.
                if (p.arrival_direction < 0) return CrossLeg{};
                p.action_after = TF(L"Face {0}. Wait for the crane to reach your side, then press Confirm.",
                                    {T(direction_key(p.arrival_direction))});
                p.arrival_facing.clear();
            }
            if(o.d&baked::kRecurringNpcSource) {
                // The native loop supplies the opening; no mod-side wait,
                // movement or interaction runs. Repeated manual Confirm is
                // sufficient when the turtle reaches its center pose.
                if(p.arrival_direction<0)return CrossLeg{};
                p.action_after=TF(L"Face {0} and keep interacting until you cross.",{T(direction_key(p.arrival_direction))});
                p.arrival_facing.clear(); // the same heading is in this action
            }
            if(out.random_transfer) {
                p.random_transfer=true;
                p.action_after=T(L"Use the warp to try another room, then request guidance again.");
            }
            p.native_interaction_prompt = p.arrival_interaction && !crane && !timed_jump &&
                !(o.d & baked::kRopeCrossing);
        } else {
            p.action_after = dest_name.empty() ? T(L"take the exit") : TF(L"take the exit to {0}", {dest_name});
        }
        out.found = true;
        out.on_this_map = false;
        out.next_map_id = hop.via_dest;
        for(const auto& phase:phases)out.cells.insert(out.cells.end(),phase.cells.begin(),phase.cells.end());
        out.phases = phases;
        out.description = describe(phases);
        if (to_world_departure) out.description += L" " + T(L"Request directions again on the world map.");
        for(const auto& phase:phases){const auto movement=phase_movement(req,phase);
            out.event_on_route|=event_on_route(phase.cells,req.hazards,req.goals,&movement);}
        out.steps_here = phase_steps(phases);
        out.steps_total = goal_steps;
        if (indoor && indoor->distances_only && indoor->verified_first_exits.size() < 128)
            indoor->verified_first_exits.insert(first_exit_key);
        return out;
    });
}

// --- the active route (user, 2026-10-11) -----------------------------------------------------
// A route is planned once and followed to its end. Asking again for the same target while
// standing on the planned route speaks the rest of that route from the player's cell; the
// search runs again only for another target, another map, or a player who has left the route.
// Before this every query re-planned from the current cell, and a villager standing in a
// street at planning time (a live blocker) flipped the plan between the two ways round a
// block mid-walk: "West 4, South 10, East 4 ..." and four steps later "East 4, North 1, East 2".
namespace {


thread_local const ActiveRoute* g_active = nullptr;
void invalidate_active() {
    if (g_route_snapshot) g_route_snapshot->active.valid = false;
    else { g_active = nullptr; g_published_route.reset(); }
}

bool same_target(const ActiveRoute& r, int map_id, const Cell& target, int goal_map_id)
{
    return r.valid && !r.key_approach && r.map_id == map_id && r.goal_map_id == goal_map_id && r.target.x == target.x && r.target.y == target.y;
}

void set_active(int map_id, const Cell& target, int goal_map_id, const std::vector<Phase>& phases, int next_map_id)
{
    if (!g_route_snapshot) return; // only owned worker planning may construct routes
    auto& active = g_route_snapshot->active;
    active.valid = true; active.map_id = map_id; active.target = target;
    active.goal_map_id = goal_map_id; active.next_map_id = next_map_id; active.phases = phases;
    active.transportation_id = g_route_snapshot->vehicle.valid ? g_route_snapshot->vehicle.id : 0;
    active.requires_trap = false;
    active.hovercraft_handoff = false;
    active.ends_at_exit_scene = false;
    active.blocking_party = -1;
    active.npc_approach = false;
    active.key_approach = false;
    active.target_vehicle=g_route_snapshot->goal.transportation_id;
    active.vehicle_shortcuts=g_route_snapshot->vehicle_shortcuts;
    active.allow_world_transit=g_route_snapshot->goal.allow_world_transit;
    active.ground_spot=g_route_snapshot->kind==TargetKind::GroundSpot;
    active.observed_target=g_route_snapshot->observed_goal;
}

/// The rest of the active route from the player's cell, when the cell lies on it (the last
/// occurrence, nearest the goal). A phase's action word is kept only at the phase's first cell.
bool remaining_from(const ActiveRoute& r, const Cell& at, std::vector<Phase>& out)
{
    // The second occurrence triggers a floor change. While this floor is still
    // active, standing on the stair means the outbound step remains pending.
    if (return_door_plan(r) && at == r.phases.front().cells.front()) {
        out = r.phases;
        return true;
    }
    if(!route_progress::remaining(r.phases, at, out, &planning_cancelled)||out.empty())return false;
    const auto& first=out.front();
    if(first.movement_transportation_id<0)return true; // unchanged single-mode leg
    const auto current=planning_vehicle();
    const int movement=current.valid&&current.type!=1&&current.type!=kTransportContent?current.id:0;
    if(first.movement_transportation_id==movement)return true;
    // The same tile can lie on the walk to an aircraft AND on its later flight
    // (Duster -> Ancient Ruins). Last-coordinate matching must not silently
    // skip boarding. Retire that incompatible suffix and let the normal planner
    // rebuild the complete legal route from the captured current vehicle mode.
    // A still-pending native action at this exact position is a valid boundary:
    // preserve boarding, dismount/landing, including FFIII/VI manual deck entry.
    if(first.action_before.empty()||!first.action_cell||!(*first.action_cell==at))return false;
    using Action=route_progress::VehicleAction;
    switch(first.vehicle_before) {
    case Action::WalkOff:case Action::ConfirmLand:case Action::BackLand:
        return current.valid&&first.transportation_id==current.id&&first.movement_transportation_id==0;
    case Action::WalkOn:case Action::ConfirmBoard:case Action::None:
        return movement==0&&first.transportation_id>0&&first.movement_transportation_id==first.transportation_id;
    }
    return false;
}

// Same-cell Enterprise conversions make a cell occur in consecutive phases.
// The legacy last-occurrence shortcut can skip the pending Confirm action, so
// recompute these uncommon plans from the newly captured vehicle identity.
bool enterprise_conversion_plan(const ActiveRoute& route) {
    if(!game::is(game::Id::FF3))return false;
    return std::any_of(route.phases.begin(),route.phases.end(),[](const Phase& phase) {
        return phase.vehicle_before==route_progress::VehicleAction::ConfirmBoard &&
            baked_route::enterprise_pair(phase.transportation_id) && phase.action_cell &&
            !phase.cells.empty() && *phase.action_cell==phase.cells.front();
    });
}

void fill_result(const baked::Submap& sm, const std::vector<Phase>& phases, PathInfo& out)
{
    out.success = true;
    out.error.clear();
    out.world_path.clear();
    out.step_count = 0;
    for (const Phase& p : phases) {
        std::vector<Vec3> w = world_path_of(sm, p.cells);
        if(!p.precision.empty()) {
            w.clear();const auto zero=world_of_cell(sm,{p.precision.front().layer,0,0});
            for(const auto& point:p.precision)w.push_back({zero.x+point.x2*8.f,zero.y-point.y2*8.f,zero.z});
        }
        out.world_path.insert(out.world_path.end(), w.begin(), w.end());
        out.step_count += route_progress::steps(p);
    }
    const auto* map=g_route_snapshot?snapshot_submap():&sm;
    out.description = describe_phases(phases,false,map);
    out.full_description = describe_phases(phases,true,map);
    if((out.blocking_party>=0||out.npc_approach)&&!phases.empty()) {
        // Keep the terminal advisory after a brief route's "and n more" cap.
        // This is structural formatting, not suppression of equal speech text.
        auto spoken=phases;spoken.back().action_after.clear();
        const auto& boundary=phases.back().action_after;
        out.description=out.step_count?describe_phases(spoken,false,map)+L", "+boundary:describe_phases(phases,false,map);
        out.full_description=out.step_count?describe_phases(spoken,true,map)+L", "+boundary:describe_phases(phases,true,map);
    }
    out.walk_phases = phases;
    out.map_width = sm.width;
    out.map_height = sm.height;
    out.wraps = sm.world;
    out.loop_axes = sm.world ? 3 : sm.loop_axes;
}

} // namespace

// A scripted scene can take over the approach to the ordinary World Map
// exit and carry the party there itself. Use only a powered live actor whose
// baked script and destination were reviewed. Never cross its trigger tile.
static std::optional<Cell> tule_exit_scene(const baked::Submap& sm, const baked::Grids& grid, Cell target)
{
    if (!game::is(game::Id::FF5) || planning_map_id() != 30) return {};
    auto& snapshot = *g_route_snapshot;
    const auto exit = std::find_if(grid.objects.begin(), grid.objects.end(), [&](const auto& object) {
        return baked::world_exit(object) && object.layer == target.layer && object.contains(target.x, target.y) &&
            (snapshot.goal.entity_id < 0 || object.entity_id() == snapshot.goal.entity_id);
    });
    if (exit == grid.objects.end()) return {};
    for (const auto& observed : snapshot.obstacles) {
        if (!observed.trigger || observed.type != int(baked::ObjType::Event) ||
            (observed.id != 58 && observed.id != 100) || observed.cell.layer != target.layer) continue;
        const auto* warp = baked_by_entity_id(grid, observed.id, baked::ObjType::Warp, observed.cell, observed.raw_name);
        if (warp && scene_transfer(*warp) && warp->a == exit->a && !snapshot.state.consumed(sm, *warp))
            return observed.cell;
    }
    return {};
}

// The selected physical tile still owns the list row. Only a native entrance
// with the same map and explicit PointIn can finish its route in its place.
static std::vector<const baked::Object*> equivalent_world_entrances(
    const baked::Submap& sm, const baked::Grids& grid, Cell target, const MapGoal& goal)
{
    auto& state=g_route_snapshot->state;
    const baked::Object* selected=nullptr;
    for(const auto& exit:grid.objects) {
        if(exit.type!=baked::ObjType::GotoMap||!exit.contains(target.x,target.y)||
           exit.entity_id()!=goal.entity_id||(!goal.raw_name.empty()&&baked::object_identifier(exit)!=goal.raw_name)||
           !state.active(sm,exit)||state.consumed(sm,exit))continue;
        if(selected)return {};
        selected=&exit;
    }
    if(!selected||selected->b<=0)return {};
    const auto* destination=baked::submap_by_map_id(selected->a);
    if(!destination||destination->world||!state.known(*destination))return {};
    const auto& interior=baked::grids(*destination);
    int arrivals=0;
    for(const auto& point:interior.objects) {
        if(point.type==baked::ObjType::PointIn&&point.a==selected->b&&
           baked::in_bounds(interior,point.tx,point.ty)&&state.active(*destination,point))++arrivals;
    }
    if(arrivals!=1)return {};
    std::vector<const baked::Object*> alternatives;
    for(const auto& exit:grid.objects) {
        if(planning_cancelled())return {};
        if(&exit==selected||exit.type!=baked::ObjType::GotoMap||exit.a!=selected->a||exit.b!=selected->b||
           exit.tw!=1||exit.th!=1||selected->contains(exit.tx,exit.ty)||!baked::in_bounds(grid,exit.tx,exit.ty)||
           !state.active(sm,exit)||state.consumed(sm,exit))continue;
        const bool ambiguous=std::any_of(grid.objects.begin(),grid.objects.end(),[&](const auto& other) {
            return &other!=&exit&&baked::transition_bits(other)&&other.contains(exit.tx,exit.ty)&&
                state.active(sm,other)&&!state.consumed(sm,other);
        });
        if(ambiguous)continue;
        if(alternatives.size()==16)return {}; // preserve the exact goal when equivalence is too broad
        alternatives.push_back(&exit);
    }
    return alternatives;
}

static bool ordinary_chest_goal(const baked::Grids& grid, const Cell& target, int entity_id)
{
    return std::any_of(grid.objects.begin(),grid.objects.end(),[&](const auto& object) {
        return object.type==baked::ObjType::TreasureBox&&!baked::pickup_treasure(object)&&
            (entity_id<0||entity_id==object.entity_id())&&object.contains(target.x,target.y);
    });
}

std::optional<bool> istory_b5_opened(const baked::Submap& map, const map_state::Resolver& state,
                                     const ff5_istory_b5::Chest& chest)
{
    for (const auto& object : baked::grids(map).objects)
        if (object.type == baked::ObjType::TreasureBox && object.entity_id() == chest.reward_actor)
            return state.treasure_opened(map,object);
    return {};
}

bool find(Vec3 from, Vec3 to, void* map_handle, void* player, bool full, TargetKind kind, bool with_vehicles, PathInfo& out)
{
    const baked::Submap* sm = current_submap(map_handle);
    if (!sm) return false;
    if (!g_route_snapshot) {
        if (!full) return quick_query(from, to, map_handle, player, kind, with_vehicles, out);
        out.reason = out.error = T(L"Navigation requires an asynchronous request");
        return true;
    }
    return hooks::guarded_r("BakedNav.Find", false, [&] {
        const baked::Grids& g = baked::grids(*sm);
        if (g.width <= 0 || g.height <= 0) return false;

        baked_route::Request req;
        req.cancelled = &planning_cancelled;
        req.submap = sm;
        req.transitions=current_transitions(*sm);
        req.start = cell_of(*sm, from, sm->world ? 1 : (g_route_snapshot ? snapshot_layer() : (!player ? 1 : player_layer(player,*sm))));
        const Cell target = cell_of(*sm, to, 1);
        auto goals = goals_for(*sm, target, kind);
        const auto& destination = g_route_snapshot->goal;
        req.prefer_cardinal = destination.prefer_cardinal;
        const auto* current = kind == TargetKind::Infer ? istory_current(*sm,destination) : nullptr;
        if (current) {
            goals = {};
            goals.cells = {{current->layer,current->tx,current->ty}};
            req.goals_open = false;
            req.terminal_goal = true;
        }
        const auto* istory_chest = kind == TargetKind::Interact && destination.map_id == planning_map_id() ?
            ff5_istory_b5::chest(baked::game_number(),destination.map_id,destination.entity_id,destination.raw_name) : nullptr;
        if (istory_chest && target == istory_chest->cell) {
            // The scripts only award the treasure while the party faces
            // north. Facing another way raises the spikes and deals damage.
            const Cell south{target.layer,target.x,target.y+1};
            goals.faced = {target};
            goals.cells = {south};
            goals.face = true;
        }
        const bool boko_checkpoint = game::is(game::Id::FF5) && kind == TargetKind::Infer &&
            destination.map_id == planning_map_id() && target == destination.cell &&
            ff5_boko_lap::checkpoint(destination.map_id,destination.entity_id,destination.cell);
        if (boko_checkpoint) {
            if (planning_vehicle().id != ff5_boko_lap::mount) {
                out.reason = T(L"Requires vehicle");
                return true;
            }
            // This exact mounted contact has moved from the editor parking cell.
            goals = {};
            goals.cells = {destination.cell};
            req.terminal_goal = true;
        }
        if (destination.storyline && kind == TargetKind::Infer && destination.map_id == planning_map_id() &&
            destination.cells.size() == 1 && destination.cells.front() == destination.cell &&
            destination.cell.x == target.x && destination.cell.y == target.y && destination.entity_id >= 0) {
            const auto* event = baked_by_entity_id(g, destination.entity_id, baked::ObjType::Event,
                                                   destination.cell, destination.raw_name);
            // Authored world contacts use the common world movement layer.
            if (event && (sm->world || event->layer == destination.cell.layer) && baked_route::step_event(*event) &&
                planning_object_active(*sm, *event)) {
                goals = {};
                goals.cells = destination.cells;
                req.terminal_goal = true;
            }
        }
        if (game::is(game::Id::FF5) && sm->first_map_id == 112 && kind == TargetKind::Infer &&
            destination.map_id == 112 && destination.entity_id >= 0) {
            // The upper ground and lower water overlap on the map. Selecting
            // a reviewed waterfall contact targets its native layer only.
            const auto* current = baked_by_entity_id(g, destination.entity_id, baked::ObjType::Event,
                                                     target, destination.raw_name);
            if (current && current->contains(target.x,target.y) &&
                baked::current_pushback(g,current->layer,target.x,target.y) && planning_object_active(*sm,*current)) {
                goals.cells = {{current->layer,target.x,target.y}};
                req.terminal_goal = true;
            }
        }
        // Authored interaction itineraries use the same approach on the local
        // leg as the cross-floor distance calculation. Keep only approaches
        // the native interaction geometry actually allows.
        const bool esper_memory_guard = game::is(game::Id::FF6) && destination.storyline &&
            destination.map_id == 155 && destination.entity_id == 3 && destination.cell == Cell{1,32,11};
        if (kind == TargetKind::Interact &&
            (destination.object_type == int(baked::ObjType::TreasureBox) || esper_memory_guard) &&
            destination.map_id == planning_map_id() && destination.cell.x == target.x &&
            destination.cell.y == target.y && !destination.cells.empty()) {
            std::erase_if(goals.cells, [&](const Cell& cell) {
                return std::find(destination.cells.begin(),destination.cells.end(),cell)==destination.cells.end();
            });
        }
        const bool stair_chest = kind == TargetKind::Interact && sm->first_map_id == 17 &&
            target.x == kBaronChest.x && target.y == kBaronChest.y &&
            baron_stair_chest(g_route_snapshot->goal);
        if (stair_chest) {
            goals.cells = {kBaronStair};
            req.goals_open = false;
        }
        req.goals = goals.cells;
        world_mode(req);
        const bool nautilus_marker=nautilus_surface::matches(static_cast<int>(game::current()),planning_map_id(),target,
            g_route_snapshot->goal.entity_id,g_route_snapshot->goal.raw_name);
        const bool moore_marker = game::is(game::Id::FF5) && destination.storyline &&
                                  destination.map_id == 18 && planning_map_id() == 18 &&
                                  destination.entity_id < 0 && target == storyline::kFf5MooreSurfacing;
        const bool istory_marker = game::is(game::Id::FF5) && destination.storyline &&
                                   destination.map_id == 29 && planning_map_id() == 29 &&
                                   destination.entity_id < 0 && target == storyline::kFf5IstorySurfacing;
        const bool surface_marker = nautilus_marker || moore_marker || istory_marker;
        if(surface_marker && (kind!=TargetKind::Spot || !planning_vehicle().valid ||
            planning_vehicle().id!=(istory_marker ? 13 : moore_marker ? 8 : 14) || planning_vehicle().type!=kTransportSubmarine ||
            ((moore_marker || istory_marker) && !baked::group_lands(req.landing_group, baked_route::terrain_at(req,g,target.x,target.y))))) {
            out.error=L"No path found";return true;
        }
        const bool trench_dive = game::is(game::Id::FF5) && destination.storyline && kind == TargetKind::Spot &&
                                 destination.map_id == 19 && planning_map_id() == 19 &&
                                 destination.entity_id < 0 && target == storyline::kFf5TrenchDive;
        if (trench_dive) {
            const auto* sea = baked::submap_by_map_id(29);
            const auto* sub = baked::transport(13);
            if ((req.transportation_id != 18 && req.transportation_id != 19) ||
                baked_route::terrain_at(req,g,target.x,target.y) != 16 || !sea || !sub ||
                !baked::group_crosses(sub->group, baked::attribute(baked::grids(*sea),target.x,target.y))) {
                out.error = L"No path found";
                return true;
            }
        }
        const auto* action_pad=kind==TargetKind::Infer?vehicle_pad_at(*sm,target):nullptr;
        const air_transitions::Rule* aerial=nullptr;
        if(game::is(game::Id::FF3)&&planning_map_id()==4&&(kind==TargetKind::Infer||kind==TargetKind::Transition)) {
            for(const auto& object:g.objects)
                if(object.contains(target.x,target.y)&&planning_object_active(*sm,object))
                    if(const auto* entry=air_transitions::saronia_entry(static_cast<int>(game::current()),planning_map_id(),object)) {
                        aerial=entry;req.goals_open=false;req.terminal_goal=true;break;
                    }
        }
        if(kind==TargetKind::AirshipTransition) {
            const int title=static_cast<int>(game::current());
            req.terminal_goal=true;
            const air_transitions::Rule* rift=nullptr;
            for(const auto& object:g.objects) {
                const auto* rule=air_transitions::match(title,planning_map_id(),object);
                if(!rule)rule=air_transitions::saronia_entry(title,planning_map_id(),object);
                if(rule&&object.contains(target.x,target.y)&&planning_object_active(*sm,object)&&
                   (g_route_snapshot->goal.entity_id<0||g_route_snapshot->goal.entity_id==object.entity_id())&&
                   (g_route_snapshot->goal.raw_name.empty()||g_route_snapshot->goal.raw_name==baked::object_identifier(object))) {
                    aerial=rule;
                    rift=air_transitions::rift_entry(title,planning_map_id(),object);
                    break;
                }
            }
            if(!aerial){out.error=L"No path found";return true;}
            if (rift && !destination.storyline) {
                // Every cell starts the same scene. End the flight at the
                // first reachable contact, even if the selected row is inside it.
                req.goals.clear();
                for (const auto& contact : g.objects) {
                    if (contact.type == baked::ObjType::Event &&
                        air_transitions::rift_entry(title,rift->map,contact)==rift &&
                        planning_object_active(*sm,contact))
                        req.goals.push_back({target.layer,contact.tx,contact.ty});
                }
            }
        }
        if(action_pad)req.goals_open=false;
        if (req.vehicle_group > 0) req.goals_open = baked_route::native_ground_entry(req.vehicle_type);
        if (kind == TargetKind::Transition && baked_route::boko_scripted_entry(req, target)) req.terminal_goal = true;
        if(req.vehicle_type==kTransportSubmarine&&std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object){
            return baked::submarine_entry(object)&&object.contains(target.x,target.y);
        }))req.goals_open=true;
        if (!baked::in_bounds(g, req.start.x, req.start.y) || req.goals.empty()) {
            out.error = L"No path found";
            return true;   // handled: the game's searcher would not do better off the grid
        }

        if (!full) {
            // Events are actionable obstacles, not reasons to hide every destination beyond
            // them. Explicit routing evaluates active triggers and gives the warning.
            req.ignore_hazards = true;
            // "Current map with vehicles": the vehicles the party has on this map carry it too
            // (their groups join walking, as the auto-ridden canoe does).
            if (with_vehicles && sm->world && req.vehicle_group == 0) {
                for (const VehicleOnMap& v : planning_vehicles())
                    if (const baked::TransportRow* row = baked::transport(v.transportation_id))
                        if (row->type != kTransportContent && row->type != 1 && row->group > 1) req.auto_groups.push_back(row->group);
            }
            // Quick: one flood per player cell; passages as a second flood only when needed.
            bool ok = any_reachable(cached_flood(req), req.goals);
            if (!ok && game::flags().has_hidden_passages && !sm->world) {
                baked_route::Request with = req;
                with.passages = true;
                ok = any_reachable(baked_route::flood(with), req.goals);
            }
            out.success = ok;
            if (!ok) out.error = L"No path found";
            return true;
        }

        const Blockers live = live_blockers(*sm, g, req.goals);
        req.blocked = live.hard();
        protect_ronka_treasures(req, destination);
        protect_forest_treasures(req);
        live.apply_transport(req);
        req.directional = live.directional;
        req.live_hazards = true;
        req.hazards = live.triggers;
        req.live_traps = true; req.traps = live.traps;
        // Vector's script at the selected entrance only chooses which town
        // map to load. It is the entrance itself, so exclude its own event.
        const bool vector_entry = kind == TargetKind::Transition && game::is(game::Id::FF6) &&
            ff6_scripted_exits::vector_world_entry(destination.map_id, destination.entity_id, destination.raw_name);
        const bool selected_event = vector_entry || boko_checkpoint || ((aerial || kind == TargetKind::Infer || kind == TargetKind::AirshipTransition) && std::any_of(g.objects.begin(), g.objects.end(), [&](const auto& object) {
            return baked_route::step_event(object) && object.contains(target.x, target.y);
        }));
        const bool village_exit = kind == TargetKind::Transition && observed_village_exit(*sm,target,destination.entity_id);
        const bool selected_exit = village_exit || std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object){
            return baked::world_exit(object) && object.contains(target.x,target.y);
        });
        req.allow_trap_goal = selected_event||selected_exit;
        auto annotate_events = [&](const std::vector<Phase>& phases) {
            for (const Phase& p : phases) {
                const auto movement=phase_movement(req,p);
                if (event_on_route(p.cells, live.triggers, selected_event ? req.goals : std::vector<Cell>{},&movement)) {
                    out.event_on_route = true;
                    return;
                }
            }
        };
        // The route already planned to this target, while the player is still on it.
        const int map_id = planning_map_id();
        std::vector<Phase> precision;
        if(precision_route(req,precision)) {
            annotate_facing(precision.back(),goals);
            set_active(map_id,target,map_id,precision,0);fill_result(*sm,precision,out);return true;
        }
        if(g_route_snapshot->goal.avoid_other_events) {
            req.avoid_automatic=true;
            // Never borrow an ordinary kept route or event-warning/NPC
            // fallback. Optional reviewed crossings use separate native
            // landings; a memory guide leaves that opt-in disabled.
            if(g_pending){g_pending->incoming_transition.reset();g_pending->incoming_trap.reset();}
            const bool selected_marker=std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object){
                return baked_route::step_event(object)&&object.entity_id()==g_route_snapshot->goal.entity_id&&
                    baked::object_identifier(object)==g_route_snapshot->goal.raw_name&&object.contains(target.x,target.y);
            });
            if(!selected_marker)req.goals.erase(std::remove_if(req.goals.begin(),req.goals.end(),[&](const auto& cell){
                const auto contains=[&](const auto& hazards){return std::any_of(hazards.begin(),hazards.end(),[&](const auto& hazard){
                    return cell.x==hazard.x&&cell.y==hazard.y&&(hazard.layer<0||cell.layer==hazard.layer);
                });};
                return contains(live.triggers)||contains(live.traps);
            }),req.goals.end());
            req.allow_trap_goal=selected_marker;req.ignore_hazards=false;
            const auto safe=(!sm->world&&req.vehicle_group==0)?baked_route::find(req):baked_route::Route{};
            if(!safe.found) {
                if(!req.goals.empty()&&g_route_snapshot->goal.allow_scripted_crossings&&!sm->world&&req.vehicle_group==0) {
                    auto destination=g_route_snapshot->goal;destination.cells=req.goals;destination.examine=goals.face;
                    auto leg=find_across(map_handle,player,destination,true);
                    if(!leg.found&&!leg.incomplete)leg=find_across(map_handle,player,destination,true,true);
                    if(leg.found) {
                        set_active(map_id,target,map_id,leg.phases,leg.next_map_id);
                        // A reviewed crossing can still require a real pit.
                        // Preserve that fact through the guide/cache path too;
                        // omitting it falsely labels the same fall as safe.
                        g_route_snapshot->active.requires_trap=leg.requires_trap;
                        fill_result(*sm,leg.phases,out);out.next_map_id=leg.next_map_id;
                        out.required_trap=leg.requires_trap;out.event_on_route=leg.event_on_route;
                        if(g_pending&&leg.next_map_id>0&&!leg.cells.empty()) {
                            remember_destination(g_route_snapshot->goal,kind,L"");
                            TrapVisit receipt{map_id,leg.trap_entity,leg.next_map_id,leg.trap_x,leg.trap_y,leg.cells.back(),leg.trap_arrival};
                            if(leg.trap_leg)g_pending->incoming_trap=receipt;else g_pending->incoming_transition=receipt;
                        }
                        return true;
                    }
                }
                invalidate_active();out.error=L"No path found";out.reason=T(L"No safe route found");return true;
            }
            Phase phase;phase.cells=safe.cells;
            if (current) phase.action_after = T(L"Ride the current");
            else annotate_facing(phase,goals);
            std::vector<Phase> safe_phases{std::move(phase)};
            set_active(map_id,target,map_id,safe_phases,0);fill_result(*sm,safe_phases,out);return true;
        }
        const auto exit_scene = selected_exit && req.vehicle_group == 0 &&
            (kind == TargetKind::Transition || kind == TargetKind::Infer) ?
            tule_exit_scene(*sm, g, target) : std::nullopt;
        if (g_active && !g_active->hovercraft_handoff && !enterprise_conversion_plan(*g_active) && g_active->blocking_party<0 && !g_active->npc_approach && g_active->allow_world_transit==g_route_snapshot->goal.allow_world_transit && g_active->vehicle_shortcuts==g_route_snapshot->vehicle_shortcuts && g_active->target_vehicle==g_route_snapshot->goal.transportation_id && g_active->transportation_id == (g_route_snapshot->vehicle.valid ? g_route_snapshot->vehicle.id : 0) &&
            g_active->ground_spot == (kind == TargetKind::GroundSpot) && same_target(*g_active, map_id, target, map_id)) {
            std::vector<Phase> rest;
            if (remaining_from(*g_active, req.start, rest)) {
                const bool kept_exit_scene = g_active->ends_at_exit_scene && exit_scene &&
                    !rest.back().cells.empty() && rest.back().cells.back() == *exit_scene;
                bool blocked = g_active->ends_at_exit_scene && !kept_exit_scene;
                for(const auto& phase:rest)if(phase.transportation_id>0 &&
                    (!g_route_snapshot->vehicle.valid||g_route_snapshot->vehicle.id!=phase.transportation_id) &&
                    std::none_of(g_route_snapshot->vehicles.begin(),g_route_snapshot->vehicles.end(),[&](const auto& model){return model.transportation_id==phase.transportation_id;}))blocked=true;
                for (const Phase& phase : rest) {
                  const auto movement=phase_movement(req,phase);
                  for (size_t i = 1; i < phase.cells.size(); ++i) {
                    if (planning_cancelled()) return true;
                    if (!baked_route::direction_allowed(movement, phase.cells[i-1], phase.cells[i])) blocked = true;
                    if(baked_route::transport_rule_at(movement,g,phase.cells[i],baked_route::TransportRules::Gate)||
                        baked_route::transport_rule_at(movement,g,phase.cells[i],baked_route::TransportRules::Solid))blocked=true;
                    const bool planned_exit=i+1==phase.cells.size()&&
                        ((kept_exit_scene&&phase.cells[i]==*exit_scene)||
                         (g_active->next_map_id>0&&std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object){
                            return baked::transition_bits(object)&&object.contains(phase.cells[i].x,phase.cells[i].y)&&
                                (object.a==g_active->next_map_id||(object.a==-1&&g_active->next_map_id==map_id));
                        })));
                    if(baked_route::terminal_transition(movement,g,phase.cells[i])&&!planned_exit&&
                       std::none_of(req.goals.begin(),req.goals.end(),[&](const auto& goal){return goal.x==phase.cells[i].x&&goal.y==phase.cells[i].y&&(sm->world||goal.layer==phase.cells[i].layer);}))blocked=true;
                    const bool planned_drop = g_active->requires_trap && g_active->next_map_id > 0 && i+1 == phase.cells.size() &&
                        std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object) {
                            return baked::is_trap(object) && object.type==baked::ObjType::Warp &&
                                (object.a==g_active->next_map_id || (object.a==-1 && g_active->next_map_id==map_id)) && object.contains(phase.cells[i].x,phase.cells[i].y);
                        });
                    if (baked_route::trap_cell(movement, g, phase.cells[i]) && !planned_drop &&
                        !(req.allow_trap_goal && std::find(req.goals.begin(), req.goals.end(), phase.cells[i]) != req.goals.end())) blocked = true;
                    for (const Cell& obstacle : req.blocked) {
                        const Cell& c = phase.cells[i];
                        if (c.x == obstacle.x && c.y == obstacle.y && (obstacle.layer < 0 || c.layer == obstacle.layer)) blocked = true;
                    }
                  }
                }
                const bool walking_only=std::none_of(rest.begin(),rest.end(),[](const auto& phase){return phase.transportation_id>0;});
                if(walking_only&&may_shorten_with_vehicle(req,phase_steps(rest)))blocked=true;
                if(!walking_only&&req.vehicle_group==0&&g_route_snapshot->goal.transportation_id<=0) {
                    // A previously useful flight must also retire once walking
                    // is short. Geometry only gates this check; actual terrain,
                    // gates, NPCs and terminal cells decide the walking proof.
                    const bool near_target=std::any_of(req.goals.begin(),req.goals.end(),[&](const auto& goal){
                        const int dx=std::abs(req.start.x-goal.x),dy=std::abs(req.start.y-goal.y);
                        return std::min(dx,sm->width-dx)+std::min(dy,sm->height-dy)<15;
                    });
                    const bool boards_airship=game::is(game::Id::FF4)&&std::any_of(rest.begin(),rest.end(),[](const Phase& phase) {
                        if(phase.vehicle_before!=route_progress::VehicleAction::ConfirmBoard)return false;
                        const auto* row=baked::transport(phase.transportation_id);
                        return row&&ff4_airship(row->type);
                    });
                    if(near_target||boards_airship){const auto walk=baked_route::find(req);if(walk.found)blocked=true;}
                }
                if (blocked) invalidate_active();
                else {
                fill_result(*sm, rest, out);
                out.required_trap = g_active->requires_trap;
                out.event_on_route = kept_exit_scene;
                annotate_events(rest);
                out.next_map_id = g_active->next_map_id;
                LOGF("[BakedNav] route kept: at (%d,%d) L%d, %d steps left to (%d,%d)", req.start.x, req.start.y,
                     req.start.layer, out.step_count, target.x, target.y);
                return true;
                }
            }
        }

        // Every solid live NPC is a wall at its current position. Native Stamp movement
        // changes facing without leaving the tile (Dreadnought captains); even a travelling
        // NPC may not be crossed just because the real detour is longer than six cells.
        baked_route::Route route;
        const bool riding_goal = std::any_of(req.goals.begin(),req.goals.end(),[&](const Cell& goal) {
            return baked_route::open(req,g,goal) || (req.goals_open&&baked_route::transition_enterable(req,g,goal.x,goal.y));
        });
        // A land goal cannot terminate ship-only A*. Go straight to the owned
        // ride/landing/walk planner instead of exhausting the whole sea first.
        const auto current_transport=planning_vehicle();
        const auto ship_goal=(kind==TargetKind::Infer||kind==TargetKind::Transition)?ship_goal_at(*sm,target):std::nullopt;
        const bool ship_ready=!ship_goal||(current_transport.valid&&(ship_goal->ids&baked_route::transportation_bit(current_transport.id)));
        const bool aerial_ready=!aerial||(current_transport.valid&&air_transitions::accepts(*aerial,current_transport.id));
        const bool pad_ready=ship_ready && aerial_ready && (!action_pad || (req.vehicle_group>0 && current_transport.valid && baked::vehicle_pad_accepts(*action_pad,current_transport.id))) &&
            (action_pad || aerial || !mounted_foot_target(req,target,kind,goals.face)) &&
            !(sm->world&&req.vehicle_group>0&&goals.face);
        const auto* parked_model=baked::transport(g_route_snapshot->goal.transportation_id);
        const bool board_black_chocobo = sm->world && kind == TargetKind::Spot && game::is(game::Id::FF5) &&
            parked_model && parked_model->id == kFf5BlackChocobo && current_transport.id != kFf5BlackChocobo;
        const auto finish_bird_approach = [&](std::vector<Phase>& phases) {
            const auto at = phases.back().cells.back();
            Phase aboard;
            aboard.cells = {target};
            aboard.transportation_id = aboard.movement_transportation_id = kFf5BlackChocobo;
            aboard.vehicle_before = route_progress::VehicleAction::ConfirmBoard;
            const auto name = planning_vehicle_name(kFf5BlackChocobo,parked_model->type,{});
            describe_boarding(aboard,g,at,target,name.empty() ? T(L"Black Chocobo") : name);
            phases.push_back(std::move(aboard));
        };
        const bool recovering_shrine_airship = destination.storyline && game::is(game::Id::FF5) &&
                                                map_id == 19 && parked_model && parked_model->id == 7;
        if (sm->world && req.vehicle_group == 0 && kind == TargetKind::Spot && parked_model &&
            (!destination.storyline || recovering_shrine_airship) &&
            boarding_approach::confirm_on_vehicle(static_cast<int>(game::current()), parked_model->type)) {
            auto approach = vehicle_board_approach(req, g, *parked_model, target);
            if (approach.found) {
                const auto boarding_cell = approach.cells.back();
                const int walking_steps = approach.steps();
                Phase phase;
                phase.cells = std::move(approach.cells);
                const auto& observed = g_route_snapshot->vehicles;
                const auto vehicle = std::find_if(observed.begin(), observed.end(), [&](const auto& value) {
                    return value.transportation_id == parked_model->id;
                });
                const auto vehicle_name = planning_vehicle_name(parked_model->id, parked_model->type,
                    vehicle == observed.end() ? std::wstring{} : vehicle->message_id);
                const auto& name = vehicle_name.empty() ? T(L"Vehicle") : vehicle_name;
                std::vector<Phase> phases;
                if (board_black_chocobo) {
                    // Compare the usual owned-vehicle journey to the proved
                    // boarding stance, while still treating the bird's tile as
                    // occupied for landing. The final Confirm belongs to the bird.
                    if (may_shorten_with_vehicle(req,walking_steps,parked_model->id)) {
                        auto movement = req;
                        movement.goals = {boarding_cell};
                        std::vector<Phase> assisted;
                        if (vehicle_journey_route(*sm,g,movement,movement.goals,assisted,nullptr,false,true) &&
                            phase_steps(assisted) < walking_steps &&
                            std::none_of(assisted.begin(),assisted.end(),[](const auto& p){return p.manual_displacement_steps > 0;}))
                            phases = std::move(assisted);
                    }
                    if (phases.empty()) phases.push_back(std::move(phase));
                    finish_bird_approach(phases);
                } else {
                    describe_boarding(phase, g, phase.cells.back(), target, name);
                    phase.action_after = std::move(phase.action_before);
                    phase.action_before.clear();
                    phase.arrival_direction = phase.vehicle_direction;
                    phase.manual_after = true;
                    phases.push_back(std::move(phase));
                }
                set_active(map_id, target, map_id, phases, 0);
                fill_result(*sm, phases, out);
                annotate_events(phases);
                return true;
            }
        }
        if (pad_ready && (req.vehicle_group == 0 || riding_goal)) route = baked_route::find(req);
        if (boko_checkpoint && !route.found) {
            // Dismounting can reach the tile, but cannot register this contact.
            out.reason = no_route_reason(*sm,g,req,live);
            return true;
        }
        const bool parked_airship=parked_model&&ff4_airship(parked_model->type);
        if (!route.found && sm->world && req.vehicle_group==0 && parked_airship) {
            // Confirm boards from the adjacent interaction tile.
            auto approach=req;
            approach.goals.clear();approach.goals_open=false;approach.allow_trap_goal=false;
            static constexpr int sides[][2]={{0,-1},{1,0},{0,1},{-1,0}};
            for(const auto& side:sides) {
                const Cell adjacent{target.layer,(target.x+side[0]+g.width)%g.width,
                                    (target.y+side[1]+g.height)%g.height};
                if(baked_route::open(approach,g,adjacent)&&!baked_route::terminal_transition(approach,g,adjacent))
                    approach.goals.push_back(adjacent);
            }
            auto walk=baked_route::find(approach);
            if(walk.found) {
                route=std::move(walk);
                goals.face=true;goals.faced={target};
                req=std::move(approach);
            }
        }
        if (!route.found && game::flags().has_hidden_passages && !sm->world) {
            baked_route::Request with = req;
            with.passages = true;
            route = baked_route::find(with);
        }
        if (pad_ready && !route.found && !live.triggers.empty() && (req.vehicle_group == 0 || riding_goal)) {
            auto through_events = req;
            through_events.ignore_hazards = true;
            if (game::flags().has_hidden_passages && !sm->world) through_events.passages = true;
            route = baked_route::find(through_events);
        }
        if (!route.found && exit_scene) {
            auto approach = req;
            approach.goals = {*exit_scene};
            approach.goals_open = false;
            approach.terminal_goal = true;
            approach.allow_trap_goal = false;
            auto scene_route = baked_route::find(approach);
            if (scene_route.found) {
                Phase phase;
                phase.cells = std::move(scene_route.cells);
                std::vector<Phase> phases{std::move(phase)};
                set_active(map_id, target, map_id, phases, 0);
                g_route_snapshot->active.ends_at_exit_scene = true;
                fill_result(*sm, phases, out);
                out.event_on_route = true;
                return true;
            }
        }
        std::vector<const baked::Object*> equivalents;
        if(!route.found&&sm->world&&game::is(game::Id::FF4)&&kind==TargetKind::Transition&&
           g_route_snapshot->goal.entity_id>=0&&g_route_snapshot->goal.map_id==map_id) {
            equivalents=equivalent_world_entrances(*sm,g,target,g_route_snapshot->goal);
            if(!equivalents.empty()&&(req.vehicle_group==0||baked_route::native_ground_entry(req.vehicle_type))) {
                auto alternate=req;alternate.goals.clear();alternate.terminal_goal=true;
                for(const auto* entrance:equivalents)alternate.goals.push_back({1,entrance->tx,entrance->ty});
                auto path=baked_route::find(alternate);
                if(path.found){route=std::move(path);req=std::move(alternate);}
            }
        }
        std::vector<Phase> equivalent_landing;
        if (!route.found && !equivalents.empty() && ff4_airship(req.vehicle_type)) {
            auto alternate = req;
            // Try the selected entrance first. Use a sibling only if it has
            // the same native arrival and the selected tile cannot be reached.
            if (!vehicle_journey_route(*sm, g, req, req.goals, equivalent_landing, aerial)) {
                alternate.goals.clear();
                for (const auto* entrance : equivalents) alternate.goals.push_back({target.layer,entrance->tx,entrance->ty});
                vehicle_journey_route(*sm, g, alternate, alternate.goals, equivalent_landing, aerial);
            }
        }
        // A vehicle already in use can often land directly at this world
        // destination. Prove that before exploring unrelated dungeon returns.
        std::vector<Phase> ridden_approach;
        if (!route.found && sm->world)
            ff5_sailing_airship_route(*sm, g, req, req.goals, ridden_approach, aerial);
        const bool ff6_landing = ff6_airship(req.vehicle_type) ||
            (game::is(game::Id::FF6) && req.vehicle_type == kTransportShip);
        const bool tried_ridden_approach = !route.found && sm->world && ridden_approach.empty() && req.vehicle_group > 0 &&
            (ff6_landing || (game::is(game::Id::FF5) && ff5_flight(req.transportation_id, req.vehicle_type)));
        if (tried_ridden_approach) boarding_route(*sm, g, req, req.goals, ridden_approach, aerial);
        const bool magnetic_cavern = magnetic_cavern_target(g_route_snapshot->goal, kind);
        const bool meteorite_detour = game::is(game::Id::FF5) && sm->world && map_id == 1 &&
            g_route_snapshot->state.scenario_value(74) == 0;
        // A native vehicle-action pad must be reached aboard an allowed craft.
        // A walking graph can otherwise rank an unrelated dungeon return first.
        const bool world_dungeon_return = !action_pad && !magnetic_cavern && !route.found && ridden_approach.empty() && equivalent_landing.empty() && sm->world &&
            (meteorite_detour || (parked_airship&&req.vehicle_group==0) ||
            ((kind == TargetKind::Transition || kind == TargetKind::Infer) &&
            std::any_of(g.objects.begin(), g.objects.end(), [&](const auto& object) {
                if (!object.contains(target.x, target.y) ||
                    (object.type != baked::ObjType::GotoMap && !baked::world_exit(object))) return false;
                const auto* destination = baked::submap_by_map_id(object.a);
                return destination && !destination->world;
            })));
        std::optional<Phase> same_floor_door_approach;
        if (!route.found && !sm->world && kind==TargetKind::Transition && !live.moving_npcs.empty()) {
            // A wandering NPC can temporarily block an alcove's only way
            // back to town. Prefer the exact town-side door and wait on the
            // actual obstruction instead of routing through a sibling door.
            auto proof=req;
            proof.blocked=live.hard(true,true,false);
            protect_ronka_treasures(proof, destination);
            proof.blocked.insert(proof.blocked.end(),live.fixed_npcs.begin(),live.fixed_npcs.end());
            const auto direct=baked_route::find(proof);
            if (direct.found) {
                auto approach=npc_approach(req,live,direct.cells);
                if (approach && approach->wait_for_npc) same_floor_door_approach=std::move(approach);
            }
        }
        MapGoal around;
        if (!route.found && (!sm->world || world_dungeon_return)) {
            if (current || stair_chest || meteorite_detour || surgate_barrel_goal(destination) ||
                (kind == TargetKind::Interact && ronka_chest_sibling(destination)) ||
                (game::is(game::Id::FF5) && ronka_crystal_contact(destination))) around = destination;
            around.map_id = map_id;
            around.cell = stair_chest ? kBaronChest : target;
            // A detour for the selected door is still the same destination.
            // Retain the identity used by the completed-transition guard.
            if (destination.map_id == map_id && destination.cell.x == target.x && destination.cell.y == target.y) {
                around.cell = stair_chest ? kBaronChest : destination.cell;
                around.entity_id = destination.entity_id;
                around.raw_name = destination.raw_name;
            }
            around.cells = req.goals;
            if(parked_airship) around.transportation_id=g_route_snapshot->goal.transportation_id;
            if (kind == TargetKind::Interact &&
                (surgate_barrel_goal(destination) || ordinary_chest_goal(g, target, destination.entity_id)))
                around.examine=true;
        }
        // Try the known land connection before offering a vehicle. While
        // airborne, keep the existing landing and vehicle approach priority.
        std::optional<CrossLeg> world_return;
        if (world_dungeon_return && !aerial) world_return = find_across(map_handle, player, around, true);
        std::vector<Phase> phases;
        if(same_floor_door_approach) {
            out.npc_approach=true;
            out.reason=same_floor_door_approach->action_after;
            phases.push_back(std::move(*same_floor_door_approach));
        } else if(!equivalent_landing.empty()) {
            phases=std::move(equivalent_landing);
        } else if(!ridden_approach.empty()) {
            phases=std::move(ridden_approach);
        } else if(world_return&&world_return->found&&!world_return->phases.empty()&&
           std::any_of(equivalents.begin(),equivalents.end(),[&](const auto* entrance) {
               return world_return->next_map_id==entrance->a&&world_return->trap_entity==entrance->entity_id()&&
                   world_return->trap_x==entrance->tx&&world_return->trap_y==entrance->ty;
           })) {
            // This proved first hop already reaches the selected destination.
            // Keep boarding/landing if needed, and end at the entrance.
            phases=std::move(world_return->phases);
            phases.back().action_after.clear();
        } else if (route.found) {
            Phase p;
            p.cells = route.cells;
            if (current) p.action_after = T(L"Ride the current");
            if(aerial||req.vehicle_group>0)p.transportation_id=current_transport.id;
            if(boko_checkpoint)
                p.field_action_script=ff5_boko_lap::checkpoint(map_id,destination.entity_id)->script;
            vehicle_pad_terminal(p,action_pad);
            phases.push_back(p);
            prepare_mountain_phases(*sm,phases);
            // Finding a walking path does not settle the route when vehicle
            // assistance is enabled. Objects, NPCs, chests and exits share the
            // same legal boarding/riding/landing/final-approach planner.
            if(may_shorten_with_vehicle(req,route.steps())) {
                std::vector<Phase> assisted;
                if(vehicle_journey_route(*sm,g,req,req.goals,assisted,aerial,false,true)&&phase_steps(assisted)<route.steps()&&
                   std::none_of(assisted.begin(),assisted.end(),[](const auto& phase){return phase.manual_displacement_steps>0;}))
                    phases=std::move(assisted);
            }
        } else if (world_return&&world_return->found&&world_return->on_this_map&&req.vehicle_group==0&&
                   game::is(game::Id::FF4)&&std::none_of(world_return->phases.begin(),world_return->phases.end(),
                       [](const auto& phase){return phase.transportation_id>0;})) {
            phases=std::move(world_return->phases);
        } else if (sm->world && (!world_return || !world_return->found || world_return->on_this_map ||
                   (game::is(game::Id::FF5) && (map_id==12||map_id==19) &&
                    req.transportation_id==ff5_submarine_pair(map_id).sailing)) &&
                   (!aerial || current_transport.valid || g_route_snapshot->vehicle_shortcuts)) {
            const bool village=game::is(game::Id::FF3)&&map_id==4&&kind==TargetKind::Transition&&
                target==nautilus_surface::village_cell&&g_route_snapshot->goal.map_id==map_id&&
                g_route_snapshot->goal.cell==target;
            // Prove the ordinary approach first. The Village's qualified
            // underwater connection belongs before an exhaustive unrelated
            // dungeon-return search or repeated failed vehicle combinations.
            bool direct_tried=tried_ridden_approach;
            if(village) {
                direct_tried=true;
                if(!boarding_route(*sm,g,req,req.goals,phases,aerial)&&
                   try_world_journey(g_route_snapshot->goal,kind,g_route_snapshot->name,out))return true;
            }
            if (phases.empty()&&!vehicle_journey_route(*sm, g, req, req.goals, phases,aerial,direct_tried) && !live.triggers.empty()) {
                // The existing explicit-route policy may cross a live event with
                // a warning. Apply it to both vehicle/walking legs, without
                // repeating a ship-only search for an unreachable land goal.
                auto through_events = req;
                through_events.ignore_hazards = true;
                vehicle_journey_route(*sm, g, through_events, req.goals, phases,aerial);
            }
            if(phases.empty()&&game::is(game::Id::FF5)&&!surface_marker&&!trench_dive&&
               try_world_journey(g_route_snapshot->goal,kind,g_route_snapshot->name,out))return true;
        }
        if (phases.empty() && !magnetic_cavern && !aerial && !action_pad && !ship_goal && !surface_marker &&
            !g_route_snapshot->goal.transportation_id && !req.goals.empty()) {
            auto cargo=hovercraft_directions(req);
            if (!cargo.empty()) {
                annotate_facing(cargo.back(),goals);
                const auto complete=describe_phases(cargo,true,sm);
                const auto action=std::find_if(cargo.begin(),cargo.end(),[](const Phase& phase){return phase.manual_after;});
                const int continuation=action==cargo.end()?0:map_id;
                if (continuation) cargo.erase(std::next(action),cargo.end());
                set_active(map_id,target,map_id,cargo,continuation);
                g_route_snapshot->active.hovercraft_handoff=true;
                fill_result(*sm,cargo,out);
                out.full_description=complete;
                out.next_map_id=continuation;
                return true;
            }
        }
        std::wstring reason;
        int next_map = 0;
        bool alternative_incomplete=false;
        if (phases.empty() && (!sm->world||world_dungeon_return)) {
            // Cut off on this floor: through another part of the map and back (user,
            // 2026-10-11: Kashuan Keep's 2F stairs are reached through the other 1F part and
            // back in at its upper door). The leg ends at the exit to take; the player asks
            // again on the other side. When only a story gate (the sealed door) stands in the
            // way of that, say so.
            CrossLeg leg = world_return ? std::move(*world_return) : find_across(map_handle, player, around, true);
            if (!leg.found && !leg.incomplete) leg = find_across(map_handle, player, around, true, true);
            out.trap_repeat_blocked = leg.trap_repeat_blocked;
            out.transition_repeat_blocked = leg.transition_repeat_blocked;
            alternative_incomplete=leg.incomplete;
            if (leg.found && !leg.on_this_map) {
                phases = leg.phases;
                next_map = leg.next_map_id;
                out.required_trap = leg.requires_trap; out.event_on_route = leg.event_on_route;
                // A manual crossing ends beside its control. Keep its exact
                // receipt even when this is the first leg of a detour through
                // another floor back to the original destination's map.
                if(g_route_snapshot&&g_pending&&!phases.empty()&&!leg.cells.empty()&&
                   ((phases.back().manual_after&&(next_map==map_id||!leg.trap_leg))||parked_airship)) {
                    remember_destination(g_route_snapshot->goal,kind,g_route_snapshot->name);
                    g_pending->incoming_trap.reset();
                    g_pending->incoming_transition=TrapVisit{map_id,leg.trap_entity,next_map,
                        leg.trap_x,leg.trap_y,leg.cells.back(),leg.trap_arrival};
                }
            } else if (!leg.incomplete &&
                !(ff6_factory::local_route(map_id, around.map_id) && baked::game_number() == 6) &&
                find_across(map_handle, player, around, false).found) {
                reason = T(L"Story gated");
            }
            if (!leg.found && (leg.trap_repeat_blocked || leg.transition_repeat_blocked)) {
                LOGF("[BakedNav] loop guard map %d to %d (%d,%d): trap %d, transition %d",
                    map_id, around.map_id, around.cell.x, around.cell.y,
                    leg.trap_repeat_blocked, leg.transition_repeat_blocked);
                reason = T(L"No safe route found");
            }
            if (!leg.found && leg.incomplete) reason = T(L"No safe route found");
        }
        if(phases.empty()&&!sm->world)if(auto approach=party_approach(req,live,out.blocking_party)) {
            out.reason=approach->action_after;phases.push_back(std::move(*approach));
        }
        if(phases.empty()&&!alternative_incomplete&&!sm->world&&!live.actors.empty()) {
            auto without=req;without.blocked=live.hard(true,true,false);without.ignore_hazards=true;
            protect_ronka_treasures(without, destination);
            if(game::flags().has_hidden_passages)without.passages=true;
            auto proof=baked_route::find(without);
            if(!proof.found) {
                MapGoal proof_goal;proof_goal.map_id=map_id;proof_goal.cell=target;proof_goal.cells=req.goals;
                auto leg=find_across(map_handle,player,proof_goal,true,false,false);
                if(!leg.found&&!leg.incomplete)leg=find_across(map_handle,player,proof_goal,true,true,false);
                if(leg.found)proof.cells=std::move(leg.cells);
            }
            if(auto approach=npc_approach(req,live,proof.cells)) {
                out.npc_approach=true;out.reason=approach->action_after;phases.push_back(std::move(*approach));
            }
        }
        if (phases.empty()) {
            out.error = L"No path found";
            if (magnetic_cavern) {
                if (req.transportation_id != 7) out.reason = TF(L"Requires {0}", {T(L"Black Chocobo")});
            } else if (req.transportation_id == kFf5BlackChocobo && ff5_pirate_cave_target(destination,kind)) {
                out.reason = TF(L"Requires {0}", {T(L"Airship")});
            } else if (kind == TargetKind::GroundSpot && game::is(game::Id::FF5) &&
                       world_landmarks::find(game::Id::FF5, map_id, target) && req.vehicle_type == 10) {
                // The exact FFV island components admit airship landings but
                // have no cell in transportation 5's native landing group.
                out.reason = TF(L"Requires {0}", {T(L"Airship")});
            } else {
                // A gate-free walking or landing path does not satisfy a
                // native ship-entry selector, even if it reaches the tile.
                if (ship_goal && ship_goal->transition && ship_goal->ids && !ship_ready &&
                    (reason.empty() || reason == T(L"Story gated")))
                    out.reason = TF(L"Requires {0}", {T(L"Ship")});
                else out.reason = reason.empty() ? no_route_reason(*sm, g, req, live) : reason;
            }
            if (g_active && same_target(*g_active, map_id, target, map_id)) invalidate_active();
            LOGF("[BakedNav] no route: (%d,%d) L%d -> (%d,%d) on map %d, %zu goal cells; %zu chests, %zu gates, %zu fixed and %zu moving NPCs; %ls",
                 req.start.x, req.start.y, req.start.layer, target.x, target.y, map_id, req.goals.size(),
                 live.chests.size(), live.gates.size(), live.fixed_npcs.size(), live.moving_npcs.size(),
                 out.reason.empty() ? L"no reason known" : out.reason.c_str());
            return true;
        }
        // The generator scene enables the escape warp under the party.
        // Its native step trigger needs a new entry after control returns.
        const bool tower_escape = destination.storyline && game::is(game::Id::FF5) && map_id == 353 &&
                                  destination.map_id == 353 && destination.entity_id == 16 &&
                                  destination.cell == Cell{1,10,15};
        const bool rift_forest_exit = destination.storyline && game::is(game::Id::FF5) && map_id == 543 &&
                                      destination.map_id == 543 && destination.entity_id == 3 &&
                                      destination.cell == Cell{1,52,43};
        if ((kind == TargetKind::Transition || tower_escape || boko_checkpoint) && !next_map && phases.size() == 1 &&
            phases.front().cells.size() == 1 && req.start.x == target.x && req.start.y == target.y &&
            (boko_checkpoint || village_exit || std::any_of(g.objects.begin(), g.objects.end(), [&](const auto& door) {
                return (g_route_snapshot->goal.entity_id < 0 || door.entity_id() == g_route_snapshot->goal.entity_id) &&
                       (occupied_return_door(*sm, door, req.start) ||
                        (rift_forest_exit && door.type == baked::ObjType::GotoMap && door.a == 544) ||
                        (tower_escape && door.type == baked::ObjType::Warp && door.a == 599 &&
                         door.layer == req.start.layer && door.contains(req.start.x, req.start.y))) &&
                       planning_object_active(*sm, door);
            }))) {
            const auto step = return_door_step(req, req.start);
            if (!step) {
                invalidate_active();
                out.error = L"No path found";
                return true;
            }
            phases.front().cells = {req.start, *step, req.start};
        }
        if(surface_marker) {
            // Native confirmation owns surfacing. End the movement/beacon at
            // the real basin tile and leave this action manual, including at0 steps.
            phases.back().action_after=T(L"surface here");phases.back().manual_after=true;
        }
        if (trench_dive) {
            // The upgraded flight form becomes the sailing form on this
            // water tile. Its native menu then exposes the Dive action.
            phases.back().action_after = T(req.transportation_id == 19 ? L"land" : L"dive here");
            phases.back().manual_after = true;
        }
        if (board_black_chocobo && !next_map && !phases.back().cells.empty() && phases.back().cells.back() == target &&
            (req.vehicle_group == 0 || phases.back().movement_transportation_id == 0))
            finish_bird_approach(phases);
        if (!next_map && kind == TargetKind::Transition && !phases.back().cells.empty() && phases.back().cells.back() == target &&
            ff5_istory_b5::exit_drop(baked::game_number(),map_id,destination.entity_id,target))
            phases.back().action_after = T(L"Step into the hole.");
        if (phases.back().action_after.empty()) annotate_facing(phases.back(), goals);
        set_active(map_id, target, map_id, phases, next_map);
        if(g_route_snapshot) {g_route_snapshot->active.blocking_party=out.blocking_party;g_route_snapshot->active.npc_approach=out.npc_approach;}
        if (g_route_snapshot) g_route_snapshot->active.requires_trap = out.required_trap;
        fill_result(*sm, phases, out);
        annotate_events(phases);
        out.next_map_id = next_map;
        LOGF("[BakedNav] route planned: (%d,%d) L%d -> (%d,%d) on map %d: %d steps, %zu phase(s); %zu chests, %zu gates, %zu fixed and %zu moving NPCs; %zu parked parties",
             req.start.x, req.start.y, req.start.layer, target.x, target.y, map_id, out.step_count, phases.size(),
             live.chests.size(), live.gates.size(), live.fixed_npcs.size(), live.moving_npcs.size(),live.parties.size());
        return true;
    });
}

namespace {
double g_follow_failed_at = 0;
constexpr double kFollowRetrySeconds = 2.0;

/// The beacon's next corner on `rest` from `at`: the end of the first leg; a phase of one cell
/// (standing beside the vehicle to board) steers at the next phase's first cell.
void corner_of(const baked::Submap& sm, const std::vector<Phase>& rest, const Cell& at, Corner& out,
               const std::function<bool()>& cancelled = {})
{
    int steps_left = 0;
    for (const Phase& p : rest) steps_left += route_progress::steps(p);
    Cell corner = at;
    int to_corner = 0;
    Vec3 projected_corner{};
    bool project = false;
    for (size_t pi = 0; pi < rest.size(); ++pi) {
        if (cancelled && cancelled()) return;
        const Phase& p = rest[pi];
        if (p.cells.size() >= 2) {
            const std::vector<baked_route::Leg> legs = baked_route::legs(p.cells,baked::wrap_width(sm),baked::wrap_height(sm),cancelled);
            if (cancelled && cancelled()) return;
            to_corner = legs.empty() ? static_cast<int>(p.cells.size()) - 1 : legs.front().count;
            corner = p.cells[static_cast<size_t>(to_corner)];
            if ((baked::wrap_width(sm)||baked::wrap_height(sm)) && !legs.empty()) {
                // The beacon follows this leg's direction across an edge, not
                // the long Cartesian vector to the opposite side of the map.
                projected_corner = world_of_cell(sm,p.cells.front());
                const float length = to_corner * kTile;
                const int dir=legs.front().dir;
                if(dir==0||dir==4||dir==7)projected_corner.y+=length;
                if(dir==2||dir==5||dir==6)projected_corner.y-=length;
                if(dir==1||dir==4||dir==5)projected_corner.x+=length;
                if(dir==3||dir==6||dir==7)projected_corner.x-=length;
                project = true;
            }
            break;
        }
        if(p.manual_after) {corner=p.cells.back();to_corner=0;break;}
        if (pi + 1 < rest.size() && !rest[pi + 1].cells.empty()) {
            corner = rest[pi + 1].cells.front();
            to_corner = 1;
            break;
        }
    }
    out.found = true;
    out.arrived = steps_left == 0;
    out.point = project ? projected_corner : world_of_cell(sm, corner);
    out.steps_to_corner = to_corner;
    out.steps_left = steps_left;
}
enum class CornerState { Pending, Ready, Missing };
struct CornerSnapshot {
    std::shared_ptr<const ActiveRoute> route;
    const baked::Submap* submap = nullptr;
    Cell at, target;
    int map_id = 0, goal_map = 0;
    std::function<bool()> cancelled;
};
struct CornerResult { CornerSnapshot input; BeaconCornerIndex index; };
worker_job::Owner g_follow_owner;
std::optional<CornerResult> g_corner;
std::optional<CornerSnapshot> g_corner_pending;
bool same_corner(const CornerSnapshot& a, const CornerSnapshot& b) {
    return a.route == b.route && a.submap == b.submap && a.target == b.target &&
        a.map_id == b.map_id && a.goal_map == b.goal_map;
}
void cancel_follow_work() { g_follow_owner.cancel(); g_corner.reset(); g_corner_pending.reset(); }
CornerResult build_corner(CornerSnapshot& input) {
    CornerResult result; result.input = input;
    if(input.route&&input.submap&&same_target(*input.route,input.map_id,input.target,input.goal_map))
        result.index=build_beacon_corner_index(*input.submap,input.route->phases,
            input.route->blocking_party>=0||input.route->npc_approach,&world_of_cell,input.cancelled);
    if (input.route && input.submap && return_door_plan(*input.route)) {
        const auto& arrival = input.route->phases.front().cells.front();
        Corner step;
        corner_of(*input.submap, input.route->phases, arrival, step, input.cancelled);
        if (step.found)
            for (auto& entry : result.index.entries)
                if (entry.cell == arrival) entry.corner = step;
    }
    return result;
}
CornerState cached_corner(const baked::Submap* sm, int map_id, const Cell& at,
                         const Cell& target, int goal_map, Corner& out,std::optional<Vec3> position={}) {
    if (!g_published_route || !same_target(*g_published_route, map_id, target, goal_map)) return CornerState::Missing;
    CornerSnapshot input{g_published_route, sm, at, target, map_id, goal_map};
    if (g_corner && same_corner(g_corner->input, input)) {
        const auto& index=g_corner->index;
        const auto zero=position&&!index.precision.empty()?world_of_cell(*sm,{at.layer,0,0}):Vec3{};
        const auto* corner=position&&!index.precision.empty()?index.find(at,(position->x-zero.x)/8.,(zero.y-position->y)/8.):index.find(at);
        if(!corner)return CornerState::Missing;
        out=*corner;
        return out.found?CornerState::Ready:CornerState::Missing;
    }
    if (g_corner_pending && same_corner(*g_corner_pending, input)) return CornerState::Pending;
    g_follow_owner.cancel();
    const auto epoch = g_follow_owner.epoch(); const auto generation = epoch->load();
    input.cancelled = [epoch,generation] { return epoch->load() != generation; };
    g_corner_pending = input;
    worker_job::start(g_follow_owner, input, &build_corner, [](CornerResult result) {
        if (!g_corner_pending || !same_corner(*g_corner_pending, result.input)) return;
        g_corner = std::move(result); g_corner_pending.reset();
    }, background::Lane::Navigation);
    return CornerState::Pending;
}
} // namespace

bool follow(void* map_handle, void* player, Vec3 target, TargetKind kind, Corner& out, int entity_id, int transportation_id)
{
    out = Corner{};
    if (!ffpr::system::is_field_navigation_ready()) return false;
    const baked::Submap* sm = current_submap(map_handle);
    if (!sm || !player) return false;
    return hooks::guarded_r("BakedNav.Follow", false, [&] {
        void* tr = unity::transform(player);
        if (!tr) return false;
        const Vec3 from = unity::local_position(tr);
        const Cell at = cell_of(*sm, from, sm->world ? 1 : player_layer(player,*sm));
        Cell target_cell = cell_of(*sm, target, 1);
        if(transportation_id>0&&g_published_route&&g_published_route->target_vehicle==transportation_id&&
           g_published_route->observed_target==target_cell)target_cell=g_published_route->target;
        const int map_id = planning_map_id();
        const auto state = g_published_route && g_published_route->ground_spot != (kind == TargetKind::GroundSpot)
            ? CornerState::Missing : cached_corner(sm, map_id, at, target_cell, map_id, out,from);
        if (state == CornerState::Pending) {out.pending=true;return false;}
        if (state == CornerState::Missing) {
            // No route yet, or the player has left it: plan one silently. A target without a
            // route is retried every two seconds, not on every ping.
            const double now = frame::now();
            if (g_follow_failed_at > 0 && now - g_follow_failed_at < kFollowRetrySeconds) return false;
            if (!request_pending()) {
                MapGoal goal; goal.map_id = map_id; goal.cell = target_cell;
                goal.entity_id = entity_id;goal.transportation_id=transportation_id;
                request_route(goal, kind, L"", [](PathInfo info) {
                    g_follow_failed_at = info.success && (info.walk_phases.empty()||!info.walk_phases.back().wait_for_npc) ? 0 : frame::now();
                }, false);
            }
            out.pending=request_pending();return false;
        }
        return true;
    });
}

bool walk_precision_edge(void* map_handle,void* player,const route_progress::PrecisionPoint& from,const route_progress::PrecisionPoint& to) {
    const auto* map=current_submap(map_handle);if(!map||player_layer(player,*map)!=from.layer||to.layer!=from.layer)return false;
    const auto path=precision_passages::read(*map);if(!path||!precision_passages::segment(from,to,*path))return false;
    void* transform=unity::transform(player);if(!transform)return false;
    const auto current=unity::local_position(transform);const auto zero=world_of_cell(*map,{from.layer,0,0});
    const Vec3 expected{zero.x+from.x2*8.f,zero.y-from.y2*8.f,current.z};
    if(std::abs(current.x-expected.x)>0.25f||std::abs(current.y-expected.y)>0.25f)return false;
    return native_position_walkable(player,{zero.x+to.x2*8.f,zero.y-to.y2*8.f,current.z});
}

bool walk_edge(void* map_handle, void* player, const Cell& from, const Cell& to, bool goal_edge,
               route_progress::VehicleAction vehicle_action, int transportation_id, unity::Vec2* centered_axis)
{
    const baked::Submap* sm = current_submap(map_handle);
    if (!sm) return false; // missing bake is a data bug; do not approve an unknown edge
    const auto& g = baked::grids(*sm);
    baked_route::Request req;
    req.submap = sm;
    req.start = from;
    req.goals = {to};
    req.passages = game::flags().has_hidden_passages;
    world_mode(req);
    const bool ffv_flight = game::is(game::Id::FF5) && sm->world &&
        ff5_flight(req.transportation_id,req.vehicle_type);
    const bool ffvi_flight = sm->world && ff6_airship(req.vehicle_type);
    if ((ffv_flight || ffvi_flight) && vehicle_action == route_progress::VehicleAction::None) {
        // The single-edge request uses the next tile as its goal. In flight
        // that does not mean entering the town, even when it has a ground exit.
        // Use the planner's airborne goal policy until the native landing.
        req.goals_open = false;
        req.terminal_goal = ffv_flight && goal_edge && air_transitions::rift_flight_contact(
            static_cast<int>(game::current()),sm->first_map_id,req.transportation_id,to.x,to.y);
    }
    if (game::is(game::Id::FF5) && sm->first_map_id == ff5_merged_world::map &&
        (req.transportation_id == ff5_boko_lap::mount || ffv_flight) &&
        vehicle_action == route_progress::VehicleAction::None && ff5_merged_world::static_foot_contact(to.x,to.y)) {
        req.goals_open = false;
        req.terminal_goal = true;
    }
    // Reuse the native movement collision query for this single edge. The game
    // owns moving NPCs, gates and directional collisions; never scan a map here.
    void* transform = unity::transform(player);
    if (!transform) return false;
    auto position = unity::local_position(transform);
    int dx = to.x - from.x, dy = to.y - from.y;
    if (baked::wrap_width(*sm)>0 && std::abs(dx) > 1) dx = dx > 0 ? -1 : 1;
    if (baked::wrap_height(*sm)>0 && std::abs(dy) > 1) dy = dy > 0 ? -1 : 1;
    if (centered_axis) {
        if (from.layer != to.layer || std::abs(dx) + std::abs(dy) != 1 || cell_of(*sm,position,from.layer) != from)
            return false;
        const auto center = world_of_cell(*sm,to);
        *centered_axis = {(center.x-position.x)/kTile,(center.y-position.y)/kTile};
        position.x = center.x;
        position.y = center.y;
    } else {
        position.x += dx * kTile;
        position.y -= dy * kTile;
    }
    if (!native_position_walkable(player, position)) return false;
    // Stairs may be open on either the incoming or outgoing layer, just like the planner.
    const Cell incoming{from.layer, to.x, to.y};
    const bool open = baked_route::open(req, g, to) ||
        (from.layer != to.layer && baked_route::open(req, g, incoming));
    bool boundary = false;
    const auto* transport = baked::transport(transportation_id);
    if (sm->world && transport && std::abs(dx) + std::abs(dy) == 1) {
        auto foot = req; foot.vehicle_group = foot.vehicle_type = foot.landing_group = 0;
        if (vehicle_action == route_progress::VehicleAction::WalkOff && field::current_vehicle().id == transportation_id) {
            boundary = baked_route::transport_layer_open(req,g,transport->group,from.x,from.y) && baked_route::open(foot, g, to) &&
                (transport->landing_group <= 0 || baked::group_lands(transport->landing_group, baked_route::terrain_at(foot,g,to.x,to.y)));
        } else if (vehicle_action == route_progress::VehicleAction::WalkOn) {
            // The planned parked-vehicle edge was captured by the route worker.
            // Native collision above still owns boarding availability; do not
            // enumerate every live vehicle again on each input-axis callback.
            boundary = boarding_approach::allowed(foot,*transport,from,to) && baked_route::transport_layer_open(req,g,transport->group,to.x,to.y);
        }
    }
    // Native exit/town cells can be closed in the static grid and explicitly entered as a
    // route goal. Keep that planner rule only for the final edge; live gates still veto it.
    return baked_route::edge_allowed(req, g, from, to) && (open || goal_edge || boundary);
}

// --- other floors (user, 2026-10-11) ---------------------------------------------------------
// "Current map" lists what is on the other floors too, and a route to one of them (or to a
// target cut off on this floor) goes on after the transition: the destination is remembered and
// the next leg is spoken from where the player arrives, until a leg ends at it. Before this the
// player was told which exit to take and then lost the destination, which was no longer in the
// list on the other side.
namespace {

struct Floor { const baked::Submap* submap; int map_id; int depth=0; };

bool ff6_inventory_boundary(int map_id, const Edge& edge)
{
    if (!edge.warp || edge.dest_point != 1) return false;
    const int event = edge.object->entity_id();
    // These travel scenes connect separate locations, even though the route
    // planner can use their real transitions.
    return (map_id == 430 && edge.dest_map_id == 180 && event == 24) ||
        ((map_id == 431 || map_id == 631) && edge.dest_map_id == 119 && event == 155);
}

/// The sub-maps reachable from `here` through exits and warps without crossing a world map,
/// each with the map id it was reached by (the exit's, so the floor's own title), in
/// breadth-first order; `here` itself is not included.
std::vector<Floor> connected_floors(const baked::Submap* here, int here_map_id, map_state::Resolver& state,
                                  const std::function<bool()>& cancelled = {}, bool inventory = false)
{
    std::vector<Floor> out;
    if (!here || here->world) return out;
    const bool ff5_inventory = inventory && baked::game_number() == 5;
    const bool ff6_inventory = inventory && baked::game_number() == 6;
    const bool kuza_inventory = ff5_inventory && ff5_kuza::floor(here_map_id);
    const auto merged = kuza_inventory ? state.scenario_value(ff5_kuza::merged_world_flag) : std::nullopt;
    std::vector<int> seen{baked::submap_index(here)};
    std::vector<Floor> queue{Floor{here, here_map_id}};
    for (size_t qi = 0; qi < queue.size() && queue.size() < static_cast<size_t>(kMaxVisitedMaps); ++qi) {
        if (cancelled && cancelled()) return {};
        const Floor f = queue[qi];
        for (const Edge& e : edges_of(baked::grids(*f.submap), f.map_id)) {
            if (ff6_inventory && ff6_inventory_boundary(f.map_id, e)) continue;
            // Kuza's seal scene cuts to the Rift. That scene does not make
            // the Rift's rooms part of the castle's cross-floor listings.
            const bool seal_scene_return = f.map_id == 346 && e.dest_map_id == 345 && e.dest_point == 1;
            if (ff5_inventory && (ff5_kuza::floor(e.dest_map_id) != kuza_inventory ||
                (merged && !seal_scene_return && !ff5_kuza::active_floor(e.dest_map_id, *merged == 1)))) continue;
            if (!state.active(*f.submap, *e.object)||state.consumed(*f.submap,*e.object)) continue;
            const baked::Submap* dest = baked::submap_by_map_id(e.dest_map_id);
            if (!dest || dest->world) continue;
            const int idx = baked::submap_index(dest);
            if (std::find(seen.begin(), seen.end(), idx) != seen.end()) continue;
            seen.push_back(idx);
            queue.push_back(Floor{dest, e.dest_map_id,f.depth+1});
            out.push_back(Floor{dest, e.dest_map_id,f.depth+1});
        }
    }
    return out;
}

// Only the remote listing consumes this set. The full directed graph and native
// door/PointIn objects remain unchanged for every route and current-floor row.
std::unordered_set<const baked::Object*> remote_return_doors(const baked::Submap* here,int map_id,
    const std::vector<Floor>& floors,map_state::Resolver& state,const std::function<bool()>& cancelled) {
    std::unordered_set<const baked::Object*> hidden;
    if(floors.empty())return hidden;
    std::vector<Floor> all{{here,map_id,0}};all.insert(all.end(),floors.begin(),floors.end());
    std::map<int,int> depth;
    for(const auto& floor:all)depth[baked::submap_index(floor.submap)]=floor.depth;
    struct Arrival {baked_route::Cell cell;int count=0,direction=0;};
    std::map<std::pair<int,int>,Arrival> points;
    std::vector<remote_exits::Door> doors;
    std::vector<const baked::Object*> originals;
    for(const auto& floor:all){
        if(cancelled&&cancelled())return {};
        const int source=baked::submap_index(floor.submap);
        const auto& grid=baked::grids(*floor.submap);
        for(const auto& original:grid.objects){
            if(cancelled&&cancelled())return {};
            const bool scripted_return=floor.depth>0&&baked::world_exit(original)&&
                !(original.d&(baked::kAutomaticCurrent|baked::kBlackjackSavedFlight))&&
                baked::submap_by_map_id(original.a)==here;
            if(original.type!=baked::ObjType::PointIn&&original.type!=baked::ObjType::GotoMap&&!scripted_return)continue;
            if(!state.active(*floor.submap,original)||state.consumed(*floor.submap,original))continue;
            const auto object=state.effective(*floor.submap,original);
            if(object.tx<0||object.ty<0||object.tx>=grid.width||object.ty>=grid.height)continue;
            if(object.type==baked::ObjType::PointIn){
                auto& point=points[{source,object.a}];point.cell={object.layer,object.tx,object.ty};point.direction=object.b;++point.count;
                continue;
            }
            const auto* destination=baked::submap_by_map_id(object.a);
            const int target=destination?baked::submap_index(destination):-1;
            const auto level=depth.find(target);
            remote_exits::Door door;door.source=source;door.destination=target;door.source_depth=floor.depth;
            door.destination_depth=level==depth.end()?-1:level->second;door.footprint=object;
            door.known=destination&&!destination->world&&state.known(*floor.submap)&&state.known(*destination);
            // Both equipment-shop doors come back onto the same Karnak town
            // street. Still require their individual native reciprocal pair.
            door.paired_current_return_redundant=game::is(game::Id::FF5)&&map_id==87&&floor.map_id==88;
            doors.push_back(door);originals.push_back(&original);
        }
    }
    for(auto& door:doors){
        const auto at=points.find({door.destination,door.footprint.b});
        // Unlike route fallback, suppression requires exactly one explicit
        // active PointIn with this ID; missing/duplicate defaults stay visible.
        if(at!=points.end()&&at->second.count==1){door.arrival=at->second.cell;door.arrival_direction=at->second.direction;}
    }
    const auto mask=remote_exits::return_mask(doors,cancelled);
    for(size_t i=0;i<mask.size();++i)if(mask[i])hidden.insert(originals[i]);
    return hidden;
}


} // namespace

std::vector<RemoteObject> connected_objects(void* map_handle)
{
    const baked::Submap* here = current_submap(map_handle);
    if (!here || here->world) return {};
    map_state::Resolver state;
    return connected_objects_snapshot(planning_map_id(), state);
}
std::vector<RemoteObject> connected_objects_snapshot(int map_id, map_state::Resolver& state, std::function<bool()> cancelled)
{
    std::vector<RemoteObject> out;
    if (!prepared()) return out;
    const baked::Submap* here = baked::submap_by_map_id(map_id);
    if (!here || here->world) return out;
    return hooks::guarded_r("BakedNav.ConnectedObjects", out, [&] {
        state.set_loaded_floor(map_id);
        const std::vector<Floor> floors = connected_floors(here, map_id, state, cancelled, true);
        const auto returns=remote_return_doors(here,map_id,floors,state,cancelled);
        // The north mines set the chase trigger's position and visibility on
        // entry. Until that floor loads, advertise its verified arrival point.
        const bool chase_north = narshe_chase_approach_pending(state);
        for (const Floor& f : floors) {
            const bool chase_entrance = chase_north && f.map_id == kNarsheNorthMines;
            const baked::Grids& g = baked::grids(*f.submap);
            for (const baked::Object& original : g.objects) {
                if (cancelled && cancelled()) return std::vector<RemoteObject>{};
                if (f.map_id == ff5_istory_b5::map && baked::game_number() == 5 &&
                    original.type == baked::ObjType::Entity) {
                    const auto raw = baked::object_identifier(original);
                    if (const auto* chest = ff5_istory_b5::chest(baked::game_number(),f.map_id,original.entity_id(),raw)) {
                        const auto opened = istory_b5_opened(*f.submap,state,*chest);
                        if ((original.entity_id() == chest->opened_actor) == opened.value_or(false)) {
                            RemoteObject row;
                            row.map_id = f.map_id;
                            row.entity_id = original.entity_id();
                            row.cell = chest->cell;
                            row.type = baked::ObjType::TreasureBox;
                            row.raw_name = raw;
                            row.content_id = chest->content;
                            row.opened = opened;
                            out.push_back(std::move(row));
                        }
                        continue;
                    }
                }
                if (!state.active(*f.submap, original)||state.consumed(*f.submap,original)) continue;
                const auto o=state.effective(*f.submap,original);
                if (o.tx>=g.width || o.ty>=g.height || o.tx+o.tw<=0 || o.ty+o.th<=0) continue;
                RemoteObject r;
                r.map_id = f.map_id;
                r.cell = Cell{o.layer, o.tx, o.ty};
                r.type = o.type;
                r.raw_name = baked::object_identifier(o);
                r.group = baked::str(o.group);
                r.entity_id = o.entity_id();
                if (baked::game_number() == 6) {
                    namespace gate = ffpr::ff6::sealed_gate;
                    const bool approach = gate::gate_trigger(r.map_id, r.entity_id, int(r.type));
                    if (approach || gate::gate_barrier(r.map_id, r.entity_id, int(r.type))) {
                        if (approach ? state.scenario_value(gate::gate_scene) != 1 : r.entity_id == gate::blocked_gate) {
                            r.event_type = L"Interactive Object";
                            out.push_back(std::move(r));
                        }
                        continue;
                    }
                }
                switch (o.type) {
                case baked::ObjType::PointIn:
                    if (!chase_entrance || o.a != kNarsheChaseArrival) continue;
                    r.event_type = L"Event";
                    break;
                case baked::ObjType::NPC:
                case baked::ObjType::ShopNPC:
                    if (!(o.d & (4 | 8))) continue;   // neither script nor action: scenery (the live rule)
                    r.shop = o.type == baked::ObjType::ShopNPC;
                    r.scripted = (o.d & 4) != 0;
                    break;
                case baked::ObjType::TreasureBox:
                    if (filter_worker::shop_display_chest(baked::game_number(),f.map_id,r.entity_id)) continue;
                    r.opened = state.treasure_opened(*f.submap, o);
                    r.pickup=baked::pickup_treasure(o);
                    if(r.pickup && r.opened.value_or(false))continue;
                    r.content_id = o.chest_content_id();
                    break;
                case baked::ObjType::SavePoint:
                    break;
                case baked::ObjType::Entity: {
                    const auto state = ff6_narshe::chest_state(baked::game_number(), f.map_id, r.entity_id, r.raw_name,
                        r.cell.layer, r.cell.x, r.cell.y);
                    if (state != ff6_narshe::ChestState::Other) {
                        r.type = baked::ObjType::TreasureBox;
                        r.opened = state == ff6_narshe::ChestState::Open;
                        r.locked_chest = state == ff6_narshe::ChestState::Locked;
                        break;
                    }
                    if (ff6_phantom_train::scripted_chest(baked::game_number(), f.map_id, r.entity_id, r.raw_name)) {
                        r.type = baked::ObjType::TreasureBox;
                        r.opened = false;
                        break;
                    }
                    [[fallthrough]];
                }
                // Animated manual objects (including III's Lute/Fang) have the
                // same action/script contract; their animation is not scenery.
                case baked::ObjType::AnimEntity:
                    if (!(o.d & (4 | 8))) continue; // scripted/actionable; never empty decoration
                    // Current-floor detection already promotes these reviewed
                    // physical transfers (VI's roller/duct included). Retain
                    // that exact identity/category on other floors as well.
                    if(const auto* exit=baked::world_exit_at(g,o.entity_id(),r.raw_name,o.tx,o.ty);exit&&!(exit->d&baked::kAutomaticCurrent)) {
                        r.redundant_return=returns.contains(exit);
                        r.world_exit=true;r.dest_map_id=exit->a;
                    } else r.event_type = L"Interactive Object";
                    break;
                case baked::ObjType::Event:
                case baked::ObjType::RandomEvent:
                case baked::ObjType::SwitchEvent:
                    if (!o.a && !o.b) continue;
                    if (baked::game_number() == 6) {
                        const auto* branch = ff6_scripted_exits::branch(f.submap->first_map_id, r.entity_id, r.raw_name);
                        if (branch && baked::world_exit_at(g, r.entity_id, r.raw_name, o.tx, o.ty, branch->before)) {
                            r.dest_map_id = branch->destination(state.scenario_value(branch->receipt));
                            r.world_exit = true;
                            break;
                        }
                    }
                    if (baked::game_number() == 5 && o.type == baked::ObjType::Event) {
                        const auto* passage = ff5_kuza::passage(f.map_id, o.entity_id());
                        if (passage && o.a == passage->script) {
                            const auto merged = state.scenario_value(ff5_kuza::merged_world_flag);
                            r.world_exit = true;
                            r.dest_map_id = passage->destination(merged == 1);
                            break;
                        }
                        if (ff5_kuza::sealed_room_exit(f.map_id,o.entity_id()) && o.a == ff5_kuza::sealed_room_script) {
                            const auto destination=ff5_kuza::sealed_room_destination([&](int id) { return state.scenario_value(id); });
                            if (destination && *destination > 0) {
                                r.world_exit = true;
                                r.dest_map_id = *destination;
                                break;
                            }
                        }
                    }
                    if(const auto* exit=baked::world_exit_at(g,o.entity_id(),r.raw_name,o.tx,o.ty);exit&&!(exit->d&baked::kAutomaticCurrent)) {
                        r.redundant_return=returns.contains(exit);
                        r.world_exit=true;r.dest_map_id=exit->a;
                    } else if (baked::branching_world_exit_at(g,o.entity_id(),r.raw_name,o.tx,o.ty)) {
                        r.world_exit=true;r.dest_map_id=0;
                    } else r.event_type = L"Event";
                    break;
                case baked::ObjType::TelepoPoint:
                    // Native MapManager.CreateEntity returns null for type20
                    // in all six games. These are Teleport return-cache metadata,
                    // paired with a real GotoMap/PointIn, not playable destinations.
                    continue;
                case baked::ObjType::TransportationEventAction:
                    if (!o.a && !o.b) continue;
                    // The bake prefixes this type's name with transport IDs for
                    // movement rules. Labels and existing pad grouping use the name.
                    r.event_type = L"Event";
                    break;
                case baked::ObjType::Warp:
                    // The original trigger and its routing arc describe one event.
                    // Both crane banks belong to the same moving native actor.
                    if (o.d & baked::kFactoryCrane) continue;
                    if (std::any_of(g.objects.begin(), g.objects.end(), [&](const auto& original) {
                        return original.type != baked::ObjType::Warp && original.entity_id() == o.entity_id() &&
                            original.group == o.group && original.tx == o.tx && original.ty == o.ty;
                    })) continue;
                    r.event_type = (o.d&255) == 1 ? L"Event" : L"Interactive Object";
                    break;
                case baked::ObjType::GotoMap:
                    // The mask belongs to the list. All native routing edges remain.
                    if(o.a<=0||returns.contains(&original))continue;
                    r.dest_map_id = o.a;
                    r.dest_point = o.b;
                    break;
                default:
                    continue;
                }
                out.push_back(r);
            }
        }
        LOGF("[BakedNav] other floors of map %d: %zu floors, %zu objects", map_id, floors.size(), out.size());
        return out;
    });
}

#include "world_map_inventory.inl"

namespace {
// The native Player row and a remembered craft on another map both describe
// walking here. An actual or unknown-map local vehicle remains out of scope.
bool remote_foot_context(const baked::Submap& here) {
    if(!g_route_snapshot)return false;
    const auto& vehicle=g_route_snapshot->vehicle;
    return !vehicle.valid||vehicle.type<=1||(vehicle.map_id>0&&vehicle.map_id!=planning_map_id());
}
// Recognize the prior ordinary door leg independently of its pending receipt:
// a missing/changed receipt must invalidate that leg, while Warp and vehicle
// plans stay on their established planner and lifecycle paths.
bool remote_door_candidate(const baked::Submap& here) {
    if(!g_route_snapshot||!g_active||!g_active->valid||here.world||!remote_foot_context(here)||
       g_active->requires_trap||g_active->blocking_party>=0||g_active->npc_approach||
       g_active->next_map_id<=0||g_active->map_id!=planning_map_id()||g_active->goal_map_id==planning_map_id()||
       (g_pending&&g_pending->incoming_trap)||enterprise_conversion_plan(*g_active)||g_active->phases.empty()||
       g_active->phases.back().cells.empty())return false;
    const auto* destination=baked::submap_by_map_id(g_active->goal_map_id);
    if(!destination||destination->world)return false;
    for(const auto& phase:g_active->phases)if(phase.transportation_id!=0||phase.vehicle_before!=route_progress::VehicleAction::None)return false;
    const Cell end=g_active->phases.back().cells.back();bool door=false;
    for(const auto& object:baked::grids(here).objects) {
        if(planning_cancelled()){invalidate_active();return false;}
        if(!object.contains(end.x,end.y)||object.a!=g_active->next_map_id)continue;
        if(object.type==baked::ObjType::Warp)return false;
        if(object.type==baked::ObjType::GotoMap)door=true;
    }
    return door;
}
// Preserve a walked indoor remote leg only while the same owned destination,
// exact first-hop receipt and every remaining native edge are still valid.
// No native objects leave the captured snapshot and no worker is waited on.
bool keep_remote_foot_leg(const baked::Submap& here,const MapGoal& goal,TargetKind kind,PathInfo& out) {
    if(!g_route_snapshot||!g_active||!g_pending||here.world||g_active->map_id!=planning_map_id()||
       g_active->goal_map_id!=goal.map_id||!(g_active->target==goal.cell)||!g_active->valid||
       g_active->next_map_id<=0||g_active->requires_trap||g_active->blocking_party>=0||g_active->npc_approach||enterprise_conversion_plan(*g_active)||
       g_active->transportation_id!=(g_route_snapshot->vehicle.valid?g_route_snapshot->vehicle.id:0)||
       !remote_foot_context(here)||g_active->vehicle_shortcuts!=g_route_snapshot->vehicle_shortcuts||
       g_active->target_vehicle!=goal.transportation_id||!g_pending->valid||g_pending->kind!=kind||
       g_pending->goal.map_id!=goal.map_id||!(g_pending->goal.cell==goal.cell)||
       g_pending->goal.entity_id!=goal.entity_id||g_pending->goal.raw_name!=goal.raw_name||
       g_pending->goal.transportation_id!=goal.transportation_id||g_pending->goal.allow_world_transit!=goal.allow_world_transit||
       g_active->allow_world_transit!=goal.allow_world_transit)return false;
    for(const auto& phase:g_active->phases)if(phase.transportation_id!=0||phase.vehicle_before!=route_progress::VehicleAction::None)return false;
    const auto* destination=baked::submap_by_map_id(goal.map_id);
    if(!destination||destination->world||g_pending->incoming_trap||!g_pending->incoming_transition)return false;
    const auto& receipt=g_pending->incoming_transition;
    if(!receipt||receipt->destination!=g_active->next_map_id||baked::submap_by_map_id(receipt->map_id)!=&here)return false;
    const auto& g=baked::grids(here);auto state=planning_state();const baked::Object* hop=nullptr;
    for(const auto& o:g.objects) {
        if(planning_cancelled())return false;
        if(o.type!=baked::ObjType::GotoMap||o.entity_id()!=receipt->entity_id||
           o.tx!=receipt->x||o.ty!=receipt->y||(o.a!=receipt->destination&&!(o.a==-1&&receipt->destination==planning_map_id()))||
           !state.active(here,o)||state.consumed(here,o))continue;
        const auto* dest=baked::submap_by_map_id(receipt->destination);const auto* arrival=dest?point_in(*dest,o.b,state):nullptr;
        if(arrival&&Cell{arrival->layer,arrival->tx,arrival->ty}==receipt->arrival){hop=&o;break;}
    }
    if(!hop)return false;
    const Cell start=cell_of(here,snapshot_position(),snapshot_layer());std::vector<Phase> rest;
    if(!remaining_from(*g_active,start,rest)||rest.empty()||rest.back().cells.empty()||!(rest.back().cells.back()==receipt->entry))return false;
    auto req=walk_request(here,start);const auto live=live_blockers(here,g,{});
    req.blocked=live.hard();req.directional=live.directional;live.apply_transport(req);req.live_hazards=true;req.hazards=live.triggers;
    req.live_traps=true;req.traps=live.traps;req.ignore_hazards=true;req.goals={receipt->entry};req.goals_open=true;
    if(receipt->entry.layer!=hop->layer||!hop->contains(receipt->entry.x,receipt->entry.y))return false;
    auto blocked=[&](const Cell& c){return std::any_of(req.blocked.begin(),req.blocked.end(),[&](const Cell& b){return b.x==c.x&&b.y==c.y&&(b.layer<0||b.layer==c.layer);});};
    Cell prior=start;bool first=true;
    for(const auto& phase:rest) {
        if(phase.cells.empty()||!(phase.cells.front()==prior))return false;
        for(const auto& c:phase.cells) {
            if(planning_cancelled()||!baked::in_bounds(g,c.x,c.y)||blocked(c))return false;
            const bool final=c==receipt->entry;
            if(baked_route::trap_cell(req,g,c))return false;
            if(first){first=false;if(baked_route::terminal_transition(req,g,c)&&!final)return false;continue;}
            if(c==prior)continue;
            if(baked_route::layer_after_step(here,g,prior,c.x,c.y)!=c.layer||!baked_route::edge_allowed(req,g,prior,c)||
               (!baked_route::open(req,g,c)&&!(c.layer!=prior.layer&&baked_route::open(req,g,{prior.layer,c.x,c.y}))&&!final))return false;
            prior=c;
        }
    }
    fill_result(here,rest,out);out.required_trap=g_active->requires_trap;out.next_map_id=g_active->next_map_id;
    for(const auto& phase:rest) {
        const auto movement=phase_movement(req,phase);
        if(event_on_route(phase.cells,live.triggers,{receipt->entry},&movement)){out.event_on_route=true;break;}
    }
    return true;
}
}

namespace {
#include "world_map_journey.inl"
#include "world_air_journey.inl"
#include "underwater_interior_journey.inl"
NautilusJourney ff5_istory_approach(const MapGoal& goal, const SubmersibleMaps& pair);
bool try_world_journey(const MapGoal& goal,TargetKind kind,const std::wstring& name,PathInfo& out) {
    if(!g_route_snapshot)return false;
    const auto* here=g_route_snapshot->submap;const auto* there=baked::submap_by_map_id(goal.map_id);
    if(!here||!there||!here->world)return false;
    const bool ff5=game::is(game::Id::FF5);
    const auto pair=ff5?ff5_submarine_pair(planning_map_id()):SubmersibleMaps{};
    if(ff5&&(!pair.surface||goal.transportation_id||goal.avoid_other_events))return false;
    if(there->world&&kind!=TargetKind::Transition&&!ff5)return false;
    auto target=goal;
    if(ff5&&there->world&&target.cells.empty())target.cells=goals_for(*there,target.cell,kind).cells;
    if(ff5&&there->world&&target.cells.empty())return false;
    auto journey=ff5 ? ff5_istory_approach(goal,pair) : NautilusJourney{};
    if(!journey.found)
        journey=there->world?(ff5?ff5_submersible_world_journey(target,pair):world_map_journey(target)):
            underwater_interior_journey(target,kind);
    if(!journey.found)return false;
    const int map_id=planning_map_id();out=PathInfo{};
    set_active(map_id,goal.cell,goal.map_id,journey.phases,journey.next_map);
    fill_result(*here,journey.phases,out);out.next_map_id=journey.next_map;
    remember_destination(goal,kind,name);
    if(!journey.next_map) {
        // Takeoff changes the current model at this tile. The next request
        // receives the aircraft's actual state before issuing a flight leg.
        g_route_snapshot->active.key_approach=true;
        if(g_pending){g_pending->incoming_transition.reset();g_pending->incoming_trap.reset();}
        return true;
    }
    if(g_pending) {
        g_pending->incoming_trap.reset();
        g_pending->incoming_transition=TrapVisit{map_id,journey.entity,journey.next_map,journey.crossing.x,journey.crossing.y,
            journey.crossing,journey.arrival};
    }
    return true;
}
}

bool route_to_goal(void* map_handle, void* player, const MapGoal& goal_in, TargetKind kind, const std::wstring& name,
                   PathInfo& out)
{
    out = PathInfo{};
    const baked::Submap* here = current_submap(map_handle);
    const baked::Submap* there = baked::submap_by_map_id(goal_in.map_id);
    if (!here || !there || (!player && !g_route_snapshot)) {
        out.error = L"No path found";
        return false;
    }
    if (here != there && goal_in.entry_point > 0) {
        auto state = planning_state();
        const bool arvis_return = game::is(game::Id::FF6) && goal_in.storyline &&
            goal_in.map_id == 17 && goal_in.entity_id == 13 && goal_in.entry_point == 2;
        const bool arvis_departure = game::is(game::Id::FF6) && goal_in.storyline &&
            here == baked::submap_by_map_id(17) && goal_in.map_id == 23 && goal_in.entity_id == 1 &&
            goal_in.entry_point == 1 && state.scenario_value(138) == 1 && state.scenario_value(142) == 0;
        const bool narshe_cliff_approach = game::is(game::Id::FF6) && goal_in.storyline &&
            goal_in.map_id == 18 && goal_in.entry_point == 1 && state.scenario_value(353) == 1;
        const baked::Object* exit = nullptr;
        const bool observation_post_departure = game::is(game::Id::FF6) && goal_in.storyline &&
            goal_in.map_id == 162 && goal_in.entity_id == 19 && goal_in.entry_point == 1 &&
            state.scenario_value(207) == 1 && state.scenario_value(217) == 0;
        // Retain the native event identity for the future airborne approach.
        // Reducing it to a floor entry first loses the helm departure leg.
        if (observation_post_departure && here->first_map_id >= 119 && here->first_map_id <= 124 &&
            hooks::guarded_r("BakedNav.BlackjackDeparture", false, [&] {
                return try_blackjack_journey(goal_in, kind, name, out, true);
            })) return true;
        const bool post_from_air = observation_post_departure && here->first_map_id == 1 &&
            ff6_airship(planning_vehicle().type);
        if (observation_post_departure && (here->first_map_id == 14 || here->first_map_id == 3 || post_from_air)) {
            // Leave the elder's house by its actual front door, then take
            // the south road. The world leg can read the parked Blackjack
            // after it loads. In flight, use the native PointIn 1 entrance
            // directly and keep the landing and foot approach in one route.
            const auto& objects = baked::grids(*here).objects;
            const auto found = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                if (post_from_air)
                    return object.type == baked::ObjType::GotoMap && object.a == 162 && object.b == 1 &&
                        state.active(*here, object) && !state.consumed(*here, object);
                if (here->first_map_id == 14)
                    return object.type == baked::ObjType::GotoMap && object.entity_id() == 1 && object.a == 3 &&
                        object.b == 9 && state.active(*here, object);
                return baked::world_exit(object) && object.entity_id() == 329 && object.a == 1 && object.b == 1 &&
                    state.active(*here, object);
            });
            if (found != objects.end()) exit = &*found;
        } else if (narshe_cliff_approach && (here->first_map_id == 3 || here->first_map_id == 17)) {
            // From the mine bridge, Arvis's rear door enters an isolated
            // side of town. Leave through his front door, then walk to the
            // northern trail instead of projecting a shortcut through shops.
            const bool arvis_house = here->first_map_id == 17;
            const auto& objects = baked::grids(*here).objects;
            const auto found = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                return object.type == baked::ObjType::GotoMap && object.entity_id() == (arvis_house ? 3 : 66) &&
                    object.a == (arvis_house ? 3 : 18) && object.b == (arvis_house ? 12 : 1) &&
                    state.active(*here, object);
            });
            if (found != objects.end()) exit = &*found;
        } else if (arvis_departure) {
            // The front door lands on the Upper street that leads out of
            // Narshe. The rear Ground door routes back into the house.
            const auto& objects = baked::grids(*here).objects;
            const auto found = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                return object.type == baked::ObjType::GotoMap && object.entity_id() == 3 &&
                    object.a == 3 && object.b == 12 && state.active(*here, object);
            });
            if (found != objects.end()) exit = &*found;
        } else if (arvis_return) {
            // The cave's east exit puts the party on the bridge. The
            // bridge changes layer before the ground-side door to Arvis.
            const bool mines = here == baked::submap_by_map_id(317);
            const bool bridge = here == baked::submap_by_map_id(3);
            if (mines || bridge) {
                const auto& objects = baked::grids(*here).objects;
                const auto found = std::find_if(objects.begin(), objects.end(), [&](const auto& object) {
                    return object.type == baked::ObjType::GotoMap &&
                        (mines ? object.entity_id() == 1 && object.a == 3 && object.b == 14 :
                            object.entity_id() == 188 && object.a == 17 && object.b == 2) && state.active(*here, object);
                });
                if (found != objects.end()) exit = &*found;
            }
        }
        const auto* entry = exit ? exit : point_in(*there, goal_in.entry_point, state);
        if (!entry) {
            invalidate_active();
            clear_pending();
            out.error = L"No path found";
            return true;
        }
        auto approach = goal_in;
        const auto approach_kind = exit ? TargetKind::Transition : TargetKind::Spot;
        if (exit) approach.map_id = planning_map_id();
        // World entrances can be on the bottom object layer, while the party
        // approaches them on the world movement layer.
        approach.cell = {exit && here->world ? 1 : entry->layer, entry->tx, entry->ty};
        approach.cells.clear();
        approach.entity_id = exit ? exit->entity_id() : -1;
        approach.raw_name = exit ? baked::object_identifier(*exit) : std::wstring{};
        approach.examine = false;
        approach.object_type = exit ? static_cast<int>(exit->type) : -1;
        approach.entry_point = 0;
        // Keep the same transition history while the planner proves the
        // entrance leg. Retain the actual contact for map arrival and Autowalk.
        if (g_pending && g_pending->valid && g_pending->goal.map_id == goal_in.map_id &&
            g_pending->goal.entity_id == goal_in.entity_id && g_pending->goal.raw_name == goal_in.raw_name &&
            g_pending->goal.entry_point == goal_in.entry_point) {
            g_pending->goal = approach;
            g_pending->kind = approach_kind;
        }
        const bool result = route_to_goal(map_handle, player, approach, approach_kind, name, out);
        if (exit && result && out.success && !out.next_map_id && !out.npc_approach && out.blocking_party < 0) {
            const auto* destination = baked::submap_by_map_id(exit->a);
            const auto* arrival = destination ? point_in(*destination, exit->b, state) : nullptr;
            if (!arrival || out.required_trap || out.walk_phases.empty() ||
                out.walk_phases.back().manual_after || out.walk_phases.back().cells.empty() ||
                out.walk_phases.back().cells.back().layer != approach.cell.layer ||
                !exit->contains(out.walk_phases.back().cells.back().x, out.walk_phases.back().cells.back().y)) {
                invalidate_active();
                clear_pending();
                out = {};
                out.error = L"No path found";
                return true;
            }
            // A same-floor exit selection normally ends at the doorway.
            // This Storyline leg needs its actual arrival to continue the walk.
            auto& final = out.walk_phases.back();
            const auto departure = final.cells.back();
            auto destination_name = map_name_of(exit->a);
            if (baked::game_number() == 6 && exit->type == baked::ObjType::GotoMap)
                ff6_narshe::append_arrival(destination_name, ff6_narshe::arrival(planning_map_id(), exit->a, exit->b));
            final.action_after = TF(L"take the exit to {0}", {destination_name});
            fill_result(*here, out.walk_phases, out);
            out.next_map_id = exit->a;
            set_active(planning_map_id(), goal_in.cell, goal_in.map_id, out.walk_phases, out.next_map_id);
            remember_destination(goal_in, kind, name);
            if (g_pending) {
                g_pending->incoming_trap.reset();
                g_pending->incoming_transition = TrapVisit{here->first_map_id, exit->entity_id(), exit->a,
                    exit->tx, exit->ty, departure,
                    {destination->world ? 1 : arrival->layer, arrival->tx, arrival->ty}};
            }
        }
        if (g_pending && g_pending->valid && result && out.next_map_id > 0) {
            g_pending->goal = goal_in;
            g_pending->kind = kind;
            if (g_route_snapshot && g_route_snapshot->active.valid) {
                g_route_snapshot->active.target = goal_in.cell;
                g_route_snapshot->active.goal_map_id = goal_in.map_id;
            }
        }
        return result;
    }
    return hooks::guarded_r("BakedNav.RouteToGoal", false, [&] {
        if(try_blackjack_journey(goal_in,kind,name,out))return true;
        const int map_id = planning_map_id();
        if (game::is(game::Id::FF6) && map_id == 162 && goal_in.storyline &&
            goal_in.map_id == 162 && goal_in.entry_point == 1 &&
            goal_in.entity_id >= 18 && goal_in.entity_id <= 20) {
            const auto state = planning_state();
            if (state.scenario_value(207) == 1 && state.scenario_value(217) == 0 && state.scenario_value(225) == 0) {
                const auto ready = state.observation_post_party_ready();
                if (ready != true) {
                    invalidate_active();
                    clear_pending();
                    out.reason = T(ready == false ? L"Bring Terra and at least one other character in the active party.":
                        L"Story guidance is waiting for current game state.");
                    return true;
                }
            }
        }
        MapGoal goal = goal_in;
        if (const auto* current = kind == TargetKind::Infer ? istory_current(*there,goal) : nullptr) {
            auto state = planning_state();
            if (!state.active(*there,*current) || state.consumed(*there,*current)) {
                invalidate_active();
                clear_pending();
                out.reason = T(L"Destination is no longer available");
                return true;
            }
            goal.cell = {current->layer,current->tx,current->ty};
            goal.cells = {goal.cell};
        }
        const bool surgate_barrel = kind == TargetKind::Interact && surgate_barrel_goal(goal);
        // The elder occupies the only approach until the native receipt is
        // set. Apply the same unavailable result before a route across floors
        // can offer a first leg toward that blocked interaction.
        if (surgate_barrel && g_route_snapshot) {
            const auto receipt = g_route_snapshot->state.scenario_value(125);
            if (receipt != 1) {
                invalidate_active();
                clear_pending();
                out.error = L"No path found";
                if (receipt == 0) out.storyline_spoiler_key = L"Defeat Exdeath in his castle";
                return true;
            }
        }
        // The two cliff colliders block the only entrance to the treasure
        // cave until the switch's cutscene publishes ScenarioFlag2 101.
        // Report the usual unreachable result for targets on its far side.
        if (g_route_snapshot && game::is(game::Id::FF5) &&
            map_id >= 330 && map_id <= kDrakenvaleLowerCave && goal.map_id >= 340 && goal.map_id <= 342 &&
            g_route_snapshot->state.scenario_value(kDrakenvalePassageFlag) == 0) {
            invalidate_active();
            clear_pending();
            out.error = L"No path found";
            return true;
        }
        // A chest approach must reach a cell that can face the chest. Keep
        // the separate rules for animated pickups and other native actions.
        const auto* istory_chest = kind == TargetKind::Interact ?
            ff5_istory_b5::chest(baked::game_number(),goal.map_id,goal.entity_id,goal.raw_name) : nullptr;
        if (istory_chest && goal.cell == istory_chest->cell)
            goal.cells = {{goal.cell.layer,goal.cell.x,goal.cell.y+1}};
        if (surgate_barrel || istory_chest ||
            (kind == TargetKind::Interact && ordinary_chest_goal(baked::grids(*there), goal.cell, goal.entity_id)))
            goal.examine=true;
        std::vector<Cell> remote_npc_cells;
        if (kind == TargetKind::Infer && baked::game_number() == 6 && goal.map_id == kNarsheNorthMines &&
            goal.entity_id == kNarsheChaseArrival && goal.raw_name == L"PointIn") {
            // This Events row is a native landing cell. PointIns have their
            // own ID domain and never pass the live actor checks below.
            auto state = planning_state();
            const auto* arrival = narshe_chase_approach_pending(state) ? point_in(*there,kNarsheChaseArrival,state) : nullptr;
            if (!arrival || arrival->entity_id() != goal.entity_id || goal.cell != Cell{arrival->layer,arrival->tx,arrival->ty}) {
                out.reason = T(L"Destination is no longer available");
                invalidate_active();
                clear_pending();
                return true;
            }
            goal.cells = {goal.cell};
        } else if (goal.entity_id >= 0 && goal.transportation_id<=0) {
            auto state = planning_state();
            // While leaving Troia, the world initializer's Enterprise hide
            // call is opaque to the map projection. The very next native
            // command loads Kain's specific contact. Once the world actually
            // loads, the ordinary current-floor observation owns the actor.
            const bool zot_departure = game::is(game::Id::FF4) && goal.storyline &&
                goal.map_id == 1 && goal.entity_id == 135 && there != here &&
                state.scenario_value(38) == 1 && state.scenario_value(39) == 0 && !state.known(*there);
            bool active = false,matched=false,all_consumed=true, npc_identity=false;
            if (istory_chest && goal.cell == istory_chest->cell) {
                const auto opened = istory_b5_opened(*there,state,*istory_chest);
                active = (goal.entity_id == istory_chest->opened_actor) == opened.value_or(false);
            }
            const bool boko_checkpoint=game::is(game::Id::FF5) &&
                ff5_boko_lap::checkpoint(goal.map_id,goal.entity_id,goal.cell);
            // The remote list uses the initialized resident pose. Match its
            // layer as well as its footprint before checking visibility.
            const auto projected_npc_at_goal = [&](const baked::Object& object) {
                if (object.type != baked::ObjType::NPC && object.type != baked::ObjType::ShopNPC) return false;
                const auto placed = state.effective(*there,object);
                return placed.layer == goal.cell.layer && placed.contains(goal.cell.x,goal.cell.y);
            };
            for (const auto& object : baked::grids(*there).objects)
                if ((object.type == baked::ObjType::NPC || object.type == baked::ObjType::ShopNPC) &&
                    object.entity_id() == goal.entity_id &&
                    (goal.raw_name.empty() || baked::object_identifier(object) == goal.raw_name)) npc_identity=true;
            for (const auto& object : baked::grids(*there).objects)
                // Animated objects are physical interactions too (FFIII's
                // Eureka weapons and FFVI's four-ton weights). A remote goal
                // must not need the current-floor live-instance fallback.
                // Only graph metadata has a separate ID
                // domain; retain actual actor group/visibility/consumption.
                // Storyline can select the baked form of a native scripted
                // transfer. It still needs the exact active source group.
                if (object.type != baked::ObjType::TelepoPoint && object.type != baked::ObjType::PointIn &&
                    (object.type != baked::ObjType::Warp || (goal.storyline && !goal.raw_name.empty())) &&
                    object.entity_id() == goal.entity_id &&
                    (goal.raw_name.empty()||baked::object_identifier(object)==goal.raw_name) &&
                    (object.contains(goal.cell.x, goal.cell.y) ||
                     projected_npc_at_goal(object) ||
                     (boko_checkpoint && object.type == baked::ObjType::Event &&
                      state.effective(*there,object).contains(goal.cell.x,goal.cell.y)) ||
                     (surgate_barrel && object.type == baked::ObjType::Entity &&
                      state.effective(*there,object).contains(goal.cell.x,goal.cell.y)))) {
                    matched=true;
                    const bool used=state.consumed(*there,object);
                    all_consumed &= used;
                    const int title=static_cast<int>(game::current());
                    const bool projected_contact=there==here&&(air_transitions::saronia_entry(title,goal.map_id,object)||
                        air_transitions::rift_entry(title,goal.map_id,object)||ff5_catapult_pad(object));
                    const bool zot_contact = zot_departure && object.type == baked::ObjType::Entity &&
                        baked::str(object.group) == L"ev_e_0040";
                    const bool visible = projected_contact ? planning_object_active(*there,object) : state.active(*there,object);
                    active |= (visible || zot_contact) && !used;
                }
            // A ready current native instance is authoritative if a remote initializer
            // cannot be projected. Other-floor targets must have known active state.
            if (!active && (!matched||!all_consumed) && there == here && g_route_snapshot)
                for (const auto& observed : g_route_snapshot->obstacles)
                    active |= observed.id == goal.entity_id && observed.cell.x == goal.cell.x && observed.cell.y == goal.cell.y &&
                        (goal.raw_name.empty()||observed.raw_name==goal.raw_name);
            // A current-floor NPC must still exist in the authoritative live
            // snapshot. The bake is a candidate, not proof an enemy survived.
            // Some native actors also have an animated physical form with the
            // same ID/name (FF1's Sunken Shrine barrel). Its exact typed live
            // capture may establish availability when the NPC form is absent.
            if (npc_identity && there == here && g_route_snapshot)
                active = selected_live_npc(*g_route_snapshot) != nullptr ||
                    (active && selected_live_object(*g_route_snapshot).has_value());
            if (!active) {
                out.reason = T(L"Destination is no longer available");
                if(goal.map_id!=map_id&&remote_door_candidate(*here))invalidate_active();
                clear_pending(); return true;
            }
            if(npc_identity&&there!=here&&kind==TargetKind::Interact) {
                // A future-floor actor can start in a scenery-only staging cell
                // and move into the playable room on entry. Keep its immutable
                // identity/home as the destination; only the first-leg proof may
                // use exact native route positions selected by this initializer.
                // Once that floor loads, selected_live_npc owns position/arrival.
                const baked::Object* source=nullptr;
                for(const auto& object:baked::grids(*there).objects)
                    if((object.type==baked::ObjType::NPC||object.type==baked::ObjType::ShopNPC)&&
                        object.entity_id()==goal.entity_id&&object.contains(goal.cell.x,goal.cell.y)&&
                        (goal.raw_name.empty()||baked::object_identifier(object)==goal.raw_name)&&state.active(*there,object)) {
                        if(source){source=nullptr;break;}source=&object;
                    }
                if(source) {
                    const auto positions=state.route_positions(*there,*source);
                    if(!positions.empty()) {
                        auto movement=walk_request(*there,goal.cell);
                        map_state::add_relays(state,*there,movement);
                        std::vector<Cell> approaches;
                        for(const auto& pose:positions) {
                            if(planning_cancelled())break;
                            auto actor=*source;actor.layer=static_cast<uint8_t>(pose.layer);
                            actor.tx=static_cast<int16_t>(pose.x);actor.ty=static_cast<int16_t>(pose.y);
                            const auto native=baked_route::goals_for(movement,pose,baked_route::GoalKind::Interact,&actor);
                            for(const auto& cell:native.cells)if(std::find(approaches.begin(),approaches.end(),cell)==approaches.end())
                                approaches.push_back(cell);
                        }
                        // 32 poses, at most three native interaction layers and
                        // bounded map-sized relay rays; no native work or search
                        // per pose. The existing cancellable graph runs once.
                        if(!planning_cancelled()&&!approaches.empty())remote_npc_cells=std::move(approaches);
                    }
                }
            }
        }
        const auto world_route=[&]() {
            return try_world_journey(goal,kind,name,out);
        };
        if(goal.map_id!=map_id&&(!game::is(game::Id::FF5)||there->world)&&world_route())return true;
        if (kind == TargetKind::Interact && baron_stair_chest(goal)) goal.cells = {kBaronStair};
        else if (goal.cells.empty()) goal.cells = goals_for(*there, goal.cell, kind).cells;
        if (goal.cells.empty()) {
            out.error = L"No path found";
            // This rejection precedes find() and used to leave no destination
            // evidence in the log. Keep the owned values on the worker so a
            // bad live observation can be distinguished from a blocked route.
            LOGF("[BakedNav] no goal cells: map %d -> %d, target (%d,%d) L%d, kind %d, size %dx%d, vehicle %d/%d",
                map_id,goal.map_id,goal.cell.x,goal.cell.y,goal.cell.layer,static_cast<int>(kind),
                there->width,there->height,g_route_snapshot?g_route_snapshot->vehicle.id:0,
                g_route_snapshot?g_route_snapshot->vehicle.type:0);
            if(goal.map_id!=map_id&&remote_door_candidate(*here))invalidate_active();
            clear_pending();
            return true;
        }
        if (goal.map_id == map_id || (kind == TargetKind::Interact && ronka_chest_sibling(goal) == map_id) ||
            (game::is(game::Id::FF5) && ronka_crystal_contact(goal) && ronka_routes::crystal_floor(map_id))) {
            // This floor: the ordinary route (kept while it is walked, the facing at its end);
            // it goes through another floor and back only when this floor is cut (find).
            void* tr = g_route_snapshot ? nullptr : unity::transform(player);
            if (!tr && !g_route_snapshot) return false;
            if (!find(g_route_snapshot ? snapshot_position() : unity::local_position(tr), world_of_cell(*here, goal.cell), map_handle, player, true, kind, false, out))
                return false;
            if(!out.success&&world_route())return true;
            if (out.success && out.next_map_id > 0) {
                remember_destination(goal, kind, name);
                // Same-position dive/surface actions have no fabricated
                // GotoMap to rediscover. Repeating directions must preserve
                // the world planner's exact native arrival receipt.
                const bool world_receipt=g_pending&&g_pending->incoming_transition&&
                    g_pending->incoming_transition->entity_id==-300020&&
                    g_pending->incoming_transition->map_id==map_id&&
                    g_pending->incoming_transition->destination==out.next_map_id;
                const bool manual_receipt=g_pending&&g_pending->incoming_transition&&
                    !out.walk_phases.empty()&&out.walk_phases.back().manual_after&&
                    !out.walk_phases.back().cells.empty()&&
                    g_pending->incoming_transition->map_id==map_id&&
                    g_pending->incoming_transition->destination==out.next_map_id&&
                    g_pending->incoming_transition->entry==out.walk_phases.back().cells.back();
                const bool strict_receipt=world_receipt||manual_receipt||(goal.avoid_other_events&&g_pending&&
                    ((g_pending->incoming_transition&&g_pending->incoming_transition->destination==out.next_map_id)||
                     (g_pending->incoming_trap&&g_pending->incoming_trap->destination==out.next_map_id)));
                if (g_pending&&!strict_receipt) {
                    g_pending->incoming_trap.reset();
                    g_pending->incoming_transition.reset();
                    if (!out.walk_phases.empty() && !out.walk_phases.front().cells.empty()) {
                        const auto cell = out.walk_phases.front().cells.back();
                        for (const auto& object : baked::grids(*here).objects)
                            if ((object.type == baked::ObjType::Warp || object.type == baked::ObjType::GotoMap) &&
                                (object.a == out.next_map_id || (object.a == -1 && out.next_map_id == map_id)) && object.contains(cell.x, cell.y)) {
                                auto state = planning_state();
                                const auto* dest = baked::submap_by_map_id(out.next_map_id);
                                const auto* arrival = dest ? point_in(*dest,object.b,state) : nullptr;
                                if (arrival) {
                                    g_pending->incoming_transition = TrapVisit{here->first_map_id, object.entity_id(), out.next_map_id, object.tx, object.ty,
                                        cell, {arrival->layer,arrival->tx,arrival->ty},false,
                                        object.type==baked::ObjType::Warp&&(object.d&(1<<19))!=0};
                                    if (baked::is_trap(object)) {
                                        g_pending->incoming_trap = g_pending->incoming_transition;
                                        g_pending->incoming_transition.reset();
                                    }
                                }
                            }
                    }
                }
            } else if ((out.trap_repeat_blocked || out.transition_repeat_blocked) && g_pending) {
                g_pending->valid = false; g_pending->incoming_trap.reset(); g_pending->incoming_transition.reset();
            }
            else if(out.npc_approach)remember_destination(goal,kind,name);
            else clear_pending();
            return true;
        }
        if(remote_door_candidate(*here)) {
            if(keep_remote_foot_leg(*here,goal,kind,out))return true;
            invalidate_active(); // a rejected ordinary door leg cannot survive a failed fresh plan
        }
        // Derived patrol geometry belongs to this state/snapshot only. Never
        // retain it in Pending: a changed assignment must prove its route again.
        MapGoal across_goal=goal;
        IndoorRouteFloods indoor_proofs;
        if(!remote_npc_cells.empty())across_goal.cells=std::move(remote_npc_cells);
        // After the Levistone, let the native Ice Cave exits determine the
        // first leg. The island requires a drop. B1's other component can
        // leave straight away. The world leg needs the newly observed origin.
        const bool ice_departure = goal.storyline && game::is(game::Id::FF1) && map_id >= 88 && map_id <= 92 &&
            ((goal.map_id == 1 && goal.entity_id == 82) || (goal.map_id == 22 && goal.entity_id == 47)) &&
            g_route_snapshot && g_route_snapshot->state.scenario_value(24) == 1 &&
            g_route_snapshot->state.scenario_value(25) == 0;
        const auto plan_across = [&](bool traps, bool npcs = true) {
            return find_across(map_handle, player, across_goal, true, traps, npcs, !ice_departure,
                               nullptr, nullptr, nullptr, ice_departure);
        };
        CrossLeg leg;
        const bool post_from_narshe = baked::game_number() == 6 && kind == TargetKind::Spot &&
            goal.storyline && goal.allow_world_transit && goal.map_id == 162 && goal.cell == Cell{1,6,17} &&
            ((map_id >= 18 && map_id <= 20) || ff6_narshe::mine_floor(map_id)) && g_route_snapshot &&
            g_route_snapshot->state.scenario_value(207) == 1 && g_route_snapshot->state.scenario_value(217) == 0;
        if (post_from_narshe) {
            // The next objective is overseas. While inside the cliffs or
            // mines, prove a path to the world boundary using the retained
            // crossing history. Plan the voyage from the actual world arrival.
            leg = find_across(map_handle, player, across_goal, true, false, true, true,
                              nullptr, nullptr, nullptr, true);
        }
        if (game::is(game::Id::FF6) && goal.storyline && map_id >= 21 && map_id <= 35 &&
            !(goal.map_id >= 21 && goal.map_id <= 35) && !goal.avoid_other_events && g_route_snapshot &&
            g_route_snapshot->state.scenario_value(297) == 0 && g_route_snapshot->state.scenario_value(142) == 1) {
            // The two active border exits of the relocated castle share the
            // same Kohlingen arrival. Prove the current walking leg here and
            // plan from the actual arrival once the world has loaded.
            auto departure=across_goal;
            departure.allow_world_transit=true;
            leg = find_across(map_handle, player, departure, true, false, true, true,
                              nullptr, nullptr, nullptr, true);
        }
        if (!leg.found) leg = plan_across(ice_departure);
        if (!ice_departure && !leg.found && !leg.incomplete) leg = plan_across(true);
        if(!leg.found&&!leg.incomplete) {
            const auto live=live_blockers(*here,baked::grids(*here),{});
            if(!live.actors.empty()) {
                auto proof = plan_across(ice_departure, false);
                if(!ice_departure&&!proof.found&&!proof.incomplete)proof=plan_across(true, false);
                Cell start;
                if(proof.found&&player_cell(map_handle,player,start)) {
                    auto request=walk_request(*here,start);
                    request.live_hazards=true;request.hazards=live.triggers;
                    request.live_traps=true;request.traps=live.traps;
                    if(auto approach=npc_approach(request,live,proof.cells)) {
                        out.npc_approach=true;out.reason=approach->action_after;
                        set_active(map_id,goal.cell,goal.map_id,{*approach},0);
                        g_route_snapshot->active.npc_approach=true;
                        fill_result(*here,{*approach},out);
                        out.event_on_route=event_on_route(approach->cells,live.triggers,{},&request);
                        remember_destination(goal,kind,name);
                        if(g_pending){g_pending->incoming_trap.reset();g_pending->incoming_transition.reset();}
                        return true;
                    }
                }
            }
        }
        if (!ice_departure && !leg.found && !leg.incomplete && !leg.trap_repeat_blocked && !leg.transition_repeat_blocked &&
            goal.storyline && !here->world) {
            const auto& records = data::game_json("mapstate");
            const auto area = [&](const baked::Submap& map) {
                const auto* record = records.get(baked::str(map.name));
                const auto* value = record ? record->get(L"area_id") : nullptr;
                return value && value->type == json::Value::Type::Number ? static_cast<int>(value->n) : 0;
            };
            const int current_area = area(*here), target_area = area(*there);
            // Offer a proved departure only between areas. Same-area
            // story gates still use the ordinary unreachable/gated result.
            if (there->world || (current_area > 0 && target_area > 0 && current_area != target_area)) {
                auto departure = find_across(map_handle, player, across_goal, true, false, true, true,
                                            nullptr, nullptr, nullptr, true);
                if (departure.found) leg = std::move(departure);
            }
        }
        if (!leg.found) {
            if(game::is(game::Id::FF5)&&!there->world&&world_route())return true;
            out.error = L"No path found";
            out.trap_repeat_blocked = leg.trap_repeat_blocked;
            out.transition_repeat_blocked = leg.transition_repeat_blocked;
            const Blockers live = live_blockers(*here, baked::grids(*here), {});
            // A gate on a later floor matters just as much as a gate beside
            // the player. The proof planner removes only gates throughout the
            // same graph; NPCs, treasure, terrain and trap rules stay intact.
            if (!(ff6_factory::local_route(map_id, across_goal.map_id) && baked::game_number() == 6) &&
                find_across(map_handle, player, across_goal, false).found) out.reason = T(L"Story gated");
            // The suite's no-return story replacement has no floor change on
            // this attempt. The contact itself stays reachable; only its
            // direct destination is gated until the real memory scene ends.
            if(game::is(game::Id::FF5)&&here->first_map_id==73&&g_route_snapshot&&
               g_route_snapshot->state.scenario_value(127)==std::optional<int>(1)&&
               g_route_snapshot->state.scenario_value(128)==std::optional<int>(0)&&
               std::any_of(baked::grids(*here).objects.begin(),baked::grids(*here).objects.end(),[&](const auto& object){
                   return object.type==baked::ObjType::Warp&&(object.d&baked::kConditionalSceneExit)&&object.a==goal.map_id;
               }))out.reason=T(L"Story gated");
            if (leg.trap_repeat_blocked || leg.transition_repeat_blocked) {
                LOGF("[BakedNav] loop guard map %d to %d (%d,%d): trap %d, transition %d",
                    map_id, goal.map_id, goal.cell.x, goal.cell.y,
                    leg.trap_repeat_blocked, leg.transition_repeat_blocked);
                out.reason = T(L"No safe route found");
            }
            if (leg.incomplete) out.reason = T(L"No safe route found");
            if ((leg.trap_repeat_blocked || leg.transition_repeat_blocked) && g_pending) {
                g_pending->valid = false; g_pending->incoming_trap.reset(); g_pending->incoming_transition.reset();
            }
            else clear_pending();
            LOGF("[BakedNav] no route to map %d (%d,%d) from map %d; %ls", goal.map_id, goal.cell.x, goal.cell.y, map_id,
                 out.reason.empty() ? L"no reason known" : out.reason.c_str());
            return true;
        }
        const int next = leg.on_this_map ? 0 : leg.next_map_id;
        set_active(map_id, goal.cell, goal.map_id, leg.phases, next);
        if (g_route_snapshot) g_route_snapshot->active.requires_trap = leg.requires_trap;
        fill_result(*here, leg.phases, out);
        out.description = leg.description;
        out.required_trap = leg.requires_trap; out.event_on_route = leg.event_on_route;
        out.next_map_id = next;
        if (next > 0) {
            remember_destination(goal, kind, name);
            if (g_pending) g_pending->incoming_trap.reset();
            if (g_pending && !leg.trap_leg) g_pending->incoming_transition = TrapVisit{here->first_map_id,leg.trap_entity,next,leg.trap_x,leg.trap_y,
                leg.cells.back(),leg.trap_arrival,false,leg.random_transfer};
            if (leg.trap_leg && g_pending)
                g_pending->incoming_trap = TrapVisit{here->first_map_id, leg.trap_entity, next, leg.trap_x, leg.trap_y,
                    leg.cells.back(),leg.trap_arrival};
        }
        else clear_pending();
        LOGF("[BakedNav] route to map %d (%d,%d) from map %d: %d steps here, %d in all, %ls", goal.map_id, goal.cell.x,
             goal.cell.y, map_id, leg.steps_here, leg.steps_total, next > 0 ? L"goes on" : L"ends there");
        return true;
    });
}

bool pending_goal(MapGoal& goal, TargetKind& kind, std::wstring& name)
{
    if (!g_pending || !g_pending->valid) return false;
    goal = g_pending->goal;
    kind = g_pending->kind;
    name = g_pending->name;
    return true;
}

void remember_destination(const MapGoal& goal, TargetKind kind, const std::wstring& name)
{
    if (!g_pending) g_pending = new Pending();
    const bool same = g_pending->goal.map_id == goal.map_id &&
        g_pending->goal.cell == goal.cell && g_pending->goal.entity_id == goal.entity_id &&g_pending->goal.raw_name==goal.raw_name &&
        g_pending->goal.transportation_id==goal.transportation_id&&g_pending->goal.allow_world_transit==goal.allow_world_transit &&
        g_pending->goal.entry_point == goal.entry_point;
    if (!same) {
        g_pending->completed_traps.clear(); g_pending->incoming_trap.reset();
        g_pending->completed_transitions.clear(); g_pending->incoming_transition.reset();
    }
    g_pending->valid = true;
    g_pending->goal = goal;
    g_pending->kind = kind;
    g_pending->name = name;
}

bool note_trap_start(int map_id, const Cell& at)
{
    auto observe = [&](Pending* pending) {
        if (!pending || !pending->valid) return false;
        bool same_map = false;
        for (auto* planned : {&pending->incoming_trap, &pending->incoming_transition}) {
            if (!*planned) continue;
            auto& hop = **planned;
            if (baked::submap_by_map_id(hop.map_id) != baked::submap_by_map_id(map_id) ||
                at.layer != hop.entry.layer || std::abs(at.x-hop.entry.x)+std::abs(at.y-hop.entry.y)>1) continue;
            hop.observed = true;
            same_map |= baked::submap_by_map_id(hop.destination) == baked::submap_by_map_id(map_id);
        }
        return same_map;
    };
    bool same = observe(g_pending);
    same |= observe(g_preview_pending);
    return same;
}
void record_map_arrival(int map_id, const Cell& at)
{
    auto record = [&](Pending* pending) {
        if (!pending || !pending->valid) return;
        const auto finish = [&](auto& planned, auto& completed) {
            if (!planned) return;
            const auto hop = *planned;
            // Native RNG owns the arrival. Retire an attempted random edge on
            // any observed map handoff, retain the requested goal, and never
            // mark that pad consumed: repeated trials are essential here.
            if(hop.observed&&hop.random_transfer){planned.reset();return;}
            const bool same_map = baked::submap_by_map_id(hop.map_id) == baked::submap_by_map_id(hop.destination);
            if (hop.observed && baked::submap_by_map_id(hop.destination) == baked::submap_by_map_id(map_id) &&
                (!same_map || at == hop.arrival) && completed.size() < static_cast<size_t>(kMaxVisitedMaps)) {
                completed.push_back(hop); planned.reset();
            }
        };
        finish(pending->incoming_trap,pending->completed_traps);
        finish(pending->incoming_transition,pending->completed_transitions);
    };
    record(g_pending); record(g_preview_pending);
}
void clear_preview_destination(const MapGoal& goal)
{
    if (g_preview_pending && g_preview_pending->goal.map_id==goal.map_id &&
        ((goal.entity_id>=0 && g_preview_pending->goal.entity_id==goal.entity_id &&
          g_preview_pending->goal.raw_name==goal.raw_name) || g_preview_pending->goal.cell==goal.cell))
        *g_preview_pending = Pending{};
}

void clear_pending(bool include_preview)
{
    if (g_pending) {
        g_pending->valid = false; g_pending->incoming_trap.reset(); g_pending->completed_traps.clear();
        g_pending->incoming_transition.reset(); g_pending->completed_transitions.clear();
    }
    if (include_preview && g_preview_pending) *g_preview_pending = Pending{};
}

void reset_transition_history()
{
    for (auto* pending : {g_pending,g_preview_pending}) if (pending) {
        pending->completed_transitions.clear();pending->incoming_transition.reset();
    }
}

void continue_pending(std::function<void(PathInfo)> readout)
{
    if (!g_pending || !g_pending->valid) return;
    void* map = field::map_handle();
    void* pl = field::player();
    if (!map || !pl) return;
    hooks::guarded("BakedNav.ContinuePending", [&] {
        Pending p = *g_pending;   // route_to_goal re-remembers or clears it
        if (p.goal.spoken_leg_limit >= 0) {
            const bool automatic = ui::prefs::auto_route_readout();
            if (!ui::prefs::full_route_readout() || automatic) {
                if (!automatic || p.unfinished_readout) return;
                const auto expected = p.incoming_transition ? p.incoming_transition : p.incoming_trap;
                if (!expected || !expected->observed || expected->random_transfer ||
                    expected->destination != field::current_map_id()) return;
                Cell at;
                if (expected->map_id == expected->destination &&
                    (!player_cell(map, pl, at) || at != expected->arrival)) return;
            }
            p.goal.spoken_leg_limit = ui::prefs::full_route_readout() ? 0 : ui::prefs::route_legs_per_readout();
            if (automatic && readout) {
                request_route(std::move(p.goal), p.kind, p.name, std::move(readout));
                return;
            }
        }
        request_route(p.goal, p.kind, p.name, [name = p.name](PathInfo info) {
            std::wstring line = name.empty() ? std::wstring() : name + L": ";
            if (info.success && !info.description.empty()) line += info.description;
            else line += !info.reason.empty() ? info.reason : T(L"No path");
            if (!info.warning.empty() && ui::prefs::mod_warnings_enabled()) ffpr::say_sequence({info.warning, line}, false);
            else ffpr::say(line, false);
        });
    });
}

bool follow_goal(void* map_handle, void* player, const MapGoal& goal_in, TargetKind kind, Corner& out)
{
    out = Corner{};
    if (!ffpr::system::is_field_navigation_ready()) return false;
    const baked::Submap* sm = current_submap(map_handle);
    const baked::Submap* there = baked::submap_by_map_id(goal_in.map_id);
    if (!sm || !there || !player) return false;
    const int map_id = planning_map_id();
    if (goal_in.map_id == map_id) return follow(map_handle, player, world_of_cell(*sm, goal_in.cell), kind, out, goal_in.entity_id, goal_in.transportation_id);
    return hooks::guarded_r("BakedNav.FollowGoal", false, [&] {
        void* tr = unity::transform(player);
        if (!tr) return false;
        const auto from=unity::local_position(tr);
        const Cell at = cell_of(*sm, from, sm->world ? 1 : player_layer(player,*sm));
        const auto state = cached_corner(sm, map_id, at, goal_in.cell, goal_in.map_id, out,from);
        if (state == CornerState::Pending) {out.pending=true;return false;}
        if (state == CornerState::Missing) {
            const double now = frame::now();
            if (g_follow_failed_at > 0 && now - g_follow_failed_at < kFollowRetrySeconds) return false;
            if (!request_pending()) request_route(goal_in, kind, L"", [](PathInfo info) {
                g_follow_failed_at = info.success && (info.walk_phases.empty()||!info.walk_phases.back().wait_for_npc) ? 0 : frame::now();
            }, false);
            out.pending=request_pending();return false;
        }
        return true;
    });
}

namespace {
worker_job::Owner g_route_owner;
worker_job::Owner g_quick_owner;
worker_job::Owner g_browse_owner;
struct QuickGrid {
    baked_route::Request movement;
    baked_route::Reach reach, passages, landed;
    int map_id = 0;
};
std::shared_ptr<const QuickGrid> g_quick_grid;
baked_route::Request g_quick_wanted;
bool g_quick_pending = false;
std::vector<std::function<void()>> g_quick_waiters;
void cancel_quick_work() {
    g_quick_owner.cancel(); g_quick_grid.reset(); g_quick_pending = false; g_quick_waiters.clear();
}
bool same_movement(const baked_route::Request& a, const baked_route::Request& b) {
    return a.submap == b.submap && a.start == b.start && a.vehicle_group == b.vehicle_group &&
        a.vehicle_type == b.vehicle_type && a.landing_group == b.landing_group && a.transportation_id == b.transportation_id &&
        a.auto_groups == b.auto_groups && a.world_terrain == b.world_terrain;
}
baked_route::Request quick_movement(Vec3 from, void* map, void* player, bool with_vehicles) {
    baked_route::Request req;
    req.submap = current_submap(map);
    if (!req.submap) return req;
    req.start = cell_of(*req.submap, from, req.submap->world ? 1 : player_layer(player,*req.submap));
    req.ignore_hazards = true;
    world_mode(req);
    if (with_vehicles && req.submap->world && req.vehicle_group == 0)
        for (const auto& v : field::vehicles_on_map())
            if (const auto* row = baked::transport(v.transportation_id))
                if (row->type != kTransportContent && row->type != 1 && row->group > 1) req.auto_groups.push_back(row->group);
    return req;
}
void ensure_quick(baked_route::Request request, std::function<void()> ready = {}) {
    if (!request.submap) { if (ready) ready(); return; }
    if (g_quick_grid && same_movement(request, g_quick_grid->movement)) { if (ready) ready(); return; }
    if (ready) g_quick_waiters.push_back(std::move(ready));
    if (g_quick_pending && same_movement(request, g_quick_wanted)) return;
    g_quick_owner.cancel();
    g_quick_wanted = request; g_quick_pending = true;
    const int map_id = field::current_map_id();
    auto epoch = g_quick_owner.epoch(); const auto generation = epoch->load();
    request.cancelled = [epoch, generation] { return epoch->load() != generation; };
    // Copy native flags once for a new flood, never once per entity. Group
    // projection and relay collection run on Navigation with owned state.
    struct Input { baked_route::Request request; int map_id; bool passages; map_state::Resolver state; };
    worker_job::start(g_quick_owner, Input{std::move(request), map_id, game::flags().has_hidden_passages, map_state::Resolver()},
        [](Input& input) {
            map_state::add_relays(input.state,*input.request.submap,input.request);
            input.request.transitions=input.state.transitions(*input.request.submap);
            auto grid = std::make_shared<QuickGrid>();
            grid->map_id = input.map_id; grid->movement = input.request;
            grid->reach = baked_route::flood(input.request);
            grid->landed = land_after_ride(input.request,grid->reach);
            if (input.passages && !input.request.submap->world) {
                input.request.passages = true; grid->passages = baked_route::flood(input.request);
            }
            return grid;
        }, [](std::shared_ptr<QuickGrid> grid) {
            g_quick_pending = false;
            if (!grid || grid->map_id != field::current_map_id() || !ffpr::system::is_field_navigation_ready()) {
                g_quick_waiters.clear(); return;
            }
            g_quick_grid = std::move(grid);
            auto waiters = std::move(g_quick_waiters); g_quick_waiters.clear();
            for (auto& ready : waiters) ready();
        }, background::Lane::Navigation);
}
bool quick_query(Vec3 from, Vec3 to, void* map, void* player, TargetKind kind, bool with_vehicles, PathInfo& out) {
    auto req = quick_movement(from, map, player, with_vehicles);
    if (!req.submap) return false;
    ensure_quick(req);
    if (!g_quick_grid || !same_movement(req, g_quick_grid->movement)) { out.pending = true; return true; }
    const auto goals = goals_for(*req.submap, cell_of(*req.submap, to, 1), kind, &g_quick_grid->movement);
    const Cell target=cell_of(*req.submap,to,1);
    if(mounted_foot_target(req,target,kind,goals.face)) {
        auto foot=req;foot.vehicle_group=foot.vehicle_type=foot.landing_group=0;foot.goals=goals.cells;foot.goals_open=true;
        out.success=baked_route::transition_distance(foot,g_quick_grid->landed)>=0;
        if(!out.success)out.error=T(L"No path found");
        return true;
    }
    out.success = any_reachable(g_quick_grid->reach, goals.cells) || any_reachable(g_quick_grid->passages, goals.cells) ||
        any_reachable(g_quick_grid->landed, goals.cells);
    if (!out.success) out.error = T(L"No path found");
    return true;
}
bool g_request_pending = false;
uint64_t g_request_serial = 0;
void cancel_route_work() {
    if (g_route_snapshot) return;
    ++g_request_serial; g_request_pending = false;
    g_route_owner.cancel(); frame::cancel_label("BakedNav.Capture");
}
struct SnapshotScope {
    RouteSnapshot* old;
    const ActiveRoute* active;
    Pending* pending;
    explicit SnapshotScope(RouteSnapshot& snapshot)
        : old(g_route_snapshot), active(g_active), pending(g_pending) {
        snapshot.state.set_loaded_floor(snapshot.map_id);
        g_route_snapshot = &snapshot; g_active = &snapshot.active; g_pending = &snapshot.pending;
        snapshot.live_transitions.reset(); // changed owned obstacle fixtures/captures cannot retain old trigger masks
        snapshot.transport_rules.reset();snapshot.transport_rules_prepared=false;
    }
    ~SnapshotScope() { g_route_snapshot = old; g_active = active; g_pending = pending; }
};
#include "ff5_istory_approach.inl"
#include "blackjack_journey.inl"
struct Planned {
    std::optional<DefenseContext> defense;
    std::optional<baked_route::Request> flight_to_landing;
    double requested_at = 0, capture_ms = 0, compute_ms = 0, native_ms = 0, queue_ms = 0;
    unsigned capture_slices = 0, fixed_border_reads = 0;
    VehicleState vehicle;
    PathInfo path;
    std::shared_ptr<ActiveRoute> active;
    Pending pending;
    int map_id = 0;
    Cell start;
    std::wstring locale;
    MapGoal goal;
    std::vector<GuideTarget> candidates;
    std::shared_ptr<const map_state::Flags> anticipated_release;
    TargetKind kind = TargetKind::Infer;
    std::wstring name;
    bool keep_destination = true;
    bool auto_readout = false;
};
#include "manual_key_prefix.inl"
#include "troia_passages.inl"
#include "baron_gate.inl"
#include "pirate_cave_passage.inl"
#include "ff6_narshe_mine_entrance.inl"
#include "ronka_switch.inl"
#include "magnetic_cavern.inl"
#include "story_landing.inl"
#include "fire_ship_passages.inl"
#include "jachol_return.inl"
#include "library_passages.inl"
#include "ff5_galuf_submarine.inl"
#include "ghido_return.inl"
#include "pyramid_passages.inl"
#include "sealed_gate_chest_routes.inl"
#include "ff5_phoenix_route.inl"

bool plan_ff3_wrecked_ship_exit(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF3) || !goal.storyline || goal.map_id != 96 || goal.entity_id != 5 ||
        snapshot.kind != TargetKind::Interact || snapshot.map_id < 92 || snapshot.map_id > 94 ||
        snapshot.state.scenario_value(63) != 1) return false;
    // The party leaves the ship on foot. Recapture the moored Enterprise
    // at the native world arrival before planning the voyage to the shrine.
    constexpr native_passages::Transfer exits[] = {
        {2, {1,171,58}, 1}, {92, {1,15,17}, 1}, {93, {0,22,10}, 1}
    };
    return native_passages::plan_transfer(snapshot, path, exits[snapshot.map_id - 92]);
}

bool plan_ff3_time_temple_exit(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF3) || !goal.storyline || goal.map_id != 142 || goal.entity_id != 6 ||
        snapshot.kind != TargetKind::Interact || snapshot.state.scenario_value(79) != 1) return false;
    // The Temple exit scene boards the submarine. Finish the actual return
    // stairs and recapture the submerged craft before proving the surface leg.
    switch (snapshot.map_id) {
        case 249: return native_passages::plan_transfer(snapshot,path,{246,{1,22,13},1});
        case 246: return native_passages::plan_transfer(snapshot,path,{245,{1,8,11},13});
        case 245: return native_passages::plan_transfer(snapshot,path,{242,{1,14,11},4});
        case 242: return native_passages::plan_transfer(snapshot,path,{3,{2,44,139},2350});
        default: return false;
    }
}

bool plan_ff3_shadows_return(RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (!game::is(game::Id::FF3) || !goal.storyline || goal.map_id != 131 || goal.entity_id != 9 ||
        snapshot.map_id < 280 || snapshot.map_id > 286 || snapshot.state.scenario_value(84) != 1) return false;
    // Recheck each physical return stair before planning from the parked
    // Invincible. The chest-only branch on map 284 has its own return.
    constexpr int back_stairs[] = {1, 1, 2355, 2, -1, 1, 3};
    const int stair = back_stairs[snapshot.map_id - 280];
    if (stair < 0) return false;
    const auto& objects = baked::grids(*snapshot.submap).objects;
    const auto exit = std::find_if(objects.begin(), objects.end(), [stair](const auto& object) {
        return object.type == baked::ObjType::GotoMap && object.entity_id() == stair;
    });
    if (exit == objects.end()) return false;
    const auto* destination = baked::submap_by_map_id(exit->a);
    const auto* entry = destination ? point_in(*destination, exit->b, snapshot.state) : nullptr;
    if (!entry) return false;
    const Cell arrival{destination->world ? 1 : entry->layer, entry->tx, entry->ty};
    return native_passages::plan_transfer(snapshot, path, {exit->a, arrival, stair});
}

void annotate_selected_interaction(const RouteSnapshot& snapshot, PathInfo& path)
{
    const auto& goal = snapshot.goal;
    if (!path.success || path.next_map_id || path.npc_approach || path.blocking_party >= 0 ||
        snapshot.active.key_approach || (goal.map_id != snapshot.map_id && ronka_chest_sibling(goal) != snapshot.map_id) || goal.entity_id < 0 ||
        goal.transportation_id || path.walk_phases.empty()) return;
    auto& phase = path.walk_phases.back();
    if(game::is(game::Id::FF6)&&ffpr::ff6::sealed_gate::cave_room(snapshot.map_id)) {
        const int receipt=ffpr::ff6::sealed_gate::chest_receipt(goal);
        if(receipt>=0&&snapshot.state.treasure_value(receipt)==1) {
            if(phase.arrival_interaction&&phase.arrival_interaction->entity_id==goal.entity_id&&
                phase.arrival_interaction->object_type==int(baked::ObjType::TreasureBox))
                phase.arrival_interaction.reset();
            return;
        }
    }
    if (phase.arrival_interaction || phase.manual_after) return;
    if (phase.arrival_direction < 0) {
        if (game::is(game::Id::FF6) && snapshot.kind == TargetKind::Interact &&
            ffpr::ff6::floating_continent::passage_switch(snapshot.map_id, goal.entity_id) &&
            !phase.cells.empty() && phase.cells.back() == goal.cell) {
            baked::Object control;
            if (live_interaction(*snapshot.submap, goal.cell, snapshot.kind, control) &&
                baked::stand_on_contact(control)) {
                // FFVI's native Confirm accepts the switch under the player.
                // Keep this as an action at the end of the walking leg.
                phase.action_after = TF(L"Interact: {0}", {T(L"Switch")});
                phase.manual_after = true;
                path.description = describe_phases(path.walk_phases, false, snapshot.submap);
                path.full_description = describe_phases(path.walk_phases, true, snapshot.submap);
            }
        }
        return;
    }
    const auto narshe_chest = ff6_narshe::chest_state(baked::game_number(), goal.map_id, goal.entity_id, goal.raw_name,
        goal.cell.layer, goal.cell.x, goal.cell.y);
    const int object_type = (ff6_phantom_train::scripted_chest(baked::game_number(), goal.map_id, goal.entity_id, goal.raw_name)
        || narshe_chest != ff6_narshe::ChestState::Other) ?
        int(baked::ObjType::Entity) : goal.object_type;

    // Use the selected native actor's layer and type, rather than assuming
    // that it shares the player's standing layer or even the list's category.
    const NativeObstacle* actor = nullptr;
    for (const auto& row : snapshot.obstacles) {
        if (planning_cancelled()) return;
        if (row.id != goal.entity_id || row.cell.x != goal.cell.x || row.cell.y != goal.cell.y ||
            (row.cell.layer >= 0 && row.cell.layer != goal.cell.layer) ||
            !interaction_object_type(row.type) || row.party || !row.enabled || !row.applies ||
            (object_type >= 0 && row.type != object_type) ||
            (!goal.raw_name.empty() && row.raw_name != goal.raw_name)) continue;
        if (actor) return;
        actor = &row;
    }
    if (actor) {
        auto cell = actor->cell;
        if (cell.layer < 0) cell.layer = goal.cell.layer;
        phase.arrival_interaction = route_progress::InteractionTarget{cell, actor->id, actor->type};
    } else if (object_type >= 0 && interaction_object_type(object_type)) {
        // Authored targets can carry the exact type and layer before their
        // observation is available. The ready native observer still vetoes confirm.
        phase.arrival_interaction = route_progress::InteractionTarget{goal.cell, goal.entity_id, object_type};
    }
}

#include "forest_chest_routes.inl"
#include "ff6_factory_conveyor.inl"
#include "ff6_research_chest.inl"
#include "ff6_phantom_train_chests.inl"
#include "ff6_esper_cave_chests.inl"

void prepare_istory_spike_chest(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace ff5_istory_b5;
    if (path.success || !game::is(game::Id::FF5) || snapshot.kind != TargetKind::Interact ||
        snapshot.goal.map_id != map || snapshot.goal.entity_id != axe || snapshot.goal.cell != Cell{1,8,23} ||
        snapshot.state.scenario_value(drop_flag) != 0) return;
    const auto selected = snapshot.goal;

    const auto* room = baked::submap_by_map_id(map);
    if (!room) return;
    const auto& objects = baked::grids(*room).objects;
    const auto control = std::find_if(objects.begin(),objects.end(),[](const auto& object) {
        return object.type == baked::ObjType::Entity && object.entity_id() == spike_switch &&
            baked::object_identifier(object) == L"sc_e_0320";
    });
    if (control == objects.end() || !snapshot.state.active(*room,*control)) return;
    MapGoal switch_goal{map,{control->layer,control->tx,control->ty},true,{},0,
                        spike_switch,baked::object_identifier(*control)};
    snapshot.goal = switch_goal;
    PathInfo approach;
    route_to_goal(nullptr,nullptr,switch_goal,TargetKind::Interact,{},approach);
    snapshot.goal = selected;
    path.reason = T(L"Spikes block the chest");
    if (!approach.success || approach.required_trap || approach.event_on_route ||
        approach.walk_phases.empty()) return;
    if (approach.next_map_id) {
        snapshot.pending.goal = selected;
    } else {
        auto& end = approach.walk_phases.back();
        end.action_after = T(L"Examine the switch");
        end.manual_after = true;
        fill_result(*snapshot.submap,approach.walk_phases,approach);
        remember_destination(selected,snapshot.kind,snapshot.name);
    }
    approach.reason = path.reason;
    approach.event_on_route = true;
    set_active(snapshot.map_id,selected.cell,map,approach.walk_phases,approach.next_map_id);
    snapshot.active.key_approach = true;
    path = std::move(approach);
}

void prepare_exdeath_floor_chest(RouteSnapshot& snapshot, PathInfo& path)
{
    using namespace exdeath_floor;
    if (!game::is(game::Id::FF5) || snapshot.map_id != map || (path.success && !path.event_on_route)) return;
    const auto selected = snapshot.goal;
    if (selected.map_id != map ||
        snapshot.kind != TargetKind::Interact || selected.object_type != int(baked::ObjType::TreasureBox) ||
        !is_chest(selected.entity_id, selected.cell) || planning_cancelled()) return;
    const auto& objects = baked::grids(*snapshot.submap).objects;
    const auto control = std::find_if(objects.begin(),objects.end(),[](const auto& object) {
        return object.type == baked::ObjType::Event && object.entity_id()==24 &&
            Cell{object.layer,object.tx,object.ty} == center;
    });
    if (control == objects.end() || !snapshot.state.active(*snapshot.submap,*control)) return;

    const auto note = T(L"Request directions again on the moving floor for the timed step.");
    if (cell_of(*snapshot.submap,snapshot.position,snapshot.layer) == center) {
        invalidate_active();
        clear_pending();
        path = {};
        path.reason = note;
        return;
    }
    MapGoal stop;
    stop.map_id = map;
    stop.cell = center;
    stop.entity_id = control->entity_id();
    stop.raw_name = baked::object_identifier(*control);
    stop.avoid_other_events = true;
    snapshot.goal = stop;
    snapshot.kind = TargetKind::Infer;
    PathInfo approach;
    const bool found = route_to_goal(nullptr,nullptr,stop,snapshot.kind,{},approach);
    snapshot.goal = selected;
    snapshot.kind = TargetKind::Interact;
    if (!found || !approach.success || approach.required_trap || approach.event_on_route ||
        approach.next_map_id || approach.walk_phases.empty()) {
        invalidate_active();
        clear_pending();
        path = {};
        path.reason = note;
        return;
    }
    auto& end = approach.walk_phases.back();
    end.action_after = note;
    end.manual_after = true;
    fill_result(*snapshot.submap,approach.walk_phases,approach);
    approach.reason = note;
    set_active(map,selected.cell,map,approach.walk_phases,0);
    snapshot.active.key_approach = true;
    remember_destination(selected,snapshot.kind,snapshot.name);
    path = std::move(approach);
}

Planned plan_single_snapshot(RouteSnapshot& snapshot) {
    const double compute_started = frame::now();
    snapshot.flight_to_landing.reset();
    const auto whale = lunar_whale_storyline(snapshot.goal, snapshot.map_id);
    std::optional<GuideTarget> lunar_destination;
    if (whale) {
        lunar_destination = GuideTarget{snapshot.goal, snapshot.kind, {}};
        snapshot.goal = {};
        snapshot.goal.map_id = whale->world;
        snapshot.goal.storyline = true;
        snapshot.goal.allow_world_transit = true;
        snapshot.goal.transportation_id = whale->transport;
        snapshot.kind = TargetKind::Spot;
    }
    const bool on_whale = whale && snapshot.map_id == whale->world &&
                          snapshot.vehicle.valid && snapshot.vehicle.id == whale->transport;
    const bool ronka_landing_event = snapshot.kind == TargetKind::AirshipTransition &&
        ronka_routes::landing_marker(static_cast<int>(game::current()), snapshot.goal.map_id,
            snapshot.goal.entity_id, snapshot.goal.raw_name);
    const bool post_ronka_landing = post_ronka_landing_available(snapshot) &&
        (ronka_landing_event || (snapshot.goal.map_id == ronka_routes::kLandingWorld &&
         snapshot.goal.storyline && snapshot.kind == TargetKind::Spot &&
         snapshot.goal.transportation_id == kFf5PostRonkaAirship));
    if (whale && snapshot.map_id == whale->world && !on_whale &&
        snapshot.vehicle.valid && ff4_airship(snapshot.vehicle.type)) snapshot.kind = TargetKind::Interact;
    bool vehicle_missing=snapshot.goal.transportation_id>0;
    std::optional<TrapVisit> parked_craft_arrival;
    // The live actor list no longer contains a parked craft after entering
    // an interior. Check the observed arrival before discarding old map
    // geometry receipts. On return, use the live craft position again.
    if(vehicle_missing&&snapshot.goal.map_id!=snapshot.map_id&&snapshot.pending.valid&&
       snapshot.pending.goal.map_id==snapshot.goal.map_id&&snapshot.pending.goal.cell==snapshot.goal.cell&&
       snapshot.pending.goal.transportation_id==snapshot.goal.transportation_id) {
        const auto* model=baked::transport(snapshot.goal.transportation_id);
        if(model&&ff4_airship(model->type)) {
            const auto& visits=snapshot.pending.completed_transitions;
            const auto arrival=std::find_if(visits.begin(),visits.end(),[&](const TrapVisit& leg) {
                return leg.observed&&leg.map_id==snapshot.goal.map_id&&leg.destination==snapshot.map_id;
            });
            if(arrival!=visits.end()) parked_craft_arrival=*arrival;
            vehicle_missing=!parked_craft_arrival;
        }
    }
    uint64_t progression_signature = 0;
    const auto state_signature = snapshot.state.signature(&progression_signature);
    if (snapshot.pending.state_signature != state_signature) {
        const auto& visits = snapshot.pending.completed_transitions;
        const auto* recent = visits.empty() ? nullptr : &visits.back();
        const auto* previous = baked::submap_by_map_id(snapshot.pending.state_map);
        const bool expected_arrival = recent && recent->observed && previous && previous != snapshot.submap &&
            baked::submap_by_map_id(recent->map_id) == previous &&
            baked::submap_by_map_id(recent->destination) == snapshot.submap &&
            snapshot.pending.progression_signature == progression_signature;
        // A confirmed hop changes the map and local bank by design. Keep the
        // used door receipts through it. New progression reopens the search.
        if (!expected_arrival) {
            snapshot.pending.completed_transitions.clear();
            if(parked_craft_arrival) snapshot.pending.completed_transitions.push_back(*parked_craft_arrival);
        }
        snapshot.pending.incoming_transition.reset();
        snapshot.pending.state_signature = state_signature;
        snapshot.pending.progression_signature = progression_signature;
        snapshot.pending.state_map = snapshot.map_id;
    }
    if (snapshot.previous_active) snapshot.active = *snapshot.previous_active;
    modtext::LocaleScope locale(snapshot.locale);
    SnapshotScope scope(snapshot);
    snapshot.observed_goal=snapshot.goal.cell;
    if (snapshot.kind == TargetKind::Transition && snapshot.goal.entity_id >= 0) {
        // The destinations list can present a manual travel actor under
        // Map Exits. Its own final route still ends at an interaction stance.
        const auto& goal = snapshot.goal;
        if (const auto* area = baked::submap_by_map_id(goal.map_id); area && !area->world) {
            const auto& grid = baked::grids(*area);
            for (const auto& edge : grid.objects) {
                if (edge.entity_id() != goal.entity_id || edge.layer != goal.cell.layer ||
                    !edge.contains(goal.cell.x, goal.cell.y) ||
                    (!goal.raw_name.empty() && baked::object_identifier(edge) != goal.raw_name)) continue;
                if (const auto* actor = manual_warp_actor(grid, edge); actor && snapshot.state.active(*area, *actor)) {
                    snapshot.kind = TargetKind::Interact;
                    snapshot.goal.examine = true;
                    snapshot.goal.object_type = int(actor->type);
                    break;
                }
            }
        }
    }
    if(snapshot.goal.transportation_id>0&&snapshot.goal.map_id==snapshot.map_id) {
        const auto model=std::find_if(snapshot.vehicles.begin(),snapshot.vehicles.end(),[&](const auto& vehicle){
            return vehicle.transportation_id==snapshot.goal.transportation_id;
        });
        if(model!=snapshot.vehicles.end()) {vehicle_missing=false;snapshot.goal.cell=cell_of(*snapshot.submap,model->pos,1);}
    }
    if (ff5_galuf_submarine_goal(snapshot.goal)) {
        if (snapshot.map_id == storyline::kFf5GalufSurface && snapshot.goal.storyline &&
            snapshot.vehicle.valid && snapshot.vehicle.id == storyline::kFf5GalufSubmarine) {
            snapshot.goal.cell = cell_of(*snapshot.submap, snapshot.position, 1);
            vehicle_missing = false;
        } else if (snapshot.map_id != storyline::kFf5GalufSurface) {
            const auto saved = std::find_if(snapshot.saved_vehicles.begin(), snapshot.saved_vehicles.end(), [](const auto& craft) {
                return craft.id == storyline::kFf5GalufSubmarine && craft.map == storyline::kFf5GalufSurface;
            });
            if (saved != snapshot.saved_vehicles.end()) {
                snapshot.goal.cell = {1, static_cast<int>(saved->cell.x), static_cast<int>(saved->cell.y)};
                vehicle_missing = false;
            }
        }
    }
    if (whale && snapshot.map_id != whale->world) {
        const auto* world = baked::submap_by_map_id(whale->world);
        for (const auto& saved : snapshot.saved_vehicles) {
            if (saved.id != whale->transport || saved.map != whale->world || !world) continue;
            const Cell cell{1, static_cast<int>(saved.cell.x), static_cast<int>(saved.cell.y)};
            if (!baked::in_bounds(baked::grids(*world), cell.x, cell.y)) continue;
            snapshot.goal.cell = cell;
            vehicle_missing = false;
            break;
        }
    }
    // Capture can finish after the player requested a moving encounter. Rebind
    // the owned goal to the captured actor rather than route to its old tile.
    if (const auto* actor = selected_live_npc(snapshot)) {
        snapshot.goal.cell=actor->cell;
        if(snapshot.submap->world)snapshot.goal.cell.layer=1;
    } else if(const auto object=selected_live_object(snapshot)) {
        snapshot.goal.cell=object->actor->cell;
    }
    if (snapshot.kind == TargetKind::Infer && game::is(game::Id::FF5) &&
        snapshot.map_id == 19 && snapshot.goal.map_id == snapshot.map_id) {
        const auto& goal = snapshot.goal;
        const auto* event = baked_by_entity_id(baked::grids(*snapshot.submap),goal.entity_id,
                                               baked::ObjType::Event,goal.cell,goal.raw_name);
        if (event && event->contains(goal.cell.x,goal.cell.y) && air_transitions::rift_entry(5,snapshot.map_id,*event))
            snapshot.kind = TargetKind::AirshipTransition;
    }
    Planned result;
    result.requested_at = snapshot.requested_at;
    result.vehicle = snapshot.vehicle;
    result.capture_ms = (snapshot.captured_at - snapshot.requested_at) * 1000;
    result.native_ms = snapshot.native_ms;
    result.capture_slices = snapshot.capture_slices;
    result.fixed_border_reads = snapshot.fixed_border_reads;
    result.queue_ms = (compute_started - snapshot.captured_at) * 1000;
    result.map_id = snapshot.map_id;
    result.start = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    result.locale = snapshot.locale;
    result.goal = lunar_destination ? lunar_destination->goal : snapshot.goal;
    result.kind = lunar_destination ? lunar_destination->kind : snapshot.kind;
    result.candidates = snapshot.candidates;
    result.defense=snapshot.defense;
    result.anticipated_release=snapshot.anticipated_release;
    result.name = snapshot.name; result.keep_destination = snapshot.keep_destination;
    result.auto_readout = snapshot.auto_readout;
    bool train_chest_prerequisite = false;
    const bool esper_chest = esper_cave_chests::selected(snapshot);
    // This exact chest needs the timed waterfall contact to be inactive.
    const bool waterfall_chest = game::is(game::Id::FF5) && snapshot.map_id == 478 &&
        snapshot.goal.map_id == 478 && snapshot.goal.entity_id == 12 && snapshot.goal.cell == Cell{1,10,8};
    const auto waterfall_state = waterfall_chest ? snapshot.state.scenario_value(358) : std::nullopt;
    if (waterfall_chest && !waterfall_state) {
        invalidate_active();
        clear_pending();
        result.path.reason = T(L"Navigation data is loading");
    } else if (on_whale || post_ronka_landing) {
        plan_story_landing(snapshot, result.start, result.path, post_ronka_landing);
        if (post_ronka_landing && result.path.success)
            result.goal.cell = result.path.walk_phases.front().cells.back();
    } else if (ronka_landing_event) {
        invalidate_active();
        clear_pending();
        result.path.reason = T(L"Destination is no longer available");
    } else if (snapshot.map_id == 160 && magnetic_cavern_target(snapshot.goal, snapshot.kind)) {
        prepare_magnetic_cavern_prefix(snapshot, result.path);
    } else if (istory_lamp_entrance_goal(snapshot.goal,snapshot.kind)) {
        prepare_istory_lamp(snapshot,result.path);
    } else if (snapshot.map_id != 1 && jachol_return::prepare(snapshot, result.path)) {
        // A cave escape has a short, source-qualified route to its next action.
    } else if(vehicle_missing)result.path.reason=T(L"Destination is no longer available");
    else if (ff5_galuf_submarine_goal(snapshot.goal)) {
        if (!plan_ff5_galuf_submarine(snapshot, result.start, result.path)) {
            invalidate_active();
            clear_pending();
            result.path.error = L"No path found";
        }
    }
    else if (snapshot.map_id != snapshot.goal.map_id && prepare_library_passage(snapshot, result.path)) {
        // The first physical leg has been proved in the current shelf layout.
    }
    else if (prepare_ronka_switch_prefix(snapshot, result.path, true)) {
        // Both confirmed doors are closed. Follow the reachable switch.
    }
    else if ((train_chest_prerequisite = phantom_train_chests::prepare(snapshot, result.path))) {
        // The selected chest stays active through the native detachment sequence.
    }
    else if (esper_chest) {
        esper_cave_chests::plan(snapshot, result.path);
    }
    else if (!prepare_ff6_factory_pickup(snapshot, result.path) &&
             !sealed_gate_chest_routes::plan(snapshot, result.path) &&
             !prepare_narshe_mine_entrance(snapshot, result.path) &&
             !plan_ff3_wrecked_ship_exit(snapshot, result.path) &&
             !plan_ff3_time_temple_exit(snapshot, result.path) &&
             !plan_ff3_shadows_return(snapshot, result.path) &&
             !plan_forest_chest(snapshot, result.path) &&
             !plan_pyramid_sixth_floor_chest(snapshot, result.path) &&
             !plan_pyramid_timed_floor(snapshot, result.path) &&
             !plan_pyramid_treasure_room_return(snapshot, result.path) &&
             !plan_ff5_moore_entrance(snapshot, result.path) &&
             !prepare_istory_spike_hazard(snapshot, result.path) &&
             !route_to_goal(nullptr, nullptr, snapshot.goal, snapshot.kind, snapshot.name, result.path)) {
        result.path.reason = result.path.error = T(L"Navigation map data unavailable");
    }
    if (whale && !on_whale && snapshot.map_id == whale->world && result.path.success &&
        result.path.next_map_id == 0 && !snapshot.active.phases.empty()) {
        auto& phase = snapshot.active.phases.back();
        // Boarding enters the cabin through a native script. Stop at this
        // manual boundary and let the next request use the cabin crystal.
        if (!phase.action_after.empty()) phase.action_after += L", ";
        phase.action_after += TF(L"board the {0}", {planning_vehicle_name(whale->transport, 8, {})});
        phase.manual_after = true;
        fill_result(*snapshot.submap, snapshot.active.phases, result.path);
    }
    if (!istory_lamp_entrance_goal(snapshot.goal,snapshot.kind))
        prepare_istory_lamp(snapshot,result.path);
    prepare_istory_spike_chest(snapshot,result.path);
    prepare_exdeath_floor_chest(snapshot,result.path);
    sealed_gate_chest_routes::prepare_lower_passage(snapshot,result.path);
    sealed_gate_chest_routes::describe_passage(snapshot, result.path);
    prepare_manual_key_prefix(snapshot,result.path);
    prepare_troia_passage_prefix(snapshot,result.path);
    prepare_baron_gate_prefix(snapshot,result.path);
    prepare_pirate_cave_prefix(snapshot,result.path);
    prepare_ronka_switch_prefix(snapshot, result.path);
    prepare_ff6_factory_conveyor(snapshot, result.path);
    prepare_fire_ship_prefix(snapshot, result.path);
    prepare_ghido_return(snapshot, result.path);
    prepare_pyramid_fall_exit(snapshot, result.path);
    if(snapshot.map_id==1) jachol_return::prepare(snapshot, result.path);
    if (snapshot.map_id == snapshot.goal.map_id && (!result.path.success || result.path.event_on_route))
        prepare_library_passage(snapshot, result.path);
    if (snapshot.map_id == 1) prepare_magnetic_cavern_prefix(snapshot, result.path);
    finish_magnetic_cavern_return_at_boarding(snapshot, result.path);
    if (ff5_phoenix_target(snapshot.goal,snapshot.kind)) prepare_ff5_phoenix_prefix(snapshot,result.path);
    // From the west wing the closed book passage can still prevent the route.
    // Keep the standard unreachable readout when the passage blocks the way.
    if (!result.path.success && snapshot.kind == TargetKind::Interact && surgate_barrel_goal(snapshot.goal) &&
        result.path.reason == T(L"Story gated")) {
        result.path.reason.clear();
        result.path.error = L"No path found";
    }
    annotate_selected_interaction(snapshot, result.path);
    if (waterfall_state == 0 && !result.path.success && result.path.reason.empty() &&
        result.path.error == L"No path found") {
        result.path.reason = T(L"Event required");
    }
    // Karnak's town initializer removes the solid flame group after receipt
    // 47. The gate-free route proof owns whether it is blocking this approach.
    if (!result.path.success && !result.goal.storyline && game::is(game::Id::FF5) &&
        result.goal.map_id == 87 && result.goal.entity_id == 144 &&
        result.goal.cell == Cell{2,12,39} && result.path.reason == T(L"Story gated") &&
        snapshot.state.scenario_value(47) == std::optional<int>(0))
        result.path.reason = T(L"Blocked by flames");
    // A campaign objective is already the next incomplete story step. A
    // failed approach describes missing directions, not a later story lock.
    if (result.goal.storyline && !result.path.success && result.path.reason == T(L"Story gated"))
        result.path.reason = T(L"No path to the next step");
    result.active = std::make_shared<ActiveRoute>(std::move(snapshot.active)); result.pending = std::move(snapshot.pending);
    result.flight_to_landing=std::move(snapshot.flight_to_landing);
    if (result.path.warning.empty()) result.path.warning = route_warning(result.path, snapshot.goal);
    apply_manual_readout(result.path, snapshot.goal.spoken_leg_limit, snapshot.auto_readout, snapshot.submap);
    const bool esper_prerequisite = esper_chest && result.active->key_approach && result.path.success;
    if ((train_chest_prerequisite && result.path.success) ||
        (esper_prerequisite && result.path.next_map_id)) {
        result.path.description = result.path.reason + L" " + result.path.description;
        result.path.full_description = result.path.reason + L" " + result.path.full_description;
    }
    result.pending.unfinished_readout = result.path.readout_limited;
    result.compute_ms = (frame::now() - compute_started) * 1000;
    return result;
}
DefenseAdvice defense_advice_snapshot(RouteSnapshot& snapshot,const DefenseContext& context) {
    DefenseAdvice out;
    if(context.enemies.size()>16)return out;
    modtext::LocaleScope locale(snapshot.locale);
    const auto old_goal=snapshot.goal;const auto old_position=snapshot.position;
    const auto old_kind=snapshot.kind;
    snapshot.goal=context.protected_actor;
    const auto* protected_actor=selected_live_npc(snapshot);
    if(!protected_actor){snapshot.goal=old_goal;return out;}
    const auto protected_cell=protected_actor->cell;
    int danger=4;
    for(const auto& enemy:context.enemies) {
        if(planning_cancelled())break;
        snapshot.goal=enemy;const auto* actor=selected_live_npc(snapshot);if(!actor)continue;
        if(actor->cell.layer>=0&&protected_cell.layer>=0&&actor->cell.layer!=protected_cell.layer)continue;
        const int distance=std::max(std::abs(actor->cell.x-protected_cell.x),std::abs(actor->cell.y-protected_cell.y));
        if(distance<danger){danger=distance;out.intercept=enemy;out.intercept->cell=actor->cell;}
    }
    if(out.intercept) {
        out.warning=context.warning;
        const auto original_obstacles=snapshot.obstacles;
        bool complete=true;int best=INT_MAX;
        for(int offset=0;offset<3;++offset) {
            const int slot=(context.current_party+offset)%3;
            if(!context.parties[static_cast<size_t>(slot)]){complete=false;continue;}
            // Compare the world after switching: release this corps' parked
            // marker and park the formerly active player. Other parties stay
            // solid, including narrow encounter approaches.
            snapshot.obstacles=original_obstacles;
            snapshot.obstacles.erase(std::remove_if(snapshot.obstacles.begin(),snapshot.obstacles.end(),[&](const auto& actor){return actor.party&&actor.party_slot==slot;}),snapshot.obstacles.end());
            if(slot!=context.current_party&&context.parties[static_cast<size_t>(context.current_party)]) {
                NativeObstacle active;active.party=true;active.party_slot=context.current_party;
                active.cell=*context.parties[static_cast<size_t>(context.current_party)];snapshot.obstacles.push_back(active);
            }
            snapshot.position=world_of_cell(*snapshot.submap,*context.parties[static_cast<size_t>(slot)]);
            snapshot.goal=*out.intercept;snapshot.kind=TargetKind::Interact;
            snapshot.previous_active.reset();snapshot.active={};snapshot.pending={};
            const auto plan=plan_single_snapshot(snapshot);
            if(plan.path.success&&plan.path.blocking_party<0&&!plan.path.npc_approach&&plan.path.step_count<best){best=plan.path.step_count;out.closest_party=slot;}
        }
        snapshot.obstacles=original_obstacles;
        // Do not claim a closest party while another party's pose is unknown.
        if(!complete)out.closest_party=-1;
        if(out.closest_party>=0)out.warning+=L" "+TF(L"Party {0} closest.",{std::to_wstring(out.closest_party+1)});
    }
    snapshot.goal=old_goal;snapshot.position=old_position;snapshot.kind=old_kind;
    return out;
}
Planned plan_snapshot(RouteSnapshot& snapshot) {
    if (snapshot.candidates.empty()) return plan_single_snapshot(snapshot);
    const auto started=frame::now();
    Planned first;
    const size_t count=std::min<size_t>(snapshot.candidates.size(),32);
    DefenseAdvice advice;
    if(snapshot.defense){SnapshotScope scope(snapshot);advice=defense_advice_snapshot(snapshot,*snapshot.defense);}
    std::vector<size_t> order;
    if(advice.intercept)for(size_t i=0;i<count;++i)
        if(snapshot.candidates[i].goal.entity_id==advice.intercept->entity_id)order.push_back(i);
    for(size_t i=0;i<count;++i)if(order.empty()||i!=order.front())order.push_back(i);
    for(size_t step=0;step<count;++step) {
        const auto i=order[step];
        if (snapshot.epoch && snapshot.epoch->load()!=snapshot.generation) break;
        if (snapshot.cancelled && snapshot.cancelled()) break;
        const auto& candidate=snapshot.candidates[i];
        snapshot.goal=candidate.goal; snapshot.kind=candidate.kind;
        snapshot.previous_active.reset(); snapshot.active={}; snapshot.pending={};
        auto result=plan_single_snapshot(snapshot);
        // A cross-floor or scripted same-floor leg already describes its
        // immediate native action. The final objective's action belongs only
        // at the last leg, so a ladder is not followed by "push the weight".
        if(!result.path.readout_limited&&result.path.next_map_id==0&&result.path.blocking_party<0&&!result.path.npc_approach&&
           (!result.active||!result.active->key_approach))
            result.path.guidance=candidate.instruction;
        result.path.guidance_index=static_cast<int>(i);
        result.path.defense_warning=advice.warning;
        if(step==0) first=result;
        if(result.path.success) {result.compute_ms=(frame::now()-started)*1000;return result;}
    }
    first.compute_ms=(frame::now()-started)*1000;
    return first;
}
void resolve_plan_name(Planned& result, const std::wstring& name) {
    modtext::LocaleScope locale(result.locale);
    if (result.path.next_map_id <= 0) return;
    const auto token = L"\uE000" + std::to_wstring(result.path.next_map_id) + L"\uE001";
    const auto old_phrase = TF(L"take the exit to {0}", {token});
    const auto phrase = name.empty() ? T(L"take the exit") : TF(L"take the exit to {0}", {name});
    auto replace = [&](std::wstring& value) {
        size_t at = 0;
        while ((at = value.find(old_phrase, at)) != std::wstring::npos) {
            value.replace(at, old_phrase.size(), phrase); at += phrase.size();
        }
    };
    replace(result.path.description); replace(result.path.full_description);
    for (auto& phase : result.path.walk_phases) replace(phase.action_after);
    if (result.active) for (auto& phase : result.active->phases) replace(phase.action_after);
}
template<class Result> bool still_current(const Result& result) {
    if (!ffpr::system::is_field_navigation_ready() || field::current_map_id() != result.map_id) return false;
    Cell now;
    if (!player_cell(field::map_handle(), field::player(), now) || !(now == result.start)) return false;
    const auto vehicle = field::current_vehicle();
    return vehicle.valid == result.vehicle.valid && (!vehicle.valid ||
        (vehicle.id == result.vehicle.id && vehicle.type == result.vehicle.type));
}
std::optional<Cell> moving_flight_cell(const Planned& result) {
    if (!result.goal.moving_flight_directions || !moving_flight(result.vehicle.id, result.vehicle.type) || result.goal.map_id!=result.map_id || result.path.next_map_id ||
        !result.vehicle.valid ||
        !ffpr::system::is_field_navigation_ready() || field::current_map_id()!=result.map_id) return {};
    const auto* map=baked::submap_by_map_id(result.map_id);
    if(!map||!map->world)return {};
    const auto vehicle=field::current_vehicle();
    Cell at;
    if(!vehicle.valid||vehicle.id!=result.vehicle.id||vehicle.type!=result.vehicle.type||
       !player_cell(field::map_handle(),field::player(),at)||at.layer!=result.start.layer)return {};
    return at;
}

std::optional<Cell> planned_landing(const Planned& result) {
    const auto& phases=result.path.walk_phases;
    if(!result.path.success||phases.size()!=2||phases.front().cells.empty()||
       phases.front().movement_transportation_id!=result.vehicle.id||
       phases.back().vehicle_before!=route_progress::VehicleAction::ConfirmLand||
       phases.back().action_cell!=phases.front().cells.back())return {};
    return phases.front().cells.back();
}

void rebase_flight(Planned& result, Cell at, std::function<bool()> cancelled) {
    const auto landing=planned_landing(result);
    if(!landing||!result.flight_to_landing||!result.active||result.path.next_map_id||result.path.event_on_route)return;
    auto flight=std::move(*result.flight_to_landing);
    if(flight.goals.size()!=1||flight.goals.front()!=*landing||flight.start!=result.start||
       flight.transportation_id!=result.vehicle.id)return;
    flight.start=at;
    flight.max_expansions=8192;
    flight.cancelled=std::move(cancelled);
    const double started=frame::now();
    auto leg=baked_route::find(flight);
    if(leg.found) {
        // The second phase starts at the same landing. Reformat the full route
        // on the worker and keep the exact original landing and walk.
        result.active->phases.front().cells=std::move(leg.cells);
        modtext::LocaleScope locale(result.locale);
        fill_result(*flight.submap,result.active->phases,result.path);
        apply_manual_readout(result.path, result.goal.spoken_leg_limit, result.auto_readout, flight.submap);
        result.pending.unfinished_readout = result.path.readout_limited;
        result.start=at;
    }
    result.compute_ms+=(frame::now()-started)*1000;
}

PathInfo flight_bearing(const Planned& result, Cell at) {
    const auto landing=planned_landing(result);
    const auto target=landing.value_or(result.goal.cell);
    const auto* map=baked::submap_by_map_id(result.map_id);
    const auto dx=std::remainder(float(target.x-at.x),float(map->width))*kTile;
    const auto dy=std::remainder(float(at.y-target.y),float(map->height))*kTile;
    auto distance=field::format_steps(std::hypot(dx,dy));
    if(dx!=0||dy!=0)distance+=L" "+field::direction_name({},{dx,dy,0});
    auto bearing=TF(L"{0} in a straight line",{distance});
    PathInfo advisory; // speech only, no path can be walked or committed
    advisory.reason=landing?TF(L"Planned landing is {0}",{bearing}):std::move(bearing);
    LOGF("[BakedNav] moving flight bearing map %d: compute %.3f ms, total %.3f ms",result.map_id,result.compute_ms,(frame::now()-result.requested_at)*1000);
    return advisory;
}
void commit_plan(Planned& result) {
    g_request_pending = false;
    auto& pending = result.keep_destination ? g_pending : g_preview_pending;
    if (!pending) pending = new Pending();
    g_published_route = std::move(result.active); g_active = g_published_route.get();
    *pending = std::move(result.pending);
    LOGF("[BakedNav] ready map %d: capture %.3f ms (%u slices, native %.3f ms), queue %.3f ms, compute %.3f ms, total %.3f ms, fixed-border %u",
        result.map_id, result.capture_ms, result.capture_slices, result.native_ms, result.queue_ms,
        result.compute_ms, (frame::now() - result.requested_at) * 1000,result.fixed_border_reads);
}
// Native owner only; no controller method invocation, allocation, hook or retained
// pointer. The map's controller registry is read only for a positively observed
//102 actor. A single4096-entry budget covers the ENTIRE snapshot, including all
// such actors and instruction scans; malformed/overload/unknown stays manual.
// Completed one-shot programs keep102 but clear currentInstruction. A live
// animation-only program is also stationary. Looping delays retain a later
// movement instruction; one-shot programs inspect only their remaining suffix.
bool instruction_will_move(void* fe,RouteSnapshot& snapshot) {
    constexpr unsigned limit=4096;
    if(!game::in(game::kFF3|game::kFF5|game::kFF6)||snapshot.routine_work>=limit||snapshot.routine_actors>=64)return false;
    ++snapshot.routine_actors;
    void* handle=field::map_handle();
    if(!kRoutineController.is(handle)||fRoutineManager.get()<0||fRoutineControllers.get()<0||
       fRoutineActor.get()<0||fRoutineCurrent.get()<0||fRoutineList.get()<0||
       fRoutineIndex.get()<0||fRoutineLoop.get()<0)return false;
    void* manager=ref::rd<void*>(handle,fRoutineManager);
    void* controllers=manager?ref::rd<void*>(manager,fRoutineControllers):nullptr;
    const int count=unity::list_count(controllers);
    if(count<=0||count>1024)return false;
    for(int i=0;i<count&&snapshot.routine_work<limit;++i) {
        ++snapshot.routine_work;void* controller=unity::list_at(controllers,i);
        if(!kRoutine.is(controller)||ref::rd<void*>(controller,fRoutineActor)!=fe)continue;
        if(!ref::rd<void*>(controller,fRoutineCurrent))return false;
        void* instructions=ref::rd<void*>(controller,fRoutineList);
        const int size=unity::list_count(instructions),index=ref::rd<int32_t>(controller,fRoutineIndex);
        if(size<=0||size>256||index<0||index>=size)return false;
        const int start=ref::rd<bool>(controller,fRoutineLoop)?0:index;
        for(int j=start;j<size&&snapshot.routine_work<limit;++j) {
            ++snapshot.routine_work;void* instruction=unity::list_at(instructions,j);
            if(kRoutineMove.is(instruction)||kRoutineLerp.is(instruction))return true;
        }
        return false;
    }
    return false;
}
// Shared exact native selector copy for ordinary and fixed-border observations.
// This deliberately rereads null/empty/changed lists for every request.
void capture_selector(void* property,NativeObstacle& out,const VehicleState& vehicle) {
    if(property&&r::fPropTargetTransportationIdList.get()>=0) {
        void* ids=ref::rd<void*>(property,r::fPropTargetTransportationIdList);
        if(ids) {
            out.transportation_restricted=true;out.transportation_ids=0;
            const int count=unity::list_count(ids);
            // Actual all-six masters use at most4 entries/ID19. Observe at most
            //64 values; malformed or unsupported selectors remain conservative.
            out.transportation_complete=count>=0&&count<=64;
            if(out.transportation_complete)for(int i=0;i<count;++i) {
                const int id=unity::list_value<int32_t>(ids,i);
                if(id<=0||id>=64){out.transportation_complete=false;break;}
                out.transportation_ids|=uint64_t(1)<<id;
            }
            if(!out.transportation_complete)out.transportation_ids=~uint64_t(0);
        }
    }
    const int current_id=vehicle.valid?vehicle.id:1;
    out.applies=!out.transportation_restricted||(current_id>0&&current_id<64&&
        (out.transportation_ids&(uint64_t(1)<<current_id))!=0);
}
bool capture_fixed_border(void* entity,RouteSnapshot& snapshot) {
    const auto* source=floating_border::identify(entity,snapshot.map_id);
    if(!source||fTriggerPower.get()<0)return false;
    NativeObstacle out;
    out.type=2;out.id=source->entity_id();out.cell={-1,source->tx,source->ty};out.fixed_border=source;
    out.trigger=ref::rd<bool>(entity,fTriggerPower);
    capture_selector(entity_property(entity),out,snapshot.vehicle);
    snapshot.obstacles.push_back(std::move(out));
    ++snapshot.fixed_border_reads;
    return true;
}
NativeObstacle capture_obstacle(void* fe, RouteSnapshot& snapshot) {
    NativeObstacle out;
    void* tr = unity::transform(fe);
    void* property = entity_property(fe);
    out.raw_name=(property?ref::rd_str(property,r::fPropName):std::wstring()).substr(0,256);
    out.type = object_type_of(property);
    out.id = property && r::fPropEntityId.get() >= 0 ? ref::rd<int32_t>(property, r::fPropEntityId) : 0;
    out.cell = cell_of(*snapshot.submap, unity::local_position(tr), game_object_layer(fe) - 9);
    if (out.cell.layer < 0 || out.cell.layer > 2 || snapshot.submap->world) out.cell.layer = -1;
    capture_selector(property,out,snapshot.vehicle);
    if (out.type == kObjCollisionEntity) {
        out.collider = kCollider.is(fe);
        out.enabled = !out.collider || ref::rd<bool>(fe, fColliderEnable);
        out.collision = out.collider ? ref::rd<int32_t>(fe, fColliderId) : 0;
    }
    // SwitchEvent30 is EventSwitchTriggerEntity, a native EventTriggerEntity
    // subclass. Its current power can be rearmed by Reset/Hide/OnTriggerExit;
    // copy it for this snapshot rather than infer permanent consumption.
    out.trigger = (out.type == 2 || out.type == 28 || out.type == 30) && kTrigger.is(fe)
        && !entity_is_scenery(fe) && ref::rd<bool>(fe, fTriggerPower);
    out.chest = r::kFieldTresureBox.is(fe); out.npc = r::kFieldNonPlayer.is(fe);
    if(out.npc&&game::is(game::Id::FF3)&&snapshot.map_id==1&&snapshot.submap->world)out.navigation_available=npc_navigation_available(fe);
    if(out.npc&&kNpcMovement.is(property)&&fNpcMoveType.get()>=0&&fNpcMoveStep.get()>=0) {
        // Synthetic/id-zero actors and moving actors near another NPC's baked
        // home must use their own routine.102 alone includes completed programs;
        // only a live controller with future movement can authorize waiting.
        const int type=ref::rd<int32_t>(property,fNpcMoveType),steps=ref::rd<int32_t>(property,fNpcMoveStep);
        const bool instruction_patrol=type==102&&instruction_will_move(fe,snapshot);
        out.movement_known=true;out.wanders=instruction_patrol||((type==2||type==3)&&steps>0);
    }
    if(out.npc && fCharaBox.get()>=0 && mBoxTrigger.ptr()) {
        void* box=ref::rd<void*>(fe,fCharaBox);
        if(!box || unity::alive(box)) {
            out.solidity_known=true;
            out.solid=box && !ref::call<bool>(mBoxTrigger,box);
        }
    }
    // Companion CanEnter/player movement explicitly swaps or passes this
    // follower. Its collider is a movement callback, not an impassable NPC.
    if(out.npc && party_entities::is_companion(fe)) {out.solidity_known=true;out.solid=false;}
    out.party=party_entities::is_native(fe);
    if(out.party)out.party_slot=party_entities::native_slot(fe);
    return out;
}
}

void cancel_requests() { cancel_route_work(); cancel_follow_work(); }
void interrupt_requests()
{
    ++g_request_serial;
    g_request_pending = false;
    g_quick_pending = false;
    g_route_owner.interrupt();
    g_follow_owner.interrupt();
    g_quick_owner.interrupt();
    g_browse_owner.interrupt();
}
bool request_pending() { return g_request_pending; }

void cancel_browse_route() {
    g_browse_owner.cancel();
    frame::cancel_label("BakedNav.BrowseCapture");
}

namespace {
void apply_storyline_spoiler(std::wstring& reason, const wchar_t* key)
{
    // The owner checks the current setting just before publish. A plan that
    // started with spoilers enabled cannot reveal a gate after they are off.
    if (key && ui::prefs::storyline_spoilers_enabled()) reason = T(key);
}

struct BrowsePlanned {
    BrowseRoute route;
    const wchar_t* storyline_spoiler_key = nullptr;
    double requested_at=0,capture_ms=0,native_ms=0,queue_ms=0,compute_ms=0;
    unsigned capture_slices=0,fixed_border_reads=0;
    int map_id = 0;
    Cell start;
    VehicleState vehicle;
    MapGoal goal;
    TargetKind kind = TargetKind::Infer;
};
BrowsePlanned plan_browse_snapshot(RouteSnapshot& snapshot) {
    const double compute_started=frame::now();
    // Browsing always evaluates the current snapshot from scratch. Kept walking
    // plans and trap receipts belong to explicit navigation, not list labels.
    snapshot.previous_active.reset(); snapshot.active = {}; snapshot.pending = {};
    auto planned = plan_snapshot(snapshot);
    BrowsePlanned result;
    result.requested_at=planned.requested_at;result.capture_ms=planned.capture_ms;
    result.native_ms=planned.native_ms;result.capture_slices=planned.capture_slices;result.queue_ms=planned.queue_ms;
    result.fixed_border_reads=planned.fixed_border_reads;
    result.map_id = planned.map_id; result.start = planned.start; result.vehicle = planned.vehicle;
    result.goal = std::move(planned.goal); result.kind = planned.kind;
    const auto& path = planned.path;
    result.route.direct = path.success && !path.next_map_id && !path.required_trap && !path.event_on_route;
    // An old remote chest row can resolve to its local native counterpart.
    // Use the proved walk for that row, since remote labels omit bearings.
    if (result.route.direct && game::is(game::Id::FF5) && planned.map_id != result.goal.map_id &&
        result.goal.object_type == int(baked::ObjType::TreasureBox) &&
        forest_routes::chest_floor(result.goal.map_id,result.goal.entity_id) == planned.map_id)
        result.route.direct = false;
    SnapshotScope scope(snapshot);
    const auto live = live_blockers(*snapshot.submap, baked::grids(*snapshot.submap), {});
    const bool selected_trap = snapshot.goal.map_id == snapshot.map_id &&
        std::any_of(baked::grids(*snapshot.submap).objects.begin(),baked::grids(*snapshot.submap).objects.end(),
            [&](const auto& object) { return baked::is_trap(object) && object.contains(snapshot.goal.cell.x,snapshot.goal.cell.y); });
    if(selected_trap)result.route.direct=false;
    // The selected step-on event is a usable destination. Do not count its own
    // final cell as an intervening event a second time after find() excluded it.
    std::vector<Cell> selected;
    if (game::is(game::Id::FF5) && snapshot.vehicle.id == ff5_boko_lap::mount &&
        snapshot.goal.map_id == snapshot.map_id &&
        ff5_boko_lap::checkpoint(snapshot.map_id,snapshot.goal.entity_id,snapshot.goal.cell))
        selected.push_back(snapshot.goal.cell);
    else if (game::is(game::Id::FF6) && snapshot.kind == TargetKind::Transition &&
        snapshot.goal.map_id == snapshot.map_id &&
        ff6_scripted_exits::vector_world_entry(snapshot.map_id,snapshot.goal.entity_id,snapshot.goal.raw_name))
        selected = goals_for(*snapshot.submap,snapshot.goal.cell,snapshot.kind).cells;
    else if (!selected_trap && (snapshot.kind == TargetKind::Infer || snapshot.kind == TargetKind::AirshipTransition) && snapshot.goal.map_id == snapshot.map_id &&
        std::any_of(baked::grids(*snapshot.submap).objects.begin(), baked::grids(*snapshot.submap).objects.end(),
            [&](const auto& object) { return baked_route::step_event(object) && !baked::is_trap(object) && object.contains(snapshot.goal.cell.x,snapshot.goal.cell.y); }))
        selected = goals_for(*snapshot.submap,snapshot.goal.cell,snapshot.kind).cells;
    auto root_movement=walk_request(*snapshot.submap,cell_of(*snapshot.submap,snapshot.position,snapshot.layer));
    world_mode(root_movement);live.apply_transport(root_movement);
    const bool surface_endpoint=path.success&&!path.npc_approach&&path.blocking_party<0&&
        snapshot.goal.map_id==snapshot.map_id&&nautilus_surface::matches(static_cast<int>(game::current()),snapshot.map_id,
            snapshot.goal.cell,snapshot.goal.entity_id,snapshot.goal.raw_name);
    const auto* current_endpoint = result.route.direct && snapshot.kind == TargetKind::Infer ?
        istory_current(*snapshot.submap,snapshot.goal) : nullptr;
    if (current_endpoint) selected = {{current_endpoint->layer,current_endpoint->tx,current_endpoint->ty}};
    for (const auto& phase : path.walk_phases) {
        const auto movement=phase_movement(root_movement,phase);
        // Surfacing is this exact marker's requested destination action. It
        // does not make the route to the marker indirect. Keep intervening
        // actions/events and partial blocker approaches under the normal rule.
        const bool own_surface=surface_endpoint&&phase.manual_after&& &phase==&path.walk_phases.back()&&
            !phase.cells.empty()&&phase.cells.back()==snapshot.goal.cell;
        const bool own_current = current_endpoint && !phase.manual_after && &phase == &path.walk_phases.back() &&
            !phase.cells.empty() && phase.cells.back() == selected.front();
        if (!phase.action_before.empty() || (!phase.action_after.empty()&&!own_surface&&!own_current) || event_on_route(phase.cells, live.triggers, selected,&movement))
            result.route.direct = false;
    }
    const bool random=std::any_of(path.walk_phases.begin(),path.walk_phases.end(),[](const auto&p){return p.random_transfer;});
    // The selected Boko entrance itself takes the party into B6. Its landing
    // is the result of following the directions and cannot be a prerequisite.
    const bool enters_istory_b6 = path.next_map_id == istory_lamp_room &&
        snapshot.vehicle.id == ff5_boko_lap::mount && istory_lamp_entrance_goal(snapshot.goal,snapshot.kind);
    const bool esper_prerequisite = esper_cave_chests::selected(snapshot) && planned.active->key_approach;
    if (path.success && path.next_map_id != planned.map_id && !random && !enters_istory_b6 && !esper_prerequisite) {
        result.route.via_map_id = path.next_map_id;
        if (baked::game_number() == 6 && planned.pending.incoming_transition) {
            const auto& hop = *planned.pending.incoming_transition;
            if (hop.destination == path.next_map_id)
                if (const auto* label = ff6_narshe::arrival(hop.map_id, hop.destination, hop.arrival))
                    result.route.via_arrival_label = label->name;
        }
    }
    result.route.reason = path.reason;
    result.storyline_spoiler_key = path.storyline_spoiler_key;
    if(random&&path.success)result.route.reason=T(L"Random warp required");
    if(selected_trap && result.route.reason.empty())result.route.reason=T(L"Trap required");
    if (!result.route.direct && result.route.reason.empty() && path.success)
        for(size_t i=0;i<path.walk_phases.size();++i) {
            const auto& phase=path.walk_phases[i];
            const bool before=phase.transportation_id>0&&!phase.action_before.empty();
            const bool after=phase.manual_after&&!phase.action_after.empty();
            if(before||after) {
                // A usable owned-vehicle route is not a missing vehicle. Match
                // the same specific action/name spoken by explicit directions,
                // but don't present a distant boarding heading as the next step.
                int approach=0;
                for(size_t j=0;j<i;++j) if(!path.walk_phases[j].cells.empty())
                    approach+=static_cast<int>(path.walk_phases[j].cells.size())-1;
                if(!before)approach+=route_progress::steps(phase);
                const auto& action=before?phase.action_before:phase.action_after;
                // Before the first vehicle action the captured current mode
                // still owns movement. Parked-vehicle approaches are on foot;
                // the destination vehicle does not decide this verb.
                const auto& moving=snapshot.vehicle;
                const wchar_t* approach_key=L"Walk {0}, then {1}";
                if(moving.valid) {
                    if(moving.type==3||moving.type==8||
                        (moving.type==7&&game::is(game::Id::FF4)))approach_key=L"Fly {0}, then {1}";
                    else if(moving.type==2||moving.type==6||
                        (moving.type==5&&moving.id==2&&game::in(game::kFF1|game::kFF2|game::kFF3)))
                        approach_key=L"Sail {0}, then {1}";
                }
                result.route.reason=approach>0
                    ? TF(approach_key, {field::format_steps(approach*kTile),action})
                    : action;
                break;
            }
        }
    if (!result.route.direct && result.route.reason.empty() && path.success)
        result.route.reason = route_warning(path,snapshot.goal);
    // The directions key can give a usable same-floor detour or a scripted
    // crossing with no change of map ID. Keep its first-leg instructions
    // instead of presenting that successful plan as unreachable.
    if (!result.route.direct && !result.route.via_map_id && result.route.reason.empty() && path.success)
        result.route.reason = path.description;
    result.compute_ms=(frame::now()-compute_started)*1000;
    // Route geometry, phase text and temporary plans are destroyed here on the
    // worker. Only small owned evidence goes back to the native owner.
    return result;
}
}

bool capture_vehicle_shortcuts_policy() {
    int mode=settings::get_int(ui::prefs::kPathfindingFilterMode,-1);
    if(mode<0)mode=ui::prefs::pathfinding_filter_enabled()?ui::prefs::kFilterCurrentFloor:ui::prefs::kFilterCurrentMap;
    return mode!=ui::prefs::kFilterCurrentFloor;
}
// Native-owner capture can span several frames. Start worker planning from the
// latest ready pose, rather than a tile sampled before that collection began.
// Keep the original vehicle receipt: still_current must reject any mode change.
// This samples ready values only; all route work remains on Navigation.
void refresh_capture_origin(RouteSnapshot& snapshot) {
    if(!frame::on_main_thread()||!ffpr::system::is_field_navigation_ready()||
       field::current_map_id()!=snapshot.map_id)return;
    void* player=field::player();void* transform=player?unity::transform(player):nullptr;
    if(!transform)return;
    const auto position=unity::local_position(transform);
    if(!std::isfinite(position.x)||!std::isfinite(position.y)||!std::isfinite(position.z))return;
    snapshot.position=position;
    snapshot.layer=snapshot.submap->world?1:player_layer(player,*snapshot.submap);
}
void request_browse_route(MapGoal goal, TargetKind kind, std::function<void(BrowseRoute)> publish) {
    const double requested_at=frame::now();
    cancel_browse_route();
    if (!ffpr::system::is_field_navigation_ready()) return;
    void* pl = field::player();
    const auto* submap = current_submap(field::map_handle());
    if (!submap || !pl || !unity::transform(pl)) { publish({}); return; }
    auto snapshot = std::make_shared<RouteSnapshot>(map_state::Resolver());
    snapshot->vehicle_shortcuts=capture_vehicle_shortcuts_policy();
    snapshot->requested_at = requested_at;
    snapshot->map_id = field::current_map_id(); snapshot->submap = submap;
    snapshot->position = unity::local_position(unity::transform(pl));
    snapshot->layer = submap->world ? 1 : player_layer(pl,*submap);
    snapshot->vehicle = field::current_vehicle(); snapshot->locale = modtext::lang();
    snapshot->goal = std::move(goal); snapshot->kind = kind;
    snapshot->epoch = g_browse_owner.epoch(); snapshot->generation = snapshot->epoch->load();
    auto entities = std::make_shared<EntityCursor>(); // native-owner closure only
    entities->cache_frame_roots=game::is(game::Id::FF3)&&snapshot->map_id==1;
    snapshot->native_ms=(frame::now()-requested_at)*1000;
    auto capture = [snapshot, entities, publish = std::move(publish)]() mutable {
        const double native_started=frame::now();
        if (snapshot->epoch->load() != snapshot->generation) return false;
        if (!ffpr::system::is_field_navigation_ready() || field::current_map_id() != snapshot->map_id) {
            cancel_browse_route(); return false;
        }
        CaptureBudget budget;
        bool more = true;
        while (budget.available()) {
            void* entity = nullptr;
            if (!(more = entities->next(entity))) break;
            if(capture_fixed_border(entity,*snapshot))continue;
            if (live_entity(entity) && entity_is_present(entity) && unity::transform(entity))
                snapshot->obstacles.push_back(capture_obstacle(entity, *snapshot));
        }
        ++snapshot->capture_slices;
        if (more) {snapshot->native_ms+=(frame::now()-native_started)*1000;return true;}
        capture_vehicle_names(*snapshot);
        refresh_capture_origin(*snapshot);
        snapshot->captured_at = frame::now();
        snapshot->native_ms+=(snapshot->captured_at-native_started)*1000;
        worker_job::start(g_browse_owner, std::move(*snapshot), &plan_browse_snapshot,
            [publish = std::move(publish)](BrowsePlanned result) mutable {
                if (!still_current(result)) {
                    if (result.map_id > 0 && result.map_id == field::current_map_id() && ffpr::system::is_field_navigation_ready())
                        request_browse_route(std::move(result.goal), result.kind, std::move(publish));
                    return;
                }
                // In particular, do not commit_plan: browsing must not redirect a
                // beacon/autowalk, remember a destination or consume a trap receipt.
                const double total_ms = (frame::now()-result.requested_at)*1000;
                if(total_ms > 25.0 || (result.map_id==1&&game::is(game::Id::FF3)))
                    LOGF("[BakedNav] browse ready map %d: capture %.3f ms (%u slices, native %.3f ms), queue %.3f ms, compute %.3f ms, total %.3f ms, fixed-border %u",
                         result.map_id,result.capture_ms,result.capture_slices,result.native_ms,result.queue_ms,result.compute_ms,total_ms,result.fixed_border_reads);
                apply_storyline_spoiler(result.route.reason, result.storyline_spoiler_key);
                publish(std::move(result.route));
            }, background::Lane::Navigation);
        return false;
    };
    if (capture()) frame::every_frame(std::move(capture), "BakedNav.BrowseCapture", INT_MAX);
}

struct ExitSnapshot {
    RouteSnapshot route;
    bool with_vehicles;
    bool story_filter = false;
    explicit ExitSnapshot(bool vehicles, map_state::Resolver state = map_state::Resolver())
        : route(std::move(state)), with_vehicles(vehicles) {route.vehicle_shortcuts=vehicles&&game::is(game::Id::FF3);}
};
DefenseAdvice defense_advice(ExitSnapshot& capture,const DefenseContext& context,std::function<bool()> cancelled) {
    capture.route.cancelled=std::move(cancelled);
    SnapshotScope scope(capture.route);
    return defense_advice_snapshot(capture.route,context);
}
std::shared_ptr<ExitSnapshot> begin_exit_capture(bool with_vehicles, bool indoor, bool story_filter) {
    if (!ffpr::system::is_field_navigation_ready()) return {};
    void* pl = field::player();
    const auto* sm = current_submap(field::map_handle());
    if (!sm || !pl || !unity::transform(pl)) return {};
    if (!sm->world && !indoor) return {};
    auto capture = std::make_shared<ExitSnapshot>(with_vehicles);
    capture->story_filter = story_filter;
    auto& snapshot = capture->route;
    snapshot.map_id = field::current_map_id(); snapshot.submap = sm;
    if(with_vehicles&&game::is(game::Id::FF6)&&snapshot.map_id==119)snapshot.vehicle_shortcuts=true;
    if(with_vehicles&&game::is(game::Id::FF4)&&snapshot.map_id==1)snapshot.vehicle_shortcuts=true;
    snapshot.position = unity::local_position(unity::transform(pl));
    snapshot.layer = sm->world ? 1 : player_layer(pl,*sm);
    snapshot.vehicle = field::current_vehicle();
    snapshot.locale=modtext::lang();
    return capture;
}
void capture_exit_obstacle(ExitSnapshot& capture, void* entity) {
    if(capture_fixed_border(entity,capture.route))return;
    if (live_entity(entity) && entity_is_present(entity) && unity::transform(entity))
        capture.route.obstacles.push_back(capture_obstacle(entity,capture.route));
}
void finish_exit_capture(ExitSnapshot& capture) {
    capture.route.auto_groups = field::owned_auto_vehicle_groups();
    const bool mounted_world = capture.route.submap->world && capture.route.vehicle.valid && capture.route.vehicle.type > 1;
    if (capture.with_vehicles || capture.story_filter || mounted_world) {
        capture.route.vehicles = field::vehicles_on_map();
        if (capture.route.vehicle_shortcuts && game::is(game::Id::FF4) && capture.route.map_id==1)
            capture.route.hovercraft_carried=ffpr::fieldnav::vehicle_landing::hovercraft_carried();
        for (auto& vehicle : capture.route.vehicles) vehicle.game = nullptr;
        if(game::is(game::Id::FF3)&&settings::get_int(ui::prefs::kPathfindingFilterMode,-1)==ui::prefs::kFilterWorldMap)
            capture.route.saved_vehicles=field::saved_world_vehicles();
        if(game::is(game::Id::FF6)&&capture.route.map_id==119)
            capture.route.saved_vehicles=field::saved_world_vehicles();
    }
}
bool exit_snapshot_world(const ExitSnapshot& capture) { return capture.route.submap->world; }
bool exit_snapshot_stationary_inventory(const ExitSnapshot& capture) {
    return game::is(game::Id::FF3)&&(capture.route.map_id==1||capture.route.map_id==3||capture.route.map_id==4)&&capture.route.submap&&capture.route.submap->world&&!capture.route.obstacles.empty()&&
        // Non-actionable world puppets are not navigation rows and world
        // movement does not treat them as NPC obstacles. Reject actual native
        // interaction candidates, including ones omitted by list filters.
        std::none_of(capture.route.obstacles.begin(),capture.route.obstacles.end(),[](const auto& actor){return (actor.npc&&actor.navigation_available)||actor.party;});
}
bool teleport_landing_safe(ExitSnapshot& capture, Vec3 target) {
    auto& snapshot = capture.route;
    if (!snapshot.submap || !std::isfinite(target.x) || !std::isfinite(target.y) || !std::isfinite(target.z)) return false;
    SnapshotScope scope(snapshot);
    const auto& sm = *snapshot.submap;
    // Validate coordinates before conversion; float-to-int overflow is undefined.
    const double x = sm.width * .5 + target.x / kTile, y = sm.height * .5 - target.y / kTile;
    if (x < 0 || y < 0 || x >= sm.width || y >= sm.height) return false;
    const auto& g = baked::grids(sm);
    auto req = walk_request(sm, {snapshot.layer, static_cast<int>(x), static_cast<int>(y)});
    world_mode(req);
    req.passages = game::flags().has_hidden_passages;
    const auto live = live_blockers(sm, g, {});
    req.blocked = live.hard(); req.directional = live.directional;live.apply_transport(req);
    // Landing directly on a closed door skips its approach contact.
    for(const auto& door:live.walk_open_doors)req.blocked.push_back(door.cell);
    // World-map NPCs/chests are also solid teleport landings, even though world routing
    // normally only collects story gates there.
    if (sm.world) for (const auto& raw : snapshot.obstacles)
        if (raw.chest || (raw.npc && (!raw.solidity_known || raw.solid))) req.blocked.push_back(raw.cell);
    req.live_hazards = true; req.hazards = live.triggers;
    req.live_traps = true; req.traps = live.traps;
    return baked_route::safe_landing(req, g, req.start);
}
int exit_snapshot_vehicle(const ExitSnapshot& capture) { return capture.route.vehicle.valid ? capture.route.vehicle.id : 0; }
std::optional<AirTransitionTarget> nautilus_surface_target(ExitSnapshot& capture,std::function<bool()> cancelled,bool require_reachable) {
    auto& snapshot=capture.route;snapshot.cancelled=cancelled;
    modtext::LocaleScope locale(snapshot.locale);SnapshotScope scope(snapshot);
    const auto* sm=snapshot.submap;
    if(!game::is(game::Id::FF3)||snapshot.map_id!=nautilus_surface::map||!sm||!sm->world||planning_cancelled())return {};
    const auto* surface=baked::submap_by_map_id(nautilus_surface::destination);
    const auto* submarine=baked::transport(14);const auto& grid=baked::grids(*sm);
    const auto at=nautilus_surface::cell;
    // Pin the actual native surfacing terrain and corresponding surface water,
    // rather than turning an arbitrary underwater tile into a transition.
    if(!surface||!surface->world||!submarine||
       !baked::group_lands(submarine->landing_group,baked::attribute(grid,at.x,at.y))||
       baked::attribute(baked::grids(*surface),at.x,at.y)!=16)return {};
    int distance=-1;
    if(snapshot.vehicle.valid&&snapshot.vehicle.id==14&&snapshot.vehicle.type==kTransportSubmarine) {
        auto req=walk_request(*sm,cell_of(*sm,snapshot.position,snapshot.layer));world_mode(req);
        req.goals={at};req.goals_open=false;
        const auto live=live_blockers(*sm,grid,{});req.blocked=live.hard();req.directional=live.directional;live.apply_transport(req);
        req.live_hazards=true;req.hazards=live.triggers;req.live_traps=true;req.traps=live.traps;
        const auto path=baked_route::find(req);if(path.found)distance=static_cast<int>(path.cells.size())-1;
    }
    if(planning_cancelled()||(require_reachable&&distance<0))return {};
    AirTransitionTarget result;result.goal.map_id=nautilus_surface::map;result.goal.cell=at;
    result.goal.entity_id=nautilus_surface::entity;result.goal.raw_name=nautilus_surface::identity;
    result.position=world_of_cell(*sm,at);result.distance=distance;result.destination_map=nautilus_surface::destination;
    result.name=T(L"Surface near Doga's Village");return result;
}
std::optional<AirTransitionTarget> air_transition_target(ExitSnapshot& capture,const std::optional<MapGoal>& continued,
    const std::optional<MapGoal>& selected,std::function<bool()> cancelled,bool story_entry,bool require_reachable) {
    auto& snapshot=capture.route; snapshot.cancelled=cancelled; modtext::LocaleScope locale(snapshot.locale); SnapshotScope scope(snapshot);
    const auto* sm=snapshot.submap;
    if (story_entry && post_ronka_landing_available(snapshot)) {
        const auto start = cell_of(*sm, snapshot.position, snapshot.layer);
        const auto route = find_story_landing(snapshot, start, true);
        if (!route.found || planning_cancelled()) return {};
        AirTransitionTarget result;
        result.goal.map_id = snapshot.map_id;
        result.goal.cell = route.cells.back();
        result.goal.entity_id = ronka_routes::kLandingEvent;
        result.goal.raw_name = ronka_routes::kLandingIdentity;
        result.position = world_of_cell(*sm, result.goal.cell);
        result.name = T(L"Land the airship");
        result.distance = route.steps();
        return result;
    }
    if(!sm||!sm->world||!game::is(game::Id::FF3)||(snapshot.map_id!=1&&snapshot.map_id!=2&&snapshot.map_id!=4))return {};
    if(story_entry&&snapshot.map_id!=4)return {};
    if(story_entry&&std::none_of(baked::grids(*sm).objects.begin(),baked::grids(*sm).objects.end(),[&](const auto& o){
        return air_transitions::saronia_entry(3,4,o)&&planning_object_active(*sm,o)&&!snapshot.state.consumed(*sm,o);
    }))return {};
    const auto& g=baked::grids(*sm);auto req=walk_request(*sm,cell_of(*sm,snapshot.position,snapshot.layer));world_mode(req);
    if(!baked::in_bounds(g,req.start.x,req.start.y))return {};
    req.cancelled=cancelled;const auto live=live_blockers(*sm,g,{});req.blocked=live.hard();req.directional=live.directional;live.apply_transport(req);
    req.live_hazards=true;req.hazards=live.triggers;req.live_traps=true;req.traps=live.traps;
    struct Flight { int id,approach; baked_route::Request request; baked_route::Reach reach; };
    std::vector<Flight> flights;
    auto add=[&](int id,Cell at,int approach) {
        const int air=id==13?6:id==16?15:id;const auto* row=baked::transport(air);
        if(!row)return;
        if(story_entry ? (air!=6&&air!=15) : !air_transitions::possible_aircraft(static_cast<int>(game::current()),snapshot.map_id,air))return;
        auto movement=req;movement.start=at;movement.vehicle_group=row->group;movement.vehicle_type=row->type;movement.landing_group=row->landing_group;
        movement.transportation_id=air;movement.goals_open=false;
        baked_route::Reach reach;
        if(id==13||id==16) {auto enterprise=req;enterprise.start=at;enterprise.transportation_id=id;reach=baked_route::enterprise_route(enterprise,false,false,true).air;}
        else reach=baked_route::flood(movement);
        flights.push_back({air,approach,std::move(movement),std::move(reach)});
    };
    const int current_air=snapshot.vehicle.id==13?6:snapshot.vehicle.id==16?15:snapshot.vehicle.id;
    const bool mounted_air=snapshot.vehicle.valid&&(story_entry?(current_air==6||current_air==15):
        air_transitions::possible_aircraft(static_cast<int>(game::current()),snapshot.map_id,current_air));
    // Player1 is a valid native transportation. It is not a mounted flight,
    // and must not consume this branch before parked aircraft are considered.
    if(mounted_air)add(snapshot.vehicle.id,req.start,0);
    else if(capture.with_vehicles&&req.vehicle_group==0) {
        auto foot=req;foot.vehicle_group=foot.vehicle_type=foot.landing_group=0;const auto reach=baked_route::flood(foot);
        for(const auto& v:snapshot.vehicles) {
            if(cancelled&&cancelled())return {};
            const auto* row=baked::transport(v.transportation_id);if(!row)continue;
            const auto at=cell_of(*sm,v.pos,snapshot.layer);int best=-1;
            for(const auto& d:std::array<Cell,4>{{{1,0,-1},{1,1,0},{1,0,1},{1,-1,0}}}) {
                Cell beside{at.layer,(at.x+d.x+g.width)%g.width,(at.y+d.y+g.height)%g.height};
                if(!boarding_approach::allowed(foot,*row,beside,at))continue;
                const int n=reach.distance(beside);if(n>=0&&(best<0||n<best))best=n;
            }
            if(best>=0)add(v.transportation_id,at,best+1);
        }
    }
    std::optional<AirTransitionTarget> best;int best_priority=-1,best_metric=INT_MAX;
    auto identity=[&](const MapGoal& goal,const baked::Object& o,const std::wstring& raw) {
        return goal.map_id==snapshot.map_id&&goal.cell.x==o.tx&&goal.cell.y==o.ty&&
            (goal.entity_id<0||goal.entity_id==o.entity_id())&&(goal.raw_name.empty()||goal.raw_name==raw);
    };
    for(const auto& object:g.objects) {
        if(cancelled&&cancelled())return {};
        const auto* rule=story_entry?air_transitions::saronia_entry(3,snapshot.map_id,object):
            air_transitions::match(static_cast<int>(game::current()),snapshot.map_id,object);
        if(!rule||!planning_object_active(*sm,object)||(story_entry&&snapshot.state.consumed(*sm,object)))continue;
        Cell at{snapshot.layer,object.tx,object.ty};const auto raw=baked::object_identifier(object);
        int distance=-1;
        for(auto& flight:flights) {
            if(!air_transitions::accepts(*rule,flight.id)||!baked_route::open(flight.request,g,at))continue;
            if(std::any_of(flight.request.blocked.begin(),flight.request.blocked.end(),[&](const Cell& c){return c.x==at.x&&c.y==at.y&&(c.layer<0||c.layer==at.layer);}))continue;
            int d=flight.reach.distance(at);
            // The event may itself be terminal/hazard: enter only as the final edge.
            flight.request.goals={at};flight.request.terminal_goal=true;
            for(const auto& side:std::array<Cell,4>{{{1,0,-1},{1,1,0},{1,0,1},{1,-1,0}}}) {
                Cell from{at.layer,(at.x+side.x+g.width)%g.width,(at.y+side.y+g.height)%g.height};
                const int n=flight.reach.distance(from);if(n>=0&&baked_route::edge_allowed(flight.request,g,from,at)&&(d<0||n+1<d))d=n+1;
            }
            if(d>=0&&(distance<0||d+flight.approach<distance))distance=d+flight.approach;
        }
        if(distance<0) {
            if(require_reachable)continue;
            // Current map discovers the same physical provider independently
            // of an immediate ride. Keep one nearest genuine native trigger,
            // and leave distance unknown; selected routing still proves access.
            bool physical=false;
            for(const auto& row:baked::transports())if(air_transitions::accepts(*rule,row.id)) {
                auto flight=req;flight.vehicle_group=row.group;flight.vehicle_type=row.type;
                if(baked_route::open(flight,g,at)){physical=true;break;}
            }
            if(!physical)continue;
        }
        const int priority=continued&&identity(*continued,object,raw)?2:selected&&identity(*selected,object,raw)?1:0;
        const int dx=std::abs(at.x-req.start.x),dy=std::abs(at.y-req.start.y);
        const int metric=distance>=0?distance:std::min(dx,g.width-dx)+std::min(dy,g.height-dy);
        if(best) {
            if(priority<best_priority)continue;
            if(priority==best_priority) {
                if(best->distance>=0&&distance<0)continue;
                if((best->distance>=0)==(distance>=0)&&metric>=best_metric)continue;
            }
        }
        AirTransitionTarget value;value.goal.map_id=snapshot.map_id;value.goal.cell=at;value.goal.entity_id=object.entity_id();value.goal.raw_name=raw;
        value.position=world_of_cell(*sm,at);value.distance=distance;value.destination_map=rule->destination;
        if(rule->map==1&&rule->script==341) {
            const auto flag=snapshot.state.scenario_value(66);
            if(flag)value.destination_map=*flag?4:2;
        }
        const wchar_t* destination=rule->destination==1?L"Floating Continent":L"Surface World";
        value.name=story_entry?T(L"Saronia Airspace"):TF(L"Exit to {0}",{T(destination)});
        best=std::move(value);best_priority=priority;best_metric=metric;
    }
    return best;
}
std::vector<bool> story_gate_mask(ExitSnapshot& capture, const std::vector<StoryTarget>& targets,
                                 std::function<bool()> cancelled) {
    auto& snapshot = capture.route;
    snapshot.cancelled = std::move(cancelled);
    SnapshotScope scope(snapshot);
    std::vector<bool> hidden(targets.size(),false);
    const auto* here = snapshot.submap;
    if (!here || targets.empty() || planning_cancelled()) return hidden;
    const auto live = live_blockers(*here,baked::grids(*here),{});
    // One pair of graph traversals for the entire list, rather than a complete
    // route search per entity. Each arrival is flooded once per traversal. The
    // graph uses the planner's exact edge, gate, pressure-state and PointIn rules.
    std::unordered_map<int,std::vector<size_t>> rows;
    namespace continent = ffpr::ff6::floating_continent;
    const bool floating = baked::game_number()==6 && continent::region(snapshot.map_id);
    const auto escape_started = floating ? snapshot.state.scenario_value(continent::escape_started) : std::nullopt;
    for (size_t i=0;i<targets.size();++i) {
        const auto& goal=targets[i].goal;
        if (floating) {
            // The two chest routes depend on native receipts. Relaxing
            // collision cannot distinguish an operable switch from the timer.
            const int chest = continent::selected_chest(goal);
            if (chest==continent::escape_chest) {
                hidden[i]=escape_started==0;
                continue;
            }
            if (chest==continent::switch_chest && escape_started!=1) continue;
        }
        if (ff6_factory::local_route(snapshot.map_id, goal.map_id) && baked::game_number() == 6) continue;
        const auto* sm=baked::submap_by_map_id(goal.map_id);
        if (!sm || goal.cell.layer<0 || goal.cell.layer>2 || !baked::in_bounds(baked::grids(*sm),goal.cell.x,goal.cell.y)) continue;
        rows[baked::submap_index(sm)].push_back(i);
    }
    struct Coverage { std::vector<bool> reached; bool complete=true; };
    const auto traverse = [&](bool gates) {
        Coverage out{std::vector<bool>(targets.size(),false),true};
        size_t remaining=0;
        for(const auto& [map,indices]:rows)remaining+=indices.size();
        if(!remaining)return out;
        struct Arrival { const baked::Submap* map; Cell at; };
        std::vector<Arrival> queue{{here,cell_of(*here,snapshot.position,snapshot.layer)}};
        for (size_t next=0;next<queue.size();++next) {
            if (planning_cancelled()) { out.complete=false; return out; }
            const auto [sm,at]=queue[next];
            const auto& grid=baked::grids(*sm);
            auto movement=walk_request(*sm,at);
            if (sm==here) {
                world_mode(movement);
                movement.blocked=live.hard(gates);
                live.apply_transport(movement,gates);
                if(gates)movement.directional=live.directional;
                movement.live_hazards=movement.live_traps=true;
                movement.hazards=live.triggers;movement.traps=live.traps;
            } else map_state::add_obstacles(snapshot.state,*sm,movement,gates);
            // Ordinary scene triggers must remain available as progression
            // actions, including destinations reached after their scene plays.
            movement.ignore_hazards=true;
            const auto reach=baked_route::flood(movement);
            baked_route::Reach landed,parked;
            auto foot=movement;foot.vehicle_group=foot.vehicle_type=foot.landing_group=0;
            if(sm->world) {
                if(movement.vehicle_group>0) {
                    landed=land_after_ride(movement,reach);
                    if(game::is(game::Id::FF3)&&snapshot.vehicle_shortcuts) {
                        auto walking=foot;walking.transportation_id=0;
                        parked=parked_vehicle_reach(walking,landed);
                    }
                }
                else parked=parked_vehicle_reach(movement,reach);
            }
            const auto found=rows.find(baked::submap_index(sm));
            if(found!=rows.end())for(size_t index:found->second) {
                if(planning_cancelled()) { out.complete=false;return out; }
                if(out.reached[index])continue;
                snapshot.goal=targets[index].goal;
                Cell target=snapshot.goal.cell;
                if(const auto* actor=selected_live_npc(snapshot))target=actor->cell;
                baked::Object actor;
                const auto kind=targets[index].kind;
                const auto* interaction=live_interaction(*sm,target,kind,actor)?&actor:nullptr;
                const auto test=[&](baked_route::Request request,const baked_route::Reach& flood) {
                    if(!flood.submap)return false;
                    request.goals=baked_route::goals_for(request,target,goal_kind(kind),interaction).cells;
                    request.allow_trap_goal=true;
                    return baked_route::transition_distance(request,flood)>=0||precision_goal_distance(request,flood,request.goals)>=0;
                };
                out.reached[index]=test(movement,reach)||test(foot,landed)||test(foot,parked);
                if(out.reached[index])--remaining;
            }
            if(!remaining)return out;
            // Remote browsing never crosses a world map. A world-map list is
            // checked using walking, riding and legal owned-vehicle landings.
            if(sm->world)continue;
            for(const auto& edge:edges_of(grid,sm==here?snapshot.map_id:sm->first_map_id)) {
                if(planning_cancelled()) { out.complete=false;return out; }
                const auto& object=*edge.object;
                if(!snapshot.state.active(*sm,object)||snapshot.state.consumed(*sm,object))continue;
                const auto* dest=baked::submap_by_map_id(edge.dest_map_id);
                if(!dest||dest->world)continue;
                if(distance_to_object(movement,reach,object,at.layer,false)<0)continue;
                const auto* entry=point_in(*dest,edge.dest_point,snapshot.state);
                if(!entry)continue;
                const Cell arrival{entry->layer,entry->tx,entry->ty};
                if(std::any_of(queue.begin(),queue.end(),[&](const Arrival& old){return old.map==dest&&old.at==arrival;}))continue;
                if(queue.size()>=static_cast<size_t>(kMaxVisitedMaps)) { out.complete=false;continue; }
                queue.push_back({dest,arrival});
            }
        }
        // World-local entrances can lie beyond an actual dungeon return. Use
        // the same shared batch as eligibility, including the gate-disabled
        // proof pass; local terrain alone cannot establish their story gate.
        if(here->world&&!planning_cancelled()) {
            std::vector<const baked::Object*> doors;std::vector<size_t> indices;
            for(size_t i=0;i<targets.size();++i)if(!out.reached[i]&&targets[i].kind==TargetKind::Transition&&targets[i].goal.map_id==snapshot.map_id) {
                const auto& goal=targets[i].goal;
                for(const auto& object:baked::grids(*here).objects)if(object.type==baked::ObjType::GotoMap&&object.contains(goal.cell.x,goal.cell.y)&&
                    (goal.entity_id<0||goal.entity_id==object.entity_id())&&(goal.raw_name.empty()||goal.raw_name==baked::object_identifier(object))) {
                    doors.push_back(&object);indices.push_back(i);
                }
            }
            if(!doors.empty()) {
                MapGoal goal;goal.map_id=snapshot.map_id;std::vector<int> distances;
                const auto graph=find_across(nullptr,nullptr,goal,gates,true,true,true,&doors,&distances);
                for(size_t i=0;i<distances.size();++i)if(distances[i]>=0)out.reached[indices[i]]=true;
                if(graph.incomplete&&std::any_of(indices.begin(),indices.end(),[&](size_t i){return !out.reached[i];}))out.complete=false;
            }
        }
        return out;
    };
    const auto closed=traverse(true);
    if(!closed.complete || planning_cancelled())return hidden;
    bool remaining=false;
    for(const auto& [map,indices]:rows)for(size_t index:indices)remaining|=!closed.reached[index];
    if(!remaining)return hidden;
    const auto open=traverse(false);
    if(planning_cancelled())return hidden;
    for(const auto& [map,indices]:rows)
        for(size_t index:indices)hidden[index]=!closed.reached[index]&&open.reached[index];
    return hidden;
}
std::vector<int> exit_distances(ExitSnapshot& capture, const std::vector<ExitTarget>& targets,
                              std::function<bool()> cancelled) {
    if(targets.empty())return {};
    auto& snapshot = capture.route;
    snapshot.cancelled = cancelled;
    SnapshotScope scope(snapshot);
    IndoorRouteFloods indoor_distances;
    indoor_distances.distances_only=true;
    const auto* sm = snapshot.submap;
    const auto& g = baked::grids(*sm);
    auto req = walk_request(*sm,cell_of(*sm,snapshot.position,snapshot.layer));
    world_mode(req);
    req.cancelled = cancelled;
    const auto live = live_blockers(*sm,g,{});
    req.blocked = live.hard(); req.directional = live.directional;live.apply_transport(req);
    req.live_hazards = true; req.hazards = live.triggers;
    req.live_traps = true; req.traps = live.traps;
    const auto reach = baked_route::flood(req);
    const auto landed = land_after_ride(req,reach);
    std::optional<HovercraftRoute> hovercraft;
    bool hovercraft_ready=false;
    auto hovercraft_distance=[&](Cell at,baked_route::GoalKind kind) {
        if (!hovercraft_ready) {
            hovercraft_ready=true;
            hovercraft=prepare_hovercraft_route(req);
        }
        if (!hovercraft) return -1;
        auto ground=hovercraft->foot;
        ground.goals=baked_route::goals_for(ground,at,kind).cells;
        ground.goals_open=true;
        return baked_route::transition_distance(ground,hovercraft->landed);
    };
    baked_route::Reach parked;
    bool parked_ready=false;
    struct MountedReach {int id=0,approach=0; baked_route::Reach reach;};
    std::vector<MountedReach> mounted;
    bool mounted_ready=false;
    baked_route::Reach story_air;
    baked_route::Request story_flight;
    bool story_air_ready=false;
    auto foot = req; foot.vehicle_group = foot.vehicle_type = foot.landing_group = 0;
    const auto prepare_parked=[&] {
        if(parked_ready)return;
        parked_ready=true;
        if(!capture.with_vehicles)return;
        if(req.vehicle_group>0) {
            if(!game::is(game::Id::FF3))return;
            auto walking=foot;walking.transportation_id=0;
            parked=parked_vehicle_reach(walking,landed);
        } else parked=parked_vehicle_reach(req,reach);
    };
    std::vector<int> result(targets.size(),-1);
    int unavailable_ff5_surface = 0;
    // A sea destination cannot use a flood of positions reached after landing.
    // Share the actual owned boarding/sailing planner for entries and events.
    const auto ship_distance=[&](const Cell& at,const ShipGoal& goal,TargetKind kind) {
        if(!goal.source||!goal.ids||(cancelled&&cancelled()))return -1;
        if(goal.transition&&!snapshot.state.active(*sm,*goal.source))return -1;
        auto assisted=std::make_unique<RouteSnapshot>(snapshot);
        assisted->goal={};assisted->goal.map_id=snapshot.map_id;assisted->goal.cell=at;
        assisted->goal.entity_id=goal.source->entity_id();assisted->goal.raw_name=baked::object_identifier(*goal.source);
        assisted->kind=kind;if(cancelled)assisted->cancelled=cancelled;
        const auto plan=plan_snapshot(*assisted);
        return plan.path.success?plan.path.step_count:-1;
    };
    for (size_t i=0; i<targets.size(); ++i) {
        if (cancelled && cancelled()) return result;
        const auto& target = targets[i];
        if (target.map_id > 0 && target.map_id != snapshot.map_id) {
            if (target.map_id == unavailable_ff5_surface) continue;
            MapGoal goal; goal.map_id = target.map_id; goal.cell = target.cell;
            if(game::is(game::Id::FF6)&&snapshot.map_id==119) {
                const auto* destination=baked::submap_by_map_id(goal.map_id);
                if(destination&&destination->world) {
                    auto assisted=std::make_unique<RouteSnapshot>(snapshot);
                    assisted->goal=goal;assisted->kind=TargetKind::Transition;
                    assisted->previous_active.reset();assisted->active={};assisted->pending={};
                    const auto plan=plan_snapshot(*assisted);
                    if(plan.path.success)result[i]=plan.path.step_count;
                    continue;
                }
            }
            if(sm->world&&baked::submap_by_map_id(target.map_id)&&baked::submap_by_map_id(target.map_id)->world&&game::is(game::Id::FF3)) {
                const auto journey=world_map_journey(goal);
                if(journey.found)result[i]=journey.total;
                continue;
            }
            auto leg = find_across(nullptr,nullptr,goal);
            if (!leg.found && !leg.incomplete) {
                const bool no_arrival = leg.exhausted_before_goal_map;
                leg = find_across(nullptr,nullptr,goal,true,true);
                // World Map inventory groups entrances on the surface even
                // when this pose has no map-graph arrival there. Once both
                // searches exhaust before the surface, changing only the
                // goal cell cannot help. The later vehicle pass can still
                // use surfacing, and explicit directions have their own plan.
                if (no_arrival && leg.exhausted_before_goal_map && game::is(game::Id::FF5) &&
                    ff5_submarine_pair(target.map_id).surface == target.map_id &&
                    snapshot.pending.goal.map_id != target.map_id)
                    unavailable_ff5_surface = target.map_id;
            }
            if (leg.found) result[i] = leg.steps_total;
            continue;
        }
        const Cell at = cell_of(*sm,target.position,snapshot.layer);
        const bool story_entry=game::is(game::Id::FF3)&&snapshot.map_id==4&&std::any_of(g.objects.begin(),g.objects.end(),[&](const auto& object){
            return object.contains(at.x,at.y)&&planning_object_active(*sm,object)&&
                air_transitions::saronia_entry(static_cast<int>(game::current()),snapshot.map_id,object);
        });
        if(story_entry) {
            // A scene entered in flight must not use town transition_distance:
            // that helper deliberately requires dismounting. One copied flight
            // flood serves the whole native trigger cluster, never one per row.
            if(!story_air_ready) {
                story_air_ready=true;
                if(snapshot.vehicle.valid&&baked_route::enterprise_pair(snapshot.vehicle.id)) {
                    story_flight=req;story_flight.vehicle_group=6;story_flight.vehicle_type=3;
                    story_flight.transportation_id=(snapshot.vehicle.id==15||snapshot.vehicle.id==16)?15:6;story_flight.landing_group=5;story_flight.goals_open=false;
                    if(baked_route::open(story_flight,g,story_flight.start))story_air=baked_route::flood(story_flight);
                }
            }
            if(story_air.submap&&baked_route::open(story_flight,g,at)&&
               std::none_of(story_flight.blocked.begin(),story_flight.blocked.end(),[&](const Cell& c){return c.x==at.x&&c.y==at.y&&(c.layer<0||c.layer==at.layer);})) {
                int distance=story_air.distance(at);
                story_flight.goals={at};story_flight.terminal_goal=true;
                for(const auto& side:std::array<Cell,4>{{{1,0,-1},{1,1,0},{1,0,1},{1,-1,0}}}) {
                    Cell from{at.layer,(at.x+side.x+g.width)%g.width,(at.y+side.y+g.height)%g.height};
                    const int d=story_air.distance(from);
                    if(d>=0&&baked_route::edge_allowed(story_flight,g,from,at)&&(distance<0||d+1<distance))distance=d+1;
                }
                result[i]=distance;
            }
            continue;
        }
        if(target.kind==TargetKind::Infer) {
            // The same flood can rank step-on event targets: the goal edge may
            // enter that event, but may not cross a different active trigger.
            auto movement=req;
            movement.goals=goals_for(*sm,at,TargetKind::Infer).cells;
            movement.allow_trap_goal=true;
            movement.terminal_goal=true; // only this selected native trigger may end the leg
            const auto ship_goal=ship_goal_at(*sm,at);
            if(!ship_goal||(snapshot.vehicle.valid&&(ship_goal->ids&baked_route::transportation_bit(snapshot.vehicle.id))))
                result[i]=baked_route::transition_distance(movement,reach,
                    ship_goal&&!ship_goal->transition?baked_route::GoalKind::Infer:baked_route::GoalKind::Transition);
            const auto* pad=vehicle_pad_at(*sm,at);
            if(pad) {
                // Pad activation belongs to a real mounted transport, never a
                // fictitious walking/landing goal on an impassable mountain.
                result[i]=snapshot.vehicle.valid&&req.vehicle_group>0&&baked::vehicle_pad_accepts(*pad,snapshot.vehicle.id)?reach.distance(at):-1;
                const auto* current_takeoff = ff5_sailing_takeoff(req);
                if (result[i]<0 && (current_takeoff || (capture.with_vehicles && req.vehicle_group==0))) {
                    if(!mounted_ready) {
                        mounted_ready=true;
                        if (current_takeoff) {
                            const auto flight = ff5_takeoff_request(req, *current_takeoff);
                            mounted.push_back({current_takeoff->id, 0, baked_route::flood(flight)});
                        }
                        for(const auto& vehicle:snapshot.vehicles) {
                            if (req.vehicle_group > 0) break;
                            if(cancelled&&cancelled())return result;
                            const auto* row=baked::transport(vehicle.transportation_id);
                            if(!row||row->type==1||row->type==kTransportContent)continue;
                            const Cell parked_at=cell_of(*sm,vehicle.pos,snapshot.layer);
                            int approach=-1;
                            static constexpr int sides[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
                            for(const auto& side:sides) {
                                Cell beside{parked_at.layer,(parked_at.x+side[0]+g.width)%g.width,(parked_at.y+side[1]+g.height)%g.height};
                                if(!baked_route::open(foot,g,beside))continue;
                                if (ff5_sailing_airship_flight(row->id) && game::is(game::Id::FF5) &&
                                    !boarding_approach::allowed(foot,*row,beside,parked_at)) continue;
                                if((row->type==kTransportShip||row->type==kTransportSubmarine)&&!baked_route::direction_allowed(foot,beside,parked_at))continue;
                                const int distance=reach.distance(beside);
                                if(distance>=0&&(approach<0||distance<approach))approach=distance;
                            }
                            if(approach<0)continue;
                            auto ride=req;ride.start=parked_at;ride.goals.clear();ride.goals_open=false;
                            ride.vehicle_group=row->group;ride.vehicle_type=row->type;ride.landing_group=row->landing_group;
                            ride.transportation_id=row->id;
                            if (const auto* aircraft = ff5_sailing_takeoff(ride)) {
                                const auto flight = ff5_takeoff_request(ride, *aircraft);
                                mounted.push_back({aircraft->id, approach+1, baked_route::flood(flight)});
                            }
                            mounted.push_back({row->id,approach+1,baked_route::flood(ride)});
                        }
                    }
                    for(const auto& candidate:mounted)if(baked::vehicle_pad_accepts(*pad,candidate.id)) {
                        const int distance=candidate.reach.distance(at);
                        if(distance>=0&&(result[i]<0||distance+candidate.approach<result[i]))result[i]=distance+candidate.approach;
                    }
                }
                continue;
            }
            // Ordinary events can also require reaching another land area by
            // vehicle, just like map exits. Share each prepared landing flood.
            if(result[i]<0&&sm->world&&req.vehicle_group>0) {
                auto transfer=foot;transfer.goals=movement.goals;
                result[i]=baked_route::transition_distance(transfer,landed);
            }
            if(result[i]<0&&sm->world&&capture.with_vehicles&&(req.vehicle_group==0||game::is(game::Id::FF3))) {
                prepare_parked();auto transfer=foot;transfer.goals=movement.goals;
                result[i]=baked_route::transition_distance(transfer,parked);
            }
            if(result[i]<0&&sm->world&&capture.with_vehicles&&req.vehicle_group==0) {
                if(ship_goal)result[i]=ship_distance(at,*ship_goal,TargetKind::Infer);
            }
            if(result[i]<0&&capture.with_vehicles&&!ship_goal)result[i]=hovercraft_distance(at,baked_route::GoalKind::Infer);
            continue;
        }
        const auto ship_goal=ship_goal_at(*sm,at);
        if (target.destination == ff5_merged_world::phantom_village && observed_village_exit(*sm,at)) {
            auto ground = foot;
            ground.transportation_id = 0;
            ground.goals = goals_for(*sm,at,TargetKind::Transition).cells;
            ground.allow_trap_goal = true;
            result[i] = baked_route::transition_distance(ground,req.vehicle_group > 0 ? landed : reach);
            if (result[i] < 0 && req.vehicle_group == 0 && capture.with_vehicles) {
                prepare_parked();
                result[i] = baked_route::transition_distance(ground,parked);
            }
            continue;
        }
        for (const auto& object : g.objects) {
            if ((object.type != baked::ObjType::GotoMap&&!baked::world_exit(object)) || object.a != target.destination || !object.contains(at.x,at.y)) continue;
            if (!snapshot.state.active(*sm,object)) continue;
            // The displayed point, eligibility distance and explicit route must
            // use the same tile, including within a multi-cell trigger footprint.
            auto movement = req;movement.allow_trap_goal=true;
            movement.goals = baked_route::goals_for(movement,at,baked_route::GoalKind::Transition).cells;
            int distance = !ship_goal||(snapshot.vehicle.valid&&(ship_goal->ids&baked_route::transportation_bit(snapshot.vehicle.id)))?
                baked_route::transition_distance(movement,reach):-1;
            if (sm->world && req.vehicle_group > 0) {
                foot.goals = baked_route::goals_for(foot,at,baked_route::GoalKind::Transition).cells;
                const int land = baked_route::transition_distance(foot,landed);
                if (land >= 0 && (distance < 0 || land < distance)) distance = land;
            }
            if (distance < 0 && sm->world && capture.with_vehicles && (req.vehicle_group == 0||game::is(game::Id::FF3)) && !movement.goals.empty()) {
                prepare_parked();
                auto transfer=foot;transfer.goals=movement.goals;
                distance=baked_route::transition_distance(transfer,parked);
            }
            if (distance<0 && capture.with_vehicles && !ship_goal) distance=hovercraft_distance(at,baked_route::GoalKind::Transition);
            if (distance >= 0 && (result[i]<0 || distance<result[i])) result[i] = distance;
        }
        if(result[i]<0&&sm->world&&capture.with_vehicles&&req.vehicle_group==0&&ship_goal)
            result[i]=ship_distance(at,*ship_goal,TargetKind::Transition);
    }
    const auto submarine=game::is(game::Id::FF5)?ff5_submarine_pair(snapshot.map_id):SubmersibleMaps{};
    if(submarine.surface&&capture.with_vehicles&&snapshot.vehicle.valid&&
       (snapshot.vehicle.id==submarine.sailing||snapshot.vehicle.id==submarine.submerged)) {
        for(size_t i=0;i<targets.size()&&!planning_cancelled();++i) {
            if(result[i]>=0||targets[i].kind!=TargetKind::Transition)continue;
            const int map=targets[i].map_id>0?targets[i].map_id:snapshot.map_id;
            if(map!=submarine.surface&&map!=submarine.seabed)continue;
            MapGoal goal;goal.map_id=map;
            goal.cell=map==snapshot.map_id?cell_of(*sm,targets[i].position,snapshot.layer):targets[i].cell;
            const auto journey=ff5_submersible_world_journey(goal,submarine);
            if(journey.found)result[i]=journey.total;
        }
    }
    if(game::is(game::Id::FF3)&&capture.with_vehicles&&sm->world&&
       (snapshot.map_id==3||snapshot.map_id==4)&&!planning_cancelled()) {
        for(size_t i=0;i<targets.size();++i) {
            if(planning_cancelled())return result;
            if(result[i]>=0||targets[i].kind!=TargetKind::Transition||
               (targets[i].map_id>0&&targets[i].map_id!=snapshot.map_id))continue;
            const auto at=cell_of(*sm,targets[i].position,snapshot.layer);
            // The sole surface tunnel basin is the already qualified Village
            // entrance. Underwater has only four actual script entrances;
            // each may require surfacing/flying/diving from another basin.
            if(snapshot.map_id==4&&!(at==nautilus_surface::village_cell))continue;
            MapGoal goal;goal.map_id=snapshot.map_id;goal.cell=at;
            const auto journey=nautilus_world_journey(goal);
            if(journey.found)result[i]=journey.total;
        }
    }
    if(sm->world&&!planning_cancelled()) {
        std::vector<const baked::Object*> doors;std::vector<size_t> indices;
        for(size_t i=0;i<targets.size();++i)if(result[i]<0&&targets[i].kind==TargetKind::Transition&&
            (targets[i].map_id<=0||targets[i].map_id==snapshot.map_id)) {
            const auto at=cell_of(*sm,targets[i].position,snapshot.layer);
            for(const auto& object:g.objects)if(object.type==baked::ObjType::GotoMap&&object.a==targets[i].destination&&object.contains(at.x,at.y)) {
                doors.push_back(&object);indices.push_back(i);break;
            }
        }
        if(!doors.empty()) {
            MapGoal goal;goal.map_id=snapshot.map_id;std::vector<int> distances;
            find_across(nullptr,nullptr,goal,true,true,true,true,&doors,&distances);
            if(!planning_cancelled())for(size_t i=0;i<distances.size();++i)if(distances[i]>=0)result[indices[i]]=distances[i];
        }
    }
    return result;
}
void request_reachability(bool with_vehicles, std::function<void()> ready) {
    if (!ffpr::system::is_field_navigation_ready()) return;
    ensure_quick(quick_movement(field::player_position(), field::map_handle(), field::player(), with_vehicles),
        [with_vehicles, ready = std::move(ready)]() mutable {
            auto now = quick_movement(field::player_position(), field::map_handle(), field::player(), with_vehicles);
            if (now.submap && (!g_quick_grid || !same_movement(now, g_quick_grid->movement)))
                request_reachability(with_vehicles, std::move(ready));
            else ready();
        });
}
static void request_route_impl(MapGoal goal, TargetKind kind, std::wstring name,
                   std::function<void(PathInfo)> publish, bool keep_destination, std::vector<GuideTarget> candidates,
                   std::shared_ptr<const map_state::Flags> anticipated_release = {}, std::optional<DefenseContext> defense = {}) {
    const double requested_at = frame::now();
    cancel_route_work();
    const uint64_t serial = g_request_serial;
    if (!ffpr::system::is_field_navigation_ready()) return;
    void* map = field::map_handle(); void* pl = field::player();
    const auto* submap = current_submap(map);
    if (!submap || !pl || !unity::transform(pl)) {
        PathInfo missing;
        missing.reason = missing.error = T(L"Navigation map data unavailable");
        publish(std::move(missing)); return;
    }
    auto snapshot = std::make_shared<RouteSnapshot>(anticipated_release ?
        map_state::Resolver(*anticipated_release,data::game_json("mapstate")) : map_state::Resolver());
    snapshot->anticipated_release=std::move(anticipated_release);
    snapshot->auto_readout = goal.spoken_leg_limit >= 0 && ui::prefs::auto_route_readout();
    snapshot->vehicle_shortcuts=goal.storyline || capture_vehicle_shortcuts_policy();
    snapshot->requested_at = requested_at;
    snapshot->map_id = field::current_map_id(); snapshot->submap = submap;
    snapshot->position = unity::local_position(unity::transform(pl));
    snapshot->layer = submap->world ? 1 : player_layer(pl,*submap);
    record_map_arrival(snapshot->map_id,cell_of(*submap,snapshot->position,snapshot->layer));
    snapshot->vehicle = field::current_vehicle();
    snapshot->locale = modtext::lang();
    snapshot->epoch = g_route_owner.epoch(); snapshot->generation = snapshot->epoch->load();
    snapshot->goal = std::move(goal); snapshot->kind = kind; snapshot->name = std::move(name);
    snapshot->candidates = std::move(candidates);
    snapshot->defense=std::move(defense);
    snapshot->keep_destination = keep_destination;
    snapshot->previous_active = g_published_route;
    const auto* pending = keep_destination ? g_pending : g_preview_pending;
    if (pending) snapshot->pending = *pending;
    // Native pointers stay in this owner-thread capture closure, never in Snapshot/Work.
    auto entities = std::make_shared<EntityCursor>();
    entities->cache_frame_roots=game::is(game::Id::FF3)&&snapshot->map_id==1;
    g_request_pending = true;
    snapshot->native_ms = (frame::now() - requested_at) * 1000;
    auto capture = [snapshot, entities, serial, publish = std::move(publish)]() mutable {
        const double started = frame::now();
        if (serial != g_request_serial) return false;
        if (!ffpr::system::is_field_navigation_ready() || field::current_map_id() != snapshot->map_id) {
            cancel_route_work(); return false;
        }
        bool more = true;
        CaptureBudget budget;
        for (; budget.available();) {
            void* fe = nullptr;
            if (!(more = entities->next(fe))) break;
            if(capture_fixed_border(fe,*snapshot))continue;
            if (!live_entity(fe) || !entity_is_present(fe) || !unity::transform(fe)) continue;
            snapshot->obstacles.push_back(capture_obstacle(fe, *snapshot));
        }
        ++snapshot->capture_slices;
        if (more) { snapshot->native_ms += (frame::now() - started) * 1000; return true; }
        capture_vehicle_names(*snapshot);
        refresh_capture_origin(*snapshot);
        snapshot->captured_at = frame::now();
        snapshot->native_ms += (snapshot->captured_at - started) * 1000;
        worker_job::start(g_route_owner, std::move(*snapshot), &plan_snapshot,
            [serial, publish = std::move(publish)](Planned result) mutable {
                if (serial != g_request_serial) return;
                if (!still_current(result)) {
                    if (const auto at=moving_flight_cell(result)) {
                        if(result.flight_to_landing) {
                            const auto epoch=g_route_owner.epoch();const auto generation=epoch->load();
                            worker_job::start(g_route_owner,std::move(result),
                                [at=*at,epoch,generation](Planned& plan) {
                                    rebase_flight(plan,at,[epoch,generation]{return epoch->load()!=generation;});
                                    return std::move(plan);
                                },[serial,publish=std::move(publish)](Planned plan) mutable {
                                    if(serial!=g_request_serial)return;
                                    g_request_pending=false;
                                    const auto now=moving_flight_cell(plan);
                                    if(!now)return;
                                    if(*now==plan.start) {
                                        commit_plan(plan);publish(std::move(plan.path));
                                    } else publish(flight_bearing(plan,*now));
                                },background::Lane::Navigation);
                        } else {
                            g_request_pending=false;
                            publish(flight_bearing(result,*at));
                        }
                        return;
                    }
                    g_request_pending = false;
                    if (result.map_id > 0 && result.map_id == field::current_map_id() && ffpr::system::is_field_navigation_ready())
                        request_route_impl(std::move(result.goal), result.kind, std::move(result.name), std::move(publish), result.keep_destination, std::move(result.candidates),std::move(result.anticipated_release),std::move(result.defense));
                    else if (result.map_id == 0) {
                        PathInfo failure; failure.reason = failure.error = T(L"Navigation planner unavailable");
                        publish(std::move(failure));
                    }
                    return;
                }
                // The route and phases already exist. Resolve the exit wording
                // on this ready owner callback without another worker/frame hop.
                const double publish_started = frame::now();
                if (result.path.next_map_id > 0)
                    resolve_plan_name(result, resolve_map_name_by_id(result.path.next_map_id));
                else apply_storyline_spoiler(result.path.reason, result.path.storyline_spoiler_key);
                result.native_ms += (frame::now()-publish_started)*1000;
                commit_plan(result);
                publish(std::move(result.path));
            }, background::Lane::Navigation);
        return false;
    };
    // Take the first bounded slice on this input. Small/warm captures need no
    // unconditional extra game frame before their owned worker job can start.
    if (capture()) frame::every_frame(std::move(capture), "BakedNav.Capture", INT_MAX);
}
void request_route(MapGoal goal, TargetKind kind, std::wstring name,
                   std::function<void(PathInfo)> publish, bool keep_destination) {
    request_route_impl(std::move(goal),kind,std::move(name),std::move(publish),keep_destination,{});
}
static void request_guidance_impl(std::vector<GuideTarget> candidates,std::function<void(PathInfo)> publish,
                                  const map_state::Flags* anticipated_release,const DefenseContext* defense,bool keep_destination) {
    if(candidates.empty()||candidates.size()>32) {
        PathInfo failure;failure.reason=T(L"No path to the next step");publish(std::move(failure));return;
    }
    const auto first=candidates.front();
    request_route_impl(first.goal,first.kind,L"",std::move(publish),keep_destination,std::move(candidates),
        anticipated_release?std::make_shared<const map_state::Flags>(*anticipated_release):nullptr,
        defense?std::optional<DefenseContext>(*defense):std::nullopt);
}
void request_guidance(std::vector<GuideTarget> candidates, std::function<void(PathInfo)> publish,
                      const map_state::Flags* anticipated_release, const DefenseContext* defense) {
    request_guidance_impl(std::move(candidates), std::move(publish), anticipated_release, defense, false);
}
void request_storyline_guidance(std::vector<GuideTarget> candidates, std::function<void(PathInfo)> publish,
                                bool keep_destination) {
    request_guidance_impl(std::move(candidates), std::move(publish), nullptr, nullptr, keep_destination);
}

} // namespace field::baked_nav
