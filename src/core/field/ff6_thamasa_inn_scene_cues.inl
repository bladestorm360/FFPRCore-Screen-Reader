    // The paid rest uncovers the sleeping room under the native night filter.
    // The conversation ends in a separate exterior continuation.
    Cue{game::Id::FF6, 184, 0, 20, L"sc_e_0522", L"Thamasa inn room darkens cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 184, -8, 111, L"sc_e_0522", L"Thamasa inn Strago rushes in cue", CueTrigger::Move, L"mo_ff6_p008", {}, 0, 0.5},
    Cue{game::Id::FF6, 184, -2, 129, L"sc_e_0522", L"Thamasa inn Locke tumbles cue", CueTrigger::Lerp, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 184, -8, 139, L"sc_e_0522", L"Thamasa inn Strago waves cue", CueTrigger::PlayAnim, L"mo_ff6_p008"},
    Cue{game::Id::FF6, 184, -1, 149, L"sc_e_0522", L"Thamasa inn Terra steps out cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 184, 9, 153, L"sc_e_0522", L"Thamasa inn Interceptor looks up cue", CueTrigger::Lerp, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 184, -8, 176, L"sc_e_0522", L"Thamasa inn Strago leads the way cue", CueTrigger::Move, L"mo_ff6_p008"},
    Cue{game::Id::FF6, 184, -4, 208, L"sc_e_0522", L"Thamasa inn Shadow looks around cue", CueTrigger::LookAt, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 184, -2, 217, L"sc_e_0522", L"Thamasa inn Locke runs out cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 184, -4, 232, L"sc_e_0522", L"Thamasa inn Shadow is alone cue", CueTrigger::PlayAnim, L"mo_ff6_p004", L"lookdown_00"},
    Cue{game::Id::FF6, 180, 0, 5, L"sc_e_0522_1", L"Thamasa inn town fire glow cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::FadeFinish},
