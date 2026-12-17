#pragma once
#include <string>
#include <string_view>
#include <optional>
#include <vector>

// Renderer-backed UI reads. Main thread, in a verified native screen context.
// Missing/hidden fields stay absent; never substitute character parameter data.
namespace displayed {
void* field(void* object, const char* name);
bool visible(void* component);
/// An active UI container. A disabled controller script does not hide its graphics.
bool container_visible(void* component);
bool world_visible(void* entity);
/// One known native renderer: no child search/allocation, native owner only.
bool renderer_visible(void* renderer);
/// A rendered UI Image with a live sprite (for digit/icon reconstruction).
bool image_visible(void* component);
void* image_sprite(void* component);
std::wstring sprite_atlas_art(void* sprite, std::wstring_view prefix);
std::wstring character_sprite_description(void* status_content);
/// Accessible type equivalent for a rendered UI_Common_Icon equipment sprite.
std::wstring equipment_icon(void* image);
std::wstring text(void* text_component);
/// A text cell on a native cursor-selected row. The scroll mask can still describe the previous frame.
std::wstring focused_row_text(void* text_component);
std::wstring text_field(void* view, const char* name);
std::vector<std::wstring> texts(void* root);
/// Native before/after row, including rendered multiplier/percentage fields.
std::wstring comparison(void* view);
struct Comparison { std::wstring line; bool changed = false; };
Comparison comparison_reading(void* view);
std::wstring comparison_arrow(void* view);
std::wstring pair(void* view, const char* label, const char* value);
std::wstring vitals(void* view);
std::vector<std::wstring> vital_lines(void* view);
std::wstring bar(void* component);
std::wstring character(void* view);
/// Current-only spell charges, separated from short character/vital announcements.
/// At most the eight native levels; hidden labels remain absent.
std::vector<std::wstring> charge_lines(void* view);
/// Main-menu character selection: vitals, job/next-level, remaining shown metadata.
std::wstring character_overview(void* content, void* window);
/// Only on native Formation/Order: derive row from the displayed portrait parent.
std::wstring formation_row(void* window, void* content);
/// Native serialized cursor anchor; row scripts can live on another GameObject.
void* cursor_row(void* cursor, void* contents);
bool cursor_matches(void* cursor, void* content);
/// Read only condition icons whose native sprite is currently rendered.
std::wstring conditions(void* content_or_controller);
std::vector<std::wstring> condition_lines(void* content_or_controller);
std::wstring condition_appearance(void* content_or_controller);
/// A displayed targeting row, respecting its native HP/MP/icon visibility.
std::wstring target(void* content);
/// Active native party-target slots; raw pools may include empty or reordered rows.
int target_count(void* list);
std::wstring spell_row(void* content);
/// The focused field spell's rendered name uses the native disabled palette.
bool field_spell_unavailable(void* content);
/// A rendered equipment permission uses the native enabled or disabled palette.
std::optional<bool> equipment_ability_enabled(void* value);
std::wstring skill_row(void* content);
std::wstring skill_name(void* content);
std::optional<int> skill_percentage(void* content);
std::wstring skill_change(void* content);
void clear_skill_changes();
std::optional<float> bar_fraction(void* component);
/// Decode only visible digit sprites. Unknown/hidden/incomplete numbers stay absent.
std::optional<int> sprite_number(const std::vector<void*>& images);
}
