#include <algorithm>
#include <string>
#include <vector>
#include "core.h"
#include "dedup.h"
#include "hooks.h"
#include "modtext.h"
#include "refs.h"
#include "say.h"
#include "text.h"
#include "unity.h"
#include "dialogue/dialogue.h"

namespace ffpr::dialogue {
namespace {

ref::Class kMwm{"Last.Message", "MessageWindowManager"};
ref::Class kWindow{"Last.Message", "MessageWindowController"};
ref::Class kPressWait{"Last.Message", "MessageWindowManager.PressWaitData"};
ref::Class kPressWaitFF6{"Last.Message", "MessageWindowManager.PressWaitData", game::kFF6};
ref::Field fMessageList{kMwm, "messageList"};
ref::Field fNewPageLineList{kMwm, "newPageLineList"};
ref::Field fPressWaitList{kMwm, "pressWaitList"};
ref::Field fSpeakerValue{kMwm, "spekerValue"};         // (sic) the game's spelling
ref::Field fCurrentPageNumber{kMwm, "currentPageNumber"};
ref::Field fMessageLineIndex{kMwm, "messageLineIndex"};
ref::Field fCurrentWindow{kMwm, "currentWindowController"};
ref::Field fNewLineCount{kWindow, "newLineCount"};
ref::Field fWaitLine{kPressWait, "LineNamber"};        // (sic) the game's spelling
ref::Field fWaitStart{kPressWait, "StartIndex"};
ref::Field fWaitColumn{kPressWaitFF6, "LinIndex"};
ref::Method mSetContent{kMwm, "SetContent", 1};
ref::Method mPlayingInit{kMwm, "PlayingInit", 0};
ref::Method mClose{kMwm, "Close", 0};

constexpr const char* kCtxSpeaker = "Dialogue.Speaker";
constexpr int kMaxLines = 512;
constexpr int kMaxWaits = 512;
constexpr int kMaxCharacters = 32768;
struct Position {
    int line;
    int column;
};

std::vector<std::wstring> g_lines;
std::vector<int> g_line_offsets;
std::vector<int> g_page_ends;
std::vector<Position> g_waits;
int g_page = -1;
int g_page_start = 0;
int g_consumed = -1;
std::wstring g_current_speaker;
std::wstring g_last_text;
bool g_in_dialogue = false;

// CleanMessage: strip icon markup, newlines to spaces, collapse double spaces, trim.
std::wstring clean_message(std::wstring_view message)
{
    if (message.empty()) return {};
    std::wstring clean = text::trim(text::strip_markup(message));
    for (wchar_t& c : clean)
        if (c == L'\n' || c == L'\r') c = L' ';
    std::wstring out;
    out.reserve(clean.size());
    // FFVI's displayed Blitz tutorial uses literal arrow glyphs. Some
    // screen readers skip them at normal punctuation levels.
    const bool speak_directions = game::is(game::Id::FF6);
    constexpr std::wstring_view arrows = L"\u2190\u2196\u2191\u2197\u2192\u2198\u2193\u2199";
    constexpr const wchar_t* directions[] = {
        L"Left", L"Up-Left", L"Up", L"Up-Right", L"Right", L"Down-Right", L"Down", L"Down-Left"
    };
    for (wchar_t c : clean) {
        if (c == L' ' && !out.empty() && out.back() == L' ') continue;
        const auto arrow = speak_directions ? arrows.find(c) : std::wstring_view::npos;
        if (arrow == std::wstring_view::npos) out.push_back(c);
        else out += T(directions[arrow]);
    }
    return text::trim(out);
}

std::wstring segment_text(Position start, Position end)
{
    std::wstring out;
    for (int i = start.line; i <= end.line && i < static_cast<int>(g_lines.size()); ++i) {
        const std::wstring_view line = g_lines[i];
        const int first = i == start.line ? start.column : 0;
        const int last = i == end.line ? end.column : static_cast<int>(line.size());
        if (last <= first) continue;
        auto part = clean_message(line.substr(first, last - first));
        if (part.empty()) continue;
        if (!out.empty()) out += L" ";
        out += part;
    }
    return out;
}

void reset_message()
{
    g_lines.clear();
    g_line_offsets.clear();
    g_page_ends.clear();
    g_waits.clear();
    g_page = -1;
    g_consumed = -1;
    g_last_text.clear();
}

// Native SetContent strips the control tags from the lines and records the
// confirmation points separately. Take a bounded copy before playback consumes them.
bool snapshot_content(void* self, void* list, int count)
{
    if (count > kMaxLines || !fNewPageLineList || !fPressWaitList) return false;
    const bool local_wait_offsets = game::is(game::Id::FF6);
    int length = 0;
    for (int i = 0; i < count; ++i) {
        void* line = unity::list_at(list, i);
        const int chars = il2cpp::read_field<int32_t>(line, static_cast<int32_t>(il2cpp::kStringLengthOff));
        if (chars < 0 || chars > kMaxCharacters - length) return false;
        g_line_offsets.push_back(length);
        g_lines.push_back(ref::str(line));
        if (static_cast<int>(g_lines.back().size()) != chars) return false;
        length += chars;
    }

    void* breaks = ref::rd<void*>(self, fNewPageLineList);
    const int nbreaks = unity::list_count(breaks);
    if (nbreaks < 0 || nbreaks > kMaxLines) return false;
    for (int i = 0; i < nbreaks; ++i) {
        const int line = unity::list_value<int32_t>(breaks, i);
        if (line >= 0 && line < count) g_page_ends.push_back(line);
    }
    std::sort(g_page_ends.begin(), g_page_ends.end());

    void* waits = ref::rd<void*>(self, fPressWaitList);
    const int nwaits = unity::list_count(waits);
    if (nwaits < 0 || nwaits > kMaxWaits) return false;
    if (nwaits > 0 && (!fWaitLine || !(local_wait_offsets ? fWaitColumn : fWaitStart))) return false;
    for (int i = 0; i < nwaits; ++i) {
        void* wait = unity::list_at(waits, i);
        if (!wait) return false;
        const int line = ref::rd<int32_t>(wait, fWaitLine);
        if (line < 0 || line >= count) return false;
        const int column = ref::rd<int32_t>(wait, local_wait_offsets ? fWaitColumn : fWaitStart);
        if (column < -1 || column > kMaxCharacters ||
            (local_wait_offsets && (column < 0 || column > static_cast<int>(g_lines[line].size())))) return false;
        g_waits.push_back({line, column});
    }
    return true;
}

// FF I–V store the last character before a wait in a message-wide coordinate,
// excluding an extra position for each earlier automatic page. FF VI also
// provides the line-local UTF-16 insertion point.
Position wait_position(int index, int automatic_pages)
{
    Position wait = g_waits[index];
    if (!game::is(game::Id::FF6))
        wait.column += 1 + automatic_pages - g_line_offsets[wait.line];
    return wait;
}

void playing_init_postfix(void* self)
{
    if (!g_in_dialogue || g_lines.empty() || !fCurrentPageNumber || !fMessageLineIndex) return;
    const int page = ref::rd<int32_t>(self, fCurrentPageNumber);
    const int remaining = unity::list_count(ref::rd<void*>(self, fPressWaitList));
    const int consumed = static_cast<int>(g_waits.size()) - remaining;
    if (page < 0 || page > kMaxLines || remaining < 0 || consumed < 0 ||
        (page == g_page && consumed == g_consumed)) return;
    if (page != g_page) g_page_start = ref::rd<int32_t>(self, fMessageLineIndex);
    g_page = page;
    g_consumed = consumed;
    const int count = static_cast<int>(g_lines.size());
    if (g_page_start < 0 || g_page_start >= count) return;

    // Native PlayingInit runs when rendering starts or resumes. A press marker
    // is removed on entering its wait, but playback resumes only after advance.
    // Whole pages can end at an authored break or at the active window's line limit.
    auto explicit_end = std::lower_bound(g_page_ends.begin(), g_page_ends.end(), g_page_start);
    const int automatic_pages = page - static_cast<int>(explicit_end - g_page_ends.begin());
    int end_line = explicit_end == g_page_ends.end() ? count : *explicit_end + 1;
    void* window = ref::rd<void*>(self, fCurrentWindow);
    const int line_limit = ref::rd<int32_t>(window, fNewLineCount);
    if (line_limit > 0 && line_limit < count) end_line = std::min(end_line, g_page_start + line_limit);

    Position start{g_page_start, 0};
    Position end{end_line, 0};
    if (consumed > 0 && g_waits[consumed - 1].line >= g_page_start)
        start = wait_position(consumed - 1, automatic_pages);
    if (remaining > 0 && g_waits[consumed].line < end_line)
        end = wait_position(consumed, automatic_pages);
    if (start.line >= end_line || end.line < start.line || start.column < 0 || end.column < 0 ||
        start.column > static_cast<int>(g_lines[start.line].size()) ||
        (end.line < count && end.column > static_cast<int>(g_lines[end.line].size()))) return;

    std::wstring text_ = segment_text(start, end);
    if (text_.empty()) return;

    const std::wstring speaker = ref::rd_str(self, fSpeakerValue);
    if (!text::is_blank(speaker)) g_current_speaker = clean_message(speaker);
    const bool first_segment = g_last_text.empty();
    g_last_text = g_current_speaker.empty() ? text_ : g_current_speaker + L": " + text_;
    if (!g_current_speaker.empty() && dedup::text(kCtxSpeaker, g_current_speaker, dedup::Scope::Dialogue)) {
        text_ = g_last_text;
    }

    if (first_segment && page == 0) {
        auto cue = action_cue_at_dialogue();
        if (!cue.empty()) text_ = cue + L" " + text_;
    }
    ffpr::say(text_, false);
}

using SetContent_t = void (*)(void* self, void* content_list, const void* mi);
using Void_t = void (*)(void* self, const void* mi);
SetContent_t o_SetContent;
Void_t o_PlayingInit;
Void_t o_Close;

void d_SetContent(void* self, void* content_list, const void* mi)
{
    o_SetContent(self, content_list, mi);
    hooks::guarded("MessageWindow.SetContent", [&] {
        void* list = ref::rd<void*>(self, fMessageList);
        const int count = unity::list_count(list);
        if (count <= 0) return; // An empty native update does not start a dialogue.
        reset_message();
        g_in_dialogue = true;
        if (!snapshot_content(self,list,count)) g_lines.clear();
    });
}

void d_PlayingInit(void* self, const void* mi)
{
    o_PlayingInit(self, mi);
    hooks::guarded("MessageWindow.PlayingInit", [&] { playing_init_postfix(self); });
}

void d_Close(void* self, const void* mi)
{
    o_Close(self, mi);
    hooks::guarded("MessageWindow.Close", [] {
        reset_message();
        g_current_speaker.clear();
        g_in_dialogue = false;
        events::fire(events::Kind::DialogueClosed);   // resets the Dialogue dedup scope
    });
}

int install()
{
    int n = 0;
    if (hooks::attach(mSetContent, &d_SetContent, &o_SetContent)) ++n;
    if (hooks::attach(mPlayingInit, &d_PlayingInit, &o_PlayingInit)) ++n;
    if (hooks::attach(mClose, &d_Close, &o_Close)) ++n;

    queries::define("MessageWindowPatches.IsInDialogue", [] { return g_in_dialogue; });
    actions::define("MessageWindowPatches.RepeatLastDialogue", [] { repeat_last_dialogue(); });
    return n;
}

core::Install s_install{"MessageWindow", &install, 100};

} // namespace

bool in_dialogue() { return g_in_dialogue; }

// Re-speak only the already announced segment, with its speaker when known.
void repeat_last_dialogue()
{
    if (!g_in_dialogue || g_last_text.empty()) {
        ffpr::say(T(L"Nothing to repeat"), true);
        return;
    }
    ffpr::say(g_last_text, true);
}

} // namespace ffpr::dialogue
