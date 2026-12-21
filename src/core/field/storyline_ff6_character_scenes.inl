namespace {

constexpr std::wstring_view kFigaroBrothers = L"Edgar and Sabin at Figaro Castle";
constexpr std::wstring_view kLockeMemories = L"Locke's memories in Kohlingen";
constexpr std::wstring_view kLockeBasement = L"Locke at the herbalist's house";
constexpr std::wstring_view kDomaDream = L"Rest with Cyan at Doma Castle";
constexpr std::wstring_view kRestFirstOption = L"Choose the first option to rest.";

Stage figaro_brothers_scene(const Ff6Receipts& scenario, const map_state::Ff6ReunionState& state)
{
    if (scenario[138] != 1 || state.edgar_active != true) return {};
    const bool ruin = scenario[297] == 1;
    // Sabin temporarily leaves the active party at the north 1F exit.
    // After that scene the bedroom's alternate rest prompt only tests Edgar.
    if (scenario[140] == 0 && state.sabin_active == true)
        return {ff6_event(140, kFigaroBrothers, ruin ? 248 : 22, 0).target};
    if (scenario[140] == 1) {
        auto objective = ff6_event(141, kFigaroBrothers, ruin ? 251 : 25, 0).target;
        objective.instruction = kRestFirstOption;
        return {objective};
    }
    return {};
}

} // namespace

std::vector<Branch> ff6_character_scenes(const Ff6Receipts& scenario, int map,
                                          const map_state::Ff6ReunionState& state)
{
    if (scenario[0] != 1 || !scenario[297] || map == 584) return {};
    const bool ruin = scenario[297] == 1;
    const bool ruin_travel = ruin && scenario[306] == 1;
    std::vector<Branch> branches;
    branches.reserve(13);
    // Reaching a scene's prerequisites does not expose its title in spoiler-free browsing.
    const auto add = [&](BranchId id, std::wstring_view name, int receipt, bool eligible, Stage stage) {
        if (scenario[receipt] == 1) branches.push_back({id, name, {{}, {}, true}});
        else if (eligible && scenario[receipt] == 0 && stage.objective)
            branches.push_back({id, name, std::move(stage)});
    };

    add(BranchId::FigaroBrothers, kFigaroBrothers, 141,
        !ruin || scenario[336] == 1, figaro_brothers_scene(scenario, state));

    constexpr std::wstring_view wife = L"Sabin visits Duncan's wife";
    add(BranchId::DuncansWife, wife, 100,
        !ruin && scenario[41] == 1 && (scenario[50] == 0 || scenario[136] == 1) && state.sabin_active == true,
        {ff6_contact(100, wife, 63, 1).target});

    const bool balance_kohlingen = !ruin && scenario[138] == 1 && state.locke_active == true &&
        (scenario[142] == 1 || in_range(map, 97, 102));
    add(BranchId::LockeMemories, kLockeMemories, 144, balance_kohlingen,
        {ff6_event(144, kLockeMemories, 100, 4).target});
    add(BranchId::LockeBasement, kLockeBasement, 145, balance_kohlingen && scenario[146] == 0,
        {ff6_contact(145, kLockeBasement, 102, 6).target});

    // The cabin actor disappears after accepting the offer or leaving the
    // Phantom Train. Kohlingen's separate paid offer ends before the opera.
    auto cabin = ff6_contact(71, L"Invite Shadow to travel with Sabin", 73, 20).target;
    cabin.instruction = L"Accept the offer to travel together.";
    add(BranchId::ShadowAtCabin, L"MSG_CHAR_NAME_04", 71,
        !ruin && scenario[103] == 1 && scenario[135] == 0 && scenario[123] == 0 &&
        state.sabin_active == true && state.shadow_active == false, {cabin});

    auto hire = ff6_contact(147, L"Hire Shadow in Kohlingen", 98, 2).target;
    hire.instruction = L"Choose to hire him for 3,000 gil.";
    add(BranchId::HireShadowKohlingen, L"MSG_CHAR_NAME_04", 147,
        !ruin && scenario[138] == 1 && scenario[158] == 0 && state.shadow_active == false &&
        state.active_members && *state.active_members < 4, {hire});

    constexpr std::wstring_view shadow = L"Rest at an inn with Shadow";
    auto inn = ff6_contact(468, shadow, ruin ? 263 : 98, ruin ? 4 : 5,
                           ruin ? Type::ShopNPC : Type::NPC).target;
    inn.instruction = L"Choose to rest. A dream may follow.";
    add(BranchId::ShadowDreams, shadow, 468, state.shadow_active == true &&
        (ruin ? scenario[337] == 1 || in_range(map, 262, 267) :
                scenario[142] == 1 || in_range(map, 97, 102)), {inn});

    constexpr std::wstring_view training = L"Train with Duncan as Sabin";
    add(BranchId::DuncanTraining, training, 464, ruin_travel && state.sabin_active == true,
        {ff6_event(464, training, 272, 18).target});

    constexpr std::wstring_view cottage = L"Gau and Sabin visit the cottage";
    // The native visit without Gau returns before the shopping sequence.
    add(BranchId::GauCottage, cottage, 470,
        ruin_travel && state.sabin_active == true && state.gau_active == true,
        {ff6_contact(470, cottage, 314, 3).target});

    constexpr std::wstring_view gungho = L"Strago talks with Gungho";
    add(BranchId::StragoAndGungho, gungho, 283,
        !ruin && scenario[282] == 1 && state.strago_active == true,
        {ff6_contact(283, gungho, 180, 47).target});

    constexpr std::wstring_view thamasa = L"Strago and Relm visit Thamasa";
    const auto thamasan_visit = ff6_event(457, thamasa, 305, 104, 105).target;
    const auto ebots_rock = ff6_spot(461, thamasa, 539, {1,9,26}).target;
    if (scenario[457] == 1) {
        add(BranchId::ThamasaVisit, thamasa, 461, ruin_travel && state.strago_active == true,
            {ebots_rock, {}, false, in_range(map, 539, 541)});
    } else {
        add(BranchId::ThamasaVisit, thamasa, 457,
            ruin_travel && state.strago_active == true && state.relm_active == true,
            {thamasan_visit});
    }

    const bool in_dream = in_range(map, 520, 538) && scenario[435] == 1 && scenario[455] == 0;
    auto bed = ff6_spot(435, kDomaDream, 300, {1,7,16}).target;
    bed.instruction = L"Move one step north into the bed, then choose the first option to rest.";
    add(BranchId::CyanDream, kDomaDream, 455,
        in_dream || (ruin_travel && scenario[365] == 1 && scenario[435] == 0 &&
                    state.cyan_active == true && state.active_members == 4),
        {bed, {}, false, in_dream});

    constexpr std::wstring_view memory_one = L"Cyan's first family memory";
    constexpr std::wstring_view memory_two = L"Cyan's second family memory";
    const bool dream_castle = in_dream && scenario[451] == 1 && in_range(map, 530, 538);
    add(BranchId::CyanFamilyMemoryOne, memory_one, 452, dream_castle,
        {ff6_event(452, memory_one, 534, 25, 26).target});
    add(BranchId::CyanFamilyMemoryTwo, memory_two, 453, dream_castle,
        {ff6_event(453, memory_two, 534, 1, 2).target});

    constexpr std::wstring_view diary = L"Terra reads the diary in the Ancient Castle";
    add(BranchId::AncientCastleDiary, diary, 430, ruin_travel &&
        state.terra_active == true && in_range(map, 510, 519),
        {ff6_contact(430, diary, 518, 6, Type::Entity).target});
    return branches;
}
