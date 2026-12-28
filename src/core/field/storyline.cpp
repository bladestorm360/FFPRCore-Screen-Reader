#include "ronka_routes.h"
#include "storyline.h"
#include "ff5_flight.h"
#include "baked_map.h"
#include "map_state.h"
#include <algorithm>
#include <span>

namespace field::storyline {
namespace {
using Id = ObjectiveId;
using Type = baked::ObjType;
using Kind = TargetKind;

constexpr Objective kMatoyaIntro{ObjectiveId::MeetMatoya, L"Meet Matoya", 12, {17, -1, -1},
                                TargetKind::Infer, baked::ObjType::Event};

constexpr Objective interact(Id id, std::wstring_view label, int map, int entity, Type type = Type::NPC)
{
    return {id, label, map, {entity, -1, -1}, Kind::Interact, type};
}

// Receipt order follows prerequisites and the recommended story order. Native
// victory/pickup continuations own each receipt; later optional progression
// (including out-of-order elemental bosses) is never inferred from its index.
struct Ff1Step {
    int receipt;
    Objective objective;
    std::optional<Objective> advice{};
};
constexpr std::array kFf1Journey{
    Ff1Step{16, interact(Id::Vampire, L"Defeat the vampire", 78, 54),
                interact(Id::EarthAdvice, L"Ask about the Cavern of Earth", 34, 67)},
    Ff1Step{17, interact(Id::StarRuby, L"Take the star ruby", 78, 22, Type::TreasureBox)},
    Ff1Step{18, interact(Id::GiveRuby, L"Give the star ruby to the giant", 81, 11),
                interact(Id::GiantAdvice, L"Ask what the giant likes to eat", 34, 66)},
    Ff1Step{19, interact(Id::EarthRod, L"Ask Sadda about the Earth Crystal", 40, 9)},
    Ff1Step{20, interact(Id::EarthSlab, L"Use the earth rod on the stone slab", 78, 52, Type::Entity)},
    Ff1Step{21, interact(Id::Lich, L"Defeat Lich", 80, 33, Type::AnimEntity)},
    Ff1Step{22, interact(Id::Canoe, L"Get the canoe from the Crescent Lake sages", 41, 57)},
    Ff1Step{23, interact(Id::Marilith, L"Defeat Marilith", 87, 33, Type::AnimEntity),
                interact(Id::FireAdvice, L"Ask the sage about the Fire Crystal", 41, 42)},
    Ff1Step{24, interact(Id::Levistone, L"Find the levistone in the Cavern of Ice", 91, 8, Type::AnimEntity),
                interact(Id::IceAdvice, L"Ask about the levistone", 41, 32)},
    Ff1Step{25, Objective{Id::Airship, L"Raise the airship from the desert", 1, {82, -1, -1}, Kind::Infer, Type::Event},
                interact(Id::AirshipAdvice, L"Ask the elf how to raise the airship", 22, 47)},
    Ff1Step{27, interact(Id::BuyFairy, L"Buy the bottled faerie from the caravan", 59, 8),
                interact(Id::CaravanAdvice, L"Ask where the caravan is camped", 52, 40)},
    Ff1Step{28, Objective{Id::ReleaseFairy, L"Bring the faerie back to Gaia", 60, {97, 96, 98}, Kind::Infer, Type::Event}},
    Ff1Step{29, interact(Id::Oxyale, L"Speak to the faerie at the spring", 60, 90)},
    Ff1Step{30, interact(Id::MeetMermaid, L"Speak to the woman by the submarine", 52, 67)},
    Ff1Step{31, interact(Id::RosettaStone, L"Find the Rosetta Stone in the Sunken Shrine", 103, 42, Type::TreasureBox)},
    Ff1Step{34, interact(Id::Kraken, L"Defeat Kraken", 96, 38, Type::AnimEntity)},
    Ff1Step{32, interact(Id::LearnLufenian, L"Bring the Rosetta Stone to Dr. Unne", 34, 126),
                interact(Id::RosettaAdvice, L"Ask the scholar about the Rosetta Stone", 52, 42)},
    Ff1Step{33, interact(Id::Chime, L"Get the chime in Lufenia", 70, 131)},
    Ff1Step{26, interact(Id::WarpCube, L"Get the warp cube from the robot", 104, 23),
                interact(Id::WarpAdvice, L"Ask the robot about the warp cube", 106, 20)},
    Ff1Step{35, interact(Id::Tiamat, L"Defeat Tiamat", 112, 3, Type::AnimEntity)},
    Ff1Step{36, interact(Id::EnterPast, L"Enter the Black Crystal time portal", 72, 39, Type::Warp),
                interact(Id::PastAdvice, L"Ask the bat about the Black Crystal", 72, 12)},
    Ff1Step{37, interact(Id::LuteSlab, L"Play the lute at the stone slab", 115, 9, Type::Entity)},
    Ff1Step{38, interact(Id::PastLich, L"Defeat Lich in the past", 116, 20, Type::AnimEntity)},
    Ff1Step{39, interact(Id::PastMarilith, L"Defeat Marilith in the past", 117, 52, Type::AnimEntity)},
    Ff1Step{40, interact(Id::PastKraken, L"Defeat Kraken in the past", 118, 69, Type::AnimEntity)},
    Ff1Step{41, interact(Id::PastTiamat, L"Defeat Tiamat in the past", 119, 14, Type::AnimEntity)},
    Ff1Step{42, interact(Id::Chaos, L"Face Chaos", 120, 6)},
};
}

std::optional<Objective> cornelia_objective(const CorneliaProgress& progress)
{
    if (progress.opening != 1 || !progress.audience || !progress.garland ||
        !progress.returned || !progress.lute || !progress.bridge || !progress.crossed) return {};
    const std::array receipts{*progress.audience, *progress.garland, *progress.returned,
                              *progress.lute, *progress.bridge, *progress.crossed};
    // Receipts are cumulative in this sequence. A gap is an unknown save
    // state, including a rescue that has yet to finish its return scene.
    if (!std::is_sorted(receipts.rbegin(), receipts.rend()) || receipts.front() > 1 || receipts.back() < 0)
        return {};
    if (progress.audience == 0)
        return Objective{ObjectiveId::Audience, L"Meet the King of Cornelia", 3, {14, -1, -1}, TargetKind::Interact, baked::ObjType::NPC};
    if (progress.garland == 0)
        return Objective{ObjectiveId::Garland, L"Rescue Princess Sarah", 72, {32, -1, -1}, TargetKind::Interact, baked::ObjType::NPC};
    if (progress.returned != 1) return {};
    if (progress.lute == 0)
        return Objective{ObjectiveId::Lute, L"Receive the Lute from Princess Sarah", 3, {7, -1, -1}, TargetKind::Interact, baked::ObjType::NPC};
    if (progress.bridge == 0)
        return Objective{ObjectiveId::LeaveCastle, L"Leave Cornelia Castle", 2, {45, 44, 46}, TargetKind::Transition, baked::ObjType::Event};
    if (progress.crossed == 0)
        return Objective{ObjectiveId::CrossBridge, L"Cross the new bridge", 1, {89, -1, -1}, TargetKind::Infer, baked::ObjType::Event};
    // Bikke's victory continuation awards the ship before recording receipt 9.
    if (progress.ship == 0)
        return Objective{ObjectiveId::GetShip, L"Get a ship from Bikke", 13, {38, -1, -1}, TargetKind::Interact, baked::ObjType::NPC};
    if (progress.ship != 1) return {};
    if (progress.crown == 0)
        return Objective{ObjectiveId::FindCrown, L"Find the crown in Marsh Cave", 75, {40, -1, -1}, TargetKind::Interact, baked::ObjType::TreasureBox};
    if (progress.crown != 1) return {};
    if (progress.eye == 0)
        return Objective{ObjectiveId::BringCrown, L"Bring the crown to the Western Keep", 33, {105, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    if (progress.eye != 1) return {};
    // Matoya's entrance scene must run before the eye handover group takes over.
    if (progress.tonic == 0 && progress.met_matoya == 0) return kMatoyaIntro;
    if (progress.met_matoya != 1) return {};
    if (progress.tonic == 0)
        return Objective{ObjectiveId::ReturnEye, L"Return Matoya's crystal eye", 12, {15, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    if (progress.tonic != 1) return {};
    if (progress.key == 0)
        return Objective{ObjectiveId::WakePrince, L"Take the jolt tonic to the elven prince", 32, {116, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    if (progress.key != 1) return {};
    if (progress.powder == 0)
        return Objective{ObjectiveId::GetPowder, L"Find the nitro powder in Cornelia Castle", 2, {10, -1, -1},
                         TargetKind::Interact, baked::ObjType::TreasureBox};
    if (progress.powder == 1 && progress.canal == 0)
        return Objective{ObjectiveId::OpenCanal, L"Bring the nitro powder to Nerrick", 21, {45, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    return {};
}

std::optional<Objective> cornelia_advice(ObjectiveId objective, const CorneliaProgress& progress)
{
    // The dancer changes advice with the native scenario flags. Use her only
    // during the stages where her own script delivers the advertised clue.
    const auto dancer = [](ObjectiveId id) {
        return Objective{id, L"Speak to the dancer in Cornelia", 4, {83, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    };
    switch (objective) {
    case ObjectiveId::CrossBridge: return dancer(ObjectiveId::BridgeAdvice);
    case ObjectiveId::GetShip: return dancer(ObjectiveId::ShipAdvice);
    case ObjectiveId::FindCrown:
    case ObjectiveId::BringCrown:
        if (progress.met_matoya == 0) return kMatoyaIntro;
        if (progress.met_matoya == 1) return dancer(ObjectiveId::CrownAdvice);
        return {};
    case ObjectiveId::ReturnEye: return dancer(ObjectiveId::EyeAdvice);
    case ObjectiveId::WakePrince: return dancer(ObjectiveId::PrinceAdvice);
    case ObjectiveId::GetPowder:
        return Objective{ObjectiveId::PowderAdvice, L"Ask the dwarf about nitro powder", 21, {1, -1, -1},
                         TargetKind::Interact, baked::ObjType::NPC};
    default: return {};
    }
}

Stage ff1_stage(const Ff1Receipts& scenario, int origin_map)
{
    if (scenario[42] == 1) return {{}, {}, true};
    if (scenario[15] != 1) {
        const CorneliaProgress early{scenario[0], scenario[1], scenario[2], scenario[3],
            scenario[5], scenario[6], scenario[7], scenario[9], scenario[10], scenario[11],
            scenario[8], scenario[12], scenario[13], scenario[14], scenario[15]};
        const auto objective = cornelia_objective(early);
        return {objective, objective ? cornelia_advice(objective->id, early) : std::nullopt};
    }
    for (const auto& step : kFf1Journey) {
        if (!scenario[step.receipt]) return {};
        if (scenario[step.receipt] == 1) continue;
        auto objective = step.objective;
        auto advice = step.advice;
        // The mermaid disappears after teaching the route. Subsequent trips
        // use the real barrel, including a return after leaving the shrine.
        if ((objective.id == Id::RosettaStone || objective.id == Id::Kraken) &&
            (origin_map < 96 || origin_map > 103))
            objective = interact(Id::BoardSubmarine, L"Board the submarine to the Sunken Shrine", 52, 64, Type::Warp);
        if (objective.id == Id::ReleaseFairy)
            advice = interact(Id::FairyAdvice, L"Ask who took the faerie", 60, 78);
        // Teleporting out of the past leaves receipt 36 set. The repeatable
        // portal has its own step trigger and no first-entry conversation.
        if (step.receipt >= 37 && (origin_map < 113 || origin_map > 120)) {
            objective = {Id::ReturnToPast, L"Return to the past through the time portal", 72, {64, -1, -1},
                         Kind::Transition, Type::Warp};
            advice = {};
        }
        return {objective, advice};
    }
    return {};
}

#include "storyline_ff2.inl"
#include "storyline_ff3.inl"
#include "storyline_ff4.inl"
#include "storyline_ff5.inl"
#include "storyline_ff6.inl"
#include "storyline_ff6_branches.inl"
#include "storyline_ff6_character_scenes.inl"

Objective Selection::resolve(const Objective& objective, const std::optional<Objective>& hint, bool cycle)
{
    const auto hint_id = hint ? std::optional{hint->id} : std::nullopt;
    if (stage != objective.id || advice != hint_id) {
        stage = objective.id;
        advice = hint_id;
        prefer_advice = true;
    }
    if (cycle && hint) prefer_advice = !prefer_advice;
    return prefer_advice && hint ? *hint : objective;
}

BranchSelection::Result BranchSelection::resolve(std::span<const Branch> branches, int direction)
{
    Result result;
    if (branches.empty()) return result;

    int selected = 0;
    for (const auto& branch : branches) {
        if (branch.stage.objective) {
            ++result.total;
            if (branch.id == id) selected = result.total;
        } else if (branch.id == id && id != BranchId::Campaign) {
            result.notice = branch.stage.complete ? L"Storyline destination complete" :
                                                   L"Destination is no longer available";
        }
    }
    if (!selected && id != BranchId::Campaign && result.notice.empty())
        result.notice = L"Destination is no longer available";
    if (!result.total) {
        id = BranchId::Campaign;
        return result;
    }

    // A branch removed by a native receipt refreshes at the default choice.
    // Forward and backward wrap across only the currently actionable choices.
    if (!selected) selected = 1;
    else if (direction > 0) selected = selected == result.total ? 1 : selected + 1;
    else if (direction < 0) selected = selected == 1 ? result.total : selected - 1;
    result.ordinal = selected;
    for (const auto& branch : branches) {
        if (!branch.stage.objective) continue;
        if (branch.id != BranchId::Campaign) ++result.branch_number;
        if (--selected == 0) {
            id = branch.id;
            result.branch = &branch;
            break;
        }
    }
    return result;
}

std::wstring_view selection_label_key(const Stage& selected, bool spoilers)
{
    if (!selected.objective)
        return selected.complete ? L"Storyline complete" : L"No Storyline objective available";
    if (spoilers) return selected.objective->label;
    return selected.advice && selected.advice->id == selected.objective->id ? L"Clue" : L"Main storyline";
}

std::vector<baked_nav::GuideTarget> contacts(const Objective& objective, int origin_map, Ff5RouteContext context)
{
    auto next = objective;
    const int ff3_receipt = static_cast<int>(objective.id) - static_cast<int>(Id::Ff3Scenario);
    if (origin_map == 143 && ((ff3_receipt >= 84 && ff3_receipt <= 105) || ff3_receipt == 351)) {
        // The helm transfers to the Invincible's actual parked world pose.
        // Interact here first, then plan from the native flight controller.
        next.map = 143;
        next.contacts = {0, -1, -1};
        next.kind = Kind::Interact;
        next.object_type = Type::Warp;
    }
    if (ff5_ronka_ascent(next.id, origin_map)) {
        // The native action is on the aircraft, wherever it was parked.
        // Capture binds this goal to the actual model, with no fixed tile.
        baked_nav::MapGoal aircraft;
        aircraft.map_id = origin_map;
        aircraft.transportation_id = kFf5RonkaAirship;
        aircraft.storyline = true;
        return {{std::move(aircraft), Kind::Spot, L"Board the airship."}};
    }
    // The first puzzle room has a native entry independent of its shelf
    // layout. A route from outside must reach that entry before attempting
    // any of the three objectives beyond the shelves.
    const bool library_approach = ff5_library_objective(next.id) && !ff5_local_guide(next.id, origin_map);
    if (library_approach) next.map = kLibraryFirstPuzzleRoom;
    // The roost is reached from the north patio via Krile's room. Route to
    // the native patio arrival before looking for Krile's live stance.
    constexpr int kBalExterior = 167;
    const bool bal_roost_approach = next.id == ff5_id(96) && origin_map != kBalExterior;
    if (bal_roost_approach) next.map = kBalExterior;
    if (const int pad = ff5_catapult_approach(next.id, origin_map); pad >= 0) {
        next.map = origin_map;
        next.contacts = {pad, -1, -1};
        next.kind = Kind::Infer;
        next.object_type = Type::TransportationEventAction;
    }
    if (next.id == ff5_id(79)) {
        // The Karnak entrance is a foot-only world event, while Cid is
        // one room later. Leave Walse first, then route to that native event.
        if (origin_map == 244) {
            next.map = 244;
            next.contacts = {2, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        } else if (origin_map == 1) {
            next.map = 1;
            next.contacts = {49, -1, -1};
            next.kind = Kind::Infer;
            next.object_type = Type::Event;
        }
    }
    if (next.id == ff5_id(83)) {
        // Any of these three meteorites can finish the native preparation
        // scene. Leave by its real exterior door to recapture the parked
        // craft on the world map before approaching the foot-only warp.
        int exit = -1;
        if (origin_map >= 244 && origin_map <= 246) { next.map = 244; exit = 2; }
        else if (origin_map >= 247 && origin_map <= 249) { next.map = 249; exit = 1; }
        else if (origin_map >= 307 && origin_map <= 309) { next.map = 307; exit = 1; }
        if (exit >= 0) {
            next.contacts = {exit, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
    }
    // The opened forest pit is the intended approach to the fallen moogle.
    // Inside the waterway the same objective still targets its discovery scene.
    if (next.id == ff5_id(91) && (origin_map < 325 || origin_map > 327)) {
        next.map = 324;
        next.contacts = {11, 12, -1};
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(100)) {
        // The north gate leaves Quelb on the Drakenvale side of the ridge.
        // Resolve the world entrance before considering the valley's internal falls.
        if (origin_map >= 161 && origin_map <= 166) {
            next.map = 161;
            next.contacts = {97, 88, 98};
            next.kind = Kind::Transition;
            next.object_type = Type::Warp;
        } else if (origin_map == 12) {
            next.map = 12;
            next.contacts = {41, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
        if (origin_map == 338 && next.map == 338) next.instruction = L"Examine the switch";
    }
    const bool returning_to_bal = next.id == ff5_id(101);
    const bool drakenvale_return = returning_to_bal && origin_map >= 330 && origin_map <= 342;
    const bool quelb_return = returning_to_bal && origin_map >= 161 && origin_map <= 166;
    if (drakenvale_return || quelb_return) {
        // After the battle, descend to the valley's world exit before
        // planning the walk to Bal. In Quelb the south gate leads to Bal.
        next.map = drakenvale_return ? 330 : 161;
        next.contacts = drakenvale_return ? std::array{22, 21, 23} : std::array{92, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(103) && origin_map == kBalExterior) {
        // The gate-side drake belongs to the earlier rescue. After Krile's
        // conversation the tower door starts the scene, or the patio's
        // active drake interaction starts the same continuation.
        next.map = kBalExterior;
        next.contacts = {261, -1, -1};
        next.kind = Kind::Interact;
        next.object_type = Type::Entity;
    }
    if (next.id == ff5_id(105) && origin_map == 12) {
        next.map = 12;
        next.contacts = {13, 103, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if ((next.id == ff5_id(108) || next.id == ff5_id(109)) && origin_map >= 348 && origin_map <= 352) {
        // Reach the native deck exit before asking for the live stance of
        // the actor placed there by the fleet scenes.
        next.map = 349;
        next.contacts = {1, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(117) && (origin_map == kFf5GalufSurface ||
        (origin_map >= 161 && origin_map <= 176) || (origin_map >= 328 && origin_map <= 342))) {
        // Return to the actual parked craft before looking for the underwater
        // cave. The planner binds the cell to the live or saved vehicle.
        next.map = kFf5GalufSurface;
        next.contacts = {-1, -1, -1};
        next.kind = Kind::Spot;
        next.authored_spawn = baked_route::Cell{1,0,0};
        next.transportation_id = kFf5GalufSubmarine;
    }
    if (next.id == ff5_id(117) && origin_map == kFf5GalufSeabed) {
        // From the submarine, the cave's underwater entrance is the native
        // handoff. Once inside, the original objective continues to Ghido.
        next.map = 18;
        next.contacts = {65, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(117) && (origin_map == 618 || origin_map == 369)) {
        next.map = 369;
        next.contacts = {2, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(118)) {
        if ((origin_map >= 369 && origin_map <= 375) || origin_map == 618) {
            // Ghido's room changes the shore approach; its return crossing
            // and the cave-mouth submarine interaction are both native.
            next.map = origin_map == 375 ? 375 : 618;
            next.contacts = {origin_map == 375 ? 5 : 63, -1, -1};
            next.kind = Kind::Infer;
            next.object_type = Type::Warp;
        } else if (origin_map == 18) {
            next.map = 18;
            next.contacts = {-1, -1, -1};
            next.kind = Kind::Spot;
            next.authored_spawn = kFf5MooreSurfacing;
        } else if (origin_map == 12) {
            next.map = 12;
            next.contacts = {52, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
    }
    if (next.id == ff5_id(119) && next.object_type == Type::Event && origin_map == 379) {
        next.map = 379;
        next.contacts = {10, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(119) && next.object_type == Type::Event && (origin_map == 380 || origin_map == 381)) {
        // The second tree's passage comes out in the burning forest, where
        // the same native scene has its own copy of the step contact.
        next.map = 381;
    }
    if (next.id == ff5_id(120) && next.map == 382 && origin_map == 381) {
        next.map = 381;
        next.contacts = {43, 44, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(124) && origin_map >= 393 && origin_map <= 396) {
        // Reach the south entry of the moving floor before asking its guide
        // to read the current layout and the bridge state.
        next.map = 397;
        next.contacts = {-1, -1, -1};
        next.kind = Kind::Spot;
        next.authored_spawn = baked_route::Cell{2,6,17};
    }
    if (next.id == ff5_id(131) && origin_map == 19) {
        next.map = 19;
        next.contacts = {50, -1, -1};
        next.kind = Kind::Transition;
    }
    if (next.id == ff5_id(129) && next.map == 73 && origin_map == 70) {
        next.map = 70;
        next.contacts = {64, 62, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(133) && origin_map == 19) {
        // Boko and the party on foot use separate native contacts on the
        // same tile. Each follows the route's actual transportation mask.
        next.map = 19;
        next.contacts = {700, 66, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if ((next.id == ff5_id(134) || next.id == ff5_id(138)) && origin_map != 409) {
        next.kind = Kind::Transition;
        if (next.id == ff5_id(134) && origin_map >= 272 && origin_map <= 274) {
            // The Library's exit script selects the new world at runtime.
            // Its default destination in the map data is the first world.
            next.map = 272;
            next.contacts = {24, -1, -1};
            next.object_type = Type::Warp;
        } else {
            next.map = 19;
            next.contacts = {next.id == ff5_id(134) ? 81 : 79, -1, -1};
            next.object_type = Type::GotoMap;
        }
    }
    if (next.id == ff5_id(136) && next.map == 19 && origin_map == 409) {
        // The eastern exit returns the party to the Library side of the
        // ridge. The quicksand scene is on the west side of the tree.
        next.map = 409;
        next.contacts = {6, 5, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(142) && origin_map == 427 && next.map == 442) {
        next.map = 427;
        next.contacts = {7, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(142) && next.map == 442) {
        if (origin_map == 428 || origin_map == 433) {
            next.map = origin_map;
            next.contacts = {3, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        } else if (origin_map >= 429 && origin_map <= 432 && origin_map != 430) {
            next.map = origin_map;
            next.contacts = {5, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::Warp;
        }
    }
    if (next.id >= ff5_id(143) && next.id <= kFf5RiftEntrance && origin_map >= 427 && origin_map <= 442) {
        if (origin_map >= 431) {
            // Reach the lever room from the deep half of the shrine first.
            // Only then can the player change its return vent.
            next.map = 430;
            next.contacts = {-1, -1, -1};
            next.kind = Kind::Spot;
            next.authored_spawn = baked_route::Cell{1,7,7};
        } else if (origin_map <= 429) {
            next.map = 427;
            next.contacts = {6, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
    }
    if (next.id == ff5_id(147) && origin_map == 19 && !context.retrieve_submarine) {
        next.map = 19;
        next.contacts = {-1, -1, -1};
        next.kind = Kind::Spot;
        next.authored_spawn = kFf5TrenchDive;
    } else if (next.id == ff5_id(147) && origin_map == 29) {
        next.map = 29;
        next.contacts = {76, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    } else if (next.id == ff5_id(147) && origin_map == 624) {
        next.map = 624;
        next.contacts = {2, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(148) && origin_map >= 462 && origin_map <= 464) {
        next.contacts = {4, -1, -1};
        next.map = origin_map;
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    } else if (next.id == ff5_id(148) && origin_map == 465 && context.trench_passage_open == 0) {
        // The first ordinary corridor control removes the two collision
        // actors separating the entrance from the onward staircase.
        next.contacts = {14, -1, -1};
        next.map = 465;
        next.kind = Kind::Interact;
        next.object_type = Type::Entity;
    } else if (next.id == ff5_id(148) && origin_map >= 463 && origin_map < 473) {
        next.map = 473;
        next.contacts = {-1, -1, -1};
        next.kind = Kind::Spot;
        next.authored_spawn = baked_route::Cell{2,3,11};
    }
    if (next.id == ff5_id(149) || next.id == kFf5RiftEntrance) {
        if (origin_map == 474 || origin_map == 473) {
            next.map = origin_map;
            next.contacts = {3, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        } else if (origin_map >= 462 && origin_map <= 469) {
            constexpr std::array exits{2, 2, 2, 7, 3, 10, 9, 2};
            next.map = origin_map;
            next.contacts = {exits[origin_map - 462], -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        } else if (origin_map == 472 || origin_map == 624) {
            next.map = 624;
            next.contacts = {63, -1, -1};
            next.kind = Kind::Infer;
            next.object_type = Type::Warp;
        } else if (next.id == ff5_id(149) && origin_map == 29) {
            next.map = 29;
            next.contacts = {75, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::Warp;
        } else if (next.id == ff5_id(149) && (origin_map == 620 || origin_map == 475)) {
            next.map = 475;
            next.contacts = {2, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
    }
    if (next.id == ff5_id(150) && next.map != 476 && origin_map >= 476 && origin_map <= 478) {
        next.map = origin_map;
        next.contacts = origin_map == 476 ? std::array{6, -1, -1} :
                        origin_map == 477 ? std::array{3, 5, -1} : std::array{7, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = origin_map == 478 ? Type::Warp : Type::GotoMap;
    } else if (next.id == ff5_id(150) && origin_map == 483 && next.map == 484) {
        next.map = 483;
        next.contacts = {22, 23, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == kFf5RiftEntrance || next.id == ff5_id(147)) {
        // Both purposes can start after the Istory tablet. Leave by the
        // same native exit, then recover the vessel through the seabed cave.
        if (origin_map == 484 || origin_map == 620) {
            next.map = origin_map;
            next.contacts = {origin_map == 484 ? 12 : 63, -1, -1};
            next.kind = Kind::Infer;
            next.object_type = Type::Warp;
        } else if (origin_map == 475 || (origin_map == 19 && context.retrieve_submarine)) {
            next.map = origin_map;
            next.contacts = {origin_map == 475 ? 4 : 708, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        } else if (next.id == kFf5RiftEntrance && origin_map == 29) {
            next.map = 29;
            next.contacts = {-1, -1, -1};
            next.kind = Kind::Spot;
            next.authored_spawn = kFf5IstorySurfacing;
        }
    }
    if (next.id == ff5_id(156) && origin_map == 525) {
        next.map = 525;
        next.contacts = {154, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(156) && (origin_map == 526 || origin_map == 531)) {
        next.map = origin_map;
        next.contacts = {origin_map == 526 ? 5 : 6, -1, -1};
        next.kind = Kind::Interact;
        next.object_type = Type::Entity;
    }
    if (next.id == ff5_id(156) && origin_map >= 527 && origin_map <= 530) {
        // The lower path ends at a manual ascent, so the graph cannot
        // shortcut it on the way to the forest. Use the real foot arrivals.
        constexpr std::array entries{baked_route::Cell{1,10,4}, baked_route::Cell{0,9,3},
                                     baked_route::Cell{1,10,19}, baked_route::Cell{1,4,8}};
        next.map = origin_map + 1;
        next.contacts = {-1, -1, -1};
        next.kind = Kind::Spot;
        next.authored_spawn = entries[origin_map - 527];
    }
    if (next.id == ff5_id(156) && origin_map == 543) {
        const bool battle_pending = next.map == 543;
        next.map = 543;
        if (context.rift_tree_hidden == false) {
            next.contacts = {13, -1, -1};
            next.kind = Kind::Interact;
            next.object_type = Type::Entity;
        } else if (battle_pending) {
            if (context.rift_tree_hidden == true) {
                next.contacts = {21, -1, -1};
                next.kind = Kind::Infer;
                next.object_type = Type::Event;
            }
        } else {
            next.contacts = {3, -1, -1};
            next.kind = Kind::Transition;
            next.object_type = Type::GotoMap;
        }
    }
    if (next.id == ff5_id(157) && origin_map == 551) {
        next.map = 551;
        next.contacts = {25, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::Warp;
    }
    if (next.id == ff5_id(158) && (origin_map == 560 || origin_map == 553)) {
        next.map = origin_map;
        next.contacts = origin_map == 560 ? std::array{10, 9, -1} : std::array{5, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(159) && origin_map == 563) {
        next.map = 563;
        next.contacts = {5, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (next.id == ff5_id(159) && (origin_map == 564 || origin_map == 652)) {
        // The royal corridor's north door lands on the alternate roof copy.
        next.map = 652;
    }
    // The fortress airship uses a scripted dismount at the door. Route to
    // that step contact first. Once inside, normal foot routing takes over.
    if ((next.id == ff5_id(73) || next.id == ff5_id(74)) && origin_map == 299) {
        next.map = 299;
        next.contacts = {80, -1, -1};
        next.kind = Kind::Infer;
        next.object_type = Type::Event;
    }
    // The upper stair maze leads to the second copy of the lower floors.
    // On the regular lower floors, prefer the King on that copy if reachable.
    const bool ronka_interior = (next.id == ff5_id(73) || next.id == ff5_id(74)) &&
        ((origin_map >= 300 && origin_map <= 305) || origin_map == 633 ||
         origin_map == 639 || origin_map == 640 || origin_map == 646 || origin_map == 647);
    const bool ronka_regular_lower = ronka_interior && (origin_map == 304 || origin_map == 305);
    if (ronka_interior && !ronka_regular_lower) next.map = 647;
    // The acquired ship lives on the Overworld. Plan the first leg to the
    // actual town exit so the next request can use the live docked vessel.
    if (objective.id == ObjectiveId::FindCrown && origin_map == 13) {
        next.map = 13;
        next.contacts = {5, -1, -1};
        next.kind = TargetKind::Transition;
        next.object_type = baked::ObjType::GotoMap;
    }
    const bool ff1_tower_approach = objective.id == Id::Tiamat && origin_map > 0 && origin_map != 112;
    const bool ff1_tower_inside = ff1_tower_approach && origin_map >= 105 && origin_map < 112;
    if (ff1_tower_approach) {
        // Replan at each real PointIn. Projecting the entire climb from the
        // world can lose the native tower encounter and subsequent warps.
        next.map = ff1_tower_inside ? origin_map + 1 : 105;
    }
    // The Giant's scripted Moon trip is reversible. Preserve the finale's
    // saved receipt and temporarily route to the surface cabin's crystal.
    const int ff4_receipt = static_cast<int>(objective.id) - static_cast<int>(Id::Ff4Scenario);
    // Devil's Road places the party on the portal volume in Baron. Continue
    // through its town door instead of taking the portal back to the world.
    const bool ff4_baronside_road = ff4_receipt == 31 && origin_map == 29;
    // Route through the reviewed flying mount and the actual world entrance.
    // Once inside, the same saved objective resumes at its native contact.
    const bool ff4_magnetic_approach = (origin_map == 1 || origin_map == 160) &&
        (ff4_receipt == 100 || ff4_receipt == 97 || ff4_receipt == 36 || ff4_receipt == 98);
    if (ff4_magnetic_approach) {
        next.map = 1;
        next.contacts = {63,-1,-1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    const bool ff4_magnetic_departure = (ff4_receipt == 37 || ff4_receipt == 38) &&
        origin_map >= 192 && origin_map <= 201;
    if (ff4_magnetic_departure) {
        // Leave through the cavern's native mouth before looking for
        // transportation out of the separate world pocket.
        next.map = 192;
        next.contacts = {3,-1,-1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    if (ff4_receipt == 51 && origin_map == 1) {
        // The native shore entrance lets world routing prove the Enterprise
        // pickup, hovercraft landing, and final on-foot step before the cave.
        next.map = 1;
        next.contacts = {68, -1, -1};
        next.kind = Kind::Transition;
        next.object_type = Type::GotoMap;
    }
    const bool on_moon = origin_map == 3 || (origin_map >= 152 && origin_map <= 154) ||
                         origin_map == 161 || (origin_map >= 291 && origin_map <= 317);
    if ((ff4_receipt == 69 || ff4_receipt == 70) && origin_map > 0 && !on_moon) {
        next = kFf4MoonCrystal.target;
        if (origin_map == next.map) next.instruction = next.label;
    }
    std::vector<baked_nav::GuideTarget> targets;
    const auto* map = baked::submap_by_map_id(next.map);
    if (!map) return targets;
    const auto& objects = baked::grids(*map).objects;
    if (library_approach || bal_roost_approach || ff1_tower_approach) {
        const int arrival_point = bal_roost_approach ? 7 : 1;
        const baked::Object* entry = nullptr;
        for (const auto& object : objects) {
            if (object.type != Type::PointIn || object.a != arrival_point) continue;
            if (entry) return targets;
            entry = &object;
        }
        if (!entry) return targets;
        next.kind = Kind::Spot;
        next.contacts = {-1, -1, -1};
        next.authored_spawn = baked_route::Cell{entry->layer, entry->tx, entry->ty};
    }
    if ((next.kind == Kind::Spot || next.kind == Kind::GroundSpot) && next.contacts[0] < 0 && next.authored_spawn) {
        baked_nav::MapGoal goal;
        goal.map_id = next.map;
        goal.cell = *next.authored_spawn;
        goal.allow_world_transit = !ff1_tower_inside;
        goal.storyline = true;
        // Umaro's approach uses the street entrance to the northern mines.
        // Preserve the target while the local planner proves the town exits.
        if (next.id == ff6_id(398) && next.map == 18) goal.entry_point = 1;
        if (next.transportation_id > 0) {
            // Bind to the observed craft on its owning map. From an interior,
            // the authored spawn identifies the onward world for the exit leg.
            if (origin_map == next.map || (next.map == kFf5GalufSurface && next.transportation_id == kFf5GalufSubmarine))
                goal.transportation_id = next.transportation_id;
            else goal.cells = {goal.cell};
        }
        targets.push_back({std::move(goal), next.kind, std::wstring(next.instruction)});
        return targets;
    }
    const bool semitt_sergeant = next.id == static_cast<Id>(static_cast<int>(Id::Ff2Scenario) + 12);
    const auto append_contacts = [&](int map_id,const baked::Submap& floor) {
        const auto& floor_objects = baked::grids(floor).objects;
        // The same regrouping scene is available from any of the six
        // characters who are outside the active party. The current room's
        // observed actors determine which approaches are available.
        static constexpr std::array zozo_regrouping{26, 27, 28, 29, 30, 44};
        const bool regrouping = next.id == ff6_id(155);
        const std::span<const int> entities = regrouping ? std::span<const int>(zozo_regrouping) :
            std::span<const int>(next.contacts);
        for (const int entity : entities) {
            if (entity < 0) continue;
            const auto match = std::find_if(floor_objects.begin(), floor_objects.end(), [entity, &next, semitt_sergeant](const auto& object) {
                if (object.entity_id() != entity || object.type != next.object_type) return false;
                // The post-rescue initializer loads this Sergeant. A staging
                // copy has the same type, name and ID on the lower layer.
                return !semitt_sergeant || baked::str(object.group) == L"ev_e_0014";
            });
            if (match == floor_objects.end()) continue;
            baked_nav::MapGoal goal;
            goal.map_id = map_id;
            goal.cell = next.authored_spawn.value_or(baked_route::Cell{floor.world ? 1 : match->layer, match->tx, match->ty});
            goal.entity_id = entity;
            goal.raw_name = baked::object_identifier(*match);
            goal.examine = next.kind == Kind::Interact && next.id >= Id::Vampire;
            goal.allow_world_transit = !ronka_interior && !drakenvale_return && !quelb_return &&
                !ff4_baronside_road && !ff4_magnetic_departure;
            goal.storyline = true;
            // The two guards in the hideout depend on their own room locals.
            // Narshe's guard trigger spans the road inside the south entrance.
            // Retain the contact while the cross-map leg goes to its entrance.
            if (next.id == ff6_id(101) || next.id == ff6_id(66)) goal.entry_point = 1;
            if (next.id == ff6_id(46)) goal.entry_point = 5;
            // Vector's guard and crate actors depend on current-room locals.
            // Take the front entrance before the local guide reads them.
            if (next.id == ff6_id(142) || next.id == ff6_id(523) || regrouping) goal.entry_point = 1;
            if (next.id == ff6_id(183) || next.id == ff6_id(186)) goal.entry_point = 1;
            if (next.id == ff6_id(217)) goal.entry_point = 1;
            if (next.id == ff6_id(198) && goal.cell == baked_route::Cell{1,32,11}) {
                // Only the north- and west-facing branches advance the scene.
                goal.cells = {{1,32,12}, {1,33,11}};
            }
            if (next.id == ff6_id(69)) {
                // From the mines, the bridge reaches Arvis's rear door on
                // Ground. The other door is on an isolated Upper walkway.
                goal.entry_point = 2;
                goal.allow_world_transit = false;
            }
            if (next.id >= ff5_id(143) && next.id <= ff5_id(145) &&
                ((origin_map >= 443 && origin_map <= 461) || (origin_map >= 648 && origin_map <= 651))) {
                // Tower routes stay on their verified interior travel graph.
                goal.allow_world_transit = false;
                goal.avoid_other_events = true;
                goal.allow_scripted_crossings = true;
            }
            // These native step contacts overlap other layers or scenery.
            // Preserve the event's exact stand-on tile for both route legs.
            if (next.object_type == Type::Event &&
                (next.id == Id::CrossBridge || next.id == ff5_id(121) || next.id == ff5_id(123) ||
                 next.id == ff5_id(124) || next.id == ff5_id(125) ||
                 next.id == ff6_id(255) || next.id == ff6_id(257) ||
                 next.id == ff6_id(258) || next.id == ff6_id(276) ||
                  next.id == ff6_id(281) || next.id == ff6_id(353))) goal.cells = {goal.cell};
            if (next.label == kBanquet && in_range(origin_map, 165, 179) &&
                (next.map != 165 || next.id != ff6_id(258))) {
                // Use the verified palace-interior crossing policy.
                goal.allow_world_transit = false;
                goal.examine = false;
                goal.avoid_other_events = true;
                goal.allow_scripted_crossings = true;
            }
            targets.push_back({std::move(goal), next.kind, std::wstring(next.instruction)});
        }
    };
    append_contacts(next.map,*map);
    if (next.id == kFf5ForkTower && origin_map == 19 && context.recover_shrine_airship) {
        // A player who already landed by Fork Tower can walk straight in.
        // Recover a parked airship when the planner cannot finish the approach.
        baked_nav::MapGoal aircraft;
        aircraft.map_id = origin_map;
        aircraft.storyline = true;
        aircraft.transportation_id = 7;
        targets.push_back({std::move(aircraft), Kind::Spot, {}});
    }
    if (ronka_regular_lower && next.id == ff5_id(73)) {
        if (const auto* alternate = baked::submap_by_map_id(647)) append_contacts(647,*alternate);
    }
    return targets;
}
}
