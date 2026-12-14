// Contact order follows the three world epochs. Once the native plot moves
// the party to a later world, an earlier world's missed advice is obsolete.
namespace {
struct Ff5Step {
    int receipt;
    Objective target;
    int skip_after = -1;
};
constexpr Id ff5_id(int flag) { return static_cast<Id>(static_cast<int>(Id::Ff5Scenario) + flag); }
constexpr int kLibraryFirstPuzzleRoom = 275;
constexpr int kLibraryLastRoom = 283;
constexpr int kRonkaCannonRevealed = 256 + 16;
constexpr int kMoogleLeftHouse = 256 + 36;
constexpr int kDrakenvalePassageOpened = 256 + 101;
constexpr int kFleetDeckEnemyDefeated = 256 + 35;
constexpr int kBarrierTowerGalufSpokenTo = 256 + 138;
constexpr int kForestMoogleArrived = 256 + 83;
constexpr int kForestRefugeHelped = 256 + 84;
constexpr int kGilgameshChestOpened = 256 + 81;
constexpr bool ff5_library_objective(Id id) { return id >= ff5_id(48) && id <= ff5_id(50); }

int ff5_catapult_approach(Id id, int map)
{
    // The initial visit comes through Gohn. Later objectives in the Catapult
    // use the aircraft-only event on the active world map.
    if (map == 1 && (id == ff5_id(67) || id == ff5_id(70) || id == ff5_id(76))) return 163;
    if (map == 19 && id == ff5_id(146)) return 122;
    return -1;
}

constexpr Ff5Step ff5_contact(int flag, std::wstring_view label, int map, int entity,
                             Type type = Type::NPC, Kind kind = Kind::Interact, int skip_after = -1)
{
    return {flag, {ff5_id(flag), label, map, {entity, -1, -1}, kind, type}, skip_after};
}
constexpr Ff5Step ff5_event(int flag, std::wstring_view label, int map, int entity, int skip_after = -1)
{
    return ff5_contact(flag, label, map, entity, Type::Event, Kind::Infer, skip_after);
}
constexpr Ff5Step ff5_warp(int flag, std::wstring_view label, int map, int entity, Kind kind = Kind::Infer)
{
    return ff5_contact(flag, label, map, entity, Type::Warp, kind);
}
constexpr Ff5Step ff5_spot(int flag, std::wstring_view label, int map, baked_route::Cell cell)
{
    return {flag, {ff5_id(flag), label, map, {-1, -1, -1}, Kind::Spot, Type::PointIn, cell}};
}
constexpr Ff5Step kBoko{4, {ff5_id(4), L"Return to Boko", 189, {12,-1,-1}, Kind::Interact,
                              Type::NPC, baked_route::Cell{1,16,21}}};
constexpr std::array kFirstWorld{
    ff5_event(1, L"Approach the Tycoon meteorite", 189, 11),
    ff5_event(2, L"Rescue Lenna from the goblins", 189, 8),
    ff5_contact(3, L"Find Galuf at the meteorite", 189, 15),
    kBoko,
    ff5_warp(5, L"Ride Boko into the Western Valley", 1, 17),
    ff5_event(417, L"Jump the gaps with Boko", 577, 15, 6),
    ff5_event(418, L"Defeat the first goblin group", 577, 13, 6),
    ff5_event(419, L"Defeat the second goblin group", 577, 14, 6),
    ff5_warp(6, L"Leave the valley with Lenna and Galuf", 577, 24),
    ff5_warp(7, L"Enter the cave to the Pirates' Hideout", 191, 8),
    ff5_event(8, L"Find the hidden switch in the cave", 193, 8),
    ff5_event(9, L"Follow the ship through the cave", 194, 7),
    ff5_event(10, L"Enter the Pirates' Hideout", 195, 24, 12),
    ff5_contact(12, L"Board the pirates' ship", 198, 23, Type::Entity),
    ff5_event(14, L"Speak to the guards at the Wind Shrine", 202, 19),
    ff5_contact(15, L"Defeat Wing Raptor", 205, 17, Type::AnimEntity),
    ff5_event(16, L"Reach the Wind Crystal", 209, 6),
    ff5_event(20, L"Find Zok's house in Tule", 30, 64, 21),
    ff5_event(21, L"Get the canal key from Zok", 39, 14),
    ff5_warp(22, L"Return to the ship at Tule", 30, 58),
    ff5_contact(24, L"Open Torna Canal and face Karlabos", 210, 4, Type::Entity),
    ff5_event(25, L"Continue into the Ship Graveyard", 210, 3),
    ff5_event(26, L"Cross the flooded passage", 213, 7, 29),
    ff5_event(27, L"Rest aboard the wrecked ship", 220, 9, 29),
    ff5_contact(28, L"Open the passage through the wrecks", 211, 17, Type::Entity),
    ff5_contact(29, L"Defeat Siren in the Ship Graveyard", 211, 109, Type::Entity),
    ff5_contact(30, L"Ask about Walse in Carwen", 40, 88, Type::NPC, Kind::Interact, 32),
    ff5_contact(31, L"Ask about the wind drake in Carwen", 47, 6, Type::NPC, Kind::Interact, 32),
    ff5_event(32, L"Defeat Magissa and Forza on North Mountain", 232, 1),
    ff5_warp(33, L"Help the wind drake on North Mountain", 233, 1),
    ff5_warp(37, L"Speak to the king of Walse", 55, 20),
    ff5_event(38, L"Defeat Garula at the Water Crystal", 243, 19),
    ff5_contact(423, L"Take the Berserker shard", 243, 30, Type::AnimEntity, Kind::Interact, 39),
    ff5_contact(424, L"Take the Red Mage shard", 243, 31, Type::AnimEntity, Kind::Interact, 39),
    ff5_contact(425, L"Take the Summoner shard", 243, 32, Type::AnimEntity, Kind::Interact, 39),
    ff5_contact(426, L"Take the Time Mage shard", 243, 33, Type::AnimEntity, Kind::Interact, 39),
    ff5_contact(427, L"Take the Mystic Knight shard", 243, 22, Type::AnimEntity, Kind::Interact, 39),
    // The optional conversation has its own receipt. The meteorite can
    // transfer the party to Karnak without it, so that arrival retires it.
    ff5_contact(39, L"Speak to the wounded king of Walse", 57, 7, Type::NPC, Kind::Interact, 40),
    ff5_warp(40, L"Use the Walse meteorite to reach Karnak", 246, 2),
    ff5_contact(41, L"Visit the weapon shop in Karnak", 88, 20),
    ff5_contact(42, L"Speak to Cid in the Karnak jail", 101, 2),
    ff5_event(43, L"Approach Karnak Castle", 95, 99, 44),
    ff5_warp(44, L"Enter the Fire-Powered Ship with Cid", 250, 28),
    ff5_event(45, L"Defeat Liquid Flame", 271, 1),
    ff5_event(46, L"Approach the Fire Crystal", 104, 21),
    ff5_contact(245, L"Fight through the Karnak courtyard", 95, 29, Type::Event, Kind::Spot, 47),
    ff5_warp(47, L"Escape Karnak Castle before the explosion", 95, 55, Kind::Transition),
    ff5_contact(48, L"Obtain Ifrit in the Library of the Ancients", 279, 4, Type::Entity),
    ff5_event(49, L"Defeat Byblos at the library", 283, 7),
    ff5_contact(50, L"Speak to Mid at the library", 283, 1),
    ff5_event(51, L"Find Cid in the Karnak pub", 92, 33),
    ff5_event(52, L"Have Cid and Mid repair the ship", 250, 8),
    ff5_contact(53, L"Board the repaired Fire-Powered Ship", 250, 27),
    ff5_event(54, L"Approach the harbor in Crescent", 123, 209),
    ff5_event(55, L"Investigate the sinking ship in Crescent", 123, 44),
    // The Lix conversations are optional. The forest approach reveals the
    // chocobo, and speaking to it records the mount in the world continuation.
    // Entering the Library without the bird can retire both forest contacts.
    ff5_event(415, L"Meet the black chocobo in the forest", 129, 96, 58),
    ff5_contact(364, L"Speak to the black chocobo", 129, 111, Type::NPC, Kind::Interact, 58),
    ff5_event(58, L"Return to the library.", 1, 32),
    ff5_event(59, L"Defeat the Sandworm and cross the desert", 286, 65),
    ff5_event(60, L"Enter Gohn", 287, 5),
    ff5_warp(61, L"Follow King Tycoon through Gohn", 287, 10),
    ff5_event(62, L"Reach the warp device beneath Gohn", 289, 8),
    ff5_contact(63, L"Use the control at the Catapult entrance", 292, 11, Type::Entity),
    ff5_event(64, L"Find the airship in the Catapult", 295, 8),
    ff5_contact(65, L"Use the airship to leave the Catapult", 298, 5),
    ff5_event(66, L"Approach the rising Ronka Ruins", 1, 132),
    ff5_event(67, L"Ask Cid and Mid about reaching Ronka", 296, 45),
    ff5_event(68, L"Return to the Tycoon meteorite with Galuf", 189, 7),
    ff5_contact(69, L"Collect the adamantite", 190, 4, Type::AnimEntity),
    ff5_event(70, L"Bring adamantite to Cid and Mid", 296, 22),
    ff5_spot(71, L"Raise the airship to Ronka's altitude", 1, {1,62,158}),
    // Each battle removes its own step trigger. The last victory starts a
    // separate scene that enables the cannon's actual step trigger.
    ff5_event(268, L"Defeat the Ronka launchers", 299, 75, 72),
    ff5_event(269, L"Defeat the Ronka launchers", 299, 76, 72),
    ff5_event(270, L"Defeat the Ronka launchers", 299, 77, 72),
    ff5_event(271, L"Defeat the Ronka launchers", 299, 78, 72),
    ff5_event(72, L"Defeat the Soul Cannon", 299, 79),
    ff5_contact(73, L"Reach King Tycoon in the Ronka Ruins", 305, 1),
    ff5_event(74, L"Enter the Earth Crystal chamber", 305, ronka_routes::kCrystalEntrance, 76),
    // The airship spawned outside Gohn runs the party scene on its first
    // ordinary landing. The scene restores the craft accepted at Catapult.
    Ff5Step{75, {ff5_id(75), L"Land the airship", 1, {-1, -1, -1}, Kind::Spot,
                 Type::PointIn, baked_route::Cell{}, {}, kFf5PostRonkaAirship}, 76},
    ff5_contact(76, L"Read Cid's note at the Catapult", 293, 32, Type::Entity),
    ff5_event(77, L"Meet Cid at the Tycoon meteorite", 189, 27),
    ff5_contact(78, L"Visit the Walse meteorite with Cid", 244, 5),
    ff5_contact(79, L"Meet Cid and Mid at the Karnak meteorite", 249, 5),
    ff5_contact(80, L"Clear the monster from the Karnak meteorite", 247, 11, Type::Entity),
    ff5_contact(81, L"Meet Cid and Mid at the last meteorite", 307, 26),
    ff5_event(82, L"Clear the last meteorite", 309, 3),
    ff5_event(83, L"Follow Galuf to the second world", 1, 138)
};
constexpr std::array kSecondWorld{
    ff5_spot(84, L"Use a tent or cottage on the island", 12, {1,206,110}),
    ff5_event(85, L"Rescue the party from Exdeath's prison", 316, 24),
    ff5_event(86, L"Fight through the Big Bridge", 320, 8),
    ff5_event(87, L"Defeat Gilgamesh on the Big Bridge", 322, 8),
    ff5_event(88, L"Cross the rest of the Big Bridge", 320, 2),
    ff5_contact(89, L"Find the inn in Regole", 146, 6, Type::NPC, Kind::Interact, 90),
    ff5_contact(90, L"Follow the moogle in the forest", 324, 3),
    ff5_event(91, L"Reach the fallen moogle", 325, 43),
    ff5_event(92, L"Rescue the moogle", 325, 44),
    ff5_event(93, L"Enter the Moogle Village", 136, 11, 94),
    ff5_contact(94, L"Speak to the rescued moogle", 136, 29),
    ff5_contact(95, L"Meet Krile in the Moogle Village", 136, 37),
    ff5_contact(96, L"Ask Krile about the wind drake", 167, 161),
    ff5_contact(97, L"Ask the Bal guards to open the gate", 167, 172),
    ff5_warp(98, L"Enter Quelb on the way to Drakenvale", 12, 17),
    ff5_event(99, L"Speak to Kelger in Quelb", 165, 1),
    ff5_event(100, L"Defeat the dragon grass and collect it", 342, 1),
    ff5_event(101, L"Return to the closed gates of Bal", 167, 187),
    ff5_event(102, L"Visit Krile in the castle", 175, 53),
    ff5_contact(103, L"Heal and board the wind drake", 176, 7, Type::GotoMap, Kind::Transition),
    ff5_event(104, L"Fly to the island where Ghido lives", 12, 66),
    // The fleet accepts the drake when the party flies there directly.
    ff5_contact(105, L"Speak to the guards at Castle Surgate", 153, 16, Type::Entity, Kind::Interact, 106),
    ff5_contact(106, L"Land the wind drake on Xezat's fleet", 12, 71, Type::TransportationEventAction, Kind::Infer),
    ff5_event(107, L"Rest below deck on Xezat's ship", 351, 1),
    ff5_contact(108, L"Meet Xezat on deck during the attack", 347, 1),
    ff5_contact(109, L"Defeat Gilgamesh on Xezat's ship", 347, 34),
    ff5_contact(110, L"Take Xezat's submarine", 604, 8),
    ff5_contact(112, L"Follow Xezat into the Barrier Tower", 353, 10),
    ff5_event(113, L"Take the Whisperweed at the Barrier Tower", 354, 11),
    ff5_event(114, L"Defeat the guardian at the Barrier Tower", 362, 11),
    ff5_contact(115, L"Destroy the barrier generator", 367, 10, Type::Entity),
    ff5_warp(116, L"Escape the Barrier Tower", 353, 16),
    ff5_event(117, L"Meet Ghido and receive the Guardian Branch", 375, 1),
    ff5_event(118, L"Enter the Great Forest of Moore", 377, 45),
    ff5_event(119, L"Reach the burning part of the forest", 377, 41),
    ff5_event(120, L"Reach the Guardian Tree", 383, 19),
    ff5_event(121, L"Confront Exdeath inside the Guardian Tree", 384, 8),
    ff5_contact(122, L"Speak to Krile after the battle", 384, 9),
    ff5_event(123, L"Return to Castle Exdeath", 319, 1),
    ff5_event(124, L"Face Gilgamesh in Castle Exdeath", 403, 12),
    ff5_event(125, L"Defeat Exdeath in his castle", 406, 1)
};
constexpr auto kForkSetup = ff5_warp(143, L"Split the party at Fork Tower", 443, 1, Kind::Spot);
constexpr std::array kMergedWorld{
    ff5_contact(127, L"Speak to Krile in Tycoon", 70, 166),
    ff5_warp(129, L"Leave Tycoon Castle with Krile", 70, 168),
    ff5_warp(130, L"Find Boko near the Pirates' Hideout", 191, 14),
    ff5_warp(131, L"Cross the western valley with Boko", 407, 2),
    ff5_warp(132, L"Escape the pit with Faris", 408, 20),
    ff5_event(133, L"Meet Ghido beneath the merged world", 630, 10),
    ff5_event(134, L"Find the Guardian Tree in the merged world", 409, 16),
    ff5_contact(136, L"Open the Pyramid of Moore", 410, 17, Type::Entity),
    ff5_contact(137, L"Retrieve the first tablet in the Pyramid", 426, 3, Type::Entity),
    ff5_warp(138, L"Rescue Lenna at the Guardian Tree", 409, 18),
    // The first boarding of ship 17 runs the Void montage and restores the
    // airship. Its final scene opens the actual Rift contact group.
    Ff5Step{139, {ff5_id(139), L"Board the ship to recover the airship", 19, {-1, -1, -1},
                  Kind::Spot, Type::PointIn, baked_route::Cell{1,87,105}, {}, 17}},
    ff5_event(141, L"Enter the Island Shrine", 427, 1),
    ff5_contact(142, L"Retrieve the second tablet in the Island Shrine", 442, 1, Type::Entity),
    kForkSetup,
    // The final staircase reaches the handoff on the upper map variant.
    ff5_warp(144, L"Climb the left tower", 649, 1, Kind::Spot),
    ff5_contact(145, L"Claim Holy and Flare at the same time", 452, 1, Type::Entity),
    ff5_event(146, L"Have Cid upgrade the airship at the Catapult", 292, 12),
    ff5_event(147, L"Enter the Great Sea Trench", 462, 7),
    ff5_contact(148, L"Retrieve the third tablet in the Great Sea Trench", 474, 1, Type::Entity),
    ff5_event(149, L"Enter Istory Falls", 476, 1),
    ff5_contact(150, L"Retrieve the fourth tablet at Istory Falls", 484, 4, Type::Entity),
    ff5_warp(153, L"Fly into the Interdimensional Rift", 19, 112, Kind::AirshipTransition)
};
constexpr std::array kRift{
    ff5_event(154, L"Proceed through the Rift desert", 525, 10),
    ff5_contact(156, L"Examine the book and defeat Apanda", 551, 27, Type::Entity),
    ff5_contact(157, L"Defeat Catastrophe in the Rift castle", 560, 40),
    Ff5Step{158, {ff5_id(158), L"Defeat Halicarnassus", 563, {9, 1, -1}, Kind::Infer, Type::Event}},
    ff5_event(159, L"Defeat Twintania", 553, 39),
    ff5_event(161, L"Face Exdeath and Neo Exdeath", 569, 3)
};

bool follows_merged_branch(BranchId branch, int receipt)
{
    switch (branch) {
    case BranchId::Pyramid: return receipt <= 137;
    case BranchId::RescueLenna: return receipt <= 138;
    case BranchId::RecoverAirship: return receipt <= 139;
    case BranchId::IslandShrine: return receipt <= 142;
    case BranchId::ForkTower: return receipt <= 145;
    case BranchId::RescueCid: return receipt <= 146;
    case BranchId::GreatSeaTrench: return receipt <= 148;
    case BranchId::IstoryFalls: return receipt <= 150 && receipt != 147 && receipt != 148;
    case BranchId::Rift: return receipt <= 139 || receipt == 153;
    default: return true;
    }
}
}

static Stage ff5_stage_for(const Ff5Receipts& scenario, int origin_map, BranchId branch)
{
    if (scenario[161] == 1) return {{}, {}, true};
    if (scenario[0] != 1 || !scenario[83] || !scenario[125] || !scenario[153]) return {};
    std::span<const Ff5Step> journey = kFirstWorld;
    if (scenario[153] == 1 && (branch == BranchId::Campaign || branch == BranchId::Rift)) journey = kRift;
    else if (scenario[125] == 1) journey = kMergedWorld;
    else if (scenario[83] == 1) journey = kSecondWorld;
    // The split parties have to clear the tower before either can leave it.
    const bool split_inside_tower = scenario[143] == 1 && scenario[145] == 0 &&
        ((origin_map >= 443 && origin_map <= 461) || (origin_map >= 648 && origin_map <= 651));
    for (const auto& step : journey) {
        if (journey.data() == kMergedWorld.data() && !follows_merged_branch(branch, step.receipt) &&
            !(split_inside_tower && step.receipt >= 144 && step.receipt <= 145)) continue;
        if (step.skip_after >= 0 && scenario[step.skip_after] == 1) continue;
        if (!scenario[step.receipt]) return {};
        if (scenario[step.receipt] == 1) continue;
        if (step.receipt == 72 && scenario[kRonkaCannonRevealed] != 1) return {};
        if (step.receipt == 100 && scenario[kDrakenvalePassageOpened] != 1) {
            // The cave switch opens the cliff passage. Its cutscene owns the
            // return to the cave and only then records that the way is open.
            if (!scenario[kDrakenvalePassageOpened]) return {};
            return {ff5_contact(100, L"Open the passage in Drakenvale", 338, 6, Type::Entity).target};
        }
        if (step.receipt == 95) {
            // The moogle is staged off-map until the party steps outside its house.
            // After the appearance scene, its scripted doorway placement takes over.
            if (!scenario[kMoogleLeftHouse]) return {};
            auto target = step.target;
            if (scenario[kMoogleLeftHouse] == 0) {
                target.contacts = {67, 66, 68};
                target.kind = Kind::Infer;
                target.object_type = Type::Event;
            } else {
                target.authored_spawn = baked_route::Cell{0,34,15};
            }
            return {target};
        }
        if (step.receipt == 109 && scenario[kFleetDeckEnemyDefeated] != 1) {
            // The first encounter occupies the deck's single-tile gangway.
            // Its native victory continuation clears it before the next fight.
            if (!scenario[kFleetDeckEnemyDefeated]) return {};
            return {ff5_contact(109, L"Clear the way across the deck", 347, 27).target};
        }
        if (step.receipt == 116) {
            if (!scenario[kBarrierTowerGalufSpokenTo]) return {};
            // The roof escape leaves Galuf as an interactable NPC on the sea
            // floor. Only his conversation enables the submarine step event.
            if (scenario[kBarrierTowerGalufSpokenTo] == 0)
                return {ff5_contact(116, L"Speak to Galuf on the sea floor", 353, 8).target};
        }
        if (step.receipt == 119) {
            // These are ordinary interactions. Their native receipts open
            // different passages, so the fire marker is actionable only after both.
            if (!scenario[kForestFirstTreeOpened] || !scenario[kForestSecondTreeOpened]) return {};
            const bool first = scenario[kForestFirstTreeOpened] == 0;
            if (first || scenario[kForestSecondTreeOpened] == 0) {
                auto target = step.target;
                target.map = first ? 377 : 379;
                target.contacts = {first ? 60 : 17, -1, -1};
                target.kind = Kind::Interact;
                target.object_type = Type::Entity;
                target.instruction = L"Examine the switch";
                return {target};
            }
        }
        if (step.receipt == 120 && !scenario[kForestMoogleArrived]) return {};
        if (step.receipt == 120 && scenario[kForestMoogleArrived] == 0) {
            // Any of these native step contacts calls the rescue scene. Its
            // receipt reveals the separate entrance to the moogle refuge.
            auto target = step.target;
            target.map = 381;
            target.contacts = {104, 105, 102};
            return {target};
        }
        if (step.receipt == 120 && !scenario[kForestRefugeHelped]) return {};
        if (step.receipt == 120 && scenario[kForestRefugeHelped] == 0) {
            // The moogle has opened the refuge but still blocks the north
            // door. Its conversation records that the party can leave.
            return {ff5_contact(120, step.target.label, 382, 10, Type::NPC).target};
        }
        if (step.receipt == 124 && !scenario[kGilgameshChestOpened]) return {};
        if (step.receipt == 124 && scenario[kGilgameshChestOpened] == 0) {
            // The room enables its Gilgamesh contact after the empty chest.
            return {ff5_contact(124, step.target.label, 403, 15, Type::Entity).target};
        }
        if (step.receipt == 127 && scenario[126] == 0) {
            // The courtyard door starts Tycoon's welcome. The native scene
            // places the party upstairs and enables Krile's courtyard contact.
            return {ff5_warp(127, step.target.label, 70, 167, Kind::Transition).target};
        }
        if (step.receipt == 129 && scenario[128] == 0) {
            // After the courtyard conversation, the upstairs departure
            // script starts the overnight scene before the gate opens.
            return {ff5_warp(129, step.target.label, 73, 34, Kind::Transition).target};
        }
        if (step.receipt == 132) {
            // Faris's rescue begins on the approach and then plays several
            // distinct step events around the rope. Each native receipt
            // enables its successor, including the final escape warp.
            constexpr std::array<int, 4> gates{341, 342, 343, 344};
            constexpr std::array<int, 4> events{65, 21, 18, 19};
            for (size_t i = 0; i < gates.size(); ++i) {
                if (!scenario[gates[i]]) return {};
                if (scenario[gates[i]] == 0) return {ff5_event(132, step.target.label, 408, events[i]).target};
            }
        }
        if (step.receipt == 136 && scenario[135] == 0) {
            return {ff5_event(136, step.target.label, 19, 200).target};
        }
        if (step.receipt == 142 && scenario[240] == 0) {
            // The doorway has a separate native opening scene after the
            // guardian battle. The tablet remains behind that doorway.
            return {ff5_event(142, step.target.label, 427, 10).target};
        }
        if (step.receipt == 142 && origin_map == 430) {
            // Only the first lever on and the second off selects the vent
            // to the branch with a staircase toward the tablet.
            if (scenario[167] == 0 || scenario[168] == 1)
                return {ff5_contact(142, step.target.label, 430, scenario[167] == 0 ? 14 : 1, Type::Entity).target};
            if (scenario[167] == 1 && scenario[168] == 0)
                return {ff5_warp(142, step.target.label, 430, 15, Kind::Transition).target};
            return {};
        }
        if (step.receipt >= 143 && step.receipt <= 153 && origin_map == 430) {
            // With both levers off, the return vent drops the party near the
            // Shrine entrance. Address each ordinary lever in its native state.
            if (!scenario[167] || !scenario[168]) return {};
            if (scenario[167] == 1 || scenario[168] == 1)
                return {ff5_contact(step.receipt, step.target.label, 430, scenario[167] == 1 ? 14 : 1, Type::Entity).target};
            return {ff5_spot(step.receipt, step.target.label, 429, {1,10,10}).target};
        }
        if (step.receipt == 144 && origin_map == 443 && scenario[237] == 0) {
            // Only the player chooses the side. Either ordinary Event can
            // be selected and approached through the normal Pathfinder.
            return {kForkSetup.target, {}, false, false, L"Choose Left or Right in Events."};
        }
        if (step.receipt == 145 && origin_map != 452) {
            // The right spell starts the native sequence that returns
            // control to the left party beside its own spell.
            return {ff5_contact(145, step.target.label, 461, 1, Type::Entity).target};
        }
        if (step.receipt == 156 && scenario[413] == 0) {
            // Calofisteri blocks the only onward exit from the Rift forest.
            // The first interaction reveals a separate step-on battle.
            return {ff5_contact(156, L"Defeat Calofisteri", 543, 13, Type::Entity).target};
        }
        if (step.receipt == 150 && scenario[293] == 0) {
            // After the gargoyles, the separate tablet scene opens the
            // entrance barrier and moves the party into the first cavern.
            return {ff5_event(150, step.target.label, 476, 70).target};
        }
        if (step.receipt == 150 && scenario[404] == 0) {
            // The third spike-room control alone opens the tablet route.
            return {ff5_contact(150, step.target.label, 483, 20, Type::Entity).target};
        }
        if (step.receipt == 161 && scenario[160] == 0) {
            // Gilgamesh stands on the next portal. His encounter enables
            // that same tile as a crossing to the rest of the final area.
            return {ff5_contact(161, step.target.label, 565, 8, Type::NPC).target};
        }
        return {step.target};
    }
    return {};
}

Stage ff5_stage(const Ff5Receipts& scenario, int origin_map)
{
    return ff5_stage_for(scenario, origin_map, BranchId::Campaign);
}

std::vector<Branch> ff5_branches(const Ff5Receipts& scenario, int origin_map)
{
    if (scenario[125] != 1 || scenario[133] != 1) return {};
    // The tablet detours after recovering the airship are optional for the
    // finale. Use the native Rift path as the main selectable storyline.
    std::vector<Branch> branches{{BranchId::Campaign, {}, ff5_stage_for(scenario, origin_map, BranchId::Rift)}};
    if (scenario[161] == 1) return branches;
    const auto add = [&](BranchId id, std::wstring_view name_key, int receipt, bool available) {
        Stage stage;
        if (scenario[receipt] == 1) stage.complete = true;
        else if (scenario[receipt] == 0 && available) stage = ff5_stage_for(scenario, origin_map, id);
        branches.push_back({id, name_key, stage});
    };
    add(BranchId::Pyramid, L"MSG_MAP_NAME_67", 137, true);
    add(BranchId::RescueLenna, L"Rescue Lenna at the Guardian Tree", 138, scenario[137] == 1);
    add(BranchId::RecoverAirship, L"Board the ship to recover the airship", 139, scenario[138] == 1);
    const bool airship_restored = scenario[139] == 1;
    add(BranchId::IslandShrine, L"MSG_MAP_NAME_64", 142, airship_restored);
    add(BranchId::ForkTower, L"MSG_MAP_NAME_68", 145, airship_restored);
    // Entering the Catapult after Fork Tower starts the rescue and upgrade
    // as one native scene chain. The final surface return writes 146.
    add(BranchId::RescueCid, L"Rescue Cid and upgrade the airship", 146, airship_restored);
    add(BranchId::GreatSeaTrench, L"MSG_MAP_NAME_48", 148, airship_restored);
    add(BranchId::IstoryFalls, L"MSG_MAP_NAME_71", 150, airship_restored);
    for (auto& branch : branches) {
        if (branch.stage.objective)
            branch.stage.local_guide = ff5_local_guide(branch.stage.objective->id, origin_map);
    }
    return branches;
}

bool ff5_ronka_ascent(ObjectiveId objective, int origin_map)
{
    // Returning from the exterior retains the battle receipts. Up script 221
    // can re-enter the exterior until the party leaves this part of the story.
    return origin_map == 1 &&
        ((objective >= ff5_id(71) && objective <= ff5_id(74)) ||
         (objective >= ff5_id(268) && objective <= ff5_id(271)));
}

bool ff5_local_guide(ObjectiveId objective, int origin_map)
{
    if (ff5_library_objective(objective))
        return origin_map >= kLibraryFirstPuzzleRoom && origin_map <= kLibraryLastRoom;
    // The existing guides own the native puzzle state. Each returns to
    // ordinary Storyline directions after its final playable exit.
    if (objective == ff5_id(117)) return origin_map >= 370 && origin_map <= 372;
    if (objective == ff5_id(124)) return origin_map >= 397 && origin_map <= 401;
    if (objective == ff5_id(137)) return origin_map >= 410 && origin_map <= 426;
    if (objective == ff5_id(148)) return origin_map == 473 || origin_map == 474;
    return false;
}
