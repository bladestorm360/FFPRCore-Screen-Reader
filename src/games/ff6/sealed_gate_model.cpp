// Original route facts are qualified against both native callback phases and
// both retained states of the other bridge. Only owned recipe/position/flags
// are read here, on the worker; no engine handle or clock guess enters a plan.
#include "sealed_gate_model.h"
#include "sealed_gate_chests.h"
#include "../../core/modtext.h"
#include <algorithm>
#include <cmath>
namespace ffpr::ff6::story {
namespace {
using BridgeCell=field::baked_route::Cell;
bool bridge_point(const json::Value& row,BridgeCell& at) {
    if(row.arr.size()!=2)return false;
    for(const auto& v:row.arr)if(v.type!=json::Value::Type::Number||v.n<0||v.n>26||std::floor(v.n)!=v.n)return false;
    at={1,static_cast<int>(row.arr[0].n),static_cast<int>(row.arr[1].n)};
    return at.y<20;
}
bool bridge_leg(const json::Value& row,int mode,Plan::BridgeCrossing& out) {
    const auto* phase=row.get(L"phase"),*cells=row.get(L"cells");
    if(!phase||phase->type!=json::Value::Type::Number||phase->n<-1||phase->n>1||std::floor(phase->n)!=phase->n||
        !cells||cells->arr.size()<2||cells->arr.size()>7)return false;
    out.mode=mode;out.phase=static_cast<int>(phase->n);
    for(const auto& point:cells->arr){BridgeCell at;if(!bridge_point(point,at))return false;out.cells.push_back(at);}
    for(size_t i=1;i<out.cells.size();++i)if(std::abs(out.cells[i].x-out.cells[i-1].x)+std::abs(out.cells[i].y-out.cells[i-1].y)!=1)return false;
    return true;
}
std::wstring bridge_directions(const std::vector<BridgeCell>& cells) {
    static constexpr const wchar_t* words[]{L"North",L"East",L"South",L"West"};
    std::wstring line;
    for(const auto leg:field::baked_route::legs(cells)){
        if(leg.dir<0||leg.dir>3)return {};
        if(!line.empty())line+=L", ";line+=std::to_wstring(leg.count)+L" "+T(words[leg.dir]);
    }
    return line;
}
void bridge_target(Plan& out,BridgeCell at,int entity=-1,bool exit=false) {
    field::baked_nav::GuideTarget target;target.goal.map_id=407;target.goal.cell=at;target.goal.entity_id=entity;
    target.goal.avoid_other_events=true;target.goal.allow_scripted_crossings=true;
    target.kind=exit?field::TargetKind::Transition:field::TargetKind::Spot;
    if (!exit && entity >= 0) {
        target.goal.raw_name = sealed_gate::control_identifier(at, entity);
        if (!target.goal.raw_name.empty()) target.kind = field::TargetKind::Infer;
    }
    target.instruction=T(exit?L"Continue through the passage.":L"Stop in the next safe area, then request the guide again.");
    out.targets.push_back(std::move(target));
}
void chest_target(Plan& out, int entity, BridgeCell cell) {
    bridge_target(out, cell, entity);
    auto& target = out.targets.back();
    target.kind = field::TargetKind::Interact;
    target.goal.object_type = int(field::baked::ObjType::TreasureBox);
    target.instruction = T(L"Open the Treasure Chest.");
}
}
namespace {
Plan bridge_plan(const Snapshot& state,const json::Value& guide,int chest) {
    using namespace sealed_gate;
    modtext::LocaleScope locale(state.locale);Plan out;out.map=state.map;out.supported=true;
    const auto waiting=[&]{out.unknown=true;out.note=T(L"Story guidance is waiting for current game state.");return out;};
    if(state.map!=407||state.player.layer!=1||!state.flags.local[1]||state.cancelled&&state.cancelled())return waiting();
    const int mode=*state.flags.local[1];if(mode<0||mode>2)return waiting();
    if (chest >= 0 && state.flags.treasure[chest == west_chest ? 134 : 135] == 1) {
        out.finished = true;
        out.note = T(L"Destination is no longer available");
        return out;
    }
    if (chest == east_chest && east_bank(state.player)) {
        chest_target(out, chest, east_cell);
        return out;
    }
    if (chest >= 0 && west_bank(state.player) && (mode != 1 || state.player != bridge_start)) {
        bridge_target(out, bridge_start, bridge_trigger);
        out.targets.back().instruction = mode == 1 ? T(L"Timed bridge crossing. Request directions again.")
            : T(L"Step on the bridge control, then request directions again.");
        return out;
    }
    if (chest >= 0 && mode != 1) {
        out.note = T(L"No safe route found");
        return out;
    }
    if(chest<0&&state.player.x>=17&&state.player.y>=13){bridge_target(out,{1,18,15},3,true);return out;}
    if(mode==0){bridge_target(out,{1,8,4},12);return out;}
    const auto* bridges=guide.get(L"bridges");const auto* bridge=bridges?bridges->get(std::to_wstring(mode)):nullptr;
    const auto* legs=bridge?bridge->get(L"legs"):nullptr;const auto* recoveries=bridge?bridge->get(L"recoveries"):nullptr;
    if(!legs||legs->arr.size()!=4||!recoveries||recoveries->arr.size()>128)return waiting();
    std::vector<Plan::BridgeCrossing> routes;
    for(const auto& row:legs->arr){Plan::BridgeCrossing leg;if(!bridge_leg(row,mode,leg))return waiting();routes.push_back(std::move(leg));}
    for(size_t i=1;i<routes.size();++i)if(!(routes[i-1].cells.back()==routes[i].cells.front()))return waiting();
    if(chest < 0 && state.player==routes.back().cells.back()){
        if(mode==1)bridge_target(out,{1,16,5},9);else bridge_target(out,{1,18,15},3,true);
        return out;
    }
    const auto advise=[&](Plan::BridgeCrossing leg){
        const auto directions=bridge_directions(leg.cells);if(directions.empty())return waiting();
        if(leg.phase<0){
            out.note=directions+L". "+T(chest >= 0 ? L"Stop in the next safe area, then request directions again."
                                                     : L"Stop in the next safe area, then request the guide again.");
            out.bridge=std::move(leg);
            return out;
        }
        out.note=leg.immediate?directions+L". "+T(chest >= 0 ? L"Reach this safe area immediately, then request directions again."
                                                            : L"Reach this safe area immediately, then request the guide again."):
            TF(chest >= 0 ? L"Next safe area: {0}. Request directions again when ready, then wait for Go now."
                          : L"Next safe area: {0}. Request the guide again when ready, then wait for Go now.",{directions});
        if (leg.manual_only) out.note = directions + L". " +
            T(L"Face south, open the treasure chest, then step east immediately.") + L" " +
            T(L"Request directions again when ready, then wait for Go now.");
        out.bridge=std::move(leg);return out;
    };
    if (mode == 1) {
        const auto phase = state.flags.local[2];
        if (chest >= 0 && (!phase || (*phase != 0 && *phase != 1))) return waiting();
        const BridgeCell split{1,12,7}, shelf{1,11,9}, west_wait{1,9,9};
        // Both shelves are stable across the cycle. The approach immediately
        // north of the western chest disappears, so its final cue is manual.
        if (state.player == west_contact && phase == 0) {
            if (chest == west_chest) {
                out.note = T(L"Face south, open the treasure chest, then step east immediately.");
                return out;
            }
            return advise({{west_contact, west_wait}, 1, 0, true});
        }
        if (chest == west_chest && east_bank(state.player) && state.player != east_shelf) {
            bridge_target(out, east_shelf);
            return out;
        }
        if (chest == west_chest) {
            routes.resize(2);
            routes.push_back({{split, {1,12,8}, {1,12,9}, shelf}, 1, 0});
            routes.push_back({{shelf, {1,10,9}, west_wait}, 1, 1});
            Plan::BridgeCrossing final{{west_wait, west_contact}, 1, 0};
            final.manual_only = true;
            routes.push_back(std::move(final));
            // Allow a chest selection to change on either side of the split.
            Plan::BridgeCrossing back;
            for (size_t i = legs->arr.size(); i > 2; --i) {
                if (!bridge_leg(legs->arr[i-1], 1, back)) return waiting();
                std::reverse(back.cells.begin(), back.cells.end());
                routes.push_back(std::move(back));
                back = {};
            }
        } else {
            // Puzzle completion can resume from a chest detour. The same
            // return legs bring the player back to the main crossing.
            routes.push_back({{west_wait, {1,10,9}, shelf}, 1, 1});
            routes.push_back({{shelf, {1,12,9}, {1,12,8}, split}, 1, 0});
        }
    }
    for(const auto& leg:routes)if(state.player==leg.cells.front())return advise(leg);
    for(const auto& row:recoveries->arr){
        Plan::BridgeCrossing leg;if(!bridge_leg(row,mode,leg))return waiting();
        if(state.player!=leg.cells.front())continue;
        if(chest<0||std::any_of(routes.begin(),routes.end(),[&](const auto& route){
            return route.cells.front()==leg.cells.back();
        }))return advise(std::move(leg));
    }
    // A repeated request during an already-started crossing must not ask the
    // player to stand still on a temporary tile. Retain only the short suffix
    // and its current native phase; publication rechecks that phase/position.
    const auto phase=state.flags.local[mode==1?2:3];
    if(phase)for(auto leg:routes){
        const auto at=std::find(leg.cells.begin(),leg.cells.end(),state.player);
        if(at==leg.cells.end()||at==leg.cells.begin()||at+1==leg.cells.end()||*phase!=leg.phase)continue;
        leg.cells.erase(leg.cells.begin(),at);leg.immediate=true;return advise(std::move(leg));
    }
    return waiting();
}
}

Plan sealed_gate_bridge_plan(const Snapshot& state,const json::Value& guide) {
    return bridge_plan(state, guide, -1);
}

Plan sealed_gate_chest_plan(const Snapshot& state, int chest) {
    const auto* guides = data::game_json("puzzles").get(L"story_guides");
    if (guides && guides->arr.size() <= 48 &&
        (chest == sealed_gate::west_chest || chest == sealed_gate::east_chest)) {
        for (const auto& guide : guides->arr) {
            const auto* id = guide.get(L"id");
            if (id && id->s == L"sealed_gate") return bridge_plan(state, guide, chest);
        }
    }
    Plan result;
    result.map = state.map;
    modtext::LocaleScope locale(state.locale);
    result.note = T(L"Navigation map data unavailable");
    return result;
}
}
