@echo off
REM Maintainer research checks. These deliberately use local native evidence.
REM Run from the repository root via build.bat --native-evidence.
python scripts\run-build.py --verify
if not "%errorlevel%"=="0" exit /b 1
"out\checks\field_effect_check.exe" > build_check\field_effect_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Field effect collision check FAILED - see build_check\field_effect_report.txt
    exit /b 1
)
python tools\ur_locations_check.py > build_check\ur_locations_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Ur location check FAILED - see build_check\ur_locations_report.txt
    exit /b 1
)
python tools\map_entry_floors.py > build_check\map_entry_floors_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native entrance floor audit FAILED - see build_check\map_entry_floors_report.txt
    exit /b 1
)
python tools\floating_border_contract_check.py > build_check\floating_border_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Fixed border source contract FAILED - see build_check\floating_border_contract_report.txt
    exit /b 1
)
python tools\re\arrival_contexts.py > build_check\arrival_contexts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native arrival context check FAILED - see build_check\arrival_contexts_report.txt
    exit /b 1
)
"out\checks\arrival_choice_check.exe" > build_check\arrival_choice_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native arrival choice check FAILED - see build_check\arrival_choice_report.txt
    exit /b 1
)
python tools\re\final_script_cases.py > build_check\final_script_cases_source_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native script source and continuation check FAILED - see build_check\final_script_cases_source_report.txt
    exit /b 1
)
"out\checks\final_script_cases_check.exe" > build_check\final_script_cases_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native script actor publication check FAILED - see build_check\final_script_cases_report.txt
    exit /b 1
)
"out\checks\npc_future_check.exe" > build_check\npc_future_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Future-floor native NPC check FAILED - see build_check\npc_future_report.txt
    exit /b 1
)
"out\checks\npc_region_check.exe" > build_check\npc_region_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native area and stair-route check FAILED - see build_check\npc_region_report.txt
    exit /b 1
)
"out\checks\npc_motion_check.exe" > build_check\npc_motion_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native moving-NPC and scene-control check FAILED - see build_check\npc_motion_report.txt
    exit /b 1
)
python tools\re\npc_remote_routes.py > build_check\npc_route_assets_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native patrol fact audit FAILED - see build_check\npc_route_assets_report.txt
    exit /b 1
)
python tools\npc_patrol_check.py > build_check\npc_patrol_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo All-six NPC movement metadata check FAILED - see build_check\npc_patrol_report.txt
    exit /b 1
)
python tools\submarine_entrances.py > build_check\submarine_entrance_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Underwater source-to-bake check FAILED - see build_check\submarine_entrance_report.txt
    exit /b 1
)
python tools\review_ff6_palace.py --check > build_check\palace_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_palace_tour.py > build_check\palace_tour_recipe_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_solitary_guide.py --check > build_check\author_solitary_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_solitary_passage.py --check > build_check\author_solitary_passage_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_solitary.py --check > build_check\review_ff6_solitary_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_imperial_state.py --check > build_check\author_imperial_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_imperial_guides.py --check > build_check\author_imperial_guides_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\modtext_imperial.py --check > build_check\modtext_imperial_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_imperial.py --check > build_check\review_ff6_imperial_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_esper_passages.py --check > build_check\author_esper_passages_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_esper_guide.py --check > build_check\author_esper_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\modtext_esper.py --check > build_check\modtext_esper_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_esper.py --check > build_check\review_ff6_esper_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_crescent_state.py --check > build_check\author_crescent_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_crescent_guide.py --check > build_check\author_crescent_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_serpent_arrival.py --check > build_check\author_serpent_arrival_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\modtext_crescent.py --check > build_check\modtext_crescent_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_crescent.py --check > build_check\review_ff6_crescent_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\re\crescent_contract.py --check > build_check\crescent_contract_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_mobliz.py --check > build_check\mobliz_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_mobliz_guides.py --check > build_check\mobliz_recipe_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_gerad_crossings.py --check > build_check\author_gerad_crossings_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_gerad_guide.py --check > build_check\author_gerad_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_gerad.py --check > build_check\review_gerad_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_stables.py --check > build_check\review_ff6_stables_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_duncan_state.py --check > build_check\author_duncan_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_duncan.py --check > build_check\review_ff6_duncan_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_returners.py --check > build_check\review_ff6_returners_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_continuations_ff6.py --check > build_check\review_continuations_ff6_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_surgate_continuations.py --check > build_check\review_surgate_continuations_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_continuations_ii_iv.py --check > build_check\review_continuations_ii_iv_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\inventory_puzzle_continuations.py --check > build_check\inventory_puzzle_continuations_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_pyramid.py --check > build_check\author_ff5_pyramid_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_pyramid_arrival.py --check > build_check\author_pyramid_arrival_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_pyramid.py --check > build_check\review_ff5_pyramid_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_jachol.py --check > build_check\author_ff5_jachol_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_jachol_state.py --check > build_check\author_jachol_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_jachol.py --check > build_check\review_ff5_jachol_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_istory.py --check > build_check\author_ff5_istory_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_istory.py --check > build_check\review_ff5_istory_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_ordinary_early.py --check > build_check\review_ff5_ordinary_early_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_pianos.py --check > build_check\review_ff5_pianos_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_gogo.py --check > build_check\author_ff5_gogo_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_gogo_state.py --check > build_check\author_gogo_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_gogo_arrivals.py --check > build_check\author_gogo_arrivals_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_gogo.py --check > build_check\review_ff5_gogo_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_fire_ship_state.py --check > build_check\author_fire_ship_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\re\ff5_fire_ship_facts.py --check > build_check\ff5_fire_ship_facts_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_fire_ship.py --check > build_check\author_ff5_fire_ship_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_fire_ship.py --check > build_check\review_ff5_fire_ship_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_desert_state.py --check > build_check\author_desert_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_desert.py --check > build_check\author_ff5_desert_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_desert.py --check > build_check\review_ff5_desert_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_gohn.py --check > build_check\author_ff5_gohn_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_gohn.py --check > build_check\review_ff5_gohn_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_town_contacts.py --check > build_check\review_ff5_town_contacts_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_tycoon_exit_state.py --check > build_check\author_tycoon_exit_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_tycoon.py --check > build_check\review_ff5_tycoon_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_fork.py --check > build_check\author_ff5_fork_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_fork.py --check > build_check\review_ff5_fork_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_exdeath.py --check > build_check\author_ff5_exdeath_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_exdeath.py --check > build_check\review_ff5_exdeath_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_istory_falls.py --check > build_check\author_istory_falls_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_istory_falls.py --check > build_check\review_istory_falls_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_karnak.py --check > build_check\author_ff5_karnak_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_karnak.py --check > build_check\review_ff5_karnak_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\karnak_state.py --check > build_check\karnak_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_remaining_ordinary.py --check > build_check\review_ff5_remaining_ordinary_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_ship_graveyard.py --check > build_check\author_ff5_ship_graveyard_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\walse_jail_state.py --check > build_check\walse_jail_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_short_passages.py --check > build_check\review_ff5_short_passages_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_rewards_and_lap.py --check > build_check\review_ff5_rewards_and_lap_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_forest.py --check > build_check\review_ff5_forest_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_death_valley.py --check > build_check\author_ff5_death_valley_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_trench.py --check > build_check\author_ff5_trench_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff5_island_vents.py --check > build_check\author_ff5_island_vents_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff5_story_contacts.py --check > build_check\review_ff5_story_contacts_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\puzzle_semantic_review_check.py --check-sources > build_check\puzzle_semantic_review_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_lethe.py --check > build_check\author_lethe_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\modtext_lethe.py --check > build_check\modtext_lethe_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_mt_kolts.py --check > build_check\author_mt_kolts_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_mt_kolts.py --check --native-evidence > build_check\review_mt_kolts_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\modtext_south_figaro.py --check --native-evidence > build_check\modtext_south_figaro_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_late_opera.py --check > build_check\author_late_opera_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_late_opera.py --check > build_check\review_late_opera_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_veldt_cave.py --check > build_check\author_veldt_cave_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_veldt_cave.py --check > build_check\review_veldt_cave_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_zozo_pickup_state.py --check > build_check\author_zozo_pickup_state_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_zozo_jidoor.py --check > build_check\review_zozo_jidoor_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_cyan_zozo.py --check > build_check\author_cyan_zozo_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_cyan_zozo.py --check > build_check\review_ff6_cyan_zozo_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_tzen_guide.py --check > build_check\author_tzen_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_tzen.py --check > build_check\review_ff6_tzen_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ordinary_ff6.py --check > build_check\review_ordinary_ff6_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_yeti_guide.py --check > build_check\author_yeti_guide_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_yeti.py --check > build_check\review_ff6_yeti_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_dream_episode.py --check > build_check\author_dream_episode_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\review_ff6_dream.py --check > build_check\review_ff6_dream_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\re\dream_episode_native_check.py --check > build_check\dream_episode_native_check_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff1_slab_guides.py --check > build_check\ff1_slab_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF1 native puzzle receipts FAILED - see build_check\ff1_slab_receipts_report.txt
    exit /b 1
)
python tools\author_ff2_gate_guides.py --check > build_check\ff2_gate_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF2 gate native receipts FAILED - see build_check\ff2_gate_receipts_report.txt
    exit /b 1
)
python tools\re\ff2_escape_contract.py > build_check\ff2_escape_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF2 native escape contract FAILED - see build_check\ff2_escape_contract_report.txt
    exit /b 1
)
python tools\author_ff2_puzzle_guides.py --check > build_check\ff2_puzzle_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF2 native puzzle receipts FAILED - see build_check\ff2_puzzle_receipts_report.txt
    exit /b 1
)
python tools\modtext_ff2_puzzles.py --check > build_check\ff2_puzzle_locale_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF2 puzzle localization FAILED - see build_check\ff2_puzzle_locale_report.txt
    exit /b 1
)
python tools\re\ff2_keyword_bindings.py --check > build_check\ff2_keyword_bindings_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF2 keyword native contract FAILED - see build_check\ff2_keyword_bindings_report.txt
    exit /b 1
)
python tools\author_ff3_puzzle_guides.py --check > build_check\ff3_puzzle_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF3 puzzle native receipts FAILED - see build_check\ff3_puzzle_receipts_report.txt
    exit /b 1
)
python tools\modtext_ff3_puzzles.py --check > build_check\ff3_puzzle_locale_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF3 puzzle localization FAILED - see build_check\ff3_puzzle_locale_report.txt
    exit /b 1
)
python tools\author_ff4_key_gates.py --check > build_check\ff4_key_gates_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\author_ff4_puzzle_guides.py --check > build_check\ff4_puzzle_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF4 native puzzle receipts FAILED - see build_check\ff4_puzzle_receipts_report.txt
    exit /b 1
)
python tools\modtext_ff4_puzzles.py --check > build_check\ff4_puzzle_locale_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF4 puzzle localization FAILED - see build_check\ff4_puzzle_locale_report.txt
    exit /b 1
)
python tools\re\ff4_event_item_contract.py > build_check\ff4_event_item_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF4 native item-menu contract FAILED - see build_check\ff4_event_item_contract_report.txt
    exit /b 1
)
python tools\re\ff5_library_contract.py --check > build_check\ff5_library_contract_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\puppet_ready_contract.py --check > build_check\puppet_ready_contract_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\puppet_ready_check.exe" > build_check\puppet_ready_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\ff5_library_guide_check.exe" > build_check\ff5_library_guide_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_catapult_native.py --entry-ui --check > build_check\ff5_catapult_native_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_catapult_fixture.py --check > build_check\ff5_catapult_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_ff5_catapult.py --check > build_check\ff5_catapult_author_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\ff5_catapult_check.exe" > build_check\ff5_catapult_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_stone_contract.py --check > build_check\ff5_stone_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_stone_fixture.py --check > build_check\ff5_stone_fixture_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_ff5_stone.py --check > build_check\ff5_stone_author_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\ff5_stone_route_check.exe" > build_check\ff5_stone_route_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_books_contract.py --check > build_check\ff5_books_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff5_books_fixture.py --check > build_check\ff5_books_fixture_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_ff5_books.py --check > build_check\ff5_books_author_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\ff5_books_route_check.exe" > build_check\ff5_books_route_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\ff5_fire_ship_policy_check.exe" > build_check\ff5_fire_ship_policy_report.txt 2>&1
if errorlevel 1 exit /b 1
"out\checks\ff5_fire_ship_route_check.exe" > build_check\ff5_fire_ship_route_report.txt 2>&1
if errorlevel 1 exit /b 1
python tools\layer_contract_check.py > build_check\layer_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native layer contract FAILED - see build_check\layer_contract_report.txt
    exit /b 1
)
python tools\re\dream_train_native_check.py > build_check\dream_train_native_summary.txt 2>&1
if errorlevel 1 (
    echo Dream train native contract FAILED - see build_check\dream_train_native_summary.txt
    exit /b 1
)
python tools\author_zone_eater_roof.py --check > build_check\ff6_roof_source_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Zone Eater roof source check FAILED - see build_check\ff6_roof_source_report.txt
    exit /b 1
)
python tools\author_zone_eater_crossings.py --check > build_check\ff6_zone_source_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Zone Eater crossing source FAILED - see build_check\ff6_zone_source_report.txt
    exit /b 1
)
python tools\phantom_train_source_check.py > build_check\phantom_train_source_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Phantom Train source contract FAILED - see build_check\phantom_train_source_report.txt
    exit /b 1
)
python tools\author_ancient_castle_guide.py --check > build_check\ancient_castle_source_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Ancient Castle source FAILED - see build_check\ancient_castle_source_report.txt
    exit /b 1
)
python tools\author_darills_tomb_guide.py --check > build_check\darills_tomb_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_darill_crossings.py --check > build_check\darills_tomb_crossings_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_darills_tomb.py --check > build_check\darills_tomb_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_cultists_tower_guide.py --check > build_check\cultists_tower_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_cultists_tower_state.py --check > build_check\cultists_tower_state_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_cultists_tower.py --check > build_check\cultists_tower_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_owzers_mansion_guide.py --check > build_check\owzers_mansion_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_owzer_passages.py --check > build_check\owzers_mansion_passages_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_owzer_state.py --check > build_check\owzers_mansion_state_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_owzers_mansion.py --check > build_check\owzers_mansion_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_ff6_cinematic_world_cohort.py --check > build_check\ff6_cinematic_world_cohort_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_zozo_clock_guide.py --check > build_check\zozo_clock_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\zozo_clock_choice_check.py > build_check\zozo_clock_choice_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_zozo_clock.py --check > build_check\zozo_clock_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_sealed_gate_guide.py --check > build_check\sealed_gate_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_sealed_gate_passages.py --check > build_check\sealed_gate_passages_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_sealed_gate.py --check > build_check\sealed_gate_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_floating_continent_guide.py --check > build_check\author_floating_continent_guide_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_floating_continent_state.py --check > build_check\author_floating_continent_state_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_floating_continent_passages.py --check > build_check\author_floating_continent_passages_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_floating_continent.py --check > build_check\review_floating_continent_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_narshe_party_gates.py --check > build_check\author_narshe_party_gates_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_narshe_state.py --check > build_check\author_narshe_state_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_narshe_party_gates.py --check > build_check\review_narshe_party_gates_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_narshe_chase_guide.py --check > build_check\author_narshe_chase_guide_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_narshe_interactions.py --check > build_check\review_narshe_interactions_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_sabin_scenario.py --check > build_check\review_sabin_scenario_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_magitek_passages.py --check > build_check\magitek_passages_source_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_magitek_factory.py --check > build_check\magitek_semantic_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_ebots_rock_guide.py --check > build_check\author_ebots_rock_guide_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_ebot_warp_state.py --check > build_check\author_ebot_warp_state_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_ebots_rock.py --check > build_check\review_ebots_rock_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_south_figaro_guide.py --check > build_check\author_south_figaro_guide_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\south_figaro_passages.py --check > build_check\south_figaro_passages_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\review_south_figaro.py --check > build_check\review_south_figaro_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\author_keyboard_keycodes.py --check > build_check\author_keyboard_keycodes_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\opera_contract_check.py > build_check\opera_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Opera source contract FAILED - see build_check\opera_contract_report.txt
    exit /b 1
)
python tools\opera_backdrop_contract_check.py > build_check\opera_backdrop_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Opera backdrop contract FAILED - see build_check\opera_backdrop_contract_report.txt
    exit /b 1
)
python tools\author_static_puzzle_receipts.py --check > build_check\static_puzzle_receipts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Static puzzle operation receipts FAILED - see build_check\static_puzzle_receipts_report.txt
    exit /b 1
)
python tools\author_magic_key_gates.py --check > build_check\ff3_key_declarations_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF3 key identity declarations FAILED - see build_check\ff3_key_declarations_report.txt
    exit /b 1
)
python tools\re\ff3_key_capability_contract.py --check > build_check\ff3_key_capability_contract_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo FF3 native key contract FAILED - see build_check\ff3_key_capability_contract_report.txt
    exit /b 1
)
python tools\save_paths_audit.py > build_check\save_paths_native_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo All-six native save path audit FAILED - see build_check\save_paths_native_report.txt
    exit /b 1
)
python tools\re\boost_guard_facts.py > build_check\boost_guard_facts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Boost and Guard visual source check FAILED - see build_check\boost_guard_facts_report.txt
    exit /b 1
)
python tools\enemy_status_audit.py --check > build_check\enemy_status_audit_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Enemy status data check FAILED - see build_check\enemy_status_audit_report.txt
    exit /b 1
)
python tools\functional_events_check.py > build_check\functional_events_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Functional event audit FAILED - see build_check\functional_events_report.txt
    exit /b 1
)
python tools\condition_labels_check.py > build_check\condition_labels_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Condition label audit FAILED - see build_check\condition_labels_report.txt
    exit /b 1
)
python tools\oct24_navigation_check.py > build_check\oct24_navigation_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo October24 navigation catalog/data check FAILED - see build_check\oct24_navigation_report.txt
    exit /b 1
)
python tools\event_identity_check.py > build_check\event_identity_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Object identity coverage check FAILED - see build_check\event_identity_report.txt
    exit /b 1
)
python tools\review_field_event_contacts.py --check > build_check\field_event_contacts_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Reviewed boss and spring check FAILED - see build_check\field_event_contacts_report.txt
    exit /b 1
)
python tools\functional_map_events_check.py > build_check\functional_map_events_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Functional map source and contextual scene check FAILED - see build_check\functional_map_events_report.txt
    exit /b 1
)
python tools\event_warp_check.py > build_check\event_warp_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Reviewed warp label check FAILED - see build_check\event_warp_report.txt
    exit /b 1
)
python tools\author_ff1_story_actor_gates.py --check > build_check\ff1_story_actor_gates_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\bake_loop_metadata.py --check > build_check\native_loop_metadata_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Native loop metadata check FAILED - see build_check\native_loop_metadata_report.txt
    exit /b 1
)
python tools\check_ff1_precision.py > build_check\ff1_precision_bake_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\re\ff1_class_description_contract.py > build_check\ff1_class_native_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
"out\checks\entity_scanner_check.exe" --world-event-evidence > build_check\entity_scanner_evidence_report.txt 2>&1
if not "%errorlevel%"=="0" exit /b 1
python tools\service_npc_labels.py --check > build_check\service_npc_labels_report.txt 2>&1
if not "%errorlevel%"=="0" (
    echo Service NPC naming check FAILED - see build_check\service_npc_labels_report.txt
    exit /b 1
)
for %%G in (ff1 ff2 ff3 ff4 ff5 ff6) do (
    "out\checks\npc_label_audit_check.exe" %%G > build_check\%%G_npc_labels_report.txt 2>&1
    if errorlevel 1 (
        echo NPC label audit FAILED for %%G - see build_check\%%G_npc_labels_report.txt
        exit /b 1
    )
    if not errorlevel 0 (
        echo NPC label audit CRASHED for %%G - see build_check\%%G_npc_labels_report.txt
        exit /b 1
    )
)
echo Checking every game-code name against each game's dump.cs...
python tools\name_check.py
if not "%errorlevel%"=="0" (
    echo Name check FAILED - see build_check\name_report.txt
    exit /b 1
)
echo Native research evidence checks passed.
exit /b 0
