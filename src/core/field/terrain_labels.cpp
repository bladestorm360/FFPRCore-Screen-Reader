#include "terrain_labels.h"

namespace field::terrain {
namespace {
using game::Id;

// Compare native foot IDs against the effective tile art. In particular, a
// coastal encounter, an open-water encounter and a desert use separate IDs.
const wchar_t* ff5_world(int foot)
{
    switch (foot) {
    case 2: return L"Settlement";
    case 3: return L"Coast";
    case 4: case 6: return L"Grassland";
    case 7: case 50: return L"Forest";
    case 10: case 12: return L"River";
    case 11: return L"Waterfall";
    case 13: return L"Marsh";
    case 15: return L"Desert";
    case 16: return L"Ocean";
    case 18: case 26: return L"Bridge";
    case 19: return L"Mountains";
    case 20: case 28: return L"Landmark";
    case 27: return L"Snowy mountains";
    default: return nullptr;
    }
}

const wchar_t* ff6_world(int foot)
{
    switch (foot) {
    case 2: case 25: return L"Settlement";
    case 3: case 11: case 12: case 17: return L"Coast";
    case 4: return L"Grassland";
    case 5: case 6: case 8: case 28: return L"Wasteland";
    case 7: case 9: case 30: return L"Forest";
    case 15: case 29: return L"Desert";
    case 16: return L"Ocean";
    case 18: case 21: case 22: case 24: case 26: case 27: return L"Landmark";
    case 19: case 20: return L"Mountains";
    case 31: case 32: return L"Veldt";
    default: return nullptr;
    }
}

// Local maps generally lack a foot grid. Use the native area's environment
// for field speech, with the room's own classification where it differs.
const wchar_t* ff5_area(int area)
{
    switch (area) {
    case 3: case 32: case 38: case 42: case 79: case 86: return L"Forest";
    case 4: case 15: case 50: case 63: return L"Mountains";
    case 6: case 43: case 51: case 61: case 70: case 78: case 81: return L"Cave";
    case 7: case 56: return L"Ship";
    case 8: case 62: return L"Shrine";
    case 9: case 14: case 16: case 25: case 29: case 30: case 31: case 36: case 41:
    case 44: case 47: case 49: case 59: case 73: return L"Settlement";
    case 11: return L"Canal";
    case 13: return L"Ship graveyard";
    case 17: case 19: case 24: case 40: case 45: case 52: case 53: return L"Castle";
    case 20: case 21: case 22: case 23: return L"Meteorite";
    case 26: case 33: return L"Machinery";
    case 28: return L"Library";
    case 34: case 37: return L"Ruins";
    case 35: return L"Desert";
    case 39: return L"Coast";
    case 46: return L"Seafloor";
    case 54: return L"Bridge";
    case 57: case 66: case 67: case 68: case 71: case 72: case 80: case 83: return L"Tower";
    case 65: return L"Pyramid";
    case 69: return L"Waterfall";
    case 74: case 85: return L"Rift";
    case 84: return L"Airship";
    default: return nullptr;
    }
}

const wchar_t* ff6_area(int area)
{
    switch (area) {
    case 2: return L"Underwater";
    case 3: case 5: return L"Airship";
    case 6: case 70: case 71: case 72: case 73: case 74: case 75: return L"Stable";
    case 7: return L"Snowy settlement";
    case 8: case 12: case 16: case 24: case 30: case 32: case 33: case 34:
    case 35: case 38: case 40: case 48: case 49: case 53: case 55: case 77: return L"Settlement";
    case 9: case 10: case 14: case 25: case 28: case 45: case 46: case 52:
    case 57: case 60: case 63: case 66: case 67: return L"Cave";
    case 11: case 18: case 19: case 41: case 68: return L"Castle";
    case 13: case 31: case 50: return L"Mountains";
    case 15: case 27: return L"River";
    case 17: case 62: return L"Military camp";
    case 20: case 21: return L"Forest";
    case 22: case 23: return L"Train";
    case 26: return L"Waterfall";
    case 36: case 39: case 51: return L"Indoors";
    case 37: return L"Settlement";
    case 42: case 59: return L"Tower";
    case 43: case 44: return L"Machinery";
    case 47: return L"Tomb";
    case 56: return L"Burning building";
    case 58: return L"Floating terrain";
    case 65: return L"Coast";
    case 69: return L"Arena";
    default: return nullptr;
    }
}
}

const wchar_t* world_label(game::Id title, int map_id, int foot)
{
    switch (title) {
    case Id::FF5:
        if (map_id == 18 || map_id == 29) return L"Seafloor";
        return ff5_world(foot);
    case Id::FF6: return ff6_world(foot);
    default: return nullptr;
    }
}

const wchar_t* local_label(game::Id title, int map_id, int area)
{
    switch (title) {
    case Id::FF5:
        // These floors have their own environment within the larger area.
        switch (map_id) {
        case 227: case 229: case 331: case 332: case 334: case 336: case 338: case 339:
        case 340: case 544: case 545: case 546: case 547: case 550: return L"Cave";
        case 358: case 360: case 362: case 364: case 367: case 444: case 453: case 552:
        case 648: case 650: return L"Rooftop";
        case 525: return L"Desert";
        case 543: return L"Forest";
        case 565: case 566: case 567: case 568: return L"Water";
        default: return ff5_area(area);
        }
    case Id::FF6:
        switch (map_id) {
        case 19: case 20: return L"Snow";
        case 335: case 336: case 337: case 338: case 339: case 341: case 470: case 472:
        case 498: return L"Cave";
        case 407: case 408: case 410: case 411: case 499: case 542: case 543: case 547:
        case 548: case 553: case 557: case 558: case 563: case 564: return L"Lava cave";
        case 544: case 546: case 550: case 551: case 554: case 555: case 556: case 560:
        case 562: case 565: case 566: return L"Machinery";
        default: return ff6_area(area);
        }
    default: return nullptr;
    }
}

const wchar_t* battle_label(game::Id title, int background)
{
    if (title == Id::FF5) {
        switch (background) {
        case 1: case 16: case 31: return L"Grassland";
        case 2: case 15: case 19: case 35: return L"Forest";
        case 3: case 30: return L"Desert";
        case 4: return L"Marsh";
        case 5: return L"Coast";
        case 6: case 21: case 25: case 33: return L"Ship deck";
        case 7: case 38: return L"Cave";
        case 8: return L"Flooded cave";
        case 9: case 11: case 12: case 17: case 20: case 24: case 26: case 27:
        case 29: case 34: case 36: return L"Stone interior";
        case 10: case 13: case 18: return L"Rooftop";
        case 14: case 37: return L"Library";
        case 22: return L"Machinery";
        case 23: return L"Water";
        case 28: return L"Rift";
        default: return nullptr;
        }
    }
    if (title == Id::FF6) {
        switch (background) {
        case 1: return L"Grassland";
        case 7: return L"Veldt";
        case 2: case 4: return L"Forest";
        case 3: case 48: return L"Desert";
        case 5: case 17: case 24: case 27: case 31: case 33: case 37: case 44:
        case 45: case 46: return L"Built environment";
        case 6: return L"Wasteland";
        case 8: case 38: case 42: case 49: return L"Airship";
        case 9: case 19: return L"Snow";
        case 10: case 11: case 13: case 18: case 39: return L"Cave";
        case 12: return L"Mountains";
        case 14: case 16: case 34: return L"Water";
        case 15: case 20: case 52: return L"Settlement";
        case 21: case 28: case 30: case 57: case 58: return L"Machinery";
        case 22: return L"Floating terrain";
        case 23: case 41: case 43: return L"Lava cave";
        case 25: return L"Train";
        case 26: return L"Burning building";
        case 29: return L"Arena";
        case 32: return L"Waterfall";
        case 35: return L"Bridge";
        case 36: return L"Underwater";
        case 40: return L"Castle";
        case 47: return L"Indoors";
        case 50: case 51: case 53: case 54: case 55: case 56: return L"Otherworldly terrain";
        default: return nullptr;
        }
    }
    return nullptr;
}
}
