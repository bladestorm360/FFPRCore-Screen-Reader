#include "field_api.h"
#include "field_internal.h"
#include "map_description_languages.h"
#include "map_state.h"
#include "../core.h"
#include "../modtext.h"
#include "../say.h"
#include "../settings.h"

#if defined(FFPR_COMPLETE_MAP_CATALOGS) || defined(FFPR_OFFLINE_CHECK)
namespace field {
namespace {
ref::Method mDescriptionMapId{r::kMapModel, "GetId", 0};
constexpr size_t kMaxLandmarkStates = 8;

void announce_description()
{
    if (queries::is("GameStatePatches.IsInputTransitionBlocked") ||
        !queries::is("GameStatePatches.IsFieldNavigationReady") || !data::game_data_ready()) return;

    // Match the displayed field's model to the provision ID. Never fall back
    // to save data or cache the last room across a load or a floor change.
    const int id = current_map_id();
    if (id <= 0) return;
    auto* controller = map_handle();
    if (!controller || !r::kFieldController.is(controller)) return;
    auto* manager = ref::rd<void*>(controller, r::fMapManager);
    auto* model = ref::rd<void*>(manager, r::fCurrentMapModel);
    if (!model || ref::call<int>(mDescriptionMapId, model) != id) return;

    // The data worker publishes the immutable selected-title catalog. This
    // request has no dependency on player position, collision or route state.
    const auto* entry = data::game_json("mapdescriptions").get(std::to_wstring(id));
    const auto language = map_descriptions::locale_for(settings::get_int(map_descriptions::language_setting, 0), modtext::lang());
    const auto* text = entry ? entry->get(language) : nullptr;
    if (!text || !text->is_string() || text->s.empty()) {
        modtext::LocaleScope locale(language);
        ffpr::say(T(L"Map description unavailable"), true);
        return;
    }
    const auto* landmarks = entry->get(L"landmarks");
    if (!landmarks || landmarks->type != json::Value::Type::Array ||
        landmarks->arr.empty() || landmarks->arr.size() > kMaxLandmarkStates) {
        ffpr::say(text->s, true);
        return;
    }

    // The game scripts establish these major visible changes before field
    // input resumes. Unknown or unrelated scenario state leaves the base
    // description intact. This visits at most eight flags per request.
    std::wstring description = text->s;
    for (const auto& landmark : landmarks->arr) {
        const auto* flag = landmark.get(L"flag");
        const auto* value = landmark.get(L"value");
        const auto* phrase = landmark.get(language);
        if (!flag || flag->type != json::Value::Type::Number || flag->n < 0 || flag->n >= 1024 ||
            !value || value->type != json::Value::Type::Number || (value->n != 0 && value->n != 1) ||
            !phrase || !phrase->is_string() || phrase->s.empty()) continue;
        const auto actual = map_state::ready_scenario_flag(static_cast<int>(flag->n));
        if (actual && *actual == value->n) {
            description += L' ';
            description += phrase->s;
        }
    }
    ffpr::say(description, true);
}

int install_description()
{
    actions::define("Mod.AnnounceMapDescription", &announce_description);
    return 0;
}
core::Install map_description_install{"Field.MapDescription", &install_description, 100};
}
}
#endif
