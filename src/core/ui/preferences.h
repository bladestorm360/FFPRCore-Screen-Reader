#pragma once
// Ports FF1 Core/PreferencesManager.cs, plus FF5's LandingPings, LandingPingVolume and
// EnemyLetters entries (FF5 Core/PreferencesManager.cs: same keys and defaults).
//
// Every MelonPreferences entry of FF1's [FFI_ScreenReader] category: its key (the native
// settings key keeps the MelonPreferences name, so the one-time import is a copy), its default,
// and FF1's getters and setters. Every area reads a setting through these names so all of them
// agree on the default. settings.h stores the values; nothing here keeps state.
//
// FF1 setters saved the MelonPreferences file at once; settings:: saves off the game thread.
// After changing a setting, run notify_changed(key): it runs "Settings.Changed.<Key>" when an
// area defines it (audio loops, entity filters react there).
#include <algorithm>
#include <string>
#include "core.h"
#include "settings.h"
#include "../audio/volume_settings.h"

namespace ui::prefs {
inline constexpr const char* kControlInterception = "ControlInterception";
inline constexpr bool kControlInterceptionDefault = true;

// --- keys ---------------------------------------------------------------------------------
// key                                                                    FF1 display name
inline constexpr const char* kPathfindingFilter = "PathfindingFilter";      // Pathfinding Filter (the old on/off; read once for the mode)
// Pathfinding filter mode (user, 2026-10-11): 0 Current floor (walking reaches it on this
// sub-map), 1 Current map with vehicles (a vehicle the party has here reaches it too),
// 2 Current map (everything; a target cut off on this floor is routed through another floor).
inline constexpr const char* kPathfindingFilterMode = "PathfindingFilterMode";
inline constexpr int kFilterCurrentFloor = 0;
inline constexpr int kFilterCurrentMapWithVehicles = 1;
inline constexpr int kFilterCurrentMap = 2;
inline constexpr int kFilterWorldMap = 3;
inline constexpr const char* kMapExitFilter = "MapExitFilter";              // Map Exit Filter
inline constexpr const char* kEventGroupFilter = "EventGroupFilter";
inline constexpr const char* kStoryGateFilter = "StoryGateFilter";
inline constexpr const char* kEntranceSuffixes = "EntranceSuffixes";
inline constexpr const char* kToLayerFilter = "ToLayerFilter";              // Layer Transition Filter
inline constexpr const char* kWallTones = "WallTones";                      // Wall Tones
inline constexpr const char* kFootsteps = "Footsteps";                      // Footsteps
inline constexpr const char* kAudioBeacons = "AudioBeacons";                // Beacon Navigation
inline constexpr const char* kBeaconMode = "BeaconMode";
inline constexpr int kBeaconFollowRoute = 0, kBeaconObjectLocation = 1;
inline constexpr int kBeaconModeDefault = kBeaconFollowRoute, kBeaconModeMax = kBeaconObjectLocation;
inline const wchar_t* const kBeaconModeNames[2] = {L"Follow route", L"Object location"};
inline constexpr const char* kAutowalk = "Autowalk";
inline constexpr const char* kAutoInteract = "AutoInteract";
inline constexpr const char* kNavigationKeymap = "NavigationKeymap";
inline constexpr const char* kTeleportShortcuts = "TeleportShortcuts";
inline constexpr const char* kSpeechEnabled = "SpeechEnabled";
inline constexpr const char* kSpeakAutowalkPath = "SpeakAutowalkPath";
inline constexpr const char* kFullRouteReadout = "FullRouteReadout";
inline constexpr const char* kAutoRouteReadout = "AutoRouteReadout";
inline constexpr const char* kRouteLegsPerReadout = "RouteLegsPerReadout";
inline constexpr bool kFullRouteReadoutDefault = false, kAutoRouteReadoutDefault = false;
inline constexpr int kRouteLegsDefault = 3, kRouteLegsMin = 1, kRouteLegsMax = 12;
inline constexpr const char* kBeaconWithDirections = "BeaconWithDirections";
inline constexpr const char* kPuzzleGuideVerbosity = "PuzzleGuideVerbosity";
inline constexpr const char* kNavigationPuzzleGuidance = "NavigationPuzzleGuidance";
inline constexpr const char* kOtherPuzzleGuidance = "OtherPuzzleGuidance";
inline constexpr bool kNavigationPuzzleGuidanceDefault = true, kOtherPuzzleGuidanceDefault = true;
inline constexpr int kPuzzleGuideMinimal = 0, kPuzzleGuideVerbose = 1;
inline constexpr int kPuzzleGuideVerbosityDefault = kPuzzleGuideMinimal;
inline constexpr int kPuzzleGuideVerbosityMax = kPuzzleGuideVerbose;
inline constexpr const char* kAutoDetail = "AutoDetail";                    // Auto Announcement Detail
inline constexpr const char* kVisualDescriptions = "VisualDescriptions";
inline constexpr const char* kResultNotificationsOnce = "ResultNotificationsOnce";
inline constexpr const char* kInterruptCharacterTurn = "InterruptCharacterTurn";
inline constexpr const char* kEnemyStatusAnnouncements = "EnemyStatusAnnouncements";
inline constexpr const char* kEnemyCriticalStatus = "EnemyCriticalStatus";
inline constexpr const char* kStatusDamage = "StatusDamage";                // Status Damage Announcements
inline constexpr const char* kModWarnings = "ModWarnings";
inline constexpr const char* kSpoilTreasureChestContents = "SpoilTreasureChestContents";
inline constexpr const char* kStorylineSpoilers = "StorylineSpoilers";
inline constexpr const char* kStickClickNormalization = "StickClickNormalization"; // Stick Click Normalization
inline constexpr const char* kAnnounceOnBeaconRestart = "AnnounceOnBeaconRestart"; // Announce Destination on Beacon Restart
inline constexpr const char* kMenuPositionAnnouncements = "MenuPositionAnnouncements"; // Menu Position Announcements
inline constexpr const char* kExpCounter = "ExpCounter";                    // EXP Counter Sound
inline constexpr const char* kWallBumpVolume = "WallBumpVolume";            // Wall Bump Volume (0-100)
inline constexpr const char* kFootstepVolume = "FootstepVolume";            // Footstep Volume (0-100)
inline constexpr const char* kWallToneVolume = "WallToneVolume";            // Wall Tone Volume (0-100)
inline constexpr const char* kBeaconVolume = "BeaconVolume";                // Beacon Volume (0-100)
inline constexpr const char* kExpCounterVolume = "ExpCounterVolume";        // EXP Counter Volume (0-100)
inline constexpr const char* kEnemyHPDisplay = "EnemyHPDisplay";            // Enemy HP Display: 0 Numbers, 1 Percentage, 2 Hidden
// Stored as "MultiHitDamage", not the obsolete "DamageDisplay" entry (FF1 moved everyone to the
// new default once). 0 = Total only, 1 = With hit count ("14x1552 damage").
inline constexpr const char* kMultiHitDamage = "MultiHitDamage";            // Multi-hit Damage
inline constexpr const char* kAnnounceResultStatChanges = "AnnounceResultStatChanges";
inline constexpr const char* kStatDeltaMode = "StatDeltaMode";             // Stat delta detail: 0 Verbose, 1 Brief
// FF5's entries (FF5 PreferencesManager), kept by their MelonPreferences names.
inline constexpr const char* kLandingPings = "LandingPings";                // Landing Pings
inline constexpr const char* kPuzzleTimingCues = "PuzzleTimingCues";
inline constexpr const char* kLandingPingVolume = "LandingPingVolume";      // Landing Ping Volume (0-100)
inline constexpr const char* kEnemyLetters = "EnemyLetters";                // Enemy Letters (FF5 only)

// --- defaults -----------------------------------------------------------------------------
inline constexpr bool kPathfindingFilterDefault = false;
inline constexpr bool kMapExitFilterDefault = false;
inline constexpr bool kEventGroupFilterDefault = false;
inline constexpr bool kStoryGateFilterDefault = false;
inline constexpr bool kEntranceSuffixesDefault = false;
inline constexpr bool kToLayerFilterDefault = false;
inline constexpr bool kWallTonesDefault = false;
inline constexpr bool kFootstepsDefault = false;
inline constexpr bool kAudioBeaconsDefault = false;
inline constexpr bool kAutowalkDefault = false;
inline constexpr bool kAutoInteractDefault = false;
inline constexpr int kNavigationKeymapDefault = 0;
inline constexpr bool kTeleportShortcutsDefault = false;
inline constexpr bool kSpeechEnabledDefault = true;
inline constexpr bool kSpeakAutowalkPathDefault = false;
inline constexpr bool kBeaconWithDirectionsDefault = false;
inline constexpr bool kAutoDetailDefault = false;
inline constexpr bool kVisualDescriptionsDefault = true; // preserve existing description playback
// Automatic notifications are once per results session; deliberate buffer review
// always retains all displayed messages. An explicitly saved Off still wins.
inline constexpr bool kResultNotificationsOnceDefault = true;
inline constexpr bool kInterruptCharacterTurnDefault = true;
inline constexpr bool kEnemyStatusAnnouncementsDefault = true;
inline constexpr bool kEnemyCriticalStatusDefault = false;
inline constexpr bool kStatusDamageDefault = true;
inline constexpr bool kModWarningsDefault = true;
inline constexpr bool kSpoilTreasureChestContentsDefault = false;
inline constexpr bool kStorylineSpoilersDefault = false;
inline constexpr bool kStickClickNormalizationDefault = false;
inline constexpr bool kAnnounceOnBeaconRestartDefault = false;
inline constexpr bool kMenuPositionAnnouncementsDefault = false;
inline constexpr bool kExpCounterDefault = true;
inline constexpr int kWallBumpVolumeDefault = 50;
inline constexpr int kFootstepVolumeDefault = 50;
inline constexpr int kWallToneVolumeDefault = 50;
inline constexpr int kBeaconVolumeDefault = 50;
inline constexpr int kExpCounterVolumeDefault = 50;
inline constexpr int kEnemyHPDisplayDefault = 2; // Hidden
inline constexpr int kMultiHitDamageDefault = 1;
inline constexpr bool kAnnounceResultStatChangesDefault = true;
inline constexpr int kStatDeltaModeDefault = 0;
inline constexpr bool kLandingPingsDefault = false;
inline constexpr bool kPuzzleTimingCuesDefault = true;
inline constexpr int kLandingPingVolumeDefault = 50;
inline constexpr bool kEnemyLettersDefault = false;

// --- ranges (FF1's setter clamps) -----------------------------------------------------------
inline constexpr int kVolumeMin = 0;
inline constexpr int kVolumeMax = 100;
inline constexpr int kEnemyHPDisplayMax = 2;
inline constexpr int kMultiHitDamageMax = 1;
inline constexpr int kStatDeltaModeMax = 1;
inline constexpr int kPathfindingFilterModeDefault = kFilterCurrentMap;
inline constexpr int kPathfindingFilterModeMax = 3;
inline constexpr int kNavigationKeymapMax = 1;
/// The spoken names of the four modes, mod-text keys in mode order.
inline const wchar_t* const kPathfindingFilterModeNames[4] = {L"Current floor", L"Current map with vehicles", L"Current map", L"World map"};

// --- change notification ------------------------------------------------------------------
/// Run "Settings.Changed.<key>" when an area defines it.
inline void notify_changed(const char* key)
{
    const std::string name = std::string("Settings.Changed.") + key;
    if (actions::defined(name.c_str())) actions::run(name.c_str());
}

// --- toggle getters (FF1: single source of truth, read directly by menu, loops, gameplay) ---
inline bool pathfinding_filter_enabled() { return settings::get_bool(kPathfindingFilter, kPathfindingFilterDefault); }
inline bool map_exit_filter_enabled() { return settings::get_bool(kMapExitFilter, kMapExitFilterDefault); }
inline bool to_layer_filter_enabled() { return settings::get_bool(kToLayerFilter, kToLayerFilterDefault); }
inline bool wall_tones_enabled() { return settings::get_bool(kWallTones, kWallTonesDefault); }
inline bool footsteps_enabled() { return settings::get_bool(kFootsteps, kFootstepsDefault); }
inline bool audio_beacons_enabled() { return settings::get_bool(kAudioBeacons, kAudioBeaconsDefault); }
inline int beacon_mode() { return std::clamp(settings::get_int(kBeaconMode,kBeaconModeDefault),0,kBeaconModeMax); }
inline bool autowalk_enabled() { return settings::get_bool(kAutowalk, kAutowalkDefault); }
inline bool auto_interact_enabled() { return settings::get_bool(kAutoInteract, kAutoInteractDefault); }
inline bool teleport_shortcuts_enabled() { return settings::get_bool(kTeleportShortcuts, kTeleportShortcutsDefault); }
inline bool speech_enabled() { return settings::get_bool(kSpeechEnabled, kSpeechEnabledDefault); }
inline bool speak_autowalk_path_enabled() { return settings::get_bool(kSpeakAutowalkPath, kSpeakAutowalkPathDefault); }
inline bool full_route_readout() { return settings::get_bool(kFullRouteReadout, kFullRouteReadoutDefault); }
inline bool auto_route_readout() { return settings::get_bool(kAutoRouteReadout, kAutoRouteReadoutDefault); }
inline int route_legs_per_readout() {
    return std::clamp(settings::get_int(kRouteLegsPerReadout, kRouteLegsDefault), kRouteLegsMin, kRouteLegsMax);
}
inline bool beacon_with_directions_enabled() { return settings::get_bool(kBeaconWithDirections, kBeaconWithDirectionsDefault); }
// Guide metadata is optional; instructions, choices and safe timing are always
// retained. Missing settings select the owner's default Minimal mode; values
// use the same bounded enumeration as the menu.
inline int puzzle_guide_verbosity() { return std::clamp(settings::get_int(kPuzzleGuideVerbosity, kPuzzleGuideVerbosityDefault), kPuzzleGuideMinimal, kPuzzleGuideVerbosityMax); }
inline bool puzzle_guide_verbose() { return puzzle_guide_verbosity() == kPuzzleGuideVerbose; }
inline bool navigation_puzzle_guidance() { return settings::get_bool(kNavigationPuzzleGuidance,kNavigationPuzzleGuidanceDefault); }
inline bool other_puzzle_guidance() { return settings::get_bool(kOtherPuzzleGuidance,kOtherPuzzleGuidanceDefault); }
inline bool auto_detail_enabled() { return settings::get_bool(kAutoDetail, kAutoDetailDefault); }
inline bool visual_descriptions_enabled() { return settings::get_bool(kVisualDescriptions, kVisualDescriptionsDefault); }
inline bool result_notifications_once_enabled() { return settings::get_bool(kResultNotificationsOnce, kResultNotificationsOnceDefault); }
inline bool interrupt_character_turn_enabled() { return settings::get_bool(kInterruptCharacterTurn, kInterruptCharacterTurnDefault); }
inline bool enemy_status_announcements_enabled() { return settings::get_bool(kEnemyStatusAnnouncements, kEnemyStatusAnnouncementsDefault); }
inline bool enemy_critical_status_enabled() { return settings::get_bool(kEnemyCriticalStatus, kEnemyCriticalStatusDefault); }
inline bool status_damage_enabled() { return settings::get_bool(kStatusDamage, kStatusDamageDefault); }
inline bool mod_warnings_enabled() { return settings::get_bool(kModWarnings, kModWarningsDefault); }
inline bool storyline_spoilers_enabled() { return settings::get_bool(kStorylineSpoilers, kStorylineSpoilersDefault); }
inline bool spoil_treasure_chest_contents_enabled() { return settings::get_bool(kSpoilTreasureChestContents, kSpoilTreasureChestContentsDefault); }
inline bool stick_click_normalization_enabled() { return settings::get_bool(kStickClickNormalization, kStickClickNormalizationDefault); }
inline bool announce_on_beacon_restart_enabled() { return settings::get_bool(kAnnounceOnBeaconRestart, kAnnounceOnBeaconRestartDefault); }
inline bool menu_position_announcements_enabled() { return settings::get_bool(kMenuPositionAnnouncements, kMenuPositionAnnouncementsDefault); }
inline bool exp_counter_enabled() { return settings::get_bool(kExpCounter, kExpCounterDefault); }
inline bool landing_pings_enabled() { return settings::get_bool(kLandingPings, kLandingPingsDefault); }
inline bool puzzle_timing_cues_enabled() { return settings::get_bool(kPuzzleTimingCues, kPuzzleTimingCuesDefault); }
inline bool enemy_letters_enabled() { return settings::get_bool(kEnemyLetters, kEnemyLettersDefault); }
inline bool announce_result_stat_changes_enabled() { return settings::get_bool(kAnnounceResultStatChanges, kAnnounceResultStatChangesDefault); }

// --- value getters ------------------------------------------------------------------------
inline int wall_bump_volume() { return sound::levels::get(kWallBumpVolume, kWallBumpVolumeDefault); }
inline int footstep_volume() { return sound::levels::get(kFootstepVolume, kFootstepVolumeDefault); }
inline int wall_tone_volume() { return sound::levels::get(kWallToneVolume, kWallToneVolumeDefault); }
inline int beacon_volume() { return sound::levels::get(kBeaconVolume, kBeaconVolumeDefault); }
inline int exp_counter_volume() { return sound::levels::get(kExpCounterVolume, kExpCounterVolumeDefault); }
inline int landing_ping_volume() { return sound::levels::get(kLandingPingVolume, kLandingPingVolumeDefault); }
inline int enemy_hp_display() { return settings::get_int(kEnemyHPDisplay, kEnemyHPDisplayDefault); }
/// FF1 PreferencesManager.DamageDisplay (stored as MultiHitDamage).
inline int damage_display() { return settings::get_int(kMultiHitDamage, kMultiHitDamageDefault); }
inline int stat_delta_mode() { return settings::get_int(kStatDeltaMode, kStatDeltaModeDefault); }
inline int navigation_keymap() { return std::clamp(settings::get_int(kNavigationKeymap, kNavigationKeymapDefault), 0, kNavigationKeymapMax); }

// --- value setters (FF1: clamp, then save) --------------------------------------------------
/// FF1 SetIntPreference.
inline void set_int_clamped(const char* key, int value, int min, int max)
{
    settings::set_int(key, std::clamp(value, min, max));
}
inline void set_wall_bump_volume(int v) { sound::levels::set(kWallBumpVolume, v); }
inline void set_footstep_volume(int v) { sound::levels::set(kFootstepVolume, v); }
inline void set_wall_tone_volume(int v) { sound::levels::set(kWallToneVolume, v); }
inline void set_beacon_volume(int v) { sound::levels::set(kBeaconVolume, v); }
inline void set_exp_counter_volume(int v) { sound::levels::set(kExpCounterVolume, v); }
inline void set_landing_ping_volume(int v) { sound::levels::set(kLandingPingVolume, v); }
inline void set_enemy_hp_display(int v) { set_int_clamped(kEnemyHPDisplay, v, 0, kEnemyHPDisplayMax); }
inline void set_damage_display(int v) { set_int_clamped(kMultiHitDamage, v, 0, kMultiHitDamageMax); }

// --- toggle persistence (FF1 Save*) -------------------------------------------------------
inline void save_pathfinding_filter(bool v) { settings::set_bool(kPathfindingFilter, v); }
inline void save_map_exit_filter(bool v) { settings::set_bool(kMapExitFilter, v); }
inline void save_to_layer_filter(bool v) { settings::set_bool(kToLayerFilter, v); }
inline void save_wall_tones(bool v) { settings::set_bool(kWallTones, v); }
inline void save_footsteps(bool v) { settings::set_bool(kFootsteps, v); }
inline void save_audio_beacons(bool v) { settings::set_bool(kAudioBeacons, v); }
inline void save_auto_detail(bool v) { settings::set_bool(kAutoDetail, v); }
inline void save_stick_click_normalization(bool v) { settings::set_bool(kStickClickNormalization, v); }
inline void save_announce_on_beacon_restart(bool v) { settings::set_bool(kAnnounceOnBeaconRestart, v); }
inline void save_menu_position_announcements(bool v) { settings::set_bool(kMenuPositionAnnouncements, v); }
inline void save_exp_counter(bool v) { settings::set_bool(kExpCounter, v); }
inline void save_landing_pings(bool v) { settings::set_bool(kLandingPings, v); }
inline void save_enemy_letters(bool v) { settings::set_bool(kEnemyLetters, v); }

} // namespace ui::prefs
