#pragma once

#include <array>
#include <string>

namespace field::map_descriptions {

inline constexpr char language_setting[] = "MapDescriptionLanguage";

struct Language {
    const wchar_t* label;
    const wchar_t* code;
};

// Preserve the saved indices. The explicit options follow the game's text
// language IDs, with Auto stored as zero and autonyms as menu labels.
inline constexpr std::array languages{
    Language{L"Auto (game language)", L""}, Language{L"日本語", L"ja"}, Language{L"English", L"en"},
    Language{L"Français", L"fr"}, Language{L"Italiano", L"it"}, Language{L"Deutsch", L"de"},
    Language{L"Español", L"es"}, Language{L"한국어", L"ko"}, Language{L"繁體中文", L"zht"},
    Language{L"简体中文", L"zhc"}, Language{L"Русский", L"ru"}, Language{L"ไทย", L"th"},
    Language{L"Português (Brasil)", L"pt"},
};

inline std::wstring locale_for(int choice, const std::wstring& auto_locale)
{
    if (choice <= 0 || choice >= static_cast<int>(languages.size())) return auto_locale;
    return languages[choice].code;
}

} // namespace field::map_descriptions
