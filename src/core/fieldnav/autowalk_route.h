#pragma once
#include "../field/route_progress.h"
#include <cmath>
#include <utility>

// Data-only follower. It advances only after a completed native tile move, never by time
// or interpolated transform position. The caller owns native movement and context checks.
namespace ffpr::fieldnav::autowalk {
using Cell = field::baked_route::Cell;
using Phase = field::route_progress::Phase;
using VehicleAction = field::route_progress::VehicleAction;
enum class Result { Move, Arrived, Action, Wait, OffRoute };
struct Step {
    Result result = Result::OffRoute;
    Cell next;
    int x = 0, y = 0; // native axis: positive y is north
    std::wstring instruction;
    bool goal_edge = false;
    int face_direction = -1;
    VehicleAction vehicle_action = VehicleAction::None;
    int transportation_id = 0;
    bool precision = false;
    float axis_x=0,axis_y=0;
    field::route_progress::PrecisionPoint precision_from,precision_to;
    std::optional<field::route_progress::InteractionTarget> interaction;
    bool manual_endpoint = false; // the walking edge does not start a map transition
    bool interaction_approach = false; // this edge reaches the named Confirm stance
    std::wstring_view field_action_script;
    bool random_transfer = false;
};
struct PrecisionPosition {double x2=0,y2=0;};
class Route {
    std::vector<Phase> phases_;
    size_t phase_ = 0, cell_ = 0;
    int width_ = 0, height_ = 0;
    bool cardinal_only_ = false;
    bool action_done_ = false;
    static int delta(int d, int size) {
        if (size > 0) {
            if (d > size / 2) d -= size;
            if (d < -size / 2) d += size;
        }
        return d;
    }
public:
    void set(std::vector<Phase> phases, int width, int height, bool world,
             int loop_axes = -1, bool stop_at_final_landing = false) {
        if (stop_at_final_landing && !phases.empty()) {
            auto& final = phases.back();
            // A local world exit immediately after a landing is the player's
            // next action. Keep the already planned landing cell as the stop.
            const auto action = final.vehicle_before;
            if (final.action_cell && !final.action_before.empty() &&
                (action == VehicleAction::ConfirmLand || action == VehicleAction::BackLand ||
                 action == VehicleAction::WalkOff) &&
                !final.cells.empty() && final.cells.size() <= 2) {
                Phase boundary;
                boundary.cells = {*final.action_cell};
                boundary.action_after = std::move(final.action_before);
                boundary.manual_after = true;
                final = std::move(boundary);
            }
        }
        phases_ = std::move(phases); phase_ = cell_ = 0; action_done_ = false;
        if(loop_axes<0||(!loop_axes&&world))loop_axes=world?3:0;
        width_ = (loop_axes&1)?width:0; height_ = (loop_axes&2)?height:0; cardinal_only_ = world;
    }
    Step next(const Cell& at,std::optional<PrecisionPosition> position={}) {
        while (phase_ < phases_.size()) {
            const Phase& p = phases_[phase_];
            if (p.cells.empty()) return {};
            if(!p.precision.empty()) {
                if(!position||p.precision.size()>7)return {};
                size_t index=p.precision.size();
                for(size_t i=0;i<p.precision.size();++i)if(p.precision[i].layer==at.layer&&
                    std::abs(position->x2-p.precision[i].x2)<0.03&&std::abs(position->y2-p.precision[i].y2)<0.03)index=i;
                if(index==p.precision.size())return {};
                if(index+1==p.precision.size()){++phase_;cell_=0;action_done_=false;continue;}
                const auto from=p.precision[index],to=p.precision[index+1];
                if((from.x2!=to.x2&&from.y2!=to.y2)||from.layer!=to.layer)return {};
                Step result;result.result=Result::Move;result.next={to.layer,(to.x2+1)/2,(to.y2+1)/2};
                result.precision=true;result.axis_x=(to.x2-from.x2)*.5f;result.axis_y=(from.y2-to.y2)*.5f;
                result.precision_from=from;result.precision_to=to;return result;
            }
            // Boarding/landing can change position to the next phase's first cell. Give the
            // action before requiring that displacement; it belongs to the player.
            const bool automatic = p.vehicle_before == VehicleAction::WalkOn || p.vehicle_before == VehicleAction::WalkOff;
            if (cell_ == 0 && !p.action_before.empty() && !automatic && !action_done_) {
                if (p.vehicle_before != VehicleAction::None && (!p.action_cell || !(at == *p.action_cell))) return {};
                return {Result::Action, p.cells.front(), 0, 0, p.action_before, false, p.vehicle_direction,
                    p.vehicle_before, p.transportation_id};
            }
            while (cell_ + 1 < p.cells.size() && at == p.cells[cell_ + 1]) ++cell_;
            if (!(at == p.cells[cell_])) {
                // Native movement can settle several cells ahead between
                // observations. Only catch up within one straight run and phase.
                size_t reached = cell_;
                if ((automatic && cell_ == 0) ||
                    field::route_progress::advance_chunk(p.cells,reached,at) == field::route_progress::ChunkProgress::Deviated)
                    return {};
                const auto& from = p.cells[cell_];
                const auto& first = p.cells[cell_ + 1];
                const int dx = delta(first.x-from.x,width_), dy = delta(first.y-from.y,height_);
                if (std::abs(dx)+std::abs(dy) != 1) return {};
                for (size_t i=cell_+1; i<=reached; ++i) {
                    const auto& before = p.cells[i-1];
                    const auto& after = p.cells[i];
                    if (after.layer!=from.layer || delta(after.x-before.x,width_)!=dx || delta(after.y-before.y,height_)!=dy)
                        return {};
                }
                cell_ = reached;
            }
            if (cell_ + 1 < p.cells.size()) {
                const Cell& to = p.cells[cell_ + 1];
                int dx = delta(to.x - at.x, width_);
                int dy = delta(to.y - at.y, height_);
                if (std::max(std::abs(dx),std::abs(dy)) != 1 || (cardinal_only_ && dx && dy)) return {};
                // Ordinary diagonals retain native baked stair edges. Reviewed
                // sub-tile passages use the separate bounded branch above.
                Step move{Result::Move, to, dx, -dy, {}, cell_ + 2 == p.cells.size(), -1,
                    automatic && cell_ == 0 ? p.vehicle_before : VehicleAction::None, p.transportation_id};
                move.interaction_approach = move.goal_edge && p.arrival_interaction &&
                    (p.manual_after || phase_ + 1 == phases_.size());
                move.manual_endpoint = move.goal_edge && (p.manual_after || move.interaction_approach);
                if (move.goal_edge && !p.arrival_interaction) move.field_action_script = p.field_action_script;
                return move;
            }
            if (p.wait_for_npc) return {Result::Wait};
            if (p.manual_after || phase_ + 1 == phases_.size()) {
                const auto& instruction = p.manual_after ? p.action_after : p.arrival_facing;
                Step arrival{p.manual_after ? Result::Action : Result::Arrived, at, 0, 0,
                    p.manual_after && p.native_interaction_prompt ? std::wstring{} : instruction,
                    false, p.arrival_direction};
                arrival.interaction = p.arrival_interaction;
                arrival.field_action_script = p.field_action_script;
                arrival.random_transfer = p.random_transfer;
                return arrival;
            }
            ++phase_; cell_ = 0; action_done_ = false;
        }
        return {};
    }
    void complete_vehicle_action() { action_done_ = true; }
};
}
