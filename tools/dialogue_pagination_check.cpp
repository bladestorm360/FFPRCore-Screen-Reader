// check-sources: text.cpp
#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <utility>
#include "../src/core/dialogue/message_window.cpp"

namespace {
struct NativeString {
    std::array<void*, 2> header{};
    int length;
    std::wstring value;
    explicit NativeString(std::wstring text)
        : length(static_cast<int>(text.size())), value(std::move(text)) {}
};
static_assert(offsetof(NativeString, length) == il2cpp::kStringLengthOff);

struct NativeArray {
    std::array<void*, 3> header{};
    int length = 0;
    int padding = 0;
    std::array<int32_t, 4> values{};
};
static_assert(offsetof(NativeArray, values) == unity::kArrayDataOff);

struct NativeList {
    std::array<void*, 2> header{};
    NativeArray* array = nullptr;
    std::vector<void*> items;
};
static_assert(offsetof(NativeList, array) == unity::kListItemsOff);

struct NativeWait { int line; int page; int column; };
struct NativeWindow { int limit = 0; };
struct NativeManager {
    NativeList lines, breaks, waits;
    NativeString* speaker = nullptr;
    NativeWindow* window = nullptr;
    int page = 0;
    int line = 0;
};

game::Id running_game = game::Id::FF6;
using Speech = std::pair<std::wstring, bool>;
std::vector<Speech> spoken;
std::wstring speaker_context;
actions::Fn repeat;
std::function<bool()> in_dialogue;
int assertions = 0;
int cue_reads = 0;
bool opera_heading = false;

void require(bool pass, const char* what)
{
    ++assertions;
    if (!pass) {
        std::fprintf(stderr, "FAIL %s (FF%d)\n", what, static_cast<int>(running_game));
        std::exit(1);
    }
}

// These originals publish the same native state the production postfixes read.
void native_content(void* self, void* content, const void*)
{
    auto& manager = *static_cast<NativeManager*>(self);
    manager = *static_cast<const NativeManager*>(content);
    manager.lines.header[0] = &manager.lines;
    manager.breaks.header[0] = &manager.breaks;
    manager.waits.header[0] = &manager.waits;
}
void native_play(void* self, const void* cursor)
{
    auto& manager = *static_cast<NativeManager*>(self);
    const auto& position = *static_cast<const std::pair<int, int>*>(cursor);
    manager.page = position.first;
    manager.line = position.second;
}
void native_close(void*, const void*) {}

void play(NativeManager& manager, int page, int line)
{
    const std::pair position{page, line};
    ffpr::dialogue::d_PlayingInit(&manager, &position);
}
void open(NativeManager& manager, NativeManager& content)
{
    ffpr::dialogue::d_SetContent(&manager, &content, nullptr);
    require(in_dialogue(), "native dialogue lifetime opens");
}
void close(NativeManager& manager)
{
    ffpr::dialogue::d_Close(&manager, nullptr);
    require(!in_dialogue(), "native dialogue lifetime closes");
}
} // namespace

namespace game { Id current() { return running_game; } }
namespace ref {
Class::Class(const char* space, const char* type, uint8_t mask, const char* image)
    : ns(space), name(type), games(mask), assembly(image) {}
Field::Field(Class& owner, const char* field, const char* alternative)
    : cls(owner), name(field), alt(alternative) {}
Method::Method(Class& owner, const char* method, int arity) : cls(owner), name(method), argc(arity) {}

int32_t Field::get()
{
    const std::string_view field{name};
    if (field == "messageList") return offsetof(NativeManager, lines) + offsetof(NativeList, header);
    if (field == "newPageLineList") return offsetof(NativeManager, breaks) + offsetof(NativeList, header);
    if (field == "pressWaitList") return offsetof(NativeManager, waits) + offsetof(NativeList, header);
    if (field == "spekerValue") return offsetof(NativeManager, speaker);
    if (field == "currentWindowController") return offsetof(NativeManager, window);
    if (field == "currentPageNumber") return offsetof(NativeManager, page);
    if (field == "messageLineIndex") return offsetof(NativeManager, line);
    if (field == "newLineCount") return offsetof(NativeWindow, limit);
    if (field == "LineNamber") return offsetof(NativeWait, line);
    if (field == "PageNumber" && cls.applies()) return offsetof(NativeWait, page);
    if (field == "LinIndex" && cls.applies()) return offsetof(NativeWait, column);
    return -1;
}

std::wstring str(void* value) { return value ? static_cast<NativeString*>(value)->value : L""; }
std::wstring rd_str(void* object, Field& field) { return str(rd<void*>(object, field)); }
} // namespace ref

namespace unity {
int list_count(void* list)
{
    const auto* value = static_cast<NativeList*>(list);
    if (!value) return 0;
    return value->array ? value->array->length : static_cast<int>(value->items.size());
}
void* list_at(void* list, int i) { return static_cast<NativeList*>(list)->items.at(i); }
int array_length(void* array) { return static_cast<NativeArray*>(array)->length; }
} // namespace unity

namespace hooks {
bool attach_raw(ref::Method& method, void*, void** original)
{
    const std::string_view name{method.name};
    if (name == "SetContent") *original = reinterpret_cast<void*>(&native_content);
    else if (name == "PlayingInit") *original = reinterpret_cast<void*>(&native_play);
    else if (name == "Close") *original = reinterpret_cast<void*>(&native_close);
    else return false;
    return true;
}
void note_fault(const char* where) { require(false, where); }
} // namespace hooks

namespace core {
Install::Install(const char* name_, int (*fn_)(), int order_, uint8_t games_)
    : name(name_), fn(fn_), order(order_), games(games_) {}
}
namespace actions { void define(const char*, Fn fn) { repeat = std::move(fn); } }
namespace queries { void define(const char*, std::function<bool()> fn) { in_dialogue = std::move(fn); } }
namespace dedup {
bool text(const char*, std::wstring_view value, Scope)
{
    if (speaker_context == value) return false;
    speaker_context = value;
    return true;
}
}
namespace events {
void on(Kind, Handler) {}
void fire(Kind kind)
{
    require(kind == Kind::DialogueClosed, "native close publishes dialogue reset");
    speaker_context.clear();
}
}
namespace modtext { std::wstring T(std::wstring_view text) { return std::wstring(text); } }
namespace ffpr {
void say(std::wstring_view text, bool interrupt) { spoken.emplace_back(text, interrupt); }
namespace dialogue {
std::wstring action_cue_at_dialogue() { ++cue_reads; return {}; }
std::wstring field_leader_speaker_name() { return {}; }
bool opera_lyric_heading(void*) { return opera_heading; }
}
}

int main()
{
    require(ffpr::dialogue::install() == 3, "production dialogue hooks installed");
    {
        NativeString a(L"The first line"), b(L"continues here"), c(L"and ends here.");
        NativeWindow window{3};
        NativeManager content, manager;
        content.lines.items = {&a, &b, &c};
        content.window = &window;
        open(manager, content);
        play(manager, 0, 2);
        require(spoken == std::vector<Speech>{{L"The first line continues here and ends here.", false}},
            "a three-line unmarked caption reads the entire native page even with an advanced drawing cursor");
        repeat();
        require(spoken.back() == Speech{L"The first line continues here and ends here.", true},
            "repeat returns the entire unmarked caption");
        close(manager);
    }
    for (int version = 1; version <= 6; ++version) {
        running_game = static_cast<game::Id>(version);
        NativeString a(L"<b>One</b>"), b(L"two"), c(L"three."), d(L"Next page."), e(L"Last line.");
        NativeString named(L"Speaker");
        NativeWindow window{1};
        NativeArray breaks{{}, 1, 0, {2}};
        NativeManager content, manager, empty;
        content.lines.items = {&a, &b, &c, &d, &e};
        content.breaks.array = &breaks;
        content.speaker = &named;
        content.window = &window;
        NativeWait unsupported{0, 0, 300};
        content.waits.items = {&unsupported};
        spoken.clear();
        cue_reads = 0;
        open(manager, content);
        play(manager, 0, 2);
        require(spoken == std::vector<Speech>{{L"Speaker: One two three.", false}},
            "ordinary page follows the authored break even with cursor and line-limit data or unsupported waits");
        play(manager, 0, 1);
        require(spoken.size() == 1, "a redraw of the same native page stays quiet");
        ffpr::dialogue::d_SetContent(&manager, &empty, nullptr);
        repeat();
        require(spoken.back() == Speech{L"Speaker: One two three.", true}, "empty update preserves the last spoken page");
        play(manager, 1, 4);
        require(spoken.back() == Speech{L"Next page. Last line.", false}, "the next authored page speaks in full without repeating its speaker");
        repeat();
        require(spoken.back() == Speech{L"Speaker: Next page. Last line.", true}, "repeat includes the current speaker");
        require(cue_reads == 1, "scene cue runs once for the first page");
        close(manager);
        repeat();
        require(spoken.back() == Speech{L"Nothing to repeat", true}, "closed dialogue cannot expose old text");
        ffpr::dialogue::d_SetContent(&manager, &empty, nullptr);
        require(!in_dialogue(), "empty native content cannot open dialogue mode");
    }
    {
        running_game = game::Id::FF6;
        NativeString named(L"Speaker"), a(L"<b>First</b>. Second. Third."), b(L"Further lines."),
            c(L"Explicit page."), d(L"Next automatic page."), e(L"Still visible."), f(L"Last page.");
        NativeWindow window{2};
        NativeArray breaks{{}, 1, 0, {2}};
        NativeWait first{0, 0, 13}, second{0, 0, 21};
        NativeManager content, manager;
        content.lines.items = {&a, &b, &c, &d, &e, &f};
        content.breaks.array = &breaks;
        content.waits.items = {&first, &second};
        content.speaker = &named;
        content.window = &window;
        spoken.clear();
        cue_reads = 0;

        open(manager, content);
        play(manager, 0, 0);
        require(spoken == std::vector<Speech>{{L"Speaker: First.", false}}, "first part stops at the native press marker");
        play(manager, 0, 0);
        require(spoken.size() == 1, "repeated playback without confirm is quiet");
        manager.waits.items.erase(manager.waits.items.begin());
        repeat();
        require(spoken.size() == 2 && spoken.back() == Speech{L"Speaker: First.", true}, "repeat while waiting reads current text only");
        play(manager, 0, 0);
        require(spoken.size() == 3 && spoken.back() == Speech{L"Second.", false}, "first confirm speaks the second part only");
        manager.waits.items.clear();
        play(manager, 0, 0);
        require(spoken.size() == 4 && spoken.back() == Speech{L"Third. Further lines.", false}, "second confirm stops at the window limit");
        play(manager, 1, 2);
        require(spoken.size() == 5 && spoken.back() == Speech{L"Explicit page.", false}, "authored break can shorten a page");
        play(manager, 2, 3);
        require(spoken.size() == 6 && spoken.back() == Speech{L"Next automatic page. Still visible.", false}, "new page starts at the native line");
        play(manager, 3, 5);
        require(spoken.size() == 7 && spoken.back() == Speech{L"Last page.", false}, "final page appears only when reached");
        require(cue_reads == 1, "scene action cue stays tied to the first spoken part");
        close(manager);
        repeat();
        require(spoken.back() == Speech{L"Nothing to repeat", true}, "closed dialogue cannot expose old text");
        NativeManager empty;
        ffpr::dialogue::d_SetContent(&manager, &empty, nullptr);
        require(!in_dialogue(), "empty native content cannot open dialogue mode");

        NativeString first_line(L"Preface"), second_line(L"A. A."), third_line(L"Last. Last.");
        NativeWait middle{1, 0, 3};
        NativeWait last{2, 1, 6};
        content.lines.items = {&first_line, &second_line, &third_line};
        content.breaks.array = nullptr;
        content.waits.items = {&middle, &last};
        content.speaker = nullptr;
        spoken.clear();
        open(manager, content);
        play(manager, 0, 1);
        require(spoken.size() == 1 && spoken.back() == Speech{L"Preface A.", false}, "wait on a later line uses native coordinates");
        manager.waits.items.erase(manager.waits.items.begin());
        play(manager, 0, 1);
        require(spoken.size() == 2 && spoken.back() == Speech{L"A.", false}, "resume retains current page start");
        play(manager, 1, 2);
        require(spoken.size() == 3 && spoken.back() == Speech{L"Last.", false}, "wait coordinates work after an automatic page");
        manager.waits.items.clear();
        play(manager, 1, 2);
        require(spoken.size() == 4 && spoken.back() == Speech{L"Last.", false}, "separate advances can speak the same words");
        open(manager, content);
        play(manager, 0, 0);
        require(spoken.size() == 5 && spoken.back() == Speech{L"Preface A.", false}, "reopening identical dialogue speaks its first part");
        close(manager);

        NativeString arrows(L"<b>\u2190</b> \u2192");
        NativeWait arrow_wait{0, 0, 9};
        content.lines.items = {&arrows};
        content.waits.items = {&arrow_wait};
        spoken.clear();
        open(manager, content);
        play(manager, 0, 0);
        require(spoken.size() == 1 && spoken.back().first == L"Left", "split native UTF-16 before markup and arrow speech");
        manager.waits.items.clear();
        play(manager, 0, 0);
        require(spoken.size() == 2 && spoken.back().first == L"Right", "later glyph waits for native confirm");
        close(manager);

        // The reported cave message places its two waits at the ends of successive lines.
        NativeString alert(L"Watch out!"), warning(L"Keep your distance."), advice(L"Wait for the signal.");
        NativeWait first_break{0, 0, alert.length}, second_break{1, 0, warning.length};
        window.limit = 3;
        content.lines.items = {&alert, &warning, &advice};
        content.waits.items = {&first_break, &second_break};
        spoken.clear();
        open(manager, content);
        play(manager, 0, 0);
        require(spoken == std::vector<Speech>{{L"Watch out!", false}}, "first end-of-line wait holds back the remaining lines");
        manager.waits.items.erase(manager.waits.items.begin());
        play(manager, 0, 1);
        require(spoken == std::vector<Speech>{{L"Watch out!", false}, {L"Keep your distance.", false}},
            "first advance reads through the second end-of-line wait");
        manager.waits.items.clear();
        play(manager, 0, 2);
        require(spoken.size() == 3 && spoken.back() == Speech{L"Wait for the signal.", false},
            "second advance reads the final line");
        close(manager);
    }
    {
        running_game = game::Id::FF6;
        NativeString heading(L"Lyric choice heading."), ordinary(L"Continue the performance.");
        NativeManager content, manager;
        content.lines.items = {&heading};
        spoken.clear();
        opera_heading = true;
        open(manager, content);
        play(manager, 0, 0);
        require(spoken.empty(), "an Opera heading without a choice stays silent");
        close(manager);
        require(ffpr::dialogue::take_opera_lyric_heading() == heading.value &&
                ffpr::dialogue::take_opera_lyric_heading().empty(),
                "the visible choice reader can consume the heading exactly once after native dialogue closes");
        open(manager, content);
        play(manager, 0, 0);
        close(manager);
        opera_heading = false;
        content.lines.items = {&ordinary};
        open(manager, content);
        play(manager, 0, 0);
        require(spoken == std::vector<Speech>{{ordinary.value, false}} && ffpr::dialogue::take_opera_lyric_heading().empty(),
                "unrelated dialogue speaks normally and clears an orphan Opera heading");
        close(manager);
    }
    std::printf("Dialogue pagination: %d checks across all six game layouts\n", assertions);
}
