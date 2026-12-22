#pragma once
#include "field_internal.h"
#include "npc_names.h"
#include "baked_nav.h"
#include "map_state.h"
#include <array>
namespace field::filter_worker {
using Vec3 = unity::Vec3;
// These Phantom Village Armor Shop actors have no item or script. Their
// physical colliders still belong to the game and to route planning.
inline bool shop_display_chest(int game, int map, int actor)
{
    return game == 5 && map == 183 && (actor == 3 || actor == 4);
}

struct FilterRow {
    size_t index = 0;
    Kind kind = Kind::Event;
    Category category = Category::All;
    Vec3 position, numbering_position;
    int remote_map = 0, cell_x = 0, cell_y = 0, cell_layer = 1, destination = 0;
    int named_arrival_point = 0;
    std::wstring name, pad, event_type, destination_name;
    npc_names::Label label;
    bool selected = false;
    bool aerial_transition = false;
    bool available = true;
    bool story_gated = false; // inclusion only; NPC numbering uses unpruned rows
    std::wstring raw_name;
    bool cell_valid = false;
    int route_distance = -1;
    int entity_id = -1;
    int transportation_id = 0; // native transport-model identity, independent of entity IDs
    // Owned bake identity, derived on the worker; never group translated labels.
    std::wstring event_group;
};
struct FilterInput {
    std::vector<FilterRow> rows;
    Vec3 player, selected_position;
    bool sort = false, pads = false, exits = false, layer = false, selected_has = false;
    bool events = false, entrance_suffixes = false;
    bool story_gates = false;
    bool storyline_spoilers = false;
    // Current map is the unfiltered discovery mode. Route evidence can rank
    // rows/group siblings there, but cannot remove a blocked destination.
    bool reachable_only = true;
    int selected_remote = 0, selected_x = 0, selected_y = 0;
    Category category = Category::All, selected_category = Category::All;
    std::wstring selected_name;
    bool continued_goal = false, continued_aerial = false, continued_chest = false;
    int continued_map = 0, continued_x = 0, continued_y = 0, current_map = 0;
    bool world = false;
    int selected_entity_id = -1, continued_entity_id = -1;
    int selected_map = 0;
    int selected_transportation_id = 0;
    std::wstring selected_raw,continued_raw;
    std::shared_ptr<baked_nav::ExitSnapshot> navigation;
    std::function<bool()> cancelled;
    std::shared_ptr<map_state::Resolver> state;
};
struct Filtered {
    std::vector<size_t> order;
    std::vector<std::wstring> names;
    std::vector<Vec3> exits;
    int restored = -1;
    int continued = -1;
};
Filtered build(FilterInput& input);
// One worker pass prepares every category. Only view 0 owns names/exits; the
// other views share those source rows and contain their own selection indices.
struct Categories {
    bool stationary_inventory=false; // qualified current actor snapshot, not inferred from bake population
    std::array<Filtered, kCategoryCount> views;
    // Soundscape owns physical grouping independently from pathfinder toggles.
    // Availability/story/terrain guards are shared; exit/event/pad grouping is not.
    std::vector<size_t> audio_order;
    std::optional<baked_nav::AirTransitionTarget> air_target;
    std::optional<baked_nav::AirTransitionTarget> story_target;
    std::optional<baked_nav::AirTransitionTarget> surface_target;
};
Categories build_categories(FilterInput& input);
}
