#pragma once
#include "baked_router.h"

// Value-only physical approach policy. Native SeamlessHitCheck accepts a
// walk-on symbol boat only when its landing table accepts the CURRENT shore
// attribute. Walking/canoe passability alone is insufficient. Aircraft retain
// their separate confirm/deck actions. Apply before choosing the shortest side.
namespace field::boarding_approach {
inline bool walk_on(int type) { return type == 2 || type == 6; }
inline bool manual_deck(int game, int type) {
    return (game == 3 || game == 6) && (type == 3 || type == 7 || type == 8);
}
inline bool confirm_on_vehicle(int game, int type) {
    // These are the confirmed boarding phases. Content rides itself. FFIII
    // and FFVI flight decks keep their existing native manual approach.
    return type >= 2 && type != 4 && type != 5 && !walk_on(type) && !manual_deck(game, type);
}
inline bool center_allowed(const baked_route::Request& foot, const baked::Grids& grid,
                           const baked_route::Cell& center) {
    // Confirm checks the live icon on the player's exact tile before looking
    // forward. A current standing pose may be a scripted world arrival.
    return foot.start == center ||
        (baked_route::safe_landing(foot, grid, center) &&
         !baked_route::terminal_transition(foot, grid, center));
}
inline bool allowed(const baked_route::Request& foot,const baked::TransportRow& vehicle,
                    const baked_route::Cell& shore,const baked_route::Cell& aboard) {
    if(!foot.submap||!foot.submap->world)return false;
    const auto& grid=baked::grids(*foot.submap);
    const int direction=baked_route::step_direction(shore,aboard,grid.width,grid.height);
    if(direction<0||direction>3||!baked_route::open(foot,grid,shore))return false;
    const bool occupied=shore.x==foot.start.x&&shore.y==foot.start.y;
    if(!occupied&&(baked_route::terminal_transition(foot,grid,shore)||baked_route::trap_cell(foot,grid,shore)))return false;
    if(!walk_on(vehicle.type))return true;
    return baked_route::direction_allowed(foot,shore,aboard)&&vehicle.landing_group>0&&
        baked::group_lands(vehicle.landing_group,baked_route::terrain_at(foot,grid,shore.x,shore.y));
}
}
