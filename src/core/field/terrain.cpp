#include "terrain.h"
#include "terrain_labels.h"
#include "baked_nav.h"
#include "field_internal.h"
#include "../battle/battle.h"
#include "../core.h"
#include "../modtext.h"
#include "../say.h"

namespace field::terrain {
namespace {
constexpr auto supported_games = game::kFF5 | game::kFF6;
ref::Method mModelId{r::kMapModel, "GetId", 0};
ref::Method mAreaId{r::kMapModel, "GetAreaId", 0};
ref::Field fConversionFootId{r::kMapModel, "conversionFootId"};
ref::Method mCellAttribute{r::kFieldController, "GetCellAttribute", 1};
ref::Class kBattlePlug{"Last.Battle", "BattlePlugManager", supported_games};
ref::Method mBattlePlug{kBattlePlug, "Instance", 0};
ref::Field fBattleInstances{kBattlePlug, "<InstantiateManager>k__BackingField"};
ref::Field fBattleOptions{kBattlePlug, "<BattleOption>k__BackingField"};
ref::Class kBattleInstances{"Last.Battle", "InstantiateManager", supported_games};
ref::Field fGaiaBackground{kBattleInstances, "battleBackGroundAssetId"};
ref::Class kBattleOption{"Last.Battle", "BattleOption", supported_games};
ref::Field fShownBackground{kBattleOption, "nowBackGroundAssetId"};

int converted_foot(void* model, int foot)
{
    if (foot <= 32) return foot;
    // FFV uses raw attributes above 32 as story-conversion IDs. Read only the
    // current model's short conversion table if a raw ID reaches this reader.
    void* conversions = ref::rd<void*>(model, fConversionFootId);
    const int count = unity::dict_count(conversions);
    if (count < 1 || count > 32) return foot;
    for (int index = 0; index < count; ++index) {
        uint64_t key = 0, value = 0;
        if (unity::dict_entry(conversions, index, key, value, 4, 4) &&
            key == static_cast<uint64_t>(foot) && value > 0 && value <= 32) {
            return static_cast<int>(value);
        }
    }
    return foot;
}

const wchar_t* field_label()
{
    void* controller = map_handle();
    if (!controller || !r::kFieldController.is(controller)) return nullptr;
    void* manager = ref::rd<void*>(controller, r::fMapManager);
    void* model = ref::rd<void*>(manager, r::fCurrentMapModel);
    if (!model) return nullptr;
    const auto title = game::current();
    const int id = ref::call<int>(mModelId, model);
    if (id <= 0 || id != current_map_id()) return nullptr;
    const auto* map = baked_nav::prepared() ? baked::submap_by_map_id(id) : nullptr;
    if (!map) return nullptr;
    if (!map->world) return local_label(title, id, ref::call<int>(mAreaId, model));

    baked_route::Cell cell{};
    if (!baked_nav::player_cell(controller, player(), cell) ||
        cell.x < 0 || cell.y < 0 || cell.x >= map->width || cell.y >= map->height) return nullptr;
    // Use the encounter grid reader at the exact player cell. The baked
    // attribute is a fallback on world maps with no live encounter grid.
    int foot = ref::call<int>(mCellAttribute, controller,
                             unity::Vec2{static_cast<float>(cell.x), static_cast<float>(cell.y)});
    if (foot <= 0) foot = baked::attribute(baked::grids(*map), cell.x, cell.y);
    return world_label(title, id, converted_foot(model, foot));
}

const wchar_t* current_battle_label()
{
    void* plug = ref::call_static<void*>(mBattlePlug);
    if (!plug) return nullptr;
    void* instances = ref::rd<void*>(plug, fBattleInstances);
    const int original = ref::rd<int>(instances, fGaiaBackground);
    const auto title = game::current();
    if (title == game::Id::FF5) {
        // Gaia uses the encounter's resolved background in InstantiateManager.
        return battle_label(title, original);
    }
    void* options = ref::rd<void*>(plug, fBattleOptions);
    const int displayed = ref::rd<int>(options, fShownBackground);
    return battle_label(title, displayed > 0 ? displayed : original);
}
}

bool supported()
{
    return game::in(supported_games);
}

void announce_field()
{
    if (!supported() || !queries::is("GameStatePatches.IsFieldNavigationReady") ||
        queries::is("GameStatePatches.IsInputTransitionBlocked")) return;
    const auto* label = field_label();
    ffpr::say(label ? T(label) : T(L"Terrain unavailable"), true);
}

void announce_battle()
{
    if (!supported() || !ffpr::battle::battle_presentation_ready() ||
        queries::is("GameStatePatches.IsInputTransitionBlocked")) return;
    const auto* label = current_battle_label();
    ffpr::say(label ? T(label) : T(L"Terrain unavailable"), true);
}
}
