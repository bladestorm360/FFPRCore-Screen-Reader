#pragma once
#include <array>

namespace ffpr::ff6::slots {
inline constexpr char automatic_setting[] = "SlotsAutomaticMatching";
inline constexpr char timing_setting[] = "SlotsTimingCue";

enum class Symbol { Diamond, Chocobo, Bar, Airship, Bahamut, Seven, Unknown };
using Combination = std::array<Symbol, 3>;

constexpr bool timing_match(int reel, Symbol current, const Combination& stopped)
{
    if (current == Symbol::Unknown) return false;
    if (reel == 0) return current == Symbol::Bahamut || current == Symbol::Seven;
    if (reel == 1) return current == stopped[0];
    return reel == 2 && stopped[0] == stopped[1] && current == stopped[0];
}
}
