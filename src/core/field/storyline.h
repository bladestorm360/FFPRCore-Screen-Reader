#pragma once

#include "baked_nav.h"
#include "baked_map.h"
#include <array>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace field::map_state { struct Ff6ReunionState; }

namespace field::storyline {
// Native tree-opening receipts shared by Storyline and forest chest routing.
inline constexpr int kForestFirstTreeOpened = 256 + 181;
inline constexpr int kForestSecondTreeOpened = 256 + 182;

// Persistent native receipts for the opening FF1 quests. The route origin is
// unnecessary until planning movement to the selected objective's contacts.
struct CorneliaProgress {
    std::optional<int> opening, audience, garland, returned, lute, bridge, crossed, ship, crown, eye;
    std::optional<int> met_matoya, tonic, key, powder, canal;
};

enum class ObjectiveId {
    Audience, Garland, Lute, LeaveCastle, CrossBridge, GetShip, FindCrown, BringCrown,
    MeetMatoya, ReturnEye, WakePrince, GetPowder, OpenCanal,
    BridgeAdvice, ShipAdvice, CrownAdvice, EyeAdvice, PrinceAdvice, PowderAdvice,
    Vampire, StarRuby, GiveRuby, EarthRod, EarthSlab, Lich, Canoe, Marilith, Levistone,
    Airship, BuyFairy, ReleaseFairy, Oxyale, MeetMermaid, BoardSubmarine, RosettaStone,
    Kraken, LearnLufenian, Chime, WarpCube, Tiamat, EnterPast, ReturnToPast, LuteSlab,
    PastLich, PastMarilith, PastKraken, PastTiamat, Chaos,
    EarthAdvice, GiantAdvice, FireAdvice, IceAdvice, AirshipAdvice,
    CaravanAdvice, FairyAdvice, RosettaAdvice, WarpAdvice, PastAdvice,
    Ff2Scenario = 100, Ff2Keyword = 300, Ff2Advice = 400,
    Ff3Scenario = 500, Ff3EyeRecovery = 900,
    Ff3KazusAdvice, Ff3TozusAdvice, Ff3GutscoAdvice, Ff3GoldorAdvice, Ff3DalgAdvice,
    Ff4Scenario = 1000, Ff5Scenario = 1400, Ff6Scenario = 1900
};
struct Objective {
    ObjectiveId id;
    std::wstring_view label;
    int map;
    std::array<int, 3> contacts;
    TargetKind kind;
    baked::ObjType object_type;
    std::optional<baked_route::Cell> authored_spawn{};
    std::wstring_view instruction{};
    int transportation_id = 0;
    bool operator==(const Objective&) const = default;
};

std::optional<Objective> cornelia_objective(const CorneliaProgress& progress);
std::optional<Objective> cornelia_advice(ObjectiveId objective, const CorneliaProgress& progress);

using Ff1Receipts = std::array<std::optional<int>, 43>;
struct Stage {
    std::optional<Objective> objective, advice;
    bool complete = false;
    bool local_guide = false;
    std::wstring_view instruction{};
};

// Each branch keeps its identity through different native contacts, including
// prerequisites that several branches share. Campaign is the existing default.
enum class BranchId {
    Campaign, Pyramid, IslandShrine, GreatSeaTrench, IstoryFalls, Rift,
    Sabin, Terra, Cyan, Gau, Shadow, Relm, Strago, Mog, Umaro, Gogo, Locke, KefkasTower,
    RescueLenna, RecoverAirship, ForkTower, RescueCid,
    LockeScenario, BanonScenario, SabinScenario,
    FigaroBrothers, DuncansWife, LockeMemories, LockeBasement, ShadowDreams,
    DuncanTraining, GauCottage, ThamasaVisit, CyanDream, CyanFamilyMemoryOne, CyanFamilyMemoryTwo,
    StragoAndGungho, AncientCastleDiary, ShadowAtCabin, HireShadowKohlingen
};
struct Branch {
    BranchId id;
    std::wstring_view name_key; // native message ID or mod text key
    Stage stage;
    bool public_name = false;
};
Stage ff1_stage(const Ff1Receipts& scenario, int origin_map);
using Ff2Receipts = std::array<std::optional<int>, 101>;
inline constexpr int kFirstFf2Keyword = 917;
using Ff2Keywords = std::array<std::optional<bool>, 15>;
Stage ff2_stage(const Ff2Receipts& scenario, const Ff2Keywords& learned);
// The Crystal Tower mirror uses native ScenarioFlag2 slot 95.
using Ff3Receipts = std::array<std::optional<int>, 352>;
Stage ff3_stage(const Ff3Receipts& scenario, int origin_map = 0,
                std::optional<int> unei_joined = {});
// Tower of Babel's Lugae lock records slot 17 in ScenarioFlag2.
using Ff4Receipts = std::array<std::optional<int>, 279>;
Stage ff4_stage(const Ff4Receipts& scenario);
// The Forest of Moore's second tree opens on ScenarioFlag2 slot 182.
using Ff5Receipts = std::array<std::optional<int>, 439>;
// Paired seabed and surface tile on the navigable sea west of Moore.
inline constexpr baked_route::Cell kFf5MooreSurfacing{1,26,116};
inline constexpr int kFf5GalufSurface = 12, kFf5GalufSeabed = 18, kFf5GalufSubmarine = 8;
inline constexpr baked_route::Cell kFf5TrenchDive{1,232,168};
inline constexpr baked_route::Cell kFf5IstorySurfacing{1,57,66};
inline constexpr auto kFf5RiftEntrance = static_cast<ObjectiveId>(static_cast<int>(ObjectiveId::Ff5Scenario) + 153);
inline constexpr auto kFf5ForkTower = static_cast<ObjectiveId>(static_cast<int>(ObjectiveId::Ff5Scenario) + 143);
inline constexpr auto kFf5TrenchEntrance = static_cast<ObjectiveId>(static_cast<int>(ObjectiveId::Ff5Scenario) + 147);
Stage ff5_stage(const Ff5Receipts& scenario, int origin_map = 0);
std::vector<Branch> ff5_branches(const Ff5Receipts& scenario, int origin_map);
bool ff5_local_guide(ObjectiveId objective, int origin_map);
bool ff5_ronka_ascent(ObjectiveId objective, int origin_map);
using Ff6Receipts = std::array<std::optional<int>, 592>;
Stage ff6_stage(const Ff6Receipts& scenario, int origin_map, std::optional<bool> has_dried_meat = {},
                std::optional<int> returners_escort_local = {});
std::vector<Branch> ff6_branches(const Ff6Receipts& scenario, int origin_map,
                                 const map_state::Ff6ReunionState& state);
std::vector<Branch> ff6_character_scenes(const Ff6Receipts& scenario, int origin_map,
                                          const map_state::Ff6ReunionState& state);

// The saved receipts select the quest. The player's browse selection can skip
// advice without inventing a completion flag for an ordinary conversation.
struct Selection {
    std::optional<ObjectiveId> stage, advice;
    bool prefer_advice = true;
    Objective resolve(const Objective& objective, const std::optional<Objective>& hint, bool cycle);
};

// Completed and currently unavailable branches remain in the snapshot so a
// formerly selected branch can report why it left the playable choices.
struct BranchSelection {
    BranchId id = BranchId::Campaign;
    struct Result {
        const Branch* branch = nullptr;
        int ordinal = 0;
        int total = 0;
        int branch_number = 0;
        std::wstring_view notice{};
    };
    Result resolve(std::span<const Branch> branches, int direction = 0);
};

// The field caller has already applied Selection to the stage's objective.
std::wstring_view selection_label_key(const Stage& selected, bool spoilers);

// Copy exact baked contacts from their owning map. The caller must supply a
// ready immutable map catalog and let the router check current state/movement.
struct Ff5RouteContext {
    bool retrieve_submarine = false;
    bool recover_shrine_airship = false;
    std::optional<bool> rift_tree_hidden;
    std::optional<int> trench_passage_open;
};
std::vector<baked_nav::GuideTarget> contacts(const Objective& objective, int origin_map, Ff5RouteContext context = {});
}
