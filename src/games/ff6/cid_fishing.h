#pragma once

namespace ff6::cid_fishing {
inline constexpr char preference[] = "FF6CidFishingAutoSuccess";
inline constexpr int beach = 192;
inline constexpr int fastest_fish = 16;
bool can_offer_auto_success();
bool arm_catch();
bool catch_armed();
void cancel_catch();
}
