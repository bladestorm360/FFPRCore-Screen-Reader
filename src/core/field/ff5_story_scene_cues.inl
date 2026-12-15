    // The pool reveal runs before the choice. Only the accepted branch
    // reaches the jump, while the shore uses its own stepped-on event.
    Cue{game::Id::FF5, 374, 7, 27, L"sc_e_0256", L"Ghido cave turtle appears cue", CueTrigger::Show, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 374, -1, 63, L"sc_e_0256", L"Ghido cave Bartz raises arms cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 374, -1001, 112, L"sc_e_0256", L"Ghido cave jump into pool cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, 0, 12, L"sc_e_0256_1", L"Ghido cave arrival in water cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 375, -1001, 49, L"sc_e_0256_1", L"Ghido cave Bartz spins cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -1001, 58, L"sc_e_0256_1", L"Ghido cave swims toward bank cue", CueTrigger::MoveTo, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -1001, 35, L"sc_e_0436", L"Ghido cave reaches dry ground cue", CueTrigger::MoveTo, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The two pokes execute different actor tracks, each followed by its
    // own response from Ghido. The Branch and its sparkle have separate art.
    Cue{game::Id::FF5, 375, -1, 136, L"sc_e_0117", L"Ghido cave party gathers cue", CueTrigger::MoveTo, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -1, 175, L"sc_e_0117", L"Ghido cave first poke cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, 2, 182, L"sc_e_0117", L"Ghido cave turtle crouches cue", CueTrigger::PlayAnim, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 375, -3, 193, L"sc_e_0117", L"Ghido cave companion hops cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -1, 222, L"sc_e_0117", L"Ghido cave second poke cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, 2, 229, L"sc_e_0117", L"Ghido cave turtle crouches cue", CueTrigger::PlayAnim, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 375, 2, 239, L"sc_e_0117", L"Ghido cave turtle leaps cue", CueTrigger::PlayAnim, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 375, -1, 252, L"sc_e_0117", L"Ghido cave party recoils cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -3, 289, L"sc_e_0117", L"Ghido cave companion bows head cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, 2, 346, L"sc_e_0117", L"Ghido cave Ghido walks forward cue", CueTrigger::Move, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 375, 2, 397, L"sc_e_0117", L"Ghido cave Ghido pauses low cue", CueTrigger::PlayAnim, L"mo_ff5_n020_c00"},
    Cue{game::Id::FF5, 375, -1, 407, L"sc_e_0117", L"Ghido cave Bartz lifts one hand cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, 19, 418, L"sc_e_0117", L"Ghido cave light shimmers cue", CueTrigger::PlayAnim, {}, {}, 0, 0.75},
    Cue{game::Id::FF5, 375, 14, 454, L"sc_e_0117", L"Ghido cave branch appears cue", CueTrigger::SetPos, L"mo_ff5_b029_c00"},
    Cue{game::Id::FF5, 375, -1, 485, L"sc_e_0117", L"Ghido cave party bows heads cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 375, -1001, 538, L"sc_e_0117", L"Ghido cave party reforms cue", CueTrigger::Show, {}, {}, 0, 0, CueEvidence::PlayerDraw},
