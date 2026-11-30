namespace library_passages {

using baked::ObjType;
using baked_route::GoalKind;

bool room(int map) { return map >= 272 && map <= 283; }

enum LayoutFlag { LowerStair, UpperShelves, UpperPassage, LowerPassage, IfritWon, ByblosWon, FireSealCleared };
constexpr std::array layout_flags{371, 395, 396, 397, 48, 49, 163};
using LayoutFlags = std::array<std::pair<int, int>, layout_flags.size()>;
constexpr uint32_t actor_bit(int id) { return uint32_t{1} << id; }
constexpr uint32_t actor_mask(std::initializer_list<int> ids) {
    uint32_t result = 0;
    for (int id : ids) result |= actor_bit(id);
    return result;
}

// Effects retain only changes to the walkable layout and its entry flags.
// Native story contacts are included only where they physically open a route.
// See FF5_LIBRARY_WITNESSES_20261102.md for the native comparison.
enum class Instruction { Shelves, BattleBook, FireSeal, StepBattle };
struct Control {
    int map, actor;
    std::wstring_view script;
    uint32_t hide, show;
    int flag_slot = -1, value = 0;
    Instruction instruction = Instruction::Shelves;
};
constexpr Control controls[]{
    {275, 20, L"sc_e_0220", actor_mask({18,20}), 0, UpperPassage,1},
    {275, 17, L"sc_e_0220_1", actor_mask({17,21}), actor_mask({9,22,23}), UpperShelves,0},
    {275, 9, L"sc_e_0220_2", actor_mask({9,21,22,23}), actor_mask({10,17,24,25}), UpperShelves,1},
    {275, 10, L"sc_e_0220_3", actor_mask({10,14,24,25}), actor_mask({15,21,22,23}), UpperShelves,0},
    {275, 14, L"sc_e_0220_4", actor_mask({10,24,25}), actor_mask({15,21,22,23}), UpperShelves,0},
    {275, 15, L"sc_e_0220_5", actor_mask({15,27,29}), actor_mask({14,16,24,25,26}), UpperShelves,1},
    {275, 16, L"sc_e_0220_6", actor_mask({16,26}), actor_mask({15,27,29}), UpperShelves,0},
    {275, 27, L"sc_e_0220_7", actor_mask({15,27,29}), actor_mask({14,16,24,25,26}), UpperShelves,1},
    {275, 21, L"sc_e_0220_8", actor_mask({9,21,22,23}), actor_mask({10,17,24,25}), UpperShelves,1},
    {277, 31, L"sc_e_0221", actor_mask({31}), 0, LowerPassage,1},
    {278, 12, L"sc_e_0222", actor_mask({12}), actor_mask({13,15}), LowerStair,1},
    {278, 13, L"sc_e_0222_1", actor_mask({13,15}), actor_mask({12}), LowerStair,0},
    {278, 17, L"sc_e_0430", actor_mask({17}), 0, FireSealCleared,1, Instruction::FireSeal},
    {279, 4, L"sc_e_0049", actor_mask({4,5}), 0, IfritWon,1, Instruction::BattleBook},
    {281, 13, L"sc_e_0223", actor_mask({13,16,17,18}), actor_mask({15,19,20})},
    {281, 16, L"sc_e_0223_1", actor_mask({13,16,17,18}), actor_mask({15,19,20})},
    {281, 15, L"sc_e_0223_2", actor_mask({15,19,20}), actor_mask({16,17,18})},
    {281, 14, L"sc_e_0431", actor_mask({14,21}), 0, -1,0, Instruction::BattleBook},
    {283, 7, L"sc_e_0050", actor_mask({7,13,14}), actor_mask({1}), ByblosWon,1, Instruction::StepBattle},
};

std::wstring_view shelf_group(int map) {
    switch (map) {
    case 275: return L"ev_e_0220";
    case 277: return L"ev_e_0221";
    case 278: return L"ev_e_0222";
    case 281: return L"ev_e_0223";
    default: return {};
    }
}

bool layout_actor(int map, const baked::Object& actor) {
    const auto group = shelf_group(map);
    const auto actual_group = baked::str(actor.group);
    if (map == 278 && actual_group == L"ev_e_0430")
        return actor.type == ObjType::Event && actor.entity_id() == 17;
    if (map == 279 && actual_group == L"ev_e_0049")
        return actor.type == ObjType::Entity && (actor.entity_id() == 4 || actor.entity_id() == 5);
    if (map == 281 && actual_group == L"ev_e_0431")
        return actor.type == ObjType::Entity && (actor.entity_id() == 14 || actor.entity_id() == 21);
    if (map == 283 && actual_group == L"ev_e_0050")
        return (actor.type == ObjType::Event && actor.entity_id() == 7) ||
            (actor.type == ObjType::Entity && (actor.entity_id() == 13 || actor.entity_id() == 14));
    if (map == 283 && actual_group == L"ev_e_0051")
        return actor.type == ObjType::NPC && actor.entity_id() == 1;
    return !group.empty() && actual_group == group &&
        actor.entity_id() > 0 && actor.entity_id() < 32 &&
        (actor.type == ObjType::Entity || actor.type == ObjType::Event);
}

Cell cell(const baked::Object& object) { return {object.layer, object.tx, object.ty}; }

bool matches(const NativeObstacle& raw, const baked::Object& object, int type) {
    return !raw.party && raw.id == object.entity_id() && raw.type == type &&
        raw.raw_name == baked::object_identifier(object);
}

const NativeObstacle* maze_actor(const RouteSnapshot& view, const baked::Object& object) {
    if (view.map_id != 281) return nullptr;
    for (const auto& raw : view.obstacles)
        if (raw.enabled && raw.applies && matches(raw, object, int(object.type))) return &raw;
    return nullptr;
}

baked::Object at_cell(baked::Object object, Cell at) {
    object.layer = static_cast<uint8_t>(at.layer);
    object.tx = static_cast<int16_t>(at.x);
    object.ty = static_cast<int16_t>(at.y);
    return object;
}

struct Layout {
    uint32_t visible = 0, unpowered = 0;
};

struct Node {
    int map = 0;
    Cell at;
    LayoutFlags flags;
    Layout layout;
    bool loaded = false;
    int first_leg = -1;
};

struct Leg {
    Phase phase;
    const Control* shelf = nullptr;
    const baked::Object* actor = nullptr;
    Cell contact;
    Cell arrival;
};

// Every simulated action changes an owned copy. The first leg starts from
// the real collection of visible actors, trigger power and collision poses.
// Later floor visits use the baked initializer and exact door receipts.
bool loaded_layout(const RouteSnapshot& snapshot, Node& node) {
    for (const auto& actor : baked::grids(*snapshot.submap).objects) {
        if (!layout_actor(snapshot.map_id, actor)) continue;
        for (const auto& raw : snapshot.obstacles) {
            if (!matches(raw, actor, int(actor.type)) || !raw.applies || !raw.enabled) continue;
            const auto bit = actor_bit(actor.entity_id());
            node.layout.visible |= bit;
            // A present shelf under the player rearms on native OnTriggerExit.
            // Away from that exact contact, retain the observed power state.
            if (actor.type == ObjType::Event && !raw.trigger && raw.cell != node.at)
                node.layout.unpowered |= bit;
            // B3's layout scripts show and hide actors without moving
            // them. Keep captured positions, including off-map book props.
            // B1 has explicit placements and still requires their baked poses.
            if (snapshot.map_id != 281 && raw.cell != cell(actor)) return false;
        }
    }
    return true;
}

void apply(Node& node, const Control& shelf) {
    node.layout.visible = (node.layout.visible & ~shelf.hide) | shelf.show;
    node.layout.unpowered &= ~(shelf.hide | shelf.show);
    if (shelf.flag_slot >= 0) node.flags[shelf.flag_slot].second = shelf.value;
    // The two scripted contacts move the party. The visible effects and
    // settled landing come from the same native comparison as the guard flags.
    if (shelf.flag_slot == FireSealCleared) node.at = {1,7,13};
    if (shelf.flag_slot == ByblosWon) node.at = {1,5,10};
}

bool enter(Node& node, const baked::Object& door, const RouteSnapshot& origin) {
    if ((node.map == 276 || node.map == 278) && door.entity_id() == 2 && door.type == ObjType::Warp)
        node.flags[node.map == 276 ? UpperShelves : LowerStair].second = 0;
    node.map = door.a;
    if (node.map == 272) node.flags[UpperPassage].second = 0;
    if (node.map == 276 || node.map == 278) node.flags[LowerPassage].second = 0;
    const auto* sm = baked::submap_by_map_id(node.map);
    if (!sm) return false;
    auto state = origin.state.after_floor_load(node.map, node.flags);
    const auto* arrival = point_in(*sm, door.b, state);
    if (!arrival || !state.known(*sm)) return false;
    node.at = cell(*arrival);
    node.loaded = false;
    node.layout = {};
    for (const auto& object : baked::grids(*sm).objects) {
        if (!layout_actor(node.map, object) || !state.active(*sm, object)) continue;
        node.layout.visible |= actor_bit(object.entity_id());
    }
    return true;
}

bool captured(const NativeObstacle& raw, const baked::Grids& grid, int map) {
    if (raw.id <= 0 || raw.id >= 32) return false;
    const auto* actor = baked_by_entity_id(grid, raw.id, static_cast<ObjType>(raw.type), raw.cell, raw.raw_name);
    return actor && layout_actor(map, *actor);
}

NativeObstacle projected_actor(map_state::Resolver& state, const baked::Submap& sm,
                               const baked::Object& object, Cell at) {
    NativeObstacle raw;
    raw.id = object.entity_id();
    raw.cell = at;
    raw.raw_name = baked::object_identifier(object);
    raw.type = object.type == ObjType::Warp ? int(ObjType::Event) : int(object.type);
    raw.trigger = baked_route::step_event(object) ||
        (object.type == ObjType::Warp && (object.d & 255) == 1);
    raw.npc = object.type == ObjType::NPC || object.type == ObjType::ShopNPC;
    raw.chest = object.type == ObjType::TreasureBox;
    raw.collider = object.type == ObjType::CollisionEntity;
    raw.collision = raw.collider ? object.a : -1;
    raw.transportation_ids = state.transportation_mask(sm, object);
    raw.transportation_restricted = raw.transportation_ids != ~uint64_t(0);
    raw.applies = !raw.transportation_restricted || (raw.transportation_ids & baked_route::transportation_bit(1));
    return raw;
}

struct Board {
    struct Operation { const baked::Object* actor; const Control* control; Cell contact; };
    baked_route::Request movement;
    std::vector<Operation> operations;
    baked_route::Reach reach;
};

Board board(const Node& node, RouteSnapshot& view) {
    SnapshotScope scope(view);
    const auto& sm = *view.submap;
    const auto& grid = baked::grids(sm);
    Board result;
    for (const auto& object : grid.objects) {
        if (baked::transition_bits(object) && room(object.a)) {
            const bool usable = object.type == ObjType::GotoMap ? view.state.active(sm, object) :
                !view.state.consumed(sm, object) && std::any_of(view.obstacles.begin(), view.obstacles.end(), [&](const auto& raw) {
                    return raw.trigger && raw.enabled && raw.applies && raw.cell == cell(object) &&
                        matches(raw, object, int(ObjType::Event));
                });
            if (usable) result.operations.push_back({&object, nullptr, cell(object)});
        }
        if (!layout_actor(node.map, object)) continue;
        const auto bit = actor_bit(object.entity_id());
        if (!((node.layout.visible & ~node.layout.unpowered) & bit)) continue;
        const auto* seen = maze_actor(view, object);
        const auto contact = seen ? seen->cell : cell(object);
        if (contact.layer < 0 || contact.layer > 2 || !baked::in_bounds(grid, contact.x, contact.y)) continue;
        for (const auto& shelf : controls) if (shelf.map == node.map && shelf.actor == object.entity_id())
            result.operations.push_back({&object, &shelf, contact});
    }
    const auto live = live_blockers(sm, grid, {});
    result.movement = walk_request(sm, node.at);
    result.movement.blocked = live.hard();
    result.movement.directional = live.directional;
    result.movement.live_hazards = result.movement.live_traps = true;
    result.movement.hazards = live.triggers;
    for (const auto& [actor, control, contact] : result.operations) {
        // Even if power is off while standing here, treat re-entry as a
        // separate operation. No other walking leg can cross the rearmed tile.
        if (control && actor->type == ObjType::Event && contact == node.at)
            result.movement.hazards.push_back(node.at);
    }
    result.movement.traps = live.traps;
    live.apply_transport(result.movement);
    map_state::add_relays(view.state, sm, result.movement);
    result.reach = baked_route::flood(result.movement);
    return result;
}

RouteSnapshot view_after_action(const RouteSnapshot& origin, const Node& node) {
    RouteSnapshot view(origin.state.after_floor_load(node.map, node.flags));
    view.map_id = node.map;
    view.submap = baked::submap_by_map_id(node.map);
    view.layer = node.at.layer;
    view.vehicle = origin.vehicle;
    view.cancelled = origin.cancelled;
    view.epoch = origin.epoch;
    view.generation = origin.generation;
    const auto& sm = *view.submap;
    const auto& grid = baked::grids(sm);
    if (node.loaded) for (const auto& raw : origin.obstacles)
        if (!captured(raw, grid, node.map)) view.obstacles.push_back(raw);
    for (const auto& object : grid.objects) {
        if (layout_actor(node.map, object)) {
            const auto bit = actor_bit(object.entity_id());
            if (!(node.layout.visible & bit)) continue;
            const auto* seen = node.loaded ? maze_actor(origin, object) : nullptr;
            auto raw = seen ? *seen : projected_actor(view.state, sm, object, cell(object));
            raw.trigger = baked_route::step_event(object) && !(node.layout.unpowered & bit);
            view.obstacles.push_back(std::move(raw));
        } else if (!node.loaded && view.state.active(sm, object, true)) {
            switch (object.type) {
            case ObjType::Warp:
                if ((object.d & 255) != 1) break;
                [[fallthrough]];
            case ObjType::Event: case ObjType::RandomEvent: case ObjType::SwitchEvent:
            case ObjType::Entity: case ObjType::AnimEntity: case ObjType::EffectEntity:
            case ObjType::CollisionEntity: case ObjType::TreasureBox: case ObjType::NPC: case ObjType::ShopNPC: {
                auto raw = projected_actor(view.state, sm, object, cell(view.state.effective(sm, object)));
                // A derived step warp may share its trigger with a native Event row.
                if (std::none_of(view.obstacles.begin(), view.obstacles.end(), [&](const auto& other) {
                        return raw.id == other.id && raw.type == other.type && raw.raw_name == other.raw_name && raw.cell == other.cell;
                    })) view.obstacles.push_back(std::move(raw));
                break;
            }
            default: break;
            }
        }
    }
    return view;
}

bool reaches_goal(const RouteSnapshot& origin, const Node& node, const Board& board, RouteSnapshot& view) {
    if (node.map != origin.goal.map_id) return false;
    const auto& goal = origin.goal;
    auto movement = board.movement;
    const auto& grid = baked::grids(*movement.submap);
    const auto kind = goal.examine || origin.kind == TargetKind::Interact ? GoalKind::Interact :
        origin.kind == TargetKind::Transition ? GoalKind::Transition :
        origin.kind == TargetKind::Infer ? GoalKind::Infer : GoalKind::Spot;
    const baked::Object* actor = nullptr;
    baked::Object observed_actor{};
    if (goal.entity_id >= 0) for (const auto& object : grid.objects) {
        if (object.entity_id() != goal.entity_id ||
            (!goal.raw_name.empty() && baked::object_identifier(object) != goal.raw_name)) continue;
        if (goal.object_type >= 0 && int(object.type) != goal.object_type && object.type != ObjType::Warp) continue;
        if (kind == GoalKind::Transition && !baked::transition_bits(object)) continue;
        if (layout_actor(node.map, object)) {
            const auto* seen = maze_actor(view, object);
            const auto contact = seen ? seen->cell : cell(object);
            if (!(node.layout.visible & actor_bit(object.entity_id())) || contact != goal.cell ||
                contact.layer < 0 || contact.layer > 2 || !baked::in_bounds(grid, contact.x, contact.y)) continue;
            observed_actor = at_cell(object, contact);
            actor = &observed_actor;
        } else {
            if (object.layer != goal.cell.layer || !view.state.active(*movement.submap, object) ||
                !object.contains(goal.cell.x, goal.cell.y)) continue;
            actor = &object;
        }
        break;
    }
    if (goal.entity_id >= 0 && !actor) return false;
    const auto goals = baked_route::goals_for(movement, goal.cell, kind, kind == GoalKind::Interact ? actor : nullptr);
    if (kind == GoalKind::Transition || (actor && baked_route::step_event(*actor))) {
        movement.goals = {goal.cell};
        movement.goals_open = kind == GoalKind::Transition;
        movement.allow_trap_goal = actor && baked::is_trap(*actor);
        return baked_route::transition_distance(movement, board.reach, kind == GoalKind::Transition ? kind : GoalKind::Infer) >= 0;
    }
    const auto& cells = goal.cells.empty() ? goals.cells : goal.cells;
    return std::any_of(cells.begin(), cells.end(), [&](const auto& at) { return board.reach.reachable(at); });
}

std::optional<Leg> search(RouteSnapshot& origin, Node root) {
    std::vector<Node> pending;
    std::set<std::tuple<int,int,int,int,LayoutFlags,uint32_t,uint32_t,bool>> seen;
    std::vector<Leg> first_legs;
    constexpr size_t max_layout_visits = 192;
    const auto enqueue = [&](const Node& child) {
        if (pending.size() >= max_layout_visits) return;
        if (seen.emplace(child.map, child.at.layer, child.at.x, child.at.y, child.flags,
                         child.layout.visible, child.layout.unpowered, child.loaded).second)
            pending.push_back(child);
    };
    enqueue(root);
    for (size_t index = 0; index < pending.size() && !planning_cancelled(); ++index) {
        const Node node = pending[index];
        auto projected = index == 0 ? std::nullopt : std::optional{view_after_action(origin, node)};
        auto& view = projected ? *projected : origin;
        auto current = board(node, view);
        if (reaches_goal(origin, node, current, view)) {
            if (node.first_leg >= 0) return first_legs[node.first_leg];
            return {}; // existing direct planner owns the actual destination route
        }
        for (const auto& [actor, shelf, at] : current.operations) {
            if (planning_cancelled()) return {};
            const bool examine = shelf && actor->type == ObjType::Entity;
            auto movement = current.movement;
            baked_route::Goals stances;
            if (examine) {
                const auto contact = at_cell(*actor, at);
                stances = baked_route::goals_for(movement, at, GoalKind::Interact, &contact);
            }
            else stances.cells = {at};
            // The reviewed scripted staircases can occupy closed edge tiles,
            // just as ordinary GotoMap stairs do. Admit only the selected edge.
            movement.goals_open = !shelf;
            movement.allow_trap_goal = !examine;
            for (const Cell& stance : stances.cells) {
                movement.goals = {stance};
                std::optional<Cell> away;
                if (!examine && stance == node.at) {
                    away = return_door_step(movement, stance, true);
                    if (!away) continue;
                } else if (examine ? !current.reach.reachable(stance) :
                    baked_route::transition_distance(movement, current.reach,
                        movement.goals_open ? GoalKind::Transition : GoalKind::Infer) < 0) continue;

                Node child = node;
                child.at = stance;
                if (shelf) apply(child, *shelf);
                else if (!enter(child, *actor, origin)) continue;
                if (index == 0) {
                    auto cells = away ? std::vector<Cell>{node.at, *away, node.at} : baked_route::find(movement).cells;
                    if (cells.empty()) continue;
                    Phase phase;
                    phase.cells = std::move(cells);
                    if (examine) annotate_facing(phase, stances);
                    child.first_leg = static_cast<int>(first_legs.size());
                    first_legs.push_back({std::move(phase), shelf, actor, at, child.at});
                }
                enqueue(child);
            }
        }
    }
    return {};
}
} // namespace library_passages

bool prepare_library_passage(RouteSnapshot& snapshot, PathInfo& path) {
    using namespace library_passages;
    if (!game::is(game::Id::FF5) || !room(snapshot.map_id) || !room(snapshot.goal.map_id) ||
        snapshot.goal.avoid_other_events || snapshot.goal.storyline || snapshot.goal.transportation_id ||
        planning_cancelled()) return false;
    Node root{};
    root.map = snapshot.map_id;
    root.at = cell_of(*snapshot.submap, snapshot.position, snapshot.layer);
    root.loaded = true;
    for (size_t i = 0; i < layout_flags.size(); ++i) {
        const auto value = snapshot.state.scenario_value(layout_flags[i]);
        if (!value || (*value != 0 && *value != 1)) return false;
        root.flags[i] = {layout_flags[i], *value};
    }
    if (!loaded_layout(snapshot, root)) return false;
    auto leg = search(snapshot, root);
    if (!leg || planning_cancelled()) return false;
    auto& phase = leg->phase;
    int next_map = 0;
    if (leg->shelf) {
        const bool examine = leg->actor->type == baked::ObjType::Entity;
        switch (leg->shelf->instruction) {
        case Instruction::BattleBook: phase.action_after = T(L"Examine the book and win the battle."); break;
        case Instruction::FireSeal: phase.action_after = T(L"Approach the blocked bookcase to clear the passage."); break;
        case Instruction::StepBattle: phase.action_after = T(L"Follow the route and win the battle."); break;
        case Instruction::Shelves: phase.action_after = T(examine ? L"Examine the bookcase to move the shelves." :
            L"Follow the route to move the shelves, then wait."); break;
        }
        phase.manual_after = true;
        phase.field_action_script = leg->shelf->script;
        if (examine) phase.arrival_interaction = route_progress::InteractionTarget{
            leg->contact,
            leg->actor->entity_id(), int(leg->actor->type), true};
    } else {
        next_map = leg->actor->a;
    }
    std::vector<Phase> phases{std::move(phase)};
    set_active(snapshot.map_id, snapshot.goal.cell, snapshot.goal.map_id, phases, next_map);
    snapshot.active.key_approach = true; // shelf state must be observed again
    path = {};
    fill_result(*snapshot.submap, phases, path);
    path.next_map_id = next_map;
    remember_destination(snapshot.goal, snapshot.kind, snapshot.name);
    snapshot.pending.incoming_trap.reset();
    snapshot.pending.incoming_transition.reset();
    if (next_map) {
        const auto end = phases.back().cells.back();
        snapshot.pending.incoming_transition = TrapVisit{snapshot.map_id, leg->actor->entity_id(), next_map,
            end.x, end.y, end, leg->arrival};
    }
    LOGF("[BakedNav] Library %d/%d toward %d/%d: %d steps, next map %d", snapshot.map_id,
        leg->actor->entity_id(), snapshot.goal.map_id, snapshot.goal.entity_id, path.step_count, next_map);
    return true;
}
