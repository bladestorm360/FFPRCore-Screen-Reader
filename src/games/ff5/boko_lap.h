#pragma once

#include "library_model.h"
#include "../../core/field/ff5_boko_lap.h"
#include "../../core/modtext.h"
#include <algorithm>
#include <array>
#include <cstdlib>

namespace ff5::boko {
using field::ff5_boko_lap::world;
using field::ff5_boko_lap::mount;
using field::ff5_boko_lap::checkpoints;
using field::ff5_boko_lap::layout_flag;
using field::ff5_boko_lap::airship_recovered;
using field::ff5_boko_lap::reward_received;
using field::ff5_boko_lap::activation_flag;

struct Snapshot {
    int map = 0;
    field::baked_route::Cell player;
    std::array<std::optional<int>, checkpoints.size()> receipts;
    int last_checkpoint = -1;
    std::wstring locale;
    std::function<bool()> cancelled;
};

inline library::Plan plan(const Snapshot& s)
{
    modtext::LocaleScope locale(s.locale);
    library::Plan out;
    out.map = s.map;
    out.supported = s.map == world;
    if (!out.supported || (s.cancelled && s.cancelled())) return out;
    out.guide_id = L"boko_lap";
    out.puzzle_types = 1;
    if (std::any_of(s.receipts.begin(),s.receipts.end(),[](const auto& bit) { return !bit; })) {
        out.note = T(L"Story guidance is waiting for current game state.");
        return out;
    }
    std::array<size_t, checkpoints.size()> order{0,1,2,3};
    auto distance = [&](size_t i) {
        const auto& checkpoint = checkpoints[i];
        if (checkpoint.entity == s.last_checkpoint) return -1;
        const int dx = std::abs(checkpoint.at.x - s.player.x);
        const int dy = std::abs(checkpoint.at.y - s.player.y);
        return std::min(dx,256-dx) + std::min(dy,256-dy);
    };
    std::stable_sort(order.begin(),order.end(),[&](size_t a,size_t b) { return distance(a) < distance(b); });
    for (const auto i : order) {
        if (*s.receipts[i] != 0) continue;
        const auto& checkpoint = checkpoints[i];
        field::baked_nav::GuideTarget target;
        target.goal.map_id = world;
        target.goal.cell = checkpoint.at;
        target.goal.entity_id = checkpoint.entity;
        target.goal.object_type = int(field::baked::ObjType::Event);
        target.instruction = T(L"Ride Boko onto the checkpoint.");
        out.targets.push_back(std::move(target));
    }
    if (out.targets.empty()) {
        out.finished = true;
        out.note = T(L"All checkpoints recorded. Return to the blue-turbaned man downstairs at the Phantom Village pub.");
    }
    return out;
}
}
