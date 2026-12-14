// check-sources: field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp json.cpp text.cpp
// Separate static tile witnesses from routes that use native progression and
// arrival receipts. A geometric route alone cannot establish an active actor.
#include "field/map_state.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {
namespace bake = field::baked;
namespace route = field::baked_route;
namespace state = field::map_state;
using Type = bake::ObjType;
using route::Cell;
using route::GoalKind;

std::optional<GoalKind> goal_kind(const bake::Object& object)
{
    switch (object.type) {
    case Type::GotoMap:
        if (object.a > 0) return GoalKind::Transition;
        break;
    case Type::Warp:
        return (object.d & 255) == 1 ? GoalKind::Transition : GoalKind::Interact;
    case Type::NPC: case Type::ShopNPC: case Type::Entity: case Type::AnimEntity:
        if (object.d & (4 | 8)) return GoalKind::Interact;
        break;
    case Type::TreasureBox:
        return bake::pickup_treasure(object) ? GoalKind::Infer : GoalKind::Interact;
    case Type::SavePoint:
        return GoalKind::Spot;
    case Type::Event: case Type::RandomEvent: case Type::SwitchEvent: case Type::TransportationEventAction:
        if (object.a || object.b) return GoalKind::Infer;
        break;
    default:
        break;
    }
    return {};
}

struct Counts { int targets = 0, routed = 0, no_entry = 0, no_approach = 0; };

struct Arrival {
    const bake::Submap* floor;
    state::Flags flags;
    Cell start;
    int vehicle;
};

bool read_arrivals(const char* path, std::vector<Arrival>& arrivals)
{
    std::ifstream file(path, std::ios::binary);
    std::set<std::string> seen;
    constexpr std::string_view prefix = "nav-state ";
    for (std::string line; std::getline(file,line); ) {
        if (!line.starts_with(prefix) || !seen.insert(line).second) continue;
        json::Value record;
        if (!json::parse(std::string_view(line).substr(prefix.size()),record)) return false;
        const auto* map = record.get(L"map");
        const auto* area = record.get(L"area_id");
        const auto* vehicle = record.get(L"vehicle");
        const auto* start = record.get(L"start");
        if (!map || !area || !vehicle || !start || start->arr.size() != 3) return false;
        const auto* floor = bake::submap_by_map_id(int(map->n));
        if (!floor) return false;
        Arrival arrival{floor,{}, {int(start->arr[0].n),int(start->arr[1].n),int(start->arr[2].n)}, int(vehicle->n)};
        arrival.flags.current_map_id = int(map->n);
        arrival.flags.current_area_id = int(area->n);
        const auto read_bank = [&](const wchar_t* key, auto& values) {
            const auto* bank = record.get(key);
            if (!bank || bank->arr.size() != values.size()) return false;
            for (size_t i = 0; i < values.size(); ++i) {
                if (bank->arr[i].type == json::Value::Type::Number) values[i] = int(bank->arr[i].n);
                else if (bank->arr[i].type != json::Value::Type::Null) return false;
            }
            return true;
        };
        std::array<std::optional<int>,4> party{};
        if (!read_bank(L"scenario",arrival.flags.scenario) || !read_bank(L"global",arrival.flags.global) ||
            !read_bank(L"treasure",arrival.flags.treasure) || !read_bank(L"area",arrival.flags.area) || !read_bank(L"local",arrival.flags.local) ||
            !read_bank(L"party",party)) return false;
        arrival.flags.party_gau = party[0];
        arrival.flags.party_terra = party[1];
        arrival.flags.party_relm = party[2];
        arrival.flags.active_party_members = party[3];
        arrivals.push_back(std::move(arrival));
    }
    return !arrivals.empty();
}

struct StateEvidence {
    int map = 0;
    bool active = false;
    bool approached = false;
    bool routed = false;
};

void audit_arrival(const Arrival& arrival, const json::Value& mapstate,
                   std::map<const bake::Object*,StateEvidence>& results)
{
    const auto& floor = *arrival.floor;
    const auto& grid = bake::grids(floor);
    state::Resolver resolver(arrival.flags,mapstate);
    route::Request base;
    base.start = arrival.start;
    base.submap = &floor;
    base.passages = true;
    base.transportation_id = arrival.vehicle;
    if (const auto* vehicle = bake::transport(arrival.vehicle); floor.world && vehicle && vehicle->type != 1) {
        base.vehicle_group = vehicle->group;
        base.vehicle_type = vehicle->type;
        base.landing_group = vehicle->landing_group;
    }
    state::add_obstacles(resolver,floor,base);
    const auto reach = route::flood(base);
    for (const auto& original : grid.objects) {
        auto kind = goal_kind(original);
        if (!kind) continue;
        auto& evidence = results[&original];
        if (evidence.routed) continue;
        evidence.map = floor.first_map_id;
        if (!resolver.active(floor,original) || resolver.consumed(floor,original)) continue;
        const int vehicle_id = route::transportation_at(base,grid,base.start);
        if (!(resolver.transportation_mask(floor,original) & route::transportation_bit(vehicle_id))) continue;
        evidence.active = true;
        const auto target = resolver.effective(floor,original);
        const Cell at{floor.world ? 1 : target.layer,target.tx,target.ty};
        if (!bake::in_bounds(grid,at.x,at.y)) continue;
        auto request = base;
        const auto identity = bake::object_identifier(original);
        const auto* exit = bake::world_exit_at(grid,original.entity_id(),identity,original.tx,original.ty);
        if (exit && resolver.active(floor,*exit) && *kind != GoalKind::Interact) kind = GoalKind::Transition;
        const auto goals = route::goals_for(request,at,*kind,*kind == GoalKind::Interact ? &target : nullptr);
        if (goals.cells.empty()) continue;
        request.goals = goals.cells;
        const bool contact = *kind == GoalKind::Transition || route::step_event(target) ||
            target.type == Type::TransportationEventAction;
        request.allow_trap_goal = contact;
        // Flood excludes terminal and event tiles. Check their legal final
        // edge with the same goal-aware policy used by an actual route.
        const bool approachable = contact ? route::transition_distance(request,reach) >= 0 :
            std::any_of(goals.cells.begin(),goals.cells.end(),[&](const auto& cell){return reach.distance(cell) >= 0;});
        if (!approachable) continue;
        evidence.approached = true;
        const auto path = route::find(request);
        if (!path.found || path.cells.empty() || path.cells.front() != base.start ||
            std::find(goals.cells.begin(),goals.cells.end(),path.cells.back()) == goals.cells.end() ||
            (goals.face && route::facing_direction(path.cells.back(),goals) < 0) ||
            std::adjacent_find(path.cells.begin(), path.cells.end(), [&](Cell from, Cell to) {
                return !route::edge_allowed(request,grid,from,to);
            }) != path.cells.end()) continue;
        evidence.routed = true;
        std::printf("state-route,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
            evidence.map,int(original.type),original.entity_id(),
            floor.world ? 1 : original.layer,original.tx,original.ty,arrival.start.x,arrival.start.y,vehicle_id,path.steps());
    }
}

constexpr size_t kObjectTypes = static_cast<size_t>(Type::Warp) + 1;

int audit_floor(const bake::Submap& floor, std::array<Counts, kObjectTypes>& counts, bool record_routes)
{
    const auto& grid = bake::grids(floor);
    route::Request request;
    request.submap = &floor;
    request.passages = true;
    request.ignore_hazards = true;
    std::vector<Cell> entries;
    for (const auto& object : grid.objects) {
        if (object.type != Type::PointIn) continue;
        const Cell at{floor.world ? 1 : object.layer, object.tx, object.ty};
        if (std::find(entries.begin(), entries.end(), at) == entries.end()) entries.push_back(at);
    }
    std::vector<route::Reach> reaches;
    reaches.reserve(entries.size());
    for (const auto& entry : entries) {
        request.start = entry;
        reaches.push_back(route::flood(request));
    }

    int invalid = 0;
    for (const auto& object : grid.objects) {
        const auto kind = goal_kind(object);
        if (!kind) continue;
        const Cell target{floor.world ? 1 : object.layer, object.tx, object.ty};
        const auto raw = bake::object_identifier(object);
        if (bake::transition_helper_at(grid, object.entity_id(), raw, target.x, target.y)) continue;
        const bool departure = bake::world_exit_at(grid, object.entity_id(), raw, target.x, target.y) ||
            bake::branching_world_exit_at(grid, object.entity_id(), raw, target.x, target.y);
        auto actual_kind = departure ? GoalKind::Transition : *kind;
        if (departure && *kind == GoalKind::Interact) actual_kind = GoalKind::Interact;
        auto& count = counts[static_cast<size_t>(object.type)];
        ++count.targets;
        const auto goals = route::goals_for(request, target, actual_kind,
            actual_kind == GoalKind::Interact ? &object : nullptr);
        request.goals = goals.cells;
        request.allow_trap_goal = actual_kind == GoalKind::Transition;
        int best = -1;
        size_t best_entry = 0;
        for (size_t i = 0; i < entries.size(); ++i) {
            int distance = -1;
            if (actual_kind == GoalKind::Transition) distance = route::transition_distance(request, reaches[i]);
            else for (const auto& end : goals.cells) {
                const int found = reaches[i].distance(end);
                if (found >= 0 && (distance < 0 || found < distance)) distance = found;
            }
            if (distance >= 0 && (best < 0 || distance < best)) {
                best = distance;
                best_entry = i;
            }
        }
        if (best < 0) {
            if (entries.empty()) ++count.no_entry;
            else ++count.no_approach;
            std::printf("gap,%d,%d,%d,%d,%d,%d,%zu,%d,%d\n", floor.first_map_id,
                int(object.type), object.entity_id(), target.layer, target.x, target.y, entries.size(), object.a, object.b);
            continue;
        }
        request.start = entries[best_entry];
        const auto path = route::find(request);
        const bool valid = path.found && !path.cells.empty() && path.cells.front() == request.start &&
            std::find(goals.cells.begin(), goals.cells.end(), path.cells.back()) != goals.cells.end() &&
            (!goals.face || route::facing_direction(path.cells.back(), goals) >= 0) &&
            std::adjacent_find(path.cells.begin(),path.cells.end(),[&](const auto& from,const auto& to){
                return !route::edge_allowed(request,grid,from,to);
            }) == path.cells.end();
        if (!valid) {
            ++invalid;
            std::printf("mismatch,%d,%d,%d,%d,%d,%d,%d,%d,%d\n", floor.first_map_id,
                int(object.type), object.entity_id(), target.layer, target.x, target.y,
                request.start.layer, request.start.x, request.start.y);
        } else {
            ++count.routed;
            if (record_routes) {
                const auto& end = path.cells.back();
                std::printf("routed,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",floor.first_map_id,
                    int(object.type),object.entity_id(),target.layer,target.x,target.y,request.start.layer,
                    request.start.x,request.start.y,end.layer,end.x,end.y,path.steps());
            }
        }
    }
    return invalid;
}
}

int main(int argc, char** argv)
{
    const bool record_routes = argc == 2 && std::string_view(argv[1]) == "--record-routes";
    const bool record_states = argc == 3 && std::string_view(argv[1]) == "--states";
    if (argc != 1 && !record_routes && !record_states) return 2;
    std::ifstream file("data/ff6/maps.bin", std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(file)), {});
    if (!bake::load(bytes.data(), bytes.size()) || bake::game_number() != 6) return 2;
    if (record_states) {
        std::vector<Arrival> arrivals;
        if (!read_arrivals(argv[2],arrivals)) return 2;
        std::ifstream mapstate_file("data/ff6/mapstate.json",std::ios::binary);
        const std::string mapstate_bytes((std::istreambuf_iterator<char>(mapstate_file)),{});
        json::Value mapstate;
        if (!json::parse(mapstate_bytes,mapstate)) return 2;
        std::map<const bake::Object*,StateEvidence> outcomes;
        for (const auto& arrival : arrivals) audit_arrival(arrival,mapstate,outcomes);
        int routed = 0, blocked = 0, inactive = 0, mismatched = 0;
        for (const auto& [object,evidence] : outcomes) {
            if (evidence.routed) { ++routed; continue; }
            if (evidence.approached) ++mismatched;
            else if (evidence.active) ++blocked;
            else ++inactive;
            std::printf("state-%s,%d,%d,%d,%d,%d,%d\n",
                evidence.approached ? "mismatch" : evidence.active ? "blocked" : "inactive",
                evidence.map,int(object->type),object->entity_id(),
                bake::submap_by_map_id(evidence.map)->world ? 1 : object->layer,object->tx,object->ty);
        }
        std::printf("FFVI receipts: %zu states, %d routes, %d active without approach, %d inactive in sampled state, %d approach mismatches\n",
                    arrivals.size(),routed,blocked,inactive,mismatched);
        return mismatched ? 1 : 0;
    }
    std::array<Counts, kObjectTypes> counts{};
    int floors = 0, worlds = 0, invalid = 0;
    for (int index = 0; index < bake::submap_count(); ++index) {
        const auto* floor = bake::submap_at(index);
        if (floor->first_map_id <= 0) continue;
        floor->world ? ++worlds : ++floors;
        invalid += audit_floor(*floor, counts, record_routes);
    }
    for (size_t type = 0; type < counts.size(); ++type) {
        const auto& c = counts[type];
        if (c.targets)
            std::printf("type %zu: %d destinations, %d routed, %d no entry, %d no approach\n",
                type, c.targets, c.routed, c.no_entry, c.no_approach);
    }
    std::printf("FFVI geometry: %d floors, %d worlds, %d route mismatches\n", floors, worlds, invalid);
    return invalid ? 1 : 0;
}
