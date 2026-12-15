    // The script uses the same early shots in New Game and the title demo.
    Cue{game::Id::FF6, 609, 0, 16, L"sc_e_0001", L"Narshe prologue landscape cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::Draw, true},
    Cue{game::Id::FF6, 3, 181, 50, L"sc_e_0001_1", L"Narshe prologue townspeople cue", CueTrigger::Move, L"mo_ff6_n002_c00", {}, 0, 2.0, CueEvidence::Draw, true},
    Cue{game::Id::FF6, 178, 27, 38, L"sc_e_0001_2", L"Narshe prologue jester cue", CueTrigger::Move, L"mo_ff6_p018", {}, 0, 2.0, CueEvidence::Draw, true},
    Cue{game::Id::FF6, 609, 0, 9, L"sc_e_0001_3", L"Narshe prologue ridge cue", CueTrigger::FadeIn, {}, {}, 0, 0, CueEvidence::Draw, true},
    Cue{game::Id::FF6, 572, 0, 15, L"sc_e_0001_4", L"Narshe prologue march cue", CueTrigger::FadeIn, {}, {}, 0, 6.0, CueEvidence::Draw, true},
    Cue{game::Id::FF6, 3, 0, 18, L"sc_e_0001_5", L"Narshe prologue arrival cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 3, -1001, 79, L"sc_e_0001_5", L"Narshe prologue lead cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The movement before each battle belongs to the field scene. The
    // post-battle hide operations retire offscreen staging actors.
    Cue{game::Id::FF6, 3, 164, 14, L"sc_e_0002", L"Narshe guards advance cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, -31, 23, L"sc_e_0003", L"Narshe riders look around cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, 171, 17, L"sc_e_0004", L"Narshe guard and dog cue", CueTrigger::Move, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 3, 166, 28, L"sc_e_0005", L"Narshe two dogs cue", CueTrigger::Move, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 3, 164, 37, L"sc_e_0005_1", L"Narshe guards pursue armor cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, 159, 28, L"sc_e_0006", L"Narshe closing ranks cue", CueTrigger::Move, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 18, 28, 23, L"sc_e_0007", L"Narshe mines defenders cue", CueTrigger::Move, L"mo_ff6_n033_c00"},
    Cue{game::Id::FF6, 18, -31, 44, L"sc_e_0008", L"Narshe riders enter shaft cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    // The normal early-game exits select 323 and 324. Their alternate
    // native IDs reuse the same scene bodies and actor assignments.
    Cue{game::Id::FF6, 323, 0, 19, L"sc_e_0010", L"Narshe mine door shake cue", CueTrigger::Shake, {}, {}, 0, 0, CueEvidence::Draw, false, 632},
    Cue{game::Id::FF6, 323, -31, 107, L"sc_e_0010", L"Narshe riders pass mine door cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw, false, 632},
    Cue{game::Id::FF6, 323, 12, 22, L"sc_e_0011", L"Narshe keeper approaches cue", CueTrigger::Move, L"mo_ff6_n043_c00", {}, 0, 0, CueEvidence::Draw, false, 632},
    Cue{game::Id::FF6, 324, -31, 56, L"sc_e_0012", L"Narshe riders approach ice cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw, false, 633},
    Cue{game::Id::FF6, 580, 1, 127, L"sc_e_0012_b", L"Narshe ice draws Terra cue", CueTrigger::Lerp, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 580, 2, 222, L"sc_e_0012_b", L"Narshe Wedge flickers cue", CueTrigger::Show, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 580, 3, 319, L"sc_e_0012_b", L"Narshe Biggs flickers cue", CueTrigger::Show, L"mo_ff6_p021"},
    // The first emitter in ef_ff6_e_004 waits at least a quarter second.
    Cue{game::Id::FF6, 580, 9, 428, L"sc_e_0012_b", L"Narshe light joins Terra and esper cue", CueTrigger::PlayAnim, {}, {}, 0, 0.75},
    Cue{game::Id::FF6, 580, 19, 444, L"sc_e_0012_b", L"Narshe esper blasts cue"},

    // Waking, the crown, the pursuit and the memories.
    Cue{game::Id::FF6, 17, 0, 10, L"sc_e_0012_2", L"Narshe Terra in bed cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 17, 15, 42, L"sc_e_0012_2", L"Narshe Arvis crosses room cue", CueTrigger::Move, L"mo_ff6_n035_c00"},
    Cue{game::Id::FF6, 17, -1001, 77, L"sc_e_0013", L"Narshe Terra rises cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 17, -1001, 121, L"sc_e_0013", L"Narshe Terra weakens cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 17, 16, 143, L"sc_e_0013", L"Narshe Arvis shows crown cue", CueTrigger::Lerp, L"mo_ff6_b025_c00"},
    Cue{game::Id::FF6, 3, 150, 34, L"sc_e_0013_1", L"Narshe guards search the house cue", CueTrigger::Move, L"mo_ff6_n049_c00"},
    Cue{game::Id::FF6, 17, 15, 81, L"sc_e_0013_2", L"Narshe Arvis leads Terra cue", CueTrigger::Move, L"mo_ff6_n035_c00"},
    Cue{game::Id::FF6, 17, -1001, 94, L"sc_e_0013_2", L"Narshe Terra goes to rear door cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 17, -1001, 15, L"sc_e_0014", L"Narshe Terra approaches Arvis cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, 146, 17, L"sc_e_0016", L"Narshe guards spread out cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 317, 17, 78, L"sc_e_0017", L"Narshe guards close in on Terra cue", CueTrigger::Move, L"mo_ff6_n043_c00", {}, 0, 0, CueEvidence::Draw, false, 637},
    Cue{game::Id::FF6, 318, -1001, 35, L"sc_e_0017_1", L"Narshe Terra falls cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 179, 12, 56, L"sc_e_0017_2", L"Narshe Kefka approaches Terra cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 179, 0, 12, L"sc_e_0017_2", L"Narshe crown memory flash cue", CueTrigger::Flash},
    Cue{game::Id::FF6, 178, 0, 4, L"sc_e_0017_3", L"Narshe imperial assembly cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 178, 29, 117, L"sc_e_0017_3", L"Narshe imperial salute cue", CueTrigger::PlayAnim, L"mo_ff6_p021"},

    // Locke's entrance, the defense and the full return to field control.
    Cue{game::Id::FF6, 17, -2, 72, L"sc_e_0017_5", L"Narshe Locke enters cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 17, -2, 119, L"sc_e_0017_5", L"Narshe Locke jumps in surprise cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 17, -2, 164, L"sc_e_0017_5", L"Narshe Locke wags finger cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 318, -2, 39, L"sc_e_0017_6", L"Narshe Locke reaches Terra cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 318, 10, 89, L"sc_e_0017_6", L"Narshe Guard Leader approaches cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 318, 15, 164, L"sc_e_0017_6", L"Narshe moogles approach cue", CueTrigger::Move, L"mo_ff6_p011"},
    Cue{game::Id::FF6, 318, 15, 198, L"sc_e_0017_6", L"Narshe moogles roll cue", CueTrigger::Lerp, L"mo_ff6_p011"},
    Cue{game::Id::FF6, 584, 64, 45, L"sc_e_0017_7", L"Narshe Mog introduces defense cue", CueTrigger::Move, L"mo_ff6_p011"},
    Cue{game::Id::FF6, 318, 0, 6, L"sc_e_0017_8", L"Narshe moogle parties cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 318, -2, 157, L"sc_e_0018_2", L"Narshe Locke checks Terra cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 318, -2, 195, L"sc_e_0018_2", L"Narshe Locke carries Terra cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -2, 39, L"sc_e_0018_3", L"Narshe Locke carries Terra down passage cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -1, 84, L"sc_e_0018_3", L"Narshe Locke puts Terra down cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -2, 101, L"sc_e_0018_3", L"Narshe Locke finds switch cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -2, 113, L"sc_e_0018_3", L"Narshe Locke operates switch cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, 353, 39, L"sc_e_0018_4", L"Narshe cliff opens cue", CueTrigger::CueAnim, {}, {}, 0, 1.5, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 322, -2, 55, L"sc_e_0018_5", L"Narshe Locke returns to Terra cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -1, 68, L"sc_e_0018_5", L"Narshe Terra raises her head cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -2, 84, L"sc_e_0018_5", L"Narshe Locke reacts cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -1, 109, L"sc_e_0018_5", L"Narshe Terra bows her head cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 322, -2, 149, L"sc_e_0018_5", L"Narshe pair leave the mines cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, -1001, 65, L"sc_e_0018_4", L"Narshe Terra steps through wall cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, 353, 73, L"sc_e_0018_4", L"Narshe cliff closes cue", CueTrigger::CueAnim, {}, {}, 0, 1.5, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 3, -1001, 86, L"sc_e_0018_4", L"Narshe Terra crosses town cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The first two shadow actors have authored routes as the mountainside
    // fades back in. The summit sighting and confrontation use puppet tracks.
    Cue{game::Id::FF6, 334, 0, 3, L"sc_e_0052", L"Kolts first shadow cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 334, 0, 3, L"sc_e_0053", L"Kolts second shadow cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 343, 2, 15, L"sc_e_0054", L"Kolts figure jumps ledges cue", CueTrigger::Lerp, L"mo_ff6_n044_c00"},
    Cue{game::Id::FF6, 343, 0, 21, L"sc_e_0054", L"Kolts party moves toward figure cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, 2, 36, L"sc_e_0054", L"Kolts figure blocks trail cue", CueTrigger::Move, L"mo_ff6_n044_c00"},
    Cue{game::Id::FF6, 343, 2, 48, L"sc_e_0055", L"Kolts Vargas leaps cue", CueTrigger::Lerp, L"mo_ff6_n044_c00"},
    Cue{game::Id::FF6, 343, -5, 64, L"sc_e_0055", L"Kolts party knocked back cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -2, 100, L"sc_e_0055", L"Kolts Locke raises hand cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The battle returns to a separate field script before the brothers talk.
    Cue{game::Id::FF6, 343, 0, 3, L"sc_e_0055_1", L"Kolts after battle cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 343, -5, 80, L"sc_e_0055_1", L"Kolts Edgar gets up cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -6, 92, L"sc_e_0055_1", L"Kolts Sabin startles cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -2, 107, L"sc_e_0055_1", L"Kolts Locke gets up cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -1, 122, L"sc_e_0055_1", L"Kolts Terra gets up cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -6, 136, L"sc_e_0055_1", L"Kolts Sabin folds arms cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -6, 150, L"sc_e_0055_1", L"Kolts Sabin laughs cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -5, 185, L"sc_e_0055_1", L"Kolts Edgar looks around cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -6, 217, L"sc_e_0055_1", L"Kolts Sabin raises arms cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -6, 252, L"sc_e_0055_1", L"Kolts brothers nod cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 343, -1, 278, L"sc_e_0055_1", L"Kolts party regroups cue", CueTrigger::Lerp, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // Both continuations of Banon's decision stage the wounded messenger.
    Cue{game::Id::FF6, 67, 6, 148, L"sc_e_0062_1", L"Returners wounded messenger enters cue", CueTrigger::Lerp, L"mo_ff6_n029_c00", {}, 0, 3},
    Cue{game::Id::FF6, 67, 6, 158, L"sc_e_0062_1", L"Returners wounded messenger falls cue", CueTrigger::CueAnim, L"mo_ff6_n029_c00"},
    Cue{game::Id::FF6, 67, 39, 186, L"sc_e_0062_1", L"Returners gather around messenger cue", CueTrigger::Lerp, L"mo_ff6_p017"},
    Cue{game::Id::FF6, 67, 40, 276, L"sc_e_0062_1", L"Returners Locke moves away cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 67, 41, 299, L"sc_e_0062_1", L"Returners Edgar frets cue", CueTrigger::PlayAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 67, 6, 459, L"sc_e_0062_2", L"Returners wounded messenger enters cue", CueTrigger::Lerp, L"mo_ff6_n029_c00"},
    Cue{game::Id::FF6, 67, 6, 475, L"sc_e_0062_2", L"Returners wounded messenger falls cue", CueTrigger::CueAnim, L"mo_ff6_n029_c00"},
    Cue{game::Id::FF6, 67, 39, 544, L"sc_e_0062_2", L"Returners gather around messenger cue", CueTrigger::Lerp, L"mo_ff6_p017"},
    Cue{game::Id::FF6, 67, 40, 608, L"sc_e_0062_2", L"Returners Locke moves away cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 67, 41, 641, L"sc_e_0062_2", L"Returners Edgar frets cue", CueTrigger::PlayAnim, L"mo_ff6_p005"},

    // The river's other fights load directly. Only Ultros has a field actor
    // that approaches the raft while the party is still on the map.
    Cue{game::Id::FF6, 347, 6, 157, L"sc_e_0143_1", L"Lethe Ultros approaches cue", CueTrigger::MoveTo, L"mo_ff6_n041_c00"},

    // Banon's party is refused at the Narshe gate. The second patrol approach
    // and the retreat are distinct puppet tracks within the same encounter.
    Cue{game::Id::FF6, 3, 137, 58, L"sc_e_0088", L"Narshe guards approach Banon cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, -1, 76, L"sc_e_0088", L"Narshe Terra and companions spread out cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 3, 137, 95, L"sc_e_0088", L"Narshe guards step closer cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, -15, 106, L"sc_e_0088", L"Narshe Banon knocked back cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 3, -5, 113, L"sc_e_0088", L"Narshe Edgar steps forward cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 3, -5, 123, L"sc_e_0088", L"Narshe Edgar knocked back cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 3, -1, 153, L"sc_e_0088", L"Narshe Terra lowers her head cue", CueTrigger::PlayAnim, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 3, 137, 171, L"sc_e_0088", L"Narshe guards march away cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, 137, 244, L"sc_e_0088", L"Narshe guards come back cue", CueTrigger::Move, L"mo_ff6_n043_c00"},
    Cue{game::Id::FF6, 3, -1001, 266, L"sc_e_0088", L"Narshe guards drive party back cue", CueTrigger::Route, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The demonstration follows the light's first visible run and the party's
    // ensuing conversation. Route instructions stay in the Puzzle Guide.
    Cue{game::Id::FF6, 320, 9, 40, L"sc_e_0090", L"Narshe cave light traces path cue", CueTrigger::Move, L"mo_ff6_b065_c00"},
    Cue{game::Id::FF6, 320, -1, 85, L"sc_e_0090", L"Narshe cave party steps out cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 320, -1, 109, L"sc_e_0090", L"Narshe cave party regroups cue", CueTrigger::Move, L"mo_ff6_p001"},

    // Sabin's first entrance continues across three Doma scenes. Puppet IDs
    // distinguish the two camp soldiers, Kefka, and the approaching captain.
    Cue{game::Id::FF6, 350, -1001, 59, L"sc_e_0099", L"Imperial Camp Sabin watches cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 17, 86, L"sc_e_0099", L"Imperial Camp soldiers meet cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 17, 104, L"sc_e_0099", L"Imperial Camp soldier glances cue", CueTrigger::CueAnim, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 18, 143, L"sc_e_0099", L"Imperial Camp Kefka arrives cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 16, 161, L"sc_e_0099", L"Imperial Camp guard steps forward cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 18, 185, L"sc_e_0099", L"Imperial Camp Kefka approaches cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 18, 202, L"sc_e_0099", L"Imperial Camp Kefka leaves cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 17, 212, L"sc_e_0099", L"Imperial Camp guard looks around cue", CueTrigger::CueAnim, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 19, 231, L"sc_e_0099", L"Imperial Camp captain arrives cue", CueTrigger::Move, L"mo_ff6_n079_c00"},
    Cue{game::Id::FF6, 350, 16, 271, L"sc_e_0099", L"Imperial Camp soldiers march off cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, -1001, 284, L"sc_e_0099", L"Imperial Camp Sabin straightens cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 75, 0, 3, L"sc_e_0099_1", L"Imperial Camp Doma exterior cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 75, 36, 102, L"sc_e_0099_1", L"Imperial Camp captain raises arms cue", CueTrigger::CueAnim, L"mo_ff6_n079_c00"},
    Cue{game::Id::FF6, 75, 36, 124, L"sc_e_0099_1", L"Imperial Camp troops charge cue", CueTrigger::Move, L"mo_ff6_n079_c00"},
    Cue{game::Id::FF6, 75, 37, 182, L"sc_e_0099_1", L"Imperial Camp troops fan out cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 75, 37, 264, L"sc_e_0099_1", L"Imperial Camp soldier falls cue", CueTrigger::Lerp, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 76, 28, 54, L"sc_e_0099_2", L"Imperial Camp sentry runs up cue", CueTrigger::Move, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 76, 27, 62, L"sc_e_0099_2", L"Imperial Camp sentry lowers head cue", CueTrigger::CueAnim, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 76, -1001, 99, L"sc_e_0099_2", L"Imperial Camp swordsman enters cue", CueTrigger::MoveTo, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 76, -1001, 126, L"sc_e_0099_2", L"Imperial Camp swordsman raises a hand cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 76, -1001, 143, L"sc_e_0099_2", L"Imperial Camp swordsman heads out cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 75, 19, 42, L"sc_e_0099_3", L"Imperial Camp Doma gate opens cue", CueTrigger::CueAnim, {}, {}, 0, 1.5, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 75, 48, 60, L"sc_e_0099_3", L"Imperial Camp sentries part cue", CueTrigger::Lerp, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 75, 19, 84, L"sc_e_0099_3", L"Imperial Camp Doma gate closes cue", CueTrigger::CueAnim, {}, {}, 0, 1.5, CueEvidence::TileFrame},

    // Both Leo scenes use their own soldier placements. The messenger is
    // visible here. The pigeon is mentioned by the native dialogue.
    Cue{game::Id::FF6, 350, -1001, 52, L"sc_e_0114", L"Imperial Camp Sabin ducks to listen cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 27, 63, L"sc_e_0114", L"Imperial Camp soldier approaches Leo cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 26, 72, L"sc_e_0114", L"Imperial Camp Leo faces a soldier cue", CueTrigger::PlayAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 26, 79, L"sc_e_0114", L"Imperial Camp Leo lowers his head cue", CueTrigger::CueAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 27, 95, L"sc_e_0114", L"Imperial Camp first soldier leaves cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 28, 124, L"sc_e_0114", L"Imperial Camp messenger hurries in cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 26, 133, L"sc_e_0114", L"Imperial Camp Leo turns to messenger cue", CueTrigger::CueAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 28, 142, L"sc_e_0114", L"Imperial Camp messenger steps closer cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 26, 149, L"sc_e_0114", L"Imperial Camp Leo nods cue", CueTrigger::PlayAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 26, 152, L"sc_e_0114", L"Imperial Camp Leo lowers his head cue", CueTrigger::CueAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 28, 189, L"sc_e_0114", L"Imperial Camp messenger leaves cue", CueTrigger::Lerp, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 26, 194, L"sc_e_0114", L"Imperial Camp Leo walks away cue", CueTrigger::Move, L"mo_ff6_p020"},

    Cue{game::Id::FF6, 350, -1001, 45, L"sc_e_0115", L"Imperial Camp Sabin ducks to listen cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 30, 58, L"sc_e_0115", L"Imperial Camp Kefka heads to river cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 31, 71, L"sc_e_0115", L"Imperial Camp Leo approaches Kefka cue", CueTrigger::Move, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 31, 85, L"sc_e_0115", L"Imperial Camp Leo looks back cue", CueTrigger::CueAnim, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 31, 97, L"sc_e_0115", L"Imperial Camp Leo walks away cue", CueTrigger::Lerp, L"mo_ff6_p020"},
    Cue{game::Id::FF6, 350, 32, 116, L"sc_e_0115", L"Imperial Camp a soldier approaches cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 30, 124, L"sc_e_0115", L"Imperial Camp Kefka meets the soldier cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 32, 151, L"sc_e_0115", L"Imperial Camp first soldier leaves cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, -1001, 165, L"sc_e_0115", L"Imperial Camp Sabin confronts Kefka cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // The poison scene shows Kefka bending over the bank. Doma's visible
    // reactions begin after the native cut to the castle grounds.
    Cue{game::Id::FF6, 350, 30, 70, L"sc_e_0118", L"Imperial Camp Kefka heads off cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 30, 40, L"sc_e_0118_1", L"Imperial Camp Kefka approaches the water cue", CueTrigger::Lerp, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 30, 49, L"sc_e_0118_1", L"Imperial Camp Kefka bends over the water cue", CueTrigger::CueAnim, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 350, 30, 56, L"sc_e_0118_1", L"Imperial Camp Kefka leaves the bank cue", CueTrigger::Lerp, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 75, 0, 4, L"sc_e_0118_2", L"Imperial Camp poison cut to Doma cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 75, 72, 149, L"sc_e_0118_2", L"Imperial Camp first Doman falls cue", CueTrigger::PlayAnim, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 75, 73, 167, L"sc_e_0118_2", L"Imperial Camp another Doman falls cue", CueTrigger::Lerp, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 75, 75, 193, L"sc_e_0118_2", L"Imperial Camp more Doman guards fall cue", CueTrigger::PlayAnim, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 75, 77, 226, L"sc_e_0118_2", L"Imperial Camp Doman staggers and falls cue", CueTrigger::PlayAnim, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 75, 78, 242, L"sc_e_0118_2", L"Imperial Camp distant Doman falls cue", CueTrigger::PlayAnim, L"mo_ff6_n078_c01"},

    // The king is already in position when the throne room fades in. The
    // scene animates Cyan's reaction and the sentry's arrival and departure.
    Cue{game::Id::FF6, 76, 2, 26, L"sc_e_0119", L"Imperial Camp Doma sentry runs to Cyan cue", CueTrigger::Move, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 76, -1001, 38, L"sc_e_0119", L"Imperial Camp Cyan rushes to throne room cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 83, 0, 3, L"sc_e_0119_1", L"Imperial Camp Doma throne room reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 83, -1001, 60, L"sc_e_0119_1", L"Imperial Camp Cyan approaches the king cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 83, -1001, 78, L"sc_e_0119_1", L"Imperial Camp Cyan bows beside the king cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 83, -1001, 92, L"sc_e_0119_1", L"Imperial Camp Cyan trembles by the king cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 83, -1001, 100, L"sc_e_0119_1", L"Imperial Camp Cyan lowers head after king dies cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 83, 3, 108, L"sc_e_0119_1", L"Imperial Camp sentry rushes to the throne cue", CueTrigger::Move, L"mo_ff6_n078_c01"},
    Cue{game::Id::FF6, 83, 3, 142, L"sc_e_0119_1", L"Imperial Camp throne room sentry departs cue", CueTrigger::Move, L"mo_ff6_n078_c01"},

    // The room continues under sc_e_0120 after the entry script transfers
    // the party. The boy shifts while still in his fallen pose.
    Cue{game::Id::FF6, 81, -1001, 38, L"sc_e_0120", L"Imperial Camp Cyan runs to his wife cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 81, -1001, 59, L"sc_e_0120", L"Imperial Camp Cyan bows over his wife cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 81, -1001, 74, L"sc_e_0120", L"Imperial Camp Cyan goes to the boy cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 81, 3, 85, L"sc_e_0120", L"Imperial Camp Cyan's son shifts cue", CueTrigger::Move, L"mo_ff6_n006_c00"},
    Cue{game::Id::FF6, 81, -1001, 92, L"sc_e_0120", L"Imperial Camp Cyan bends beside his son cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 81, -3, 101, L"sc_e_0120", L"Imperial Camp Cyan trembles beside his family cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 81, -1001, 115, L"sc_e_0120", L"Imperial Camp Cyan rushes out of his quarters cue", CueTrigger::Lerp, L"mo_ff6_p003"},

    // The native transport state changes before the fade. The two visible
    // boarding jumps and Shadow's optional tracks are separate visual beats.
    Cue{game::Id::FF6, 350, 0, 10, L"sc_e_0128_1", L"Imperial Camp armor scene return cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 350, 340, 203, L"sc_e_0128_1", L"Imperial Camp Shadow steps aside cue", CueTrigger::Move, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 350, 299, 213, L"sc_e_0128_1", L"Imperial Camp Cyan bows to Sabin cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 350, 298, 227, L"sc_e_0128_1", L"Imperial Camp Sabin looks aside cue", CueTrigger::PlayAnim, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 299, 260, L"sc_e_0128_1", L"Imperial Camp Cyan and Sabin startle cue", CueTrigger::PlayAnim, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 350, 298, 296, L"sc_e_0128_1", L"Imperial Camp Sabin leads through tents cue", CueTrigger::Lerp, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 340, 321, L"sc_e_0128_1", L"Imperial Camp Shadow scouts ahead cue", CueTrigger::Lerp, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 350, 299, 328, L"sc_e_0128_1", L"Imperial Camp Cyan catches up at armor cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 350, 299, 342, L"sc_e_0128_1", L"Imperial Camp Cyan catches up at armor cue", CueTrigger::Move, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 350, 340, 355, L"sc_e_0128_1", L"Imperial Camp Shadow darts away cue", CueTrigger::Move, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 350, 299, 398, L"sc_e_0128_1", L"Imperial Camp Cyan jumps into armor cue", CueTrigger::Lerp, L"mo_ff6_p003"},
    Cue{game::Id::FF6, 350, 298, 417, L"sc_e_0128_1", L"Imperial Camp Sabin backs away from armor cue", CueTrigger::Move, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 298, 427, L"sc_e_0128_1", L"Imperial Camp Sabin bristles at Cyan cue", CueTrigger::PlayAnim, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 298, 438, L"sc_e_0128_1", L"Imperial Camp Sabin laughs at armor cue", CueTrigger::CueAnim, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 298, 450, L"sc_e_0128_1", L"Imperial Camp Sabin jumps into armor cue", CueTrigger::Lerp, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 350, 299, 466, L"sc_e_0128_1", L"Imperial Camp Cyan circles in armor cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 70, 528, L"sc_e_0128_1", L"Imperial Camp guard hurries toward armor cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 340, 548, L"sc_e_0128_1", L"Imperial Camp Shadow reappears in camp cue", CueTrigger::Show, L"mo_ff6_p004"},
    Cue{game::Id::FF6, 350, 299, 561, L"sc_e_0128_1", L"Imperial Camp Cyan rushes down the path cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 70, 605, L"sc_e_0128_1", L"Imperial Camp armor flings a guard aside cue", CueTrigger::Lerp, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 71, 614, L"sc_e_0128_1", L"Imperial Camp soldiers fall in the rush cue", CueTrigger::Lerp, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 350, 298, 660, L"sc_e_0128_1", L"Imperial Camp Sabin follows in the other armor cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 340, 725, L"sc_e_0128_1", L"Imperial Camp Shadow moves to rejoin cue", CueTrigger::MoveTo, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 350, 298, 734, L"sc_e_0128_1", L"Imperial Camp armor rounds the bend cue", CueTrigger::Move, {}, {}, 0, 0, CueEvidence::PlayerDraw},

    // First audience in the throne room. Each row describes a visible beat;
    // closely spaced or synchronized gestures belong to the same beat.
    Cue{game::Id::FF6, 34, -1001, 69, L"sc_e_0026", L"Figaro first audience approach cue", CueTrigger::Route, {}, {}, 0, 1.0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 34, 30, 83, L"sc_e_0026", L"Figaro first audience Terra steps aside cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 34, 29, 88, L"sc_e_0026", L"Figaro first audience Locke bows cue", CueTrigger::CueAnim, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 34, 19, 111, L"sc_e_0026", L"Figaro first audience king turns cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 19, 123, L"sc_e_0026", L"Figaro first audience king walks and bows cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 30, 142, L"sc_e_0026", L"Figaro first audience Terra blinks cue", CueTrigger::CueAnim, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 34, 19, 183, L"sc_e_0026", L"Figaro first audience king raises finger cue", CueTrigger::PlayAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 19, 200, L"sc_e_0026", L"Figaro first audience Edgar steps down cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 19, 218, L"sc_e_0026", L"Figaro first audience mutual bows cue", CueTrigger::CueAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 29, 258, L"sc_e_0026", L"Figaro first audience Locke leaves cue", CueTrigger::MoveTo, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 34, 19, 267, L"sc_e_0026", L"Figaro first audience Edgar moves alongside cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 30, 280, L"sc_e_0026", L"Figaro first audience Terra steps back cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 34, 19, 290, L"sc_e_0026", L"Figaro first audience finger count cue", CueTrigger::PlayAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 19, 297, L"sc_e_0026", L"Figaro first audience Edgar moves away cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 34, 30, 305, L"sc_e_0026", L"Figaro first audience Terra follows cue", CueTrigger::Move, L"mo_ff6_p001"},
    Cue{game::Id::FF6, 34, 19, 328, L"sc_e_0026", L"Figaro first audience Edgar leaves cue", CueTrigger::CueAnim, L"mo_ff6_p005"},

    // The High Priestess introduces the actual flashback on the next map.
    Cue{game::Id::FF6, 28, 0, 4, L"sc_e_0028_1", L"Figaro brothers memory opens cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 28, 33, 57, L"sc_e_0028_1", L"Figaro brother approaches cue", CueTrigger::MoveTo, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 28, 32, 64, L"sc_e_0028_1", L"Figaro Edgar turns to brother cue", CueTrigger::CueAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 28, 33, 73, L"sc_e_0028_1", L"Figaro brother winks cue", CueTrigger::PlayAnim, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 28, 32, 86, L"sc_e_0028_1", L"Figaro brothers shift position cue", CueTrigger::Move, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 28, 32, 103, L"sc_e_0028_1", L"Figaro Edgar lowers head cue", CueTrigger::CueAnim, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 28, 32, 105, L"sc_e_0028_1", L"Figaro Edgar walks away cue", CueTrigger::Lerp, L"mo_ff6_p005"},
    Cue{game::Id::FF6, 28, 33, 123, L"sc_e_0028_1", L"Figaro brother closes eyes cue", CueTrigger::CueAnim, L"mo_ff6_p006"},
    Cue{game::Id::FF6, 27, 0, 3, L"sc_e_0028_2", L"Figaro priestess memory return cue", CueTrigger::FadeIn},

    // The messenger arrives on the throne-room map. Kefka's entrance and
    // the subsequent audience use two separate outdoor scripts.
    Cue{game::Id::FF6, 34, 20, 38, L"sc_e_0029", L"Figaro Kefka messenger cue", CueTrigger::Move, L"mo_ff6_n001_c00"},
    Cue{game::Id::FF6, 21, 279, 62, L"sc_e_0029_1", L"Figaro Kefka arrives cue", CueTrigger::Move, L"mo_ff6_p018", {}, 0, 2.0},
    Cue{game::Id::FF6, 21, 279, 85, L"sc_e_0029_1", L"Figaro Kefka angry advance cue", CueTrigger::Lerp, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 279, 94, L"sc_e_0029_1", L"Figaro Kefka raises hands cue", CueTrigger::PlayAnim, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 277, 112, L"sc_e_0029_1", L"Figaro Kefka soldiers clean boots cue", CueTrigger::Move, L"mo_ff6_p021"},
    Cue{game::Id::FF6, 21, 279, 151, L"sc_e_0029_1", L"Figaro Kefka laughs at soldiers cue", CueTrigger::PlayAnim, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 342, 180, L"sc_e_0029_1", L"Figaro Kefka guard steps aside cue", CueTrigger::Move, L"mo_ff6_n001_c00"},
    Cue{game::Id::FF6, 21, 279, 200, L"sc_e_0029_1", L"Figaro Kefka enters courtyard cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 279, 113, L"sc_e_0032", L"Figaro Kefka audience departure cue", CueTrigger::Move, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 279, 123, L"sc_e_0032", L"Figaro Kefka parting laugh cue", CueTrigger::PlayAnim, L"mo_ff6_p018"},

    // The fire reveal follows Locke's rest scene. The dive and pursuit
    // continue under separate scripts on the mechanism and world maps.
    Cue{game::Id::FF6, 30, 27, 80, L"sc_e_0035", L"Figaro fire Locke paces cue", CueTrigger::Move, L"mo_ff6_p002"},
    Cue{game::Id::FF6, 21, 226, 53, L"sc_e_0035_2", L"Figaro fire courtyard flames cue", CueTrigger::CueAnim, {}, {}, 0, 2.0, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 21, 272, 267, L"sc_e_0036", L"Figaro fire Kefka laughs cue", CueTrigger::PlayAnim, L"mo_ff6_p018"},
    Cue{game::Id::FF6, 21, 553, 297, L"sc_e_0036", L"Figaro fire chocobo escape cue", CueTrigger::Lerp, {}, {}, 0, 1.0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 1, 211, 39, L"sc_e_0036_2", L"Figaro fire castle sinks cue", CueTrigger::PlayAnim, L"mo_ff6_b061_c00"},
    Cue{game::Id::FF6, 21, 272, 56, L"sc_e_0036_3", L"Figaro fire Kefka stands cue", CueTrigger::PlayAnim, L"mo_ff6_p018"},

    // Each password branch has its own staging. Tile 15 animates the hidden wall.
    Cue{game::Id::FF6, 38, 0, 10, L"sc_e_0076_1", L"South Figaro wrong password return cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 60, 1, 33, L"sc_e_0076", L"South Figaro boy walks to wall cue", CueTrigger::Lerp, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 60, 15, 46, L"sc_e_0076", L"South Figaro hidden wall opens cue", CueTrigger::CueAnim, {}, {}, 0, 1, CueEvidence::TileFrame},
    Cue{game::Id::FF6, 60, 1, 38, L"sc_e_0076", L"South Figaro boy steps back cue", CueTrigger::Lerp, {}, {}, 0, 1, CueEvidence::PlayerDraw},

    // The first sighting begins in the hall, cuts into the cell for the
    // interrogation, and ends back with Locke in the hall.
    Cue{game::Id::FF6, 48, -1001, 14, L"sc_e_0078", L"South Figaro Locke approaches cell cue", CueTrigger::MoveTo, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 48, -1001, 22, L"sc_e_0078", L"South Figaro Locke peers into cell cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 0, 3, L"sc_e_0078_1", L"South Figaro prisoner and guards cue", CueTrigger::FadeIn},
    Cue{game::Id::FF6, 50, 5, 71, L"sc_e_0078_1", L"South Figaro guard turns toward cell cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 4, 102, L"sc_e_0078_1", L"South Figaro guard laughs cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 10, 109, L"sc_e_0078_1", L"South Figaro prisoner lowers head cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 4, 119, L"sc_e_0078_1", L"South Figaro guard steps toward prisoner cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 4, 120, L"sc_e_0078_1", L"South Figaro guard raises hand cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 10, 127, L"sc_e_0078_1", L"South Figaro prisoner looks aside cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 4, 141, L"sc_e_0078_1", L"South Figaro guard steps away cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 5, 153, L"sc_e_0078_1", L"South Figaro second guard lifts hand cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 4, 162, L"sc_e_0078_1", L"South Figaro guard leaves cell cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 10, 169, L"sc_e_0078_1", L"South Figaro prisoner falls cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 48, -1001, 122, L"sc_e_0078_2", L"South Figaro Locke jumps back cue", CueTrigger::Lerp, {}, {}, 0, 1, CueEvidence::PlayerDraw},

    // The rescue has its own Celes puppet. It can start from any of Locke's
    // three visible costumes. Observe movement on that exact native actor.
    Cue{game::Id::FF6, 50, -1001, 79, L"sc_e_0079", L"South Figaro Locke approaches Celes cue", CueTrigger::Route, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 11, 91, L"sc_e_0079", L"South Figaro Celes slumps cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, -1001, 115, L"sc_e_0079", L"South Figaro Locke steps back from Celes cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 11, 147, L"sc_e_0079", L"South Figaro Celes takes steps cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, 11, 174, L"sc_e_0079", L"South Figaro Celes closes eyes cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, -1001, 194, L"sc_e_0079", L"South Figaro Locke winks cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, -1001, 201, L"sc_e_0079", L"South Figaro Locke raises hand cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 50, -1001, 241, L"sc_e_0079", L"South Figaro pair exits cell cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw},

    // The two early noises are sound-only. The cave actually shakes during
    // the last encounter sequence, then Locke walks on after the battle.
    Cue{game::Id::FF6, 626, 0, 3, L"sc_e_0086", L"South Figaro cave starts shaking cue", CueTrigger::Shake, {}, {}, 0, 0, CueEvidence::Draw, false, 329},
    Cue{game::Id::FF6, 626, 0, 17, L"sc_e_0086", L"South Figaro cave shakes again cue", CueTrigger::Shake, {}, {}, 0, 0, CueEvidence::Draw, false, 329},
    Cue{game::Id::FF6, 626, -1001, 25, L"sc_e_0086_1", L"South Figaro Locke walks on in cave cue", CueTrigger::Move, {}, {}, 0, 1, CueEvidence::PlayerDraw, false, 329},
