#pragma once

#include "field/map_state.h"
#include <array>
#include <cstdio>
#include <fstream>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace ff6_navigation_check {

struct Arrival {
    const field::baked::Submap* floor;
    field::map_state::Flags flags;
    field::baked_route::Cell start;
    int vehicle;
};

inline void write_arrival(field::baked_route::Cell pose, int vehicle,
                          const field::map_state::Flags& flags)
{
    std::printf("nav-state {\"map\":%d,\"area_id\":%d,\"vehicle\":%d,\"start\":[%d,%d,%d]",
                flags.current_map_id,flags.current_area_id,vehicle,pose.layer,pose.x,pose.y);
    const auto bank = [](const char* name, const auto& values) {
        std::printf(",\"%s\":[",name);
        bool comma = false;
        for (const auto& value : values) {
            if (comma) std::putchar(',');
            if (value) std::printf("%d",*value);
            else std::printf("null");
            comma = true;
        }
        std::putchar(']');
    };
    bank("scenario",flags.scenario);
    bank("global",flags.global);
    bank("treasure",flags.treasure);
    bank("area",flags.area);
    bank("local",flags.local);
    bank("party",std::array<std::optional<int>,4>{flags.party_gau,flags.party_terra,flags.party_relm,flags.active_party_members});
    std::puts("}");
}

inline bool read_arrivals(const char* path, std::vector<Arrival>& arrivals)
{
    std::ifstream file(path, std::ios::binary);
    std::set<std::string> seen;
    constexpr std::string_view prefix = "nav-state ";
    for (std::string line; std::getline(file,line); ) {
        if (!line.starts_with(prefix) || !seen.insert(line).second) continue;
        json::Value record;
        if (!json::parse(std::string_view(line).substr(prefix.size()),record)) return false;
        const auto* map = record.get(L"map");
        const auto* area = record.get(L"area_id");
        const auto* vehicle = record.get(L"vehicle");
        const auto* start = record.get(L"start");
        if (!map || !area || !vehicle || !start || start->arr.size() != 3) return false;
        const auto* floor = field::baked::submap_by_map_id(int(map->n));
        if (!floor) return false;
        Arrival arrival{floor,{}, {int(start->arr[0].n),int(start->arr[1].n),int(start->arr[2].n)}, int(vehicle->n)};
        arrival.flags.current_map_id = int(map->n);
        arrival.flags.current_area_id = int(area->n);
        const auto read_bank = [&](const wchar_t* key, auto& values) {
            const auto* bank = record.get(key);
            if (!bank || bank->arr.size() != values.size()) return false;
            for (size_t i = 0; i < values.size(); ++i) {
                if (bank->arr[i].type == json::Value::Type::Number) values[i] = int(bank->arr[i].n);
                else if (bank->arr[i].type != json::Value::Type::Null) return false;
            }
            return true;
        };
        std::array<std::optional<int>,4> party{};
        if (!read_bank(L"scenario",arrival.flags.scenario) || !read_bank(L"global",arrival.flags.global) ||
            !read_bank(L"treasure",arrival.flags.treasure) || !read_bank(L"area",arrival.flags.area) ||
            !read_bank(L"local",arrival.flags.local) || !read_bank(L"party",party)) return false;
        arrival.flags.party_gau = party[0];
        arrival.flags.party_terra = party[1];
        arrival.flags.party_relm = party[2];
        arrival.flags.active_party_members = party[3];
        arrivals.push_back(std::move(arrival));
    }
    return !arrivals.empty();
}

} // namespace ff6_navigation_check
