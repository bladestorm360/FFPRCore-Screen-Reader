// check-sources: field/npc_names.cpp field/entity_translator.cpp json.cpp text.cpp
// Exhaustive offline NPC label audit using the real translator and numbering service.
// Each submap/story-group is a naming fixture, not a claim about live story visibility.
#include <algorithm>
#include <array>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <tuple>
#include <vector>
#include "field/npc_names.h"
#include "field/entity_translator.h"
#include "json.h"
#include "modtext.h"
#include "text.h"

namespace fixture {
json::Value dictionary;
std::wstring language = L"en";
}
namespace data {
bool game_data_ready() { return true; }
const json::Value& game_json(const char*) { return fixture::dictionary; }
}
namespace modtext {
const std::wstring& lang() { return fixture::language; }
std::wstring T(std::wstring_view key) { return std::wstring(key); }
std::wstring TF(std::wstring_view key, std::initializer_list<std::wstring> args) { return text::format(key, args); }
}
namespace field { std::wstring current_map_name() { return L"Offline NPC audit"; } }
namespace log_ { void write(const char*, ...) {} }

std::string read_file(const std::string& path)
{
    std::ifstream input(path, std::ios::binary);
    return {std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()};
}

struct Record {
    std::wstring raw, scope;
    int layer = 0;
    float x = 0, y = 0;
    int map_id = 0, entity_id = -1;
};

int main(int argc, char** argv)
{
    if (argc != 2 && argc != 3) { std::puts("usage: npc_label_audit ffN [service-facts.json]"); return 1; }
    const std::string game = argv[1];
    if (!json::parse(read_file("data/" + game + "/translation.json"), fixture::dictionary)) {
        std::puts("FAIL dictionary load"); return 1;
    }
    field::prepare_entity_translations();
    if (game == "ff6") {
        const std::array actors{
            std::tuple{27, 23, L"sc_e_0028:NPC1神官", L"High Priestess"},
            std::tuple{21, 277, L"sc_e_0030:NPC帝国兵(左)", L"Imperial Soldier"},
            std::tuple{21, 278, L"sc_e_0031:NPC帝国兵(右)", L"Imperial Soldier"},
            std::tuple{21, 262, L"sc_e_0036:NPC11フィガロ兵", L"Figaro Soldier"},
            std::tuple{38, 101, L"sc_e_0068:NPC13魔導アーマー帝国兵", L"Magitek Armor Soldier"},
            std::tuple{38, 102, L"sc_e_0070:NPC11魔導アーマー帝国兵", L"Magitek Armor Soldier"},
            std::tuple{38, 103, L"sc_e_0071:NPC9帝国兵（緑色）", L"Imperial Soldier"},
            std::tuple{38, 103, L"sc_e_0071:NPC9帝国兵", L"Imperial Soldier"},
            std::tuple{7, 15, L"ステータス状態（とうめい等）の説明を受ける", L"Instructor"},
            std::tuple{395, 26, L"ガウ:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Gau"},
            std::tuple{395, 27, L"マッシュ:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Sabin"},
            std::tuple{395, 28, L"エドガー:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Edgar"},
            std::tuple{395, 29, L"カイエン:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Cyan"},
            std::tuple{395, 30, L"セリス:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Celes"},
            std::tuple{395, 44, L"ロック:仲間が集結、塔を降り、セリスロックを含むPTを編成", L"Locke"},
            std::tuple{610, 0, L"NPC1商人", L"Relic Shop"},
            std::tuple{112, 21, L"ダンチョーにセリスを代役を提案、オペラが上演開始", L"Impresario"},
        };
        for (const auto& [map, actor, raw, english] : actors) {
            const auto scope = L"@actor/" + std::to_wstring(map) + L"/" + std::to_wstring(actor) + L"/" + raw;
            const auto* role = fixture::dictionary.get(scope);
            if (!role) role = fixture::dictionary.get(raw);
            if (!role) role = fixture::dictionary.get(std::wstring(L"@npc-mask/") + raw);
            for (const auto* locale : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
                fixture::language = locale;
                const auto* expected = role ? role->get(locale) : nullptr;
                const auto local = field::npc_display_label(field::translate_entity_name_for_actor(raw, map, actor));
                const auto remote = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(raw, map, actor));
                if (!expected || expected->s.empty() || local.base != expected->s || remote.base != local.base ||
                    (fixture::language == L"en" && local.base != english)) {
                    std::printf("FAIL FFVI actor %d on map %d in local and remote lookup\n", actor, map);
                    return 1;
                }
            }
        }
        const auto* terra = fixture::dictionary.get(L"ティナ");
        for (const auto* locale : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
            fixture::language = locale;
            for (const auto* raw : {
                    L"NPCティナ(トランス):最上階でティナと再会、ラムウが魔石になる",
                    L"ティナ(トランス):最上階でティナと再会、ラムウが魔石になる"}) {
                const auto* expected = terra ? terra->get(locale) : nullptr;
                if (!expected || expected->s.empty() ||
                    field::npc_display_label(field::translate_entity_name_for_actor(raw, 395, 1)).base != expected->s ||
                    field::npc_display_label_snapshot(field::translate_entity_name_snapshot(raw, 395, 1)).base != expected->s) {
                    std::puts("FAIL Zozo Terra uses only her localized name in interaction and navigation");
                    return 1;
                }
            }
        }
        const std::array fish{
            std::tuple{16,L"うまい魚",L"Fastest Fish"},
            std::tuple{17,L"ふつうの魚",L"Slow Fish"},
            std::tuple{18,L"まずい魚",L"Slow Fish"},
            std::tuple{19,L"魚",L"Fast Fish"},
        };
        for (const auto& [actor,raw,english] : fish) {
            const auto* names=fixture::dictionary.get(L"@unspoiled-actor/192/" + std::to_wstring(actor) + L"/" + raw);
            const auto* original=fixture::dictionary.get(raw);
            for (const auto* locale : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
                fixture::language=locale;
                const auto* speed=names ? names->get(locale) : nullptr;
                const auto* taste=original ? original->get(locale) : nullptr;
                if (!speed || speed->s.empty() || !taste || taste->s.empty() ||
                    field::translate_entity_name_for_actor(raw,192,actor) != speed->s ||
                    field::translate_entity_name_snapshot(raw,192,actor) != speed->s ||
                    field::translate_entity_name_for_actor(raw,192,actor,true) != taste->s ||
                    field::translate_entity_name_snapshot(raw,192,actor,true) != taste->s ||
                    field::translate_entity_name_for_actor(raw,191,actor) != taste->s ||
                    (fixture::language == L"en" && speed->s != english)) {
                    std::printf("FAIL FFVI fish label and spoiler preference for actor %d\n",actor);
                    return 1;
                }
            }
        }
    }
    if (game == "ff5") {
        json::Value common;
        if (!json::parse(read_file("data/common/mod_text.json"), common)) return 1;
        const auto* bird_names = common.get(L"Black Chocobo");
        if (!bird_names) return 1;
        constexpr auto bird = L"sc_e_0277:チョコボに乗る";
        constexpr auto raw = L"sc_e_0198:『たいりょくのうた』入手";
        const auto* entry = fixture::dictionary.get(std::wstring(L"@actor/125/14/") + raw);
        const std::array actor_roles{
            std::tuple{132, 3, L"NPC1男性（青髪）", L"Magic Shop"},
            std::tuple{134, 5, L"Shop NPC1帽子を被った男性（緑）\n", L"Item Shop"},
            std::tuple{135, 3, L"Shop NPC1帽子を被った男性（緑）\n", L"Ninja Supplies"},
            std::tuple{135, 4, L"Shop NPC2帽子を被った男性（緑）\n", L"Armor Shop"},
            std::tuple{274, 66, L"sc_e_0287:『魔力のうた』入手", L"Scholar"},
            std::tuple{417, 121, L"sc_e_0298:マシンヘッドAとの戦闘(4F)", L"Mecha Head"},
            std::tuple{417, 122, L"sc_e_0298:マシンヘッドBとの戦闘(4F)", L"Mecha Head"},
            std::tuple{417, 123, L"sc_e_0298:マシンヘッドCとの戦闘(4F)", L"Mecha Head"},
            std::tuple{417, 124, L"sc_e_0298:マシンヘッドDとの戦闘(4F)", L"Mecha Head"},
            std::tuple{417, 125, L"sc_e_0298:マシンヘッドEとの戦闘(4F)", L"Mecha Head"},
            std::tuple{417, 126, L"sc_e_0298:マシンヘッドFとの戦闘(4F)", L"Mecha Head"},
            std::tuple{560, 37, L"sc_e_0346:アポカリョープスと戦闘", L"Horned Knight"},
            std::tuple{560, 8, L"sc_e_0347:アルテロイテと戦闘", L"Old Man"},
            std::tuple{560, 6, L"sc_e_0347:アルテロイテと戦闘1", L"Old Man"},
            std::tuple{560, 7, L"sc_e_0347:アルテロイテと戦闘2", L"Old Man"},
            std::tuple{560, 3, L"sc_e_0347:アルテロイテと戦闘3", L"Old Man"},
            std::tuple{560, 4, L"sc_e_0347:アルテロイテと戦闘4", L"Old Man"},
            std::tuple{560, 5, L"sc_e_0347:アルテロイテと戦闘5", L"Old Man"},
        };
        const std::array world_variants{
            std::tuple{30, 136, L"男性（青髪）第三世界", L"男性（青髪）"},
            std::tuple{72, 44, L"兵士（青）第三世界：左", L"兵士（青）"},
            std::tuple{112, 47, L"老人（紫）第一世界", L"老人（紫）"},
            std::tuple{112, 48, L"老人（紫）第一世界", L"老人（紫）"},
            std::tuple{112, 66, L"老人（紫）第三世界", L"老人（紫）"},
            std::tuple{112, 67, L"老人（紫）第三世界", L"老人（紫）"},
        };
        const std::array quelb_residents{
            std::tuple{161, 59, L"ツース", L"Werewolf"},
            std::tuple{161, 69, L"ツース", L"Werewolf"},
            std::tuple{161, 102, L"sc_e_0237:ツース", L"Werewolf"},
            std::tuple{165, 12, L"ツース", L"Werewolf"},
            std::tuple{164, 10, L"ツース", L"Cook"},
            std::tuple{164, 15, L"ツースイベント後", L"Cook"},
            std::tuple{162, 8, L"ツース", L"Magic Shop"},
        };
        for (const auto* locale : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
            fixture::language = locale;
            const auto* bird_name = bird_names->get(locale);
            const auto contact = field::npc_display_label(field::translate_entity_name_for_actor(bird, 177, 80));
            const auto listed = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(bird, 177, 80));
            if (!bird_name || bird_name->s.empty() || contact.base != bird_name->s || listed.base != contact.base) {
                std::puts("FAIL Phantom Village Black Chocobo interaction and pathfinder label");
                return 1;
            }
            const auto* expected = entry ? entry->get(locale) : nullptr;
            const auto live = field::npc_display_label(field::translate_entity_name_for_actor(raw, 125, 14));
            const auto remote = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(raw, 125, 14));
            if (!expected || expected->s.empty() || live.base != expected->s || remote.base != expected->s ||
                field::translate_entity_name_for_actor(raw, 125, 13) == expected->s ||
                (fixture::language == L"en" && live.base != L"Minstrel")) {
                std::puts("FAIL Crescent Minstrel live/remote role and locale");
                return 1;
            }
            for (const auto& [map, id, native_name, english] : actor_roles) {
                const auto key = L"@actor/" + std::to_wstring(map) + L"/" + std::to_wstring(id) + L"/" + native_name;
                const auto* label = fixture::dictionary.get(key);
                const auto* expected_role = label ? label->get(locale) : nullptr;
                const auto current = field::translate_entity_name_for_actor(native_name,map,id);
                const auto projected = field::translate_entity_name_snapshot(native_name,map,id);
                if (!expected_role || expected_role->s.empty() || current != expected_role->s || projected != current ||
                    (fixture::language == L"en" && current != english)) {
                    std::puts("FAIL FFV actor role in live and remote lookup");
                    return 1;
                }
            }
            for (const auto& [map, id, native_name, base] : world_variants) {
                const auto* label = fixture::dictionary.get(base);
                const auto* expected_name = label ? label->get(locale) : nullptr;
                const auto current = field::npc_display_label(field::translate_entity_name_for_actor(native_name,map,id));
                const auto projected = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(native_name,map,id));
                if (!expected_name || current.base != expected_name->s || projected.base != current.base ||
                    current.ordinal >= 0 || projected.ordinal >= 0) {
                    std::puts("FAIL FFV NPC world variants use the visible base name");
                    return 1;
                }
            }
            for (const auto& [map, id, native_name, english] : quelb_residents) {
                const auto map_key = L"@map/" + std::to_wstring(map) + L"/" + native_name;
                const auto actor_key = L"@actor/" + std::to_wstring(map) + L"/" + std::to_wstring(id) + L"/" + native_name;
                const auto* translations = fixture::dictionary.get(actor_key);
                if (!translations) translations = fixture::dictionary.get(map_key);
                const auto* expected_label = translations ? translations->get(locale) : nullptr;
                const auto current = field::npc_display_label(field::translate_entity_name_for_actor(native_name, map, id));
                const auto projected = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(native_name, map, id));
                if (!expected_label || expected_label->s.empty() || current.base != expected_label->s ||
                    projected.base != current.base || (fixture::language == L"en" && current.base != english)) {
                    std::puts("FAIL Quelb resident or service role in live and remote lookup");
                    return 1;
                }
            }
        }
        fixture::language = L"en";
    }
    if (game == "ff4") {
        constexpr auto blue_eight = L"ネミングウェイ（青）⑧※会話にSEあり";
        constexpr auto blue_nine = L"ネミングウェイ（青）⑨※会話にSEあり";
        for (const wchar_t* locale : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
            fixture::language = locale;
            const auto eight = field::npc_display_label(field::translate_entity_name_for_actor(blue_eight, 152, 11));
            const auto nine = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(blue_nine, 152, 10));
            if (eight.base != nine.base || eight.ordinal != 8 || nine.ordinal != 9 ||
                eight.base.find(L"SE") != std::wstring::npos ||
                (fixture::language == L"en" && eight.base != L"Namingway (Blue)")) {
                std::puts("FAIL FFIV Namingway sound-effect annotation or numbering");
                return 1;
            }
        }
        fixture::language = L"en";
    }
    if (argc == 3) {
        // Optional factual census uses the production translator and the exact
        // service map/raw identity, including the live property's pre-fallback
        // name. This is diagnostic output, not a new runtime role heuristic.
        json::Value facts;
        if (!json::parse(read_file(argv[2]), facts)) return 1;
        const auto* game_facts = facts.get(text::from_utf8(game));
        const auto* rows = game_facts ? game_facts->get(L"rows") : nullptr;
        if (!rows || rows->type != json::Value::Type::Array) return 1;
        for (size_t i = 0; i < rows->arr.size(); ++i) {
            const auto& row = rows->arr[i];
            const auto* raw = row.get(L"raw"); const auto* map = row.get(L"map");
            const auto* actor = row.get(L"entity");
            if (!raw || !map || !actor) return 1;
            const auto label = field::npc_display_label(
                field::translate_entity_name_for_actor(raw->s, static_cast<int>(map->n), static_cast<int>(actor->n))).base;
            std::printf("%zu\t%s\n", i, text::to_utf8(text::replace_all(label, L"\n", L" ")).c_str());
        }
        return 0;
    }
    if(game=="ff3"){
        for(const wchar_t* locale:{L"en",L"ja",L"fr",L"it",L"de",L"es",L"ko",L"zht",L"zhc",L"ru",L"th",L"pt"}){
            fixture::language=locale;
            const auto expected=fixture::dictionary.get(L"@map/11/NPC")->get(locale)->s;
            if(field::translate_entity_name_for_map(L"NPC",11)!=expected ||
               field::translate_entity_name_snapshot(L"NPC",11)!=expected ||
               field::translate_entity_name_for_map(L"NPC",12)==expected){
                std::puts("FAIL Dahn live/remote/locale/scope");return 1;
            }
        }
        fixture::language=L"en";
    }
    std::ifstream objects("../tools/mapdump/" + game + "_objects.jsonl", std::ios::binary);
    if (!objects) { std::puts("FAIL object data load"); return 1; }
    std::map<std::wstring, int> map_ids;
    std::ifstream maps("../tools/mapdump/" + game + "_master/map.txt", std::ios::binary);
    std::string map_line;
    while (std::getline(maps, map_line)) {
        if (map_line.empty() || map_line[0] < '0' || map_line[0] > '9') continue;
        const auto first = map_line.find(','), second = map_line.find(',', first + 1);
        if (first == std::string::npos || second == std::string::npos) return 1;
        map_ids[text::from_utf8(map_line.substr(first + 1, second - first - 1))] = std::stoi(map_line.substr(0, first));
    }
    json::Value service_review;
    if (!json::parse(read_file("docs/re/service_npc_labels_20261102.json"), service_review)) return 1;
    const auto* games = service_review.get(L"games");
    const auto* reviewed_game = games ? games->get(text::from_utf8(game)) : nullptr;
    const auto* service_rows = reviewed_game ? reviewed_game->get(L"rows") : nullptr;
    if (!service_rows || service_rows->type != json::Value::Type::Array) return 1;
    std::vector<Record> records;
    std::string line;
    while (std::getline(objects, line)) {
        json::Value row;
        if (!json::parse(line, row)) { std::puts("FAIL object parse"); return 1; }
        const auto* type = row.get(L"type");
        if (!type || (type->n != 6 && type->n != 17)) continue;
        auto str = [&](const wchar_t* key) { const auto* p = row.get(key); return p ? p->s : std::wstring(); };
        auto num = [&](const wchar_t* key) { const auto* p = row.get(key); return p ? static_cast<float>(p->n) : 0.f; };
        const std::wstring layer = str(L"layer");
        const auto* props = row.get(L"props");
        const auto* actor = props ? props->get(L"entity_id") : nullptr;
        const int actor_id = !actor ? -1 : actor->is_string() ? std::stoi(text::to_utf8(actor->s)) : static_cast<int>(actor->n);
        records.push_back({str(L"name"), str(L"submap") + L"\n" + str(L"group"),
                           layer == L"BottomObject" ? 0 : layer == L"UpperObject" ? 2 : 1, num(L"tx"), num(L"ty"),
                           map_ids[str(L"submap")], actor_id});
    }
    int failures = 0;
    size_t checked = 0, decorated = 0, duplicate_groups = 0;
    auto fail = [&](const char* why, const Record& r) {
        if (failures++ < 6) std::printf("FAIL %s %s %s\n", why, text::to_utf8(r.scope).c_str(), text::to_utf8(r.raw).c_str());
    };
    for (const wchar_t* lang : {L"en", L"ja", L"fr", L"it", L"de", L"es", L"ko", L"zht", L"zhc", L"ru", L"th", L"pt"}) {
        fixture::language = lang;
        if (game == "ff6") {
            const std::wstring early = L"①商人（道具屋）フラグ分岐前";
            const std::wstring late = L"①商人（道具屋）フラグ分岐後";
            const auto* item_shop = fixture::dictionary.get(early);
            const auto* expected = item_shop ? item_shop->get(lang) : nullptr;
            const auto current = field::npc_display_label(field::translate_entity_name_for_actor(early, 181, 0));
            const auto projected = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(late, 181, 0));
            if (!expected || expected->s.empty() || current.base != expected->s || projected.base != current.base ||
                current.base.find(L"フラグ") != std::wstring::npos ||
                (fixture::language == L"en" && current.base != L"Merchant (Item Shop)")) {
                ++failures;
                std::puts("FAIL Thamasa item merchant must keep the same localized role across the native story change");
            }
        }
        for (const auto& row : service_rows->arr) {
            const auto raw = row.get(L"raw")->s;
            const int map = static_cast<int>(row.get(L"map")->n), actor = static_cast<int>(row.get(L"entity")->n);
            const auto live = field::npc_display_label(field::translate_entity_name_for_actor(raw,map,actor)).base;
            const auto copied = field::npc_display_label_snapshot(field::translate_entity_name_snapshot(raw,map,actor)).base;
            if (live != copied) { ++failures; std::puts("FAIL service live/snapshot identity mismatch"); }
            if (row.get(L"correct")->b || (game == "ff6" && row.get(L"role")->s == L"accessories")) {
                const auto key = L"@actor/" + std::to_wstring(map) + L"/" + std::to_wstring(actor) + L"/" + raw;
                const auto* entry = fixture::dictionary.get(key);
                const auto* localized = entry ? entry->get(lang) : nullptr;
                if (!localized || localized->s.empty() || live != localized->s) {
                    ++failures; std::puts("FAIL service actor/locale correction missing");
                }
            } else if (fixture::language == L"en") {
                const auto* current = row.get(L"label_current");
                if (live != (current ? current : row.get(L"label_before"))->s) {
                    ++failures; std::puts("FAIL useful service or personal name changed");
                }
            }
            if (field::translate_entity_name_for_actor(raw,map,-1) != field::translate_entity_name_for_map(raw,map) ||
                field::translate_entity_name_for_actor(raw,0,actor) != field::translate_entity_name(raw) ||
                field::translate_entity_name_for_actor(raw+L"__unreviewed",map,actor) != field::translate_entity_name_for_map(raw+L"__unreviewed",map)) {
                ++failures; std::puts("FAIL service override escaped its exact actor/map/raw identity");
            }
        }
        if(game=="ff3"){
            const auto* alias=fixture::dictionary.get(L"7;老人2");
            const auto* localized=alias?alias->get(lang):nullptr;
            const auto expected=std::wstring(lang)==L"ja"?L"老人":localized?field::npc_names::parse(localized->s).base:L"";
            const auto live=field::npc_display_label(field::translate_entity_name(L"7;老人2"));
            const auto copied=field::npc_display_label_snapshot(field::translate_entity_name_snapshot(L"7;老人2"));
            if(expected.empty()||live.base!=expected||copied.base!=expected){++failures;std::puts("FAIL native semicolon Elder alias must use its existing localized dictionary entry");}
        }
        if(game=="ff2") {
            // Reviewed unrevealed variant: all live/remote/snapshot consumers
            // share this translator. Mask presentation, never native identity.
            for(const wchar_t* raw:{L"皇帝（復活後）",L"皇帝(復活後)",L"6:皇帝（復活後）",L"6:皇帝(復活後)"}) {
                if(field::npc_display_label(field::translate_entity_name_for_map(raw,278)).base!=L"???" ||
                   field::npc_display_label_snapshot(field::translate_entity_name_snapshot(raw,278)).base!=L"???")
                    {++failures;std::printf("FAIL unrevealed NPC identity leaked through a navigation label path\n");}
            }
            const auto* ordinary=fixture::dictionary.get(L"皇帝");
            const auto* known=ordinary?ordinary->get(lang):nullptr;
            if(!known&&ordinary)known=ordinary->get(L"en");
            if(!known||field::translate_entity_name(L"皇帝")!=(fixture::language==L"ja"?L"皇帝":known->s))
                {++failures;std::printf("FAIL ordinary known NPC identity was masked\n");}
            const auto* roundworm=fixture::dictionary.get(L"ラウンドウォーム");
            const auto* expected=roundworm?roundworm->get(lang):nullptr;
            if(!expected||field::translate_entity_name_for_map(L"ビックホーン",230)!=expected->s||
               field::translate_entity_name_snapshot(L"ビックホーン",230)!=expected->s||
               field::translate_entity_name_for_map(L"ビックホーン",205)!=field::translate_entity_name(L"ビックホーン"))
                {++failures;std::printf("FAIL scoped Roundworm identity or unchanged Tropical Island Big Horn\n");}
        }
        std::map<std::wstring, int> scopes;
        std::vector<std::wstring> outputs(records.size());
        std::vector<field::npc_names::Entry> entries;
        for (size_t i = 0; i < records.size(); ++i) {
            const auto& r = records[i];
            // Live conversion uses a generic NPC fallback when the property is empty.
            std::wstring translated = field::translate_entity_name_for_actor(r.raw,r.map_id,r.entity_id);
            if (translated.empty()) translated = L"NPC";
            const auto label = field::npc_display_label(translated);
            const auto again = field::npc_names::parse(label.base);
            if (label.base.empty() || again.base != label.base || again.ordinal != -1)
                fail("residual decoration", r);
            const std::wstring lower = text::lower(label.base);
            if (lower.find(L":ev_e_") != std::wstring::npos || lower.find(L":sc_e_") != std::wstring::npos ||
                lower.find(L"：ev_e_") != std::wstring::npos || lower.find(L"：sc_e_") != std::wstring::npos)
                fail("residual script identifier", r);
            auto [it, inserted] = scopes.emplace(r.scope, static_cast<int>(scopes.size()) + 1);
            entries.push_back({&outputs[i], label, it->second, r.layer, r.x, r.y});
            ++checked;
            if (translated != label.base) ++decorated;
        }
        field::npc_names::renumber(entries);
        using Group = std::pair<int, std::wstring>;
        std::map<Group, std::vector<size_t>> groups;
        for (size_t i = 0; i < entries.size(); ++i) groups[{entries[i].map_id, entries[i].label.base}].push_back(i);
        for (const auto& [key, members] : groups) {
            if (members.size() == 1) {
                if (outputs[members[0]] != key.second) fail("unique NPC still numbered", records[members[0]]);
            } else {
                ++duplicate_groups;
                std::vector<std::wstring> actual, expected;
                for (size_t i : members) actual.push_back(outputs[i]);
                for (size_t i = 1; i <= members.size(); ++i) expected.push_back(key.second + std::to_wstring(i));
                std::sort(actual.begin(), actual.end()); std::sort(expected.begin(), expected.end());
                if (actual != expected) fail("nonsequential duplicate group", records[members[0]]);
            }
        }
        const auto first = outputs;
        std::reverse(entries.begin(), entries.end());
        field::npc_names::renumber(entries);
        // Exact position/ordinal ties have no distinct source identity in this dump fixture;
        // do not claim an order for those overlapping story records.
        std::map<std::tuple<int, std::wstring, long long, int, float, float>, int> ties;
        for (const auto& e : entries) ++ties[{e.map_id, e.label.base, e.label.ordinal, e.layer, e.x, e.y}];
        for (const auto& e : entries) {
            const size_t i = static_cast<size_t>(e.output - outputs.data());
            if (ties[{e.map_id, e.label.base, e.label.ordinal, e.layer, e.x, e.y}] == 1 && outputs[i] != first[i])
                fail("input order changed numbering", records[i]);
        }
    }
    std::printf("%s: %zu records, 12 languages, %zu labels, %zu decorations removed, %zu duplicate groups: %s\n",
                game.c_str(), records.size(), checked, decorated, duplicate_groups, failures ? "FAILED" : "PASS");
    return failures ? 1 : 0;
}
