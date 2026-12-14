#include "../../core/battle/battle.h"
#include "../../core/core.h"
#include "../../core/displayed_ui.h"
#include "../../core/input/input.h"
#include "../../core/modtext.h"
#include "../../core/refs.h"
#include "../../core/text.h"
#include "../../core/ui_util.h"
#include "../../core/unity.h"

namespace ffpr::ff6 {
namespace {
constexpr auto kFF6 = game::kFF6;
ref::Class kBattleUi{"Last.UI", "BattleUIManager", kFF6};
ref::Class kMenu{"Last.UI.KeyInput", "BattleMenuController", kFF6};
ref::Class kInfo{"Last.UI.KeyInput", "BattleInfomationController", kFF6};
ref::Class kInput{"Last.UI.KeyInput", "BattleCommandInputController", kFF6};
ref::Class kImages{"Last.UI.KeyInput", "SpecialAbilityCommandImageController", kFF6};
ref::Class kIcon{"Last.UI", "SpecialAbilityCommandImageContent", kFF6};
ref::Class kKeyIcon{"Last.UI.KeyInput", "KeyIconController", kFF6};
ref::Field fMenu{kBattleUi, "controller"}, fInfo{kMenu, "infomationController"};
ref::Field fInput{kMenu, "commandInputController"}, fState{kInfo, "stateMachine"};
ref::Field fCommands{kInfo, "currentSpecialCommandIdList"};
ref::Field fImages{kInput, "commandImageController"}, fIcons{kImages, "iconsList"};
ref::Field fEnabled{kIcon, "<IsEnable>k__BackingField"};
ref::Field fArrow{kIcon, "upArrowImage"}, fDiagonal{kIcon, "diagonalArrowImage"};
ref::Field fKeyIcon{kIcon, "keyIconController"}, fKeyView{kKeyIcon, "view"};

std::wstring button_text(int command, void* icon)
{
    void* key = ref::rd<void*>(icon, fKeyIcon);
    if (!displayed::container_visible(key)) return {};
    void* view = ref::rd<void*>(key, fKeyView);
    if (auto label = displayed::text_field(view, "keyText"); !label.empty()) return label;
    void* labels = displayed::field(view, "iconTextList");
    const int count = unity::list_count(labels);
    if (count > 4) return {};
    for (int i = 0; i < count; ++i)
        if (auto label = displayed::text(unity::list_at(labels, i)); !label.empty()) return label;
    // A controller glyph has no text. Require its actual visible graphic
    // before supplying the action name from the command's native meaning.
    void* graphics = displayed::field(view, "iconImageList");
    const int graphic_count = unity::list_count(graphics);
    if (graphic_count < 1 || graphic_count > 4) return {};
    bool drawn = false;
    for (int i = 0; i < graphic_count && !drawn; ++i)
        drawn = displayed::image_visible(unity::list_at(graphics, i));
    if (!drawn) return {};
    switch (command) {
    case 8: return T(L"Confirm");
    case 9: return input::left_trigger_label();
    case 10: return input::right_trigger_label();
    default: return {};
    }
}

std::wstring visible_sequence()
{
    if (!battle::battle_presentation_ready()) return {};
    void* menu = ref::rd<void*>(ref::instance(kBattleUi), fMenu);
    if (!kMenu.is(menu)) return {};
    void* info = ref::rd<void*>(menu, fInfo);
    constexpr int kSpecialAbilityInput = 9;
    if (!kInfo.is(info) || ui::state_tag(info, fState) != kSpecialAbilityInput) return {};
    void* input = ref::rd<void*>(menu, fInput);
    if (!displayed::container_visible(input)) return {};
    void* icons = ref::rd<void*>(ref::rd<void*>(input, fImages), fIcons);
    void* commands = ref::rd<void*>(info, fCommands);
    const int count = unity::list_count(commands);
    if (count < 1 || count > 10 || unity::list_count(icons) < count) return {};

    constexpr const wchar_t* directions[] = {
        L"Left", L"Up-Left", L"Up", L"Up-Right", L"Right", L"Down-Right", L"Down", L"Down-Left"
    };
    std::vector<std::wstring> parts;
    parts.reserve(count);
    // The native renderer fills icons in the same order as the current input
    // list. Section updates gray completed/remaining slots without reordering.
    for (int i = 0; i < count; ++i) {
        void* icon = unity::list_at(icons, i);
        if (!ref::rd<bool>(icon, fEnabled) || !displayed::container_visible(icon)) continue;
        const int command = unity::list_value<int32_t>(commands, i);
        if (command >= 0 && command < 8) {
            if (displayed::image_visible(ref::rd<void*>(icon, command % 2 ? fDiagonal : fArrow)))
                parts.push_back(T(directions[command]));
        } else if (auto label = button_text(command, icon); !label.empty()) {
            parts.push_back(std::move(label));
        }
    }
    return parts.empty() ? std::wstring{} : TF(L"Blitz input: {0}", {text::join(parts, L", ")});
}

int install_blitz_input()
{
    queries::define_text("FF6.BlitzInput.Details", &visible_sequence);
    return 0;
}
core::Install s_blitz_input{"FF6.BlitzInput", &install_blitz_input, 510, kFF6};
}
}
