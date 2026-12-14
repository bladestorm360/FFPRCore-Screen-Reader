// check-sources: field/baked_map.cpp field/baked_router.cpp
// Route the local geometry of every baked FFVI destination from native entry
// points. This first pass exposes coverage gaps for stateful route replays.
#include "field/baked_router.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {
namespace bake = field::baked;
namespace route = field::baked_route;
using Type = bake::ObjType;
using route::Cell;
using route::GoalKind;

std::optional<GoalKind> goal_kind(const bake::Object& object)
{
    switch (object.type) {
    case Type::GotoMap:
        if (object.a > 0) return GoalKind::Transition;
        break;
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

int audit_floor(const bake::Submap& floor, std::array<Counts, 32>& counts, bool record_routes)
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
    if (argc != 1 && !record_routes) return 2;
    std::ifstream file("data/ff6/maps.bin", std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(file)), {});
    if (!bake::load(bytes.data(), bytes.size()) || bake::game_number() != 6) return 2;
    std::array<Counts, 32> counts{};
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
