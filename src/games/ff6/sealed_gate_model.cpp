// Original route facts are qualified against both native callback phases and
// both retained states of the other bridge. Only owned recipe/position/flags
// are read here, on the worker; no engine handle or clock guess enters a plan.
#include "sealed_gate_model.h"
#include "sealed_gate_chests.h"
#include "sealed_gate_path.h"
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
    target.instruction=exit?T(L"Continue through the passage."):
        target.kind==field::TargetKind::Infer?TF(L"Step on {0}.",{T(L"Switch")}):std::wstring{};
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
Plan authored_bridge_plan(const Snapshot& state,const json::Value& guide) {
    using namespace sealed_gate;
    modtext::LocaleScope locale(state.locale);Plan out;out.map=state.map;out.supported=true;
    const auto waiting=[&]{out.unknown=true;out.note=T(L"Story guidance is waiting for current game state.");return out;};
    if(state.map!=407||state.player.layer!=1||!state.flags.local[1]||state.cancelled&&state.cancelled())return waiting();
    const int mode=*state.flags.local[1];if(mode<0||mode>2)return waiting();
    if(state.player.x>=17&&state.player.y>=13){bridge_target(out,south_exit,3,true);return out;}
    if(mode==0) {
        if(west_bank(state.player)){bridge_target(out,bridge_start,bridge_trigger);return out;}
        return waiting();
    }
    const auto* bridges=guide.get(L"bridges");const auto* bridge=bridges?bridges->get(std::to_wstring(mode)):nullptr;
    const auto* legs=bridge?bridge->get(L"legs"):nullptr;const auto* recoveries=bridge?bridge->get(L"recoveries"):nullptr;
    if(!legs||legs->arr.size()!=4||!recoveries||recoveries->arr.size()>128)return waiting();
    std::vector<Plan::BridgeCrossing> routes;
    for(const auto& row:legs->arr){Plan::BridgeCrossing leg;if(!bridge_leg(row,mode,leg))return waiting();routes.push_back(std::move(leg));}
    for(size_t i=1;i<routes.size();++i)if(!(routes[i-1].cells.back()==routes[i].cells.front()))return waiting();
    if(state.player==routes.back().cells.back()){
        if(mode==1)bridge_target(out,{1,16,5},9);else bridge_target(out,{1,18,15},3,true);
        return out;
    }
    const auto advise=[&](Plan::BridgeCrossing leg){
        const auto directions=bridge_directions(leg.cells);if(directions.empty())return waiting();
        leg.cue_directions=directions;
        if(leg.phase<0){
            out.note=directions;
            out.bridge=std::move(leg);
            return out;
        }
        out.note=leg.immediate?directions:directions+L". "+T(L"Wait here for Go now.");
        out.bridge=std::move(leg);return out;
    };
    for(const auto& leg:routes)if(state.player==leg.cells.front())return advise(leg);
    for(const auto& row:recoveries->arr){
        Plan::BridgeCrossing leg;if(!bridge_leg(row,mode,leg))return waiting();
        if(state.player==leg.cells.front())return advise(std::move(leg));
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
Plan timed_bridge_plan(const Snapshot& state,int destination,bool revisit=false) {
    using namespace sealed_gate;
    modtext::LocaleScope locale(state.locale);
    Plan result;
    result.map = state.map;
    result.supported=true;
    if(!state.flags.local[1]||!state.flags.local[2]||!state.flags.local[3]) {
        result.unknown=true;result.note=T(L"Navigation data is loading");return result;
    }
    const auto route=next_bridge_leg(state.player,*state.flags.local[1],*state.flags.local[2],
                                     *state.flags.local[3],destination,state.cancelled);
    if(route.cells.empty()) {result.note=T(L"No safe route found");return result;}
    if(route.control&&route.phase<0) {
        bridge_target(result,route.control->cell,route.control->entity);
        return result;
    }
    if(route.exit&&route.phase<0) {
        const bool north=destination==northward;
        bridge_target(result,north?north_exit:south_exit,north?2:3,true);
        return result;
    }
    if(route.cells.size()==1) {
        if(destination==west_chest) {
            result.note=T(L"Face south, open the treasure chest, then step east immediately.");
            const int mode=*state.flags.local[1];
            result.bridge=Plan::BridgeCrossing{route.cells,mode,mode==0?-1:*state.flags.local[mode==1?2:3],true,true};
        }
        else if(destination==east_chest) {
            chest_target(result,east_chest,east_cell);
            if(revisit)result.targets.back().instruction.clear();
        }
        else if(destination==west_chest_revisit) {
            result.finished=true;
            result.note=T(L"Arrived");
        }
        else result.note=T(L"No safe route found");
        return result;
    }
    const auto directions=bridge_directions(route.cells);
    Plan::BridgeCrossing crossing{route.cells,*state.flags.local[1],route.phase,route.immediate};
    crossing.cue_directions=directions;
    crossing.collect_west=destination==west_chest&&route.cells.back()==west_contact;
    if(crossing.collect_west)
        result.note=directions+L". "+T(L"Face south, open the treasure chest, then step east immediately.")+L" "+
            T(L"Wait here for Go now.");
    else if(route.phase>=0&&!route.immediate)
        result.note=directions+L". "+T(L"Wait here for Go now.");
    else
        result.note=directions;
    result.bridge=std::move(crossing);
    return result;
}
}

Plan sealed_gate_bridge_plan(const Snapshot& state,const json::Value& guide) {
    auto authored=authored_bridge_plan(state,guide);
    if(!authored.unknown||state.map!=sealed_gate::bridge_room||
        !state.flags.local[1]||!state.flags.local[2]||!state.flags.local[3])return authored;
    return timed_bridge_plan(state,sealed_gate::southward);
}

Plan sealed_gate_chest_plan(const Snapshot& state,int receipt,bool revisit) {
    using namespace sealed_gate;
    if(receipt<first_receipt||receipt>=first_receipt+static_cast<int>(std::size(chests))||!cave_room(state.map))return {};
    if(!revisit&&state.flags.treasure[receipt]==1) {
        modtext::LocaleScope locale(state.locale);
        if(receipt==134&&state.map==bridge_room&&state.player==west_contact&&state.flags.local[1]==1&&state.flags.local[2]==0) {
            Plan exit;exit.map=state.map;exit.supported=true;
            exit.note=T(L"Step east immediately.");
            exit.bridge=Plan::BridgeCrossing{{west_contact,west_chest_shelf},1,0,true};
            return exit;
        }
        Plan result;result.map=state.map;result.supported=result.finished=true;
        result.note=T(L"Arrived");
        return result;
    }
    const auto& target=chests[receipt-first_receipt];
    const int contact=revisit&&target.entity==west_chest?west_chest_revisit:target.entity;
    if(state.map==bridge_room)
        return timed_bridge_plan(state,target.map==bridge_room?contact:target.map<bridge_room?northward:southward,revisit);
    // Other rooms use the regular route worker with the same exact target.
    // The next ready B2 snapshot owns the phase plan after the stair transfer.
    Plan result;result.map=state.map;result.supported=true;
    field::baked_nav::GuideTarget leg;
    leg.goal.map_id=target.map;leg.goal.entity_id=target.entity;leg.goal.cell=target.cell;
    leg.goal.object_type=int(field::baked::ObjType::TreasureBox);
    leg.kind=field::TargetKind::Interact;
    result.targets.push_back(std::move(leg));
    return result;
}
Plan sealed_gate_exit_plan(const Snapshot& state,int exit) {
    using namespace sealed_gate;
    if(state.map!=bridge_room||(exit!=2&&exit!=3))return {};
    auto result=timed_bridge_plan(state,exit==2?northward:southward);
    result.finish_on_exit=exit==2?406:408;
    return result;
}
}
