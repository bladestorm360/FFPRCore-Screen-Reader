    // The two cabin and beach branches join the same overhead crossing.
    // Use the start of a visible native track or the uncovered view.
    Cue{game::Id::FF6, 597, 0, 27, L"sc_e_0626", L"Solitary Island Celes approaches the raft cue", CueTrigger::ExecPuppet},
    Cue{game::Id::FF6, 597, 0, 38, L"sc_e_0626", L"Solitary Island Cid joins Celes cue", CueTrigger::ExecPuppet},
    Cue{game::Id::FF6, 597, -1001, 58, L"sc_e_0626", L"Solitary Island Celes lowers her head cue", CueTrigger::CueAnim, L"mo_ff6_p007", {}, 0, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF6, 597, 0, 69, L"sc_e_0626", L"Solitary Island the raft moves through the cave cue", CueTrigger::ExecPuppet},

    Cue{game::Id::FF6, 597, 0, 13, L"sc_e_0630", L"Solitary Island Celes approaches the raft cue", CueTrigger::ExecPuppet},
    Cue{game::Id::FF6, 597, -1001, 28, L"sc_e_0630", L"Solitary Island Celes lifts her hands cue", CueTrigger::CueAnim, L"mo_ff6_p007", {}, 0, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF6, 597, 0, 33, L"sc_e_0630", L"Solitary Island the raft moves through the cave cue", CueTrigger::ExecPuppet},

    Cue{game::Id::FF6, 192, 0, 3, L"sc_e_0626_1", L"Solitary Island Cid and Celes on the shore cue", CueTrigger::FadeIn, {}, {}, 0, 1.1, CueEvidence::FadeFinish},
    Cue{game::Id::FF6, 192, -1001, 42, L"sc_e_0626_1", L"Solitary Island Celes waves to Cid cue", CueTrigger::PlayAnim, L"mo_ff6_p007", {}, 0, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF6, 192, 0, 58, L"sc_e_0626_1", L"Solitary Island Celes moves the raft cue", CueTrigger::ExecPuppet},
    Cue{game::Id::FF6, 192, -1001, 88, L"sc_e_0626_1", L"Solitary Island Celes climbs on the raft cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 192, -1001, 96, L"sc_e_0626_1", L"Solitary Island raft leaves the shore cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},

    Cue{game::Id::FF6, 192, 0, 3, L"sc_e_0630_1", L"Solitary Island Celes alone on the shore cue", CueTrigger::FadeIn, {}, {}, 0, 1.1, CueEvidence::FadeFinish},
    Cue{game::Id::FF6, 192, -1001, 44, L"sc_e_0630_1", L"Solitary Island Celes lowers her head cue", CueTrigger::CueAnim, L"mo_ff6_p007", {}, 0, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF6, 192, 0, 70, L"sc_e_0630_1", L"Solitary Island Celes moves the raft cue", CueTrigger::ExecPuppet},
    Cue{game::Id::FF6, 192, -1001, 101, L"sc_e_0630_1", L"Solitary Island Celes climbs on the raft cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 192, -1001, 112, L"sc_e_0630_1", L"Solitary Island raft leaves the shore cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},

    Cue{game::Id::FF6, 2, 0, 3, L"sc_e_0626_2", L"Solitary Island sea from above cue", CueTrigger::FadeIn, {}, {}, 0, 1.1, CueEvidence::FadeFinish},
    Cue{game::Id::FF6, 2, 0, 27, L"sc_e_0626_2", L"Solitary Island view turns over the sea cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::CameraMove},
    Cue{game::Id::FF6, 2, 0, 7, L"sc_e_0626_3", L"Solitary Island Celes on the coast cue", CueTrigger::FadeIn, {}, {}, 0, 1.1, CueEvidence::FadeFinish},
