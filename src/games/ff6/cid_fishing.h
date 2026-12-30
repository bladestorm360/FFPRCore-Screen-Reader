#pragma once

namespace ff6::cid_fishing {
inline constexpr char preference[] = "FF6CidFishingAutoSuccess";
inline constexpr int beach = 192;
inline constexpr int cabin = 191;
inline constexpr int fastest_fish = 16;
inline constexpr int cid = 7;
inline constexpr int kRecovered = 305;
inline constexpr int kDied = 525;
inline constexpr bool is_contact(int map, int actor)
{
    return (map == beach && actor == fastest_fish) || (map == cabin && actor == cid);
}
bool can_offer_auto_success();
bool arm_contact(int map, int actor);
bool contact_armed();
void cancel_contact();
}
