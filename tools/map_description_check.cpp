// check-sources: json.cpp text.cpp
// Actual field reader with a copied map identity and a miniature prose catalog.
#include <cstdio>
#include <cstring>
#include <map>
#include <utility>
#include "../src/core/field/map_descriptions.cpp"

namespace fixture {
struct Map { int id = 11; } map;
struct Manager { Map* current = &map; } manager;
struct Controller { Manager* maps = &manager; } controller;
bool ready = true, transitioning = false, prepared = true;
int provision = 11, native_reads = 0, catalog_reads = 0;
int language_choice = 0;
int flag_reads = 0;
std::map<int, int> flags;
std::wstring locale = L"en", spoken;
std::optional<std::wstring> locale_override;
json::Value data;
actions::Fn request;
int read_model_id(void* self, const void*) { ++native_reads; return static_cast<Map*>(self)->id; }
}

namespace field {
int current_map_id() { ++fixture::native_reads; return fixture::provision; }
void* map_handle() { ++fixture::native_reads; return &fixture::controller; }
namespace r {
ref::Class kMapModel{"Fixture", "MapModel"};
ref::Class kFieldController{"Fixture", "FieldController"};
ref::Field fCurrentMapModel{kMapModel, "currentMapModel"};
ref::Field fMapManager{kFieldController, "mapManager"};
}
}
namespace ref {
Class::Class(const char* n, const char* c, uint8_t g, const char* a) : ns(n), name(c), games(g), assembly(a) {}
bool Class::is(void* object) { return object == &fixture::controller; }
Field::Field(Class& c, const char* n, const char* a) : cls(c), name(n), alt(a) {}
int32_t Field::get() { return 0; }
Method::Method(Class& c, const char* n, int a) : cls(c), name(n), argc(a) {}
il2cpp::Method* Method::get() { return nullptr; }
void* Method::ptr() { return reinterpret_cast<void*>(&fixture::read_model_id); }
void call_failed_note(const char*) { std::abort(); }
}
namespace core {
Install::Install(const char* n, int (*f)(), int o, uint8_t g) : name(n), fn(f), order(o), games(g) {}
}
namespace actions {
void define(const char* name, Fn fn) {
    if (std::strcmp(name, "Mod.AnnounceMapDescription") == 0) fixture::request = std::move(fn);
}
}
namespace queries {
bool is(const char* name) {
    if (std::strcmp(name, "GameStatePatches.IsInputTransitionBlocked") == 0) return fixture::transitioning;
    return std::strcmp(name, "GameStatePatches.IsFieldNavigationReady") == 0 && fixture::ready;
}
}
namespace data {
bool game_data_ready() { return fixture::prepared; }
const json::Value& game_json(const char* kind) {
    if (std::strcmp(kind, "mapdescriptions") != 0) std::abort();
    ++fixture::catalog_reads;
    return fixture::data;
}
}
namespace modtext {
const std::wstring& lang() { return fixture::locale; }
LocaleScope::LocaleScope(std::wstring language) : previous_(std::move(fixture::locale_override)) {
    fixture::locale_override = std::move(language);
}
LocaleScope::~LocaleScope() { fixture::locale_override = std::move(previous_); }
std::wstring T(std::wstring_view key) {
    if (key == L"Map description unavailable" && fixture::locale_override == L"fr")
        return L"Description temporairement indisponible";
    return std::wstring(key);
}
}
namespace settings {
int get_int(const char* key, int def) {
    return std::strcmp(key, "MapDescriptionLanguage") == 0 ? fixture::language_choice : def;
}
}
namespace field::map_state {
std::optional<int> ready_scenario_flag(int index) {
    ++fixture::flag_reads;
    const auto match = fixture::flags.find(index);
    if (match == fixture::flags.end()) return {};
    return match->second;
}
}
namespace ffpr { void say(std::wstring_view text, bool) { fixture::spoken = text; } }

int main()
{
    using namespace fixture;
    if (!json::parse(R"({"11":{"en":"North hall","fr":"Salle nord","landmarks":[
      {"flag":6,"value":0,"en":"The basin is dry.","fr":"Le bassin est sec."},
      {"flag":6,"value":1,"en":"Water fills the basin.","fr":"Le bassin est rempli d’eau."}
    ]},"12":{"en":"West courtyard"}})", fixture::data)) return 2;
    field::map_description_install.fn();
    if (!request) return 2;

    int failures = 0;
    const auto expect = [&](std::wstring_view expected, const char* check) {
        spoken.clear();
        request();
        if (spoken != expected) {
            std::printf("FAIL %s\n", check);
            ++failures;
        }
    };
    expect(L"North hall", "missing scenario state keeps the base overview");
    flags[6] = 0;
    expect(L"North hall The basin is dry.", "ready map describes the matching clear flag state");
    flags[6] = 1;
    expect(L"North hall Water fills the basin.", "same map describes the matching set flag state");
    locale = L"fr";
    expect(L"Salle nord Le bassin est rempli d’eau.", "landmarks follow the active game language");
    language_choice = 2;
    expect(L"North hall Water fills the basin.", "persistent language selection also covers the landmarks");
    language_choice = 100;
    expect(L"Salle nord Le bassin est rempli d’eau.", "out-of-range persisted preferences fall back to Auto");
    language_choice = 0;
    provision = 12;
    const int before_mismatch = catalog_reads;
    const int before_mismatch_flags = flag_reads;
    expect(L"", "provision advances before the displayed model");
    if (catalog_reads != before_mismatch || flag_reads != before_mismatch_flags) ++failures;
    map.id = provision;
    expect(L"Description temporairement indisponible", "locale gap gets the localized unavailable message");
    if (locale_override) ++failures;
    locale = L"en";
    expect(L"West courtyard", "arriving on the next map replaces the prior prose");
    if (flag_reads != before_mismatch_flags) ++failures;

    const int before_blocked = native_reads;
    transitioning = true;
    expect(L"", "native transition blocks the request");
    transitioning = false;
    ready = false;
    expect(L"", "event and off-field contexts stay silent");
    ready = true;
    prepared = false;
    expect(L"", "request does not wait for immutable data preparation");
    if (native_reads != before_blocked) ++failures;
    std::printf("Map description field checks: %d failures\n", failures);
    return failures ? 1 : 0;
}
