#pragma once
#include <source_location>
#include "../field/baked_nav.h"

namespace ffpr::fieldnav::autowalk {

// A scoped guide can follow the existing native target search for a moving contact.
using GuideContactPosition = bool (*)(void*, field::baked_route::Cell&);
bool set_guide_interaction_observer(void (*observer)(void*), int entity_id = -1,
                                   GuideContactPosition locate = nullptr);
bool start_moving_guide_leg(const field::PathInfo& path, const field::baked_nav::MapGoal& goal);
bool refresh_guide_contact();
bool active();
/// A published route is driving the current field leg.
bool travelling();
bool following_guide();
bool following_guide_contact(int map, int entity_id);
/// All input devices use this start/stop contract. A second request stops the walk.
bool stop_requested();
void request(field::baked_nav::MapGoal goal, field::TargetKind kind, std::wstring name,
             bool keep_destination = true, bool announce_start = true);
// An optional Storyline owner can take over at a verified field arrival
// before the walker requests another leg for the previous destination.
void request_storyline(std::vector<field::baked_nav::GuideTarget> candidates,
                       bool (*on_arrival)() = nullptr);
void start(const field::PathInfo& path, const field::baked_nav::MapGoal* goal = nullptr,
           field::TargetKind kind = field::TargetKind::Spot, const std::wstring& name = L"",
           bool keep_destination = true, bool announce_start = true);
/// Start a proven directional guide leg. A plain zero-step instruction stays
/// with its guide. The walker owns only the supplied field goal.
inline bool start_guide_leg(const field::PathInfo& path,
                            const field::baked_nav::MapGoal& goal, field::TargetKind kind,
                            bool announce_start = true)
{
    if (!path.success || path.walk_phases.empty()) return false;
    if (path.step_count <= 0 && !path.walk_phases.back().arrival_interaction &&
        path.walk_phases.front().vehicle_before == field::route_progress::VehicleAction::None)
        return false;
    start(path, &goal, kind, {}, false, announce_start);
    return following_guide();
}
/// Schedule one proven FFV edge. The native input owner passes the current
/// tile duration in seconds. An unknown window aborts without feeding input.
bool start_timed_step(const field::PathInfo& path, std::function<std::optional<bool>(double)> window,
                      std::function<void()> sent);
/// Commit exact same-floor cells only if native movement can fit the observed
/// opening. A timed hazard never falls back to unrestricted re-routing.
bool start_windowed_guide_leg(const field::PathInfo& path, double safe_until);
void cancel(bool announce = false,
            std::source_location source = std::source_location::current());
/// Called after keyboard/SDL polling, before dispatch, even with no keyboard key pressed.
void input_updated();
/// Native field-state boundaries for a walk-open door or confirmed prerequisite.
bool field_action_started(bool scripted);
void field_action_returned(int map_id);
/// Native input checks see a one-frame confirm/back press for a planned vehicle action.
bool virtual_key(int action, bool up = false);
bool virtual_input_active();
}
