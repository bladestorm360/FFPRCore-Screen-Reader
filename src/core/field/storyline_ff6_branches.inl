namespace {
constexpr std::wstring_view kFindTerra = L"Find Terra in Mobliz";
constexpr std::wstring_view kFindCyan = L"Find Cyan on Mt. Zozo";
constexpr auto kRescueRelm = ff6_event(373, L"Reach the injured traveler in the Cave on the Veldt", 492, 4);
constexpr std::array kTerraFirstVisit{
    ff6_event(316, kFindTerra, 207, 57, 58),
    ff6_event(317, kFindTerra, 212, 46),
    ff6_contact(318, kFindTerra, 212, 66),
    ff6_event(319, kFindTerra, 212, 44),
    ff6_event(320, kFindTerra, 212, 43)
};
constexpr std::array kCyanReunion{
    ff6_contact(357, kFindCyan, 278, 14),
    ff6_contact(358, kFindCyan, 278, 15, Type::AnimEntity),
    ff6_contact(359, kFindCyan, 274, 69),
    ff6_contact(361, kFindCyan, 383, 100),
    ff6_contact(362, kFindCyan, 383, 104, Type::Entity),
    ff6_event(365, kFindCyan, 474, 16)
};
constexpr auto kFindMog = ff6_contact(393, L"Find Mog in the Narshe mines", 319, 18);
constexpr std::wstring_view kFindYeti = L"Enter the Yeti's Cave";
constexpr baked_route::Cell kNarsheSouthEntry{1,38,61};
constexpr baked_route::Cell kNarsheMineBridge{2,27,8};
constexpr auto kSaveSabin = ff6_event(309, L"Help with the rescue in Tzen", 201, 54, 55);
constexpr auto kFindGau = Objective{ff6_id(370), L"Find Gau on the Veldt", 2, {-1, -1, -1},
    Kind::GroundSpot, Type::PointIn, baked_route::Cell{1,217,84},
    L"Leave one slot open and win a battle on the Veldt."};
constexpr auto kEnterZoneEater = Objective{ff6_id(410), L"Enter Zone Eater's Belly", 2, {-1, -1, -1},
    Kind::GroundSpot, Type::PointIn, baked_route::Cell{1,237,50},
    L"Let the Zone Eater swallow the whole party."};
constexpr auto kEnterPhoenix = Objective{ff6_id(408), L"Fly to Phoenix Cave", 2, {158,159,160},
    Kind::Infer, Type::TransportationEventAction};

Stage ff6_mog_reunion(int map)
{
    if (map == 319) return {kFindMog.target};
    // Plan to each native arrival so the router can certify the transfer and
    // Autowalk can resume after the field becomes ready on the next map.
    if (map == 318) return {ff6_spot(393, kFindMog.target.label, 319, {1,30,24}).target};
    if (in_range(map, 317, 322) || in_range(map, 637, 639))
        return {ff6_spot(393, kFindMog.target.label, 318, {1,19,37}).target};
    if (in_range(map, 3, 20) || in_range(map, 323, 327) || in_range(map, 632, 636))
        return {ff6_spot(393, kFindMog.target.label, 637, {1,48,60}).target};
    return {ff6_spot(393, kFindMog.target.label, 3, kNarsheSouthEntry).target};
}

Stage ff6_yeti_reunion(const Ff6Receipts& scenario, int map, bool active_mog)
{
    constexpr std::wstring_view bring_mog = L"Bring Mog in the active party before talking to the yeti.";
    const auto stage = [&](Objective target, bool local_guide = false) {
        return Stage{target, {}, false, local_guide, active_mog ? std::wstring_view{} : bring_mog};
    };
    if (map == 20 || in_range(map, 493, 496)) {
        return stage(scenario[395] == 0 ? ff6_event(395, kFindYeti, 20, 1).target :
            ff6_contact(398, kFindYeti, 20, 26, Type::Event).target, true);
    }
    // The western mine's bridge exit and the northern cliff entrances use
    // different layers and arrival points. Replan at the native handoffs.
    if (map == 19) return stage(ff6_spot(398, kFindYeti, 20, {1,35,30}).target);
    if (map == 18 || in_range(map, 323, 327) || in_range(map, 632, 636))
        return stage(ff6_spot(398, kFindYeti, 19, {1,19,39}).target);
    if (in_range(map, 3, 17)) return stage(ff6_spot(398, kFindYeti, 18, {1,26,51}).target);
    if (in_range(map, 317, 322) || in_range(map, 637, 639))
        return stage(ff6_spot(398, kFindYeti, 3, kNarsheMineBridge).target);
    return stage(ff6_spot(398, kFindYeti, 3, kNarsheSouthEntry).target);
}

Stage ff6_veldt_rescue(const Ff6Receipts& scenario, int completion)
{
    if (scenario[371] == 0) return {ff6_event(completion, kRescueRelm.target.label, 488, 1).target};
    if (scenario[533] == 0)
        return {ff6_contact(completion, kRescueRelm.target.label, 491, 21, Type::Entity).target};
    if (scenario[371] == 1 && scenario[533] == 1)
        return {ff6_event(completion, kRescueRelm.target.label, 492, 4).target};
    return {};
}

Stage ff6_terra_reunion(const Ff6Receipts& scenario, int map)
{
    if (scenario[320] == 0) {
        auto stage = ff6_next(scenario, kTerraFirstVisit);
        stage.local_guide = scenario[353] == 1 && in_range(map, 207, 213);
        return stage;
    }
    // Terra's final visit is enabled by the Falcon's actual ready receipt.
    if (scenario[353] == 0) return ff6_stage(scenario, map);
    return {ff6_spot(356, kFindTerra, 207, {1,30,19}).target, {}, false,
            in_range(map, 207, 213)};
}

Stage ff6_relm_reunion(const Ff6Receipts& scenario, int map, const map_state::Ff6ReunionState& state)
{
    if (scenario[298] == 0 && scenario[378] == 0) {
        if (scenario[373] == 0) return ff6_veldt_rescue(scenario, 373);
        if (scenario[373] != 1) return {};
        // The rescue's native inn return sets area-local 1. Leaving Thamasa
        // really clears the bank before the innkeeper can report the departure.
        if (state.area_one == 1 && in_range(map, 305, 311))
            return {ff6_spot(378, L"Leave Thamasa and return", 2, {1,251,231}).target};
        return {ff6_contact(378, L"Speak to the innkeeper in Thamasa", 305, 46).target};
    }
    if (scenario[298] != 1 && scenario[378] != 1) return {};
    const auto entrance = scenario[379] == 0 ? ff6_event(391, L"Enter Owzer's Mansion", 442, 19).target :
        ff6_spot(391, L"Enter Owzer's Mansion", 442, {1,25,27}).target;
    return {entrance, {}, false, in_range(map, 442, 446)};
}
}

std::vector<Branch> ff6_branches(const Ff6Receipts& scenario, int map,
                                 const map_state::Ff6ReunionState& state)
{
    if (map == 584 && scenario[0] == 1 && scenario[50] == 1 && scenario[136] == 0 && scenario[297] == 0) {
        // The three actors are visible choices in this room. Keep their names
        // readable in either spoiler setting and retire each on its own receipt.
        std::vector<Branch> choices;
        choices.reserve(3);
        const auto add_choice = [&](BranchId id, const Objective& objective, int receipt) {
            Stage stage;
            if (scenario[receipt] == 0) stage.objective = objective;
            stage.complete = scenario[receipt] == 1;
            choices.push_back({id, objective.label, stage, true});
        };
        add_choice(BranchId::LockeScenario, kLockeChoice.target, 64);
        add_choice(BranchId::BanonScenario, kBanonChoice.target, 69);
        add_choice(BranchId::SabinScenario, kSabinChoice.target, 135);
        return choices;
    }
    if (scenario[297] != 1 || scenario[306] != 1) return {};
    const auto campaign = ff6_stage(scenario, map);
    std::vector<Branch> branches{{BranchId::Campaign, {}, campaign}};
    if (campaign.complete) {
        branches.push_back({BranchId::KefkasTower, L"MSG_MAP_NAME_46", campaign});
        return branches;
    }
    const bool falcon = scenario[353] == 1;
    const auto add = [&](BranchId id, std::wstring_view name, int receipt, bool available, const auto& next) {
        Stage stage;
        if (scenario[receipt] == 1) stage.complete = true;
        else if (scenario[receipt] == 0 && available) stage = next();
        branches.push_back({id, name, stage});
    };
    add(BranchId::Sabin, L"MSG_CHAR_NAME_06", 312, true, [&] {
        if (map == 201 || map == 433 || map == 434) return Stage{kSaveSabin.target, {}, false, true};
        if (scenario[309] == 0) return Stage{kSaveSabin.target};
        if (scenario[310] == 0) return Stage{ff6_event(310, kSaveSabin.target.label, 201, 52).target};
        if (scenario[311] == 1)
            return Stage{ff6_contact(312, kSaveSabin.target.label, 433, 0, Type::GotoMap, Kind::Transition).target};
        return Stage{ff6_contact(311, kSaveSabin.target.label, 434, 9).target};
    });
    add(BranchId::Terra, L"MSG_CHAR_NAME_01", 356, true, [&] { return ff6_terra_reunion(scenario, map); });
    add(BranchId::Cyan, L"MSG_CHAR_NAME_03", 365, falcon, [&] {
        auto stage = ff6_next(scenario, kCyanReunion);
        if (!stage.objective) return stage;
        if (stage.objective->id == ff6_id(358)) {
            if (scenario[529] == 1) {
                stage.objective = ff6_contact(358, kFindCyan, 278, 14).target;
                stage.objective->instruction = L"Choose the first option.";
            } else {
                stage.objective->instruction = L"Choose the first option to read the letter, then the first option to deliver the reply.";
            }
        }
        if (stage.objective->map >= 383) {
            // The bird's pose and the rusted door use the local Zozo guide.
            // From elsewhere, reach the real town entrance before using it.
            if (in_range(map, 383, 395) || in_range(map, 469, 475)) stage.local_guide = true;
            else stage.objective = ff6_spot(361, kFindCyan, 383, {1,61,44}).target;
        }
        return stage;
    });
    add(BranchId::Gau, L"MSG_CHAR_NAME_12", 370, falcon, [&] {
        if (!state.active_members) return Stage{};
        return Stage{kFindGau, {}, false, false, *state.active_members >= 4 ?
            L"Leave one slot open in the active party." : L""};
    });
    add(BranchId::Shadow, L"MSG_CHAR_NAME_04", 375, falcon && scenario[298] == 1, [&] {
        if (scenario[372] == 0) return ff6_veldt_rescue(scenario, 372);
        if (scenario[372] != 1 || !state.has_ichigeki) return Stage{};
        if (state.has_ichigeki == false && state.ichigeki_chest_open == false)
            return Stage{ff6_contact(375, L"Find the required wager", 491, 9, Type::TreasureBox).target};
        auto target = ff6_contact(375, L"Enter the Coliseum", 279, 14).target;
        target.instruction = L"Wager Ichigeki and win the battle.";
        return Stage{target, {}, false, false, state.has_ichigeki == false ?
            L"Put Ichigeki in the item bag before wagering it." : L""};
    });
    add(BranchId::Relm, L"MSG_CHAR_NAME_09", 391, falcon, [&] { return ff6_relm_reunion(scenario, map, state); });
    add(BranchId::Strago, L"MSG_CHAR_NAME_08", 392, falcon, [&] {
        if (scenario[391] == 0) return ff6_relm_reunion(scenario, map, state);
        if (scenario[391] != 1 || !state.relm_active) return Stage{};
        return Stage{ff6_event(392, L"Find Strago at the Cultists' Tower", 476, 25, 26, 27).target, {},
                     false, false, state.relm_active == false ? L"Bring Relm in the active party." : L""};
    });
    add(BranchId::Mog, L"MSG_CHAR_NAME_11", 393, falcon, [&] { return ff6_mog_reunion(map); });
    add(BranchId::Umaro, L"MSG_CHAR_NAME_14", 398, falcon, [&] {
        if (scenario[393] == 0) return ff6_mog_reunion(map);
        if (scenario[393] != 1 || !state.mog_active) return Stage{};
        return ff6_yeti_reunion(scenario, map, *state.mog_active);
    });
    add(BranchId::Gogo, L"MSG_CHAR_NAME_13", 410, falcon, [&] {
        if (in_range(map, 500, 507))
            return Stage{ff6_contact(410, L"Find Gogo in Zone Eater's Belly", 507, 1).target, {}, false, true};
        return Stage{kEnterZoneEater};
    });
    add(BranchId::Locke, L"MSG_CHAR_NAME_02", 408, falcon, [&] {
        if (in_range(map, 497, 499))
            return Stage{ff6_event(408, L"Find Locke in Phoenix Cave", 499, 50).target, {}, false, true};
        return Stage{kEnterPhoenix};
    });
    add(BranchId::KefkasTower, L"MSG_MAP_NAME_46", 591, falcon, [&] { return campaign; });
    return branches;
}
