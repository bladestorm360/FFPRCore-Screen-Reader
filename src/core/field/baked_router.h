#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <optional>
#include "baked_map.h"

// The baked-map router: A* over one sub-map's baked grids, the mod-side replacement for the
// game's MapRouteSearcher (a 64x64 window, about 31 tiles; user decision, 2026-10-10). Pure
// data: no game pointers, so tools/route_check.cpp runs it offline against data/ffN/maps.bin.
//
// Movement model (what the game does, confirmed in the FF2 decompile of 2026-10-10):
//  * cardinal steps plus only the native parser's diagonal stair connections; a
//    cell's physical direction mask controls its edges; hidden-passage IDs
//    animate tile covers and do not grant movement through walls;
//  * layer changes happen by stepping on a ToLayer cell (the object's own layer -> its target
//    layer); the reverse direction has its own native trigger. The step is taken
//    when the cell is open on either layer;
//  * world maps have no collision grid: on foot the player moves where transportation group 1
//    is open; a vehicle moves where its group's layer is open; the auto-ridden vehicles
//    (FF1-FF3 canoe, FF2 snowcraft: type 5 "Content") extend walking with their groups once
//    the player owns them;
//  * live blockers (NPCs, closed objects) are passed in by the caller.
namespace field::baked_route {
#ifdef FFPR_OFFLINE_CHECK
// Per-worker test diagnostics; no counters, timers or API in the shipped DLL.
struct SearchProfile {int x=0,y=0,gx=0,gy=0,vehicle=0,expansions=0;bool found=false;double ms=0;};
struct WorkProfile {int find_calls=0,flood_calls=0;double find_ms=0,flood_ms=0;std::vector<SearchProfile> searches;};
void reset_work_profile();
WorkProfile work_profile();
void adaptive_world_potential(bool enabled);
#endif

struct Cell {
    int layer = 1, x = 0, y = 0;
    bool operator==(const Cell& o) const { return layer == o.layer && x == o.x && y == o.y; }
};

// Owned selectors for native actors that change presence with transportation.
// Sparse allocation: a plane exists only when this floor has that rule kind.
// Rules are shared by copied requests; each leg evaluates its own actual mode.
struct TransportRules {
    const baked::Submap* submap=nullptr; // immutable bake, process lifetime
    enum Kind { Gate, Hazard, Trap, Terminal, Solid, GroundTerminal, Count };
    using Plane=std::array<std::vector<uint64_t>,3>;
    std::array<Plane,Count> cells;
    struct Directional { Cell cell;int axis=0,mask=15;uint64_t ids=0; };
    std::vector<Directional> directional;
};

// Ordinary exits, vehicle pads and layer switches are never story-event hazards.
inline bool step_event(const baked::Object& object) {
    // FFVI pressure switches inherit EventTriggerEntity. Their press/release
    // scripts are physical step events too, not ordinary passable scenery.
    return ((object.type == baked::ObjType::Event || object.type == baked::ObjType::RandomEvent || object.type == baked::ObjType::SwitchEvent) && (object.a != 0 || object.b != 0)) ||
           (object.type == baked::ObjType::Warp && (object.d&255) == 1 && !baked::world_exit(object));
}
inline bool crosses_event(const std::vector<Cell>& path, const std::vector<Cell>& events) {
    // The initial cell is already occupied; only subsequent displacement can trigger one.
    for (size_t i = 1; i < path.size(); ++i) for (const Cell& event : events)
        if (path[i].x == event.x && path[i].y == event.y &&
            (event.layer < 0 || path[i].layer == event.layer)) return true;
    return false;
}

struct Request {
    std::function<bool()> cancelled; // owned context only; never reads native state
    const baked::Submap* submap = nullptr;
    Cell start;
    std::vector<Cell> goals;          // reaching any one ends the search
    bool passages = false;            // hidden passages open
    int vehicle_group = 0;            // riding: that group's world layer; 0 = on foot
    int vehicle_type = 0, landing_group = 0; // owned riding/landing rules for filter handoff
    int transportation_id = 0;         // observed identity, never an inferred unlock
    // Resolved native foot IDs for story-dependent raw IDs 33 through 64.
    // Zero preserves the raw ID, so unknown or unreviewed terrain stays closed.
    std::array<uint8_t, 32> world_terrain{};
    std::shared_ptr<const TransportRules> transport_rules;
    bool transport_gates = true;       // gates-free explanation proof only
    std::vector<int> auto_groups;     // on foot: groups ridden automatically when owned
    std::vector<Cell> blocked;        // live blockers; layer -1 = every layer
    struct WalkOpenDoor { Cell cell; Cell contact; };
    // Each conditional cell can be entered only after a matching contact is
    // reached. Kept in gate-free proofs and never applied as a native write.
    std::vector<WalkOpenDoor> walk_open_doors;
    bool live_relays = false;        // active projected counter tiles, when state is known
    std::vector<baked::Object> relays; // owned geometry only; no native references
    struct Directional { Cell cell; int axis; int mask=15; }; // legacy axis1/2; axis0 uses native cardinal mask
    std::vector<Directional> directional;
    // State-projected immutable mask; null uses the prepared conservative bake.
    // Shared across all legs/floods of one owned snapshot, never native pointers.
    std::shared_ptr<const baked::TransitionGrid> transitions;
    bool ignore_hazards = false;     // filter reachability includes destinations behind events
    bool prefer_cardinal = false;   // keep a native diagonal only where needed
    // A guide may request only the first current entry. Ordinary routes keep
    // the complete native forced path;this boundary is never a physical wall.
    bool avoid_automatic = false;
    bool live_hazards = false;       // current map: replace baked variants with active triggers
    std::vector<Cell> hazards;
    bool live_traps = false;
    std::vector<Cell> traps;
    bool allow_trap_goal = false;     // only an explicitly selected trap or required transition leg
    // Reviewed airborne scene entries terminate the leg but keep the aircraft's
    // terrain rules. They must not inherit goals_open's ground-door override.
    bool terminal_goal = false;       // only the exact selected terminal cell
    // Reviewed direction-dispatched step events use native approach-side bits
    // N/E/S/W=1/2/4/8. Zero keeps ordinary movement. A final cardinal edge owns
    // that event's landing; an unrelated flood arrival cannot choose it.
    int goal_entry_mask = 0;
    bool goals_open = true;           // a closed transition goal may be entered, retaining
                                      // native terrain/transport and directional restrictions: the
                                      // game opens a GotoMap entity's cells for the route
                                      // (IMapAccessor.CombinedGotoMapEntityCurrentMappingData);
                                      // a world-map town tile is closed to walking otherwise
    int max_expansions = 0;           // 0 = whole map
};

inline int converted_terrain(const Request& request, int raw) {
    return raw >= 33 && raw <= 64 ? request.world_terrain[raw - 33] : 0;
}

inline int terrain_at(const Request& request, const baked::Grids& grid, int x, int y) {
    const int raw = baked::attribute(grid, x, y);
    const int converted = converted_terrain(request, raw);
    return converted ? converted : raw;
}

inline bool transport_layer_open(const Request& request, const baked::Grids& grid, int group, int x, int y) {
    const int converted = converted_terrain(request, baked::attribute(grid, x, y));
    // FFV's transportation asset loader rewrites the collision tile from the
    // group's permission for the converted foot ID before parsing the layer.
    return converted ? baked::group_crosses(group, converted) : baked::vehicle_open(grid, group, x, y);
}

// Preparation runs on owned workers, never inside a native capture hook.
uint64_t transportation_bit(int id);
int transportation_at(const Request&,const baked::Grids&,const Cell&);
void add_transport_cell(TransportRules&,TransportRules::Kind,const baked::Submap&,const Cell&,uint64_t ids);
void add_transport_collision(TransportRules&,const baked::Submap&,const Cell&,int collision,uint64_t ids);
void merge_transport_rules(TransportRules&,const TransportRules&);
bool transport_rule_at(const Request&,const baked::Grids&,const Cell&,TransportRules::Kind);

struct Route {
    bool found = false;
    std::vector<Cell> cells;          // start .. goal; native mountain actions skip closed cells
    int displacement_steps = -1;      // exact distance when native actions skip cells
    int mountain_actions = 0;         // preference metric, never spoken as distance
    int steps() const { return displacement_steps >= 0 ? displacement_steps : cells.empty() ? 0 : static_cast<int>(cells.size()) - 1; }
};

// Native FFIII Invincible action: one/two mountain cells then the first legal
// far side. Geometry only; shared neighbour policy still validates actors,
// partial collisions, events and terminal cells along the displacement.
struct MountainEdge { Cell to; int distance=0; int direction=-1; };
bool mountain_vehicle(const Request&);
std::optional<MountainEdge> mountain_edge(const Request&,const baked::Grids&,const Cell&,int direction);

/// A* for the shortest route with turns priced (BDFFHD's model; user decision 2026-10-11):
/// a change of direction costs 1.5 steps, so an open room is crossed in two long runs and not
/// in a staircase of single steps, and a turn is traded for at most one extra step. Empty
/// `goals` = not found.
Route find(const Request& r);

/// Find the first eligible reachable cell for an ordinary world vehicle.
/// Uses the live cardinal movement rules and stops at the nearest match.
std::optional<Cell> nearest_world_cell(const Request& r, const std::function<bool(const Cell&)>& eligible);

/// How a route may end at its target (user, 2026-10-11: "pinpoint", never "within 1 step").
///  Interact    an NPC, chest, switch: end on a neighbouring cell the target is used from (a
///              service NPC: a legal approach across its counter) and say which way to face;
///  Transition  an exit, a town tile, a warp pad: end ON it, on a cell the player can really
///              step onto, at the selected x/y (no sibling/footprint substitution). World
///              maps validate terrain against the current transport; decorative walls are excluded;
///  Spot        a waypoint, a vehicle, a save point: end on the cell itself;
///  Infer       by what is baked at the target cell (an exit or warp pad: Transition; a talk
///              object: Interact; else Spot).
enum class GoalKind { Infer, Interact, Transition, Spot };

struct Goals {
    std::vector<Cell> cells;      // where the route may end (empty = nothing to route to)
    bool face = false;            // an interaction: the facing is spoken at the end
    std::vector<Cell> faced;      // the target's own cells, which the final cell faces
    int arrival_facing = -1;     // an authored heading for a stand-on interaction
};

/// The goal cells for `target` under the request's movement rules (its submap, transport and
/// passages; `start` is not used). `accept_bits` are the NPC accept_action_direction bits in
/// direction order north, east, south, west (0 = ignore the mask).
// An owned live NPC footprint can replace its baked home/counter metadata.
// The override is read only for this call and never retained by the router.
Goals goals_for(const Request& movement, const Cell& target, GoalKind kind,
                const baked::Object* interaction = nullptr);

/// The direction index (0 north, 1 east, 2 south, 3 west) from `from` towards `to`, by the
/// larger axis delta (ties: the vertical). -1 when the cells coincide.
int direction_towards(const Cell& from, const Cell& to, int wrap_width = 0, int wrap_height = 0);
/// Use an authored heading when present, or face the nearest cell of the interaction footprint.
int facing_direction(const Cell& from, const Goals& goals);

/// Every cell reachable from `start` under the request's rules (goals ignored): one BFS, then
/// O(1) tests, for the pathfinding filter (one flood per scan instead of one search per entity).
struct Reach {
    const baked::Submap* submap = nullptr;
    int width = 0, height = 0;
    std::vector<uint16_t> dist[3];    // 0xFFFF = unreachable
    // Invincible only: minimize manual mountain actions before distance. Keep
    // physical distances separate so descriptions never speak an artificial cost.
    std::vector<uint16_t> mountain_actions;
    bool reachable(const Cell& c) const;
    int distance(const Cell& c) const;   // -1 when unreachable
    int crossings(const Cell& c) const;  // -1 unreachable; zero for other modes
};
Reach flood(const Request& r);
/// Multi-source reachability, used to include legal shores after an onboard ride.
/// Invalid seeds are ignored; every seed belongs to the request's movement mode.
Reach flood(const Request& r, const std::vector<Cell>& starts);
Reach flood(const Request& r, const std::vector<Cell>& starts, const std::vector<int>& costs);
// FFIII unlocked Enterprise: ordered owned-data modes, at most four states per cell.
// Result segments include both endpoints of each movement mode.
struct EnterpriseSegment { int mode; std::vector<Cell> cells; };
struct EnterpriseResult { Reach foot, air; std::vector<EnterpriseSegment> segments; int steps = -1; size_t expansions = 0, peak_queue = 0; };
bool enterprise_pair(int id);
EnterpriseResult enterprise_route(const Request& request, bool reconstruct, bool final_ship = false, bool final_air = false);
bool transition_enterable(const Request& r, const baked::Grids& g, int x, int y);
// Infer is used only for a proved native mounted step-on event. Ordinary map
// exits keep the default landing/entry policy and the same final-edge checks.
int transition_distance(const Request& request, const Reach& reach,GoalKind kind=GoalKind::Transition);

/// Cell tests shared with the callers: open for the request's movement rules.
bool open(const Request& r, const baked::Grids& g, const Cell& c);
bool trap_cell(const Request& r, const baked::Grids& g, const Cell& c);
bool direction_allowed(const Request& r, const Cell& from, const Cell& to);
/// Preserve native partial collision geometry; unknown/triangle IDs stay conservative.
void add_collision(std::vector<Cell>& blocked,std::vector<Request::Directional>& directional,const Cell& cell,int id);
/// Native trigger table enables ordinary map entry for these mounted types.
inline bool native_ground_entry(int type) {return type==5||type==11||type==12;}
bool boko_scripted_entry(const Request& request, const Cell& target);
// Native baked cardinal masks and the parser's explicit diagonal stair edges.
bool edge_allowed(const Request& r, const baked::Grids& g, const Cell& from, const Cell& to);
// Owned multi-world planning shares every ordinary neighbour guard. Fixed
// storage covers eight indoor directions or four world steps/four mountain actions.
size_t successors(const Request& r,const Cell& from,std::array<Cell,8>& cells);
// Incoming cardinal world edges, using the same forward edge/goal/hazard
// predicates. Room stairs and manual mountain jumps are outside this adapter;
// cardinal_only explicitly requests an Invincible's zero-action subgraph.
size_t world_predecessors(const Request& r,const Cell& to,std::array<Cell,8>& cells,bool cardinal_only=false);
/// Entering this cell changes maps; it cannot be an intermediate walking tile.
bool terminal_transition(const Request& r, const baked::Grids& g, const Cell& cell);
/// A teleport landing must be open, clear of blockers/traps/events and have a legal way out.
/// Uses the same owned movement snapshot as routing; no path search or native calls.
bool safe_landing(const Request& movement, const baked::Grids& grids, const Cell& landing);
int step_direction(const Cell& from, const Cell& to, int wrap_width = 0, int wrap_height = 0);
/// The layer the player is on after stepping on `c` (ToLayer objects), else c.layer.
int layer_after(const baked::Grids& g, int from_layer, int x, int y);
int layer_after_step(const baked::Submap& map, const baked::Grids& grid, const Cell& from, int x, int y);

/// "North 3, East 2": consecutive same-direction steps merged; count plus direction, no
/// "steps", no totals (user rule). The direction words are the caller's (mod text); this
/// returns direction indices: 0 north, 1 east, 2 south, 3 west, with counts.
struct Leg { int dir; int count; };
std::vector<Leg> legs(const std::vector<Cell>& cells, int wrap_width = 0, int wrap_height = 0,
                      const std::function<bool()>& cancelled = {});

} // namespace field::baked_route
