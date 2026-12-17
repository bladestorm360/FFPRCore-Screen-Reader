// check-sources: field/storyline.cpp field/baked_map.cpp field/baked_router.cpp field/map_state_program.cpp field/field_refs.cpp field/entity_filter.cpp field/save_points.cpp field/navigation_labels.cpp field/npc_names.cpp json.cpp text.cpp
#define main retained_exdeath_route_main
#include "ff5_exdeath_route_check.cpp"
#undef main
#include "../src/core/field/storyline.h"

namespace {
using namespace field;
using namespace field::storyline;
using exdeath_routes::check;

map_state::Flags progress_at(const CorneliaProgress& progress, int map)
{
    map_state::Flags flags;
    flags.scenario.fill(0);
    flags.treasure.fill(0);
    flags.global.fill(0);
    flags.area.fill(0);
    flags.local.fill(0);
    flags.current_map_id = map;
    flags.scenario[4] = progress.bridge;
    flags.scenario[9] = progress.ship;
    flags.scenario[10] = progress.crown;
    flags.scenario[11] = progress.eye;
    flags.scenario[8] = progress.met_matoya;
    flags.scenario[12] = progress.tonic;
    flags.scenario[13] = progress.key;
    flags.scenario[14] = progress.powder;
    flags.scenario[15] = progress.canal;
    flags.treasure[501] = progress.crown;
    flags.treasure[246] = progress.eye;
    flags.treasure[247] = progress.tonic;
    flags.treasure[248] = progress.key;
    flags.treasure[505] = progress.powder;
    for (const auto& [index, value] : std::array<std::pair<int, std::optional<int>>, 7>{{
         {0, progress.opening}, {1, progress.audience}, {2, progress.garland},
         {3, progress.returned}, {5, progress.lute}, {6, progress.bridge}, {7, progress.crossed}}})
        flags.scenario[index] = value;
    if (map == 1) flags.current_area_id = 1;
    else if (map == 4) flags.current_area_id = 17;
    else if (map == 12) flags.current_area_id = 28;
    else if (map == 13) flags.current_area_id = 29;
    else if (map == 21) flags.current_area_id = 24;
    else if (map == 32) flags.current_area_id = 8;
    else if (map == 33) flags.current_area_id = 25;
    else if (map == 72) flags.current_area_id = 11;
    else if (map >= 73 && map <= 75) flags.current_area_id = 26;
    else flags.current_area_id = 16;
    return flags;
}

void replay(const CorneliaProgress& progress, ObjectiveId expected, int origin, baked_route::Cell at,
            int goal_map, std::vector<int> contacts_expected, bool advice = false)
{
    auto objective = cornelia_objective(progress);
    if (advice && objective) objective = cornelia_advice(objective->id, progress);
    check(objective && objective->id == expected, "persistent receipts select the expected objective");
    if (!objective) return;
    const auto targets = contacts(*objective, origin);
    std::vector<int> actual;
    for (const auto& target : targets) actual.push_back(target.goal.entity_id);
    check(actual == contacts_expected, "exact baked placements and authored group are retained");
    if (targets.empty()) return;
    const auto& target = targets.front();
    check(target.goal.map_id == goal_map && target.goal.allow_world_transit,
          "the route leg targets the expected map and supports intervening world travel");
    const auto route = exdeath_routes::route(origin, at, progress_at(progress, origin), target.goal, target.kind);
    check(route.path.success && !route.path.required_trap, "the production worker plans a verified first movement leg");
    if (!route.path.success || route.path.required_trap) {
        std::printf("  map %d at %d/%d/%d, target %d at %d/%d/%d, %ls, %ls\n", origin, at.layer, at.x, at.y,
                    target.goal.map_id, target.goal.cell.layer, target.goal.cell.x, target.goal.cell.y,
                    route.path.error.c_str(), route.path.reason.c_str());
    }
}

void verify_after_canal()
{
    struct Leg {
        int flag, map, contact;
        ObjectiveId id;
        baked_route::Cell start;
    };
    using Id = ObjectiveId;
    // Starts are nearby passable approaches on the installed production bake.
    // Intermediate map traversal and item state are checked separately below.
    constexpr std::array itinerary{
        Leg{16, 78, 54, Id::Vampire, {0,31,42}},
        Leg{17, 78, 22, Id::StarRuby, {0,31,40}},
        Leg{18, 81, 11, Id::GiveRuby, {2,18,19}},
        Leg{19, 40, 9, Id::EarthRod, {2,30,22}},
        Leg{20, 78, 52, Id::EarthSlab, {0,31,40}},
        Leg{21, 80, 33, Id::Lich, {0,13,32}},
        Leg{22, 41, 57, Id::Canoe, {1,49,22}},
        Leg{23, 87, 33, Id::Marilith, {0,12,60}},
        Leg{24, 91, 8, Id::Levistone, {0,19,16}},
        Leg{25, 1, 82, Id::Airship, {1,212,232}},
        Leg{27, 59, 8, Id::BuyFairy, {1,11,10}},
        Leg{28, 60, 97, Id::ReleaseFairy, {1,63,60}},
        Leg{29, 60, 90, Id::Oxyale, {1,51,20}},
        Leg{30, 52, 67, Id::MeetMermaid, {1,53,37}},
        Leg{31, 103, 42, Id::RosettaStone, {0,40,14}},
        Leg{34, 96, 38, Id::Kraken, {0,20,14}},
        Leg{32, 34, 126, Id::LearnLufenian, {1,36,10}},
        Leg{33, 70, 131, Id::Chime, {1,30,30}},
        Leg{26, 104, 23, Id::WarpCube, {0,25,60}},
        Leg{35, 112, 3, Id::Tiamat, {1,16,17}},
        Leg{36, 72, 39, Id::EnterPast, {0,38,31}},
        Leg{37, 115, 9, Id::LuteSlab, {0,38,26}},
        Leg{38, 116, 20, Id::PastLich, {2,14,50}},
        Leg{39, 117, 52, Id::PastMarilith, {2,27,35}},
        Leg{40, 118, 69, Id::PastKraken, {2,11,6}},
        Leg{41, 119, 14, Id::PastTiamat, {2,11,11}},
        Leg{42, 120, 6, Id::Chaos, {0,27,26}},
    };
    Ff1Receipts flags;
    flags.fill(0);
    std::fill_n(flags.begin(), 16, 1);
    auto state = progress_at({1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}, 1);
    for (const auto& leg : itinerary) {
        const auto stage = ff1_stage(flags, leg.map);
        check(stage.objective && stage.objective->id == leg.id && !stage.complete,
              "campaign chooses the next native receipt");
        if (!stage.objective) break;
        const auto targets = contacts(*stage.objective, leg.map);
        const bool found = !targets.empty() && targets.front().goal.entity_id == leg.contact &&
                           targets.front().goal.map_id == leg.map;
        check(found, "the chosen stage retains the exact native map contact");
        if (!found) std::printf("  no baked contact for map%d entity%d\n", leg.map, leg.contact);
        if (found) {
            const auto& target = targets.front();
            state.current_map_id = leg.map;
            const auto ok = exdeath_routes::route(leg.map, leg.start, state, target.goal, target.kind);
            check(ok.path.success, "a movement leg can reach the actual native contact");
            if (!ok.path.success)
                std::printf("  map%d entity%d: %ls / %ls\n", leg.map, leg.contact, ok.path.reason.c_str(), ok.path.error.c_str());
        }
        if (stage.advice)
            check(!contacts(*stage.advice, leg.map).empty(), "informational NPC retains an exact native contact");
        if (leg.flag == 31 || leg.flag == 37) {
            const auto entry = ff1_stage(flags, 1).objective;
            const auto reentry = leg.flag == 31 ? Id::BoardSubmarine : Id::ReturnToPast;
            check(entry && entry->id == reentry && !contacts(*entry, 1).empty(),
                  "resuming outside the area uses the real repeatable entrance");
        }
        flags[leg.flag] = 1;
        state.scenario[leg.flag] = 1;
        if (leg.flag == 17) state.treasure[508] = 1;
        if (leg.flag == 19) state.treasure[253] = 1;
    }
    check(ff1_stage(flags, 1).complete && !ff1_stage(flags, 1).objective,
          "the native ending receipt completes the campaign");
    flags[42] = 0;
    flags[41] = std::nullopt;
    check(!ff1_stage(flags, 120).objective && !ff1_stage(flags, 120).complete,
          "an unavailable victory receipt does not infer further progression");
}

int verify()
{
    const CorneliaProgress audience{1,0,0,0,0,0,0};
    const CorneliaProgress garland{1,1,0,0,0,0,0};
    const CorneliaProgress lute{1,1,1,1,0,0,0};
    const CorneliaProgress leave{1,1,1,1,1,0,0};
    const CorneliaProgress bridge{1,1,1,1,1,1,0};
    const CorneliaProgress ship{1,1,1,1,1,1,1,0};
    const CorneliaProgress crown{1,1,1,1,1,1,1,1,0};
    const CorneliaProgress keep{1,1,1,1,1,1,1,1,1,0};
    const CorneliaProgress intro{1,1,1,1,1,1,1,1,1,1,0,0,0,0,0};
    const CorneliaProgress eye{1,1,1,1,1,1,1,1,1,1,1,0,0,0,0};
    const CorneliaProgress tonic{1,1,1,1,1,1,1,1,1,1,1,1,0,0,0};
    const CorneliaProgress powder{1,1,1,1,1,1,1,1,1,1,1,1,1,0,0};
    const CorneliaProgress canal{1,1,1,1,1,1,1,1,1,1,1,1,1,1,0};
    check(!cornelia_objective({0,0,0,0,0,0,0}), "opening must finish first");
    check(!cornelia_objective({1,1,1,0,0,0,0}), "rescue return transition withholds the next objective");
    check(!cornelia_objective({1,1,0,1,0,0,0}), "a missing earlier receipt is ambiguous");
    check(!cornelia_objective({1,1,1,1,1,1,{}}), "unavailable receipt stays unknown");
    check(!cornelia_objective({1,1,1,1,1,1,1}), "an unavailable ship receipt stays unknown");
    check(!cornelia_objective({1,1,1,1,1,1,1,1}), "an unavailable crown receipt stays unknown");
    check(!cornelia_objective({1,1,1,1,1,1,1,1,1}), "an unavailable crystal eye receipt stays unknown");
    check(!cornelia_objective({1,1,1,1,1,1,1,1,1,1}), "unavailable crystal eye handover progress stays unknown");
    replay(audience, ObjectiveId::Audience, 3, {2,20,17}, 3, {14});
    replay(audience, ObjectiveId::Audience, 2, {2,26,41}, 3, {14});
    replay(audience, ObjectiveId::Audience, 1, {1,145,156}, 3, {14});
    replay(garland, ObjectiveId::Garland, 72, {0,38,31}, 72, {32});
    replay(garland, ObjectiveId::Garland, 1, {1,145,156}, 72, {32});
    replay(garland, ObjectiveId::Garland, 2, {2,26,41}, 72, {32});
    replay(lute, ObjectiveId::Lute, 3, {0,20,9}, 3, {7});
    replay(leave, ObjectiveId::LeaveCastle, 2, {2,26,41}, 2, {45,44,46});
    replay(bridge, ObjectiveId::CrossBridge, 1, {1,145,146}, 1, {89});
    replay(bridge, ObjectiveId::CrossBridge, 1, {1,145,156}, 1, {89});
    replay(ship, ObjectiveId::GetShip, 1, {1,145,145}, 13, {38});
    replay(ship, ObjectiveId::GetShip, 13, {1,27,37}, 13, {38});
    replay(crown, ObjectiveId::FindCrown, 75, {2,13,9}, 75, {40});
    replay(crown, ObjectiveId::FindCrown, 74, {2,31,23}, 75, {40});
    replay(crown, ObjectiveId::FindCrown, 73, {2,30,32}, 75, {40});
    replay(crown, ObjectiveId::FindCrown, 1, {1,95,228}, 75, {40});
    replay(crown, ObjectiveId::FindCrown, 13, {1,13,12}, 13, {5});
    replay(keep, ObjectiveId::BringCrown, 33, {2,32,38}, 33, {105});
    replay(keep, ObjectiveId::BringCrown, 1, {1,95,228}, 33, {105});
    replay(keep, ObjectiveId::BringCrown, 75, {0,33,48}, 33, {105});
    replay(intro, ObjectiveId::MeetMatoya, 12, {2,24,17}, 12, {17});
    replay(eye, ObjectiveId::ReturnEye, 12, {0,17,15}, 12, {15});
    replay(tonic, ObjectiveId::WakePrince, 32, {2,27,47}, 32, {116});
    replay(powder, ObjectiveId::GetPowder, 2, {2,26,41}, 2, {10});
    replay(canal, ObjectiveId::OpenCanal, 21, {2,33,16}, 21, {45});
    replay(bridge, ObjectiveId::BridgeAdvice, 4, {2,24,30}, 4, {83}, true);
    replay(ship, ObjectiveId::ShipAdvice, 1, {1,145,145}, 4, {83}, true);
    auto early_crown = crown;
    early_crown.met_matoya = 0;
    replay(early_crown, ObjectiveId::MeetMatoya, 12, {2,24,17}, 12, {17}, true);
    auto later_crown = crown;
    later_crown.met_matoya = 1;
    replay(later_crown, ObjectiveId::CrownAdvice, 4, {2,24,30}, 4, {83}, true);
    replay(tonic, ObjectiveId::PrinceAdvice, 4, {2,24,30}, 4, {83}, true);
    replay(powder, ObjectiveId::PowderAdvice, 21, {2,33,16}, 21, {1}, true);

    const auto ship_quest = cornelia_objective(ship);
    const auto crown_quest = cornelia_objective(later_crown);
    if (!ship_quest || !crown_quest) return 3;
    auto hint = cornelia_advice(ship_quest->id, ship);
    Selection selection;
    const Stage selected_clue{selection.resolve(*ship_quest, hint, false), hint};
    check(selected_clue.objective->id == ObjectiveId::ShipAdvice, "advice is offered first");
    const Stage selected_destination{selection.resolve(*ship_quest, hint, true), hint};
    check(selected_destination.objective->id == ObjectiveId::GetShip, "the player can skip optional advice");
    check(selection_label_key(selected_clue, false) == L"Clue" &&
          selection_label_key(selected_destination, false) == L"Main storyline",
          "spoiler-free names distinguish the selected clue and main storyline");
    check(selection_label_key(selected_clue, true) == selected_clue.objective->label &&
          selection_label_key(selected_destination, true) == selected_destination.objective->label,
          "enabling spoilers exposes both selected names");
    check(selection_label_key({{}, {}, true}, false) == L"Storyline complete" &&
          selection_label_key({}, false) == L"No Storyline objective available",
          "spoiler-free selection preserves end and unavailable announcements");
    check(selection.resolve(*ship_quest, hint, false).id == ObjectiveId::GetShip, "repeated requests keep the chosen destination");
    hint = cornelia_advice(crown_quest->id, later_crown);
    check(selection.resolve(*crown_quest, hint, false).id == ObjectiveId::CrownAdvice, "a new stage selects its own advice");
    verify_after_canal();

    // Gaia and Onrac are on separate ground components. The first leg can
    // only prove Gaia's real exit until the world vehicle is actually loaded.
    Ff1Receipts travel;
    travel.fill(0);
    std::fill_n(travel.begin(), 30, 1);
    auto state = progress_at(tonic, 60);
    std::copy(travel.begin(), travel.end(), state.scenario.begin());
    const auto mermaid = ff1_stage(travel, 60).objective;
    if (mermaid) {
        const auto goals = contacts(*mermaid, 60);
        check(!goals.empty(), "the Onrac introduction remains the selected goal from Gaia");
        if (!goals.empty()) {
            auto goal = goals.front().goal;
            const auto kind = goals.front().kind;
            const auto leave = exdeath_routes::route(60, {1,63,60}, state, goal, kind);
            check(leave.path.success && leave.path.next_map_id == 1 &&
                  leave.path.description.find(L"Request directions again on the world map.") != std::wstring::npos,
                  "Storyline proves Gaia's real departure when it cannot project a parked craft");
            goal.storyline = false;
            const auto ordinary = exdeath_routes::route(60, {1,63,60}, state, goal, kind);
            check(!ordinary.path.success, "ordinary remote selection keeps its reachability contract");
            goal.storyline = true;
            state.current_map_id = 1;
            const auto flight = exdeath_routes::route(1, {1,214,22}, state, goal, kind, false, 3);
            check(flight.path.success && flight.path.next_map_id == 52,
                  "after native world recapture the mounted airship can approach Onrac");
        }
    } else check(false, "the Onrac introduction is selected after Oxyale");

    std::printf("FF1 storyline: %d assertions, %d physical legs, %d failures\n",
                exdeath_routes::assertions, exdeath_routes::legs, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}

int verify_ff2()
{
    Ff2Receipts flags;
    flags.fill(0);
    Ff2Keywords known;
    known.fill(false);
    check(!ff2_stage(flags, known).objective, "FFII opening owns the field until the native prologue finishes");
    flags[0] = 1;
    const auto unknown = ff2_stage(flags, {});
    check(!unknown.objective && !unknown.complete, "unknown keyword storage does not supply a quest");
    const int scenario_base = static_cast<int>(ObjectiveId::Ff2Scenario);
    const int keyword_base = static_cast<int>(ObjectiveId::Ff2Keyword);
    struct Arrival { int map, entity, vehicle; baked_route::Cell start; };
    constexpr std::array arrivals{
        Arrival{6, 49, 1, {0,13,16}},
        Arrival{27, 12, 1, {0,5,5}},
        Arrival{6, 29, 1, {0,13,16}},
        Arrival{1, 108, 4, {1,30,194}},
        Arrival{273, 5, 1, {0,22,28}},
        Arrival{1, 49, 3, {1,233,170}},
        Arrival{316, 46, 1, {0,22,25}}
    };
    auto state = progress_at({}, 1);
    int count = 0;
    for (; count < 90; ++count) {
        const auto stage = ff2_stage(flags, known);
        if (!stage.objective) {
            check(stage.complete && flags[82] == 1, "only the Pandaemonium ending receipt completes FFII");
            break;
        }
        const auto& objective = *stage.objective;
        const auto targets = contacts(objective, objective.map);
        check(!targets.empty() && targets.front().goal.map_id == objective.map &&
              targets.front().goal.entity_id == objective.contacts[0], "FFII step binds a native contact");
        if (targets.empty())
            std::printf("  FFII map%d/%d type%d %ls\n", objective.map, objective.contacts[0],
                        static_cast<int>(objective.object_type), objective.label.data());
        if (stage.advice)
            check(!contacts(*stage.advice, objective.map).empty(), "FFII optional advice binds a native conversation");
        if (!targets.empty()) {
            const auto arrival = std::find_if(arrivals.begin(), arrivals.end(), [&objective](const auto& candidate) {
                return objective.map == candidate.map && objective.contacts[0] == candidate.entity;
            });
            if (arrival != arrivals.end()) {
                std::copy(flags.begin(), flags.end(), state.scenario.begin());
                if (flags[32] == 1) state.scenario[110] = 1; // native Dreadnought pursuit continuation
                state.current_map_id = arrival->map;
                const auto& target = targets.front();
                const auto route = exdeath_routes::route(arrival->map, arrival->start, state, target.goal,
                                                         target.kind, false, arrival->vehicle);
                check(route.path.success, "FFII can reach the story contact from its native arrival");
                if (!route.path.success)
                    std::printf("  FFII approach map%d/%d: %ls / %ls\n", arrival->map, arrival->entity,
                                route.path.reason.c_str(), route.path.error.c_str());
            }
        }
        const int id = static_cast<int>(objective.id);
        if (id >= keyword_base) {
            check(id - keyword_base < static_cast<int>(known.size()), "learned keyword is bound to a real content ID");
            known.at(id - keyword_base) = true;
        } else {
            check(flags.at(id - scenario_base) == 0, "FFII replays the next unsatisfied native receipt once");
            flags.at(id - scenario_base) = 1;
        }
    }
    check(count >= 60 && count < 90, "FFII qualified story order reaches a finite ending");
    flags[82] = 0;
    flags[17] = flags[100] = 0;
    const auto resumed = ff2_stage(flags, {});
    check(resumed.objective && resumed.objective->map == 316,
          "a later save skips obsolete word prompts, the optional pass, and opened cell bars");
    flags[75] = 0;
    check(!ff2_stage(flags, known).complete, "the first Emperor victory cannot complete the campaign");
    std::printf("FFII Storyline: %d objectives, %d total failures\n", count, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}

int verify_ff3()
{
    Ff3Receipts flags;
    flags.fill(0);
    check(!ff3_stage(flags).objective, "the native Altar Cave introduction owns the field before gameplay");
    flags[0] = 1;
    const int base = static_cast<int>(ObjectiveId::Ff3Scenario);
    struct Resume { int conversation, continuation, next; };
    constexpr std::array resumed_stories{
        Resume{9,11,194}, Resume{10,11,194}, Resume{12,14,16},
        Resume{30,31,33}, Resume{55,56,59}, Resume{68,69,70}
    };
    for (const auto& saved : resumed_stories) {
        Ff3Receipts resumed;
        resumed.fill(1);
        resumed[32] = resumed[105] = resumed[saved.conversation] = resumed[saved.next] = 0;
        if (saved.next == 194) resumed[20] = 0; // Cid has just lent the first airship.
        const auto after = ff3_stage(resumed);
        check(after.objective && static_cast<int>(after.objective->id) == base + saved.next && !after.advice,
              "FFIII resumes the current objective without restoring an obsolete conversation or clue");
        resumed[saved.continuation] = 0;
        const auto before = ff3_stage(resumed);
        check(before.objective && static_cast<int>(before.objective->id) == base + saved.conversation,
              "FFIII still offers the conversation before its verified continuation");
    }
    auto state = progress_at({}, 1);
    struct Arrival { int map, entity; baked_route::Cell start; };
    constexpr std::array arrivals{
        Arrival{153, 10, {1,15,14}},
        Arrival{155, 3, {1,10,20}},
        Arrival{155, 0, {1,10,15}},
        Arrival{164, 8, {1,35,8}},
        Arrival{327, 4, {1,9,19}},
        Arrival{335, 4, {1,11,11}}
    };
    struct Hint {
        int receipt;
        ObjectiveId id;
        int map, entity, origin, area, inside;
    };
    constexpr std::array hints{
        Hint{10, ObjectiveId::Ff3KazusAdvice, 5, 98, 5, 3, 14},
        Hint{29, ObjectiveId::Ff3TozusAdvice, 152, 3, 152, 11, 46},
        Hint{51, ObjectiveId::Ff3GutscoAdvice, 85, 19, 85, 22, 189},
        Hint{72, ObjectiveId::Ff3GoldorAdvice, 101, 10, 101, 30, 219},
        Hint{77, ObjectiveId::Ff3DalgAdvice, 110, 8, 104, 35, 131}
    };
    size_t hint_count = 0;
    int count = 0;
    for (; count < static_cast<int>(flags.size()); ++count) {
        // The Mini opening's receipt accompanies the native transfer into the
        // grotto. The physical replay checks that transfer and its landing.
        const int origin = flags[195] == 1 && flags[78] == 0 ? 238 : 0;
        const auto stage = ff3_stage(flags, origin);
        if (!stage.objective) {
            check(stage.complete && flags[105] == 1, "only the Cloud of Darkness ending receipt completes FFIII");
            break;
        }
        const auto& objective = *stage.objective;
        const int receipt = static_cast<int>(objective.id) - base;
        const auto targets = contacts(objective, objective.map);
        check(!targets.empty() && targets.front().goal.map_id == objective.map &&
              targets.front().goal.entity_id == objective.contacts[0], "FFIII step binds a native contact");
        if (targets.empty())
            std::printf("  FFIII map%d/%d type%d %ls\n", objective.map, objective.contacts[0],
                        static_cast<int>(objective.object_type), objective.label.data());
        const auto hint = std::find_if(hints.begin(), hints.end(), [receipt](const auto& candidate) {
            return candidate.receipt == receipt;
        });
        if (receipt == 199) {
            check(stage.advice && stage.advice->id == ObjectiveId::Ff3GutscoAdvice,
                  "the Molten Cave switch preserves the Salamander stage's optional clue");
        } else if (hint == hints.end()) {
            check(!stage.advice, "FFIII only offers hints during their verified story stages");
        } else {
            ++hint_count;
            const auto inside = ff3_stage(flags, hint->inside);
            check(inside.objective && inside.objective->id == objective.id && !inside.advice,
                  "entering the destination keeps the objective and removes the earlier NPC detour");
            check(stage.advice && stage.advice->id == hint->id, "FFIII selects the expected optional speaker");
            if (stage.advice) {
                Selection choice;
                check(choice.resolve(objective, stage.advice, false).id == hint->id &&
                      choice.resolve(objective, stage.advice, true).id == objective.id &&
                      choice.resolve(objective, stage.advice, false).id == objective.id &&
                      choice.resolve(objective, stage.advice, true).id == hint->id,
                      "the player can switch both ways without the hint advancing the save");
                const auto speakers = contacts(*stage.advice, hint->origin);
                check(speakers.size() == 1 && speakers.front().goal.map_id == hint->map &&
                      speakers.front().goal.entity_id == hint->entity && speakers.front().goal.examine &&
                      speakers.front().kind == TargetKind::Interact,
                      "each hint resolves the exact native conversation");
                const auto* map = baked::submap_by_map_id(hint->origin);
                check(map != nullptr, "the hint's starting map is present in the shipped map data");
                if (map && !speakers.empty()) {
                    const auto& objects = baked::grids(*map).objects;
                    const auto entry = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
                        return object.type == baked::ObjType::PointIn && object.a == 1;
                    });
                    check(entry != objects.end(), "the hint replay starts at the native entry point");
                    if (entry != objects.end()) {
                        std::copy(flags.begin(), flags.end(), state.scenario.begin());
                        state.current_map_id = hint->origin;
                        state.current_area_id = hint->area;
                        const auto& speaker = speakers.front();
                        const auto planned = exdeath_routes::route(hint->origin, {entry->layer, entry->tx, entry->ty},
                                                                  state, speaker.goal, speaker.kind);
                        check(planned.path.success && !planned.path.required_trap &&
                              (hint->origin == hint->map || planned.path.next_map_id == hint->map),
                              "FFIII directions reach the clue or its native first door");
                        if (!planned.path.success)
                            std::printf("  FFIII clue %ls: %ls / %ls\n", stage.advice->label.data(),
                                        planned.path.reason.c_str(), planned.path.error.c_str());
                    }
                }
            }
        }
        if (receipt == 33) {
            auto interrupted = flags;
            interrupted[32] = 1;
            const auto recovery = ff3_stage(interrupted).objective;
            check(recovery && recovery->id == ObjectiveId::Ff3EyeRecovery &&
                  !contacts(*recovery, 173).empty(),
                  "a defeated Giant Rat with no Eye receipt uses the exposed Eye");
        }
        if (receipt == 351) {
            auto interrupted = flags;
            interrupted[351] = {};
            check(!ff3_stage(interrupted).objective, "the mirror story reads the actual second scenario bank");
        }
        if (!targets.empty()) {
            const auto arrival = std::find_if(arrivals.begin(), arrivals.end(), [&objective](const auto& candidate) {
                return objective.map == candidate.map && objective.contacts[0] == candidate.entity;
            });
            if (arrival != arrivals.end()) {
                std::copy(flags.begin(), flags.end(), state.scenario.begin());
                state.current_map_id = arrival->map;
                const auto& target = targets.front();
                const auto route = exdeath_routes::route(arrival->map, arrival->start, state, target.goal, target.kind);
                check(route.path.success, "FFIII can reach the story contact from its native approach");
                if (!route.path.success)
                    std::printf("  FFIII approach map%d/%d: %ls / %ls\n", arrival->map, arrival->entity,
                                route.path.reason.c_str(), route.path.error.c_str());
            }
        }
        const bool unsatisfied = flags.at(static_cast<size_t>(receipt)) == 0;
        check(unsatisfied, "FFIII replays each unsatisfied native receipt once");
        if (!unsatisfied) break;
        flags.at(static_cast<size_t>(receipt)) = 1;
    }
    check(count >= 70 && flags[105] == 1 && ff3_stage(flags).complete,
          "FFIII story replay reaches the native ending receipt");
    check(hint_count == hints.size(), "all five FFIII clues were exercised by the complete campaign replay");
    flags[105] = 0;
    for (int index = 79; index <= 105; ++index) flags[index] = 0;
    const auto temple = ff3_stage(flags, 4).objective;
    const auto lute = ff3_stage(flags, 242).objective;
    check(temple && temple->map == 3 && !temple->instruction.empty() &&
          lute && lute->map == 252 && lute->id == temple->id,
          "FFIII approaches the Temple before routing inside to Noah's Lute on the same receipt");
    if (temple) {
        const auto targets = contacts(*temple, 4);
        check(targets.size() == 2, "both native Temple entrance tiles are available for guidance");
        if (!targets.empty()) {
            std::copy(flags.begin(), flags.end(), state.scenario.begin());
            state.current_map_id = 4;
            state.current_area_id = 1;
            const auto& goal = targets.front();
            const auto planned = exdeath_routes::route(4, {1,151,74}, state, goal.goal, goal.kind, false, 9);
            check(planned.path.success && planned.path.next_map_id == 3,
                  "the Temple approach takes the upgraded Nautilus to a dive with unopened interior doors");
            if (!planned.path.success) std::printf("  FFIII Temple: %ls / %ls\n", planned.path.reason.c_str(), planned.path.error.c_str());
        }
    }
    std::printf("FFIII Storyline: %d objectives, %zu optional clues, %d total failures\n",
                count, hint_count, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}

struct StoryArrival {
    int map, entity;
    baked_route::Cell start;
    int vehicle = 1;
    std::optional<baked_route::Cell> observed_actor{};
};

template<class Receipts>
int verify_campaign(const char* title, Stage (*next)(const Receipts&), ObjectiveId first,
                    int opened, int ending, int minimum, std::span<const StoryArrival> arrivals)
{
    Receipts flags;
    flags.fill(0);
    check(!next(flags).objective, "the prologue owns the field until the native opening is ready");
    flags[opened] = 1;
    auto state = progress_at({}, 1);
    int count = 0;
    for (; count < 256; ++count) {
        const auto stage = next(flags);
        if (!stage.objective) {
            check(stage.complete && flags[ending] == 1, "only the final ending receipt completes the campaign");
            break;
        }
        const auto& objective = *stage.objective;
        const int receipt = static_cast<int>(objective.id) - static_cast<int>(first);
        const auto targets = contacts(objective, objective.map);
        check(!targets.empty() && targets.front().goal.map_id == objective.map &&
              targets.front().goal.entity_id == objective.contacts[0], "the story objective binds an exact native contact");
        if (targets.empty())
            std::printf("  %s map%d/%d type%d %ls\n", title, objective.map, objective.contacts[0],
                        static_cast<int>(objective.object_type), objective.label.data());
        if (!targets.empty()) {
            const auto arrival = std::find_if(arrivals.begin(), arrivals.end(), [&objective](const auto& candidate) {
                return objective.map == candidate.map && objective.contacts[0] == candidate.entity;
            });
            if (arrival != arrivals.end()) {
                std::copy(flags.begin(), flags.end(), state.scenario.begin());
                state.current_map_id = arrival->map;
                const auto& target = targets.front();
                const auto route = exdeath_routes::route(arrival->map, arrival->start, state,
                                                         target.goal, target.kind, false, arrival->vehicle, {},
                                                         arrival->observed_actor);
                check(route.path.success, "the production planner reaches the contact from a native approach");
                if (!route.path.success)
                    std::printf("  %s approach map%d/%d: %ls / %ls\n", title, arrival->map, arrival->entity,
                                route.path.reason.c_str(), route.path.error.c_str());
            }
        }
        if (receipt < 0 || static_cast<size_t>(receipt) >= flags.size()) return 3;
        check(flags[receipt] == 0, "each unsatisfied receipt advances the story once");
        flags[receipt] = 1;
    }
    check(count >= minimum && count < 256, "the story replay reaches a finite ending");
    std::printf("%s Storyline: %d objectives, %d total failures\n", title, count, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}

int verify_ff4()
{
    Ff4Receipts rested;
    rested.fill(0);
    rested[0] = rested[3] = 1;
    const auto after_baron = ff4_stage(rested).objective;
    check(after_baron && after_baron->map == 14 && after_baron->contacts[0] == 6,
          "FFIV retires the optional Baron conversations and leaves through the departure scene after resting");
    rested[4] = rested[5] = 1;
    const auto after_departure = ff4_stage(rested).objective;
    check(after_departure && after_departure->map == 162, "FFIV routes to Mist Cave after the departure scene");
    rested.fill(1);
    rested[37] = rested[39] = rested[70] = 0;
    const auto after_troia = ff4_stage(rested).objective;
    check(after_troia && after_troia->map == 1 && after_troia->contacts[0] == 135,
          "FFIV keeps the Tower of Zot objective when the party skipped thanking Edward");
    constexpr std::array arrivals{
        StoryArrival{14, 5, {0,6,5}},
        StoryArrival{239, 10, {0,21,19}, 1, baked_route::Cell{0,21,16}},
        StoryArrival{357, 1, {0,2,12}},
        StoryArrival{153, 12, {0,15,25}},
        StoryArrival{161, 14, {0,2,12}},
        StoryArrival{317, 3, {1,15,23}}
    };
    Ff4Receipts lunar;
    lunar.fill(1);
    lunar[65] = lunar[70] = 0;
    const auto palace = ff4_stage(lunar).objective;
    check(palace && palace->map == 153, "the Lunar Whale's outbound receipt advances to FuSoYa");
    if (palace) {
        const auto targets = contacts(*palace, 3);
        if (!targets.empty()) {
            auto flags = progress_at({}, 3);
            std::copy(lunar.begin(), lunar.end(), flags.scenario.begin());
            flags.current_area_id = 3;
            const auto& goal = targets.front();
            const auto planned = exdeath_routes::route(3, {1,59,11}, flags, goal.goal, goal.kind, false, 11);
            check(planned.path.success && planned.path.next_map_id == 291,
                  "FuSoYa's actual route lands for the lower entrance of Western Lunar Path");
            if (!planned.path.success) std::printf("  FFIV Palace: %ls / %ls\n", planned.path.reason.c_str(), planned.path.error.c_str());
        }
    }
    lunar[65] = 1;
    lunar[66] = 0;
    const auto return_trip = ff4_stage(lunar).objective;
    check(return_trip && return_trip->map == 161, "FuSoYa's receipt advances to the return crystal");
    if (return_trip) {
        const auto replay = [&](int map, baked_route::Cell start, bool have_whale) {
            using namespace field::baked_nav;
            auto flags = progress_at({}, map);
            std::copy(lunar.begin(), lunar.end(), flags.scenario.begin());
            flags.current_area_id = map == 3 ? 39 : 40;
            const auto target = contacts(*return_trip, map).front();
            RouteSnapshot snapshot(map_state::Resolver(flags, fixture::records));
            snapshot.map_id = map;
            snapshot.submap = baked::submap_by_map_id(map);
            snapshot.layer = start.layer;
            snapshot.position = world_of_cell(*snapshot.submap, start);
            snapshot.vehicle = {true, 1, 1, {}};
            snapshot.vehicle_shortcuts = true;
            snapshot.locale = L"en";
            snapshot.candidates = {target};
            snapshot.vehicle_names[11] = L"Lunar Whale";
            // The actual landing before the report, preserved in the game log.
            if (have_whale && map == 3)
                snapshot.vehicles.push_back({nullptr, 8, 11, {}, world_of_cell(*snapshot.submap, {1,20,36})});
            else if (have_whale) snapshot.saved_vehicles.push_back({11, 3, {20,36,0}});
            return plan_snapshot(snapshot);
        };
        const auto outside = replay(3, {1,22,38}, true);
        const auto eastern = replay(292, {0,4,27}, true);
        const auto western = replay(291, {0,14,7}, true);
        const auto beside_whale = replay(3, {1,20,36}, true);
        const auto missing = replay(3, {1,22,38}, false);
        if (!eastern.path.walk_phases.empty() && !eastern.path.walk_phases.back().cells.empty()) {
            const auto exit = eastern.path.walk_phases.back().cells.back();
            std::printf("FFIV Eastern Lunar Path exit: (%d,%d) L%d to map %d\n",
                        exit.x, exit.y, exit.layer, eastern.path.next_map_id);
        } else std::printf("FFIV Eastern Lunar Path: %ls / %ls\n", eastern.path.reason.c_str(), eastern.path.error.c_str());
        check(outside.path.success && outside.path.next_map_id == 292 && outside.goal.map_id == 161,
              "after FuSoYa, the logged Palace exit routes through Eastern Lunar Path and keeps the crystal objective");
        check(eastern.path.success && eastern.path.next_map_id == 3 &&
              !eastern.path.walk_phases.empty() && eastern.path.walk_phases.back().cells.back() == baked_route::Cell{0,16,6},
              "the route through Eastern Lunar Path uses the far exit toward the parked Whale");
        check(western.path.success && western.path.next_map_id == 3,
              "Western Lunar Path can route to the same saved craft");
        check(beside_whale.path.success && beside_whale.path.next_map_id == 0 &&
              !beside_whale.path.walk_phases.empty() && beside_whale.path.walk_phases.back().manual_after &&
              beside_whale.path.description.find(L"Lunar Whale") != std::wstring::npos,
              "the craft approach announces boarding and leaves the native action manual");
        check(!missing.path.success, "without an observed craft the route cannot invent a boarding position");
    }
    lunar[66] = 1;
    lunar[69] = 0;
    const auto finale = ff4_stage(lunar).objective;
    check(finale && finale->map == 154, "post-Giant Storyline retains the Lunar Subterrane receipt");
    if (finale) {
        using namespace field::baked_nav;
        const auto replay = [&](int map, baked_route::Cell start, int riding, bool whale_visible) {
            auto flags = progress_at({}, map);
            std::copy(lunar.begin(), lunar.end(), flags.scenario.begin());
            flags.current_area_id = map == 1 ? 1 : map == 357 ? 57 : 10;
            RouteSnapshot snapshot(map_state::Resolver(flags, fixture::records));
            snapshot.map_id = map;
            snapshot.submap = baked::submap_by_map_id(map);
            snapshot.layer = start.layer;
            snapshot.position = world_of_cell(*snapshot.submap, start);
            snapshot.vehicle = {true, riding, riding == 1 ? 1 : 8, {}};
            snapshot.vehicle_shortcuts = true;
            snapshot.locale = L"en";
            snapshot.candidates = contacts(*finale, map);
            snapshot.vehicle_names[5] = L"Lunar Whale";
            if (whale_visible && map == 1)
                snapshot.vehicles.push_back({nullptr, 8, 5, {}, world_of_cell(*snapshot.submap, {1,156,186})});
            else if (whale_visible) snapshot.saved_vehicles.push_back({5, 1, {156,186,0}});
            return plan_snapshot(snapshot);
        };
        const auto on_foot = replay(1, {1,158,186}, 1, true);
        check(on_foot.path.success && on_foot.goal.map_id == 357 &&
              on_foot.path.description.find(L"board the Lunar Whale") != std::wstring::npos &&
              !on_foot.path.walk_phases.empty() && on_foot.path.walk_phases.back().manual_after,
              "a voluntary surface return sends the party to the live Lunar Whale");
        const auto from_falcon = replay(1, {1,158,186}, 8, true);
        check(from_falcon.path.success && from_falcon.path.description.find(L"land") != std::wstring::npos &&
              from_falcon.path.description.find(L"board the Lunar Whale") != std::wstring::npos,
              "flying another craft must land before boarding the Whale");
        const auto flying = replay(1, {1,156,186}, 5, false);
        check(flying.path.success && flying.path.description == L"land" &&
              !flying.path.walk_phases.empty() && flying.path.walk_phases.back().manual_after,
              "the flown Whale lands directly into the cabin without a second boarding action");
        const auto cabin = replay(357, {0,7,6}, 1, false);
        check(cabin.path.success && cabin.goal.entity_id == 1 &&
              cabin.path.guidance == L"Use the Lunar Whale crystal to reach the Moon",
              "the surface cabin directs the player to use the native crystal");
        // Mysidia's world arrival uses the Ground layer one tile inside the gate.
        const auto landward = replay(57, {1,28,32}, 1, true);
        check(landward.path.success && landward.path.next_map_id == 1,
              "a surface town first routes to its world exit toward the saved Whale");
        if (!landward.path.success)
            std::printf("  FFIV Mysidia to Whale: %ls / %ls\n", landward.path.reason.c_str(), landward.path.error.c_str());
        check(!replay(1, {1,158,186}, 1, false).path.success,
              "a missing surface Whale cannot acquire a fabricated position");
        for (const int map : {3, 152, 153, 154, 161, 291, 292, 293, 317}) {
            const auto targets = contacts(*finale, map);
            check(!targets.empty() && targets.front().goal.map_id == 154,
                  "lunar origins resume the Lunar Subterrane objective");
        }
        lunar[69] = 1;
        const auto zeromus = ff4_stage(lunar).objective;
        check(zeromus && zeromus->map == 317 && contacts(*zeromus, 1).front().goal.map_id == 357,
              "after entering the Subterrane the same recovery preserves the final boss objective");
    }
    return verify_campaign("FFIV", ff4_stage, ObjectiveId::Ff4Scenario, 0, 70, 68, arrivals);
}

void verify_ff5_karnak_resume()
{
    Ff5Receipts karnak;
    karnak.fill(0);
    std::fill_n(karnak.begin(), 44, 1);
    karnak[36] = karnak[39] = 0;
    for (int shard = 423; shard <= 427; ++shard) karnak[shard] = 1;

    auto walse = karnak;
    std::fill_n(walse.begin() + 40, 4, 0);
    const auto before_transfer = ff5_stage(walse).objective;
    check(before_transfer && before_transfer->map == 57 && before_transfer->contacts[0] == 7,
          "FFV Storyline still offers the Walse king before using the meteorite");
    walse[39] = 1;
    const auto after_talk = ff5_stage(walse).objective;
    check(after_talk && after_talk->map == 246 && after_talk->contacts[0] == 2,
          "Speaking to the king still leads to the Walse meteorite");

    const auto stage = ff5_stage(karnak);
    check(stage.objective && stage.objective->map == 250 && stage.objective->contacts[0] == 28,
          "The saved Karnak transfer retires the skipped Walse conversation and selects Cid's ship scene");
    if (!stage.objective) return;
    const auto targets = contacts(*stage.objective, 1);
    check(targets.size() == 1, "The active Karnak objective binds its exact scripted contact");
    if (targets.empty()) return;

    const auto& target = targets.front();
    auto state = progress_at({}, 1);
    std::copy(karnak.begin(), karnak.end(), state.scenario.begin());
    state.scenario[990] = state.scenario[991] = 1;
    const auto land = exdeath_routes::route(1, {1,84,78}, state, target.goal, target.kind);
    check(land.path.success && land.path.next_map_id == 250 && land.path.step_count == 1 &&
          land.path.description.starts_with(L"1 South") &&
          !land.path.walk_phases.empty() && !land.path.walk_phases.back().cells.empty() &&
          land.path.walk_phases.back().cells.back() == baked_route::Cell{1,84,79},
          "Storyline reaches the ship entrance one step south of the logged position");
    state.current_map_id = 250;
    state.current_area_id = 26;
    const auto deck = exdeath_routes::route(250, {1,13,17}, state, target.goal, target.kind);
    check(deck.path.success && !deck.path.walk_phases.empty() && !deck.path.walk_phases.back().cells.empty() &&
          deck.path.walk_phases.back().cells.back() == target.goal.cell,
          "From the ship's native arrival Storyline reaches Cid's scene on deck");
    std::printf("FFV Karnak resume: %d step(s) to map %d, then %d step(s) to the deck scene\n",
                land.path.step_count, land.path.next_map_id, deck.path.step_count);

    karnak[44] = 1;
    const auto onward = ff5_stage(karnak).objective;
    check(onward && onward->map == 271 && onward->contacts[0] == 1,
          "Completing the ship scene advances to Liquid Flame with the Walse conversation still skipped");

    karnak[45] = karnak[46] = karnak[47] = 1;
    const auto after_escape = ff5_stage(karnak).objective;
    check(after_escape && after_escape->map == 279 && after_escape->contacts[0] == 4,
          "Leaving Karnak selects Ifrit as the next Storyline objective");
    if (!after_escape) return;
    const auto approach = contacts(*after_escape, 1);
    check(approach.size() == 1 && approach.front().goal.map_id == 275 &&
          approach.front().goal.storyline && approach.front().kind == TargetKind::Spot,
          "The world route stages Ifrit at the first Library puzzle room");
    if (approach.size() != 1) return;

    std::copy(karnak.begin(), karnak.end(), state.scenario.begin());
    auto at = baked_route::Cell{1,87,76};
    int map = 1;
    for (int leg = 0; leg < 5 && map != 275; ++leg) {
        state.current_map_id = map;
        state.current_area_id = map == 1 ? 1 : 28;
        const auto result = exdeath_routes::route(map, at, state, approach.front().goal, approach.front().kind);
        const auto& receipt = result.pending.incoming_transition;
        if (!result.path.success || !receipt) {
            std::printf("Library Storyline route from map %d: %ls / %ls\n", map,
                result.path.reason.c_str(), result.path.error.c_str());
            check(false, "Every leg to Library B1 has a native arrival");
            break;
        }
        if (map == 1) {
            check(result.path.next_map_id == 272 && receipt->entry == baked_route::Cell{1,79,119},
                  "From the logged tile outside Karnak, follow the road to the actual Library entrance");
        }
        at = receipt->arrival;
        map = receipt->destination;
    }
    check(map == 275 && at == approach.front().goal.cell &&
          ff5_local_guide(after_escape->id, map) && !ff5_local_guide(after_escape->id, 272),
          "On the native B1 arrival Storyline switches to the existing shelf guidance");
    for (const int completed : {48, 49}) {
        karnak[completed] = 1;
        const auto next = ff5_stage(karnak).objective;
        check(next && ff5_local_guide(next->id, 281) && !ff5_local_guide(next->id, 1),
              "Byblos and Mid use Library guidance only after entering the puzzle floors");
    }
    karnak[50] = 1;
    const auto cid = ff5_stage(karnak).objective;
    check(cid && cid->map == 92 && !ff5_local_guide(cid->id, 281),
          "After Mid, Storyline returns to its ordinary route to Cid");
}

void verify_ff5_crescent_resume()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 56, 1);
    for (const int receipt : {417, 418, 419, 423, 424, 425, 426, 427}) receipts[receipt] = 1;

    auto state = progress_at({}, 123);
    const auto plan = [&](int map, baked_route::Cell start, int vehicle = 1,
                          std::optional<baked_route::Cell> parked = {}) {
        const auto objective = ff5_stage(receipts).objective;
        if (!objective) return exdeath_routes::Planned{};
        const auto targets = contacts(*objective, map);
        if (targets.size() != 1) return exdeath_routes::Planned{};
        state.current_map_id = map;
        state.current_area_id = map == 123 ? 31 : (map == 129 ? 32 : 1);
        std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
        const auto& target = targets.front();
        return exdeath_routes::route(map, start, state, target.goal, target.kind, false, vehicle,
                                     {}, {}, {}, parked, 5);
    };
    const auto approach = ff5_stage(receipts).objective;
    check(approach && approach->map == 129 && approach->contacts[0] == 96,
          "the sinking receipt selects the forest approach without visiting Lix");
    const auto town = plan(123, {1,24,43});
    check(town.path.success && town.path.next_map_id == 1 && town.pending.incoming_transition &&
          town.pending.incoming_transition->arrival.x == 216 && town.pending.incoming_transition->arrival.y == 202,
          "the post-sinking route leaves Crescent at the native world arrival");
    const auto world = plan(1, {1,216,202});
    check(world.path.success && world.path.next_map_id == 129 && world.pending.incoming_transition &&
          world.pending.incoming_transition->entry == baked_route::Cell{1,212,209},
          "walking from Crescent reaches the forest entrance on the same island");
    if (world.pending.incoming_transition) {
        const auto forest = plan(129, world.pending.incoming_transition->arrival);
        check(forest.path.success && !forest.path.next_map_id,
              "the forest arrival routes to the automated approach event");
    }

    receipts[415] = 1;
    const auto talk = ff5_stage(receipts).objective;
    check(talk && talk->map == 129 && talk->contacts[0] == 111 && plan(129, {1,17,24}).path.success,
          "the approach scene reveals a separate, reachable chocobo interaction");
    receipts[364] = 1;
    const auto library = ff5_stage(receipts).objective;
    const auto flight = plan(1, {1,212,209}, 5);
    if (!flight.path.success) std::printf("Crescent to Library: %ls / %ls\n",
        flight.path.reason.c_str(), flight.path.error.c_str());
    check(library && library->map == 1 && library->contacts[0] == 32 && flight.path.success,
          "the mounted return leads to the world entrance that triggers the Library scene");
    const auto board = plan(1, {1,216,202}, 1, baked_route::Cell{1,212,209});
    check(board.path.success && std::any_of(board.path.walk_phases.begin(), board.path.walk_phases.end(), [](const auto& phase) {
        return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard && phase.transportation_id == 5;
    }) && board.path.walk_phases.back().cells.back() == baked_route::Cell{1,79,119},
          "the return from Crescent uses the observed parked Black Chocobo and reaches the native Library entrance");

    receipts[58] = 1;
    receipts[415] = receipts[364] = 0;
    const auto onward = ff5_stage(receipts).objective;
    check(onward && onward->map == 286 && onward->contacts[0] == 65,
          "the Library scene advances to the Sandworm even if the forest was bypassed");
}

void verify_ff5_catapult_return()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 67, 1);
    receipts[369] = 1; // The owner's earlier hangar introduction ran sc_e_0369.
    const auto objective = ff5_stage(receipts).objective;
    check(objective && objective->map == 296 && objective->contacts[0] == 45,
          "after Gohn's destruction, the next story contact is Cid and Mid in the hangar");
    if (!objective) return;

    auto state = progress_at({}, 1);
    state.current_area_id = 1;
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.scenario[993] = state.scenario[994] = 1; // Terrain restored after the rise.
    const auto mounted = [&](const Objective& stage, int map, baked_route::Cell start, int vehicle,
                             int pad, baked_route::Cell end) {
        const auto targets = contacts(stage, map);
        const bool correct_pad = targets.size() == 1 && targets.front().goal.map_id == map &&
            targets.front().goal.entity_id == pad && targets.front().goal.cell == end &&
            targets.front().kind == TargetKind::Infer;
        check(correct_pad, "the world Storyline route selects the original aircraft-only landing pad");
        if (!correct_pad) return;
        state.current_map_id = map;
        const auto& target = targets.front();
        const auto started = std::chrono::steady_clock::now();
        const auto route = exdeath_routes::route(map,start,state,target.goal,target.kind,false,vehicle);
        const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
        const auto& path = route.path;
        check(path.success && !path.walk_phases.empty() && !path.walk_phases.back().cells.empty() &&
              path.walk_phases.back().cells.back() == end && path.walk_phases.back().manual_after &&
              path.walk_phases.back().action_after == L"land",
              "mounted Storyline directions end with the native manual landing");
        std::printf("Catapult return on world %d, vehicle %d: %d steps in %.3f ms, %ls / %ls\n",
                    map,vehicle,path.step_count,elapsed,path.error.c_str(),path.reason.c_str());
    };
    mounted(*objective,1,{1,62,158},6,163,{1,205,202});
    mounted(*objective,1,{1,62,158},11,163,{1,205,202});
    const auto pad = contacts(*objective, 1);
    if (!pad.empty()) {
        const auto resume = exdeath_routes::route(1,{1,58,196},state,pad.front().goal,pad.front().kind,
            false,1,{}, {}, {}, baked_route::Cell{1,57,196},6);
        const auto& phases = resume.path.walk_phases;
        const bool boards = resume.path.success && phases.size() >= 2 &&
              phases.back().vehicle_before == route_progress::VehicleAction::ConfirmBoard &&
              phases.back().transportation_id == 6 && phases.back().action_after == L"land";
        if (!boards)
            std::printf("Catapult return on foot: next map %d, %zu phases, %ls / %ls / %ls\n",
                        resume.path.next_map_id,phases.size(),resume.path.error.c_str(),
                        resume.path.reason.c_str(),resume.path.full_description.c_str());
        check(boards, "from the Jachol entrance the same route boards the observed parked airship before landing");
    }

    const auto inside = contacts(*objective, 296);
    check(inside.size() == 1 && inside.front().goal.map_id == 296 && inside.front().goal.entity_id == 45,
          "after native landing, the same objective points to the real conversation");
    if (inside.size() == 1) {
        state.current_map_id = 296;
        state.current_area_id = 33;
        const auto& hangar = *baked::submap_by_map_id(296);
        auto resolver = map_state::Resolver(state, fixture::records);
        const auto* arrival = baked_nav::point_in(hangar, 4, resolver);
        check(arrival != nullptr, "the landing script has its exact hangar arrival");
        if (!arrival) return;
        const baked_route::Cell cell{arrival->layer, arrival->tx, arrival->ty};
        const auto conversation = exdeath_routes::route(296,cell,state,inside.front().goal,inside.front().kind);
        if (!conversation.path.success)
            std::printf("Hangar arrival L%d (%d,%d) to L%d (%d,%d): %ls / %ls\n",
                cell.layer,cell.x,cell.y,inside.front().goal.cell.layer,inside.front().goal.cell.x,
                inside.front().goal.cell.y,conversation.path.error.c_str(),conversation.path.reason.c_str());
        check(conversation.path.success && !conversation.path.next_map_id,
              "Storyline continues to Cid and Mid from the native hangar arrival");
    }

    std::fill_n(receipts.begin(),75,1);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.current_map_id = state.current_area_id = 1;
    const auto first_landing = ff5_stage(receipts).objective;
    const auto land_goals = first_landing ? contacts(*first_landing,1) : std::vector<baked_nav::GuideTarget>{};
    check(first_landing && first_landing->label == L"Land the airship" && land_goals.size()==1 &&
          land_goals.front().goal.transportation_id==kFf5PostRonkaAirship,
          "the post-Ronka receipt selects the actual temporary aircraft before the Catapult note");
    if (land_goals.size()==1) {
        const auto& target = land_goals.front();
        const baked_route::Cell aboard{1,62,163};
        const auto started = std::chrono::steady_clock::now();
        const auto landing = exdeath_routes::route(1,aboard,state,target.goal,target.kind,false,kFf5PostRonkaAirship);
        const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
        const auto& phases = landing.path.walk_phases;
        check(landing.path.success && landing.path.next_map_id==0 && phases.size()==1 &&
              !phases.front().cells.empty() && phases.front().cells.front()==aboard && phases.front().manual_after &&
              phases.front().transportation_id==kFf5PostRonkaAirship && phases.front().action_after==L"land",
              "from the logged Gohn position the route performs flight and stops for the normal landing action");
        if (phases.size()==1 && !phases.front().cells.empty()) {
            const auto end = phases.front().cells.back();
            baked_route::Request projected;
            projected.submap = baked::submap_by_map_id(1);
            const auto& grid = baked::grids(*projected.submap);
            auto resolver = map_state::Resolver(state,fixture::records);
            baked_nav::apply_ff5_world_terrain(projected,&resolver);
            const auto* model = baked::transport(kFf5PostRonkaAirship);
            check(model && baked::group_lands(model->landing_group,baked_route::terrain_at(projected,grid,end.x,end.y)) &&
                  !grid.vehicle_pads.contains(end.y*grid.width+end.x),
                  "the chosen field cell permits an ordinary landing without using an aircraft-specific pad");
            std::printf("FFV post-Ronka airship: %d steps to (%d,%d), %.3f ms offline worker replay\n",
                        landing.path.step_count, end.x, end.y, elapsed);
        }
    }
    receipts[75] = state.scenario[75] = 1;
    if (const auto resumed_note = ff5_stage(receipts).objective) {
        check(resumed_note->contacts[0]==32 && resumed_note->map==293,
              "the landing scene receipt reveals Cid's note as the next objective");
        mounted(*resumed_note,1,{1,62,163},6,163,{1,205,202});
    } else check(false,"the landing scene must advance the first-world storyline");

    std::fill_n(receipts.begin(), 79, 1);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    // The real save has already seen the Walse meteorite and tower sinking.
    state.scenario[429] = state.scenario[990] = state.scenario[991] = 1;
    const auto karnak = ff5_stage(receipts).objective;
    const auto exterior = karnak ? contacts(*karnak, 1) : std::vector<baked_nav::GuideTarget>{};
    const auto leave_walse = karnak ? contacts(*karnak, 244) : std::vector<baked_nav::GuideTarget>{};
    const auto meet_cid = karnak ? contacts(*karnak, 249) : std::vector<baked_nav::GuideTarget>{};
    check(karnak && karnak->map == 249 && exterior.size() == 1 && leave_walse.size() == 1 && meet_cid.size() == 1,
          "after Walse the same objective follows the native exit, Karnak entrance and local Cid conversation");
    if (exterior.size() == 1 && leave_walse.size() == 1 && meet_cid.size() == 1) {
        using Cell = baked_route::Cell;
        const Cell walse_arrival{1,204,85}, karnak_entry{1,121,91};
        check(exterior.front().goal.map_id == 1 && exterior.front().goal.entity_id == 49 &&
              exterior.front().goal.cell == karnak_entry && exterior.front().kind == TargetKind::Infer,
              "the world leg targets the actual foot-only Karnak meteorite entry event");
        state.current_map_id = 244;
        state.current_area_id = 20;
        const auto exit = exdeath_routes::route(244,{1,12,9},state,leave_walse.front().goal,leave_walse.front().kind);
        check(exit.path.success && !exit.path.walk_phases.empty() &&
              exit.path.walk_phases.back().cells.back() == Cell{1,12,19},
              "the Walse exterior leads to its native world exit after Cid leaves");
        state.current_map_id = state.current_area_id = 1;
        const auto started = std::chrono::steady_clock::now();
        const auto airborne = exdeath_routes::route(1,walse_arrival,state,exterior.front().goal,exterior.front().kind,false,6);
        const auto flight_ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
        if (!airborne.path.success)
            std::printf("Karnak exterior route: %ls / %ls\n",airborne.path.error.c_str(),airborne.path.reason.c_str());
        check(airborne.path.success && airborne.path.walk_phases.size() >= 2 &&
              airborne.path.walk_phases.back().cells.back() == karnak_entry,
              "the world leg flies from Walse, lands and walks to the exact native Karnak event");
        const auto board_started = std::chrono::steady_clock::now();
        const auto foot = exdeath_routes::route(1,walse_arrival,state,exterior.front().goal,exterior.front().kind,
            false,1,{}, {}, {}, walse_arrival,6);
        const auto board_ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-board_started).count();
        std::printf("FFV Walse to Karnak: %d steps from flight in %.3f ms, from parked aircraft in %.3f ms\n",
                    airborne.path.step_count, flight_ms, board_ms);
        const auto& phases = foot.path.walk_phases;
        const auto action = std::find_if(phases.begin(), phases.end(), [](const auto& phase) {
            return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard;
        });
        check(foot.path.success && action != phases.end() && action->action_cell == walse_arrival &&
              action->vehicle_direction == -1 && action->transportation_id == 6,
              "a same-cell parked airship is boarded by Confirm before flight without stepping away");
        const Cell sailing_airship{1,204,82}, drake_cell{1,205,86};
        const auto drake = exdeath_routes::route(1, walse_arrival, state, exterior.front().goal,
            exterior.front().kind, false, 1, {}, {}, {}, drake_cell, 4);
        check(!drake.path.success, "the Wind Drake alone cannot reach the Karnak entrance from the observed Walse shore");

        using namespace baked_nav;
        const auto& world_objects = baked::grids(*baked::submap_by_map_id(1)).objects;
        const auto walse_contact = std::find_if(world_objects.begin(), world_objects.end(), [](const auto& object) {
            return object.type == baked::ObjType::Event && object.entity_id() == 48 && object.tx == 204 && object.ty == 84;
        });
        check(walse_contact != world_objects.end(), "the later Walse entrance uses its actual foot-only native event");
        const auto observe_walse = [&](RouteSnapshot& snapshot) {
            if (walse_contact == world_objects.end()) return;
            NativeObstacle event;
            event.type = int(baked::ObjType::Event);
            event.cell = {1,204,84};
            event.id = 48;
            event.raw_name = baked::object_identifier(*walse_contact);
            event.trigger = event.enabled = event.applies = event.transportation_restricted = true;
            event.transportation_ids = baked_route::transportation_bit(1);
            snapshot.obstacles.push_back(std::move(event));
        };
        const auto replay = [&](MapGoal goal, TargetKind kind, bool aboard, int ship = 14) {
            RouteSnapshot snapshot(map_state::Resolver(state, fixture::records));
            snapshot.map_id = 1;
            snapshot.submap = baked::submap_by_map_id(1);
            snapshot.layer = 1;
            snapshot.position = world_of_cell(*snapshot.submap, aboard ? sailing_airship : walse_arrival);
            snapshot.vehicle = {true, aboard ? ship : 1, aboard ? 2 : 1, {}};
            snapshot.locale = L"en";
            snapshot.kind = kind;
            snapshot.goal = std::move(goal);
            snapshot.vehicles.push_back({nullptr, 7, 4, {}, world_of_cell(*snapshot.submap, drake_cell)});
            if (!aboard) snapshot.vehicles.push_back({nullptr, 2, ship, {}, world_of_cell(*snapshot.submap, sailing_airship)});
            snapshot.vehicle_names[14] = L"Airship in sailing mode";
            observe_walse(snapshot);
            return plan_snapshot(snapshot);
        };
        const auto takes_off = [&](const Planned& route) {
            return route.path.success && std::any_of(route.path.walk_phases.begin(), route.path.walk_phases.end(), [&](const auto& phase) {
                return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard &&
                       phase.transportation_id == 6 && phase.action_cell == sailing_airship;
            });
        };
        baked_route::reset_work_profile();
        const auto start_sailing = std::chrono::steady_clock::now();
        const auto story_foot = replay(exterior.front().goal, TargetKind::Infer, false);
        const auto sailing_ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start_sailing).count();
        const auto search_work = baked_route::work_profile();
        const auto story_sailing = replay(exterior.front().goal, TargetKind::Infer, true);
        const auto& ship_phases = story_foot.path.walk_phases;
        check(takes_off(story_foot) && ship_phases.size() == 4 &&
              ship_phases[1].vehicle_before == route_progress::VehicleAction::WalkOn && ship_phases[1].transportation_id == 14 &&
              ship_phases.back().vehicle_before == route_progress::VehicleAction::ConfirmLand &&
              ship_phases.back().cells.back() == karnak_entry,
              "Walse Storyline reaches the shore, boards the sailing airship, takes off and lands for the native foot event");
        check(!ship_phases.empty() && std::find(ship_phases.front().cells.begin(), ship_phases.front().cells.end(),
              Cell{1,204,84}) == ship_phases.front().cells.end(),
              "the boarding approach avoids re-entering the Walse Meteorite");
        check(takes_off(story_sailing) && story_sailing.path.walk_phases.front().action_before == L"take off" &&
              story_sailing.path.walk_phases.back().cells.back() == karnak_entry,
              "Walse Storyline starts with native takeoff when already aboard");
        std::printf("FFV Walse sailing airship: %d steps, %.3f ms / %ls\n", story_foot.path.step_count, sailing_ms,
                    story_foot.path.success ? story_foot.path.description.c_str() : story_foot.path.reason.c_str());
        std::printf("  %d searches in %.3f ms, %d floods in %.3f ms\n",
                    search_work.find_calls, search_work.find_ms, search_work.flood_calls, search_work.flood_ms);

        MapGoal hangar; hangar.map_id = 1; hangar.cell = {1,205,202};
        hangar.entity_id = 163;
        const auto event = replay(hangar, TargetKind::Infer, false);
        check(takes_off(event) && event.path.walk_phases.back().cells.back() == hangar.cell &&
              event.path.walk_phases.back().manual_after,
              "the ordinary Events route takes off and approaches the native Catapult pad aboard");
        const auto* world = baked::submap_by_map_id(1);
        const auto& objects = baked::grids(*world).objects;
        const auto tule = std::find_if(objects.begin(), objects.end(), [](const auto& object) {
            return object.type == baked::ObjType::GotoMap && object.entity_id() == 9 && object.a == 30;
        });
        check(tule != objects.end(), "the native Tule map exit exists");
        if (tule != objects.end()) {
            MapGoal town; town.map_id = 1; town.cell = {1,tule->tx,tule->ty};
            town.entity_id = tule->entity_id();
            const auto mapped = replay(town, TargetKind::Transition, false);
            check(takes_off(mapped) && mapped.path.walk_phases.back().cells.back() == town.cell,
                  "an ordinary Map Exit uses the same takeoff and lands to walk into its native entrance");
            state.scenario[74] = 0;
            const auto ronka_form = replay(town, TargetKind::Transition, true, 15);
            state.scenario[74] = 1;
            check(ronka_form.path.success && ronka_form.path.walk_phases.front().transportation_id == kFf5RonkaAirship &&
                  std::any_of(ronka_form.path.walk_phases.begin(), ronka_form.path.walk_phases.end(), [](const auto& phase) {
                      return phase.manual_after && phase.action_after == L"land";
                  }),
                  "the Ronka sailing form raises the upgraded aircraft and hands the landing choice to the player");
        }
        MapGoal ship; ship.map_id = 1; ship.cell = sailing_airship; ship.transportation_id = 14;
        const auto selected_ship = replay(ship, TargetKind::Spot, false);
        check(selected_ship.path.success && !takes_off(selected_ship) && selected_ship.path.walk_phases.size() == 2 &&
              selected_ship.path.walk_phases.back().vehicle_before == route_progress::VehicleAction::WalkOn,
              "direct vehicle selection still stops after boarding the sailing form");
        check(!takes_off(replay(exterior.front().goal, TargetKind::Infer, false, 2)) &&
              !takes_off(replay(exterior.front().goal, TargetKind::Infer, true, 15)),
              "the regular ship and a sailing form mismatched to the current story cannot take off");
        ExitSnapshot browsing(true, map_state::Resolver(state, fixture::records));
        auto& browse_state = browsing.route;
        browse_state.map_id = 1;
        browse_state.submap = world;
        browse_state.layer = 1;
        browse_state.position = world_of_cell(*world, walse_arrival);
        browse_state.vehicle = {true, 1, 1, {}};
        browse_state.vehicles.push_back({nullptr, 2, 14, {}, world_of_cell(*world, sailing_airship)});
        observe_walse(browse_state);
        const auto distances = exit_distances(browsing, {
            {world_of_cell(*world, karnak_entry), 1, 249, karnak_entry, TargetKind::Infer},
            {world_of_cell(*world, hangar.cell), 1, 296, hangar.cell, TargetKind::Infer}
        }, {});
        check(distances.size() == 2 && distances[0] > 0 && distances[1] > 0,
              "with vehicles browsing counts both the foot-only event and the airborne pad via the sailing airship");
        state.current_map_id = 249;
        state.current_area_id = 22;
        const auto arrived = exdeath_routes::route(249,{1,12,18},state,meet_cid.front().goal,meet_cid.front().kind);
        check(meet_cid.front().goal.entity_id == 5 && arrived.path.success && !arrived.path.next_map_id,
              "after entering Karnak, the local route leads to Cid on that floor");
    }

    for (int receipt : {70,76}) {
        receipts.fill(0);
        std::fill_n(receipts.begin(), receipt, 1);
        const auto returning = ff5_stage(receipts).objective;
        const auto targets = returning ? contacts(*returning, 1) : std::vector<baked_nav::GuideTarget>{};
        check(targets.size() == 1 && targets.front().goal.entity_id == 163,
              "later first-world returns use the same verified Catapult pad");
    }

    receipts.fill(0);
    std::fill_n(receipts.begin(), 146, 1);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.current_area_id = 1;
    const auto upgrade = ff5_stage(receipts).objective;
    check(upgrade && upgrade->map == 292 && upgrade->contacts[0] == 12,
          "the merged-world upgrade keeps its actual interior contact");
    if (upgrade) {
        mounted(*upgrade,19,{1,205,200},7,122,{1,206,200});
        mounted(*upgrade,19,{1,207,200},19,122,{1,206,200});
    }
    {
        using namespace baked_nav;
        const auto* merged = baked::submap_by_map_id(19);
        const auto& grid = baked::grids(*merged);
        const auto* ship = baked::transport(kFf5DivingSailingAirship);
        const auto* air = baked::transport(ff5_sailing_airship_flight(ship->id));
        const baked_route::Cell merged_hangar{1,206,200};
        std::optional<baked_route::Cell> water;
        for (int y = 195; y <= 205 && !water; ++y)
            for (int x = 201; x <= 211 && !water; ++x)
                if (baked::vehicle_open(grid, ship->group, x, y) && baked::vehicle_open(grid, air->group, x, y) &&
                    baked::group_crosses(ship->group, baked::attribute(grid, x, y)) &&
                    baked::group_crosses(air->group, baked::attribute(grid, x, y)))
                    water = baked_route::Cell{1,x,y};
        check(water.has_value(), "the upgraded merged-world airship has actual navigable water beside the Catapult");
        if (water && upgrade) {
            state.scenario[146] = 1;
            state.current_map_id = 19;
            RouteSnapshot snapshot(map_state::Resolver(state, fixture::records));
            snapshot.map_id = 19;
            snapshot.submap = merged;
            snapshot.layer = 1;
            snapshot.position = world_of_cell(*merged, *water);
            snapshot.vehicle = {true, ship->id, ship->type, {}};
            const auto targets = contacts(*upgrade, 19);
            check(targets.size() == 1, "the merged-world test uses the native Catapult event");
            if (targets.size() != 1) return;
            snapshot.goal = targets.front().goal;
            snapshot.kind = targets.front().kind;
            const auto flight = plan_snapshot(snapshot);
            std::printf("FFV merged sailing menu from (%d,%d): %zu phases, %ls / %ls / %ls\n",
                        water->x, water->y, flight.path.walk_phases.size(), flight.path.description.c_str(),
                        flight.path.error.c_str(), flight.path.reason.c_str());
            check(flight.path.success && flight.path.walk_phases.size() == 2 &&
                  flight.path.walk_phases.front().manual_after &&
                  flight.path.walk_phases.front().action_after == L"take off" &&
                  flight.path.walk_phases.back().movement_transportation_id == air->id &&
                  flight.path.walk_phases.back().cells.back() == merged_hangar,
                  "the merged-world takeoff pauses for the native menu and continues to the airship-only Catapult pad");
        }
    }
}

void verify_ff5_meteorite_departure()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 83, 1);
    receipts[198] = 1; // The native briefing enables the world warp.
    const auto objective = ff5_stage(receipts).objective;
    check(objective && objective->map == 1 && objective->contacts[0] == 138,
          "finishing the meteorite briefing advances to the native warp point");
    if (!objective) return;
    using Cell = baked_route::Cell;
    auto state = progress_at({}, 307);
    std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
    state.scenario[990] = state.scenario[991] = state.scenario[992] = 1;
    state.scenario[993] = state.scenario[994] = state.scenario[995] = 1;
    state.scenario[996] = 1; // The briefing enables the native warp tile's terrain.
    state.current_area_id = 35;
    const auto exterior = contacts(*objective, 307);
    const auto deeper = contacts(*objective, 308);
    check(exterior.size() == 1 && exterior.front().goal.map_id == 307 && exterior.front().goal.entity_id == 1 &&
          exterior.front().kind == TargetKind::Transition && deeper.size() == 1 && deeper.front().goal.map_id == 307,
          "after the Gohn boss, Storyline selects the world exit from either Gohn layer");
    if (!exterior.empty()) {
        const auto& target = exterior.front();
        const auto exit = exdeath_routes::route(307, {1,12,12}, state, target.goal, target.kind);
        check(exit.path.success && !exit.path.walk_phases.empty() &&
              exit.path.walk_phases.back().cells.back() == Cell{1,12,19},
              "the logged post-briefing position reaches the southern World Map exit");
        if (!deeper.empty()) {
            state.current_map_id = 308;
            const auto interior = exdeath_routes::route(308, {1,12,16}, state, target.goal, target.kind);
            check(interior.path.success && interior.path.next_map_id == 307,
                  "from the first interior, travel out through the meteorite exterior");
        }
    }
    for (const auto [map, id] : {std::pair{244,2}, std::pair{249,1}}) {
        const auto target = contacts(*objective, map);
        check(target.size() == 1 && target.front().goal.map_id == map && target.front().goal.entity_id == id &&
              target.front().kind == TargetKind::Transition,
              "the other two meteorites also select their own world exit if the final briefing ran there");
    }
    const auto world = contacts(*objective, 1);
    check(world.size() == 1 && world.front().goal.entity_id == 138 && world.front().goal.cell == Cell{1,146,115} &&
          world.front().kind == TargetKind::Infer,
          "on the world map the guide targets the actual foot-only event");
    if (world.empty()) return;
    state.current_map_id = state.current_area_id = 1;
    const auto& warp = world.front();
    const auto* surface = baked::submap_by_map_id(1);
    auto resolver = map_state::Resolver(state, fixture::records);
    const auto* arrival = baked_nav::point_in(*surface, 24, resolver);
    check(arrival != nullptr, "the native Gohn exit returns at its actual World Map arrival");
    if (!arrival) return;
    const Cell gohn_exit{1,arrival->tx,arrival->ty}, parked_airship{1,62,158};
    const auto route = exdeath_routes::route(1, gohn_exit, state, warp.goal, warp.kind,
                                             false, 1, {}, {}, {}, parked_airship, 6);
    if (!route.path.success)
        std::printf("Gohn departure world: %ls / %ls\n", route.path.error.c_str(), route.path.reason.c_str());
    check(route.path.success && std::any_of(route.path.walk_phases.begin(), route.path.walk_phases.end(), [](const auto& phase) {
        return phase.vehicle_before == route_progress::VehicleAction::ConfirmBoard && phase.transportation_id == 6;
    }) && route.path.walk_phases.back().movement_transportation_id == 0 &&
          route.path.walk_phases.back().cells.back() == warp.goal.cell,
          "the party boards the observed airship after leaving Gohn, lands, and enters the world warp on foot");
    for (const Cell aboard : {parked_airship, Cell{1,147,115}, warp.goal.cell}) {
        const auto flight = exdeath_routes::route(1, aboard, state, warp.goal, warp.kind, false, 6);
        check(flight.path.success && flight.path.walk_phases.size() >= 2 &&
              flight.path.walk_phases.back().vehicle_before == route_progress::VehicleAction::ConfirmLand &&
              flight.path.walk_phases.back().action_cell != warp.goal.cell &&
              flight.path.walk_phases.back().movement_transportation_id == 0 &&
              flight.path.walk_phases.back().cells.size() >= 2 &&
              flight.path.walk_phases.back().cells.back() == warp.goal.cell,
              "fresh directions aboard, including directly above the warp, land separately and walk onto Event138");
    }
    const auto foot = exdeath_routes::route(1, {1,145,115}, state, warp.goal, warp.kind);
    std::printf("Gohn warp on foot: %d steps, %ls / %ls\n",
                foot.path.step_count, foot.path.description.c_str(), foot.path.error.c_str());
    check(foot.path.success && foot.path.step_count == 1 && !foot.path.walk_phases.empty() &&
          foot.path.walk_phases.front().cells.front() == Cell{1,145,115} &&
          foot.path.walk_phases.back().cells.back() == warp.goal.cell &&
          foot.path.description.starts_with(L"1 East"),
          "the logged successful landing west of the trigger has a one-step walking approach");
}

void verify_ff5_ronka_assault()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 72, 1);
    receipts[369] = 1;
    auto state = progress_at({}, 299);
    state.current_area_id = 34;
    constexpr baked_route::Cell arrival{2,16,22};
    constexpr std::array launchers{
        baked_route::Cell{2,10,12}, baked_route::Cell{2,11,12},
        baked_route::Cell{2,21,12}, baked_route::Cell{2,22,12}
    };
    const auto route_from = [&](const Objective& objective, baked_route::Cell from,
                                int contact, baked_route::Cell destination) {
        const auto targets = contacts(objective, 299);
        const bool exact = targets.size() == 1 && targets.front().goal.entity_id == contact &&
                           targets.front().goal.cell == destination && targets.front().kind == TargetKind::Infer;
        check(exact, "Ronka Storyline selects the active step contact");
        if (!exact) return;
        std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
        const auto& target = targets.front();
        const auto result = exdeath_routes::route(299, from, state, target.goal, target.kind, false, 12);
        check(result.path.success && result.path.next_map_id == 0 && result.path.step_count > 0,
              "Ronka native approach reaches the selected fight while aboard the fortress airship");
        if (!result.path.success)
            std::printf("Ronka event %d: %ls / %ls\n", contact, result.path.error.c_str(), result.path.reason.c_str());
    };

    auto origin = arrival;
    for (int i = 0; i < 4; ++i) {
        const auto target = ff5_stage(receipts).objective;
        check(target && target->label == L"Defeat the Ronka launchers",
              "a remaining launcher takes priority before the cannon appears");
        if (target) route_from(*target, origin, 75+i, launchers[i]);
        receipts[268+i] = 1;
        origin = launchers[i];
    }
    check(!ff5_stage(receipts).objective, "the cannon cannot route during its reveal");
    receipts[272] = 1;
    const auto cannon = ff5_stage(receipts).objective;
    check(cannon && cannon->label == L"Defeat the Soul Cannon",
          "the native reveal advances Storyline to the Soul Cannon");
    if (cannon) {
        route_from(*cannon, {2,16,16}, 79, {2,16,14});
        check(ff5_ronka_ascent(cannon->id, 1) && !ff5_ronka_ascent(cannon->id, 299),
              "the same cannon receipt needs manual ascent only on the first world map");
        const auto parked = contacts(*cannon, 1);
        const bool has_airship = parked.size() == 1 && parked.front().goal.map_id == 1 &&
            parked.front().goal.transportation_id == 11 && parked.front().instruction == L"Board the airship.";
        check(has_airship, "the returned player's Storyline binds the upgraded airship by native ID");
        if (has_airship) {
            std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
            state.current_map_id = state.current_area_id = 1;
            state.scenario[993] = state.scenario[994] = 1;
            constexpr baked_route::Cell at_lix{1,174,47}, active_airship{1,177,44};
            const auto& target = parked.front();
            const auto started = std::chrono::steady_clock::now();
            const auto plan = exdeath_routes::route(1, at_lix, state, target.goal, target.kind,
                                                    false, 1, {}, {}, active_airship);
            const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
            check(plan.path.success && plan.path.step_count == 6 && !plan.path.walk_phases.empty() &&
                  plan.path.walk_phases.back().cells.back() == active_airship,
                  "the logged return at Lix routes to the exact parked Ronka-capable ship");
            const auto missing = exdeath_routes::route(1, at_lix, state, target.goal, target.kind,
                                                       false, 1, {}, {}, {}, active_airship, 6);
            check(!missing.path.success, "an ordinary airship cannot stand in for the upgraded model");
            std::printf("Ronka return from Lix: %d steps, %.3f ms offline worker replay\n", plan.path.step_count, elapsed);
            state.current_map_id = 299;
            state.current_area_id = 34;
        }
    }

    receipts[72] = 1;
    const auto ruins = ff5_stage(receipts).objective;
    check(ruins && ruins->map == 305, "after the Soul Cannon, Storyline advances to King Tycoon");
    check(ruins && ff5_ronka_ascent(ruins->id, 1) && !ff5_ronka_ascent(ruins->id, 633),
          "after leaving a cleared exterior, ascent still resumes the interior objective");
    if (ruins) {
        route_from(*ruins, {2,16,14}, 80, {2,16,12});
        const auto inside = contacts(*ruins, 633);
        check(inside.size() == 1 && inside.front().goal.map_id == 647,
              "after the entrance transfers from map 299, Storyline uses the connected King Tycoon room");
        if (inside.size() == 1) {
            std::copy(receipts.begin(), receipts.end(), state.scenario.begin());
            const auto& target = inside.front();
            state.current_map_id = 633;
            const auto entrance = exdeath_routes::route(633, {1,13,4}, state, target.goal, target.kind);
            const bool entrance_ok = entrance.path.success && entrance.path.next_map_id == 300 &&
                                     entrance.path.step_count == 18 && entrance.active &&
                                     entrance.active->key_approach && entrance.pending.incoming_transition;
            check(entrance_ok, "the logged gangway arrival uses the native first stair toward the switch");
            if (!entrance_ok)
                std::printf("  Ronka entrance: map %d, %d steps, %ls / %ls\n", entrance.path.next_map_id,
                            entrance.path.step_count, entrance.path.error.c_str(), entrance.path.reason.c_str());
            // The switch face is at y31 and the walkable approach is from the south.
            constexpr baked_route::Cell south_of_switch{1,25,33}, switch_face{1,25,32};
            for (const auto [level_four, king_floor] : {std::pair{304,305}, std::pair{646,647}}) {
                const auto lower = contacts(*ruins, level_four);
                const size_t expected = level_four == 304 ? 2u : 1u;
                check(lower.size() == expected && lower.front().goal.map_id == king_floor &&
                      (expected == 1 || lower.back().goal.map_id == 647),
                      "each Level 4 copy gives first priority to its own King and retains the alternate if needed");
                if (lower.empty()) continue;
                const auto& king_target = lower.front();
                state.current_map_id = level_four;
                const auto at_switch = exdeath_routes::route(level_four, south_of_switch, state,
                                                            king_target.goal, king_target.kind);
                const auto& switch_phases = at_switch.path.walk_phases;
                const bool has_face = !switch_phases.empty() && !switch_phases.back().cells.empty();
                const bool switch_ok = at_switch.path.success && !at_switch.path.next_map_id && has_face &&
                                       switch_phases.back().cells.back() == switch_face &&
                                       switch_phases.back().manual_after &&
                                       switch_phases.back().action_after == L"Examine the switch";
                check(switch_ok, "the closed Level 4 door offers its own switch and preserves the manual action");
                if (!switch_ok) {
                    const auto end = has_face ? switch_phases.back().cells.back() : baked_route::Cell{};
                    std::printf("  Ronka Level 4 %d: map %d, end %d,%d,%d, %ls / %ls\n", level_four,
                                at_switch.path.next_map_id, end.layer, end.x, end.y,
                                at_switch.path.error.c_str(), at_switch.path.reason.c_str());
                }
                constexpr int hidden[]{58,78};
                if (level_four == 646) state.scenario[438] = 1;
                const auto open = exdeath_routes::route(level_four, south_of_switch, state,
                                                       king_target.goal, king_target.kind,
                                                       false, 1, {}, {}, {}, {}, 4, hidden);
                check(open.path.success && open.path.next_map_id == king_floor && open.active &&
                      !open.active->key_approach,
                      "after the switch hides the native blockers, Storyline uses the last stair");
                state.current_map_id = king_floor;
                const auto& final_room = *baked::submap_by_map_id(king_floor);
                auto resolver = map_state::Resolver(state, fixture::records);
                const auto* lower_arrival = baked_nav::point_in(final_room, 11, resolver);
                check(lower_arrival != nullptr, "the last stair has an installed arrival at King Tycoon's floor");
                if (lower_arrival) {
                    const baked_route::Cell from{lower_arrival->layer, lower_arrival->tx, lower_arrival->ty};
                    const auto king = exdeath_routes::route(king_floor, from, state,
                                                           king_target.goal, king_target.kind);
                    check(king.path.success && !king.path.next_map_id && !king.path.required_trap,
                          "from the stair arrival, Storyline reaches King Tycoon without taking the return event");
                }
            }
            state.scenario[438] = 0;
            state.current_map_id = 299;
        }
    }

    receipts[72] = receipts[272] = receipts[269] = 0;
    if (const auto remaining = ff5_stage(receipts).objective) {
        check(ff5_ronka_ascent(remaining->id, 1), "an unfinished launcher also resumes through ascent");
        route_from(*remaining, arrival, 76, launchers[1]);
    } else check(false, "a single remaining launcher may be defeated in any order");
    receipts[269] = {};
    check(!ff5_stage(receipts).objective, "an unread launcher receipt cannot claim the fight is available");
    receipts[72] = 1;
    check(ff5_stage(receipts).objective && ff5_stage(receipts).objective->map == 305,
          "a save already past the cannon does not need obsolete launcher receipts");
}

void verify_ff5_ronka_floor_routes()
{
    using baked_route::Cell;
    constexpr int level_four = 304, level_five = 305;
    constexpr Cell before_stair{1,25,11}, after_stair{1,23,2}, legal_return{1,31,14};
    auto state = exdeath_routes::flags(level_four,0,0);
    state.current_area_id = 34;
    state.scenario[71] = state.scenario[72] = 1;
    const auto& floor = baked::grids(*baked::submap_by_map_id(level_four));
    const auto goal_for = [&](int id,baked::ObjType type,Cell at) {
        const auto* object = baked_nav::baked_by_entity_id(floor,id,type,at);
        check(object != nullptr, "Ronka route uses the real Level 4 destination");
        baked_nav::MapGoal goal{level_four,at,type != baked::ObjType::SavePoint,{},0,id,
                               object ? baked::object_identifier(*object) : std::wstring{}};
        goal.object_type = static_cast<int>(type);
        return goal;
    };
    const auto walk_stairs = [&](int map,Cell at,const baked_nav::MapGoal& goal,TargetKind kind) {
        std::vector<std::pair<int,Cell>> arrivals;
        for (int leg = 0; leg < 16; ++leg) {
            const auto arrival_key = std::pair{map,at};
            if (std::find(arrivals.begin(),arrivals.end(),arrival_key) != arrivals.end()) break;
            arrivals.push_back(arrival_key);
            state.current_map_id = map;
            auto route = exdeath_routes::route(map,at,state,goal,kind);
            const auto& phases = route.path.walk_phases;
            const Cell end = phases.empty() || phases.back().cells.empty() ? Cell{} : phases.back().cells.back();
            if (goal.storyline)
                std::printf("Ronka King leg %d: %d %d,%d to %d,%d / %d, success %d, trap %d, switch %d, %ls\n",
                            leg+1,map,at.x,at.y,end.x,end.y,route.path.next_map_id,route.path.success,
                            route.path.required_trap,route.active && route.active->key_approach,route.path.reason.c_str());
            if (!route.path.success || !route.path.next_map_id) return route;
            if (route.path.required_trap || phases.empty() || phases.back().cells.empty()) break;
            const auto& room = *baked::submap_by_map_id(map);
            const auto& objects = baked::grids(room).objects;
            const auto stair = std::find_if(objects.begin(),objects.end(),[&](const auto& object) {
                return object.type == baked::ObjType::GotoMap && object.a == route.path.next_map_id &&
                       object.layer == end.layer && object.contains(end.x,end.y);
            });
            if (stair == objects.end()) break;
            auto resolver = map_state::Resolver(state,fixture::records);
            const auto& next = *baked::submap_by_map_id(stair->a);
            const auto* arrival = baked_nav::point_in(next,stair->b,resolver);
            if (!arrival) break;
            map = stair->a;
            at = {arrival->layer,arrival->tx,arrival->ty};
        }
        return exdeath_routes::Planned{};
    };
    const auto save = goal_for(57,baked::ObjType::SavePoint,{1,13,20});
    const auto first = exdeath_routes::route(level_four,before_stair,state,save,TargetKind::Spot);
    check(first.path.success && first.path.next_map_id == level_five && first.path.step_count == 1,
          "the logged Level 4 save route still descends by the real one-step stair");

    state.current_map_id = level_five;
    const auto started = std::chrono::steady_clock::now();
    const auto continuation = exdeath_routes::route(level_five,after_stair,state,save,TargetKind::Spot);
    const auto elapsed = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-started).count();
    const auto& phases = continuation.path.walk_phases;
    check(continuation.path.success && continuation.path.next_map_id == level_four &&
          !phases.empty() && !phases.back().cells.empty() && phases.back().cells.back() == legal_return &&
          !continuation.path.required_trap,
          "from the real Level 5 arrival the save route uses the legal stair face");
    std::printf("Ronka save continuation from 305: %d steps to %d, %.3f ms offline worker replay\n",
                continuation.path.step_count, continuation.path.next_map_id, elapsed);
    const auto saved = walk_stairs(level_five,after_stair,save,TargetKind::Spot);
    check(saved.path.success && saved.active && saved.active->map_id == level_four &&
          !saved.path.walk_phases.empty() && !saved.path.walk_phases.back().cells.empty() &&
          saved.path.walk_phases.back().cells.back() == save.cell,
          "the full route continues across each native stair and arrives on the real save point");

    constexpr std::pair<int,Cell> chests[]{{46,{1,41,23}}, {47,{1,42,22}}, {48,{1,43,21}},
                                          {49,{1,44,22}}, {50,{1,45,23}}};
    for (const auto& [id,at] : chests) {
        const auto chest = goal_for(id,baked::ObjType::TreasureBox,at);
        state.current_map_id = level_five;
        const auto route = exdeath_routes::route(level_five,after_stair,state,chest,TargetKind::Interact);
        const auto& legs = route.path.walk_phases;
        check(route.path.success && route.path.next_map_id == level_four && !legs.empty() &&
              !legs.back().cells.empty() && legs.back().cells.back() == legal_return &&
              !route.path.required_trap,
              "the Level 4 treasure pocket uses the same legal connecting stair");
    }
    const auto chest = goal_for(chests[0].first,baked::ObjType::TreasureBox,chests[0].second);
    const auto opened = walk_stairs(level_five,after_stair,chest,TargetKind::Interact);
    check(opened.path.success && opened.active && opened.active->map_id == level_four,
          "the full route reaches a treasure in the Level 4 pocket");

    Ff5Receipts cleared;
    cleared.fill(0);
    std::fill_n(cleared.begin(),73,1);
    cleared[369] = 1;
    const auto ruins = ff5_stage(cleared).objective;
    const auto upper_targets = ruins ? contacts(*ruins,633) : std::vector<baked_nav::GuideTarget>{};
    check(upper_targets.size() == 1 && upper_targets.front().goal.map_id == 647,
          "the upper staircase network selects the connected King room");
    if (upper_targets.size() == 1) {
        const auto& target = upper_targets.front();
        const auto switch_route = walk_stairs(633,{1,13,4},target.goal,target.kind);
        const auto& steps = switch_route.path.walk_phases;
        check(switch_route.path.success && switch_route.active && switch_route.active->map_id == 646 &&
              !steps.empty() && steps.back().manual_after && steps.back().action_after == L"Examine the switch",
              "the complete gangway itinerary reaches the actual switch through its native stair");
    }

    state.scenario[73] = state.scenario[438] = 1;
    cleared[73] = 1;
    const auto crystal = ff5_stage(cleared).objective;
    const auto contacts_after_guardian = crystal ? contacts(*crystal,647) : std::vector<baked_nav::GuideTarget>{};
    check(contacts_after_guardian.size()==1 && contacts_after_guardian.front().goal.map_id==647 &&
          contacts_after_guardian.front().goal.cell==ronka_routes::kCrystalContact,
          "Storyline explicitly selects the last crystal contact after the guardian");
    if (!contacts_after_guardian.empty()) {
        const auto& target = contacts_after_guardian.front();
        const auto plan = exdeath_routes::route(647,{1,23,15},state,target.goal,target.kind);
        check(plan.path.success && !plan.path.walk_phases.empty() && !plan.path.walk_phases.back().cells.empty() &&
              plan.path.walk_phases.back().cells.back()==ronka_routes::kCrystalContact,
              "the intentional crystal route can still step onto the native trigger");
    }
    const auto after_reload = crystal ? contacts(*crystal,304) : std::vector<baked_nav::GuideTarget>{};
    check(after_reload.size()==1, "the same crystal objective can reach either connected contact");
    if (!after_reload.empty()) {
        const auto& target = after_reload.front();
        state.scenario[438] = 0;
        state.current_map_id = 304;
        const auto replay_started = std::chrono::steady_clock::now();
        const auto save_route = exdeath_routes::route(304,{1,13,20},state,target.goal,target.kind);
        const auto replay_ms = std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-replay_started).count();
        std::printf("Ronka post-guardian save point: %d steps to %d, %.3f ms offline replay\n",
                    save_route.path.step_count, save_route.path.next_map_id, replay_ms);
        check(save_route.path.success && save_route.path.next_map_id==305 && save_route.path.step_count==9 &&
              save_route.active && save_route.active->key_approach && save_route.pending.valid &&
              save_route.pending.goal.entity_id==ronka_routes::kCrystalEntrance,
              "post-guardian Storyline from the logged save point guides to the connected switch");
        state.current_map_id = 646;
        const auto approach = exdeath_routes::route(646,{1,10,13},state,target.goal,target.kind);
        check(approach.path.success && approach.active && approach.active->key_approach &&
              !approach.path.walk_phases.empty() && approach.path.walk_phases.back().arrival_interaction &&
              approach.path.walk_phases.back().arrival_interaction->entity_id==58,
              "the resumed route faces the real switch and leaves its native interaction available");
        state.scenario[438] = 1;
        const auto resumed = exdeath_routes::route(646,{1,25,32},state,target.goal,target.kind);
        check(resumed.path.success && resumed.path.next_map_id==647 && resumed.path.step_count==7 &&
              resumed.active && !resumed.active->key_approach,
              "after the actual switch receipt the retained objective uses the final stair");
    }

    const auto make_chest = [](int map, int id, Cell at) {
        baked_nav::MapGoal goal{map,at,true,{},0,id};
        goal.object_type = static_cast<int>(baked::ObjType::TreasureBox);
        return goal;
    };
    const auto final_steps = [](const auto& route) {
        const auto& phases = route.path.walk_phases;
        return phases.empty() ? std::vector<Cell>{} : phases.back().cells;
    };
    state.treasure[115] = 1;
    state.current_map_id = 304;
    const auto local_alias = exdeath_routes::route(304,{1,41,24},state,make_chest(646,46,{1,41,23}),TargetKind::Interact);
    check(local_alias.path.success && !local_alias.path.next_map_id && local_alias.path.step_count==0 &&
          !local_alias.path.walk_phases.empty() && local_alias.path.walk_phases.back().arrival_interaction &&
          local_alias.path.walk_phases.back().arrival_interaction->entity_id==46,
          "the just-opened gil chest on 304 resolves locally even from a 646 selection");

    for (const auto& [id,at] : std::array<std::pair<int,Cell>,2>{{{33,{1,15,25}}, {34,{1,18,24}}}}) {
        const auto target = make_chest(305,id,at);
        state.current_map_id = 646;
        const auto west = exdeath_routes::route(646,{1,25,32},state,target,TargetKind::Interact);
        const auto steps_to_west = final_steps(west);
        check(west.path.success && west.path.next_map_id==647 && !steps_to_west.empty() &&
              steps_to_west.back()==Cell{1,19,21} && !west.path.required_trap,
              "both Level 5 chests route through the west stair from the logged switch stance");
        state.current_map_id = 647;
        const auto landing = exdeath_routes::route(647,{1,15,15},state,target,TargetKind::Interact);
        check(landing.path.success && !landing.path.next_map_id && !landing.path.walk_phases.empty() &&
              landing.path.walk_phases.back().arrival_interaction &&
              landing.path.walk_phases.back().arrival_interaction->entity_id==id,
              "the continued chest route can reach the native counterpart after the stair");
        const auto backtrack = exdeath_routes::route(647,{1,23,15},state,target,TargetKind::Interact);
        const auto safe_steps = final_steps(backtrack);
        check(backtrack.path.next_map_id!=306 &&
              std::find(safe_steps.begin(),safe_steps.end(),ronka_routes::kCrystalContact)==safe_steps.end(),
              "the crystal contact cannot be a route leg to a treasure");
    }
    const auto stale_switch = goal_for(58,baked::ObjType::Entity,{1,25,31});
    const auto switch_backtrack = exdeath_routes::route(647,{1,23,15},state,stale_switch,TargetKind::Interact);
    const auto switch_steps = final_steps(switch_backtrack);
    check(switch_backtrack.path.next_map_id!=306 &&
          std::find(switch_steps.begin(),switch_steps.end(),ronka_routes::kCrystalContact)==switch_steps.end(),
          "autowalking toward the original switch cannot take the crystal contact");
}

void verify_ff5_moogle_pit()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 91, 1);
    const auto objective = ff5_stage(receipts).objective;
    check(objective && objective->label == L"Reach the fallen moogle",
          "the forest encounter advances to the fallen moogle");
    if (!objective) return;

    const auto targets = contacts(*objective, 324);
    check(targets.size() == 2 && targets[0].goal.map_id == 324 && targets[1].goal.map_id == 324 &&
          targets[0].goal.entity_id == 11 && targets[1].goal.entity_id == 12,
          "Storyline selects both native pit tiles on the forest map");
    const auto world_targets = contacts(*objective, 12);
    check(world_targets.size() == 2 && world_targets.front().goal.map_id == 324,
          "leaving the forest early still routes back to its pit");
    const auto cave_targets = contacts(*objective, 325);
    check(cave_targets.size() == 1 && cave_targets.front().goal.map_id == 325 && cave_targets.front().goal.entity_id == 43,
          "once in the waterway Storyline targets the fallen moogle's discovery scene");
    if (targets.empty()) return;

    auto flags = progress_at({}, 324);
    flags.current_area_id = 42;
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    const auto& pit = targets.front();
    const auto found = exdeath_routes::route(324, {0,26,24}, flags, pit.goal, pit.kind);
    check(found.path.success && found.path.step_count == 1 && found.path.description.starts_with(L"1 East"),
          "from the player log position Storyline gives the one-step east route to the pit");
    if (!found.path.success || found.path.step_count != 1)
        std::printf("FFV forest pit: %d steps, %ls / %ls\n", found.path.step_count,
                    found.path.description.c_str(), found.path.reason.c_str());

    receipts[91] = 1;
    const auto rescue = ff5_stage(receipts).objective;
    check(rescue && rescue->map == 325 && rescue->contacts[0] == 44,
          "the discovery scene still advances to the Tyrannosaur encounter");
}

void verify_ff5_moogle_house()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 95, 1);
    const auto inside = ff5_stage(receipts).objective;
    check(inside && inside->label == L"Meet Krile in the Moogle Village",
          "the rescued moogle taking the party inside advances to meeting Krile");
    if (!inside) return;
    const auto contacts_inside = contacts(*inside, 139);
    check(contacts_inside.size() == 3 && contacts_inside.front().goal.map_id == 136 &&
          contacts_inside.front().goal.entity_id == 67 && contacts_inside.front().kind == TargetKind::Infer,
          "before the moogle emerges, its native outdoor scene is the next contact");
    if (contacts_inside.empty()) return;

    auto flags = progress_at({}, 139);
    flags.current_area_id = 44;
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    const auto& trigger = contacts_inside.front();
    const auto exit = exdeath_routes::route(139, {1,7,11}, flags, trigger.goal, trigger.kind);
    check(exit.path.success && exit.path.next_map_id == 136 && exit.path.step_count == 1 &&
          exit.path.description.starts_with(L"1 South"),
          "from the logged house arrival Storyline points one step south to the village exit");
    if (!exit.path.success || exit.path.next_map_id != 136)
        std::printf("FFV moogle house exit: %d steps to %d, %ls / %ls\n", exit.path.step_count,
                    exit.path.next_map_id, exit.path.description.c_str(), exit.path.reason.c_str());

    flags.current_map_id = 136;
    const auto doorway = exdeath_routes::route(136, {0,34,15}, flags, trigger.goal, trigger.kind);
    check(doorway.path.success && doorway.path.step_count == 1 && doorway.path.description.starts_with(L"1 South"),
          "the village arrival is one step from the native scene that brings the moogle outside");
    if (!doorway.path.success || doorway.path.step_count != 1)
        std::printf("FFV moogle doorway: %d steps, %ls / %ls\n", doorway.path.step_count,
                    doorway.path.description.c_str(), doorway.path.reason.c_str());

    constexpr int moogle_left_house = 256 + 36;
    receipts[moogle_left_house] = flags.scenario[moogle_left_house] = 1;
    const auto met_outside = ff5_stage(receipts).objective;
    const auto moogle = met_outside ? contacts(*met_outside, 136) : std::vector<baked_nav::GuideTarget>{};
    check(moogle.size() == 1 && moogle.front().goal.entity_id == 37 && moogle.front().kind == TargetKind::Interact &&
          moogle.front().goal.cell == baked_route::Cell{0,34,15},
          "after the appearance scene the objective uses the moogle's authored outside position");
    if (moogle.empty()) return;
    const auto talk = exdeath_routes::route(136, {0,34,17}, flags, moogle.front().goal, moogle.front().kind,
                                            false, 1, {}, baked_route::Cell{0,34,15});
    check(talk.path.success && talk.path.step_count == 1 && talk.path.description.starts_with(L"1 North"),
          "the spawned moogle is reachable at a native interaction stance");
    if (!talk.path.success || talk.path.step_count != 1)
        std::printf("FFV outside moogle: %d steps, %ls / %ls\n", talk.path.step_count,
                    talk.path.description.c_str(), talk.path.reason.c_str());
}

void verify_ff5_bal_roost()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 96, 1);
    const auto stage = ff5_stage(receipts).objective;
    check(stage && stage->label == L"Ask Krile about the wind drake",
          "the Castle Bal arrival advances to Krile at the wind drake roost");
    if (!stage) return;
    auto flags = progress_at({}, 174);
    flags.current_area_id = 45;
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());

    struct Arrival {
        int map;
        baked_route::Cell cell;
        int next_map;
    };
    constexpr Arrival approaches[] = {
        {174, {1,14,9}, 175},
        {175, {1,22,12}, 176},
        {176, {1,6,6}, 167},
    };
    for (const auto& approach : approaches) {
        const auto targets = contacts(*stage, approach.map);
        check(targets.size() == 1 && targets.front().goal.map_id == 167 &&
              targets.front().goal.cell == baked_route::Cell{1,36,17} && targets.front().kind == TargetKind::Spot,
              "an interior route targets the native north patio arrival");
        if (targets.empty()) continue;
        flags.current_map_id = approach.map;
        const auto& target = targets.front();
        const auto plan = exdeath_routes::route(approach.map, approach.cell, flags, target.goal, target.kind);
        check(plan.path.success && plan.path.next_map_id == approach.next_map && plan.path.step_count > 0,
              "the interior leg reaches the next room on the north patio route");
        std::printf("FFV Bal roost: map %d, %d steps to %d (expected %d)\n",
                    approach.map, plan.path.step_count, plan.path.next_map_id, approach.next_map);
    }

    const auto from_roof = contacts(*stage, 167);
    check(from_roof.size() == 1 && from_roof.front().goal.entity_id == 161 && from_roof.front().kind == TargetKind::Interact,
          "on the roost the native Krile NPC owns the interaction");
    if (from_roof.empty()) return;
    flags.current_map_id = 167;
    const auto& krile = from_roof.front();
    const auto talk = exdeath_routes::route(167, {1,36,17}, flags, krile.goal, krile.kind,
                                            false, 1, {}, baked_route::Cell{2,35,23});
    const auto& phases = talk.path.walk_phases;
    const auto end = !phases.empty() && !phases.back().cells.empty() ? phases.back().cells.back() : baked_route::Cell{};
    check(talk.path.success && talk.path.next_map_id == 0 && !talk.path.npc_approach && end.layer == 2 &&
          std::abs(end.x - 35) + std::abs(end.y - 23) == 1 && !(end.x == 35 && end.y == 22),
          "the last leg reaches the upper-layer interaction stance next to Krile past the drake's collision");
    std::printf("FFV Bal roost: Krile %d steps to %d (%d,%d,%d), blocker %d\n",
                talk.path.step_count, talk.path.next_map_id, end.layer, end.x, end.y, talk.path.npc_approach);

}

void verify_ff5_drakenvale()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 100, 1);
    const auto stage = ff5_stage(receipts).objective;
    check(stage && stage->map == 338 && stage->contacts[0] == 6, "Kelger's scene unlocks the Drakenvale passage objective");
    if (!stage) return;
    for (const auto [map, entity] : {std::pair{12, 17}, std::pair{19, 91}}) {
        const auto& grid = baked::grids(*baked::submap_by_map_id(map));
        const auto event = std::find_if(grid.objects.begin(), grid.objects.end(), [&](const auto& object) {
            return object.type == baked::ObjType::Event && object.entity_id() == entity && object.contains(83, 147);
        });
        check(event != grid.objects.end(), "the native Quelb entrance is present on this world map");
        if (event == grid.objects.end()) continue;
        const auto name = baked::object_identifier(*event);
        const auto* exit = baked::world_exit_at(grid, entity, name, 83, 147);
        check(exit && exit->a == 161, "the physical Quelb entrance is classified as a map exit");
        for (const auto [point, mask] : {std::pair{1, 14}, std::pair{6, 1}}) {
            const auto count = std::count_if(grid.objects.begin(), grid.objects.end(), [&](const auto& arc) {
                return baked::world_exit(arc) && arc.entity_id() == entity && arc.a == 161 && arc.b == point &&
                    ((arc.d >> 8) & 15) == mask;
            });
            check(count == 1, "each approach retains exactly its native Quelb arrival");
        }
    }
    auto flags = progress_at({}, 12);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    constexpr struct { int map, area; baked_route::Cell start; int target, entity, next; } legs[] = {
        {166, 49, {1,12,10}, 161, 97, 165},
        {161, 49, {1,36,31}, 161, 97, 0},
        {12, 1, {1,83,146}, 12, 41, 0},
        {330, 50, {1,11,38}, 338, 6, 332},
        {338, 50, {1,4,6}, 338, 6, 339},
        {339, 50, {1,7,8}, 338, 6, 338},
        {338, 50, {1,11,8}, 338, 6, 0},
    };
    for (const auto& leg : legs) {
        flags.current_map_id = leg.map;
        flags.current_area_id = leg.area;
        const auto targets = contacts(*stage, leg.map);
        const bool exact = !targets.empty() && targets.front().goal.map_id == leg.target &&
            targets.front().goal.entity_id == leg.entity;
        check(exact, "Drakenvale uses the native exit, world entrance and dungeon objective in order");
        if (!exact) continue;
        const auto& target = targets.front();
        const auto plan = exdeath_routes::route(leg.map, leg.start, flags, target.goal, target.kind);
        check(plan.path.success && !plan.path.trap_repeat_blocked && plan.path.next_map_id == leg.next,
              "the native Drakenvale leg reaches the next verified contact");
        if (leg.map == 339) {
            const auto& transition = plan.pending.incoming_transition;
            check(transition && transition->entity_id == 1 && transition->arrival == baked_route::Cell{1,11,8},
                  "the normal stairs from Cave 6 arrive on the south side of the cave switch");
        }
        std::printf("FFV Drakenvale: %d -> %d, next %d, %d steps, %ls / %ls\n", leg.map, leg.target,
                    plan.path.next_map_id, plan.path.step_count, plan.path.error.c_str(), plan.path.reason.c_str());
    }

    // The four chests on the near side remain reachable with the passage
    // closed, including the lower cave's chest beside the fall landing.
    const struct {
        int map;
        baked_route::Cell chest, arrival;
    } early_chests[] = {
        {331, {1,6,6}, {1,3,6}},
        {334, {1,15,20}, {1,7,8}},
        {337, {1,52,21}, {1,50,11}},
        {339, {1,8,9}, {1,7,8}},
    };
    for (const auto& entry : early_chests) {
        const auto* room = baked::submap_by_map_id(entry.map);
        const auto* chest = room ? baked_nav::baked_by_entity_id(baked::grids(*room), entry.map == 337 ? 17 : 7,
                                                                 baked::ObjType::TreasureBox, entry.chest) : nullptr;
        check(chest && chest->tx == entry.chest.x && chest->ty == entry.chest.y,
              "each of the four near-side chests has its exact native identity");
        if (!chest) continue;
        flags.scenario[357] = 0;
        baked_nav::MapGoal goal{entry.map, entry.chest, true, {}, 0, chest->entity_id(), baked::object_identifier(*chest)};
        goal.object_type = static_cast<int>(chest->type);
        flags.current_map_id = 331;
        const auto first = exdeath_routes::route(331, {1,3,6}, flags, goal, TargetKind::Interact);
        check(first.path.success && !first.path.trap_repeat_blocked && first.path.required_trap == (entry.map == 339),
              "from Cave 1 every near-side chest is reachable and only the lower-cave route needs a fall");
        flags.current_map_id = entry.map;
        const auto final = exdeath_routes::route(entry.map, entry.arrival, flags, goal, TargetKind::Interact);
        check(final.path.success && final.path.next_map_id == 0 && !final.path.required_trap,
              "from each native landing the near-side chest can be reached by walking");
    }

    // Verify the other three chests at the actual positions in the gameplay log.
    const auto* deep_cave = baked::submap_by_map_id(340);
    if (deep_cave) {
        flags.current_map_id = 331;
        int chests = 0;
        for (const auto& chest : baked::grids(*deep_cave).objects) {
            if (chest.type != baked::ObjType::TreasureBox) continue;
            ++chests;
            baked_nav::MapGoal goal{340, {chest.layer,chest.tx,chest.ty}, true, {}, 0, chest.entity_id(),
                                    baked::object_identifier(chest)};
            goal.object_type = static_cast<int>(baked::ObjType::TreasureBox);
            for (const int opened : {0, 1}) {
                flags.scenario[357] = opened;
                const auto route = exdeath_routes::route(331, {1,3,6}, flags, goal, TargetKind::Interact);
                if (opened)
                    check(route.path.success && !route.path.required_trap && route.path.next_map_id == 330,
                          "the open passage gives all three Drakenvale chests an ordinary route from Cave 1");
                else
                    check(!route.path.success && !route.path.trap_repeat_blocked && route.path.reason.empty() &&
                          !route.pending.valid && route.path.error == L"No path found",
                          "the closed passage gives the usual unreachable result for each deep chest");
                std::printf("FFV Drakenvale chest %d at %d,%d switch %d: next %d, %ls\n", chest.entity_id(),
                            chest.tx, chest.ty, opened, route.path.next_map_id, route.path.reason.c_str());
            }

            flags.scenario[357] = 1;
            flags.current_map_id = 338;
            const auto reopened = exdeath_routes::route(338, {1,11,6}, flags, goal, TargetKind::Interact);
            check(reopened.path.success && reopened.path.next_map_id == 337 &&
                  reopened.active && !reopened.active->key_approach,
                  "the cave switch receipt resumes the chest route through the opened cliff");
            flags.current_map_id = 337;
            const auto cliff = exdeath_routes::route(337, {1,46,25}, flags, goal, TargetKind::Interact);
            check(cliff.path.success && cliff.path.next_map_id == 340 && !cliff.path.required_trap,
                  "the opened cliff uses the normal treasure cave stairs without a fall");
            flags.current_map_id = 340;
            const auto final = exdeath_routes::route(340, {1,14,4}, flags, goal, TargetKind::Interact);
            check(final.path.success && final.path.next_map_id == 0 && !final.path.required_trap,
                  "the native cave arrival can walk up to and face every deep chest");
            flags.current_map_id = 331;
        }
        check(chests == 3, "all three deep cave chests are present in the real map");
    }
    using namespace baked_nav;
    const auto* switch_room = baked::submap_by_map_id(338);
    if (switch_room) {
        const Cell switch_cell{1,11,6};
        const auto* control = baked_by_entity_id(baked::grids(*switch_room), 6, baked::ObjType::Entity, switch_cell);
        check(control != nullptr, "Drakenvale switch is a real native object");
        if (control) {
            MapGoal goal{338, switch_cell, true, {}, 0, 6, baked::object_identifier(*control)};
            goal.object_type = static_cast<int>(control->type);
            baked_route::Request movement;
            movement.submap = switch_room;
            goal.cells = baked_route::goals_for(movement, switch_cell, baked_route::GoalKind::Interact, control).cells;
            check(goal.cells == std::vector<Cell>{{1,11,7}},
                  "the switch accepts interaction only from its native south side");
            const auto* lower = baked::submap_by_map_id(339);
            const Cell chest_cell{1,8,9};
            const auto* lower_chest = lower ? baked_by_entity_id(baked::grids(*lower), 7, baked::ObjType::TreasureBox, chest_cell) : nullptr;
            flags.scenario[357] = 0;
            for (const auto& [room, at] :
                {std::pair{338, Cell{1,4,6}}, std::pair{339, Cell{1,7,8}}}) {
                flags.current_map_id = room;
                RouteSnapshot snapshot(map_state::Resolver(flags, fixture::records));
                snapshot.submap = baked::submap_by_map_id(room);
                snapshot.map_id = room;
                snapshot.layer = at.layer;
                snapshot.position = world_of_cell(*snapshot.submap, at);
                snapshot.goal = goal;
                snapshot.kind = TargetKind::Interact;
                snapshot.vehicle = {true, 1, baked::transport(1)->type, {}};
                // Simulate returning to the source component after following
                // these exact legs once, with the same switch still selected.
                snapshot.pending.valid = true;
                snapshot.pending.goal = goal;
                snapshot.pending.completed_traps.push_back({338,7,339,13,4,{1,13,4},{1,7,8},true});
                snapshot.pending.completed_transitions.push_back({339,1,338,2,8,{1,2,8},{1,11,8},true});
                for (const auto& object : baked::grids(*snapshot.submap).objects) {
                    if (!baked_route::step_event(object) || !snapshot.state.active(*snapshot.submap, object)) continue;
                    NativeObstacle obstacle;
                    obstacle.id = object.entity_id(); obstacle.type = int(object.type);
                    obstacle.raw_name = baked::object_identifier(object);
                    obstacle.cell = {object.layer,object.tx,object.ty};
                    obstacle.trigger = true;
                    snapshot.obstacles.push_back(std::move(obstacle));
                }
                SnapshotScope scope(snapshot);
                const auto no_fall = find_across(nullptr, nullptr, goal, true, false);
                const auto route = find_across(nullptr, nullptr, goal, true, true);
                if (room == 338) {
                    check(!no_fall.found, "no route to the switch exists without the fall from its entrance ledge");
                    check(route.found && route.trap_leg && route.trap_entity == 7 && route.trap_x == 13 &&
                          route.trap_y == 4 && route.next_map_id == 339 && route.trap_arrival == Cell{1,7,8},
                          "the switch still uses the single intended fall after returning to the entrance ledge");
                    if (lower_chest) {
                        MapGoal chest_goal{339, chest_cell, true, {}, 0, 7, baked::object_identifier(*lower_chest)};
                        chest_goal.object_type = static_cast<int>(lower_chest->type);
                        movement.submap = lower;
                        chest_goal.cells = baked_route::goals_for(movement, chest_cell, baked_route::GoalKind::Interact, lower_chest).cells;
                        snapshot.pending.goal = chest_goal;
                        const auto drop = find_across(nullptr, nullptr, chest_goal, true, true);
                        check(drop.found && drop.trap_leg && drop.trap_entity == 7 && drop.trap_x == 13 &&
                              drop.trap_y == 4 && drop.next_map_id == 339 && drop.trap_arrival == Cell{1,7,8},
                              "the lower chest remains reachable after backtracking across a previously used fall");
                        snapshot.position = world_of_cell(*snapshot.submap, {1,11,8});
                        const auto stairs = find_across(nullptr, nullptr, chest_goal, true, false);
                        check(stairs.found && !stairs.trap_leg && stairs.trap_entity == 3 && stairs.next_map_id == 339,
                              "the lower chest uses normal stairs when the party is already on the switch side");
                    }
                } else {
                    check(no_fall.found && route.found && !route.trap_leg && route.trap_entity == 1 &&
                          route.next_map_id == 338 && route.trap_arrival == Cell{1,11,8},
                          "from the fall landing, the normal stairs reach the switch side even after earlier use");
                }
            }
        }
    }
    receipts[357] = 1;
    flags.scenario[357] = 1;
    const auto opened = ff5_stage(receipts).objective;
    check(opened && opened->map == 342 && opened->contacts[0] == 1,
          "the native passage receipt advances to the dragon grass");
    if (!opened) return;
    const auto targets = contacts(*opened, 338);
    check(targets.size() == 1 && targets.front().goal.map_id == 342,
          "inside the open passage, Storyline keeps the final encounter");
    if (targets.empty()) return;
    const auto& target = targets.front();
    const auto plan = exdeath_routes::route(338, {1,11,6}, flags, target.goal, target.kind);
    check(plan.path.success && !plan.path.trap_repeat_blocked && plan.path.next_map_id == 337,
          "after the switch animation, the route leads back out toward the open cliff passage");
    std::printf("FFV Drakenvale open: next %d, %d steps, %ls / %ls\n", plan.path.next_map_id,
                plan.path.step_count, plan.path.error.c_str(), plan.path.reason.c_str());
}

void verify_ff5_drakenvale_return()
{
    Ff5Receipts receipts;
    receipts.fill(0);
    std::fill_n(receipts.begin(), 101, 1);
    receipts[357] = 1;
    const auto post_battle = ff5_stage(receipts).objective;
    check(post_battle && post_battle->map == 167 && post_battle->contacts[0] == 187,
          "the Dragon Grass receipt advances to the return to Bal");
    if (!post_battle) return;

    auto flags = progress_at({}, 342);
    std::copy(receipts.begin(), receipts.end(), flags.scenario.begin());
    flags.current_area_id = 50;
    constexpr struct { int map; baked_route::Cell at; int next; } descent[] = {
        {342, {1,19,25}, 340}, // the first playable tile after collecting the grass
        {341, {1,4,5}, 340},   // the save room, where the owner reproduced the same failure
        {340, {1,6,33}, 337}, {340, {1,13,33}, 337},
        {337, {1,53,30}, 336}, {336, {1,6,10}, 335}, {335, {1,42,28}, 334},
        {334, {1,5,23}, 333}, {333, {1,24,12}, 332}, {332, {1,9,5}, 330},
        {330, {1,14,22}, 0},
    };
    for (const auto& leg : descent) {
        flags.current_map_id = leg.map;
        const auto targets = contacts(*post_battle, leg.map);
        check(!targets.empty(), "Storyline offers a return leg from the current Drakenvale floor");
        if (targets.empty()) continue;
        const auto& target = targets.front();
        check(target.goal.map_id == 330 && target.goal.entity_id == 22 && !target.goal.allow_world_transit,
              "the return targets the verified valley exit until the player reaches World 2");
        const auto route = exdeath_routes::route(leg.map, leg.at, flags, target.goal, target.kind);
        check(route.path.success && route.path.next_map_id == leg.next && !route.path.required_trap &&
              !route.path.trap_repeat_blocked,
              "the Bal objective leaves Drakenvale through the actual stairs and exterior exit");
        std::printf("FFV return from Drakenvale %d -> %d, next %d, %d steps, %ls\n",
                    leg.map, target.goal.map_id, route.path.next_map_id, route.path.step_count, route.path.reason.c_str());
    }
    flags.current_map_id = 12;
    flags.current_area_id = 1;
    constexpr struct { baked_route::Cell start; int next; } approaches[] = {
        {{1,80,136}, 161}, {{1,83,148}, 167},
    };
    for (const auto& [start, next] : approaches) {
        const auto world_targets = contacts(*post_battle, 12);
        check(!world_targets.empty(), "Storyline keeps the Bal approach on World 2");
        if (world_targets.empty()) continue;
        const auto& target = world_targets.front();
        check(target.goal.map_id == 167 && target.goal.entity_id == 187,
              "World 2 retains Bal's actual return event");
        const auto route = exdeath_routes::route(12, start, flags, target.goal, target.kind);
        check(route.path.success && route.path.next_map_id == next && !route.path.required_trap &&
              !route.path.trap_repeat_blocked,
              "the world route to Bal works from the valley exit and the south side of Quelb");
        if (next == 161 && route.path.success && !route.path.walk_phases.empty()) {
            const auto& leg = route.path.walk_phases.back();
            check(leg.cells.size() >= 2 && leg.cells[leg.cells.size() - 2] == baked_route::Cell{1,83,146} &&
                  leg.cells.back() == baked_route::Cell{1,83,147} &&
                  leg.action_after.find(L"take the exit") != std::wstring::npos,
                  "Storyline enters the north of Quelb heading south, using map-exit directions");
        }
        std::printf("FFV return on World 2 from %d,%d: next %d, %d steps, %ls\n",
                    start.x, start.y, route.path.next_map_id, route.path.step_count, route.path.reason.c_str());
    }
    const auto in_quelb = contacts(*post_battle, 161);
    check(in_quelb.size() == 1 && in_quelb.front().goal.entity_id == 92,
          "the north arrival in Quelb routes to the native south gate");
    if (!in_quelb.empty()) {
        flags.current_map_id = 161;
        flags.current_area_id = 49;
        const auto across_quelb = exdeath_routes::route(161, {1,30,8}, flags, in_quelb.front().goal, in_quelb.front().kind);
        check(across_quelb.path.success && !across_quelb.path.required_trap,
              "the native south gate is reachable from the northern arrival");
    }
    const auto at_bal = contacts(*post_battle, 167);
    check(at_bal.size() == 1 && at_bal.front().goal.entity_id == 187,
          "returning to Bal retains its native reunion event");
    if (at_bal.empty()) return;
    flags.current_area_id = 45;
    flags.current_map_id = 167;
    const auto reunion = exdeath_routes::route(167, {2,20,50}, flags, at_bal.front().goal, at_bal.front().kind);
    check(reunion.path.success && reunion.path.next_map_id == 0 && !reunion.path.required_trap,
          "the normal south gate arrival can reach the native Bal return event");
}

int verify_ff5()
{
    verify_ff5_karnak_resume();
    verify_ff5_crescent_resume();
    verify_ff5_catapult_return();
    verify_ff5_meteorite_departure();
    verify_ff5_ronka_assault();
    verify_ff5_ronka_floor_routes();
    verify_ff5_moogle_pit();
    verify_ff5_moogle_house();
    verify_ff5_bal_roost();
    verify_ff5_drakenvale();
    verify_ff5_drakenvale_return();
    Ff5Receipts fleet;
    fleet.fill(1);
    fleet[105] = fleet[107] = fleet[125] = fleet[153] = fleet[161] = 0;
    const auto on_fleet = ff5_stage(fleet).objective;
    check(on_fleet && on_fleet->map == 351 && on_fleet->contacts[0] == 1,
          "FFV continues on Xezat's fleet when the party flew there without visiting Castle Surgate");
    fleet[106] = 0;
    const auto before_fleet = ff5_stage(fleet).objective;
    check(before_fleet && before_fleet->map == 153 && before_fleet->contacts[0] == 16,
          "FFV still offers the Castle Surgate guards before the fleet landing");
    constexpr std::array arrivals{
        StoryArrival{189, 8, {1,25,21}},
        StoryArrival{189, 12, {1,10,26}, 1, baked_route::Cell{1,16,21}},
        StoryArrival{205, 17, {1,14,15}},
        StoryArrival{88, 20, {1,18,10}},
        StoryArrival{95, 55, {1,23,35}},
        StoryArrival{12, -1, {1,206,110}},
        StoryArrival{19, 112, {1,175,138}, 7},
        StoryArrival{569, 3, {1,30,24}}
    };
    Ff5Receipts later;
    later.fill(0);
    later[0] = later[83] = later[125] = 1;
    const auto merged = ff5_stage(later).objective;
    check(merged && merged->map == 70, "the merged world retires early contacts from unavailable worlds");
    later[153] = 1;
    const auto rift = ff5_stage(later).objective;
    check(rift && rift->map == 525, "a save inside the Rift does not return to optional tablet routes");
    later.fill(1);
    later[139] = later[153] = later[161] = 0;
    const auto boarding = ff5_stage(later).objective;
    check(boarding && boarding->transportation_id == 17, "Lenna's return leads to the ship that recovers the airship");
    if (boarding) {
        const auto targets = contacts(*boarding, 19);
        check(targets.size() == 1 && targets.front().goal.transportation_id == 17,
              "the ship objective takes the live merged-world craft position");
        if (!targets.empty()) {
            auto state = progress_at({}, 19);
            std::copy(later.begin(), later.end(), state.scenario.begin());
            state.current_area_id = 1;
            const auto& target = targets.front();
            const auto boarded = exdeath_routes::route(19, {1,58,122}, state, target.goal, target.kind,
                                                       false, 1, {}, {}, baked_route::Cell{1,87,105});
            check(boarded.path.success, "the native Guardian Tree return can reach the ship's first boarding tile");
            if (!boarded.path.success)
                std::printf("  FFV Ship: %ls / %ls\n", boarded.path.reason.c_str(), boarded.path.error.c_str());
        }
    }
    later[139] = 1;
    if (const auto flight = ff5_stage(later).objective) {
        const auto targets = contacts(*flight, 19);
        if (!targets.empty()) {
            auto state = progress_at({}, 19);
            std::copy(later.begin(), later.end(), state.scenario.begin());
            const auto& target = targets.front();
            const auto alternate = exdeath_routes::route(19, {1,175,138}, state, target.goal, target.kind, false, 19);
            check(alternate.path.success, "the Rift accepts the native upgraded airship variant");
            const auto foot = exdeath_routes::route(19, {1,175,138}, state, target.goal, target.kind);
            check(!foot.path.success, "the Rift cannot be approached on foot without a craft");
            state.scenario[139] = 0;
            const auto early = exdeath_routes::route(19, {1,175,138}, state, target.goal, target.kind, false, 7);
            check(!early.path.success, "the Rift contact is closed before the airship recovery scene");
        }
    }
    const auto campaign_stage = +[](const Ff5Receipts& flags) {
        auto state = flags;
        // In the installment, the fourth launcher starts the reveal scene.
        if (std::all_of(state.begin()+268, state.begin()+272, [](auto flag) { return flag == 1; }))
            state[272] = 1;
        return ff5_stage(state);
    };
    return verify_campaign("FFV", campaign_stage, ObjectiveId::Ff5Scenario, 0, 161, 154, arrivals);
}

int verify_ff6()
{
    Ff6Receipts flags;
    flags.fill(0);
    const auto receipt = [](const Objective& objective) {
        return static_cast<int>(objective.id) - static_cast<int>(ObjectiveId::Ff6Scenario);
    };
    const auto select = [&](int map, int ending) {
        int count = 0;
        while (flags[ending] == 0 && count < 120) {
            const auto stage = ff6_stage(flags, map);
            if (!stage.objective) break;
            const auto& objective = *stage.objective;
            const auto targets = contacts(objective, map);
            check(!targets.empty(), "FFVI Storyline target has its exact baked identity");
            if (targets.empty())
                std::printf("  FFVI map%d/%d type%d %ls\n", objective.map, objective.contacts[0],
                    static_cast<int>(objective.object_type), objective.label.data());
            const int bit = receipt(objective);
            if (bit < 0 || bit >= static_cast<int>(flags.size())) return -1;
            check(flags[bit] == 0, "FFVI Storyline advances an unmet receipt");
            flags[bit] = 1;
            ++count;
        }
        check(flags[ending] == 1, "FFVI chapter reaches its own native receipt");
        return count;
    };
    check(!ff6_stage(flags, 3).objective, "FFVI opening is native-owned");
    flags[0] = 1;
    int count = select(3, 50);
    check(count >= 30, "FFVI opening and Returners' Hideout include intervening milestones");
    const auto scenarios = ff6_branches(flags, 584, {});
    check(scenarios.size() == 3 && std::all_of(scenarios.begin(), scenarios.end(), [](const auto& branch) {
        return branch.stage.objective && branch.public_name;
    }), "scenario selection exposes each unfinished scenario as a named destination");
    BranchSelection scenario_selection;
    const auto first_scenario = scenario_selection.resolve(scenarios);
    const auto second = scenario_selection.resolve(scenarios, 1);
    const auto third = scenario_selection.resolve(scenarios, 1);
    check(first_scenario.branch && first_scenario.branch->id == BranchId::LockeScenario && second.branch &&
          second.branch->id == BranchId::BanonScenario && third.branch && third.branch->id == BranchId::SabinScenario,
          "Storyline cycles all three native scenario contacts");
    flags[103] = 1;
    const auto sabin = ff6_stage(flags, 350).objective;
    check(sabin && receipt(*sabin) == 72, "a player-picked Sabin scenario overrides the recommended order");
    count += select(350, 135);
    flags[126] = flags[135] = 0;
    auto buy = ff6_stage(flags, 84, false);
    auto feed = ff6_stage(flags, 87, true);
    check(buy.objective && buy.objective->map == 87 && feed.objective && feed.objective->map == 1,
          "Gau guidance switches from the Mobliz item shop to Veldt battles after buying meat");
    flags[126] = flags[135] = 1;
    flags[65] = 1;
    const auto light = ff6_stage(flags, 320);
    check(light.objective && !light.local_guide, "the Narshe guards and entrance are still prerequisites");
    flags[66] = flags[67] = 1;
    const auto light_ready = ff6_stage(flags, 320);
    check(light_ready.objective && light_ready.local_guide, "the native light path uses existing local guidance");
    count += select(320, 69);
    const auto pending = ff6_branches(flags, 584, {});
    const auto selected = scenario_selection.resolve(pending);
    check(pending.size() == 3 && selected.total == 1 && selected.branch && selected.branch->id == BranchId::LockeScenario,
          "returning from two scenarios leaves only the remaining native contact");
    flags[51] = 1;
    count += select(38, 64);
    flags[136] = 1;
    count += select(3, 297);
    count += select(2, 473);
    auto tower = ff6_stage(flags, 549);
    check(tower.objective && receipt(*tower.objective) == 591 && tower.local_guide,
          "Kefka's Tower uses the native three-party guide");
    auto retreat = ff6_stage(flags, 268);
    check(retreat.objective && receipt(*retreat.objective) == 473 && !retreat.local_guide,
          "a party that left the tower can route back to the Falcon's entrance");
    if (retreat.objective) {
        const auto targets = contacts(*retreat.objective, 2);
        if (!targets.empty()) {
            auto state = progress_at({}, 2);
            std::copy(flags.begin(), flags.end(), state.scenario.begin());
            state.scenario[473] = 0;
            state.current_area_id = 1;
            const auto& goal = targets.front();
            const auto flight = exdeath_routes::route(2, {1,128,195}, state, goal.goal, goal.kind, false, 5);
            check(flight.path.success && !flight.path.walk_phases.empty() &&
                  flight.path.walk_phases.back().manual_after &&
                  !flight.path.walk_phases.back().cells.empty() &&
                  flight.path.walk_phases.back().cells.back() == goal.goal.cell,
                  "the actual Falcon route reaches the Kefka's Tower airship contact");
            if (!flight.path.success) std::printf("  FFVI Tower: %ls / %ls\n", flight.path.reason.c_str(), flight.path.error.c_str());
        }
    }
    flags[501] = 1;
    check(!ff6_stage(flags, 571).complete, "the summit arrival does not certify Kefka's defeat");
    flags[591] = 1;
    check(ff6_stage(flags, 571).complete, "the final boss victory continuation completes FFVI");
    check(count >= 95, "all FFVI pre-final chapters terminate with their own progression");

    flags.fill(0);
    flags[0] = 1;
    const auto first = ff6_stage(flags, 3).objective;
    if (first && !contacts(*first, 3).empty()) {
        auto state = progress_at({}, 3);
        std::copy(flags.begin(), flags.end(), state.scenario.begin());
        const auto goal = contacts(*first, 3).front();
        const auto route = exdeath_routes::route(3, {1,38,39}, state, goal.goal, goal.kind);
        check(route.path.success, "the planner reaches the first Narshe patrol from its southern approach");
    }
    std::printf("FFVI Storyline: %d ordered objectives, %d total failures\n", count, exdeath_routes::failures);
    return exdeath_routes::failures || fixture::wrong_owner ? 3 : 0;
}
}

int main()
{
    const auto read = [](const std::string& path) {
        std::ifstream file(path, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(file), {});
    };
    constexpr std::array campaigns{verify, verify_ff2, verify_ff3, verify_ff4, verify_ff5, verify_ff6};
    int result = 0;
    for (size_t index = 0; index < campaigns.size(); ++index) {
        const auto directory = "data/ff" + std::to_string(index + 1) + "/";
        const auto maps = read(directory + "maps.bin");
        if (!baked::load(maps.data(), maps.size()) ||
            !json::parse(read(directory + "mapstate.json"), fixture::records)) {
            std::printf("FF%zu Storyline fixtures could not load\n", index + 1);
            result = std::max(result, 2);
            continue;
        }
        fixture::game_id = static_cast<game::Id>(index + 1);
        baked_nav::g_loaded = baked_nav::g_prepared = true;
        exdeath_routes::failures = exdeath_routes::assertions = exdeath_routes::legs = 0;
        std::thread worker([&] { result = std::max(result, campaigns[index]()); });
        worker.join();
    }
    return result;
}
