    // The night's rest uses the inn, a staged shot outside the inn, and
    // a separate morning continuation back in the room.
    Cue{game::Id::FF6, 130, -1001, 76, L"sc_e_0514", L"Albrook inn party walks to rooms cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 130, 0, 23, L"sc_e_0514", L"Albrook inn night room cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 130, -2, 146, L"sc_e_0514", L"Albrook inn Locke leaves room cue", CueTrigger::Move, L"mo_ff6_p002", {}, 0, 0.7},
    Cue{game::Id::FF6, 125, 0, 4, L"sc_e_0514_1", L"Albrook inn Celes outside cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 125, 0, 55, L"sc_e_0514_1", L"Albrook inn view pans toward Celes cue", CueTrigger::Move, {}, {}, 0, 0.5, CueEvidence::CameraMove},
    Cue{game::Id::FF6, 125, -2, 60, L"sc_e_0514_1", L"Albrook inn Locke approaches Celes cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 125, -7, 70, L"sc_e_0514_1", L"Albrook inn Celes looks away cue", CueTrigger::PlayAnim, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 125, -2, 81, L"sc_e_0514_1", L"Albrook inn Locke lowers his head cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 125, -7, 90, L"sc_e_0514_1", L"Albrook inn Celes walks away cue", CueTrigger::Move, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 125, -2, 94, L"sc_e_0514_1", L"Albrook inn Locke follows a step cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 125, -7, 102, L"sc_e_0514_1", L"Albrook inn Celes closes her eyes cue", CueTrigger::CueAnim, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 125, -7, 114, L"sc_e_0514_1", L"Albrook inn Celes leaves cue", CueTrigger::Move, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 125, -2, 118, L"sc_e_0514_1", L"Albrook inn Locke alone cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 130, 0, 3, L"sc_e_0514_2", L"Albrook inn morning room cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},

    // Leo's dock conversation cuts to the world-map transport, then to
    // the party aboard. The deck clears under black before the player return.
    Cue{game::Id::FF6, 1, 0, 4, L"sc_e_0515_1", L"Albrook voyage ship reveal cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 1, 1000, 35, L"sc_e_0515_1", L"Albrook voyage ship sails east cue", CueTrigger::Lerp, L"mo_ff6_v001_c00", {}, 0, 1.0},
    Cue{game::Id::FF6, 623, 0, 3, L"sc_e_0515_2", L"Albrook voyage assembled on deck cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},
    Cue{game::Id::FF6, 623, 17, 57, L"sc_e_0515_2", L"Albrook voyage soldier raises hand cue", CueTrigger::PlayAnim, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 623, -16, 68, L"sc_e_0515_2", L"Albrook voyage Leo inclines his head cue", CueTrigger::PlayAnim, L"mo_ff6_p020", L"lookdownl_00"},
    Cue{game::Id::FF6, 623, -2, 80, L"sc_e_0515_2", L"Albrook voyage party nods cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, -2, 86, L"sc_e_0515_2", L"Albrook voyage party leaves deck cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, 0, 18, L"sc_e_0515_2", L"Albrook voyage deck clears cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::FadeFinish},

    // Terra's talk with Leo continues through Shadow's entrance and Locke's
    // seasickness before cutting back to the transport on the world map.
    Cue{game::Id::FF6, 623, 14, 116, L"sc_e_0516", L"Albrook night watch soldiers leave cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 623, -1001, 223, L"sc_e_0516", L"Albrook night Terra approaches rail cue", CueTrigger::MoveTo, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 623, -1001, 244, L"sc_e_0516", L"Albrook night Terra looks down cue", CueTrigger::PlayAnim, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 623, 16, 255, L"sc_e_0516", L"Albrook night Leo steps toward rail cue", CueTrigger::Move, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 623, -1001, 266, L"sc_e_0516", L"Albrook night Terra steps closer cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 623, 16, 314, L"sc_e_0516", L"Albrook night Leo leaves cue", CueTrigger::Move, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 623, -1001, 328, L"sc_e_0516", L"Albrook night Terra pauses alone cue", CueTrigger::CueAnim, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 623, -4, 346, L"sc_e_0516", L"Albrook night Shadow enters cue", CueTrigger::Move, L"mo_ff6_p004", {}, 0, 0.75},
    Cue{game::Id::FF6, 623, -4, 379, L"sc_e_0516", L"Albrook night Shadow shakes head cue", CueTrigger::PlayAnim, L"mo_ff6_p004", L"lookleft_00"},
    Cue{game::Id::FF6, 623, -1001, 404, L"sc_e_0516", L"Albrook night Terra leaves cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 623, -4, 414, L"sc_e_0516", L"Albrook night Shadow crosses deck cue", CueTrigger::Lerp, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 623, -2, 423, L"sc_e_0516", L"Albrook night Locke staggers in cue", CueTrigger::Lerp, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, -2, 441, L"sc_e_0516", L"Albrook night Locke rushes to rail cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, -2, 452, L"sc_e_0516", L"Albrook night Locke slumps cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 1, 0, 3, L"sc_e_0516_1", L"Albrook night transport returns to view cue", CueTrigger::FadeIn, {}, {}, 0, 1.4},

    // After the next overhead shot, the deck scene and the shore arrival are
    // separate native owners. The final fade ends in ordinary world control.
    Cue{game::Id::FF6, 623, 0, 4, L"sc_e_0516_2", L"Albrook landing deck returns cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::FadeFinish},
    Cue{game::Id::FF6, 623, 3, 26, L"sc_e_0517", L"Albrook landing Leo steps aside cue", CueTrigger::Move, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 623, 19, 41, L"sc_e_0518", L"Albrook landing Locke faces Shadow cue", CueTrigger::LookAt, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, 5, 63, L"sc_e_0518", L"Albrook landing soldiers leave cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 623, 11, 77, L"sc_e_0518", L"Albrook landing Celes steps forward cue", CueTrigger::Move, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 623, 13, 84, L"sc_e_0518", L"Albrook landing Interceptor pads over cue", CueTrigger::Move, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 623, 19, 95, L"sc_e_0518", L"Albrook landing Locke looks away cue", CueTrigger::PlayAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, 19, 113, L"sc_e_0518", L"Albrook landing group leaves cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 623, 11, 142, L"sc_e_0518", L"Albrook landing Celes lowers her head cue", CueTrigger::PlayAnim, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 1, 0, 44, L"sc_e_0518_1", L"Albrook landing ship turns ashore cue", CueTrigger::Move, {}, {}, 0, 0.75, CueEvidence::CameraMove},
    Cue{game::Id::FF6, 1, 0, 15, L"sc_e_0518_1", L"Albrook landing party ashore cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::FadeFinish},
