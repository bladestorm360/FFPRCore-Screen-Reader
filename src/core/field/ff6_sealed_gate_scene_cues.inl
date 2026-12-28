    // The gate chamber is reused by other scenes. Match each beat to its
    // original command and wait for a drawn actor or an admitted screen effect.
    Cue{game::Id::FF6, 606, 0, 8, L"sc_e_0460_1", L"Sealed Gate chamber reveal cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 606, 21, 204, L"sc_e_0460_1", L"Sealed Gate Terra approaches cue", CueTrigger::MoveTo, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 606, 0, 253, L"sc_e_0460_1", L"Sealed Gate Kefka appears cue", CueTrigger::MoveTo, {}, {}, 0, 0.5, CueEvidence::CameraMove},
    // Describe the transformation as the replacement Esper sprite animates.
    Cue{game::Id::FF6, 606, 6, 97, L"sc_e_0460_2", L"Sealed Gate Terra transforms cue", CueTrigger::CueAnim, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 606, 23, 114, L"sc_e_0460_2", L"Sealed Gate doors open cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 606, 0, 32, L"sc_e_0460_2", L"Sealed Gate chamber tremor cue", CueTrigger::Shake},
    Cue{game::Id::FF6, 606, 0, 10, L"sc_e_0460_3", L"Sealed Gate party thrown down cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 606, 7, 123, L"sc_e_0460_3", L"Sealed Gate rockfall cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},

    // The Blackjack's deck and exterior use different native scene owners.
    Cue{game::Id::FF6, 585, 0, 11, L"sc_e_0461_b", L"Blackjack after gate white flash cue", CueTrigger::ColorFade},
    Cue{game::Id::FF6, 585, 0, 19, L"sc_e_0461_b", L"Blackjack after gate lurch cue", CueTrigger::Shake},
    Cue{game::Id::FF6, 585, 18, 128, L"sc_e_0461_b", L"Blackjack after gate Esper arrives cue", CueTrigger::Lerp, {}, {}, 0, 1.4, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 585, 16, 163, L"sc_e_0461_b", L"Blackjack after gate more Espers cue", CueTrigger::Lerp, {}, {}, 0, 1.4, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 585, 0, 38, L"sc_e_0461_b", L"Blackjack after gate red flash cue", CueTrigger::ColorFade},
    Cue{game::Id::FF6, 585, 2, 191, L"sc_e_0461_b", L"Blackjack after gate party falls cue", CueTrigger::MoveTo, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 1, 0, 14, L"sc_e_0461_3", L"Blackjack after gate trails smoke cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    // The camera stops tracking before this black overlay clears. The impact
    // is heard over black and the next visible shot is on the ship's deck.
    Cue{game::Id::FF6, 1, 0, 42, L"sc_e_0461_3", L"Blackjack after gate crosses view cue", CueTrigger::ColorFade},
    Cue{game::Id::FF6, 119, 0, 7, L"sc_e_0461_5", L"Blackjack after gate crash aftermath cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
