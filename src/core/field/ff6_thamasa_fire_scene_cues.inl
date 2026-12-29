// Thamasa exterior after the inn alarm. Keep each cue on its own visible
// producer so the native dialogue and the transition inside retain their order.
    Cue{game::Id::FF6, 180, 0, 181, L"sc_e_0523", L"Thamasa fire house reveal cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::CameraMove},
    Cue{game::Id::FF6, 180, 212, 190, L"sc_e_0523", L"Thamasa fire first surge cue", CueTrigger::CueAnim, {}, {}, 0, 0.5, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 180, 95, 275, L"sc_e_0523", L"Thamasa fire Strago prepares cue", CueTrigger::PlayAnim, L"mo_ff6_p008"},
    Cue{game::Id::FF6, 180, 146, 323, L"sc_e_0523", L"Thamasa fire first spell cue", CueTrigger::PlayAnim, {}, {}, 0, 0.6},
    Cue{game::Id::FF6, 180, 97, 346, L"sc_e_0523", L"Thamasa fire elder arrives cue", CueTrigger::Move, L"mo_ff6_n004_c00", {}, 0, 1.4},
    Cue{game::Id::FF6, 180, 146, 431, L"sc_e_0523", L"Thamasa fire second spell cue", CueTrigger::PlayAnim, {}, {}, 0, 0.6},
    Cue{game::Id::FF6, 180, 98, 512, L"sc_e_0523", L"Thamasa fire villagers gather cue", CueTrigger::Move, L"mo_ff6_n002_c01"},
    Cue{game::Id::FF6, 180, 146, 569, L"sc_e_0523", L"Thamasa fire elder casts cue", CueTrigger::PlayAnim, {}, {}, 0, 0.6},
    // The next fire group is installed by the main track before this recoil.
    Cue{game::Id::FF6, 180, 95, 600, L"sc_e_0523", L"Thamasa fire second surge cue", CueTrigger::Lerp, L"mo_ff6_p008"},
    Cue{game::Id::FF6, 180, -1, 680, L"sc_e_0523", L"Thamasa fire party joins cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 180, 0, 108, L"sc_e_0523", L"Thamasa fire final tremor cue", CueTrigger::Shake},
    Cue{game::Id::FF6, 180, -1001, 774, L"sc_e_0523", L"Thamasa fire party enters cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
