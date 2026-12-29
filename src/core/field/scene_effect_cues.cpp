#include "field_api.h"
#include "field_internal.h"
#include "map_state.h"
#include "../core.h"
#include "../dialogue/dialogue.h"
#include "../displayed_ui.h"
#include "../fieldnav/map_transition.h"
#include "../frame.h"
#include "../hooks.h"
#include "../modtext.h"
#include "../refs.h"
#include "../say.h"
#include "../system/system.h"
#include "../ui/preferences.h"
#include "../unity.h"
#include <algorithm>
#include <array>
#include <cstdint>
#include <string_view>

namespace ffpr::dialogue {
namespace {
ref::Class kPuppet{"Last.Interpreter.Instructions", "Puppet"};
ref::Method mPlayAnim{kPuppet, "PlayAnim", 1}, mShow{kPuppet, "Show", 1};
ref::Class kMotionPuppet{"Last.Interpreter.Instructions", "Puppet", game::kFF5 | game::kFF6};
ref::Method mSetPos{kMotionPuppet, "SetPos", 1}, mMove{kMotionPuppet, "Move", 1}, mCueAnim{kMotionPuppet, "CueAnim", 1};
ref::Method mLerp{kMotionPuppet, "Lerp", 1};
ref::Method mMoveTo{kMotionPuppet, "MoveTo", 1}, mRoute{kMotionPuppet, "Route", 1};
ref::Class kSceneSpritePuppet{"Last.Interpreter.Instructions", "Puppet", game::kFF5 | game::kFF6};
ref::Method mLookAt{kSceneSpritePuppet, "LookAt", 1}, mHide{kSceneSpritePuppet, "Hide", 1};
ref::Class kFlightPuppet{"Last.Interpreter.Instructions", "Puppet", game::kFF2 | game::kFF4 | game::kFF5};
ref::Method mMoveBirdView{kFlightPuppet, "MoveBirdView", 1};
ref::Class kFader{"Last.Interpreter.Instructions", "External.Fader", game::kFF4 | game::kFF5 | game::kFF6};
ref::Method mColorFade{kFader, "ColorFade", 1};
ref::Class kSceneFader{"Last.Interpreter.Instructions", "External.Fader", game::kFF5 | game::kFF6};
ref::Method mFadeIn{kSceneFader, "FadeIn", 1}, mFlash{kSceneFader, "Flash", 1};
ref::Class kSceneMisc{"Last.Interpreter.Instructions", "External.Misc", game::kFF5 | game::kFF6};
ref::Method mShake{kSceneMisc, "Shake", 1};
ref::Class kPuppetStage{"Last.Interpreter.Instructions", "External.Puppet", game::kFF6};
ref::Method mExecPuppet{kPuppetStage, "ExecPuppet", 1};
ref::Class kAssignedRoute{"Last.Interpreter.Instructions", "External.Misc", game::kFF6};
ref::Method mAssignMoveRoute{kAssignedRoute, "AssignMoveRoute", 1};
ref::Method mRouteFieldEntity{::field::r::kFieldController, "GetFieldEntity", 1};
ref::Class kScreenEffect{"Last.Interpreter.Instructions", "External.Misc", game::kFF5};
ref::Method mScreenEffect{kScreenEffect, "ScreenEffect", 1};
ref::Class kFlightScene{"Last.Interpreter.Instructions", "External.AirShipAutoManipulate", game::kFF6};
ref::Method mStartFlight{kFlightScene, "StartAirShipAutoManipulate", 1};
ref::Class kBirdFlight{"Last.Map", "BirdViewAirShipAutoMoveController", game::kFF6};
ref::Class kCore{"Last.Interpreter", "Core"}, kPuppetCore{"Last.Interpreter", "PuppetCore"};
ref::Method mFirstClock{kCore, "IsFirstClock", 0}, mProgramCounter{kCore, "get_pc", 0};
ref::Field fCoreId{kCore, "<coreID>k__BackingField"};
ref::Field fActorId{kPuppetCore, "<entityID>k__BackingField"}, fActor{kPuppetCore, "<entity>k__BackingField"};
ref::Class kIntegrator{"Last.Interpreter", "Integrator"};
ref::Field fCores{kIntegrator, "cores"}, fScript{kIntegrator, "<scriptName>k__BackingField"};
ref::Field fField{kIntegrator, "isFieldScript"}, fWorking{kIntegrator, "working"}, fPause{kIntegrator, "isPauseScript"};
ref::Class kEffect{"Last.Entity.Field", "FieldEffectParticleEntity"};
ref::Class kSceneActorSprite{"Last.Entity.Field", "FieldSpriteEntity", game::kFF5};
ref::Class kSceneFieldEntity{"Last.Entity.Field", "FieldEntity", game::kFF5 | game::kFF6};
ref::Class kSceneScrollTarget{"Last.Entity.Field", "FieldScrollDummyEntity", game::kFF5 | game::kFF6};
ref::Field fSceneDirection{kSceneFieldEntity, "directionVector"}, fSceneAlpha{kSceneFieldEntity, "fadeAlpha"};
ref::Field fSceneFadeStatus{kSceneFieldEntity, "currentFadeStatus"};
ref::Field fPlaying{kEffect, "isPlaying"}, fParticles{kEffect, "particleArray"};
ref::Class kParticle{"UnityEngine", "ParticleSystem"}, kParticleRenderer{"UnityEngine", "ParticleSystemRenderer"};
ref::Method mParticleCount{kParticle, "get_particleCount", 0};
ref::Class kTileAnim{"Last.Entity.Field", "FieldTileAnimRegionEntity", game::kFF5 | game::kFF6};
ref::Method mTileAnimFrame{kTileAnim, "GetElapsedFrame", 0};

enum class CueTrigger : std::uint8_t {
    PlayAnim, Show, MoveBirdView, ColorFade, SetPos, Move, Lerp, MoveTo, Route, CueAnim,
    Shake, FadeIn, Flash, ScreenEffect, LookAt, Hide, StartFlight, AssignMoveRoute, ExecPuppet
};
enum class CueEvidence { Draw, TileFrame, NativeStart, PlayerDraw, FadeFinish, CameraMove, SpriteShow };
struct Cue {
    game::Id title;
    int map, actor, instruction;
    std::wstring_view script, text;
    CueTrigger trigger = CueTrigger::PlayAnim;
    std::wstring_view art{}, pose{};
    double settle_seconds = 0;
    double observe_seconds = 0;
    CueEvidence evidence = CueEvidence::Draw;
    bool gameplay_opening = false;
    int alternate_map = 0;
    int route_actor = 0;
};
// The planet fracture is the largest inspected prefab in this registry.
// Only eight emitters are checked on any one owner frame.
constexpr int scene_emitter_limit = 74;

// Selected native animation and display commands from the frozen field corpus. A clip
// can share an actor with a setup, repeat or alternate script on the same map.
constexpr std::array cues{
    Cue{game::Id::FF1, 1, 204, 70, L"sc_e_0015_1", L"Canal excavation cue"},
    Cue{game::Id::FF1, 1, 102, 86, L"sc_e_0015_1", L"Canal water plume cue", CueTrigger::PlayAnim, L"mo_ff1_e009_c00"},
    Cue{game::Id::FF1, 80, 28, 120, L"sc_e_0021_2", L"Crystal altar restoration cue", CueTrigger::PlayAnim, L"mo_ff1_b022_c03"},
    Cue{game::Id::FF1, 87, 39, 115, L"sc_e_0023_2", L"Crystal altar restoration cue", CueTrigger::PlayAnim, L"mo_ff1_b022_c02"},
    Cue{game::Id::FF1, 1, 91, 91, L"sc_e_0025_2", L"Levistone sand cue"},
    Cue{game::Id::FF1, 1, 203, 178, L"sc_e_0025_2", L"Levistone airship rise cue", CueTrigger::PlayAnim, L"mo_ff1_v001_c00"},
    Cue{game::Id::FF1, 60, 119, 56, L"sc_e_0028", L"Fairy release lights cue"},
    Cue{game::Id::FF1, 52, 67, 46, L"sc_e_0030", L"Onrac woman vanishes cue", CueTrigger::PlayAnim, L"mo_ff1_n029_c00"},
    Cue{game::Id::FF1, 98, 19, 59, L"sc_e_0031_1", L"Onrac barrel surfaces cue", CueTrigger::PlayAnim, L"mo_ff1_v005_c00"},
    Cue{game::Id::FF1, 96, 26, 111, L"sc_e_0036_2", L"Crystal altar restoration cue", CueTrigger::PlayAnim, L"mo_ff1_b022_c00"},
    Cue{game::Id::FF1, 112, 9, 109, L"sc_e_0037_2", L"Crystal altar restoration cue", CueTrigger::PlayAnim, L"mo_ff1_b022_c01"},
    Cue{game::Id::FF1, 72, 123, 153, L"sc_e_0038", L"Black Crystal fusion cue"},
    // The slab was hidden under the white flash. Describe its absence once
    // the party leader is drawn facing the opening after the fade.
    Cue{game::Id::FF1, 115, -1001, 51, L"sc_e_0039", L"Lute slab disappears cue", CueTrigger::PlayAnim, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF1, 123, 1, 18, L"sc_e_0001_5", L"Opening crystals glow cue"},
    Cue{game::Id::FF1, 127, 3, 67, L"sc_e_0044_3", L"Ending title card cue", CueTrigger::Show, L"mo_ff1_e113_c00"},
    Cue{game::Id::FF2, 1, 333, 31, L"sc_e_0074", L"Mysidian seal light cue"},
    Cue{game::Id::FF2, 1, 335, 81, L"sc_e_0019_1", L"Dreadnought steam cue"},
    Cue{game::Id::FF2, 1, 233, 91, L"sc_e_0035", L"Dreadnought captures airship cue", CueTrigger::MoveBirdView, L"mo_ff2_v006_c00"},
    Cue{game::Id::FF2, 1, 351, 100, L"sc_e_0039_8", L"Dreadnought escape flames cue"},
    Cue{game::Id::FF2, 1, 347, 74, L"sc_e_0081", L"Cyclone funnel cue"},
    Cue{game::Id::FF2, 1, 384, 53, L"sc_e_0086_1", L"Palamecia eruption cue"},
    Cue{game::Id::FF2, 1, 382, 34, L"sc_e_0087", L"Jade entrance light cue"},
    Cue{game::Id::FF2, 7, 18, 113, L"sc_e_0001_3", L"Altair bed stars cue"},
    Cue{game::Id::FF2, 13, 6, 204, L"sc_e_0016", L"Tobul hammer cue", CueTrigger::PlayAnim, L"mo_ff2_n022_c00", L"attackl_01"},
    Cue{game::Id::FF2, 14, 106, 182, L"sc_e_0001", L"Fynn fire ring cue"},
    Cue{game::Id::FF2, 27, 12, 225, L"sc_e_0006", L"Scott falls still cue", CueTrigger::PlayAnim, L"mo_ff2_p010_c00"},
    Cue{game::Id::FF2, 139, 21, 285, L"sc_e_0029_1", L"Snow Cavern boulder cue", CueTrigger::PlayAnim, L"mo_ff2_b002_c00"},
    Cue{game::Id::FF2, 149, 300, 96, L"sc_e_0034", L"Kashuan Sunfire cue"},
    Cue{game::Id::FF2, 175, 17, 190, L"sc_e_0039", L"Dreadnought engine ignites cue"},
    Cue{game::Id::FF2, 180, 6, 159, L"sc_e_0050", L"Deist wyvern falls cue", CueTrigger::PlayAnim, L"mo_ff2_n027_c00"},
    Cue{game::Id::FF2, 240, 44, 202, L"sc_e_0078", L"Minwu seal beam cue"},
    Cue{game::Id::FF2, 316, 48, 77, L"sc_e_0089_1", L"Emperor dissolves cue"},
    Cue{game::Id::FF2, 292, 43, 13, L"sc_e_0088", L"Jade exit lightning cue"},
    Cue{game::Id::FF2, 355, 3, 61, L"sc_e_0089_6", L"Ending title card cue", CueTrigger::Show, L"mo_ff2_e101_c00"},
    Cue{game::Id::FF2, 41, 8, 55, L"sc_e_0080_2", L"Deist wyvern lands cue", CueTrigger::PlayAnim, L"mo_ff2_n026_c00"},
    Cue{game::Id::FF2, 1, 343, 67, L"sc_e_0080_1", L"Deist mirror wyvern crosses landscape cue", CueTrigger::PlayAnim, L"mo_ff2_n026_c00", {}, 0, 1.2},
    Cue{game::Id::FF3, 306, 11, 22, L"sc_e_0321", L"Crystal Tower mirror light cue"},
    Cue{game::Id::FF3, 52, 24, 14, L"sc_e_0264", L"Saronia cannon smoke cue"},
    Cue{game::Id::FF3, 2, 2339, 36, L"sc_e_0067_1_1", L"Amur Enterprise bubbles cue"},
    Cue{game::Id::FF3, 1, 73, 32, L"sc_e_0060_3", L"Hein castle flyover cue", CueTrigger::PlayAnim, L"mo_ff3_b053_c00"},
    Cue{game::Id::FF3, 4, 932, 92, L"sc_e_0074", L"Saronia Enterprise hit cue"},
    Cue{game::Id::FF3, 314, 24, 146, L"sc_e_0092_1", L"Cloud of Darkness arrival cue", CueTrigger::Show, L"mo_ff3_n033_c00"},
    Cue{game::Id::FF3, 142, 6, 85, L"sc_e_0081", L"Unei wakes cue", CueTrigger::PlayAnim, L"mo_ff3_n007_c00"},
    Cue{game::Id::FF3, 314, 22, 344, L"sc_e_0092_2", L"Doga and Unei restore the party cue"},
    Cue{game::Id::FF3, 341, 3, 83, L"sc_e_0101_19", L"Ending title card cue", CueTrigger::Show, L"mo_ff3_e102_c00"},
    Cue{game::Id::FF3, 1, 72, 37, L"sc_e_0026", L"Nepto approach Bahamut cue", CueTrigger::PlayAnim, L"mo_ff3_n038_c00"},
    Cue{game::Id::FF4, 1, 1102, 36, L"sc_e_0045_1", L"Agart eruption cue"},
    Cue{game::Id::FF4, 1, 174, 27, L"sc_e_0001", L"Red Wings flight formation cue", CueTrigger::MoveBirdView, L"mo_ff4_v003_c01", L"", 2.5},
    Cue{game::Id::FF4, 21, 0, 9, L"sc_e_0108", L"Baron chamber flashes cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 21, 6, 69, L"sc_e_0108", L"Baron king apparition cue", CueTrigger::PlayAnim, L"mo_ff4_n006_c02"},
    Cue{game::Id::FF4, 343, 16, 228, L"sc_e_0001_2", L"Mysidia soldiers strike cue"},
    Cue{game::Id::FF4, 343, 20, 406, L"sc_e_0001_2", L"Mysidia crystal vanishes cue"},
    Cue{game::Id::FF4, 67, 63, 126, L"sc_e_0008", L"Mist Bomb ring cue"},
    Cue{game::Id::FF4, 67, 55, 138, L"sc_e_0008", L"Mist houses burn cue"},
    Cue{game::Id::FF4, 1, 164, 82, L"sc_e_0015", L"Damcyan flames cue"},
    Cue{game::Id::FF4, 1, 1019, 151, L"sc_e_0015", L"Damcyan ruins reveal cue", CueTrigger::Show, L"mo_ff4_b049_c00"},
    Cue{game::Id::FF4, 1, 193, 56, L"sc_e_0023_9", L"Fabul ship lurches cue", CueTrigger::MoveBirdView, L"mo_ff4_v001_c00"},
    Cue{game::Id::FF4, 350, 21, 87, L"sc_e_0029_1", L"Paladin trial sword light cue"},
    Cue{game::Id::FF4, 100, 18, 146, L"sc_e_0081_1", L"Edward plays harp cue", CueTrigger::PlayAnim, L"mo_ff4_p007_c00"},
    Cue{game::Id::FF4, 208, 13, 290, L"sc_e_0042_1", L"Tower of Zot lightning cue"},
    Cue{game::Id::FF4, 220, 17, 97, L"sc_e_0052_2", L"Super cannon bursts cue"},
    Cue{game::Id::FF4, 1, 1088, 48, L"sc_e_0053_10", L"Underground passage smoke cue"},
    Cue{game::Id::FF4, 239, 33, 129, L"sc_e_0056_1", L"Edge anger flare cue"},
    Cue{game::Id::FF4, 1, 100, 50, L"sc_e_0068_5", L"Lunar Whale rises cue", CueTrigger::MoveBirdView, L"mo_ff4_v006_c00"},
    Cue{game::Id::FF4, 1, 0, 16, L"sc_e_0070_5", L"Giant awakening red light cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 1, 1087, 97, L"sc_e_0070_5", L"Giant awakening smoke cue"},
    Cue{game::Id::FF4, 1, 85, 103, L"sc_e_0070_5", L"Giant awakening reveal cue", CueTrigger::Show, L"mo_ff4_n039_c00"},
    Cue{game::Id::FF4, 1, 95, 154, L"sc_e_0070_5", L"Giant awakening attack cue"},
    Cue{game::Id::FF4, 1, 1107, 126, L"sc_e_0070_14", L"Giant of Babil explosions cue"},
    // The CPU aftermath cuts to a separate, dialogue-free exterior shot.
    Cue{game::Id::FF4, 1, 1107, 180, L"sc_e_0072_2", L"Giant exterior destruction cue"},
    Cue{game::Id::FF4, 358, 1, 19, L"sc_e_0072_5", L"Lunar Whale second moon transit cue"},
    Cue{game::Id::FF4, 161, 0, 1, L"sc_ship_0004", L"Lunar Whale crystal flashes cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 357, 0, 1, L"sc_ship_0003", L"Lunar Whale crystal flashes cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 355, 1, 19, L"sc_ship_0004_2", L"Lunar Whale spaceflight cue"},
    Cue{game::Id::FF4, 358, 1, 19, L"sc_ship_0003_2", L"Lunar Whale spaceflight cue"},
    Cue{game::Id::FF4, 248, 11, 67, L"sc_e_0071_1", L"Scarmiglione defeat cue"},
    Cue{game::Id::FF4, 248, 12, 80, L"sc_e_0071_1", L"Cagnazzo defeat cue"},
    Cue{game::Id::FF4, 248, 13, 93, L"sc_e_0071_1", L"Barbariccia defeat cue"},
    Cue{game::Id::FF4, 248, 14, 105, L"sc_e_0071_1", L"Rubicante defeat cue"},
    Cue{game::Id::FF4, 154, 20, 79, L"sc_e_0073", L"Lunar Subterrane transport cue"},
    Cue{game::Id::FF4, 296, 0, 9, L"sc_e_0073_1", L"Lunar Subterrane arrival cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 298, 20, 14, L"sc_e_0116", L"Lunar Subterrane sealed sword cue"},
    Cue{game::Id::FF4, 302, 0, 4, L"sc_e_0117", L"Lunar Subterrane blue chamber cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 312, 0, 7, L"sc_e_0118", L"Lunar Subterrane green chamber cue", CueTrigger::ColorFade},
    Cue{game::Id::FF4, 317, 7, 226, L"sc_e_0074_1", L"Zeromus figure forms cue", CueTrigger::PlayAnim, L"mo_ff4_n038_c00"},
    Cue{game::Id::FF4, 317, 13, 203, L"sc_e_0074_5", L"Zeromus final burst cue"},
    Cue{game::Id::FF4, 329, 27, 135, L"sc_e_0074_20", L"Baron wedding Edge leap cue", CueTrigger::PlayAnim, L"mo_ff4_p011_c00"},
    Cue{game::Id::FF4, 329, 3, 146, L"sc_e_0074_20", L"Baron wedding raised hands cue", CueTrigger::PlayAnim, L"mo_ff4_p003_c00"},
    Cue{game::Id::FF4, 351, 3, 16, L"sc_e_0074_16", L"Mount Ordeals Kain epilogue cue", CueTrigger::PlayAnim, L"mo_ff4_p002_c00"},
    Cue{game::Id::FF4, 354, 3, 70, L"sc_e_0074_21", L"Ending title card cue", CueTrigger::Show, L"mo_ff4_e101_c00"},
    Cue{game::Id::FF5, 1, 431, 35, L"sc_e_0067_2", L"Ronka rising cue"},
    Cue{game::Id::FF5, 1, 431, 37, L"sc_e_0514_2", L"Ronka rising cue"},
    Cue{game::Id::FF5, 1, 723, 38, L"sc_e_0476_1", L"Ghido shrine spray cue"},
    Cue{game::Id::FF5, 1, 437, 87, L"sc_e_0075_8", L"Ronka ruins explosions cue"},
    Cue{game::Id::FF5, 71, 48, 169, L"sc_e_0001", L"Tycoon wind drake cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 209, 78, 190, L"sc_e_0017_9", L"Wind Shrine shards glow cue"},
    Cue{game::Id::FF5, 211, 19, 210, L"sc_e_0030", L"Siren mirage appears cue", CueTrigger::PlayAnim, L"mo_ff5_n103_c02"},
    Cue{game::Id::FF5, 250, 20, 197, L"sc_e_0045", L"Fire-Powered Ship door opens cue", CueTrigger::CueAnim, {}, {}, 0, 0.5, CueEvidence::TileFrame},
    // Some emitters start later than 16 rendered frames. Use their asset
    // timing as a watch limit and report the first actual draw within it.
    Cue{game::Id::FF5, 271, 21, 110, L"sc_e_0046", L"Queen Karnak mist cue", CueTrigger::Show, {}, {}, 0, 0.28},
    Cue{game::Id::FF5, 271, 8, 117, L"sc_e_0046", L"Queen Karnak flames appear cue", CueTrigger::SetPos},
    Cue{game::Id::FF5, 271, 8, 197, L"sc_e_0046", L"Queen Karnak flames sweep cue", CueTrigger::Move},
    Cue{game::Id::FF5, 271, 42, 172, L"sc_e_0046_1", L"Fire-Powered Ship engine blasts cue", CueTrigger::PlayAnim, {}, {}, 0.40, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF5, 271, 6, 262, L"sc_e_0046_1", L"Queen Karnak falls cue", CueTrigger::CueAnim, L"mo_ff5_n014_c00", L"down_00"},
    Cue{game::Id::FF5, 104, 204, 517, L"sc_e_0047", L"Fire Crystal right duct cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    Cue{game::Id::FF5, 104, 207, 568, L"sc_e_0047", L"Fire Crystal left duct cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    Cue{game::Id::FF5, 104, 100, 614, L"sc_e_0047", L"Fire Crystal werewolf braces cue", CueTrigger::CueAnim, L"mo_ff5_n024_c00", L"handsup_00"},
    Cue{game::Id::FF5, 104, 105, 643, L"sc_e_0047", L"Fire Crystal flames rise cue", CueTrigger::SetPos, {}, {}, 0, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF5, 104, 201, 787, L"sc_e_0047", L"Fire Crystal floor breaks cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    Cue{game::Id::FF5, 104, 200, 858, L"sc_e_0047", L"Fire Crystal party falls cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    Cue{game::Id::FF5, 104, 75, 877, L"sc_e_0047", L"Fire Crystal shatters cue", CueTrigger::PlayAnim, {}, {}, 0.94, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF5, 104, 100, 888, L"sc_e_0047", L"Fire Crystal werewolf flickers cue", CueTrigger::PlayAnim, L"mo_ff5_n024_c00", L"lookdown_00", 0.20, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF5, 1, 320, 43, L"sc_e_0048_2", L"Karnak Castle blasts cue", CueTrigger::PlayAnim, {}, {}, 0.40, 0, CueEvidence::NativeStart},
    Cue{game::Id::FF5, 123, 0, 10, L"sc_e_0055", L"Crescent waterfront quake cue", CueTrigger::Shake},
    // The camera starts shaking under an opaque fade. The whirlpool's first
    // visible particles qualify the scene after the view is uncovered.
    Cue{game::Id::FF5, 1, 458, 55, L"sc_e_0363_1", L"Crescent whirlpool cue", CueTrigger::PlayAnim, {}, {}, 0, 2.0},
    // Lix stages the child separately from adult Bartz. Qualify the actual
    // visible runs, jump and raised hands between the native dialogue pages.
    Cue{game::Id::FF5, 130, 22, 74, L"sc_e_0057_1", L"Lix childhood run cue", CueTrigger::Show, L"mo_ff5_n106_c02"},
    Cue{game::Id::FF5, 130, 22, 80, L"sc_e_0057_1", L"Lix childhood roof cue", CueTrigger::Move, L"mo_ff5_n106_c02"},
    Cue{game::Id::FF5, 130, 22, 106, L"sc_e_0057_1", L"Lix childhood rooftop fear cue", CueTrigger::CueAnim, L"mo_ff5_n106_c02", L"handsupb_00"},
    // These Gohn shots introduce the same character before the dialogue names him.
    Cue{game::Id::FF5, 287, 4, 93, L"sc_e_0365", L"Gohn older man appears cue", CueTrigger::SetPos, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 287, 4, 36, L"sc_e_0366", L"Gohn older man reappears cue", CueTrigger::Show, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 287, 4, 11, L"sc_e_0367", L"Gohn older man reappears cue", CueTrigger::SetPos, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 287, 4, 34, L"sc_e_0368", L"Gohn older man reappears cue", CueTrigger::SetPos, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 591, 0, 5, L"sc_e_0067_1", L"Gohn hillside quake cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 601, 0, 6, L"sc_e_0514_1", L"Gohn airship quake cue", CueTrigger::Shake},
    // Describe the switch pose, the frog and the fallen open book as each
    // appears. The final switch only speaks when the passage tile frame changes.
    Cue{game::Id::FF5, 293, -1, 23, L"sc_e_0224", L"Catapult push switch cue", CueTrigger::CueAnim, L"mo_ff5_p001_c00", L"handsupb_00"},
    Cue{game::Id::FF5, 293, 42, 34, L"sc_e_0224_3", L"Catapult urn frog cue", CueTrigger::PlayAnim, L"mo_ff5_n120_c03"},
    Cue{game::Id::FF5, 293, 40, 75, L"sc_e_0224_3", L"Catapult fallen book cue", CueTrigger::SetPos, L"mo_ff5_b014_c00"},
    Cue{game::Id::FF5, 293, 45, 38, L"sc_e_0224_5", L"Catapult pull switch cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    // The upgrade montage begins under an opening fade. Use the first full
    // paired crossing through the machinery, after the brief setup steps.
    Cue{game::Id::FF5, 298, 10, 72, L"sc_e_0071_1", L"Catapult adamantite montage cue", CueTrigger::Move, L"mo_ff5_n016_c00", {}, 0, 0.8},
    // The launcher aftermath cuts from the shaking deck to the rising cannon.
    Cue{game::Id::FF5, 601, 0, 9, L"sc_e_0485_1", L"Ronka defense deck shake cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 299, 3, 63, L"sc_e_0485_2", L"Ronka giant cannon rises cue", CueTrigger::PlayAnim, L"mo_ff5_b026_c00"},
    Cue{game::Id::FF5, 305, 1, 65, L"sc_e_0074_1", L"Ronka King Tycoon walks away cue", CueTrigger::Move, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 647, 1, 65, L"sc_e_0074_1", L"Ronka King Tycoon walks away cue", CueTrigger::Move, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 306, 1, 131, L"sc_e_0075", L"Ronka king advances cue", CueTrigger::Move, L"mo_ff5_n012_c00", L"handsup_00"},
    Cue{game::Id::FF5, 306, 0, 41, L"sc_e_0075", L"Ronka crystal chamber shake cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 596, 2, 21, L"sc_e_0075_1", L"Opening meteor cue", CueTrigger::PlayAnim, L"", L"", 0.7},
    Cue{game::Id::FF5, 306, -1, 190, L"sc_e_0075_2", L"Ronka crystal chamber party scatters cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 306, 65, 291, L"sc_e_0075_2", L"Ronka young caster cue"},
    Cue{game::Id::FF5, 306, 1, 317, L"sc_e_0075_2", L"Ronka King Tycoon struck cue", CueTrigger::Move, L"mo_ff5_n012_c00", L"down_00"},
    Cue{game::Id::FF5, 306, 1, 608, L"sc_e_0075_2", L"Ronka king regains consciousness cue", CueTrigger::CueAnim, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 306, 49, 721, L"sc_e_0075_2", L"Ronka Earth Crystal shatters cue"},
    Cue{game::Id::FF5, 306, 23, 795, L"sc_e_0075_2", L"Ronka fragments emerge cue", CueTrigger::PlayAnim, L"mo_ff5_b003_c00"},
    Cue{game::Id::FF5, 1, 726, 76, L"sc_e_0075_3", L"Ronka world seal breaks cue"},
    Cue{game::Id::FF5, 306, 67, 341, L"sc_e_0075_4", L"Ronka power gathers cue"},
    Cue{game::Id::FF5, 306, 20, 389, L"sc_e_0075_4", L"Ronka Exdeath appears cue", CueTrigger::SetPos, L"mo_ff5_n001_c00"},
    Cue{game::Id::FF5, 306, 20, 405, L"sc_e_0075_4", L"Ronka Exdeath raises both arms cue", CueTrigger::CueAnim, L"mo_ff5_n001_c00"},
    Cue{game::Id::FF5, 306, 22, 446, L"sc_e_0075_4", L"Ronka fragments orbit the party cue", CueTrigger::Move, L"mo_ff5_b003_c00"},
    Cue{game::Id::FF5, 306, 20, 497, L"sc_e_0075_4", L"Ronka Exdeath directs his attack cue", CueTrigger::CueAnim, L"mo_ff5_n001_c00"},
    Cue{game::Id::FF5, 306, 0, 53, L"sc_e_0075_4", L"Ronka Bartz knocked down cue", CueTrigger::ColorFade},
    Cue{game::Id::FF5, 306, 66, 556, L"sc_e_0075_4", L"Ronka Exdeath vanishes cue"},
    Cue{game::Id::FF5, 306, 1, 625, L"sc_e_0075_4", L"Ronka king calls up light cue", CueTrigger::CueAnim, L"mo_ff5_n012_c00"},
    Cue{game::Id::FF5, 306, 0, 118, L"sc_e_0075_4", L"Ronka crystal blast scatters the party cue", CueTrigger::ColorFade},
    Cue{game::Id::FF5, 306, 0, 166, L"sc_e_0075_4", L"Ronka fragments close on the king cue", CueTrigger::ColorFade},
    Cue{game::Id::FF5, 306, 1, 1060, L"sc_e_0075_4", L"Ronka king falls after the blast cue", CueTrigger::CueAnim, L"mo_ff5_n012_c00", L"down_00"},
    Cue{game::Id::FF5, 306, 1, 1130, L"sc_e_0075_4", L"Ronka King Tycoon dies cue", CueTrigger::PlayAnim, L"mo_ff5_n012_c00", L"down_00"},
    Cue{game::Id::FF5, 306, 50, 1269, L"sc_e_0075_4", L"Ronka shards give off light cue"},
    Cue{game::Id::FF5, 306, 44, 1343, L"sc_e_0075_4", L"Ronka party flees the chamber cue"},
    Cue{game::Id::FF5, 304, 102, 138, L"sc_e_0075_5", L"Ronka party runs through the passage cue"},
    Cue{game::Id::FF5, 633, 62, 121, L"sc_e_0075_6", L"Ronka escape gangway cue"},
    Cue{game::Id::FF5, 307, 21, 151, L"sc_e_0075_10", L"Ronka Krile follows Galuf cue", CueTrigger::PlayAnim, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 583, 13, 41, L"sc_e_0075_11", L"Ronka meteorite departure cue"},
    Cue{game::Id::FF5, 1, 162, 33, L"sc_e_0066_1", L"Catapult hatch opens cue", CueTrigger::PlayAnim, L"mo_ff5_b052_c00"},
    Cue{game::Id::FF5, 1, 500, 51, L"sc_e_0066_1", L"Catapult airship launch cue", CueTrigger::PlayAnim, L"mo_ff5_v004_c00"},
    Cue{game::Id::FF5, 584, 0, 7, L"sc_e_0084_1", L"Warp clearing reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 584, 2, 145, L"sc_e_0084_1", L"Warp Faris farewell cue", CueTrigger::PlayAnim, L"mo_ff5_p004_c00"},
    Cue{game::Id::FF5, 584, 16, 187, L"sc_e_0084_1", L"Meteor journey light cue"},
    Cue{game::Id::FF5, 583, 18, 106, L"sc_e_0084_2", L"Warp passage sparks cue"},
    Cue{game::Id::FF5, 12, 0, 7, L"sc_e_0084_3", L"Warp new world flyover cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 612, 0, 4, L"sc_e_0084_4", L"Warp island reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 612, -1, 132, L"sc_e_0084_4", L"Warp party looks around cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 583, 17, 46, L"sc_e_0372_3", L"Galuf sees floating image cue", CueTrigger::Show, L"mo_ff5_b087_c00", {}, 0, 1.5},
    Cue{game::Id::FF5, 583, 5, 75, L"sc_e_0372_3", L"Exdeath appears with captives cue", CueTrigger::PlayAnim, L"mo_ff5_n001_c00"},
    Cue{game::Id::FF5, 320, 64, 141, L"sc_e_0372_6", L"Galuf wind drake takeoff cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 320, 59, 183, L"sc_e_0372_6", L"Galuf mounts wind drake cue", CueTrigger::PlayAnim, L"mo_ff5_p003_c00"},
    Cue{game::Id::FF5, 320, 60, 219, L"sc_e_0372_6", L"Krile waves to Galuf cue", CueTrigger::PlayAnim, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 12, 0, 4, L"sc_e_0372_7", L"Galuf wind drake world flight cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 587, 34, 49, L"sc_e_0372_8", L"Galuf wind drake close flight cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 320, -3, 58, L"sc_e_0089", L"Big Bridge party runs cue", CueTrigger::Move, L"mo_ff5_p003_c00"},
    Cue{game::Id::FF5, 12, 700, 27, L"sc_e_0089_1", L"Big Bridge barrier lights cue", CueTrigger::PlayAnim, {}, {}, 0, 2.0},
    Cue{game::Id::FF5, 320, -3, 130, L"sc_e_0089_2", L"Big Bridge barrier hurls party cue", CueTrigger::CueAnim, L"mo_ff5_p003_c00", L"kickl_00"},
    Cue{game::Id::FF5, 320, 38, 195, L"sc_e_0089_2", L"Big Bridge Krile searches cue", CueTrigger::Show, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 588, -4, 112, L"sc_e_0089_3", L"Gloceana party landing cue", CueTrigger::CueAnim, L"mo_ff5_p004_c00", L"downr_00"},
    Cue{game::Id::FF5, 146, 0, 11, L"sc_e_0090", L"Regole inn beds cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 146, -3, 174, L"sc_e_0090", L"Regole Galuf slips out cue", CueTrigger::Move, L"mo_ff5_p003_c00"},
    Cue{game::Id::FF5, 146, 10, 198, L"sc_e_0090", L"Regole Bartz wakes cue", CueTrigger::PlayAnim, L"mo_ff5_e002_c00"},
    Cue{game::Id::FF5, 141, 0, 4, L"sc_e_0090_1", L"Regole night street cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 141, 103, 119, L"sc_e_0090_1", L"Regole Bartz spots something cue", CueTrigger::PlayAnim, L"mo_ff5_e001_c00"},
    Cue{game::Id::FF5, 144, -3, 89, L"sc_e_0090_2", L"Regole Galuf in tavern cue", CueTrigger::CueAnim, L"mo_ff5_p003_c00", L"laugh_00"},
    Cue{game::Id::FF5, 324, 3, 37, L"sc_e_0091", L"Moogle Forest startled moogle cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 324, 0, 4, L"sc_e_0091", L"Moogle Forest pit opens cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 324, -3, 107, L"sc_e_0091", L"Moogle Forest party reaches pit cue", CueTrigger::Move, L"mo_ff5_p003_c00"},
    Cue{game::Id::FF5, 325, 45, 80, L"sc_e_0093_1", L"Moogle rescue retreats cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 325, -2, 143, L"sc_e_0093_1", L"Moogle rescue Lenna steps forward cue", CueTrigger::Move, L"mo_ff5_p002_c00"},
    Cue{game::Id::FF5, 325, -2, 154, L"sc_e_0093_1", L"Moogle rescue Lenna reaches out cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00"},
    Cue{game::Id::FF5, 325, 45, 161, L"sc_e_0093_1", L"Moogle rescue hops closer cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 325, 45, 208, L"sc_e_0093_1", L"Moogle rescue heads for passage cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 12, 202, 41, L"sc_e_0093_2", L"Moogle rescue world lookout cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 12, 202, 67, L"sc_e_0093_2", L"Moogle rescue world route cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 325, 0, 4, L"sc_e_0093_3", L"Moogle rescue return to waterway cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 136, 33, 51, L"sc_e_0094", L"Moogle village scatters cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 136, 0, 14, L"sc_e_0094", L"Moogle Village last moogle panics cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 136, 29, 38, L"sc_e_0095", L"Moogle Village rescued moogle startles cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 136, 65, 58, L"sc_e_0095", L"Moogle Village rescued moogle exclamation cue", CueTrigger::PlayAnim, L"mo_ff5_e001_c00"},
    Cue{game::Id::FF5, 136, -1, 98, L"sc_e_0095", L"Moogle Village party gathers cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 136, -1, 45, L"sc_e_0096", L"Krile flight tree-house cue", CueTrigger::Show, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 175, 101, 84, L"sc_e_0096_1", L"Krile flight moogle finds Krile cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 175, 101, 97, L"sc_e_0096_1", L"Krile flight moogle hops cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 167, 43, 88, L"sc_e_0096_2", L"Krile flight guard approaches cue", CueTrigger::Move, L"mo_ff5_n101_c01"},
    Cue{game::Id::FF5, 167, 137, 116, L"sc_e_0096_2", L"Krile flight drake calls cue", CueTrigger::CueAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, 42, 194, L"sc_e_0096_2", L"Krile flight drake stirs cue", CueTrigger::CueAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 136, 34, 101, L"sc_e_0096_3", L"Krile flight moogle rows cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 136, 34, 165, L"sc_e_0096_3", L"Krile flight moogle signals cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 12, 0, 4, L"sc_e_0096_4", L"Krile flight circles cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 643, 0, 4, L"sc_e_0096_5", L"Krile flight close view cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 12, 0, 4, L"sc_e_0096_6", L"Krile flight finds forest cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 136, 62, 233, L"sc_e_0096_7", L"Krile flight village landing cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 136, 41, 250, L"sc_e_0096_7", L"Krile flight Krile dismounts cue", CueTrigger::Move, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 136, 37, 291, L"sc_e_0096_7", L"Krile flight moogle dismounts cue", CueTrigger::Move, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 136, 62, 451, L"sc_e_0096_7", L"Krile flight party takes off cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 136, 17, 563, L"sc_e_0096_7", L"Krile flight village farewell cue", CueTrigger::PlayAnim, L"mo_ff5_n119_c00"},
    Cue{game::Id::FF5, 12, 0, 4, L"sc_e_0096_8", L"Krile flight return to Bal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 167, 42, 127, L"sc_e_0096_9", L"Krile flight castle landing cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, 41, 292, L"sc_e_0096_9", L"Krile flight back to roost cue", CueTrigger::Move, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 167, 43, 389, L"sc_e_0096_9", L"Krile flight castle guards cue", CueTrigger::Move, L"mo_ff5_n101_c01"},
    Cue{game::Id::FF5, 174, 0, 4, L"sc_e_0096_10", L"Krile flight throne room cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 167, -1, 88, L"sc_e_0098", L"Bal departure assembles cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 167, 172, 163, L"sc_e_0098", L"Bal departure guards move cue", CueTrigger::PlayAnim, L"mo_ff5_n101_c01"},
    Cue{game::Id::FF5, 167, 0, 31, L"sc_e_0098", L"Bal departure gate opens cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 167, 173, 263, L"sc_e_0098", L"Bal departure crosses cue", CueTrigger::Move, L"mo_ff5_n101_c01"},
    Cue{game::Id::FF5, 167, 0, 53, L"sc_e_0098", L"Bal departure gate shuts cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 167, 196, 414, L"sc_e_0098", L"Bal departure attack cue", CueTrigger::SetPos, L"mo_ff5_n011_c00"},
    Cue{game::Id::FF5, 167, 0, 3, L"sc_e_0098_4", L"Bal departure after battle cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 165, 2, 164, L"sc_e_0100", L"Quelb guards rush in cue", CueTrigger::Move, L"mo_ff5_n024_c00"},
    Cue{game::Id::FF5, 165, 4, 209, L"sc_e_0100", L"Quelb guard blocks the door cue", CueTrigger::SetPos, L"mo_ff5_n024_c00"},
    Cue{game::Id::FF5, 165, 5, 293, L"sc_e_0100", L"Quelb duel Kelger enters cue", CueTrigger::SetPos, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 165, 5, 375, L"sc_e_0100", L"Quelb duel Galuf intervenes cue", CueTrigger::Move, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 165, 5, 404, L"sc_e_0100", L"Quelb duel Kelger kicks Galuf cue", CueTrigger::Move, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 165, 5, 502, L"sc_e_0100", L"Quelb duel opponents circle cue", CueTrigger::Move, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 165, 23, 559, L"sc_e_0100", L"Quelb duel question mark cue", CueTrigger::PlayAnim, L"mo_ff5_e002_c00"},
    Cue{game::Id::FF5, 165, 21, 582, L"sc_e_0100", L"Quelb duel Lupine Attack cue"},
    Cue{game::Id::FF5, 165, 0, 98, L"sc_e_0100", L"Quelb duel Bartz counters cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 166, 0, 3, L"sc_e_0100_1", L"Quelb duel bedside cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 166, 13, 84, L"sc_e_0100_1", L"Quelb duel Dorgann recognition cue", CueTrigger::PlayAnim, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 582, 0, 5, L"sc_e_0100_2", L"Dawn Warriors flashback clearing cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 582, 3, 108, L"sc_e_0100_2", L"Dawn Warriors flashback Dorgann approaches cue", CueTrigger::Move, L"mo_ff5_n019_c00"},
    Cue{game::Id::FF5, 582, 28, 144, L"sc_e_0100_2", L"Dawn Warriors flashback Exdeath flashes cue", CueTrigger::PlayAnim, L"mo_ff5_n001_c00"},
    Cue{game::Id::FF5, 582, 2, 195, L"sc_e_0100_2", L"Dawn Warriors flashback circle cue", CueTrigger::CueAnim, L"mo_ff5_n022_c00"},
    Cue{game::Id::FF5, 582, 3, 235, L"sc_e_0100_2", L"Dawn Warriors flashback Dorgann hesitates cue", CueTrigger::CueAnim, L"mo_ff5_n019_c00"},
    Cue{game::Id::FF5, 582, 3, 246, L"sc_e_0100_2", L"Dawn Warriors flashback Dorgann joins cue", CueTrigger::CueAnim, L"mo_ff5_n019_c00"},
    Cue{game::Id::FF5, 582, 0, 57, L"sc_e_0100_2", L"Dawn Warriors flashback sealing begins cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 1, 0, 6, L"sc_e_0100_3", L"Dawn Warriors flashback flyover cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 582, 0, 9, L"sc_e_0100_4", L"Dawn Warriors flashback seal cue", CueTrigger::ColorFade},
    Cue{game::Id::FF5, 582, 0, 15, L"sc_e_0100_4", L"Dawn Warriors flashback Exdeath vanishes cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 309, 0, 11, L"sc_e_0100_5", L"Dawn Warriors flashback farewell reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 309, 6, 44, L"sc_e_0100_5", L"Dawn Warriors flashback Dorgann turns away cue", CueTrigger::Move, L"mo_ff5_n019_c00"},
    Cue{game::Id::FF5, 309, 6, 60, L"sc_e_0100_5", L"Dawn Warriors flashback Dorgann leaves cue", CueTrigger::Move, L"mo_ff5_n019_c00"},
    Cue{game::Id::FF5, 309, 11, 71, L"sc_e_0100_5", L"Dawn Warriors flashback Galuf lingers cue", CueTrigger::CueAnim, L"mo_ff5_p003_c00"},
    Cue{game::Id::FF5, 166, 0, 5, L"sc_e_0100_6", L"Dawn Warriors flashback returns to Quelb cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 166, -1, 63, L"sc_e_0100_6", L"Dawn Warriors flashback Bartz approaches cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    // The switch cuts to the mountain path, reveals the opened tiles, and returns to the cave.
    Cue{game::Id::FF5, 338, 0, 4, L"sc_e_0251_1", L"Drakenvale switch cave shakes cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 337, 0, 3, L"sc_e_0251_2", L"Drakenvale switch cliff reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 337, 13, 23, L"sc_e_0251_2", L"Drakenvale switch passage opens cue", CueTrigger::CueAnim, {}, {}, 0, 0, CueEvidence::TileFrame},
    Cue{game::Id::FF5, 338, 0, 2, L"sc_e_0251_3", L"Drakenvale switch cave return cue", CueTrigger::FadeIn},
    // These are the summit's field scripts on either side of the Dragon Pod battle.
    // The plant is split between the visible grass, body and vine actors.
    Cue{game::Id::FF5, 342, -4, 70, L"sc_e_0101", L"Dragon Grass party spots it cue", CueTrigger::Move, L"mo_ff5_p004_c00"},
    Cue{game::Id::FF5, 342, 0, 6, L"sc_e_0101", L"Dragon Grass ground shakes cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 342, 6, 98, L"sc_e_0101", L"Dragon Grass plant rears cue", CueTrigger::PlayAnim, L"mo_ff5_b019_c00"},
    Cue{game::Id::FF5, 342, -2, 123, L"sc_e_0101", L"Dragon Grass Lenna and Faris fall cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00", L"downl_00"},
    Cue{game::Id::FF5, 342, -1, 139, L"sc_e_0101", L"Dragon Grass Bartz and Galuf rush in cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 342, -4, 214, L"sc_e_0101", L"Dragon Grass party fights back cue", CueTrigger::SetPos, L"mo_ff5_p004_c00"},
    Cue{game::Id::FF5, 342, 0, 2, L"sc_e_0101_1", L"Dragon Grass after battle cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 342, 8, 100, L"sc_e_0101_1", L"Dragon Grass plant disappears cue", CueTrigger::Show, L"mo_ff5_b017_c00", L"default_00"},
    Cue{game::Id::FF5, 342, -2, 146, L"sc_e_0101_1", L"Dragon Grass Lenna gathers it cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00", L"attackl_01"},
    Cue{game::Id::FF5, 342, -4, 173, L"sc_e_0101_1", L"Dragon Grass party regroups cue", CueTrigger::Move, L"mo_ff5_p004_c00"},
    // The moat passage has no dialogue. The two Spin clips use the current
    // player sprite, whose atlas depends on the leader and job.
    Cue{game::Id::FF5, 167, 0, 2, L"sc_e_0515", L"Bal moat shakes cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 167, -1001, 26, L"sc_e_0515", L"Bal moat enters passage cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    Cue{game::Id::FF5, 167, -1001, 44, L"sc_e_0515", L"Bal moat emerges cue", CueTrigger::PlayAnim, {}, {}, 0, 0, CueEvidence::PlayerDraw},
    // The feeding scene stays on the terrace until the drake leaves.
    // Use the separate motion and flash starts instead of the next spoken page.
    Cue{game::Id::FF5, 167, -1, 183, L"sc_e_0104_1", L"Bal drake party gathers cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 167, 181, 221, L"sc_e_0104_1", L"Bal drake shakes head cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, -2, 271, L"sc_e_0104_1", L"Bal drake Lenna tastes grass cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00"},
    Cue{game::Id::FF5, 167, 181, 280, L"sc_e_0104_1", L"Bal drake eats cue", CueTrigger::CueAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, 0, 33, L"sc_e_0104_1", L"Bal drake blue flash cue", CueTrigger::Flash},
    Cue{game::Id::FF5, 167, 181, 295, L"sc_e_0104_1", L"Bal drake revives cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, -2, 315, L"sc_e_0104_1", L"Bal drake Lenna falls cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00"},
    Cue{game::Id::FF5, 167, 179, 362, L"sc_e_0104_1", L"Bal drake Krile arrives cue", CueTrigger::Move, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 167, 179, 395, L"sc_e_0104_1", L"Bal drake Krile remedy cue", CueTrigger::CueAnim, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 167, 267, 412, L"sc_e_0104_1", L"Bal drake healing light cue"},
    Cue{game::Id::FF5, 167, -2, 434, L"sc_e_0104_1", L"Bal drake Lenna recovers cue", CueTrigger::CueAnim, L"mo_ff5_p002_c00"},
    Cue{game::Id::FF5, 167, 179, 513, L"sc_e_0104_1", L"Bal drake Krile falls cue", CueTrigger::CueAnim, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 167, 179, 520, L"sc_e_0104_1", L"Bal drake Krile lifts head cue", CueTrigger::CueAnim, L"mo_ff5_p005_c00"},
    Cue{game::Id::FF5, 167, -1, 631, L"sc_e_0104_1", L"Bal drake Bartz boards cue", CueTrigger::Move, L"mo_ff5_p001_c00"},
    Cue{game::Id::FF5, 167, 180, 703, L"sc_e_0104_1", L"Bal drake takes off cue", CueTrigger::PlayAnim, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 167, 179, 720, L"sc_e_0104_1", L"Bal drake Krile waves cue", CueTrigger::PlayAnim, L"mo_ff5_p005_c00"},
    // Ghido's island uses separate exterior, world, castle and ocean scenes.
    Cue{game::Id::FF5, 368, 0, 4, L"sc_e_0105_1", L"Ghido island arrival cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 368, 0, 19, L"sc_e_0105_1", L"Ghido island first tremor cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 368, 0, 26, L"sc_e_0105_1", L"Ghido island stronger tremor cue", CueTrigger::Shake},
    Cue{game::Id::FF5, 368, -4, 204, L"sc_e_0105_1", L"Ghido island party runs cue", CueTrigger::Move, L"mo_ff5_p004_c00"},
    Cue{game::Id::FF5, 12, 0, 5, L"sc_e_0105_2", L"Ghido island breaks apart cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 12, 0, 12, L"sc_e_0105_2", L"Ghido island sinks cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 406, 0, 5, L"sc_e_0105_3", L"Ghido island Exdeath reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 579, 0, 4, L"sc_e_0105_4", L"Ghido island sea reveal cue", CueTrigger::FadeIn},
    Cue{game::Id::FF5, 579, 9, 46, L"sc_e_0105_4", L"Ghido island water bursts cue"},
    Cue{game::Id::FF5, 579, 7, 74, L"sc_e_0105_4", L"Ghido island drake escapes cue", CueTrigger::Move, L"mo_ff5_n042_c00"},
    Cue{game::Id::FF5, 19, 809, 29, L"sc_e_0137_2", L"Merged world water cue"},
    Cue{game::Id::FF5, 19, 400, 55, L"sc_e_0137_4", L"Merged world Bahamut cue", CueTrigger::Show, L"mo_ff5_n045_c00"},
    Cue{game::Id::FF5, 19, 800, 38, L"sc_e_0138_1", L"Void sphere cue"},
    Cue{game::Id::FF5, 569, 33, 112, L"sc_e_0161_9", L"Rift final dark sphere cue", CueTrigger::PlayAnim, {}, {}, 0, 1},
    Cue{game::Id::FF5, 209, 75, 114, L"sc_e_0001_4", L"Wind Shrine shatter cue"},
    Cue{game::Id::FF5, 596, 2, 21, L"sc_e_0001_6", L"Opening meteor cue", CueTrigger::PlayAnim, L"", L"", 0.7},
    Cue{game::Id::FF5, 629, 5, 46, L"sc_e_0162_47", L"Ending white birds cue"},
    Cue{game::Id::FF5, 644, 12, 62, L"sc_e_0162_48", L"Ending mounted drake cue", CueTrigger::PlayAnim, L"mo_ff5_n050_c01"},
    Cue{game::Id::FF5, 644, 4, 134, L"sc_e_0162_48", L"Ending mounted chocobo cue", CueTrigger::Show, L"mo_ff5_n047_c02"},
    Cue{game::Id::FF5, 406, 12, 156, L"sc_e_0125_1", L"Exdeath castle shards cue"},
#include "ff5_story_scene_cues.inl"
#include "ff5_guardian_tree_scene_cues.inl"
#include "ff5_castle_krile_scene_cues.inl"
#include "ff5_castle_gilgamesh_scene_cues.inl"
#include "ff5_castle_victory_scene_cues.inl"
#include "ff5_tycoon_banquet_scene_cues.inl"
#include "ff5_boko_reunion_scene_cues.inl"
#include "ff5_death_valley_scene_cues.inl"
#include "ff5_merged_ghido_scene_cues.inl"
#include "ff5_guardian_sand_scene_cues.inl"
#include "ff5_pyramid_tablet_scene_cues.inl"
#include "ff5_lenna_rescue_scene_cues.inl"
#include "ff5_airship_void_scene_cues.inl"
#include "ff5_gargoyle_entrance_scene_cues.inl"
#include "ff5_summon_scene_cues.inl"
#include "ff5_fork_catapult_scene_cues.inl"
#include "ff5_rift_opening_scene_cues.inl"
#include "ff5_necrophobe_scene_cues.inl"
#include "ff5_exdeath_confrontation_scene_cues.inl"
#include "ff5_finale_restoration_scene_cues.inl"
#include "ff5_cid_letter_scene_cues.inl"
#include "ff5_epilogue_memories_scene_cues.inl"
#include "ff5_epilogue_recollections_scene_cues.inl"
#include "ff5_epilogue_reunion_scene_cues.inl"
#include "ff5_epilogue_credits_scene_cues.inl"
#include "ff5_fleet_deck_scene_cues.inl"
#include "ff5_barrier_tower_scene_cues.inl"
#include "ff6_opening_scene_cues.inl"
#include "ff6_opera_scene_cues.inl"
#include "ff6_phantom_train_scene_cues.inl"
#include "ff6_veldt_scene_cues.inl"
#include "ff6_narshe_reunion_scene_cues.inl"
#include "ff6_narshe_victory_scene_cues.inl"
#include "ff6_zozo_scene_cues.inl"
#include "ff6_sealed_gate_scene_cues.inl"
#include "ff6_palace_scene_cues.inl"
#include "ff6_albrook_scene_cues.inl"
#include "ff6_thamasa_inn_scene_cues.inl"
#include "ff6_thamasa_fire_scene_cues.inl"
#include "ff6_thamasa_rescue_scene_cues.inl"
#include "ff6_esper_cave_scene_cues.inl"
#include "ff6_thamasa_peace_scene_cues.inl"
#include "ff6_thamasa_aftermath_scene_cues.inl"
    Cue{game::Id::FF6, 1, 247, 44, L"sc_e_0036_2", L"Figaro first descent cue"},
    Cue{game::Id::FF6, 580, 7, 117, L"sc_e_0012_b", L"Frozen esper shines cue", CueTrigger::PlayAnim, L"mo_ff6_n085_c00"},
    Cue{game::Id::FF6, 50, 11, 136, L"sc_e_0079", L"Celes in the cell cue", CueTrigger::PlayAnim, L"mo_ff6_p007"},
    Cue{game::Id::FF6, 581, 8, 189, L"sc_e_0259_b", L"Terra esper form appears cue", CueTrigger::PlayAnim, L"mo_ff6_p015"},
    // The first factory flash follows the replacement of the six espers.
    Cue{game::Id::FF6, 403, 0, 8, L"sc_e_0402", L"Factory esper magicite cue", CueTrigger::Flash},
    // The distortion precedes the escape. Wait for Celes to move on screen;
    // the soldiers take their parallel tracks on the same puppet call.
    Cue{game::Id::FF6, 403, -7, 946, L"sc_e_0402", L"Factory Celes flash cue", CueTrigger::Lerp, {}, {}, 0, 0.5, CueEvidence::PlayerDraw},
    Cue{game::Id::FF6, 607, 9, 145, L"sc_e_0558_4", L"Opera soldiers onstage cue", CueTrigger::PlayAnim, L"mo_ff6_n003_c05"},
    Cue{game::Id::FF6, 1, 255, 49, L"sc_e_0558_9", L"Blackjack lift off cue", CueTrigger::PlayAnim, L"mo_ff6_v004_c00"},
    Cue{game::Id::FF6, 180, 219, 234, L"sc_e_0555_5", L"Thamasa magicite forms cue", CueTrigger::PlayAnim, L"mo_ff6_b065_c00"},
    Cue{game::Id::FF6, 2, 193, 44, L"sc_e_0673_1", L"Figaro return cue"},
    Cue{game::Id::FF6, 2, 197, 35, L"sc_e_1002_2", L"Light of Judgment sweep cue"},
    Cue{game::Id::FF6, 431, 61, 70, L"sc_e_0607_2", L"Warring Triad flashes cue", CueTrigger::PlayAnim, L"mo_ff6_b009_c00"},
    Cue{game::Id::FF6, 605, 6, 72, L"sc_e_0607_3", L"World of Ruin smoke cue"},
    Cue{game::Id::FF6, 1, 253, 34, L"sc_e_0607_7", L"World of Ruin shockwave cue"},
    Cue{game::Id::FF6, 584, 229, 25, L"sc_e_0607_9", L"World of Ruin planet fracture cue", CueTrigger::PlayAnim, L"", L"", 1.4},
    Cue{game::Id::FF6, 571, 28, 82, L"sc_e_1004", L"Kefka barrier cue"},
    Cue{game::Id::FF6, 592, 11, 41, L"sc_e_1032_14", L"Falcon finale flock cue", CueTrigger::PlayAnim, L"mo_ff6_e016_c00"},
    Cue{game::Id::FF6, 584, 230, 42, L"sc_e_1032_18", L"Ending title card cue", CueTrigger::Show, L"mo_ff6_e101_c00"}
};

using SceneCommand = int (*)(void*, const void*);
SceneCommand native_play = nullptr, native_show = nullptr, native_move_bird_view = nullptr, native_color_fade = nullptr;
SceneCommand native_set_pos = nullptr, native_move = nullptr, native_lerp = nullptr, native_cue_anim = nullptr;
SceneCommand native_move_to = nullptr, native_route = nullptr;
SceneCommand native_shake = nullptr;
SceneCommand native_fade_in = nullptr, native_flash = nullptr;
SceneCommand native_screen_effect = nullptr;
SceneCommand native_look_at = nullptr, native_hide = nullptr;
SceneCommand native_start_flight = nullptr;
SceneCommand native_assign_move_route = nullptr;
SceneCommand native_exec_puppet = nullptr;
uint64_t last_generation = 0;
std::array<bool, cues.size()> queued{};
bool opening_is_new_game = false;
struct PendingFadeFinish {
    size_t index = cues.size();
    uint64_t generation = 0;
};
PendingFadeFinish pending_fade_finish;

constexpr bool observes_motion(CueTrigger trigger)
{
    return trigger == CueTrigger::Move || trigger == CueTrigger::Lerp ||
        trigger == CueTrigger::MoveTo || trigger == CueTrigger::Route;
}

constexpr bool requires_displacement(const Cue& cue)
{
    return observes_motion(cue.trigger) || cue.trigger == CueTrigger::AssignMoveRoute || cue.trigger == CueTrigger::SetPos ||
        (cue.title == game::Id::FF5 && cue.trigger == CueTrigger::MoveBirdView);
}

// A scalar comparison keeps compile-time sorting within the default compiler
// budget. The sign bit keeps the original ordering of signed native actor IDs.
constexpr std::uint64_t cue_key(game::Id title, CueTrigger trigger, int actor)
{
    const auto group = (static_cast<std::uint64_t>(title) << 8) | static_cast<std::uint8_t>(trigger);
    const auto ordered_actor = static_cast<std::uint32_t>(actor) ^ std::uint32_t{0x80000000};
    return (group << 32) | ordered_actor;
}

constexpr auto cue_key(const Cue& cue) { return cue_key(cue.title, cue.trigger, cue.actor); }
constexpr bool matches_map(const Cue& cue, int map)
{
    return cue.map == map || (cue.alternate_map > 0 && cue.alternate_map == map);
}
// Instructions can run every clock. Find the exact actor's small slice before
// asking the interpreter for its script, map and instruction.
constexpr auto ordered_cues = [] {
    std::array<size_t, cues.size()> order{};
    for (size_t index = 0; index < order.size(); ++index) order[index] = index;
    std::sort(order.begin(), order.end(), [](size_t left, size_t right) {
        return cue_key(cues[left]) < cue_key(cues[right]);
    });
    return order;
}();

void* running_scene()
{
    auto* interpreter = ref::instance(kIntegrator);
    return ref::rd<bool>(interpreter, fField) && ref::rd<bool>(interpreter, fWorking) &&
        !ref::rd<bool>(interpreter, fPause) ? interpreter : nullptr;
}

bool shown_particles(void* actor, int& next)
{
    if (!kEffect.is(actor) || !unity::alive(actor) || !ref::rd<bool>(actor, fPlaying)) return false;
    auto* particles = ref::rd<void*>(actor, fParticles);
    const int count = unity::array_length(particles);
    // Larger effects use consecutive slices on the same short observation.
    // The Palamecia eruption and the planet fracture use multiple slices.
    if (count < 1 || count > scene_emitter_limit) return false;
    for (int tried = 0; tried < std::min(count, 8); ++tried) {
        const int index = next % count;
        next = index + 1;
        auto* particle = unity::array_at(particles, index);
        if (unity::alive(particle) && ref::call<int>(mParticleCount, particle) > 0 &&
            displayed::renderer_visible(unity::get_component(particle, kParticleRenderer))) return true;
    }
    return false;
}

void schedule_scene_cue(size_t index, int core_index, uint64_t generation, unity::Vec3 origin, int tile_frame = 0)
{
    queued[index] = true;
    const auto duration = cues[index].observe_seconds;
    const auto deadline = duration > 0 ? frame::now() + duration : 0;
    // Retain only an authored row, the fixed core index and the native event
    // generation. Each deferred observation resolves its current renderer.
    auto observe = [index, core_index, generation, origin, deadline, tile_frame, next = 0]() mutable {
        if (system::field_event_generation() != generation || !ui::prefs::visual_descriptions_enabled()) return false;
        if (deadline > 0 && frame::now() > deadline) return false;
        const auto& cue = cues[index];
        auto* interpreter = running_scene();
        if (!interpreter || !matches_map(cue, ::field::current_map_id()) ||
            ref::rd_str_bounded(interpreter, fScript, 48) != cue.script) return false;
        auto* cores = ref::rd<void*>(interpreter, fCores);
        if (core_index >= unity::array_length(cores)) return false;
        auto* core = unity::array_at(cores, core_index);
        if (!kPuppetCore.is(core) || ref::rd<int>(core, fActorId) != cue.actor) return false;
        if (fieldnav::map_transition::is_screen_fading()) return true;
        auto* actor = ref::rd<void*>(core, fActor);
        if (requires_displacement(cue)) {
            auto* transform = unity::transform(actor);
            if (!transform) return false;
            const auto now = unity::position(transform);
            if (now.x == origin.x && now.y == origin.y && now.z == origin.z) return true;
        }
        const bool player = cue.evidence == CueEvidence::PlayerDraw;
        const auto drawn = cue.evidence == CueEvidence::TileFrame ?
            kTileAnim.is(actor) && ref::call<int>(mTileAnimFrame, actor) != tile_frame :
            cue.evidence == CueEvidence::CameraMove ? kSceneScrollTarget.is(actor) :
            cue.art.empty() && !player ? shown_particles(actor, next) : [&] {
            const auto art = drawn_field_actor_art(actor, cue.pose);
            return player ? !art.empty() : art == cue.art;
        }();
        if (!drawn) return true;
        say(T(cue.text), false);
        return false;
    };
    const double delay = cues[index].settle_seconds;
    if (delay > 0) {
        // This effect begins before an authored initial fade. Start the bounded
        // read near the end of that fade without repeatedly consulting the screen.
        frame::after_seconds(delay, [observe, generation] {
            if (system::field_event_generation() == generation && ui::prefs::visual_descriptions_enabled())
                frame::every_frame(observe, "SceneEffects.Draw", 16);
        }, "SceneEffects.Reveal");
    } else {
        frame::every_frame(observe, "SceneEffects.Draw", duration > 0 ? 320 : 16);
    }
}

uint64_t cue_generation(CueTrigger trigger)
{
    const auto event = system::field_event_generation();
    if (event || (trigger != CueTrigger::StartFlight && trigger != CueTrigger::AssignMoveRoute)) return event;
    return system::ff6_gimmick_event_generation();
}

size_t current_cue(void* core, CueTrigger trigger, int& core_index, uint64_t& generation)
{
    const bool main_command = trigger == CueTrigger::ColorFade || trigger == CueTrigger::Shake ||
        trigger == CueTrigger::FadeIn || trigger == CueTrigger::Flash || trigger == CueTrigger::ScreenEffect ||
        trigger == CueTrigger::StartFlight || trigger == CueTrigger::AssignMoveRoute ||
        trigger == CueTrigger::ExecPuppet;
    core_index = ref::rd<int>(core, fCoreId);
    if (main_command ? core_index != 0 : core_index < 1 || core_index > 32) return cues.size();
    const int actor = main_command ? 0 : ref::rd<int>(core, fActorId);
    const auto title = game::current();
    const auto key = cue_key(title, trigger, actor);
    auto first = std::lower_bound(ordered_cues.begin(), ordered_cues.end(), key,
        [](size_t index, const auto& target) { return cue_key(cues[index]) < target; });
    if (first == ordered_cues.end() || cue_key(cues[*first]) != key ||
        !ref::call<bool>(mFirstClock, core)) return cues.size();
    generation = cue_generation(trigger);
    if (!generation || !ui::prefs::visual_descriptions_enabled()) return cues.size();
    const int instruction = ref::call<int>(mProgramCounter, core);
    if (trigger == CueTrigger::ExecPuppet) {
        auto end = std::upper_bound(first, ordered_cues.end(), key,
            [](const auto& target, size_t index) { return target < cue_key(cues[index]); });
        if (std::none_of(first, end, [instruction](size_t index) { return cues[index].instruction == instruction; }))
            return cues.size();
    }
    auto* interpreter = running_scene();
    if (!interpreter) return cues.size();
    const auto script = ref::rd_str_bounded(interpreter, fScript, 48);
    const int map = ::field::current_map_id();
    if (generation != last_generation) {
        last_generation = generation;
        queued.fill(false);
    }
    for (auto next = first; next != ordered_cues.end() && cue_key(cues[*next]) == key; ++next) {
        const auto index = *next;
        const auto& cue = cues[index];
        if (!queued[index] && matches_map(cue, map) && cue.instruction == instruction && cue.script == script) {
            if (cue.gameplay_opening) {
                // The shared opening scripts on these two maps call
                // SetAdvertisementFlag before the first visual cue. Native
                // local 7 is 1 for attract mode and 0 for a new game.
                // The town and palace cutaways inherit the opening mode.
                if (map == 609 || map == 572)
                    opening_is_new_game = ::field::map_state::local_value(map, 7) == 0;
                if (!opening_is_new_game) return cues.size();
            }
            return index;
        }
    }
    return cues.size();
}

void* assigned_route_transform(const Cue& cue, void** actor)
{
    auto* map = ::field::map_handle();
    auto* controller = ref::rd<void*>(map, ::field::r::fFieldController);
    if (!::field::r::kFieldController.is(controller)) return nullptr;
    *actor = ref::call<void*>(mRouteFieldEntity, controller, cue.route_actor);
    return unity::alive(*actor) ? unity::transform(*actor) : nullptr;
}

int assign_move_route(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    unity::Vec3 origin{};
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.AssignMoveRouteBefore", [&] {
        const auto found = current_cue(core, CueTrigger::AssignMoveRoute, core_index, generation);
        if (found == cues.size()) return;
        void* actor = nullptr;
        if (auto* transform = assigned_route_transform(cues[found], &actor)) {
            origin = unity::position(transform);
            index = found;
        }
    });
    const int result = native_assign_move_route(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.AssignMoveRouteAfter", [&] {
        queued[index] = true;
        const auto session = system::main_game_generation();
        const auto deadline = frame::now() + cues[index].observe_seconds;
        // AssignMoveRoute hands Relm to the field controller. Its first
        // visible step can outlive the short interpreter script. Reacquire
        // the placed actor only while this map and native owner are ready.
        frame::every_frame([=] {
            if (frame::now() > deadline || !ui::prefs::visual_descriptions_enabled() ||
                system::main_game_generation() != session) return false;
            const auto current = cue_generation(CueTrigger::AssignMoveRoute);
            if (current ? current != generation : !system::is_field_navigation_ready()) return false;
            const auto& cue = cues[index];
            if (!matches_map(cue, ::field::current_map_id())) return false;
            if (fieldnav::map_transition::is_screen_fading()) return true;
            void* actor = nullptr;
            auto* transform = assigned_route_transform(cue, &actor);
            if (!transform) return false;
            const auto now = unity::position(transform);
            if (now.x == origin.x && now.y == origin.y && now.z == origin.z) return true;
            if (drawn_field_actor_art(actor) != cue.art) return true;
            say(T(cue.text), false);
            return false;
        }, "SceneEffects.AssignedRoute", 90);
    });
    return result;
}

void queue_native_start(size_t index, uint64_t generation, void* actor)
{
    const auto& cue = cues[index];
    if (queued[index] || system::field_event_generation() != generation ||
        !unity::alive(actor) || !unity::active_in_hierarchy(actor)) return;
    // PlayEffect sets isPlaying after starting its emitter array. For an
    // authored sprite clip, the command and its staged actor own the onset.
    if (cue.art.empty() ?
        !kEffect.is(actor) || !ref::rd<bool>(actor, fPlaying) ||
            unity::array_length(ref::rd<void*>(actor, fParticles)) <= 0 :
        !kSceneActorSprite.is(actor)) return;
    queued[index] = true;
    const auto speak = [index, generation] {
        if (system::field_event_generation() != generation ||
            !ui::prefs::visual_descriptions_enabled() || fieldnav::map_transition::is_screen_fading()) return;
        const auto& row = cues[index];
        auto* interpreter = running_scene();
        if (interpreter && matches_map(row, ::field::current_map_id()) &&
            ref::rd_str_bounded(interpreter, fScript, 48) == row.script) say(T(row.text), false);
    };
    // The asset's actual first flash can occur after a short-lived puppet
    // track returns. Carry only the event identity and cue to that moment.
    if (cue.settle_seconds > 0) frame::after_seconds(cue.settle_seconds, speak, "SceneEffects.NativeStart");
    else speak();
}

void observe_first_play(void* core, CueTrigger trigger)
{
    int core_index = 0;
    uint64_t generation = 0;
    const auto index = current_cue(core, trigger, core_index, generation);
    if (index == cues.size()) return;
    const auto& cue = cues[index];
    if (trigger == CueTrigger::ColorFade) {
        if (fieldnav::map_transition::is_screen_fading()) return;
        queued[index] = true;
        say(T(cue.text), false);
        return;
    }
    auto* actor = ref::rd<void*>(core, fActor);
    if (cue.evidence == CueEvidence::NativeStart) {
        queue_native_start(index, generation, actor);
        return;
    }
    if (cue.evidence == CueEvidence::SpriteShow) {
        // A zero-duration Show commits the active state and alpha before
        // the script can return control to the player on this clock.
        if (kSceneActorSprite.is(actor) && unity::active_in_hierarchy(actor) &&
            ref::rd<float>(actor, fSceneAlpha) > 0 && !fieldnav::map_transition::is_screen_fading()) {
            queued[index] = true;
            say(T(cue.text), false);
        }
        return;
    }
    if (cue.evidence == CueEvidence::CameraMove) {
        if (!kSceneScrollTarget.is(actor)) return;
    } else if (cue.art.empty() && cue.evidence != CueEvidence::PlayerDraw && !kEffect.is(actor)) return;
    unity::Vec3 origin{};
    if (requires_displacement(cue)) {
        auto* transform = unity::transform(actor);
        if (!transform) return;
        origin = unity::position(transform);
    }
    schedule_scene_cue(index, core_index, generation, origin);
}

void observe_tile_animation(size_t index, int core_index, uint64_t generation,
                            void* core, void* region, int previous_frame)
{
    if (!region || ref::rd<void*>(core, fActor) != region) return;
    if (ref::call<int>(mTileAnimFrame, region) != previous_frame &&
        !fieldnav::map_transition::is_screen_fading()) {
        queued[index] = true;
        say(T(cues[index].text), false);
    } else if (cues[index].observe_seconds > 0) {
        schedule_scene_cue(index, core_index, generation, {}, previous_frame);
    }
}

int play_anim(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    int tile_frame = 0;
    void* tile_region = nullptr;
    if (frame::on_main_thread())
        hooks::guarded("SceneEffects.PlayAnimBefore", [&] {
            index = current_cue(core, CueTrigger::PlayAnim, core_index, generation);
            if (index == cues.size() || cues[index].evidence != CueEvidence::TileFrame) return;
            auto* actor = ref::rd<void*>(core, fActor);
            if (!kTileAnim.is(actor) || !mTileAnimFrame.ptr()) return;
            tile_frame = ref::call<int>(mTileAnimFrame, actor);
            tile_region = actor;
        });
    const int result = native_play(core, method);
    if (index != cues.size() && system::field_event_generation() == generation)
        hooks::guarded("SceneEffects.PlayAnimAfter", [&] {
            auto* actor = ref::rd<void*>(core, fActor);
            if (cues[index].evidence == CueEvidence::TileFrame)
                observe_tile_animation(index, core_index, generation, core, tile_region, tile_frame);
            else if (cues[index].evidence == CueEvidence::NativeStart) queue_native_start(index, generation, actor);
            else if (!cues[index].art.empty() || cues[index].evidence == CueEvidence::PlayerDraw || kEffect.is(actor))
                schedule_scene_cue(index, core_index, generation, {});
        });
    return result;
}

int show(void* core, const void* method)
{
    const int result = native_show(core, method);
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.Show", [&] { observe_first_play(core, CueTrigger::Show); });
    return result;
}

template <CueTrigger trigger, SceneCommand& native>
int sprite_change(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    void* actor = nullptr;
    unity::Vec2 direction{};
    constexpr int fading_out = 2; // FieldEntity.FadeStatus.Out
    bool was_fading_out = false;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.SpriteBefore", [&] {
        const auto found = current_cue(core, trigger, core_index, generation);
        if (found == cues.size() || fieldnav::map_transition::is_screen_fading()) return;
        actor = ref::rd<void*>(core, fActor);
        const auto art = drawn_field_actor_art(actor, cues[found].pose);
        if (art.empty() || (!cues[found].art.empty() && art != cues[found].art)) return;
        if constexpr (trigger == CueTrigger::LookAt) direction = ref::rd<unity::Vec2>(actor, fSceneDirection);
        if constexpr (trigger == CueTrigger::Hide) was_fading_out = ref::rd<int>(actor, fSceneFadeStatus) == fading_out;
        index = found;
    });
    const int result = native(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.SpriteAfter", [&] {
        if (system::field_event_generation() != generation || ref::rd<void*>(core, fActor) != actor ||
            !unity::alive(actor)) return;
        if constexpr (trigger == CueTrigger::Hide) {
            const bool fade_begins = !was_fading_out && ref::rd<int>(actor, fSceneFadeStatus) == fading_out;
            if (!fade_begins && unity::active_in_hierarchy(actor) && ref::rd<float>(actor, fSceneAlpha) > 0) return;
        } else {
            const auto after = ref::rd<unity::Vec2>(actor, fSceneDirection);
            if (after.x == direction.x && after.y == direction.y) return;
        }
        queued[index] = true;
        say(T(cues[index].text), false);
    });
    return result;
}

int move_bird_view(void* core, const void* method)
{
    // FFV's airship appears before it flies. Capture the origin for the
    // first native step so its departure requires a visible displacement.
    if (game::is(game::Id::FF5)) {
        if (frame::on_main_thread()) hooks::guarded("SceneEffects.MoveBirdView", [&] {
            observe_first_play(core, CueTrigger::MoveBirdView);
        });
        return native_move_bird_view(core, method);
    }
    const int result = native_move_bird_view(core, method);
    if (frame::on_main_thread())
        hooks::guarded("SceneEffects.MoveBirdView", [&] { observe_first_play(core, CueTrigger::MoveBirdView); });
    return result;
}

int color_fade(void* core, const void* method)
{
    const int result = native_color_fade(core, method);
    if (frame::on_main_thread())
        hooks::guarded("SceneEffects.ColorFade", [&] { observe_first_play(core, CueTrigger::ColorFade); });
    return result;
}

int fade_in(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    const bool owner_thread = frame::on_main_thread();
    if (owner_thread) hooks::guarded("SceneEffects.FadeInBefore", [&] {
        index = current_cue(core, CueTrigger::FadeIn, core_index, generation);
    });
    const int result = native_fade_in(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.FadeInAfter", [&] {
        if (system::field_event_generation() != generation) return;
        queued[index] = true;
        if (cues[index].evidence == CueEvidence::FadeFinish) {
            pending_fade_finish = {index, generation};
            return;
        }
        const auto duration = cues[index].observe_seconds > 0 ? cues[index].observe_seconds : 3.0;
        const double deadline = frame::now() + duration;
        // This main-core cue describes the shot revealed by the fade. The
        // continuance is bounded and keeps no native objects across frames.
        frame::every_frame([index, generation, deadline] {
            if (system::field_event_generation() != generation || frame::now() > deadline ||
                !ui::prefs::visual_descriptions_enabled()) return false;
            if (fieldnav::map_transition::is_screen_fading()) return true;
            auto* interpreter = running_scene();
            const auto& row = cues[index];
            if (interpreter && matches_map(row, ::field::current_map_id()) &&
                ref::rd_str_bounded(interpreter, fScript, 48) == row.script) say(T(row.text), false);
            return false;
        }, "SceneEffects.FadeIn", duration > 3.0 ? 480 : 240);
    });
    if (owner_thread && result == 0 && pending_fade_finish.index != cues.size()) {
        hooks::guarded("SceneEffects.FadeFinish", [&] {
            // FFV's positive-duration fade returns 0 when it clears. The
            // next instruction can leave or cover this shot on the same clock.
            const auto pending = pending_fade_finish;
            pending_fade_finish = {};
            if (system::field_event_generation() != pending.generation ||
                !ui::prefs::visual_descriptions_enabled() || fieldnav::map_transition::is_screen_fading()) return;
            const auto& cue = cues[pending.index];
            auto* interpreter = running_scene();
            if (interpreter && matches_map(cue, ::field::current_map_id()) &&
                ref::call<int>(mProgramCounter, core) == cue.instruction &&
                ref::rd_str_bounded(interpreter, fScript, 48) == cue.script) say(T(cue.text), false);
        });
    }
    return result;
}

int shake(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.ShakeBefore", [&] {
        index = current_cue(core, CueTrigger::Shake, core_index, generation);
    });
    // The admitted main-core command calls the camera shaker synchronously.
    // Preserve its return and announce only after that native call comes back.
    const int result = native_shake(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.ShakeAfter", [&] {
        if (system::field_event_generation() != generation || fieldnav::map_transition::is_screen_fading()) return;
        queued[index] = true;
        say(T(cues[index].text), false);
    });
    return result;
}

int exec_puppet(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.ExecPuppetBefore", [&] {
        index = current_cue(core, CueTrigger::ExecPuppet, core_index, generation);
    });
    // The first native clock starts the authored tracks together. Describe
    // their opening action here, including tracks that finish on this clock.
    const int result = native_exec_puppet(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.ExecPuppetAfter", [&] {
        if (system::field_event_generation() != generation || fieldnav::map_transition::is_screen_fading()) return;
        queued[index] = true;
        say(T(cues[index].text), false);
    });
    return result;
}

int flash(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.FlashBefore", [&] {
        index = current_cue(core, CueTrigger::Flash, core_index, generation);
        if (index != cues.size() && fieldnav::map_transition::is_screen_fading()) index = cues.size();
    });
    // The command itself starts the colored overlay. Check for a covering
    // transition before it runs, then preserve the native return unchanged.
    const int result = native_flash(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.FlashAfter", [&] {
        if (system::field_event_generation() != generation) return;
        queued[index] = true;
        say(T(cues[index].text), false);
    });
    return result;
}

int screen_effect(void* core, const void* method)
{
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.ScreenBefore", [&] {
        index = current_cue(core, CueTrigger::ScreenEffect, core_index, generation);
        if (index != cues.size() && fieldnav::map_transition::is_screen_fading()) index = cues.size();
    });
    // The exact command enables the raster distortion on the current shot.
    const int result = native_screen_effect(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.ScreenAfter", [&] {
        if (system::field_event_generation() != generation) return;
        queued[index] = true;
        say(T(cues[index].text), false);
    });
    return result;
}

using FlightMoveNext = bool (*)(void*, const void*);
FlightMoveNext native_blackjack_move = nullptr;
int32_t blackjack_required_offset = -1, blackjack_elapsed_offset = -1;
uint64_t blackjack_flight_generation = 0;
size_t blackjack_flight_cue = 0;
constexpr float blackjack_flight_duration = 41.f;

bool blackjack_move(void* self, const void* method)
{
    const auto result = native_blackjack_move(self, method);
    if (!blackjack_flight_generation || !frame::on_main_thread() ||
        il2cpp::read_field<float>(self, blackjack_required_offset) != blackjack_flight_duration) return result;
    hooks::guarded("SceneEffects.BlackjackFlight", [&] {
        constexpr float times[] = {2.f, 18.f, 34.f};
        constexpr const wchar_t* lines[] = {
            L"Opera description Blackjack flies over the green land",
            L"Opera description the landscape scrolls beneath the Blackjack",
            L"Opera description Blackjack continues toward the coast",
        };
        if (!result) {
            blackjack_flight_generation = 0;
            return;
        }
        const auto elapsed = il2cpp::read_field<float>(self, blackjack_elapsed_offset);
        if (blackjack_flight_cue >= std::size(times) || !(elapsed >= times[blackjack_flight_cue])) return;
        if (cue_generation(CueTrigger::StartFlight) != blackjack_flight_generation ||
            ::field::current_map_id() != 575 || ::field::current_vehicle_id() != 4) {
            blackjack_flight_generation = 0;
            return;
        }
        const size_t cue = blackjack_flight_cue++;
        if (elapsed - times[cue] > 1.5f || !ui::prefs::visual_descriptions_enabled() ||
            fieldnav::map_transition::is_screen_fading()) return;
        if (auto* interpreter = running_scene(); interpreter &&
            ref::rd_str_bounded(interpreter, fScript, 48) == L"sc_e_0347_2") {
            say(T(lines[cue]), false);
        }
    });
    return result;
}

bool hook_blackjack_flight()
{
    auto* type = kBirdFlight.get();
    auto* move = type ? il2cpp::find_nested_prefix(type, "<MoveTask>d__") : nullptr;
    if (!move) return false;
    blackjack_required_offset = il2cpp::field_offset(move, "requiredSec");
    blackjack_elapsed_offset = il2cpp::field_offset(move, "<elapsedSec>5__2");
    auto* method = il2cpp::find_method(move, "MoveNext", 0);
    return blackjack_required_offset >= 0 && blackjack_elapsed_offset >= 0 && method &&
        hooks::attach_addr(il2cpp::method_pointer(method), "BirdViewAirShipAutoMoveController.MoveTask.MoveNext",
            reinterpret_cast<void*>(&blackjack_move), reinterpret_cast<void**>(&native_blackjack_move));
}

int start_flight(void* core, const void* method)
{
    constexpr int trance = 7;
    size_t index = cues.size();
    int core_index = 0;
    uint64_t generation = 0;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.TranceFlightBefore", [&] {
        index = current_cue(core, CueTrigger::StartFlight, core_index, generation);
        if (index != cues.size()) {
            const auto id = cues[index].map == 575 ? 4 : trance;
            if (::field::current_vehicle_id() != id) index = cues.size();
        }
    });
    const int result = native_start_flight(core, method);
    if (index != cues.size()) hooks::guarded("SceneEffects.TranceFlightAfter", [&] {
        queued[index] = true;
        if (cues[index].map == 575) {
            if (native_blackjack_move) {
                blackjack_flight_generation = generation;
                blackjack_flight_cue = 0;
            }
            return;
        }
        const auto deadline = frame::now() + cues[index].observe_seconds;
        const auto observe = [index, generation, deadline](bool delayed) {
            if ((delayed && frame::now() > deadline) || cue_generation(CueTrigger::StartFlight) != generation ||
                !ui::prefs::visual_descriptions_enabled()) return false;
            if (fieldnav::map_transition::is_screen_fading()) return frame::now() < deadline;
            const auto& cue = cues[index];
            auto* interpreter = running_scene();
            if (!interpreter || !matches_map(cue, ::field::current_map_id()) ||
                ref::rd_str_bounded(interpreter, fScript, 48) != cue.script) return false;
            if (::field::current_vehicle_id() != trance) return false;
            if (drawn_field_actor_art(::field::player()).empty()) return frame::now() < deadline;
            say(T(cue.text), false);
            return false;
        };
        // The initial flight starts before its FadeIn instruction. Let that
        // instruction run before checking whether the world view is visible.
        if (cues[index].observe_seconds >= 1.0 || observe(false))
            frame::every_frame([observe] { return observe(true); }, "SceneEffects.TranceFlightReveal", 90);
    });
    return result;
}

template <CueTrigger trigger, SceneCommand& native>
int motion(void* core, const void* method)
{
    // Move runs across several clocks. Sample its origin before the first
    // native step. SetPos also checks displacement, including effects moved
    // into the scene after their particles have started offscreen.
    if constexpr (observes_motion(trigger)) {
        if (frame::on_main_thread()) hooks::guarded("SceneEffects.Move", [&] { observe_first_play(core, trigger); });
        return native(core, method);
    } else {
        size_t index = cues.size();
        int core_index = 0;
        uint64_t generation = 0;
        unity::Vec3 origin{};
        if (frame::on_main_thread()) hooks::guarded("SceneEffects.SetPosBefore", [&] {
            index = current_cue(core, trigger, core_index, generation);
            if (index == cues.size()) return;
            auto* transform = unity::transform(ref::rd<void*>(core, fActor));
            if (!transform) index = cues.size();
            else origin = unity::position(transform);
        });
        const int result = native(core, method);
        if (index != cues.size() && system::field_event_generation() == generation)
            hooks::guarded("SceneEffects.SetPosAfter", [&] {
                auto* actor = ref::rd<void*>(core, fActor);
                if (cues[index].evidence == CueEvidence::NativeStart) queue_native_start(index, generation, actor);
                else if (!cues[index].art.empty() || kEffect.is(actor)) schedule_scene_cue(index, core_index, generation, origin);
            });
        return result;
    }
}

int cue_anim(void* core, const void* method)
{
    size_t index = cues.size();
    uint64_t generation = 0;
    int core_index = 0;
    int tile_frame = 0;
    void* tile_region = nullptr;
    if (frame::on_main_thread()) hooks::guarded("SceneEffects.CueAnimBefore", [&] {
        index = current_cue(core, CueTrigger::CueAnim, core_index, generation);
        if (index == cues.size() || cues[index].evidence != CueEvidence::TileFrame) return;
        auto* actor = ref::rd<void*>(core, fActor);
        if (!kTileAnim.is(actor) || !mTileAnimFrame.ptr()) return;
        tile_frame = ref::call<int>(mTileAnimFrame, actor);
        tile_region = actor;
    });
    const int result = native_cue_anim(core, method);
    if (index == cues.size() || system::field_event_generation() != generation) return result;
    hooks::guarded("SceneEffects.CueAnimAfter", [&] {
        if (cues[index].evidence == CueEvidence::NativeStart) {
            queue_native_start(index, generation, ref::rd<void*>(core, fActor));
            return;
        }
        if (cues[index].evidence != CueEvidence::TileFrame) {
            schedule_scene_cue(index, core_index, generation, {});
            return;
        }
        observe_tile_animation(index, core_index, generation, core, tile_region, tile_frame);
    });
    return result;
}

int install_effect_cues()
{
    int count = hooks::attach(mPlayAnim, &play_anim, &native_play) ? 1 : 0;
    if (hooks::attach(mShow, &show, &native_show)) ++count;
    if (hooks::attach(mMoveBirdView, &move_bird_view, &native_move_bird_view)) ++count;
    if (hooks::attach(mColorFade, &color_fade, &native_color_fade)) ++count;
    if (game::in(game::kFF5 | game::kFF6)) {
        if (hooks::attach(mFadeIn, &fade_in, &native_fade_in)) ++count;
        if (hooks::attach(mMove, &motion<CueTrigger::Move, native_move>, &native_move)) ++count;
        if (hooks::attach(mLerp, &motion<CueTrigger::Lerp, native_lerp>, &native_lerp)) ++count;
        if (hooks::attach(mMoveTo, &motion<CueTrigger::MoveTo, native_move_to>, &native_move_to)) ++count;
        if (hooks::attach(mCueAnim, &cue_anim, &native_cue_anim)) ++count;
        if (hooks::attach(mShake, &shake, &native_shake)) ++count;
        if (hooks::attach(mFlash, &flash, &native_flash)) ++count;
        if (hooks::attach(mLookAt, &sprite_change<CueTrigger::LookAt, native_look_at>, &native_look_at)) ++count;
        if (hooks::attach(mHide, &sprite_change<CueTrigger::Hide, native_hide>, &native_hide)) ++count;
    }
    if (game::is(game::Id::FF5)) {
        if (hooks::attach(mSetPos, &motion<CueTrigger::SetPos, native_set_pos>, &native_set_pos)) ++count;
        if (hooks::attach(mScreenEffect, &screen_effect, &native_screen_effect)) ++count;
    }
    if (game::is(game::Id::FF6)) {
        if (hooks::attach(mExecPuppet, &exec_puppet, &native_exec_puppet)) ++count;
        if (mRouteFieldEntity.ptr() && hooks::attach(mAssignMoveRoute, &assign_move_route, &native_assign_move_route)) ++count;
        if (hooks::attach(mStartFlight, &start_flight, &native_start_flight)) ++count;
        if (hook_blackjack_flight()) ++count;
        events::on(events::Kind::TitleScreen, [] { opening_is_new_game = false; });
        for (auto event : {events::Kind::TitleScreen, events::Kind::MapChanging, events::Kind::BattleEntering})
            events::on(event, [] { blackjack_flight_generation = 0; });
    }
    if (game::in(game::kFF5 | game::kFF6) &&
        hooks::attach(mRoute, &motion<CueTrigger::Route, native_route>, &native_route)) ++count;
    return count;
}
core::Install install{"SceneEffects", &install_effect_cues, 130};
}
} // namespace ffpr::dialogue
