    // Escort and first audience. The retainers, Gestahl, and Cid have distinct
    // puppet tracks. Active party slots depend on the player's current group.
    Cue{game::Id::FF6, 165, 28, 13, L"sc_e_0469", L"Palace escort approaches cue", CueTrigger::Move, L"mo_ff6_n027_c00", {}, 0, 1.0},
    Cue{game::Id::FF6, 165, 28, 24, L"sc_e_0469", L"Palace escort departs cue", CueTrigger::Move, L"mo_ff6_n027_c00"},
    Cue{game::Id::FF6, 176, 1, 45, L"sc_e_0473", L"Palace audience retainers move aside cue", CueTrigger::MoveTo, L"mo_ff6_n027_c00"},
    Cue{game::Id::FF6, 176, 15, 60, L"sc_e_0473", L"Palace audience emperor lowers head cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00", L"lookdown_00"},
    Cue{game::Id::FF6, 176, 18, 78, L"sc_e_0473", L"Palace audience Cid enters cue", CueTrigger::Lerp, L"mo_ff6_n034_c00", {}, 0, 0.7},
    Cue{game::Id::FF6, 176, -1002, 98, L"sc_e_0473", L"Palace audience party spreads out cue", CueTrigger::Lerp, {}, {}, 0, 0.2, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 176, 18, 116, L"sc_e_0473", L"Palace audience Cid steps forward cue", CueTrigger::Move, L"mo_ff6_n034_c00"},
    Cue{game::Id::FF6, 176, 1, 124, L"sc_e_0473", L"Palace audience retainers step forward cue", CueTrigger::Move, L"mo_ff6_n027_c00"},
    Cue{game::Id::FF6, 176, 15, 152, L"sc_e_0473", L"Palace audience emperor walks back cue", CueTrigger::Move, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 176, 15, 166, L"sc_e_0473", L"Palace audience emperor leaves cue", CueTrigger::Lerp, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 176, 18, 192, L"sc_e_0473", L"Palace audience Cid leaves cue", CueTrigger::Lerp, L"mo_ff6_n034_c00"},
    Cue{game::Id::FF6, 176, 1, 210, L"sc_e_0473", L"Palace audience retainers return cue", CueTrigger::Move, L"mo_ff6_n027_c00"},
    Cue{game::Id::FF6, 176, -1002, 227, L"sc_e_0473", L"Palace audience party regroups cue", CueTrigger::Lerp, {}, {}, 0, 0.2, CueEvidence::PlayerDraw},

    // The tour ends in a caption on a separate map. Only the next script
    // uncovers the dining room. The recess and stay-at-table paths diverge
    // before the continued conversation.
    Cue{game::Id::FF6, 177, 0, 5, L"sc_e_0502_1", L"Palace dinner hall reveal cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 177, 1, 221, L"sc_e_0502_1", L"Palace dinner soldier approaches cue", CueTrigger::Lerp, L"mo_ff6_p021", {}, 0, 0.6},
    Cue{game::Id::FF6, 177, 1, 241, L"sc_e_0502_1", L"Palace dinner soldier gestures cue", CueTrigger::CueAnim, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 177, -1001, 268, L"sc_e_0502_1", L"Palace dinner party takes places cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 177, 1, 293, L"sc_e_0502_1", L"Palace dinner soldier leaves cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 177, 2, 306, L"sc_e_0502_1", L"Palace dinner Cid joins cue", CueTrigger::Move, L"mo_ff6_n034_c00", {}, 0, 1.0},
    Cue{game::Id::FF6, 177, 5, 373, L"sc_e_0502_1", L"Palace dinner toast cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 177, 5, 402, L"sc_e_0502_1", L"Palace dinner emperor looks down cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00", L"lookdown_00", 0, 0.35},
    Cue{game::Id::FF6, 177, 5, 416, L"sc_e_0502_1", L"Palace dinner emperor bows again cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00", L"lookdown_00", 0, 0.35},
    Cue{game::Id::FF6, 177, 5, 432, L"sc_e_0502_1", L"Palace dinner emperor raises hand cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 177, 5, 441, L"sc_e_0502_1", L"Palace dinner emperor nods cue", CueTrigger::CueAnim, L"mo_ff6_n025_c00", L"lookdown_00"},
    Cue{game::Id::FF6, 177, 5, 463, L"sc_e_0502_1", L"Palace dinner turns toward Cid cue", CueTrigger::LookAt, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 177, -1002, 498, L"sc_e_0502_1", L"Palace dinner recess cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 177, 2, 531, L"sc_e_0502_1", L"Palace dinner stays at table cue", CueTrigger::Move, L"mo_ff6_n034_c00"},
    Cue{game::Id::FF6, 177, 0, 10, L"sc_e_0505_1", L"Palace dinner sparring flash cue", CueTrigger::Flash},

    // Continued dinner and Leo's visit. The second uncovered shot is still
    // in the banquet hall, with the emperor's group removed under black.
    Cue{game::Id::FF6, 177, 0, 116, L"sc_e_0504", L"Palace dinner returns to table cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::CameraMove},
    Cue{game::Id::FF6, 177, 5, 148, L"sc_e_0504", L"Palace dinner emperor leaves place cue", CueTrigger::Move, L"mo_ff6_n025_c00"},
    Cue{game::Id::FF6, 177, 3, 160, L"sc_e_0504", L"Palace dinner retainers look toward emperor cue", CueTrigger::LookAt, L"mo_ff6_n027_c00"},
    Cue{game::Id::FF6, 177, -16, 217, L"sc_e_0504", L"Palace dinner Leo enters cue", CueTrigger::Lerp, L"mo_ff6_p020", {}, 0, 1.0},
    Cue{game::Id::FF6, 177, -16, 229, L"sc_e_0504", L"Palace dinner Leo bows cue", CueTrigger::CueAnim, L"mo_ff6_p020", L"lookdown_00"},
    Cue{game::Id::FF6, 177, -16, 238, L"sc_e_0504", L"Palace dinner Leo approaches party cue", CueTrigger::Move, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 177, -16, 273, L"sc_e_0504", L"Palace dinner Leo lowers head cue", CueTrigger::CueAnim, L"mo_ff6_p020", L"lookdownl_00"},
    Cue{game::Id::FF6, 177, -16, 307, L"sc_e_0504", L"Palace dinner Leo leaves cue", CueTrigger::Lerp, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 177, 0, 79, L"sc_e_0504", L"Palace dinner party alone cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 177, -2, 426, L"sc_e_0504", L"Palace dinner Locke joins Terra cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 177, -5, 440, L"sc_e_0504", L"Palace dinner Edgar nods cue", CueTrigger::CueAnim, L"mo_ff6_p005", L"lookdownl_00"},
    Cue{game::Id::FF6, 177, -3, 449, L"sc_e_0504", L"Palace dinner Cyan steps forward cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 177, -2, 458, L"sc_e_0504", L"Palace dinner Locke nods cue", CueTrigger::CueAnim, L"mo_ff6_p002", L"lookdown_00"},

    // The reward dialogue has variable pages. The messenger's entrance,
    // gesture and departure are common to every outcome.
    Cue{game::Id::FF6, 166, 42, 43, L"sc_e_0506", L"Palace messenger approaches cue", CueTrigger::Move, L"mo_ff6_n027_c00", {}, 0, 1.0},
    Cue{game::Id::FF6, 166, -1001, 48, L"sc_e_0506", L"Palace messenger leader closes eyes cue", CueTrigger::CueAnim, {}, L"closeeyes_00", 0, 0.35, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 166, 42, 67, L"sc_e_0506", L"Palace messenger leaves cue", CueTrigger::Move, L"mo_ff6_n027_c00"},
