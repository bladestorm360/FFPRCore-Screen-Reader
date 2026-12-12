#pragma once

#include "field/field_api.h"
#include "fieldnav/autowalk_route.h"

// Advance an ordinary tile leg from the observed cell using the production
// follower's input axes. The caller applies the native interaction or transfer
// receipt only after the follower reaches the planned boundary.
inline bool follow_guide_walk(const field::PathInfo& path, field::baked_route::Cell& at, int& moved)
{
    namespace walk = ffpr::fieldnav::autowalk;
    if (!path.success || path.walk_phases.empty() || path.walk_phases.back().cells.empty()) return false;
    walk::Route follower;
    follower.set(path.walk_phases, path.map_width, path.map_height, path.wraps, path.loop_axes);
    const auto& final = path.walk_phases.back();
    const auto wrap = [](int position, int size, bool loops) {
        return loops && size > 0 ? (position + size) % size : position;
    };
    for (int edge = 0; edge <= path.step_count; ++edge) {
        const auto next = follower.next(at);
        if (next.result == walk::Result::Move) {
            const field::baked_route::Cell moved_cell{
                next.next.layer,
                wrap(at.x + next.x, path.map_width, path.wraps || (path.loop_axes & 1)),
                wrap(at.y - next.y, path.map_height, path.wraps || (path.loop_axes & 2))
            };
            if (moved_cell != next.next) return false;
            at = moved_cell;
            ++moved;
            continue;
        }
        if (at != final.cells.back()) return false;
        if (final.wait_for_npc) return next.result == walk::Result::Wait;
        const auto expected = final.manual_after ? walk::Result::Action : walk::Result::Arrived;
        if (next.result != expected || next.face_direction != final.arrival_direction ||
            next.interaction.has_value() != final.arrival_interaction.has_value()) return false;
        return !next.interaction || (next.interaction->entity_id == final.arrival_interaction->entity_id &&
            next.interaction->cell == final.arrival_interaction->cell);
    }
    return false;
}
