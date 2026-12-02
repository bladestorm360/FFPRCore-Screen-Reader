#pragma once

namespace field {
inline constexpr int kFf5BlackChocobo = 5;
inline constexpr int kFf5RonkaAirship = 11;
inline constexpr int kFf5PostRonkaAirship = 20;
inline constexpr int kFf5DivingSailingAirship = 18;
// The resident landing and takeoff scripts exchange these native models.
inline int ff5_sailing_airship_flight(int id)
{
    switch (id) {
    case 14: return 6;
    case 15: return 11;
    case 17: return 7;
    case 18: return 19;
    default: return 0;
    }
}
// Installed FFV transportation types 3 and 8 are its airship forms.
// Type 10 is the flying chocobo. The other chocobos stay on the ground.
inline bool ff5_flight(int id, int type)
{
    return type == 3 || type == 8 || (id == kFf5BlackChocobo && type == 10);
}
}
