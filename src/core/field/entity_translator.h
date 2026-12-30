#pragma once
#include <string>
#include "npc_names.h"

// FF1 Utils/EntityTranslator.cs: Japanese map-object names (PropertyEntity.Name, GameObject
// names) translated to the game's language from the running game's own translation.json
// (data::game_json("translation")). Game content stays per game. Main thread.
namespace field {
/// Prepare immutable translation lookup/count on the data worker before map readiness.
void prepare_entity_translations();

/// EntityTranslator.Translate: the name in the game's language, or the name unchanged.
std::wstring translate_entity_name(const std::wstring& japanese_name);
/// Exact per-map naming correction, with the ordinary translation as fallback.
/// Scoped dictionary keys never alter raw entity/route identity or numbering.
std::wstring translate_entity_name_for_map(const std::wstring& raw, int map_id);
/// Exact reviewed service actor; falls back to per-map/ordinary naming. Actor
/// and raw identity are both required: different vendors can share one raw name.
std::wstring translate_entity_name_for_actor(const std::wstring& raw, int map_id, int entity_id, bool spoilers = false);
/// Resolve the live actor name shared by discovery and nearby interaction speech.
std::wstring npc_navigation_name(void* field_entity, const std::wstring* object_name = nullptr);
/// Normalize a converted NPC label, then translate any descriptive remainder exposed by
/// nested developer prefixes. Keep its source ordinal separately for stable group ordering.
npc_names::Label npc_display_label(const std::wstring& converted_name);
// Same resolver/normalization, with native map-name tracking disabled. Call
// only with owned text and a copied LocaleScope after translation preparation.
std::wstring translate_entity_name_snapshot(const std::wstring& japanese_name);
std::wstring translate_entity_name_snapshot(const std::wstring& raw, int map_id);
std::wstring translate_entity_name_snapshot(const std::wstring& raw, int map_id, int entity_id, bool spoilers = false);
npc_names::Label npc_display_label_snapshot(const std::wstring& converted_name);
/// EntityTranslator.ContainsJapanese (hiragana, katakana, CJK ideographs).
bool contains_japanese(const std::wstring& s);
/// EntityTranslator.ClearUntranslatedTracking (MapTransitionPatches.ResetMapTracking calls it).
void clear_untranslated_tracking();
/// EntityTranslator.TranslationCount.
int translation_count();
/// .NET char.IsDigit for the scripts the games use (ASCII and full-width digits).
bool is_decimal_digit(wchar_t c);

} // namespace field
