// check-sources: field/terrain_labels.cpp field/baked_map.cpp
#include "../src/core/field/baked_map.h"
#include "../src/core/field/terrain_labels.h"
#include <cstdio>
#include <fstream>
#include <string>
#include <string_view>

using game::Id;
using namespace field;

int main()
{
    unsigned failures = 0;
    auto expect = [&](const wchar_t* actual, std::wstring_view expected, const char* reason) {
        if (std::wstring_view(actual ? actual : L"") == expected) return;
        std::printf("FAIL %s: got %ls, expected %.*ls\n",
                    reason, actual ? actual : L"(unknown)", static_cast<int>(expected.size()), expected.data());
        ++failures;
    };
    auto check_world = [&](Id game, const char* path, int map_id, int x, int y,
                           std::wstring_view expected, const char* reason) {
        std::ifstream input(path, std::ios::binary);
        std::string bytes{std::istreambuf_iterator<char>(input), {}};
        if (!baked::load(bytes.data(), bytes.size())) {
            std::printf("FAIL failed to load %s\n", path);
            ++failures;
            return;
        }
        const auto* map = baked::submap_by_map_id(map_id);
        const int foot = map && map->world ? baked::attribute(baked::grids(*map), x, y) : 0;
        expect(foot ? terrain::world_label(game, map_id, foot) : nullptr, expected, reason);
    };
    check_world(Id::FF5, "data/ff5/maps.bin", 1, 211, 21, L"Grassland", "world grassland");
    check_world(Id::FF5, "data/ff5/maps.bin", 1, 212, 24, L"Forest", "nearby world forest");
    check_world(Id::FF5, "data/ff5/maps.bin", 1, 26, 38, L"Coast", "shoreline");
    check_world(Id::FF5, "data/ff5/maps.bin", 1, 0, 0, L"Ocean", "open ocean");
    check_world(Id::FF5, "data/ff5/maps.bin", 18, 0, 0, L"Seafloor", "underwater world");
    check_world(Id::FF6, "data/ff6/maps.bin", 1, 0, 0, L"Ocean", "Balance open ocean");
    check_world(Id::FF6, "data/ff6/maps.bin", 2, 0, 0, L"Ocean", "Ruin open ocean");
    check_world(Id::FF6, "data/ff6/maps.bin", 1, 195, 103, L"Veldt", "Balance Veldt");
    check_world(Id::FF6, "data/ff6/maps.bin", 2, 206, 67, L"Veldt", "Ruin Veldt");
    expect(terrain::world_label(Id::FF5, 1, 3), L"Coast", "FFV shoreline");
    expect(terrain::world_label(Id::FF5, 1, 7), L"Forest", "FFV woodland");
    expect(terrain::world_label(Id::FF5, 12, 13), L"Marsh", "FFV marsh");
    expect(terrain::world_label(Id::FF5, 12, 15), L"Desert", "FFV sand");
    expect(terrain::world_label(Id::FF6, 1, 31), L"Veldt", "Balance Veldt");
    expect(terrain::world_label(Id::FF6, 2, 32), L"Veldt", "Ruin Veldt");
    expect(terrain::local_label(Id::FF5, 72, 17), L"Castle", "Tycoon");
    expect(terrain::local_label(Id::FF5, 227, 15), L"Cave", "North Mountain cave");
    expect(terrain::local_label(Id::FF5, 525, 74), L"Desert", "Rift desert");
    expect(terrain::local_label(Id::FF6, 20, 7), L"Snow", "Narshe snowfield");
    expect(terrain::local_label(Id::FF6, 407, 63), L"Lava cave", "Sealed Gate lava");
    expect(terrain::battle_label(Id::FF5, 24), L"Stone interior", "Gaia stone background");
    expect(terrain::battle_label(Id::FF5, 30), L"Desert", "Gaia shifting sands background");
    expect(terrain::battle_label(Id::FF6, 36), L"Underwater", "Dance underwater habitat");
    expect(terrain::battle_label(Id::FF6, 48), L"Desert", "Ruin desert battle");
    expect(terrain::world_label(Id::FF4, 1, 7), L"", "unsupported title");
    expect(terrain::world_label(Id::FF5, 1, -1), L"", "missing foot attribute");
    expect(terrain::battle_label(Id::FF6, 199), L"", "unknown backdrop");
    std::printf("Terrain field and battle classifications: %u failures.\n", failures);
    return failures ? 1 : 0;
}
