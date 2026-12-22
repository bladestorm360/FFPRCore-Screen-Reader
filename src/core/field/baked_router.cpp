// The baked-map router: see baked_router.h.
#include <algorithm>
#include <cstdlib>
#include <deque>
#include <queue>
#include <tuple>
#include <unordered_map>
#include <unordered_set>
#ifdef FFPR_OFFLINE_CHECK
#include <chrono>
#endif
#include "baked_router.h"

namespace field::baked_route {
#ifdef FFPR_OFFLINE_CHECK
namespace {
thread_local WorkProfile work_profile_;
thread_local bool adaptive_potential_=true;
struct ProfileCall {
    bool search;SearchProfile detail;std::chrono::steady_clock::time_point start=std::chrono::steady_clock::now();
    explicit ProfileCall(bool value):search(value){if(search)++work_profile_.find_calls;else ++work_profile_.flood_calls;}
    ~ProfileCall(){const auto ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
        if(search){work_profile_.find_ms+=ms;detail.ms=ms;if(work_profile_.searches.size()<32)work_profile_.searches.push_back(detail);}else work_profile_.flood_ms+=ms;}
};
}
void reset_work_profile(){work_profile_={};}
WorkProfile work_profile(){return work_profile_;}
void adaptive_world_potential(bool enabled){adaptive_potential_=enabled;}
#endif
namespace {

constexpr int kDirs[8][2] = {{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1}};
constexpr int kBits[8] = {1,4,8,2,32,128,64,16};
constexpr int kReverse[8] = {2,3,0,1,6,7,4,5};
bool world_enterable(const Request& r, const baked::Grids& g, int x, int y);

/// Dense node index: layer * w * h + y * w + x.
inline int node_of(const baked::Grids& g, const Cell& c) { return (c.layer * g.height + c.y) * g.width + c.x; }
inline Cell cell_of(const baked::Grids& g, int node)
{
    const int per_layer = g.width * g.height;
    Cell c;
    c.layer = node / per_layer;
    const int rem = node % per_layer;
    c.y = rem / g.width;
    c.x = rem % g.width;
    return c;
}

bool blocked_by_caller(const Request& r, const Cell& c)
{
    const bool world=r.submap&&r.submap->world;
    for (const Cell& b : r.blocked)
        if (b.x == c.x && b.y == c.y && (world || b.layer < 0 || b.layer == c.layer)) return true;
    if(!r.transport_rules||!r.submap)return false;
    const auto& grid=baked::grids(*r.submap);
    return transport_rule_at(r,grid,c,TransportRules::Gate)||transport_rule_at(r,grid,c,TransportRules::Solid);
}

/// A goal cell of the request (a world map has one layer: the layer is ignored there).
bool is_goal_cell(const Request& r, const Cell& c)
{
    const bool world = r.submap && r.submap->world;
    for (const Cell& goal : r.goals)
        if (goal.x == c.x && goal.y == c.y && (world || goal.layer == c.layer)) return true;
    return false;
}

/// Native SwitchLayerEventEntity.Init accepts every other logical layer:
/// ascending on enter, descending at exact-position stay. The editor's object
/// layer is not an incoming-layer condition. All-six native tails are pinned
/// by tools/layer_contract_check.py; current assets have no conflicting targets.
const baked::Object* to_layer_at(const baked::Grids& g, int x, int y)
{
    for (const baked::Object& o : g.objects) {
        if (o.type != baked::ObjType::ToLayer || !o.contains(x, y)) continue;
        if(o.a>=0&&o.a<=2)return &o;
    }
    return nullptr;
}

} // namespace

int layer_after(const baked::Grids& g, int from_layer, int x, int y)
{
    if (g.entity_index_prepared) {
        if (g.layer_switches.empty() || !baked::in_bounds(g,x,y)) return from_layer;
        const auto layer=g.layer_switches[static_cast<size_t>(y)*g.width+x];
        return layer ? layer-1 : from_layer;
    }
    const baked::Object* o = to_layer_at(g, x, y);
    if (!o) return from_layer;
    if (o->a >= 0 && o->a <= 2) return o->a;
    return from_layer;
}

int layer_after_step(const baked::Submap& map, const baked::Grids& grid,
                     const Cell& from, int x, int y)
{
    if (map.first_map_id == 397 && baked::game_number() == 6) {
        // Switch 94 belongs to the ground-to-catwalk stair. Its tile also
        // carries a lower duct. Walking through the duct cannot climb it.
        if (from.layer == 0 && x == 9 && y == 27) return 0;
        if (from.layer == 2) {
            // The lower switches overlap both the walkable upper stair and
            // its solid side tiles. Stay on Upper until the real foot switch.
            const bool over_duct = (y == 25 || y == 26) && x >= 6 && x <= 11;
            if (over_duct || (y == 27 && (x == 10 || x == 11))) return 2;
        }
    }
    return layer_after(grid, from.layer, x, y);
}

bool open(const Request& r, const baked::Grids& g, const Cell& c)
{
    if (!baked::in_bounds(g, c.x, c.y)) return false;
    if (r.submap && r.submap->world) {
        const int raw = baked::attribute(g,c.x,c.y);
        const int converted = converted_terrain(r,raw);
        auto allowed = [&](int group) {
            return converted ? baked::group_crosses(group,converted)
                             : baked::vehicle_open(g,group,c.x,c.y) && baked::group_crosses(group,raw);
        };
        if (r.vehicle_group > 0) return allowed(r.vehicle_group);
        if (allowed(1)) return true;
        for (int grp : r.auto_groups)
            if (allowed(grp)) return true;
        return false;
    }
    return baked::walkable(g, c.layer, c.x, c.y, r.passages);
}

static bool direction_allowed(const Request& r, const Cell& from, const Cell& to,
                              int direction, const baked::Grids* grid)
{
    const bool world=r.submap&&r.submap->world;
    // FFIV's Underworld and Moon have ground sub-collision overlays alongside
    // transportation grids. Apply wall faces in both directions on foot.
    if (world && r.vehicle_group <= 0 && direction >= 0 && direction < 4 && r.submap->collision_off[1]) {
        const auto& ground = grid ? *grid : baked::grids(*r.submap);
        const auto& faces = ground.collision[1];
        if (!faces.empty() && baked::in_bounds(ground, from.x, from.y) && baked::in_bounds(ground, to.x, to.y)) {
            const auto source = faces[static_cast<size_t>(from.y) * ground.width + from.x];
            const auto target = faces[static_cast<size_t>(to.y) * ground.width + to.x];
            if (!(source & kBits[direction]) || !(target & kBits[kReverse[direction]])) return false;
        }
    }
    const auto permits=[&](const auto& gate) {
        if (gate.cell.x == to.x && gate.cell.y == to.y &&
            (world || gate.cell.layer < 0 || gate.cell.layer == to.layer) &&
            ((gate.axis == 1 && from.y != to.y) || (gate.axis == 2 && from.x != to.x))) return false;
        if(gate.axis||direction<0)return true;
        const bool entered=gate.cell.x==to.x&&gate.cell.y==to.y&&(world||gate.cell.layer<0||gate.cell.layer==to.layer);
        const bool left=gate.cell.x==from.x&&gate.cell.y==from.y&&(world||gate.cell.layer<0||gate.cell.layer==from.layer);
        if((entered&&!(gate.mask&kBits[kReverse[direction]]))||(left&&!(gate.mask&kBits[direction])))return false;
        return true;
    };
    for(const auto& gate:r.directional)if(!permits(gate))return false;
    if(r.transport_rules&&r.transport_rules->submap==r.submap&&r.transport_gates&&r.submap&&
        !r.transport_rules->directional.empty()) {
        const auto ids=transportation_bit(transportation_at(r,baked::grids(*r.submap),to));
        for(const auto& gate:r.transport_rules->directional)
            if((gate.ids&ids)&&!permits(gate))return false;
    }
    return true;
}

bool direction_allowed(const Request& r, const Cell& from, const Cell& to)
{
    const int direction=step_direction(from,to,r.submap?baked::wrap_width(*r.submap):0,r.submap?baked::wrap_height(*r.submap):0);
    return direction_allowed(r, from, to, direction, nullptr);
}

void add_collision(std::vector<Cell>& blocked,std::vector<Request::Directional>& directional,const Cell& cell,int id)
{
    // Same MapConstants.CollisionFilter used by the native map parser. Partial
    // colliders constrain both entering and leaving their cell, rather than
    // turning the whole cell into a fictional story gate. Triangle connectors
    // require surrounding native geometry and retain the prior conservative wall.
    constexpr int masks[]={15,0,14,11,7,13,6,9};
    // These are instantiated FieldColliderEntity objects, not collision-grid
    // cells. Native GetCollisionRect(0) keeps the full unit rectangle and an
    // enabled CanEnter(0) rejects entry. None0 in a terrain grid is different.
    if(id>=2&&id<=7)directional.push_back({cell,0,masks[id]});
    else blocked.push_back(cell);
}

bool trap_cell(const Request& r, const baked::Grids& g, const Cell& c)
{
    const bool world=r.submap&&r.submap->world;
    if(transport_rule_at(r,g,c,TransportRules::Trap))return true;
    if (r.live_traps) {
        for (const auto& trap : r.traps)
            if (c.x == trap.x && c.y == trap.y && (world || trap.layer < 0 || c.layer == trap.layer)) return true;
        return false;
    }
    const int layer=world?0:c.layer;
    return layer >= 0 && layer < 3 && baked::in_bounds(g, c.x, c.y) &&
        !g.traps[layer].empty() && g.traps[layer][static_cast<size_t>(c.y) * g.width + c.x];
}

int step_direction(const Cell& from, const Cell& to, int w, int h) {
    int dx = to.x-from.x, dy = to.y-from.y;
    if (w > 0 && std::abs(dx) > w/2) dx += dx > 0 ? -w : w;
    if (h > 0 && std::abs(dy) > h/2) dy += dy > 0 ? -h : h;
    for (int dir=0; dir<8; ++dir) if (dx==kDirs[dir][0] && dy==kDirs[dir][1]) return dir;
    return -1;
}
bool terminal_transition(const Request& r,const baked::Grids& g,const Cell& cell) {
    if(!baked::in_bounds(g,cell.x,cell.y))return false;
    if(r.avoid_automatic&&baked::current_bits(g,cell.layer,cell.x,cell.y))return true;
    if(transport_rule_at(r,g,cell,TransportRules::Terminal))return true;
    const bool world=r.submap&&r.submap->world;
    if((!world||r.vehicle_group<=0||native_ground_entry(r.vehicle_type))&&
        transport_rule_at(r,g,cell,TransportRules::GroundTerminal))return true;
    const int layer=world?0:cell.layer;if(layer<0||layer>2)return false;
    const auto& mask=(r.transitions?*r.transitions:g.transitions)[layer];
    if(mask.empty())return false;
    const int bits=mask[static_cast<size_t>(cell.y)*g.width+cell.x];
    return (bits&2) || ((bits&1)&&(!world||r.vehicle_group<=0||native_ground_entry(r.vehicle_type)));
}
static bool edge_allowed_direction(const Request& r,const baked::Grids& g,const Cell& from,const Cell& to,int direction) {
    const bool world = r.submap && r.submap->world;
    // FFV Library B1's eastern layer switch changes layer on contact. Its
    // ground tile blocks the north face; the open upper tile cannot grant
    // entry from the north. The other approaches and descent are independent.
    if (r.submap && r.submap->first_map_id == 275 && from == Cell{1,18,8} &&
        to == Cell{2,18,9} && baked::game_number() == 5) return false;
    // The west face of Narshe's uphill switch is solid on the ground layer.
    // The upper tile's west face becomes available after the stair changes layers.
    if (r.submap && r.submap->first_map_id == 3 && from == Cell{1,47,26} &&
        to == Cell{2,48,26} && baked::game_number() == 6) return false;
    if (baked::current_pushback(g, to.layer, to.x, to.y)) {
        // A selected Jachol waterfall contact is a legal final step. The
        // native script carries the party away, so routes cannot cross it.
        if (!r.terminal_goal || !r.submap || r.submap->first_map_id != 112 ||
            baked::game_number() != 5 || !is_goal_cell(r, to)) return false;
    }
    // A door/warp terminates this map leg. It stays usable as the actual goal,
    // including a graph-selected exit; ignoring scene hazards cannot bypass it.
    if(terminal_transition(r,g,to)&&!((r.goals_open||r.terminal_goal)&&is_goal_cell(r,to)))return false;
    const int dir = direction >= 0 ? direction :
        step_direction(from,to,r.submap?baked::wrap_width(*r.submap):0,r.submap?baked::wrap_height(*r.submap):0);
    if (dir < 0 || (world && dir >= 4) || !direction_allowed(r,from,to,dir,&g)) return false;
    // Entering a current does not constrain the approach. Once inside,the
    // game's Gimmick state owns exactly this cardinal displacement;manual
    // turns and diagonals cannot substitute for the forced direction.
    const int forced=baked::current_bits(g,from.layer,from.x,from.y)&15;
    if(forced&&(dir>=4||forced!=(1<<dir)))return false;
    if(r.goal_entry_mask&&is_goal_cell(r,to)&&
        (dir>=4||!(r.goal_entry_mask&(1<<((dir+2)%4)))))return false;
    if (world) {
        if (!is_goal_cell(r,to) || !r.goals_open) return true;
        for (const auto& object : g.objects)
            if ((object.type==baked::ObjType::GotoMap || (object.type==baked::ObjType::Warp && (object.d&255)==1)) && object.contains(to.x,to.y))
                return transition_enterable(r,g,to.x,to.y);
        return world_enterable(r,g,to.x,to.y);
    }
    auto mask = [&](const Cell& cell) {
        if (!baked::in_bounds(g,cell.x,cell.y) || cell.layer<0 || cell.layer>2 || g.collision[cell.layer].empty()) return 0;
        return static_cast<int>(g.collision[cell.layer][static_cast<size_t>(cell.y)*g.width+cell.x]);
    };
    int source = mask(from);
    int target = mask(to);
    if (to.layer != from.layer) {
        // Zozo's half tiles close specific faces at the foot of a stair.
        // Enter on the current collision plane, then switch for the climb.
        // The Upper tile at the Relic Shop stair would otherwise allow its
        // blocked north approach and the native controller would stop there.
        const bool zozo_stair = r.submap && r.submap->first_map_id == 383 && baked::game_number() == 6;
        if (zozo_stair || !target) target = mask({from.layer,to.x,to.y});
        if (r.submap && r.submap->first_map_id == 397 && baked::game_number() == 6) {
            // The half tiles at the foot share the same upper-plane diagonal
            // in both directions. The switches change the player layer at
            // the ends, while collision along the stair belongs to Upper.
            constexpr Cell foot{1,10,28}, stair{2,9,27};
            if (from == foot && to == stair) source = mask({2,foot.x,foot.y});
            if (from == stair && to == foot) target = mask({2,foot.x,foot.y});
        }
    }
    // A native arrival may already occupy a closed exit tile. It can leave it,
    // but closed tiles never invent a diagonal connection.
    if (!(source & kBits[dir]) && (source || dir>=4)) return false;
    if (target & kBits[kReverse[dir]]) return true;
    return dir<4 && !target && r.goals_open && is_goal_cell(r,to)&&(!forced||terminal_transition(r,g,to));
}

bool edge_allowed(const Request& r,const baked::Grids& g,const Cell& from,const Cell& to) {
    return edge_allowed_direction(r,g,from,to,-1);
}

namespace {

bool hazardous(const Request& r,const baked::Grids& g,const Cell& cell,bool respect_ignore=true) {
    if(respect_ignore&&r.ignore_hazards)return false;
    if(transport_rule_at(r,g,cell,TransportRules::Hazard))return true;
    if(!r.live_hazards)return !g.hazard.empty()&&g.hazard[static_cast<size_t>(cell.y)*g.width+cell.x];
    for(const auto& hazard:r.hazards)
        if(hazard.x==cell.x&&hazard.y==cell.y&&((r.submap&&r.submap->world)||hazard.layer<0||hazard.layer==cell.layer))return true;
    return false;
}
int edge_distance(const Request& request,const baked::Grids& grid,const Cell& from,const Cell& to) {
    if(!request.submap||!request.submap->world)return 1;
    const int dx=std::abs(to.x-from.x),dy=std::abs(to.y-from.y);
    return std::min(dx,grid.width-dx)+std::min(dy,grid.height-dy);
}

/// Cardinal edges and native stair diagonals; `visit(next)` returns false to stop.
template <typename F>
void neighbours(const Request& r, const baked::Grids& g, const Cell& from, F&& visit, const Reach* visited = nullptr)
{
    const bool world = r.submap && r.submap->world;
    const int wrap_x = r.submap ? baked::wrap_width(*r.submap) : 0;
    const int wrap_y = r.submap ? baked::wrap_height(*r.submap) : 0;
    // Tiny wrapped axes can collapse diagonals or have ambiguous headings.
    // Keep their original direction rule.
    const bool known_direction = (!wrap_x||wrap_x>=3)&&(!wrap_y||wrap_y>=3);
    for (int dir=0; dir<(world ? 4 : 8); ++dir) {
        const auto& d = kDirs[dir];
        Cell n{from.layer, from.x + d[0], from.y + d[1]};
        if (r.submap) {
            if (wrap_x && (n.x<0||n.x>=g.width)) n.x = (n.x+g.width)%g.width;
            if (wrap_y && (n.y<0||n.y>=g.height)) n.y = (n.y+g.height)%g.height;
            if (n.x == from.x && n.y == from.y) continue;
        }
        if (!baked::in_bounds(g, n.x, n.y)) continue;
        // A ToLayer cell moves the player to its other layer; the step counts when the cell is
        // open on either layer (the collision grids of a stairway overlap at its ends).
        const int nl = !r.submap || world ? from.layer : layer_after_step(*r.submap, g, from, n.x, n.y);
        Cell moved{nl, n.x, n.y};
        // In a unit-cost flood every previously reached cell already has its
        // shortest distance. Avoid repeating its collision and selector tests.
        if (visited && visited->reachable(moved)) continue;
        if (!edge_allowed_direction(r,g,from,moved,known_direction ? dir : -1)) continue;
        bool ok = open(r, g, moved);
        if (!ok && nl != from.layer && open(r, g, n)) ok = true;
        if (!ok && r.goals_open && is_goal_cell(r, moved)) ok = true;   // a closed goal cell (town tile)
        if (!ok || blocked_by_caller(r, moved)) continue;
        if (trap_cell(r, g, moved) && !(r.allow_trap_goal && is_goal_cell(r, moved))) continue;
        // A step-on warp or trapdoor is crossed only as the goal itself.
        if (hazardous(r,g,moved) && !is_goal_cell(r, moved)) continue;
        if (!visit(moved)) return;
    }
    if(!mountain_vehicle(r))return;
    for(int direction=0;direction<4;++direction) {
        const auto jump=mountain_edge(r,g,from,direction);
        if(!jump)continue;
        bool clear=true;Cell previous=from;
        for(int distance=1;distance<=jump->distance;++distance) {
            const auto& delta=kDirs[direction];
            const Cell at{from.layer,(from.x+delta[0]*distance+g.width)%g.width,
                                     (from.y+delta[1]*distance+g.height)%g.height};
            // A native action is not permission to route through a captured
            // barrier, partial collider or unselected scripted transition.
            const bool intermediate=distance<jump->distance;
            if(!edge_allowed(r,g,previous,at)||blocked_by_caller(r,at)||
               (intermediate&&(terminal_transition(r,g,at)||trap_cell(r,g,at)||hazardous(r,g,at,false)))||
               (trap_cell(r,g,at)&&!(r.allow_trap_goal&&is_goal_cell(r,at)))||
               (hazardous(r,g,at)&&!is_goal_cell(r,at))) {clear=false;break;}
            previous=at;
        }
        if(clear&&open(r,g,jump->to)&&!visit(jump->to))return;
    }
}

} // namespace

bool enterprise_pair(int id) { return id==6 || id==13 || id==15 || id==16; }

size_t successors(const Request& request,const Cell& from,std::array<Cell,8>& cells) {
    size_t count=0;
    neighbours(request,baked::grids(*request.submap),from,[&](const Cell& at) {
        if(count<cells.size())cells[count++]=at;
        return count<cells.size();
    });
    return count;
}

namespace {
size_t world_predecessors_impl(const Request& r,const Cell& to,std::array<Cell,8>& cells,bool cardinal_only,
                               const std::vector<int32_t>* reached) {
    if(!r.submap||!r.submap->world||(mountain_vehicle(r)&&!cardinal_only))return 0;
    const auto& grid=baked::grids(*r.submap);
    if(!baked::in_bounds(grid,to.x,to.y))return 0;
    size_t count=0;
    bool admitted=false;
    for(int direction=0;direction<4;++direction) {
        const auto& delta=kDirs[direction];
        const Cell from{to.layer,(to.x+delta[0]+grid.width)%grid.width,
                                (to.y+delta[1]+grid.height)%grid.height};
        if(from==to||(reached&&(*reached)[static_cast<size_t>(from.y)*grid.width+from.x]>=0))continue;
        // Check the destination once, only if this tile can expand the
        // reverse frontier. Keep one-way faces in their forward direction.
        if (!admitted) {
            if((!open(r,grid,to)&&!(r.goals_open&&is_goal_cell(r,to)))||blocked_by_caller(r,to)||
               (trap_cell(r,grid,to)&&!(r.allow_trap_goal&&is_goal_cell(r,to)))||
               (hazardous(r,grid,to)&&!is_goal_cell(r,to)))return 0;
            admitted=true;
        }
        if(!edge_allowed(r,grid,from,to))continue;
        cells[count++]=from;
    }
    return count;
}
}

size_t world_predecessors(const Request& r,const Cell& to,std::array<Cell,8>& cells,bool cardinal_only) {
    return world_predecessors_impl(r,to,cells,cardinal_only,nullptr);
}

// Keep the state search beside the shared neighbour implementation so every
// mode retains its wrap, collision, hazard and transition semantics. Modes
// are ship before flight, air, ship after flight and foot. Native conversions
// change modes on the same cell; only the shore edge displaces the player.
EnterpriseResult enterprise_route(const Request& request, bool reconstruct, bool final_ship, bool final_air)
{
    EnterpriseResult result;
    if (!request.submap || !request.submap->world || !enterprise_pair(request.transportation_id)) return result;
    const auto& g=baked::grids(*request.submap);
    if (!baked::in_bounds(g,request.start.x,request.start.y)) return result;
    const int ship_id=(request.transportation_id==15||request.transportation_id==16)?16:13;
    const int air_id=ship_id==13?6:15;
    const auto* ship=baked::transport(ship_id); const auto* air=baked::transport(air_id);
    if(!ship||!air) return result;
    Request modes[4]={request,request,request,request};
    for(int m=0;m<4;++m) { modes[m].goals.clear(); modes[m].goals_open=false; }
    for(int m:{0,2}) { modes[m].vehicle_group=ship->group; modes[m].vehicle_type=ship->type; modes[m].landing_group=ship->landing_group; modes[m].transportation_id=ship_id; }
    modes[1].vehicle_group=air->group; modes[1].vehicle_type=air->type; modes[1].landing_group=air->landing_group;
    modes[1].transportation_id=air_id;
    modes[3].vehicle_group=0; modes[3].vehicle_type=modes[3].landing_group=0;
    modes[3].transportation_id=0;
    if(reconstruct) {
        auto& goal_mode=modes[final_air?1:final_ship?2:3]; goal_mode.goals=request.goals; goal_mode.goals_open=request.goals_open;
        if(final_ship && !final_air) { modes[0].goals=request.goals; modes[0].goals_open=request.goals_open; }
    }
    // Four owned states per world cell. No native objects enter this search,
    // and each iteration checks the snapshot's cancellation token.
    const int cells=g.width*g.height, count=4*cells;
    std::vector<int> dist(count,INT_MAX), prev(reconstruct?count:0,-1);
    std::vector<int> nonflight(reconstruct?count:0,INT_MAX);
    std::deque<int> queue;
    // Selected routes use a lexicographic A* frontier. The reachability flood
    // retains its existing cheap 0/1 deque and never allocates this state.
    using SelectedItem=std::tuple<int,int,int,int>; // estimated total, non-flight, total, node
    std::priority_queue<SelectedItem,std::vector<SelectedItem>,std::greater<SelectedItem>> selected;
    const int start_mode=(request.transportation_id==air_id)?1:0;
    const int start=start_mode*cells+request.start.y*g.width+request.start.x;
    auto cell=[&](int node) { const int n=node%cells; return Cell{request.start.layer,n%g.width,n/g.width}; };
    auto heuristic=[&](const Cell& c) {
        int best=0;
        if(!request.goals.empty()) {
            best=INT_MAX;
            for(const auto& goal:request.goals) {
                const int dx=std::abs(goal.x-c.x),dy=std::abs(goal.y-c.y);
                // Invalid goals cannot safely contribute a wrapped lower bound.
                if(dx>=g.width||dy>=g.height)return 0;
                best=std::min(best,std::min(dx,g.width-dx)+std::min(dy,g.height-dy));
            }
        }
        return best;
    };
    dist[start]=0; int reached=-1;
    if(reconstruct) { nonflight[start]=0; selected.emplace(heuristic(request.start),0,0,start); }
    else queue.push_back(start);
    auto clear=[&](const Request& r,const Cell& c) {
        if(!open(r,g,c)||blocked_by_caller(r,c)||trap_cell(r,g,c)||terminal_transition(r,g,c))return false;
        if(!r.ignore_hazards) {
            if(transport_rule_at(r,g,c,TransportRules::Hazard))return false;
            if(r.live_hazards) { for(const auto& h:r.hazards) if(h.x==c.x&&h.y==c.y&&(h.layer<0||h.layer==c.layer))return false; }
            else if(!g.hazard.empty()&&g.hazard[static_cast<size_t>(c.y)*g.width+c.x])return false;
        }
        return true;
    };
    auto add=[&](int from,int mode,const Cell& to,int cost) {
        const int node=mode*cells+to.y*g.width+to.x, candidate=dist[from]+cost;
        if(reconstruct) {
            const int secondary=nonflight[from]+(cost && mode!=1 ? 1 : 0);
            if(candidate>dist[node] || (candidate==dist[node] && secondary>=nonflight[node]))return;
            dist[node]=candidate;nonflight[node]=secondary;prev[node]=from;
            selected.emplace(candidate+heuristic(to),secondary,candidate,node);
        } else {
            if(candidate>=dist[node])return;
            dist[node]=candidate;
            if(cost)queue.push_back(node);else queue.push_front(node);
        }
    };
    while(reconstruct ? !selected.empty() : !queue.empty()) {
        if(request.cancelled&&request.cancelled())return {};
        result.peak_queue=std::max(result.peak_queue,reconstruct?selected.size():queue.size());
        int node;
        if(reconstruct) {
            const auto [estimate,secondary,total,n]=selected.top();selected.pop();
            if(total!=dist[n] || secondary!=nonflight[n])continue; // obsolete owned frontier entry
            node=n;
        } else { node=queue.front();queue.pop_front(); }
        ++result.expansions;
        const int mode=node/cells; const Cell here=cell(node);
        if(reconstruct && ((final_air&&mode==1)||(!final_air&&final_ship&&(mode==0||mode==2))||(!final_air&&!final_ship&&mode==3)) &&
           std::find(request.goals.begin(),request.goals.end(),here)!=request.goals.end()) { reached=node;break; }
        if(terminal_transition(modes[mode],g,here))continue;
        neighbours(modes[mode],g,here,[&](const Cell& next){add(node,mode,next,1);return true;});
        if(mode==0 && clear(modes[0],here) && clear(modes[1],here)) add(node,1,here,0);
        if(mode==1 && baked::group_lands(air->landing_group,baked::attribute(g,here.x,here.y)) && clear(modes[2],here)) add(node,2,here,0);
        if(mode==0||mode==2) neighbours(modes[3],g,here,[&](const Cell& next) {
            if(baked::group_lands(ship->landing_group,baked::attribute(g,next.x,next.y)))add(node,3,next,1);
            return true;
        });
    }
    result.foot.submap=request.submap;result.foot.width=g.width;result.foot.height=g.height;
    result.foot.dist[0].resize(cells,0xffff);
    for(int i=0;i<cells;++i)if(dist[3*cells+i]!=INT_MAX)result.foot.dist[0][i]=static_cast<uint16_t>(std::min(dist[3*cells+i],0xfffe));
    if(final_air) {
        result.air.submap=request.submap;result.air.width=g.width;result.air.height=g.height;
        result.air.dist[0].resize(cells,0xffff);
        for(int i=0;i<cells;++i)if(dist[cells+i]!=INT_MAX)result.air.dist[0][i]=static_cast<uint16_t>(std::min(dist[cells+i],0xfffe));
    }
    if(reached<0)return result;
    result.steps=dist[reached]; std::vector<int> path;
    for(int n=reached;n>=0;n=prev[n])path.push_back(n);
    std::reverse(path.begin(),path.end());
    for(int n:path) { const int mode=n/cells; if(result.segments.empty()||result.segments.back().mode!=mode)result.segments.push_back({mode,{}}); result.segments.back().cells.push_back(cell(n)); }
    return result;
}

bool safe_landing(const Request& movement, const baked::Grids& g, const Cell& landing)
{
    if (!movement.submap || landing.layer < 0 || landing.layer > 2) return false;
    Request r = movement;
    r.start = landing;
    r.goals.clear(); r.goals_open = false; r.allow_trap_goal = false; r.ignore_hazards = false;
    if (!open(r, g, landing) || blocked_by_caller(r, landing) || trap_cell(r, g, landing)) return false;
    if(terminal_transition(r,g,landing)||transport_rule_at(r,g,landing,TransportRules::Hazard))return false;
    if (r.live_hazards) {
        for (const auto& hazard : r.hazards)
            if (hazard.x == landing.x && hazard.y == landing.y && (hazard.layer < 0 || hazard.layer == landing.layer)) return false;
    } else if (!g.hazard.empty() && g.hazard[static_cast<size_t>(landing.y) * g.width + landing.x]) return false;
    bool escape = false;
    neighbours(r, g, landing, [&](const Cell&) { escape = true; return false; });
    return escape;
}

namespace {
Route find_plain(const Request& r)
{
#ifdef FFPR_OFFLINE_CHECK
    ProfileCall profile(true);
    profile.detail.x=r.start.x;profile.detail.y=r.start.y;profile.detail.vehicle=r.transportation_id;
    if(!r.goals.empty()){profile.detail.gx=r.goals.front().x;profile.detail.gy=r.goals.front().y;}
#endif
    Route out;
    if (!r.submap || r.goals.empty()) return out;
    // The entry heading of an already occupied scripted event is unknown.
    // Never select a native landing from a zero-movement arrival.
    if(r.goal_entry_mask&&is_goal_cell(r,r.start))return out;
    const baked::Grids& g = baked::grids(*r.submap);
    if (g.width <= 0 || g.height <= 0) return out;
    if (!baked::in_bounds(g, r.start.x, r.start.y)) return out;

    const bool mountain=mountain_vehicle(r);
    const int layers = r.submap->world ? 1 : 3;
    const int total = layers * g.width * g.height;
    Cell start = r.start;
    if (r.submap->world) start.layer = 0;
    std::vector<Cell> goals = r.goals;
    if (r.submap->world)
        for (Cell& c : goals) c.layer = 0;

    auto is_goal = [&](const Cell& c) {
        for (const Cell& goal : goals)
            if (goal == c) return true;
        return false;
    };
    auto heuristic = [&](const Cell& c) {
        int best = 1 << 30;
        for (const Cell& goal : goals) {
            int dx = std::abs(goal.x - c.x), dy = std::abs(goal.y - c.y);
            if(baked::wrap_width(*r.submap)>0)dx = std::min(dx,g.width-dx);
            if(baked::wrap_height(*r.submap)>0)dy = std::min(dy,g.height-dy);
            best = std::min(best,r.submap->world ? dx+dy : std::max(dx,dy));
        }
        return best;
    };

    if (is_goal(start)) {
        out.found = true;
        // World searches normalize their internal layer to zero. Published paths
        // still use the caller's layer, including adjacent zero-movement arrival.
        out.cells.push_back(r.start);
        return out;
    }

    // Turns are priced (BDFFHD navgrid.cpp, kTurnPenaltyWorld = 1.5 steps): the search state
    // is the cell plus the direction it was entered by, a step costs kStep and a change of
    // direction kTurn. Without this a 4-connected search has no reason to prefer two long runs
    // over a staircase of single steps across an open room, and spoke "West 1, South 1, West 1,
    // South 1 ..." (user, 2026-10-11). Ties break on the state index: the same route every time.
    constexpr int kStep = 10;
    constexpr int kTurn = 15;
    const int headings = r.submap->world ? 4 : 8;
    const bool prefer_cardinal = r.prefer_cardinal && !r.submap->world;
    const bool rank_special_edges = mountain || prefer_cardinal;
    const int states = total * headings;
    std::vector<int32_t> cost(static_cast<size_t>(states), -1);
    std::vector<uint16_t> crossings(rank_special_edges?static_cast<size_t>(states):0,0xFFFF);
    std::vector<int32_t> came(static_cast<size_t>(states), -1);   // -1 = reached from the start
    // Required manual actions outrank distance/turns. This is lexicographic,
    // not a guessed animation-time penalty: any legal zero-crossing route wins.
    using Item = std::tuple<int,int,int>; // crossings, f, state
    std::priority_queue<Item, std::vector<Item>, std::greater<Item>> frontier;
    std::vector<int32_t> world_remaining;
    const int wrap_x=baked::wrap_width(*r.submap),wrap_y=baked::wrap_height(*r.submap);
    std::vector<uint8_t> world_edges(r.submap->world&&!mountain&&g.width>2&&g.height>2 ? static_cast<size_t>(total) : 0);
    const auto expand = [&](const Cell& from, auto&& visit) {
        // World movement predicates depend on the tile edge, while the search
        // separately ranks up to four arrival headings at that same tile.
        // Reuse proven edges within this request, with their original order.
        if (!world_edges.empty()) {
            auto& mask=world_edges[static_cast<size_t>(from.y)*g.width+from.x];
            if (mask) {
                for (int direction=0;direction<4;++direction) if(mask&(1<<direction)) {
                    auto next=Cell{from.layer,from.x+kDirs[direction][0],from.y+kDirs[direction][1]};
                    if (wrap_x && (next.x<0||next.x>=g.width)) next.x=(next.x+g.width)%g.width;
                    if (wrap_y && (next.y<0||next.y>=g.height)) next.y=(next.y+g.height)%g.height;
                    visit(next,direction);
                }
                return;
            }
            mask=16;
            neighbours(r,g,from,[&](const Cell& next) {
                const int direction=step_direction(from,next,wrap_x,wrap_y);
                mask|=static_cast<uint8_t>(1<<direction);
                visit(next,direction);
                return true;
            });
            return;
        }
        neighbours(r,g,from,[&](const Cell& next) {
            visit(next,mountain?direction_towards(from,next,g.width,g.height):step_direction(from,next,wrap_x,wrap_y));
            return true;
        });
    };
    auto h = [&](const Cell& c) {
        return (world_remaining.empty()?heuristic(c):world_remaining[static_cast<size_t>(c.y)*g.width+c.x])*kStep;
    };
    auto relax = [&](const Cell& next, int dir, int ng, int nc, int from_state) {
        if(!world_remaining.empty()&&(nc>0||world_remaining[static_cast<size_t>(next.y)*g.width+next.x]<0))return;
        const int st = node_of(g, next) * headings + dir;
        const int old_crossings=rank_special_edges?crossings[st]:0;
        if (cost[st] < 0 || nc<old_crossings || (nc==old_crossings&&ng<cost[st])) {
            cost[static_cast<size_t>(st)] = ng;
            if(rank_special_edges)crossings[st]=static_cast<uint16_t>(nc);
            came[static_cast<size_t>(st)] = from_state;
            frontier.push({nc,ng + h(next),st});
        }
    };
    // The start has no direction: its exits cost a step each, never a turn.
    expand(start, [&](const Cell& next, int direction) {
        const int distance=mountain?edge_distance(r,g,start,next):1;
        relax(next,direction,kStep*distance,(distance>1||(prefer_cardinal&&direction>=4))?1:0,-1);
    });
    int expansions = 0;
    int goal_state = -1;

    while (!frontier.empty()) {
        if (r.cancelled && r.cancelled()) return out;
        // Long world detours made Manhattan A* revisit tens of thousands of
        // heading states (Doga/Nautilus and continent vehicle transfers). Keep
        // cheap local searches unchanged. Once real work crosses this bound,
        // transpose the exact same cardinal graph once for an admissible tile
        // potential. Heading/turn costs and all native gates still belong to
        // the original A*. For Invincible use this only after proving that an
        // all-cardinal route exists: zero mountain actions outrank every jump.
        // Otherwise retain the unchanged mountain graph and objective.
        if(r.submap->world&&world_remaining.empty()&&expansions==2048
#ifdef FFPR_OFFLINE_CHECK
           &&adaptive_potential_
#endif
        ) {
            world_remaining.assign(static_cast<size_t>(g.width)*g.height,-1);
            std::vector<Cell> pending;pending.reserve(world_remaining.size());
            for(auto goal:r.goals)if(baked::in_bounds(g,goal.x,goal.y)) {
                goal.layer=0;auto& value=world_remaining[static_cast<size_t>(goal.y)*g.width+goal.x];
                if(value<0){value=0;pending.push_back(goal);}
            }
            for(size_t index=0;index<pending.size();++index) {
                if(r.cancelled&&r.cancelled())return out;
                const auto to=pending[index];std::array<Cell,8> previous;
                const auto count=world_predecessors_impl(r,to,previous,true,&world_remaining);
                for(size_t i=0;i<count;++i) {
                    const auto from=previous[i];auto& value=world_remaining[static_cast<size_t>(from.y)*g.width+from.x];
                    if(value>=0)continue;
                    value=world_remaining[static_cast<size_t>(to.y)*g.width+to.x]+1;pending.push_back(from);
                }
            }
            if(world_remaining[static_cast<size_t>(start.y)*g.width+start.x]<0) {
                world_remaining.clear();
                if(!mountain)return out;
            } else {
            decltype(frontier) revised;std::vector<bool> queued(static_cast<size_t>(states));
            while(!frontier.empty()) {
                if(r.cancelled&&r.cancelled())return out;
                const int state=std::get<2>(frontier.top());frontier.pop();
                if(queued[state])continue;queued[state]=true;
                if(mountain&&crossings[state]>0)continue;
                const auto cell=cell_of(g,state/headings);
                if(world_remaining[static_cast<size_t>(cell.y)*g.width+cell.x]>=0)
                    revised.push({0,cost[state]+h(cell),state});
            }
            frontier=std::move(revised);
            if(frontier.empty())break;
            }
        }
        Item top = frontier.top();
        frontier.pop();
        const int st = std::get<2>(top);
        const int dir = st % headings;
        const Cell cur = cell_of(g, st / headings);
        const int gcost = cost[static_cast<size_t>(st)];
        const int count=rank_special_edges?crossings[st]:0;
        if(std::get<0>(top)!=count||std::get<1>(top)-h(cur)>gcost)continue;
        if (is_goal(cur)) {
            goal_state = st;
            break;
        }
        ++expansions;
#ifdef FFPR_OFFLINE_CHECK
        profile.detail.expansions=expansions;
#endif
        if (r.max_expansions > 0 && expansions > r.max_expansions) break;
        expand(cur, [&](const Cell& next, int nd) {
            const int distance=mountain?edge_distance(r,g,cur,next):1;
            relax(next,nd,gcost+kStep*distance+(nd!=dir?kTurn:0),count+((distance>1||(prefer_cardinal&&nd>=4))?1:0),st);
        });
    }
    if (goal_state < 0) return out;

    std::vector<Cell> path;
    for (int st = goal_state; st >= 0; st = came[static_cast<size_t>(st)]) path.push_back(cell_of(g, st / headings));
    path.push_back(start);
    std::reverse(path.begin(), path.end());
    if (r.submap->world)
        for (Cell& c : path) c.layer = r.start.layer;
    out.found = !path.empty() && path.front().x == start.x && path.front().y == start.y;
#ifdef FFPR_OFFLINE_CHECK
    profile.detail.found=out.found;
#endif
    if(mountain) {
        out.mountain_actions=crossings[goal_state];
        out.displacement_steps=0;
        for(size_t i=1;i<path.size();++i)out.displacement_steps+=edge_distance(r,g,path[i-1],path[i]);
    }
    out.cells = std::move(path);
    return out;
}
}

Route find(const Request& request)
{
    if (!request.submap || request.walk_open_doors.empty()) return find_plain(request);
    Request movement = request;
    auto closed = std::move(movement.walk_open_doors);
    Route result;
    for (;;) {
        Request leg = movement;
        for (const auto& door : closed) leg.blocked.push_back(door.cell);
        auto tail = find_plain(leg);
        if (tail.found) {
            if (result.cells.empty()) return tail;
            result.cells.insert(result.cells.end(), tail.cells.begin() + 1, tail.cells.end());
            result.found = true;
            return result;
        }
        if (closed.empty() || (leg.cancelled && leg.cancelled())) return {};
        leg.goals.clear();
        leg.goals_open = false;
        leg.allow_trap_goal = false;
        leg.goal_entry_mask = 0;
        leg.ignore_hazards = false;
        for (const auto& door : closed)
            if (door.contact != leg.start && !terminal_transition(leg, baked::grids(*leg.submap), door.contact))
                leg.goals.push_back(door.contact);
        auto approach = find_plain(leg);
        if (!approach.found) return {};
        const Cell reached = approach.cells.back();
        std::vector<Cell> opened;
        for (const auto& door : closed) if (door.contact == reached) opened.push_back(door.cell);
        std::erase_if(closed, [&](const auto& door) {
            return std::find(opened.begin(), opened.end(), door.cell) != opened.end();
        });
        const auto first = result.cells.empty() ? approach.cells.begin() : approach.cells.begin() + 1;
        result.cells.insert(result.cells.end(), first, approach.cells.end());
        movement.start = reached;
    }
}

bool Reach::reachable(const Cell& c) const { return distance(c) >= 0; }

std::optional<Cell> nearest_world_cell(const Request& request, const std::function<bool(const Cell&)>& eligible)
{
    if (!request.submap || !request.submap->world || mountain_vehicle(request) || !request.walk_open_doors.empty()) return {};
    const auto& grid = baked::grids(*request.submap);
    if (!baked::in_bounds(grid, request.start.x, request.start.y)) return {};
    std::vector<bool> visited(static_cast<size_t>(grid.width) * grid.height);
    std::queue<Cell> pending;
    const Cell start{0, request.start.x, request.start.y};
    pending.push(start);
    visited[node_of(grid, start)] = true;
    while (!pending.empty()) {
        if (request.cancelled && request.cancelled()) return {};
        const auto here = pending.front();
        pending.pop();
        const Cell reported{request.start.layer, here.x, here.y};
        if (eligible(reported)) return reported;
        neighbours(request, grid, here, [&](const Cell& next) {
            const auto index = node_of(grid, next);
            if (!visited[index]) {
                visited[index] = true;
                pending.push(next);
            }
            return true;
        });
    }
    return {};
}

int Reach::distance(const Cell& c) const
{
    const int layer = submap && submap->world ? 0 : c.layer;
    if (layer < 0 || layer > 2 || c.x < 0 || c.y < 0 || c.x >= width || c.y >= height) return -1;
    if (dist[layer].empty()) return -1;
    const uint16_t d = dist[layer][static_cast<size_t>(c.y) * width + c.x];
    return d == 0xFFFF ? -1 : d;
}
int Reach::crossings(const Cell& c) const {
    if(!reachable(c))return -1;
    return mountain_actions.empty()?0:mountain_actions[static_cast<size_t>(c.y)*width+c.x];
}

Reach flood(const Request& r)
{
    return flood(r, {r.start});
}
Reach flood(const Request& r, const std::vector<Cell>& starts)
{ return flood(r,starts,{}); }
namespace {
Reach flood_plain(const Request& r, const std::vector<Cell>& starts, const std::vector<int>& costs)
{
#ifdef FFPR_OFFLINE_CHECK
    ProfileCall profile(false);
#endif
    Reach out;
    out.submap = r.submap;
    if (!r.submap) return out;
    const baked::Grids& g = baked::grids(*r.submap);
    out.width = g.width;
    out.height = g.height;
    if (g.width <= 0 || g.height <= 0) return out;
    const int layers = r.submap->world ? 1 : 3;
    for (int l = 0; l < layers; ++l) out.dist[l].assign(static_cast<size_t>(g.width) * g.height, 0xFFFF);

    using Pending = std::tuple<int,int,int>; // crossings, physical distance, node
    std::priority_queue<Pending,std::vector<Pending>,std::greater<Pending>> q;
    std::queue<Cell> fifo;
    const bool mountain=mountain_vehicle(r);
    if(mountain)out.mountain_actions.assign(static_cast<size_t>(g.width)*g.height,0xFFFF);
    const bool weighted = !costs.empty()||mountain;
    for (size_t i=0; i<starts.size(); ++i) {
        Cell start = starts[i];
        if (r.cancelled && r.cancelled()) return Reach{};
        if (!baked::in_bounds(g, start.x, start.y)) continue;
        if (r.submap->world) start.layer = 0;
        if (start.layer < 0 || start.layer >= layers) continue;
        auto& d0 = out.dist[start.layer][static_cast<size_t>(start.y) * g.width + start.x];
        const int cost = costs.empty() ? 0 : (i<costs.size() ? costs[i] : 0);
        if (cost<0 || cost>=d0) continue;
        d0 = static_cast<uint16_t>(std::min(0xFFFE,cost));
        if(mountain)out.mountain_actions[static_cast<size_t>(start.y)*g.width+start.x]=0;
        if (weighted) q.push({0,d0,node_of(g,start)}); else fifo.push(start);
    }
    while (weighted ? !q.empty() : !fifo.empty()) {
        if (r.cancelled && r.cancelled()) return Reach{};
        Pending item{};
        Cell cur;
        if (weighted) { item=q.top(); cur=cell_of(g,std::get<2>(item)); q.pop(); }
        else { cur=fifo.front(); fifo.pop(); }
        const uint16_t dc = out.dist[cur.layer][static_cast<size_t>(cur.y) * g.width + cur.x];
        const int count=mountain?out.mountain_actions[static_cast<size_t>(cur.y)*g.width+cur.x]:0;
        if(weighted&&(dc!=std::get<1>(item)||count!=std::get<0>(item)))continue;
        // Flood goals may be entered to report reachability, but cannot open a
        // route on their far side. Explicit reverse-flood seeds may leave them.
        if(terminal_transition(r,g,cur)&&is_goal_cell(r,cur)&&
           std::find(starts.begin(),starts.end(),cur)==starts.end())continue;
        neighbours(r, g, cur, [&](const Cell& next) {
            uint16_t& dn = out.dist[next.layer][static_cast<size_t>(next.y) * g.width + next.x];
            const int distance=mountain?edge_distance(r,g,cur,next):1;
            const auto cost=static_cast<uint16_t>(std::min(0xFFFE,dc+distance));
            const int nc=count+(distance>1?1:0);
            const auto index=static_cast<size_t>(next.y)*g.width+next.x;
            const int old_count=mountain?out.mountain_actions[index]:0;
            if(nc<old_count||(nc==old_count&&cost<dn)) {
                dn = cost;
                if(mountain)out.mountain_actions[index]=static_cast<uint16_t>(nc);
                if (weighted) q.push({nc,dn,node_of(g,next)}); else fifo.push(next);
            }
            return true;
        }, weighted ? nullptr : &out);
    }
    return out;
}
}

Reach flood(const Request& request, const std::vector<Cell>& starts, const std::vector<int>& costs)
{
    if (!request.submap || request.walk_open_doors.empty()) return flood_plain(request, starts, costs);
    auto closed = request.walk_open_doors;
    Request initial = request;
    for (const auto& door : closed) initial.blocked.push_back(door.cell);
    auto reach = flood_plain(initial, starts, costs);
    const auto& grid = baked::grids(*request.submap);
    for (;;) {
        if (!reach.submap || closed.empty()) return reach;
        // Each new opening starts its own propagation at the contact with
        // the actual cost of reaching it. Never recalculate from the origin
        // with the newly opened door available as a fictitious shortcut.
        int nearest = INT_MAX;
        Cell contact;
        for (const auto& door : closed) {
            const int d = reach.distance(door.contact);
            if (d <= 0 || d >= nearest || terminal_transition(request, grid, door.contact)) continue;
            nearest = d;
            contact = door.contact;
        }
        if (nearest == INT_MAX) return reach;
        std::vector<Cell> opened;
        for (const auto& door : closed) if (door.contact == contact) opened.push_back(door.cell);
        std::erase_if(closed, [&](const auto& door) {
            return std::find(opened.begin(), opened.end(), door.cell) != opened.end();
        });
        // Preserve costs on the still-closed graph when expanding after the
        // native contact. Doors have monotone, local hiding effects only.
        Request after = request;
        for (const auto& door : closed) after.blocked.push_back(door.cell);
        auto expanded = flood_plain(after, {contact}, {nearest});
        if (!expanded.submap) return expanded;
        for (int layer = 0; layer < 3; ++layer)
            for (size_t i = 0; i < expanded.dist[layer].size(); ++i)
                reach.dist[layer][i] = std::min(reach.dist[layer][i], expanded.dist[layer][i]);
    }
}

int direction_towards(const Cell& from, const Cell& to, int wrap_width, int wrap_height)
{
    int dx = to.x - from.x;
    int dy = to.y - from.y;   // tile rows grow downward: dy < 0 is north
    if (wrap_width > 0 && std::abs(dx) > wrap_width/2) dx += dx > 0 ? -wrap_width : wrap_width;
    if (wrap_height > 0 && std::abs(dy) > wrap_height/2) dy += dy > 0 ? -wrap_height : wrap_height;
    if (dx == 0 && dy == 0) return -1;
    if (std::abs(dy) >= std::abs(dx)) return dy < 0 ? 0 : 2;
    return dx > 0 ? 1 : 3;
}

int facing_direction(const Cell& from, const Goals& goals)
{
    if (!goals.face) return -1;
    if (goals.arrival_facing >= 0) return goals.arrival_facing;
    if (goals.faced.empty()) return -1;
    const Cell* nearest = nullptr;
    int best = 1 << 30;
    for (const Cell& c : goals.faced) {
        const int distance = std::abs(c.x - from.x) + std::abs(c.y - from.y);
        if (distance < best) { best = distance; nearest = &c; }
    }
    return direction_towards(from, *nearest);
}

std::vector<Leg> legs(const std::vector<Cell>& cells, int wrap_width, int wrap_height,
                      const std::function<bool()>& cancelled)
{
    std::vector<Leg> out;
    for (size_t i = 1; i < cells.size(); ++i) {
        if (cancelled && cancelled()) return {};
        const int dir = step_direction(cells[i - 1], cells[i], wrap_width, wrap_height);
        if (dir < 0) continue;
        if (!out.empty() && out.back().dir == dir) ++out.back().count;
        else out.push_back(Leg{dir, 1});
    }
    return out;
}

// --- goals ------------------------------------------------------------------------------------
namespace {

bool is_talk(baked::ObjType t)
{
    switch (t) {
    case baked::ObjType::NPC:
    case baked::ObjType::ShopNPC:
    case baked::ObjType::Entity:
    case baked::ObjType::AnimEntity:
    case baked::ObjType::TreasureBox:
        return true;
    default:
        return false;
    }
}

const baked::Object* object_at(const baked::Grids& g, const Cell& c, bool (*pred)(const baked::Object&))
{
    for (const baked::Object& o : g.objects)
        if (pred(o) && o.contains(c.x, c.y)) return &o;
    return nullptr;
}

bool talk_pred(const baked::Object& o) { return is_talk(o.type); }
bool exit_pred(const baked::Object& o) { return o.type == baked::ObjType::GotoMap && o.a > 0; }
bool step_warp_pred(const baked::Object& o) { return o.type == baked::ObjType::Warp && (o.d&255) == 1; }
bool examine_warp_pred(const baked::Object& o) { return o.type == baked::ObjType::Warp && (o.d&255) != 1; }

void footprint_of(const baked::Object& o, std::vector<Cell>& out, int layer)
{
    for (int y = o.ty; y < o.ty + o.th; ++y)
        for (int x = o.tx; x < o.tx + o.tw; ++x) out.push_back(Cell{layer, x, y});
}

bool contains_cell(const std::vector<Cell>& cells, int x, int y)
{
    for (const Cell& c : cells)
        if (c.x == x && c.y == y) return true;
    return false;
}

void push_unique(std::vector<Cell>& cells, const Cell& c)
{
    for (const Cell& e : cells)
        if (e == c) return;
    cells.push_back(c);
}

/// The transport groups the player moves with on a world map: the vehicle ridden, else walking
/// (group 1) with the owned auto-vehicles.
std::vector<int> movement_groups(const Request& r)
{
    if (r.vehicle_group > 0) return {r.vehicle_group};
    std::vector<int> groups{1};
    groups.insert(groups.end(), r.auto_groups.begin(), r.auto_groups.end());
    return groups;
}

/// A world-map cell the player can really step onto: its terrain attribute is one the current
/// transport crosses (TransportationInfo.CheckOkList: okList[attribute - 1]). The route layer is
/// not this test: it closes every town tile so routes do not run through towns, and a town's
/// decorative side tiles (attribute 19) are closed in both.
bool world_enterable(const Request& r, const baked::Grids& g, int x, int y)
{
    if (!baked::in_bounds(g, x, y)) return false;
    const int attr = terrain_at(r, g, x, y);
    for (int grp : movement_groups(r))
        if (baked::group_crosses(grp, attr)) return true;
    return false;
}

/// The cell on every layer it is open on; `fallback_layer` when it is open on none (-1 = skip).
void add_open_layers(const Request& r, const baked::Grids& g, int x, int y, int fallback_layer, std::vector<Cell>& out)
{
    const bool world = r.submap && r.submap->world;
    if (!baked::in_bounds(g, x, y)) return;
    bool any = false;
    const int layers = world ? 1 : 3;
    for (int l = 0; l < layers; ++l) {
        Cell c{world ? 1 : l, x, y};
        if (!world && g.collision[l].empty()) continue;
        if (open(r, g, c)) {
            push_unique(out, c);
            any = true;
        }
    }
    if (!any && fallback_layer >= 0) push_unique(out, Cell{fallback_layer, x, y});
}

constexpr int kSide[4][2] = {{0, -1}, {1, 0}, {0, 1}, {-1, 0}};   // north, east, south, west

/// accept_action_direction: the sides an NPC is spoken to from, one bit per side; 15 = every
/// side (all but ~40 NPCs across the six games, 2026-10-11). FF2's
/// FieldMapObjectAnimDefault.IsAcceptActionDirection (0x180C4AC90, decompiled read-only
/// 2026-10-11) tests the action vector against Vector2.up -> bit 1, right -> bit 2, down ->
/// bit 4, left -> bit 8 (zero always passes), and the dumps place those NPCs with the excluded
/// side against a wall (Gestahl, mask 4, wall to the north: the player stands south), so the
/// bit is the side of the NPC the player stands on. A mask that leaves no open side is ignored
/// rather than making the NPC unreachable.
constexpr int kAcceptBitOfSide[4] = {1, 2, 4, 8};   // north, east, south, west

} // namespace

bool boko_scripted_entry(const Request& r, const Cell& target) {
    // The Death Valley and upper Istory Falls scripts accept Boko.
    // The native continuations own the arrival and dismount.
    return r.submap && r.submap->first_map_id == 19 && baked::game_number() == 5 && r.transportation_id == 9 &&
           ((target.x == 121 && target.y == 88) || (target.x == 54 && target.y == 42));
}

bool transition_enterable(const Request& r, const baked::Grids& g, int x, int y) {
    if(!(r.submap && r.submap->world))return true;
    if(r.vehicle_group<=0 || native_ground_entry(r.vehicle_type) || boko_scripted_entry(r, {1,x,y}))
        return world_enterable(r,g,x,y);
    if(r.vehicle_type==6&&open(r,g,{1,x,y}))
        for(const auto& object:g.objects)
            if(baked::submarine_entry(object)&&object.contains(x,y))return true;
    if(r.vehicle_type==2 && world_enterable(r,g,x,y)) {
        // Only an explicitly reviewed step-on script permits sailing into the
        // transition. Native GotoMap towns retain their dismount requirement.
        for(const auto& object:g.objects)
            if(baked::ship_entry(object)&&object.contains(x,y))return true;
    }
    return false;
}
int transition_distance(const Request& request, const Reach& reach,GoalKind kind) {
    if(request.goal_entry_mask&&is_goal_cell(request,request.start))return -1;
    if (!request.submap || !reach.submap) return -1;
    const auto& g = baked::grids(*request.submap);
    const bool world = request.submap->world;
    int best = -1;
    for (const Cell& goal : request.goals) {
        if (!baked::in_bounds(g,goal.x,goal.y) || blocked_by_caller(request,goal) ||
            !(kind==GoalKind::Infer?open(request,g,goal):transition_enterable(request,g,goal.x,goal.y))) continue;
        int distance = request.goal_entry_mask ? -1 : reach.distance(goal);
        for (int dir=0;dir<(world ? 4 : 8);++dir) {
            Cell source{goal.layer,goal.x-kDirs[dir][0],goal.y-kDirs[dir][1]};
            if (world) { source.x=(source.x+g.width)%g.width; source.y=(source.y+g.height)%g.height; }
            if (!world && layer_after_step(*request.submap,g,source,goal.x,goal.y) != goal.layer) continue;
            if (!edge_allowed(request,g,source,goal)) continue;
            const int from = reach.distance(source);
            if (from>=0 && (distance<0 || from+1<distance)) distance=from+1;
        }
        if (distance>=0 && (best<0 || distance<best)) best=distance;
    }
    return best;
}

Goals goals_for(const Request& r, const Cell& target, GoalKind kind, const baked::Object* interaction)
{
    Goals out;
    if (!r.submap) return out;
    const baked::Grids& g = baked::grids(*r.submap);
    if (!baked::in_bounds(g, target.x, target.y)) return out;
    const bool world = r.submap->world;

    baked::Object crossing{};
    const bool strict_crossing=interaction && interaction->type==baked::ObjType::Warp && ((interaction->d>>8)&15)!=0;
    if(interaction && interaction->type==baked::ObjType::Warp) {
        crossing=*interaction;crossing.a=0;crossing.b=15;
        for(const auto& original:g.objects) {
            if(!talk_pred(original)||original.entity_id()!=interaction->entity_id()||
               original.tx!=interaction->tx||original.ty!=interaction->ty||original.name!=interaction->name||
               original.group!=interaction->group)continue;
            crossing=original;break;
        }
        if(interaction->d&baked::kRecurringNpcSource) {
            // Only an explicitly reviewed recurring NPC crossing may use a
            // patrol pose rather than the scenery home. Retain its exact
            // native type, footprint, layer and counter rules; terrain stays
            // closed. Existing stationary/manual crossings keep their match.
            if((interaction->d&255)!=2)return out;
            const baked::Object* native=nullptr;
            for(const auto& original:g.objects) {
                if(original.type!=baked::ObjType::NPC||original.entity_id()!=interaction->entity_id()||
                   original.name!=interaction->name||original.group!=interaction->group)continue;
                if(native)return out;
                native=&original;
            }
            if(!native||native->layer!=interaction->layer||native->tw!=interaction->tw||native->th!=interaction->th)return out;
            crossing=*native;crossing.tx=interaction->tx;crossing.ty=interaction->ty;
        }
        const int mask=(interaction->d>>8)&15;
        if(mask)crossing.b=mask;
        interaction=&crossing;
    }
    const baked::Object* talk = interaction ? interaction : object_at(g, target, talk_pred);
    const baked::Object* exit = object_at(g, target, exit_pred);
    const baked::Object* pad = object_at(g, target, step_warp_pred);
    const baked::Object* warp = object_at(g, target, examine_warp_pred);
    // An examined entrance may overlap its native destination tile (Owen's
    // Toad hole). The object remains usable before its script condition passes;
    // walking onto its solid cell is never the interaction approach.
    if(exit)for(const auto& object:g.objects)
        if(object.type==baked::ObjType::Warp&&(object.d&255)!=1&&object.layer==exit->layer&&
           object.contains(target.x,target.y)&&object.a==exit->a&&object.b==exit->b) {
            warp=&object;
            if(kind==GoalKind::Infer||kind==GoalKind::Transition)kind=GoalKind::Interact;
            break;
        }
    if (kind == GoalKind::Infer) {
        if (exit || pad) kind = GoalKind::Transition;
        else if (talk || warp) kind = GoalKind::Interact;
        else kind = GoalKind::Spot;
    }

    if (kind == GoalKind::Transition) {
        // The selected tile is the destination. Sibling triggers and other tiles
        // in a multi-cell footprint must not silently replace the browsed point.
        const baked::Object* anchor = exit ? exit : pad;
        if (world && !anchor) return out; // only an actual transition trigger is an exit
        const int layer = anchor ? anchor->layer : target.layer;
        const Cell selected{world ? target.layer : layer,target.x,target.y};
        if (world) {
            if (transition_enterable(r,g,selected.x,selected.y)) out.cells.push_back(selected);
        } else {
            // Entered although closed (the game opens GotoMap cells for a route), on the exit's
            // layer and on any other layer the cell is open on.
            push_unique(out.cells,selected);
            add_open_layers(r,g,selected.x,selected.y,-1,out.cells);
        }
        return out;
    }

    if (kind == GoalKind::Interact) {
        out.face = true;
        const baked::Object* object = talk ? talk : warp;
        if (object && (baked::stand_on_contact(*object) || baked::stand_on_facing_north(*object))) {
            // Same-position Confirm owns the interaction on this tile.
            const Cell stand{object->layer, target.x, target.y};
            if (object->contains(stand.x, stand.y) && open(r, g, stand) && !terminal_transition(r, g, stand)) {
                out.cells.push_back(stand);
                if (baked::stand_on_facing_north(*object)) out.arrival_facing = 0;
                else out.face = false;
            }
            return out;
        }
        if (object) footprint_of(*object, out.faced, world ? target.layer : object->layer);
        else out.faced.push_back(target);
        // A counter relay extends the interaction ray when the tile immediately
        // in front of the player is that relay. It does not require matching IDs:
        // Ur's item clerk and counter both use zero. The player may stand beyond
        // a solid counter, rather than on its impassable tile.
        const bool npc = talk && (talk->type == baked::ObjType::NPC || talk->type == baked::ObjType::ShopNPC);
        // InteractiveTargetObserver separates native object layers. Ordinary
        // objects/chests return AllLayerTarget=false; NPCs opt in explicitly.
        // A bridge or river tile at the same X/Y on another layer is not an
        // interaction approach (Caanan's hidden treasure is Ground, not Bottom).
        const bool all_layers=!object || (npc && (talk->d&2));
        std::vector<const baked::Object*> relays;
        if (npc && !world) for (const auto& o : r.live_relays ? r.relays : g.objects) {
            if (o.type != baked::ObjType::RelayInteraction) continue;
            if (!r.live_relays) {
                const auto group = baked::str(o.group);
                if (!group.empty() && group != L"entity_default" && group != L"default" && o.group != talk->group) continue;
            }
            relays.push_back(&o);
        }
        // NPCs, chests and examinable objects all carry accept_action_direction (bake field b).
        // At the Imperial Camp, talking to Cyan from the east takes the
        // west-facing side scene in sc_e_0124. His other three sides dispatch
        // the next battle. Use the live actor footprint when available.
        const bool cyan_encounter = npc && r.submap->first_map_id == 350 && baked::game_number() == 6 &&
            (talk->entity_id() == 95 || talk->entity_id() == 302 || talk->entity_id() == 305) &&
            baked::str(talk->group) == L"ev_e_0120";
        const int native_mask = talk && talk->b > 0 ? talk->b : 15;
        const int mask = cyan_encounter ? native_mask & ~kAcceptBitOfSide[1] : native_mask;
        const bool strict_approach = strict_crossing || cyan_encounter;
        std::vector<Cell> allowed, any_side;
        for (const Cell& c : out.faced) {
            for (int d = 0; d < 4; ++d) {
                const int x = c.x + kSide[d][0], y = c.y + kSide[d][1];
                if (contains_cell(out.faced, x, y)) continue;
                std::vector<Cell> here;
                if(all_layers)add_open_layers(r,g,x,y,-1,here);
                else if(open(r,g,{c.layer,x,y}))here.push_back({c.layer,x,y});
                for (const Cell& h : here) {
                    if(terminal_transition(r,g,h))continue;
                    push_unique(any_side, h);
                    if (mask & kAcceptBitOfSide[d]) push_unique(allowed, h);
                }
            }
            if (npc && !world) for (int d = 0; d < 4; ++d) {
                if (!(mask & kAcceptBitOfSide[d])) continue;
                // Native ParseMapObjectGroupData centers the full rectangle;
                // SearchInteractiveArea probes one tile ahead and adds each
                // overlapping relay's size along the facing axis. IDs are not
                // involved. The sum bounds the ray even for overlapping desks.
                int limit=1;
                for(const auto* relay:relays)limit+=d==0||d==2?relay->th:relay->tw;
                limit=std::min(limit,std::max(g.width,g.height));
                for(int layer=0;layer<3;++layer) {
                 if(!all_layers&&layer!=c.layer)continue;
                 for (int distance = 2; distance <= limit; ++distance) {
                    const Cell stand{layer,c.x+kSide[d][0]*distance,c.y+kSide[d][1]*distance};
                    if (!baked::in_bounds(g,stand.x,stand.y)) break;
                    const int probe_x=stand.x-kSide[d][0], probe_y=stand.y-kSide[d][1];
                    int range=1;
                    for (const auto* relay : relays)
                        if (relay->layer==layer && relay->contains(probe_x,probe_y))range+=d==0||d==2?relay->th:relay->tw;
                    if (distance <= range && open(r,g,stand) && !terminal_transition(r,g,stand)) push_unique(allowed,stand);
                 }
                }
            }
        }
        out.cells = allowed.empty() && !strict_approach ? any_side : allowed;
        if (out.cells.empty() && !strict_approach) {
            // Boxed in on every side: the diagonals, then the target's own cells (entered as a goal).
            static const int kDiag[4][2] = {{1, -1}, {1, 1}, {-1, 1}, {-1, -1}};
            for (const Cell& c : out.faced)
                for (const auto& d : kDiag) {
                    if(all_layers)add_open_layers(r,g,c.x+d[0],c.y+d[1],-1,out.cells);
                    else {const Cell at{c.layer,c.x+d[0],c.y+d[1]};if(open(r,g,at))push_unique(out.cells,at);}
                }
            if (out.cells.empty()) out.cells = out.faced;
        }
        out.cells.erase(std::remove_if(out.cells.begin(),out.cells.end(),[&](const auto& cell){return terminal_transition(r,g,cell);}),out.cells.end());
        return out;
    }

    // Spot: the cell itself where it is open; a closed cell (a parked ship on water, a trigger
    // on a closed tile) is entered as the goal on the target's layer.
    add_open_layers(r, g, target.x, target.y, target.layer, out.cells);
    return out;
}

} // namespace field::baked_route
