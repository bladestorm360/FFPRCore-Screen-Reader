#pragma once

namespace field {
inline constexpr int kFf5RonkaAirship = 11;
inline constexpr int kFf5PostRonkaAirship = 20;
// Installed FFV transportation types 3 and 8 are its airship forms.
// Type 10 is the flying chocobo. The other chocobos stay on the ground.
inline bool ff5_flight(int id, int type)
{
    return type == 3 || type == 8 || (id == 5 && type == 10);
}
}
