// check-sources: text.cpp
// Native action identity, localization dispatch, and adjacent dialogue ordering.
#include "../src/core/battle/battle_util.cpp"
#include "../src/core/battle/battle_message_line.h"
#include <cstddef>
#include <cstdio>

namespace fixture {
struct Ability { int id; const wchar_t* name = nullptr; };
struct Action { std::vector<void*>* abilities; };
bool ready = true, enabled = true;
game::Id game_id = game::Id::FF6;
int id_reads = 0;
std::vector<frame::Task> deferred;
std::vector<std::wstring> spoken;
int ability_id(void* raw, const void*) { ++id_reads; return static_cast<Ability*>(raw)->id; }
const wchar_t* ability_name(void* raw, const void*) { return static_cast<Ability*>(raw)->name; }
}

namespace core {
Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {}
}
namespace game { Id current() { return fixture::game_id; } }
namespace ffpr::battle { bool battle_presentation_ready() { return fixture::ready; } }
namespace ffpr::battle::enemy_parts {
std::wstring qualify(void*, const std::wstring&, const std::wstring&) { std::abort(); }
}
namespace settings {
bool get_bool(const char*, bool) { return fixture::enabled; }
int get_int(const char*, int) { std::abort(); }
}
namespace modtext {
std::wstring T(std::wstring_view key) { return std::wstring(key); }
std::wstring TF(std::wstring_view, std::initializer_list<std::wstring>) { std::abort(); }
}
namespace log_ { void write(const char*, ...) { std::abort(); } }
namespace il2cpp {
Method* find_method_overload_param(Class*, const char*, int, Class*, int) { std::abort(); }
void* method_pointer(Method*) { std::abort(); }
const char* object_class_name(void*) { std::abort(); }
}
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
int32_t Field::get() { return std::strcmp(name,"abilityList") == 0 ? offsetof(fixture::Action, abilities) : -1; }
il2cpp::Class* Class::get() { std::abort(); }
bool Class::is(void*) { std::abort(); }
void* Method::ptr() { return std::strcmp(name,"get_Id") == 0 ? reinterpret_cast<void*>(&fixture::ability_id) : nullptr; }
il2cpp::Method* Method::get() { return nullptr; }
void call_failed_note(const char*) { std::abort(); }
void* instance(Class&) { return nullptr; }
void* new_str(const std::wstring&) { return nullptr; }
std::wstring str(void* raw) { return raw ? static_cast<const wchar_t*>(raw) : L""; }
}
namespace unity {
int list_count(void* raw) { return raw ? static_cast<int>(static_cast<std::vector<void*>*>(raw)->size()) : 0; }
void* list_at(void* raw, int index) { return static_cast<std::vector<void*>*>(raw)->at(index); }
void dict_for_each(void*, void (*)(uint64_t,uint64_t,void*), void*, int, int) { std::abort(); }
}
namespace ffpr { void say(std::wstring_view text, bool) { fixture::spoken.emplace_back(text); } }
namespace frame {
void after_frames(int count, Task task, const char*) {
    if (count != 2) std::abort();
    fixture::deferred.push_back(std::move(task));
}
}

int main()
{
    using namespace ffpr::battle;
    int failures = 0;
    auto expect = [&](bool value, const char* why) {
        if (!value) { std::printf("FAIL %s\n", why); ++failures; }
    };
    g_get_ability_name.fp = reinterpret_cast<void*>(&fixture::ability_name);
    fixture::Ability ability{5000};
    std::vector<void*> list{&ability};
    fixture::Action native{&list};
    constexpr const wchar_t* expected[] = {
        L"Locke costume leap toward opponent", L"Locke costume victory poses",
        L"Locke costume leap toward opponent", L"Locke costume victory poses",
        L"Locke costume reappears and poses", L"Locke costume jumps back",
        L"Locke costume leap toward opponent", L"Locke costume victory poses",
        L"Locke costume reappears and poses", L"Locke costume jumps back"
    };
    for (int index = 0; index < 10; ++index) {
        ability.id = 5000 + index;
        const auto motion = action_speech(&native);
        expect(motion.scripted_motion && motion.text == expected[index], "exact staged ability selects its visual cue");
    }
    ability.id = 5010;
    expect(!action_speech(&native).scripted_motion, "unrelated action is not described");
    ability.id = 5006;
    ability.name = L"Steal";
    const auto ordinary = action_speech(&native);
    expect(ordinary.text == L"Steal" && !ordinary.scripted_motion, "native names keep priority");
    ability.name = nullptr;
    const int reads = fixture::id_reads;
    fixture::enabled = false;
    expect(!action_speech(&native).scripted_motion, "visual descriptions can be disabled");
    fixture::enabled = true;
    fixture::ready = false;
    expect(!action_speech(&native).scripted_motion, "battle loading gates motion");
    fixture::ready = true;
    for (int game = 1; game < 6; ++game) {
        fixture::game_id = static_cast<::game::Id>(game);
        expect(!action_speech(&native).scripted_motion, "other games keep native battle behavior");
    }
    expect(fixture::id_reads == reads, "gated motion makes no native ability identity call");
    fixture::game_id = game::Id::FF6;
    message_line::game_message(L"Previous dialogue", false);
    for (int id : {5006,5008,5009}) {
        ability.id = id;
        const auto motion = action_speech(&native);
        message_line::scripted_motion_started(L"Locke", motion.text);
    }
    message_line::game_message(L"Next dialogue", false);
    for (auto& task : fixture::deferred) task();
    expect(fixture::spoken == std::vector<std::wstring>{
        L"Previous dialogue", L"Locke: Locke costume leap toward opponent",
        L"Locke: Locke costume reappears and poses", L"Locke: Locke costume jumps back", L"Next dialogue"},
        "the three motion announcements preserve adjacent native dialogue order");
    std::printf("FFVI costume motion: ten native effect identities and speech ordering; %d failures\n", failures);
    return failures ? 1 : 0;
}
