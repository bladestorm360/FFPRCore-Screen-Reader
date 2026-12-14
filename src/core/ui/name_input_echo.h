#pragma once
#include <string>
#include <string_view>

namespace ui::name_input {
inline constexpr size_t max_name_length = 128;
inline constexpr int backspace = 8, delete_forward = 127, up = 273, down = 274, right = 275, left = 276;
struct Caret { int anchor, focus; };

inline bool observed_key(int key) { return key == backspace || key == delete_forward || (key >= up && key <= left); }

inline std::wstring characters(std::wstring_view text, size_t first, size_t last)
{
    const auto high = [](wchar_t value) { return value >= 0xD800 && value <= 0xDBFF; };
    const auto low = [](wchar_t value) { return value >= 0xDC00 && value <= 0xDFFF; };
    // A Unity caret is expressed in UTF-16 units. Preserve both halves of
    // a surrogate pair even when a native movement crosses only one unit.
    if (first > 0 && low(text[first]) && high(text[first - 1])) --first;
    if (last < text.size() && high(text[last - 1]) && low(text[last])) ++last;
    return std::wstring(text.substr(first, last - first));
}

inline std::wstring echo(std::wstring_view before, std::wstring_view after, Caret old, Caret current, int key)
{
    const auto valid = [](int offset, size_t length) { return offset >= 0 && static_cast<size_t>(offset) <= length; };
    if (before.size() > max_name_length || after.size() > max_name_length ||
        !valid(old.focus, before.size()) || !valid(old.anchor, before.size()) ||
        !valid(current.focus, after.size())) return {};
    if (key == backspace || key == delete_forward) {
        if (after.size() >= before.size()) return {};
        const int start = old.anchor != old.focus ? (old.anchor < old.focus ? old.anchor : old.focus) :
            key == backspace ? current.focus : old.focus;
        const auto first = static_cast<size_t>(start);
        const auto last = first + before.size() - after.size();
        if (last > before.size() || after.substr(0, first) != before.substr(0, first) ||
            after.substr(first) != before.substr(last)) return {};
        return characters(before, first, last);
    }
    if ((key != left && key != right) || before != after || current.focus == old.focus) return {};
    const size_t crossed = current.focus < old.focus ? current.focus : current.focus - 1;
    return characters(after,crossed,crossed + 1);
}
}
