# Build and distribution security

## December 30 V1.2.1 public release

The audited ZIPs include the complete manual installation and the separately
packaged Windows setup. The smoke host loaded DLL image `6B356A18/028E0000`
and resolved all 47 exports. Package checks verified 79 embedded resources,
all 28 manual archive files, version metadata, readmes, CRCs, and the checksum
manifest. The installer verified 34 fresh-install, V1.2 upgrade and rollback
assertions. The public Latest test passed 29 installer assertions.

Defender 1.469.44.0 reported no threats and unchanged hashes in
both archives and their contents, 32 files in total. The exclusion query
returned access denied and no local signing certificate was available. The
authenticated draft and public downloads matched the exact scanned hashes.
[Release record](release.md#v121-december-30).

## December 30 FFVI fishing completion and raft departures

The focused build verified 79 embedded resources. The Solitary Island
fixture passed 41 assertions covering fishing completion and the existing
Storyline and ordinary raft routes. The story runtime and scene timing
checks passed, including 20 native scene cues in both departures. The
source check matched all 20 bindings to the native scripts and all twelve
languages. The new descriptions await natural gameplay confirmation.

The smoke host resolved all 47 exports and loaded image
`6B35566F/028E0000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload, with exclusion verification
unavailable. The installer verified 22 FFVI payload files and preserved
28 protected file states.

Installed DLL SHA-256
`d5d5e58f84e302e6cdd7ad24b58c5c11ea54cb180a86135169c1c6fb72ee1ba4`.
Receipts are in `build_check/ff6-raft-departures-20261230`.

## December 30 FFVI fishing native Confirm

The focused build verified 79 embedded resources. The native Autowalk,
FFVI story runtime, and scene timing checks passed. They cover the native
event request for the fastest fish and Cid, retention of the chase after
a declined Confirm, manual and audio guidance, and Cid's dialogue
remaining under player control. The Solitary Island route fixture passed
39 assertions. In-game catch timing remains unconfirmed.

The smoke host resolved all 47 exports and loaded image
`6B355232/028DD000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload. Exclusion verification was
unavailable. The installer verified all 22 FFVI payload files and
preserved 28 protected file states.

Installed DLL SHA-256
`5adbc070f66f05a2877d8783f0e4d9c4a31a1532abe54d4119fcf8ffa80b41f5`.
Receipts are in `build_check/ff6-fishing-native-confirm-20261230`.

## December 30 FFVI fishing handoff and native contacts

The focused build verified 79 embedded resources. The native Autowalk,
FFVI story runtime, and scene timing checks reproduced the beach handoff,
stalled route recovery, and one native interaction each for the fastest
fish and Cid with Auto-interact off. The Cid fixture left the dialogue
open for manual advancement. The Solitary Island route fixture passed
39 assertions.

The smoke host resolved all 47 exports and loaded image
`6B354C46/028DD000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload. Exclusion verification was
unavailable. The installer verified all 22 FFVI payload files and
preserved 28 protected file states. Gameplay timing remains unconfirmed.

Installed DLL SHA-256
`6d863a16367211ee7846bf6c3ad702328bd3462056712a4a328dbbf36be4cae6`.
Receipts are in `build_check/ff6-fishing-contact-20261230`.

## December 30 FFVI moving fish chase

The focused build verified 79 embedded resources. The native Autowalk
fixture followed the fastest fish past the previous interaction stance,
recovered from a transient route miss, turned toward a new adjacent contact
and sent a single native Confirm. The FFVI guide owner retired a late route
after a catch and resumed toward Cid. The scene and input fixtures passed.
The Solitary Island fixture passed 39 assertions, including two displaced
fish positions in the native move area.

The smoke host resolved all 47 exports and loaded image
`6B3548F5/028DD000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload. Exclusion verification was
unavailable. All 22 installed FFVI hashes matched, and 28 protected file
states were preserved. The game was closed during installation. Gameplay
timing remains unconfirmed.

Installed DLL SHA-256
`409aed3000fce2c5974ef446e2aa7428e4780b40d703aed1a456d2e9d4984f3a`.
Receipts are in `build_check/ff6-fish-chase-20261230`.

## December 30 mixed guide routes, fish names and speaker handoffs

The final focused build verified 79 embedded resources. The shared guide
controller covered 45 native receipts and 47 directional starts. The
Solitary Island replay passed 37 assertions under the production Shift+G
policy. The NPC label checks passed in all six games, including all twelve
fish locales. The FFVI Dream, Cyan/Zozo, Yeti, later Opera and Mobliz route
fixtures passed. The route worker passed with 131 manual crossings and 101
direction restrictions, including the 16 previously reviewed factory
crossings. The scanner and dialogue appearance fixtures passed.

The smoke host resolved all 47 exports and loaded image
`6B354275/028DC000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload. Exclusion verification was
unavailable. The installed FFVI payload matched all 22 hashes and
preserved 28 protected file states. FFVI was the only installed Steam game
in the series. The game was closed during installation. Natural gameplay
confirmation is pending.

Installed DLL SHA-256
`6745dad9f4bbe2189458b9bf720451c5fd2c497acbe8a442d1d90b7d93666288`.
Receipts are in `build_check/ff6-visual-followup-20261230/verified`.

## December 30 FFVI summit and shared interaction guidance

The focused build verified 79 embedded resources and passed both FFV
progression replays, with 267 and 272 route legs and zero unresolved
contacts. Nine additional checks covered the exact NPC handoff, all-game
browse and interaction cues, Autowalk, the puzzle guide, the Floating
Continent and Solitary Island routes, and FFVI animation and appearance.
The native source audit matched all 83 scene bindings in twelve locales.
The appearance audit verified 667 catalogue keys in all twelve locales.

The smoke host resolved 47 exports and loaded image
`6B353471/028DA000`. Defender definitions 1.469.40.0 reported zero
detections in the exact 22-file payload. Exclusion verification was
unavailable. Installation completed after FFVI closed. The installer
verified all 22 installed payload files and preserved 28 protected file states.

Installed DLL SHA-256
`748136a93f0ebf396d3e7367ee6ee7cc21e72a32bd1d98955e87b504bb0db20d`.
Receipts are in `build_check/interaction-summit-20261230`.

## December 30 all-game guidance handoffs

The speech audit found no follow-up guide commands in 705 source and data
inputs and verified 177 localized recipe strings. Ten focused checks passed,
including native Autowalk, FFII gate journeys, the FFIII form controller,
FFV timing, FFVI Storyline and 14 Floating Continent production routes.

The build verified all 79 resources. The smoke host resolved 47 exports
and loaded image `6B351DFE/028E0000`. Defender definitions 1.469.40.0
reported zero detections on the exact 22-file payload. Exclusion verification
was unavailable. All installed FFVI payload hashes matched and 28 protected
file states were preserved. FFI–V have no game executables at the established
Steam targets. The FFV folder contains residual mod files. Gameplay
confirmation is pending.

Installed DLL SHA-256
`5d1232fe551dccde9ad71056185d4139c6a68e5413daa26a22569264ca91e3b1`.
Receipts are in `build_check/guidance-continuation-20261230`.

## December 30 FFVI escape guide, Pathfinder and Snort

The focused build passed battle feedback, navigation speech and both the
FFVI story model and controller checks. The production routes passed 99
steps in 14 Floating Continent cases. The all-six browse check and the
three vehicle route checks passed. The Save Point listing check uses the
successful detour recorded in the playthrough log as input to the browse
summary.

The build verified all 79 embedded resources. The smoke host resolved
47 exports and logged candidate image `6B3514C4/028E9000`. Defender
definitions 1.469.40.0 reported zero detections across the exact 22-file
payload. Exclusion verification was unavailable. The FFVI installation
matched all 22 hashes and preserved 28 protected file states. Gameplay
confirmation is pending.

Installed DLL SHA-256
`1fd5e46bde7d8599e2dcb4d28a5bbdc8886729e019ef4e60c83e4159240a83ae`.
Receipts are in `build_check/ff6-snort-pathfinder-20261230`.

## December 29 FFVI Floating Continent switch contact

The regenerated FFVI bake passed its collision round trip. Comparison
with the preceding bake verified four switch contact changes and identical
remaining map records. The production routes passed 99 steps in 14 cases.
The Pathfinder speech and native Autowalk checks also passed.

The build verified all 79 embedded resources. The smoke host resolved
47 exports and logged DLL image `6B34065C/028E9000`. Defender definitions
1.469.20.0 reported zero detections across the exact 22-file payload.
Exclusion verification was unavailable. Local FFVI installation matched
all 22 hashes and preserved 28 protected file states.

Installed DLL SHA-256
`03c5c45a181ec26c4674924ebf54af287cd09c7fce432b68fa251bf1a3fd7d64`.
Receipts are in `build_check/ff6-floating-switch-contact-20261229`.

## December 29 FFVI live chest identification

The navigation speech check recognized both live chest targets from the
player's log. The production replay passed 88 steps across 12 cases,
including the reported player position and the story-gate filter.

The build verified 79 embedded resources. The smoke host resolved all
47 exports and logged DLL image `6B33FF4B/028EA000`, matching the
candidate's link timestamp and image size. Defender definitions 1.469.20.0
reported zero detections in the exact 22-file payload. Exclusion
verification was unavailable. The installed FFVI files matched all 22
payload hashes and preserved 28 protected file states.

Installed DLL SHA-256
`adffa76b4b3742e22a51b0301b58a6e20fc2bbf27188e64209c60440bace95c1`.
Receipts are in `build_check/ff6-floating-continent-live-actors-20261229`.

## December 29 FFVI standard chest gate label

The Floating Continent route and navigation speech checks verified the
standard **Story gated** label and the existing gate filter. The focused
build verified 79 embedded resources and the smoke host resolved all 47
exports. Defender definitions 1.469.20.0 reported zero detections in the
22-file payload. Exclusion verification was unavailable. FFVI installation
matched all 22 payload hashes and preserved 28 protected file states.
Natural-play confirmation is pending.

Installed DLL SHA-256
`727fa9417f2719db978664ef7fa9c934aade8f8b976b31ab492876f1217cd085`.
Receipts are in `build_check/ff6-floating-continent-gate-label-20261229`.

## December 29 FFVI Floating Continent Pathfinder gates

The focused build verified 79 embedded resources. The navigation speech
check exercised the selected chest commands and gate labels. The story
controller and production route replay passed, including the story-gate
filter and 88 journey steps.

The smoke host resolved all 47 exports and verified the boot log.
Defender definitions 1.469.20.0 reported zero detections in the exact
22-file payload. Exclusion verification was unavailable. The FFVI
installation matched all 22 payload hashes and preserved 28 protected
file states. Natural-play confirmation is pending.

Installed DLL SHA-256
`6eb29703276d4f9312eba576ffca3c3b7d21dea3250ae9c8ba8676d301f17f76`.
Receipts are in `build_check/ff6-floating-continent-pathfinder-20261229`.

## December 29 FFVI Floating Continent treasure

The focused build verified all 79 embedded resources. The production
route replay passed 88 steps across 12 cases. The story controller check
and all 12 chest status translations passed.

The smoke host resolved all 47 exports and verified the boot log.
Defender definitions 1.469.20.0 reported zero detections across the
22 exact staged files. Exclusion verification was unavailable. The FFVI
installation matched all 22 payload hashes and preserved 28 protected
file states. Natural-play confirmation is pending.

Installed DLL SHA-256
`708f91f8782055c5eec198478046c3cf5a5ac5951434dd0eff1d128aab896701`.
Receipts are in `build_check/ff6-floating-continent-chests-20261229`.

## December 29 FFVI fastest-fish guide

The focused build verified 79 embedded resources. The Solitary Island replay
passed 36 route assertions. Native Autowalk, scene timing and FFVI story
controller checks passed. The catch checks exercised Auto-interact off,
an ordinary fish under the cursor, a moving fast fish, native readiness and
cancellation of a pending catch.

The smoke host verified all 47 exports and its boot log. Defender definitions
1.469.20.0 reported zero detections across the exact 22-file payload.
Exclusion verification was unavailable. The FFVI installation matched all
22 hashes and preserved 28 protected file states. Natural-play confirmation
remains open.

Installed DLL SHA-256
98557417b5c9f76141248a2853a03a1bd5f5504290bcb306fcee68aeda681460.
Receipts are in build_check/ff6-fast-fish-20261229.

## December 29 Game Over, FFVI scenes, fishing and Floating Continent

The final build matched all 79 embedded resources. The modal replay covered all
six Windows titles. The FFVI checks covered the new field and battle animation
cues, optional Cid recovery, 35 Solitary Island route assertions and 66
Floating Continent journey steps. The new inventory check verified the
Blackjack return and save-room edges in the existing bake.

The isolated smoke host forwarded all 47 exports and produced its boot log.
Defender definitions 1.469.20.0 reported zero detections across the 22 exact
payload files. Exclusion verification was unavailable. The local FFVI
installer matched all 22 hashes and preserved 28 protected file states.
FFVI was the available installation. Natural-play confirmation remains open.

Installed DLL SHA-256
3c488f7f1971cc2f02205b397301f832161e15f382050df9e4d83503f3a56726.
Receipts are in build_check/ffpr-floating-continent-cid-20261229.

## December 29 FFVI Esper Cave and Thamasa animation timing

The focused build verified all 79 embedded resources. The scene replay
passed 35 Esper Cave and 23 Thamasa confrontation cues, with exact
first-clock dispatch, fade suppression and catalog checks in all twelve
locales. The isolated smoke host forwarded all 47 exports and verified
the boot log. Defender definitions `1.469.15.0` found zero threats in
the 22 exact payload files. Exclusion verification was unavailable. FFVI
installation matched all 22 hashes and preserved 28 protected file states.
Audible timing in normal play remains open.

Installed DLL SHA-256
`7906d090fc4ef91545e6b07d47cacc1a45648f9e5df0bf2862445cb1b011c208`.
Receipts are in `build_check/ff6-esper-thamasa-animation-20261229`.

## December 29 FFVI Esper Cave Autowalk handoff

The focused build verified all 79 embedded resources. The Esper Cave
replay passed 45 assertions, 29 guide legs and 76 selected-chest legs.
The replay of the reported handoff reached a safe wait stance, took a
second sample with the path still occupied and finished at the original
chest after it cleared. The native Autowalk fixture passed the sighting
handoff, wait and automatic continuation cases. Natural-play confirmation
and in-game timing remain open.

The isolated smoke host forwarded all 47 exports and verified the boot
log. Defender definitions `1.469.15.0` reported zero detections on the
22 exact payload files. Exclusion verification was unavailable. The FFVI
installer matched all 22 hashes and preserved 28 protected file states.

Installed DLL SHA-256
`8d21c5b219d67a0979dee4eba006293e24898be4fafa2aa28d4f386554e481cf`.
Receipts are in `build_check/ff6-esper-cave-autowalk-20261229`.

## December 29 FFVI Esper Cave sighting wording

The focused build matched all 79 embedded resources. The three early
descriptions use anonymous wording in all twelve locales. The scene
replay passed all 22 Esper Cave entries and the smoke host verified all
47 exports and the boot log. Defender definitions `1.469.15.0` reported
zero detections on the exact 22-file payload. Exclusion verification was
unavailable. FFVI installation matched all 22 hashes and preserved 28
protected file states. Natural-play confirmation remains open.

Installed DLL SHA-256
`262a39643d0f6a3af18c263750db66e71c9ea6b5dd448d3afaf8f4407e0857a4`.
Receipts are in `build_check/ff6-esper-cave-sighting-20261229`.

## December 29 FFVI Esper Cave chest routes and descriptions

The focused build verified all 79 embedded resources. Esper Cave passed
44 assertions, the existing 29 guide legs and 64 selected-chest legs with
no failures. The native Autowalk regression passed the exact Gimmick
handoff and the retained input, battle and transition cases. The scene
replay passed all 22 new entries, and the FFVI Storyline fixture passed 485
checks and 597 production legs with zero worker-native calls. These are
offline results. Gameplay and frame timing remain unconfirmed.

The isolated smoke host resolved and forwarded all 47 exports and verified
the boot log. Defender definitions `1.469.15.0` reported zero detections on
the 22 exact unsigned payload files. Exclusion verification was unavailable.
The FFVI installer matched all 22 file hashes and preserved 28 protected
file states. The previous build is recoverable from `bebb0eae` using the
documented focused build and installer.

Installed DLL SHA-256
`21670f16bb953bdbf2cd26b2be6f5f49f2ae82e1d7806e7fa1c383ddd2102538`.
The previous installed DLL SHA-256 was
`737780bb3df4b61570f44f2d4702fc81e2c86268e0c005542392767916d23131`.
Receipts are in `build_check/ff6-esper-cave-20261229`.

## December 29 FFVI Thamasa and Esper Cave

The focused build verified 79 embedded resources. The scene replay covered
36 new cues, the encounter speech test passed both spoiler settings, and
the FFVI merchant audit passed 26,568 labels across twelve locales. The
Storyline fixture passed 485 checks and 597 production route legs with
zero worker-native calls. The Esper Cave check passed 34 assertions and
29 real-bake legs, including the entrance report, all three bridges,
both treasure branches and the final meeting.

The isolated smoke host resolved all 47 exports and verified forwarding
and the boot log. Defender definitions `1.469.15.0` reported zero
detections on the 22 exact unsigned payload files. The exclusion query
was unavailable. The FFVI installer verified all 22 installed file hashes
and preserved 28 protected file states. Playback during natural play
remains open.

Installed DLL SHA-256
`737780bb3df4b61570f44f2d4702fc81e2c86268e0c005542392767916d23131`.
The previous installed DLL SHA-256 was
`73a991cbaf4231bd315768fab367dd45dfa9db36cc47eb5947a6412d11ab6366`.
Receipts are in `build_check/ff6-thamasa-fire-20261229`.

## December 28 FFVI Esper focus, voyage and Thamasa

The Esper focus, scene timing, entity scanner and FFVI Storyline checks
passed. The focused build matched all 79 embedded resources to their
inputs. The isolated DLL smoke test resolved and forwarded all 47
exports and verified the boot log.

Defender reported zero detections on the exact 22-file unsigned payload.
The exclusion query was unavailable. The FFVI installation matched all
22 payload hashes and preserved 28 file states, including saves and settings.

Installed DLL SHA-256
`73a991cbaf4231bd315768fab367dd45dfa9db36cc47eb5947a6412d11ab6366`.
The previous DLL SHA-256 was
`59f63991eb0464be3cc379e5e078c1dfc7a206f684b651c28f82e787fbde9bac`.
Receipts are in `build_check/ff6-albrook-thamasa-20261228`.

## December 28 FFVI Palace scenes and battle feedback

The scene timing, timer readout and battle feedback checks passed. The
focused build verified 79 embedded resources. The isolated DLL smoke test
resolved and forwarded all 47 exports and verified the boot log.

Defender reported zero detections on the exact 22-file unsigned payload.
The exclusion query was unavailable. Installation matched those 22 hashes
and preserved 28 protected file states, including saves and settings.

Installed DLL SHA-256
`59f63991eb0464be3cc379e5e078c1dfc7a206f684b651c28f82e787fbde9bac`.
The previous DLL SHA-256 was
`392905b45bdc4ea133ff376366bf3d9d159f911ee9f648ea035e03a3e6a8d081`.
Receipts are in `build_check/ff6-palace-scenes-20261228`.

## December 28 FFVI timed Palace tour

The production route replay reached all 24 soldier contacts in 46 route
legs and 542 walking steps. The FFVI story model, native guide runtime,
and Storyline regressions passed. The build verified all 79 embedded
resources against their inputs. The isolated smoke test resolved all 47
exports and verified forwarding and boot logging.

Defender completed its scan of the exact 22-file unsigned payload with
zero detections. The exclusion query was unavailable. Local deployment
matched all 22 payload hashes and preserved 28 file states, including
settings and saves.

Installed DLL SHA-256
`392905b45bdc4ea133ff376366bf3d9d159f911ee9f648ea035e03a3e6a8d081`.
The prior installed DLL SHA-256 was
`cddbf32a0ae101df0221d84ef9c81c2d90f67aef108f3f8a8d54f4e3f9cf6542`.
Receipts are in `build_check/ff6-palace-tour-20261228`.

## December 28 FFVI Vector save-session fix

The navigation speech, Autowalk native input and save/load checks passed.
FFVI Storyline passed 483 checks over 595 production legs with zero
worker-native calls. The build verified 79 resources and isolated smoke
verified all 47 exports and boot logging.

Defender reported zero detections on the 22 files in the exact unsigned
payload. The exclusion query was unavailable and the exact scan
completed. All 22 installed hashes matched and 28 protected file states
were preserved, including settings and saves.

Installed DLL SHA-256
`cddbf32a0ae101df0221d84ef9c81c2d90f67aef108f3f8a8d54f4e3f9cf6542`.
The prior installed DLL SHA-256 was
`bbde4ce0a48f34eeb1be9fe03c6171df1b0a48790b18a5903996415f1fe9b968`.
Receipts are in `build_check/ff6-vector-session-20261228`.

## December 28 FFVI Palace Storyline

FFVI Storyline passed 483 checks and 595 production legs with zero
worker-native calls. The story model verified 670 physical identities.
The Autowalk, story runtime, Puzzle Guide and Palace classification
checks passed. The build verified 79 embedded resources and the
isolated smoke test resolved all 47 exports.

Defender reported zero detections on the 22 files in the exact unsigned
payload. All 22 installed hashes matched and 28 protected file states
were preserved, including settings and saves. The exclusion query was
unavailable and the exact scan completed successfully.

Installed DLL SHA-256
`bbde4ce0a48f34eeb1be9fe03c6171df1b0a48790b18a5903996415f1fe9b968`.
The prior installed DLL SHA-256 was
`0084a46fb1275d68543f71dd75ccb256de72db0149f9c4d538e9fff34d39f432`.
Receipts are in `build_check/ff6-palace-storyline-20261228`.

## December 28 FFVI Storyline trace

The native Autowalk check passed, including the accepted route, movement
and differing native transfer trace. The FFVI Storyline check passed
478 checks and 591 route legs with zero worker-native calls. The build
verified 79 embedded resources and the isolated smoke test resolved all
47 exports.

Defender definitions `1.469.7.0` reported zero detections on the 22 exact
payload files. The payload is unsigned and the exclusion query was
unavailable. All 22 installed payload hashes matched and 28 protected
file states, including settings and saves, were preserved.

Installed DLL SHA-256
`0084a46fb1275d68543f71dd75ccb256de72db0149f9c4d538e9fff34d39f432`.
The prior installed DLL SHA-256 was
`c6c91d95b89117b4d8b4c1d9c66a57a73f4e369bcc6eede79911d213c0f90995`.
Receipts are in `build_check/ff6-storyline-trace-20261228`.

## December 28 FFVI Vector continuation and crown memory

The final build passed the native Autowalk and battle visual checks.
The FFVI Storyline replay passed 478 checks and 591 production route
legs with zero worker-native calls. The build verified 79 embedded
resources and the isolated smoke host resolved all 47 exports.
Defender definitions `1.469.7.0` reported zero detections on the 22
exact payload files. The payload is unsigned and the exclusion query
was unavailable. The FFVI install matched all 22 payload hashes and
preserved 28 protected file states, including settings and saves.

Installed DLL SHA-256
`c6c91d95b89117b4d8b4c1d9c66a57a73f4e369bcc6eede79911d213c0f90995`.
The Vector source checkpoint
`e49299f900389ea8b977a33ff940e9b7be68d90b` and the crown memory source
`b5a74718117edeaa758324f7b731a28f0ea8f8ce` were verified on GitHub.
The previous installed DLL SHA-256 was
`2a3034c3c9a6789e5b4ebe579e811ea9ad49f6754e75e06f24f790ab452c7064`.
Receipts are in `build_check/ff6-vector-continuation-20261228`.

## December 28 FFVI individual statue targets

The battle focus and enemy identity checks passed. The build verified
79 embedded resources and the isolated smoke host resolved all 47
exports. Defender definitions `1.469.7.0` reported zero detections on
the 22 exact payload files, with stable hashes. The payload is unsigned
and the exclusion query was unavailable. The FFVI installation matched
all 22 payload hashes and preserved 28 protected file states.

Installed DLL SHA-256
`2a3034c3c9a6789e5b4ebe579e811ea9ad49f6754e75e06f24f790ab452c7064`.
Source checkpoint `084822eba603f805e56c59dad57b53ae0d67f4d8` was verified
on GitHub. The previous installed DLL SHA-256 was
`6c6b8ace5ffed65e506a1ee8943e3c315fdcf5c7deb5a43c13130ce35fa6aaf9`.
Receipts are in `build_check/ff6-statue-targets-20261228`.

## December 28 FFVI finale statue tiers

The battle visual replay, 79 embedded resources, and the isolated
47-export smoke test passed. Defender definitions `1.469.7.0` reported
zero detections for all 22 staged files. Their hashes were unchanged.
The payload is unsigned and the exclusion query was unavailable. The
FFVI installation matched all 22 files and preserved 28 protected states.

Installed DLL SHA-256
`6c6b8ace5ffed65e506a1ee8943e3c315fdcf5c7deb5a43c13130ce35fa6aaf9`.
Source checkpoint `96e709aa5a5c7816951a27e422de4488cc39cec6` was verified
on GitHub. The previous installation used DLL SHA-256
`29dbf639741870e459193f4e2183599657c30b89df9adf4bd6ea2c535aa11c25`.
Receipts are in `build_check/ff6-finale-tiers-20261228`.

## December 28 FFVI Sealed Gate and Blackjack descriptions

The scene timing and dialogue appearance checks, 79 embedded resources,
and the isolated 47-export smoke test passed. Defender definitions
`1.469.7.0` reported zero detections for the 22 staged files. The
unsigned payload retained its hashes and the exclusion query was
unavailable. The verified FFVI install matched the staged payload and
preserved all 28 protected states, including settings and saves.

Installed DLL SHA-256
`29dbf639741870e459193f4e2183599657c30b89df9adf4bd6ea2c535aa11c25`.
Source checkpoint `056628f8779ea9cfee1c87e2ae7b1b042059bbd1` is verified
on GitHub. The previous DLL was
`d9e37fcad3726b9f70397a517b159cc30cf118ab6fe94de8e7b50a4d9e08c21e`.
Receipts are in `build_check/ff6-sealed-gate-crash-descriptions-20261228`.

## December 28 FFVI Espers, Sealed Gate and Vector

All five focused checks, 79 embedded resources and the isolated 47-export
smoke test passed. Defender definitions `1.467.206.0` reported zero
detections for the 22 staged files and their hashes were unchanged. The
payload is unsigned and the exclusion query was unavailable. The FFVI
installation matched all 22 scanned files and preserved 28 protected
states, including settings and saves.

Installed DLL SHA-256
`d9e37fcad3726b9f70397a517b159cc30cf118ab6fe94de8e7b50a4d9e08c21e`.
Source and fixture checkpoint `59a0ba60a4daca420b8a3cd0cdcac0e056b51351`
was verified on GitHub. The previous installation used checkpoint
`87af8523eb837793c06efe0397f6855ee470317a` and DLL SHA-256
`7cc945f4b6c0a12b1cc415733d4e1127b100f21d218d478e789e89dd89f931f9`.
Receipts are in `build_check/ff6-esper-gate-vector-20261228`.

## December 28 FFVI Tool speech

Three focused battle checks, 79 embedded resources and the isolated
47-export smoke test passed. Defender definitions `1.467.206.0` reported
zero detections for all 22 staged files. Their hashes were unchanged.
The payload is unsigned and the exclusion query was unavailable. The FFVI
installation matched all 22 scanned files and preserved 28 protected
states, including settings and saves.

Installed DLL SHA-256
`7cc945f4b6c0a12b1cc415733d4e1127b100f21d218d478e789e89dd89f931f9`.
Source checkpoint `3b5cd08c668d5123c830c773ed3aa36bbe32b5ee` was verified on GitHub.
The previous deployment used checkpoint `ba49b5a8e877f81404546db62c9746373cd676f8`
and DLL SHA-256 `0ffb9465f5e354f8030fc97e0bd3bcac5ccda0da24c28f75bc6d2beef996ca6a`.
Receipts are in `build_check/ff6-tools-speech-20261228`.

## December 23 FFVI opened chests and return routes

Five focused checks, 79 embedded resources and the isolated 47-export smoke
test passed. Defender definitions `1.467.141.0` reported zero detections
across the 22 staged files with unchanged hashes. The payload was unsigned
and the exclusion query was unavailable. The FFVI installation matched all
22 scanned files and preserved 28 protected states, including settings and
saves.

Installed DLL SHA-256
`0ffb9465f5e354f8030fc97e0bd3bcac5ccda0da24c28f75bc6d2beef996ca6a`.
Source checkpoint `5986fef476c4550d97b0177389a6d27eb89238a6` was verified on GitHub.
The previous deployment used checkpoint `4806cbf3eb2ee828ba19770cbe35a05f274fea21`
and DLL SHA-256 `6b54f94a6297768ebf3a36574e8d8102a185a20f5f462aef71102c3e6833b34e`.
Receipts are in `build_check/ff6-sealed-gate-return-20261223`.

## December 23 FFVI Sealed Gate Autowalk announcements

Five focused checks, 79 embedded resources and the isolated 47-export
smoke test passed. Defender definitions `1.467.141.0` reported zero
detections across the 22 staged files with unchanged hashes. The payload
was unsigned and the exclusion query was unavailable. The FFVI installation
matched all 22 scanned files and preserved 28 protected states.

Installed DLL SHA-256
`6b54f94a6297768ebf3a36574e8d8102a185a20f5f462aef71102c3e6833b34e`.
Source checkpoint `ea41b294c88471b3f7855f1e30aa2c54ac6b4555` was verified on GitHub.
The previous deployment used source checkpoint `d00088b436e896b3283da59c8559964d8ec31193`
and DLL SHA-256 `7c74d2ef4e48e67e647031e36ea1f1737d1ec60000d39cdff475e7c913f2d490`.
Receipts are in `build_check/ff6-sealed-gate-autowalk-speech-20261223`.

## December 23 FFVI direct B2 quick-load

Six focused checks, 79 embedded resources and the isolated 47-export smoke
test passed. Defender definitions `1.467.141.0` reported zero detections
across the 22 staged files with unchanged hashes. The payload was unsigned
and the exclusion query was unavailable. The FFVI installation matched all
22 scanned files and preserved 28 protected states, including settings and
saves.

Installed DLL SHA-256
`7c74d2ef4e48e67e647031e36ea1f1737d1ec60000d39cdff475e7c913f2d490`.
Source checkpoint `abc9674ff79d26dd207e779d3c5fdd4a7033f043` was verified on GitHub.
The previous deployment used source checkpoint `187b763f8897ae2cdac17bbf4eb82a3cf74def41`
and DLL SHA-256 `fcbbfdaab38b4679d4388832d21efe731011c04e791799a3101481a878fa27b0`.
Receipts are in `build_check/ff6-sealed-gate-quickload-20261223`.

## December 23 FFVI bridge crossings and puzzle pings

Eight focused checks, 79 embedded resources and the isolated 47-export
smoke test passed. Microsoft Defender definitions `1.467.141.0` reported
zero detections for all 22 staged files. Their hashes were unchanged.
The payload was unsigned and the exclusion query was unavailable.
The FFVI installation matched all 22 scanned files and preserved 28
protected states, including settings and saves.

Installed DLL SHA-256
`fcbbfdaab38b4679d4388832d21efe731011c04e791799a3101481a878fa27b0`.
Source checkpoint `2642e6885b2fd27f97b0fc459c289f647b7154ff` was verified on GitHub.
The previous deployment used source checkpoint `f12a02d43f6c04d8a074e486619c7df217a97dec`
and DLL SHA-256 `fbb363dfd72cba63bdf92fe52049f93ce3ae3b9b2cc464aa0903241ba736ae46`.
Receipts are in `build_check/ff6-sealed-gate-guidance-audio-20261223`.

## December 23 FFVI continuous Sealed Gate timing

The five focused checks, 79 embedded resources and isolated 47-export
smoke test passed. Microsoft Defender definitions `1.467.141.0` reported
zero detections across all 22 staged files with unchanged hashes. The
payload was unsigned, and the exclusion query was unavailable.
The FFVI Steam installation matched all 22 scanned files and preserved
28 protected states, including settings and saves.

Installed DLL SHA-256
`fbb363dfd72cba63bdf92fe52049f93ce3ae3b9b2cc464aa0903241ba736ae46`.
Source checkpoint `78f6df7a5c841b56e6cc42c18eddcdc416dab487` was verified on GitHub.
The previous deployment used source checkpoint `9505333c5fd5160f58d9b04db25c77dd46c523db`
and DLL SHA-256 `1eae876e922cdae422fc1b50b587f8ea3a8f9a41eec8c179301b029827e1499c`.
Receipts are in `build_check/ff6-sealed-gate-continuous-20261223`.

## December 23 FFVI bidirectional Sealed Gate routing

The four focused fixtures, all 79 embedded resources, and the isolated
47-export smoke test passed. Microsoft Defender definitions `1.467.141.0`
reported zero detections across the 22 exact staged files. Defender
exclusion verification was unavailable. The local payload was unsigned.
The guarded FFVI install verified 22 payload hashes and 28 protected states.

Installed DLL SHA-256
`1eae876e922cdae422fc1b50b587f8ea3a8f9a41eec8c179301b029827e1499c`.
Previous installed DLL SHA-256
`8c9f16ada89c65b0da43787d580431ce31d85e0eccfffee7dfe85b1ed2a6ffca`.
Receipts are in `build_check/ff6-sealed-gate-input-20261223`.

## December 23 FFVI Sealed Gate chests

The focused build and three navigation fixtures passed. The build verified
79 embedded resources and the isolated smoke host resolved all 47 exports.
Microsoft Defender definitions `1.467.133.0` reported zero detections across
the 22 exact staged files. Defender exclusion verification was unavailable.
The local payload was unsigned. All 22 installed hashes and 28 protected file states
matched in the verified FFVI Steam installation.

Installed DLL SHA-256
`8c9f16ada89c65b0da43787d580431ce31d85e0eccfffee7dfe85b1ed2a6ffca`.
Previous installed DLL SHA-256
`809e3ac85fdf315a492d345b896f2a8b7e312d0c56081a65ea2d7f2f1c1b29f5`.
Receipts are in `build_check/ff6-sealed-gate-chests-20261223`.

## December 23 FFVI Imperial Observation Post

The focused deployment installed FFVI DLL SHA-256
`809e3ac85fdf315a492d345b896f2a8b7e312d0c56081a65ea2d7f2f1c1b29f5`.
The build verified 79 embedded resources and the isolated host resolved all
47 exports. Microsoft Defender definitions `1.467.133.0` reported zero
detections on 22 exact staged files with stable hashes. The exclusion
query was unverified and no local signing certificate was available.
All 22 installed payload hashes and 28 protected file states matched.
Local receipts are under `build_check/ff6-observation-post-20261223`.

## December 23 FFVI airship party destinations

The focused FFVI deployment installed DLL SHA-256
`f49cc8f880f585bd890d25827cdcded29ce29ddde689883fb56888deab91f826`.
The isolated host resolved all 47 exports. Microsoft Defender definitions
`1.467.133.0` reported zero detections on 22 exact staged payload files with
stable hashes. The exclusion query was unverified and no local signing
certificate was available. All 22 installed payload hashes and 28 protected
installation states passed verification. Local receipts are in
`build_check/ff6-airship-party-20261223`.

## December 10 FFV Phoenix Tower, Island Shrine and vehicle speech

The 29,793,280-byte DLL has SHA-256
`73f760366032e8da55210af3d72d82bf08a0dc86bce1cb7b7c49c939cda97131`.
Ten focused checks passed, including the Phoenix transfer, the Island
Shrine pickups, all six landing-guide fixtures and the 12-language NPC
label check. The build verified all 79 embedded resources and the smoke
host resolved all 47 exports.

Microsoft Defender definitions `1.465.33.0` reported no detections in
the 22 exact payload files. Their hashes were unchanged. Windows denied
exclusion inspection and no signing certificate was available. Both
Steam installations verified all 22 payload hashes and 27 protected
installation paths. All seven FFV and eight FFVI save hashes were
preserved. Receipts are in `build_check/vehicle-cues-black-chocobo-20261210/`.

## December 10 FFV Pyramid quicksave timing

Source `41cceba645a16474e443b1b00c47e04e26b94e2f` produced DLL SHA-256
`f40acf9967cc41cb3ac48a383577b13a4b11c53fb053a08eeff13d82e313fc0e`.
The focused build verified 79 embedded resources. The 207 owner cases,
182 Pyramid route assertions, native state, Castle Exdeath and Autowalk
checks all passed. The isolated smoke test resolved 47 exports.

Defender definitions `1.465.30.0` found no threats in 22 staged files.
Their hashes were unchanged. The exclusion query returned access denied
and no signing certificates were available. The canonical installer
updated FFV at 04:43 Pacific time. All 22 installed files and 27
protected states matched their verification records. The build, scan
and install receipts are under `build_check/ffv-pyramid-quickload-20261210`.

## December 10 FFV timed Pyramid floor

Source `2f519f38dde1cd9bb55b4961a5bfa3e3639540d7` produced DLL SHA-256
`8155bb646221c2632ed7c23e64a198a0d5b004d66c194c2bf9c4c1515e9ba283`.
The focused build verified 79 embedded resources. The 182 Pyramid
assertions and 201 guide-owner cases passed, as did the native Autowalk,
Castle Exdeath, trap, transition, navigation speech, and route worker
checks. The isolated smoke test resolved 47 exports.

Defender definitions `1.465.23.0` reported no threats across 22 exact
staged files. Their hashes were unchanged. The exclusion query returned
access denied and no signing certificates were available. FFV was
updated at 04:20 Pacific time. The installed files matched all 22
payload hashes and all 27 protected states. Receipts are under
`build_check/ffv-pyramid-timing-20261210`.

## December 10 FFV Pyramid treasure routes

Source `42df47d97496f6e7bcdd3472b51bd63d92a5bebf` produced DLL SHA-256
`26fe365502904988bcead667624f265c452cf7848abe034608ec66c76a062454`.
The focused production build verified 79 resources. The Pyramid replay
passed 111 assertions, including approaches from the partly solved 6F
platform and both logged 7F positions. The route worker, both FFV
Storyline replays and the six-game localized NPC checks passed. The
isolated smoke test resolved all 47 exports.

Defender definitions `1.465.23.0` found no threats across the 22 exact
staged files, and their hashes were unchanged after scanning. The
exclusion query returned access denied and no signing certificates were
available. The canonical installer updated FFV at 03:43 Pacific time.
All 22 installed files matched their staged hashes and all 27 protected
states matched their pre-install values. Prism passed its read-only
check. Build, scan and deployment receipts are under
`build_check/ffv-pyramid-treasure-20261210`.

## December 10 FFV rescue, Library roof and NPC labels

Source `9bb0ba3` produced a verified local payload with DLL SHA-256
`1208f867011b2f0c4c9e7a632362d807dc682c174002d5b016c4c3da59ff6d22`.
It includes the earlier Castle Exdeath Autowalk repair. The focused
build verified all 79 embedded resources. Both FFV Storyline replays,
the FFIII replay, the six-game Storyline and NPC checks, and the route
worker passed. The FFV NPC check exercised 15,756 localized labels
including the new Scholar and Mecha Head roles. The isolated host
resolved all 47 exports.

Defender definitions `1.465.23.0` reported zero threats across the 22
exact staged files. All hashes matched after scanning. The exclusion
query returned access denied and no signing certificates were available.
The verified Pyramid build above superseded this staged package and
included the same rescue, roof and label fixes. Receipts are under
`build_check/ffv-rescue-roof-20261210`.

## December 10 puzzle Autowalk and FFV Castle Exdeath

Source `b367a8c` produced the verified DLL with SHA-256
`cd67fd3120c37f912d501600e8c238e56ada226c559e5dea762b9430ca9c5762`.
The 23-check combined build passed before the FFV gameplay follow-up.
The focused production rebuild passed the five affected checks and
verified all 79 embedded resources. The Castle Exdeath route replay
passed 304 assertions over 144 legs. The native guide passed 250
cases and the isolated host resolved all 47 exports.

Defender definitions `1.465.23.0` found no threats in the 22 exact
payload files. The manifest remained byte-identical after the scan.
The exclusion query returned access denied and the machine reported
zero available signing certificates. Steam FFVI was installed with all
22 payload hashes and 27 protected states verified. Steam FFV awaits
process exit. The build, scan and installation receipts are in
`build_check/puzzle-autowalk-20261210`.

## December 9 FFV Castle Exdeath contact and script audit

The [contact and script correction](re/FF5_EXDEATH_20261105.md#december-9-7f-contact-and-script-audit)
is installed in Steam FFV. Main source is `3dd6d38` and FFV delivery is
`60f2d05ccbbfc0418e9193e3c38c4f63d140096a`. The installed DLL SHA-256 is
`1ea1ff3995e234edbb49ebebbc8495757e3ab0e5a8e42d23554abed6a8af4fcd`.
The native source proof matched the 43 field programs, five timing
methods and four placement methods. The build verified 79 resources.
The route replay passed 298 assertions over 140 physical legs, the
guide owner passed 250 cases, and the Autowalk and navigation speech
checks passed. The isolated loader resolved all 47 exports. Defender
definitions `1.465.16.0` found no threats in the 22 payload files. All
22 installed hashes matched and 13 protected file states were retained.
Receipts and the contact replay are in
`build_check/ff5-exdeath-contact-audit-20261209`. Audible timing and the
Autowalk handoff still need gameplay confirmation.

## December 9 FFV Castle Exdeath directional cues and Autowalk

The [directional cue and Autowalk fix](re/FF5_EXDEATH_20261105.md#december-9-7f-directional-cues-and-autowalk)
is installed in Steam FFV. Main source is `8234ecf`, and FFV delivery
revision `d0336e0f440f335ee4f7d3eee99a41b28891f84d` includes the test
harness link fix. The installed DLL SHA-256 is
`3a556b640db4ffd89867b41be3161f1ab989fdce1ef528e91d0d4c2d5b4c51e8`.
The build verified 79 resources. The route replay passed 259 assertions
over 121 physical legs. The native guide passed 248 cases, and the
Autowalk input and navigation speech checks passed. The isolated loader
resolved all 47 exports. Defender definitions `1.465.16.0` found no
threats in the 22 payload files. All 22 installed hashes matched and 13
protected file states were preserved. Receipts are in
`build_check/ff5-exdeath-directions-auto-20261209`. Audible timing and
the native gameplay handoff await confirmation.

## December 9 FFV Castle Exdeath earlier cue

The [cue lead adjustment](re/FF5_EXDEATH_20261105.md#december-9-7f-cue-lead-adjustment)
is installed in Steam FFV. Main source is `b592cb9` and the FFV delivery
revision is `693637e74af43888f9bc27e7175f257792ef8272`. The installed DLL
SHA-256 is `d00724d6535900246360f9d3d1b8752d10e37f41605731e6b0d67c6d059919f8`.
The build verified 79 resources. The route replay passed 247 assertions
over 118 physical legs, and the native guide passed 218 cases. The isolated
loader resolved all 47 exports. Defender definitions `1.465.16.0` found
no threats in the 22 payload files. All 22 installed hashes matched and
13 protected file states were preserved. Receipts are in
`build_check/ff5-exdeath-cue-lead-20261209`. The revised cue awaits
gameplay confirmation.

## December 9 FFV Castle Exdeath spoken timing

The [7F timing fix](re/FF5_EXDEATH_20261105.md#december-9-7f-spoken-direction-and-timing-switch)
is installed in Steam FFV. Implementation checkpoint `21a11f4` and
the updated test harness were built in the FFV delivery checkout at
`c8abc3afe2b7540ab2f3057d12d344c8addde662`. The installed DLL SHA-256 is
`3c4c442751eafe74fc20d24cd1e304417f6d9ddb916744b22b9ae92f2ad8db55`.
The build verified 79 resources. The route replay passed 246 assertions
over 118 physical legs. The native guide passed 218 cases, and the
navigation and sound checks passed. The isolated loader resolved all 47
exports. Defender definitions `1.465.16.0` found no threats in the 22
payload files. All 22 installed hashes matched and 13 protected file
states were preserved. Receipts are in
`build_check/ff5-exdeath-timing-audio-20261209`. Actual screen reader
latency and the timed manual step await gameplay confirmation.

## December 9 FFV Castle Exdeath quicksave guidance

The [7F reload fix](re/FF5_EXDEATH_20261105.md#december-9-7f-quicksave-guidance-recovery)
is installed in Steam FFV. Main source is `7f8c8c6` with verification
at `b8fc611`. Delivery revision `f0d8f16c36f49d29a158c6488c91dc78d97f74ff`
builds on `84054ec`. The installed DLL SHA-256 is
`7a2162d2e32805dcc59fda09355cc3c0329d50294782cc23ca1fcd016d98bb6f`.
The build verified 79 embedded resources, 118 physical route legs,
and 211 guide-owner checks. The isolated loader resolved all 47
exports. Defender definitions `1.465.8.0` found no threats in the
22 files. The installer verified all 22 hashes and preserved 13
protected file states. Receipts are in
`build_check/ff5-exdeath-guide-reload-20261209`. Reload guidance
has passed offline verification and awaits gameplay confirmation.

## December 8 FFV Castle Exdeath moving floor

The [7F guide](re/FF5_EXDEATH_20261105.md#december-8-7f-dismount-and-chest-guidance)
is installed in Steam FFV. Main source is `5020687`. Delivery revision
`84054ecdfbc7d49bab39e6514794a2ce48e1805a` builds on `3c2faa5`.
The installed DLL SHA-256 is
`e576f19674a288ffe1038c9e23d5a176e33fac73c1a0d885f34d14beac35706d`.
The build verified 79 resources, 112 physical route legs, and the
209-case Exdeath owner replay. The isolated loader resolved all 47
proxy exports. Defender definitions `1.463.660.0` found no threats in
the staged 22 files and no matching detection events. The exclusion
query returned access denied. The installer verified all 22 hashes
and preserved 13 protected file states. Receipts are in
`build_check/ff5-exdeath-moving-floor-20261208`. The tone's audible
timing against manual native input needs gameplay confirmation.

## December 8 FFV Forest of Moore chest browse

The [chest browse fix](re/FF5_FOREST_OF_MOORE_20261105.md#december-8-chest-list-and-directions)
is installed in Steam FFV. Main source is `e50e072`. Delivery revision
`3c2faa5b25f628346ed24499860b3cb9d1163231` builds on `8a9461b`.
The installed DLL SHA-256 is
`da5bec80fc39d9187a10898b829b523a69308c2cc8675339ee9085de1b2310da`.
The focused build verified 79 embedded resources and passed 456
assertions. The isolated loader resolved all 47 proxy exports.
Defender definitions `1.463.660.0` found no threats in the exact 22
files and reported zero matching detection events. The separate
exclusion query returned access denied. The installer verified all
22 hashes and preserved 13 protected file states. Receipts are in
`build_check/ff5-moore-chest-list-20261208`. The corrected browse
readout still needs gameplay confirmation.

## December 8 FFV Forest of Moore chests

The [chest route fix](re/FF5_FOREST_OF_MOORE_20261105.md#december-8-chest-routes-through-the-trees)
is installed in Steam FFV. Main source is `c52493e`. The delivery
revision `8a9461b151ecc42e89222663b100825eee19eaf6` builds on the
previous installation at `eb1c367`. The installed DLL SHA-256 is
`6457db2c65a22633d9398c1282c94055167d4fbc93919aa199437f4992535cfc`.
The previous revision and its receipts provide recovery.

The focused build verified 79 embedded resources, passed 128 Forest
of Moore route legs and the all-six Autowalk regressions, and resolved
all 47 exports in the isolated loader. Defender definitions
`1.463.660.0` found no threats in the exact 22 files and reported zero
matching detection events. The separate exclusion query returned
access denied. The installed hashes matched all 22 scanned files
and the installer preserved 13 protected file states, including
saves and settings. Receipts are in `build_check/ff5-moore-chests-20261208`.
Gameplay confirmation is pending.

## December 8 FFV Moore submarine continuation

The [Moore routing and Dive fixes](re/STORYLINE_AUDIT_20261203.md#december-8-ffv-moore-route-and-dive-continuation)
are installed in Steam FFV. Main source is `ffb011b`. The focused
delivery revision `eb1c367ceea5f73918ae093bcc4a201591086389` builds
on the previous installed revision `bc1cd14`. The installed DLL SHA-256 is
`685fa84e1c9ff6004802937aff80b85132949d6d31c91f7ee7d13784bfad584c`.
The previous source revision and receipts provide recovery.

The build verified all 79 resources against the prior installation.
The offline checks passed 38 route requests and the Autowalk input
regressions. The isolated loader resolved all 47 proxy exports. Defender
definitions `1.463.660.0` found no threats in the exact 22 files and
reported zero matching detection events. The separate exclusion query
returned access denied. Every installed file matched the scanned bytes,
and all 13 protected file states matched. Receipts are in
`build_check/ff5-moore-submarine-20261208`. Gameplay confirmation is
pending.

## December 8 FFV Castle Bal moat treasure

The [moat treasure route](MAP_LABELS.md#castle-bal-moat-treasure) is
installed in Steam FFV. Main source is `4a116a1`. The delivery applies that
map change to the prior installed `2407010` at revision
`bc1cd1416158c1fe749444947fc3016a52bb05da`. The installed DLL SHA-256 is
`047ba3ab7b57cff1544ec38b7d78efb6a0ded32aa141075667b1585d338e0826`.
Recovery uses the source and receipts for `2407010`.

The focused build verified 79 embedded resources. Only the FFV map bake
differs from the prior installation. The isolated loader resolved all 47
proxy exports. Defender definitions `1.463.660.0` reported no threats
across the exact 22 files and zero matching detection events. The
separate exclusion query returned access denied. The guarded install
matched all 22 hashes and preserved 13 protected file states, including
saves and settings. Receipts are in
`build_check/ff5-bal-moat-treasure-20261208`. Gameplay confirmation is
pending.

## December 8 FFV submarine map links

The [paired submarine routes](re/STORYLINE_AUDIT_20261203.md#december-8-ffv-submarine-map-links)
are installed in Steam FFV. Main source is `65c0073`. The isolated
delivery applies the fix to the prior installed `6ccb241`, at revision
`2407010085317253c7f287d4a85217b94ce23a70`. The installed DLL SHA-256 is
`83134eb83ce68ac68313edfa015f6f4c9d60823a778e226bf1925f3c04945568`.
Recovery uses the source and receipts for `6ccb241`.

The build passed the paired-world replay, six FFV underwater entrance
checks, the FFIII world journey regression, and the 143 Storyline legs
around Ghido. It verified 79 embedded resources and all 47 proxy exports.
Defender definitions `1.463.660.0` reported no threats across the exact
22 files, with zero matching detection events. The separate exclusion
query returned access denied. The guarded install matched every payload
file and preserved 13 protected file states, including saves and settings.
Receipts are in `build_check/ff5-submarine-links-20261208`. Gameplay
confirmation is pending.

## December 8 FFV stone chamber return

The [Ghido route fix](re/STORYLINE_AUDIT_20261203.md#december-8-stone-chamber-return)
is installed in Steam FFV. Main source is `9bfc1bd`. The isolated build
applies this fix to the previously installed `82eac3a` using delivery
revision `6ccb241b666a7b2a4a267ed41bd73a2c332ee87f`. The installed DLL
SHA-256 is `155c1ba95aad0e96c9dc435ba57fbe7f457af446af68c352b859d981d1528b18`.
Recovery uses `82eac3a` and the focused build, smoke, scan and FFV deploy.

The production replay passed 143 route legs across receipts 117 and 118.
The build verified 79 embedded resources and the smoke test resolved
all 47 exports. Defender definitions `1.463.660.0` reported zero threats
or detection events across the exact 22 files. The separate exclusion
query returned access denied. The guarded install matched all 22 hashes
and preserved 13 protected file states, including saves and settings.
Receipts are in `build_check/ff5-ghido-stone-return-20261208`. Gameplay
confirmation is pending.

## December 7 FFV post-Ghido Storyline return

The [return route fix](re/STORYLINE_AUDIT_20261203.md#post-ghido-storyline-return)
is installed in Steam FFV. The isolated delivery revision is
`82eac3a5f89e65c680914d7a45ce086d286093d7` with DLL SHA-256
`7ea3f2cdbfe4435c580c51572467385c6a1cec228ceeaf1f0514592d562b28ae`.
Recovery uses the previous installed source `d78bdce` and the focused build,
smoke, scan, and FFV deployment sequence. The delivery adds only the B5 and
chamber route data and its replay coverage to that source.

The production replay reproduced the reported failure before the fix and
passed 77 route legs across receipts 117 and 118 after it. The build verified
79 embedded resources, and the isolated smoke test resolved all 47 exports.
Defender definitions `1.463.649.0` reported zero threats or detection events
across the exact 22 files. The separate exclusion query returned access denied.
The guarded install matched all 22 installed hashes and preserved 13 protected
file states, including settings and saves. Receipts are in
`build_check/ff5-post-ghido-20261207`. Gameplay confirmation is pending.

## December 7 FFV submarine return

The [submarine route fix](re/STORYLINE_AUDIT_20261203.md#galufs-world-submarine-return)
is installed in Steam FFV. The route source is `f459e8b` on the verified
project remote. The isolated delivery applied it to the prior installed
`e84ba0b` revision. The installed revision is
`d78bdcea80d9aeca2582e728a793c4ccfe12cab8` and its DLL SHA-256 is
`516f8854f7dacf86919592313c1b4e607ad23b8728e1f4b6a2b827f8e42b9bf4`.

The offline replay passed 59 route requests. The saved-vehicle reader,
79 embedded resource comparisons, and the 47-export smoke test passed.
Defender definitions `1.463.649.0` reported zero threats or detection
events across the exact 22 files. The separate exclusion query returned
access denied. The guarded install matched all 22 hashes and preserved
13 protected states, including settings and saves. Receipts are in
`build_check/ff5-galuf-submarine-20261207`. Gameplay confirmation is pending.

## December 4 NPC interaction names

The [NPC naming correction](re/OBJECT_IDENTITIES.md#december-4-npc-interaction-names)
was installed on both available Steam titles from their verified baselines.

| Game | Recovery revision | Installed revision | Installed DLL SHA-256 |
| --- | --- | --- | --- |
| FFV | `9b9df41` | `e84ba0b088e62520eb80c872d6b2fbf32382cbac` | `551d8321f404b232c8d7d2da82908b59fc2b5d1d0fd4a0a478375c71092425a7` |
| FFVI | `6d484e5` | `030ce0c7737d50650a4343fc10d6aeeb8eaf534c` | `6b44da06ea2cbb6a09855347028b99bfb3bd58f24ab124a0001c89e7ebf166b4` |

Both builds passed the interaction and scanner checks, all 79 embedded
resource comparisons and the 47-export isolated smoke check. The older
FFVI scanner fixture needed the existing worktree reference path before
its world-event assertions could run. The exact 22 files for each title
were scanned with Defender definitions `1.463.601.0` with zero threats or
detection events. The separate exclusion query returned access denied.
The installed hashes matched, and the installer preserved 13 protected
file states for FFV and 14 for FFVI, including saves and settings.
Receipts are in `build_check/npc-interaction-names-20261204` and
`build_check/ff6-npc-interaction-names-20261204`. Gameplay confirmation is
pending.

## December 4 FFVI enemy status update

The FFVI delivery applies the shared visible enemy status changes to the
previously installed `036f8ead` baseline. The source revision is
`6d484e528a0c6234c5288aef8c5f7baaab580e34` and the installed DLL SHA-256 is
`f51552dfac9b79f9866f6ccd226092dd43ec6a0c0f2286badfdc92e7fe84afbc`.

The three battle checks passed, including the all-six native status cue
fixtures. The baseline uses the project's existing worktree correction
to locate the native-name reference files. All 9,480 name checks, 79
embedded inputs and the 47-export isolated smoke test then passed.

Defender definitions `1.463.601.0` reported no threats or detection events
in the exact 22-file payload. The exclusion query returned access denied.
Installed hashes matched all 22 files. The installer preserved 14 file
states, including settings and saves. The exact receipts and recovery
baseline are in `build_check/ff6-enemy-visual-status-20261204`. Gameplay
confirmation is pending. FFV and FFVI were the available Steam installs.

## December 4 FFV Barrier Tower and battle feedback

The FFV delivery adds the Galuf conversation prerequisite, visible enemy
condition announcements and Atomos pull distance to its installed
`b3b13bf` baseline. The source revision is
`9b9df41499d8051160e9383741b5110cd7a6b25a` and the installed DLL SHA-256 is
`d92731048bbcf78c62d4f5a65e89c1000d3eb623cba1ae0e00d2408dbd7bd64b`.

The production planner replayed the sea-floor interaction, the enabled
escape event and the next route from the submarine. Ten legs completed
with zero unresolved contacts and zero owner-only worker calls. All five
focused battle checks, 9,489 native-name checks and the 47-export isolated
smoke test passed. The embedded-input check caught one stale resource in
the incremental build. Rebuilding that generated resource brought all 79
embedded files into byte-for-byte agreement with the verified inputs.

Defender definitions `1.463.601.0` reported no threats or detection events
in the exact 22-file payload. The exclusion query returned access denied.
The guarded installer matched all installed hashes and preserved 13 file
states, including settings and saves. Evidence and the recovery baseline
are recorded in `build_check/ff5-barrier-galuf-20261204`. Gameplay confirmation
is pending.

## December 4 FFV Surgate opt-in requirement

The FFV-only update applies the Surgate spoiler readout from `7ac09c1`
and its replay correction from `7218dcc` to `fefd4e7`. The installed
revision is `b3b13bf99293973e936a56e58bc91265c5e92da8` and the DLL
SHA-256 is `9f6bd71ec5a98c656f9b8c841115611d2f80715110d493783200540e0fa8a99d`.

Browsing and directions passed in both modes from all six approaches.
With Storyline spoilers on, the early Castle Exdeath requirement uses
the existing key in twelve languages. With spoilers off at publication,
the readout is neutral. Unverified story state and the closed lower
library passage also stay neutral. Both barrel variants remain reachable
when their approaches open. The after-Bal and merged-world checks passed
132 and 180 production legs with no unresolved contacts or owner-only
calls on the worker. The entity scanner passed. The checks verified
9,431 native names, 79 embedded resources and all 47 DLL exports.

Defender definitions `1.463.601.0` found no threats or detection events
in the exact 22-file payload. The separate exclusion query returned
access denied. Independent verification matched all installed hashes and
the prior DLL's recovery hash. The installer preserved 13 protected file
states, including settings and saves. The receipts are in
`build_check/ff5-surgate-spoilers-20261204`. Gameplay confirmation is pending.

## December 4 FFV Surgate barrel readout

The local FFV update uses the installed fleet revision `8218e9b` and
the barrel change from `1efa6be`, assembled as
`fefd4e7a51be84373b56fabe99e740332c1730d8`. The DLL SHA-256 is
`8d210fe0470c6bf16e6d36ceeb8b20f9a00b4b49cda6b691aa6746cda55d3764`.

The replay verified the standard unreachable result for browsing and
directions on six approaches while either native blocker is present.
It reached the unopened and opened barrel through the connecting
stairs after both blockers cleared. The after-Bal and merged-world
checks passed 131 and 180 production legs with zero unresolved
contacts. The entity scanner passed, 9,431 native names and 79
embedded resources were verified, and the isolated loader resolved
all 47 exports.

Defender definitions `1.463.601.0` reported no threats or detection
events for the 22 staged files. The separate exclusion query returned
access denied. The installer verified all 22 installed hashes and
preserved 13 protected states, including saves and settings.
Receipts are in `build_check/ff5-surgate-barrel-20261204`. Gameplay
confirmation is pending.

## December 3 FFV fleet gangway Storyline

The local FFV update uses the installed `4b68872` base and the fleet
change from `ae5f5ec`, assembled as
`8218e9b2cd303ab0d5e132fdf07c10a4f618451f`. The DLL SHA-256 is
`58aa666560929ed3e387c6165c5048f6ab09b12e688cbc0d3b76af71e24e7d33`.
Automatic review blocked the combined candidate because the barrel update
was deferred. The verified fleet-only delta contains the encounter route,
its regression replay, and one label translated into all 12 languages.

The replay starts at the logged deck placement. It waits for the moving
patrol, reaches the encounter that blocks the gangway, then reaches the
onward encounter after victory clears the passage. The after-Bal and
merged-world checks passed 121 and 180 production legs with zero
unresolved contacts. The below-deck approach also passed. The entity
scanner passed, 9,431 native names and 79 embedded resources were
verified, and the isolated loader resolved all 47 exports.

Defender definitions `1.463.592.0` reported no threats or detection
events for the 22 staged files. The separate Defender exclusion query
returned access denied. The installer verified all 22 installed hashes
and preserved 13 protected file states, including saves and settings.
Receipts are in `build_check/ff5-fleet-only-20261203`. Gameplay
confirmation is pending.

## December 3 FFV Surgate lower library route

FFV was updated locally from `4b6887296f64eb5ecaeb5b817e84a2a6f532c15f`.
The DLL SHA-256 is `96ef4a6565c61cae8cc896e43826edcf8087b960beed40d9cc3bac22c23a2cc3`.
The replay reproduced the previous failure from the lower staircase. It
then verified both browse and directions before clearing the elder and
book passage prerequisites. After clearance, the unopened and opened
barrel routes each reach the interaction using the two native stair
transitions. The Galuf's World and merged-world checks passed 114 and
180 production legs respectively, with zero unresolved contacts.
The entity scanner check passed. The build verified all 79 embedded
resources and 9,431 native names. The isolated loader resolved all 47
exports. Defender definitions `1.463.584.0` reported no threats or
detection events across 22 exact staged files. The installed hashes
match all 22, and the installer preserved 13 protected file states,
including saves and settings. Receipts are in
`build_check/surgate-barrel-return-20261203`. Gameplay confirmation is pending.

## December 3 FFV merged-world and Rift Storyline

FFV was updated locally from `7442c579d3128d69cfa65a9cfc71b25af5f25274`,
with DLL SHA-256 `679678444962c6217e5f9cf6a7c568e3da01f9264bc93ebd4b6962f56b362860`.
The focused build verified 79 embedded resources. Storyline replayed 104
Galuf's World legs and 180 merged-world and Rift legs with zero unresolved
contacts. The Pyramid, Fork Tower, Island Shrine, Great Sea Trench, and
Istory Falls production route checks passed. The isolated loader resolved
all 47 exports. Defender definitions `1.463.584.0` reported no threats or
detection events for the 22 exact staged files. The installed hashes match
all 22 files and 13 protected file states, including saves and settings,
were preserved. Receipts are in `build_check/merged-world-storyline-20261203`.
Gameplay confirmation of the new routes is pending.

## December 3 FFV Surgate, wind drake, and shop update

FFV was updated locally from `fd9905c9521c1a7cdaa737dc8b6493fe4f462349`,
with DLL SHA-256 `a1a36cc30e553e737cf02df03ba13c03d97b3a3bb9e5494bd9f9adda6e49911d`.
The delivery starts from the verified Galuf's World source and includes the
Castle Bal and Ghido scene descriptions, screen-owned controls, the on-foot
Ghido trigger, the Surgate soldier and gate labels, the staged barrel fix,
and the FFV Buy and Sell readout.

The build verified 79 embedded resources and ran six focused checks with the
intended map data. The route replay covered 104 production legs with no
unresolved contacts, including the library's native blocker and both barrel
states. The native name audit found no missing names in 9,431 checks. The
isolated loader resolved all 47 exports. Defender definitions `1.463.584.0`
reported no threats or detection events in the 22 exact staged files.
Installation verified all 22 hashes and preserved 13 protected file states,
including saves and settings. Receipts are in
`build_check/wind-drake-surgate-shop-20261203`. Audible confirmation in
gameplay is pending.

## December 3 FFV Galuf's World Storyline

The installed FFV DLL was built from `c1d1eb8` and has SHA-256
`90f7b74e1934e0d24a67b8a00c7f6e1cf4e2c9a63d034837d3d1e272a6cdd601`.
The focused build passed the Storyline, Ghido, forest and Exdeath checks,
verified 79 embedded resources and resolved all 47 exports in the isolated
host. Defender definitions `1.463.584.0` reported no threats or detection
events for the 22 exact staged files. The installed hashes matched the
scanned payload and 13 protected file states, including settings and saves,
were preserved. Receipts are in `build_check/galuf-world-storyline-20261203`.
Gameplay confirmation is pending.

## December 3 FFV Castle Bal moat narration

The installed FFV DLL was built from `dd54e77` and has SHA-256
`7af56b11f289996dec900739e26146231bfc1af1a94062fe1246584f307c3171`.
The focused scene timing check passed, the build verified 79 resources,
and the isolated host resolved all 47 exports. Defender definitions
`1.463.584.0` reported no threats on the 22 exact staged files. All hashes
matched after installation and 13 protected file states were preserved.
Receipts are in `build_check/bal-moat-narration-20261203`. Gameplay cue
timing remains to be confirmed.

## December 3 FFV Castle Bal moat

The installed FFV DLL was built from `689d61a` and has SHA-256
`a8468bab6eb8375ac46c960efd35eb77d5f7291ff5d8bf11ab6cbef9b94d08f2`.
The focused route check passed five actual legs from the moat through
Krile's room. The bake comparison verified that the remaining map geometry
and route links were unchanged. The isolated host resolved all 47 exports.

Defender definitions `1.463.584.0` reported no threats in 22 exact files.
All installed hashes matched the scan and 13 protected file states,
including settings and saves, were preserved. The local build and
installation receipts are in `build_check/bal-moat-20261203`. Gameplay
confirmation remains pending.

## December 3 FFV Dragon Grass and return to Bal

The installed FFV DLL was built from `1377203` and has SHA-256
`c3ece19a3bd801f5f4819f2480d6baa753a5b797a2bb3e5641b7309b5eaf709b`.
The focused build verified 79 embedded resources and 9,424 native names.
Scene timing and all six Storyline fixtures passed. The isolated host
resolved all 47 exports.

Defender definitions `1.463.584.0` reported no threats on 22 exact files,
with unchanged hashes and no matching detection events. Windows denied
the exclusion query. The installed hashes matched the scanned files.
The installer preserved 13 protected file states, including FFV settings
and saves. The previous verified build was `48d2913`. Build,
check, scan and install receipts are in `build_check/dragon-grass-20261203`.
Gameplay confirmation remains pending.

## November 28 FFV Karnak town

The installed 22,166,528-byte FFV DLL has SHA-256
`0262b745fbeda99661d6d28c0e424222fccea446c57befc15b2796d9f8194252`.
Remote exit listing, field effects, and all-six browse routes passed.
Karnak coverage includes both shop entrances and returns, the scripted
pub stairs, and the chest from town and the inn with flames active and
cleared. The build verified 73 resources and 9,305 native names. The
isolated smoke resolved all 47 exports.

Defender definitions `1.463.507.0` reported no threats on 22 exact staged
files. Hashes stayed unchanged with no matching detection events. Windows
denied exclusion inspection. The FFV installer matched all 22 files and
preserved all 23 protected file states. Receipts are in
`build_check/ff5-karnak-town-20261128`. The previous source checkpoint
was `066293b`. Gameplay confirmation remains pending.

## November 28 Windows setup package

`releases/FFPR-Screen-Reader-Setup.zip` is 26,931 bytes with SHA-256
`08ff8d79638a3779affb64e4dcc4181eb703f2bf43b1ca8ad874567ab03b39c1`.
The contained 54,272-byte setup EXE has SHA-256
`581f5e3e6ba8ffaae297c15e4a4bf288567123713090730c4e66cf18440f522f`.
Archive verification matched the standalone EXE and Install.txt bytes.
Defender definitions `1.463.507.0` reported no threats on those three
files. Hashes stayed unchanged and no matching detection events occurred.
Windows denied exclusion inspection. The setup is unsigned and no signing
certificate was available.

The headless setup fixture passed 29 assertions against the real public
v1.0 release and disposable Steam libraries. Coverage includes six-game
discovery, a shared download, equal/newer version no-ops, foreign files,
archive integrity, fresh installs, updates, uninstall, and interrupted
change recovery. The existing public ZIP matched GitHub SHA-256
`a3b3c385bb446f0746cdcd14f9ee0ddb8e037604bc950b75f042f98eb795419f`.
No game was launched or modified. Screen-reader interaction with the
graphical installer has not been confirmed. Receipts are in
`build_check/ffpr-setup-20261128`. The setup ZIP is a local deliverable.

## November 28 field spell availability in FFI–IV and FFVI

The five updated Steam installs use a 22,165,504-byte DLL with SHA-256
`982d1821db19b9331f28226e670648afd188b2aeca8349a543e236992ae7264e`.
Spell focus, rendered party/menu details, and all-six field magic targeting
passed offline. The build verified 73 resources and 9,305 native names.
The isolated smoke check resolved all 47 exports.

Defender definitions `1.463.507.0` reported no threats on the 22 staged
files. Scan hashes were unchanged and no matching detection events occurred.
Windows denied exclusion inspection, and no signing certificate was
available. All 110 installed file hashes matched, and all 115 protected
file states were preserved. FFV already had its spell availability cue.
Receipts are in `build_check/pr-spell-availability-20261128`. The previous
source checkpoint was `379ddd2`. No game was launched during verification.

## November 28 FFV navigation, spell availability and Old

FFV's installed DLL has 22,162,432 bytes and SHA-256
`f00e1395326e67b9e63ed37721c762d5303778721eb141d3bcaa7d0dec6d703d`.
Ten offline checks passed. The FFV story contacts replay ran 57 assertions
over 51 route legs. The Fire-Powered Ship replay ran 1,491 assertions across
2,959 legs and 4,280 cell observations. Battle feedback and focus checks
covered 60 silent aging writes and a single cue after the aged sprite drew.
The build verified 73 resources and 9,263 native names. The isolated smoke
resolved all 47 exports.

Defender definitions `1.463.507.0` reported no threats on the 22 staged
files. All scan hashes were unchanged, and there were no matching detection
events. Windows denied exclusion inspection, and no signing certificate was
available. The installer matched all 22 FFV payload hashes and preserved 23
protected file states. Receipts are in `build_check/ff5-combined-20261128`.
The previous source checkpoint was `acdaccf`. The game remained closed
during installation and gameplay verification remains pending.

## November 28 FFV battle countdown

FFV's installed DLL has 22,147,072 bytes and SHA-256
`ff43abc5c0f8ab8398c561e3fb0c55e37a7d4a3fedcda3eadc6e8bbd086c6cd5`.
The battle countdown check passed 14 cases and the modal input check passed.
The build verified 73 resources and 9,245 native names. The isolated load
resolved all 47 exports. Defender definitions `1.463.507.0` reported no threats
on the 22 staged files, with unchanged hashes and no matching detection events.
The OS did not permit exclusion verification. Installation matched all 22 FFV
payload hashes and preserved 23 protected file states. No game was launched.
Receipts are in `build_check/ff5-battle-timer-20261128`. The prior source
checkpoint is `e31786a`.

## November 28 Karnak Autowalk settings

FFV's installed DLL has 22,142,976 bytes and SHA-256
`486a9abe79f964358e011188291c43331dc7fb6d108bf8c0975e960a341a3408`.
The timed castle replay and native Autowalk check passed. The guide
owner passed 177 cases, including the four settings combinations
and disabling Autowalk while the guide has a queued route. The build
verified 73 resources and 9,243 native names. The isolated load resolved
47 exports. Defender definitions `1.463.507.0` reported no threats on the
22 staged files. Scan hashes stayed unchanged. Installation verified all
22 FFV files and preserved 23 protected file states. Receipts are in
`build_check/karnak-autowalk-preferences-20261128`. The prior source
checkpoint is `d1bf592`.

## November 27 Karnak route choices and timer pause

The FFV-installed DLL has 22,142,976 bytes and SHA-256
`d9059367290c1ee5f7498c83e9c1d6536dc23510f069d60c3cac06172b4a66b4`.
The timed castle replay passed 83 assertions over 77 route legs. The guide
owner passed 159 cases, and the menu and Autowalk checks passed. The build
verified 73 resources and 9,243 native names. The isolated load resolved 47
exports. Defender definitions `1.463.500.0` reported no threats on the 22
staged files. The bytes were unchanged and exclusion inspection was
unavailable. FFV's 22 installed files matched and all 23 protected file
states were preserved. Receipts are in `build_check/karnak-modes-20261127`.
The previous source checkpoint is `55af6f8`.

## November 27 timed Karnak loot and battle continuation

The shared DLL has 22,136,832 bytes and SHA-256
`10c2695b427a15c3db66778c3996b4f245e6911ab29ca510d2cb616379c560d4`.
The Karnak route replay passed 68 assertions over 54 physical route legs.
The FFV guide owner passed 150 cases. The build also passed the native
Autowalk, selection, readiness and whole-ship checks, verified 73 embedded
resources and checked 9,242 native names. The isolated load resolved all
47 exports.

Defender definitions `1.463.500.0` reported no threats on the 22 exact
files, and the staged hashes stayed unchanged. Windows denied inspection
of scanner exclusions. The installer verified 22 files in each of the
six Steam installs and preserved 138 protected file states. Receipts are
in `build_check/karnak-loot-20261127`. Source checkpoint `bf0c80e` builds
the prior door and arrival update.

## November 27 door continuation and automatic interaction

The shared DLL has 22,122,496 bytes and SHA-256
`2c5090a029f0e9ef08d64fbe636e721eb1ab62002200b55f895ad8138bfb46f3`.
The native Autowalk, six-game route replay, transition and Fire-Powered
Ship checks passed. The ship replay passed 1,471 assertions and 2,949
route legs. The build matched 73 resources and checked 9,237 native names.
The isolated smoke test resolved 47 exports.

Defender definitions `1.463.500.0` reported no threats on the 22 exact
staged files. The bytes were unchanged after scanning. Windows denied
the scanner exclusion query, and no signing certificate was available.
The installer verified all 22 installed files in each of the six Steam
games and preserved 138 protected file states. Receipts are in
`build_check/autowalk-interact-20261127`. The previous source checkpoint
for the FFV scene update is `729e37a`.

## November 27 FFV scene timing and Magnet

The focused candidate has 22,111,744 bytes and SHA-256
`81a6b59ccd56dd8e305b3c20974ae2dc736e1df78590e696c4ef64fb3072d74b`.
The scene timing, boss visual, action effect and battle entry fixtures
passed. The script replay checked the three FFV sequences at three
rates and all 140 field registry bindings across six games.
The build matched 73 embedded resources, and the isolated smoke host
resolved all 47 exports. Defender definitions `1.463.499.0` reported
no threats on the 22 exact staged files. Windows denied inspection of
scanner exclusions. The scanned DLL matches the focused build and smoke
DLL. Receipts are in `build_check/atomos-timing-20261127`. The prior
FFV build can be reproduced from `c5df864`.

## November 27 FFV boss animation audit

The final FFV DLL has 22,087,168 bytes and SHA-256
`53c59341520a931f750ca23122013071f882a6e263448bb1c726f6577c38aa66`.
The boss visual, battle entry and action effect checks passed with the
five added cues and all Liquid Flame cases. The build verified 73 embedded
resources and the isolated load resolved all 47 exports. Defender
reported no threats on the 22 exact payload files. Windows denied
exclusion inspection. The 22 installed hashes matched the scan, and the
before-and-after inventory preserved 138 protected file states and the
other five games' payloads. Receipts are in `build_check/ff5-boss-audit-20261127`.
The Liquid Flame-only checkpoint `2b78f7e` provides the prior FFV build.

## November 27 FFV Liquid Flame narration

The installed FFV DLL has 22,080,512 bytes and SHA-256
`b36bbe2da18cae96fad5587e9608003ce014625d806bcbd5d0f5a69b48da8b7c`.
The boss visual, battle entry and action effect checks passed. The build
verified 73 embedded resources and the isolated load resolved 47 exports.
Defender reported no threats on the 22 exact payload files. Windows denied
exclusion inspection. Installed hashes, 138 protected file states and the
other five games' payloads matched the expected values. Receipts are in
`build_check/liquid-flame-20261127`. Prior build recovery uses `ab324dd`.

## November 27 automatic route refresh

All six games use the verified 22,080,512-byte DLL with SHA-256
`45922d1656a65c86be9d228e83acd4313a90c1db5ec39524a666d81f82674dc9`.
The focused build passed the native input and route refresh replay,
all-six browsing, the 1,471-assertion ship replay, 9,146 native names
and 73 embedded resources. The isolated load resolved all 47 exports.
Defender definitions `1.463.492.0` reported no threats on 22 exact
payload files. Windows denied exclusion inspection. All 132 installed
hashes matched the scan, and 138 protected file states matched the
pre-install inventory. Receipts are in `build_check/route-refresh`.
Previous FFV and other-game builds can be reproduced from `ce12132`
and `57b936a`, respectively. Gameplay confirmation of the new triggers
is pending.

## November 27 FFV whole-ship round trips

The 22,069,248-byte FFV candidate has SHA-256
`c67063379a5ffbbbc4751f6f34d8243feafd4b186f81a16c73ff2c4160feb583`.
The focused build passed the ship, all-six browse and all-six Storyline
checks, 9,146 native name checks and 73 embedded resource checks. The
isolated load resolved all 47 HID exports. Windows Defender definitions
`1.463.492.0` reported no threats on the 22 exact payload files, and their
hashes were unchanged. Windows denied inspection of scanner exclusions.
The compact build and scan receipts are in `build_check/ff5-ship-round-trip`.
FFV was installed. All 22 installed hashes matched the scanned manifest.
The before-and-after inventory matched 138 protected file states and the
other five games’ payloads. The previous FFV build can be reproduced from
local checkpoint `3952c69`. Gameplay confirmation is pending.

## November 27 FFV platform chest return routes

The FFV install uses the 22,065,664-byte build with SHA-256
`40e8b0c5407ddcf36156cc9a9ade62b27baf18a971bb28fbb0f72bf7933dc7f4`.
The ship replay, all-six browse, 73 embedded resource checks and 47 smoke
exports passed. Defender reported no threats across the 22 exact files.
All 22 installed hashes, 138 protected file states and the other five
games' payloads matched their expected values. Receipts are under
`build_check/ff5-platform-chests`. The prior FFV build can be reproduced
from local checkpoint `57b936a`. Gameplay confirmation is pending.

## November 27 default route readout

The default-off follow-up produced a 22,064,640-byte DLL with SHA-256
`dadc9ada4461db5ae306696c077b7aa6f844f6154e8e88c23a336da24a5e5c66`.
The focused browse check verified that an unsaved readout uses three-leg
chunks. The build, 73-resource check and 47-export smoke test passed.
Defender reported no threats across 22 exact payload files. Installation
verification matched all 132 payload hashes and 138 protected file states
across the six games. The prior candidate below is reproducible from the
local checkpoint `32e883d`. Receipts are in
`build_check/route-readout-default-off`.

## November 27 Fire-Powered Ship and manual route readout

The shared candidate is 22,064,640 bytes with SHA-256
`8dfe749461362078a6c8887530e9fdde5ebf313fb734bc900daf2ffaf7888939`.
The build passed the source and dependency checks, three production route
and campaign fixtures, 73 embedded resource checks and all 47 isolated
smoke exports. It ran in 174.5 seconds with one worker and 535,089,152
bytes of peak job memory. The ship fixture verified 1,055 assertions
across 242 actual route legs, including all ten directions of lift travel.
The shared readout fixture verifies the three-leg example, the exact
completion tile, off-route cancellation, the interaction boundary and
the legacy long-route summary with automatic continuation.

Defender signatures `1.463.492.0` reported no threats on all 22 exact
payload files. Their hashes were stable and no matching detection events
were found. Windows denied exclusion inspection and there was no signing
certificate. The closed-game install matched 132 exact file hashes across
all six games and preserved all 138 recorded protected file states.
Gameplay timing and speech delivery remain for natural-play confirmation.
Compact receipts are under `build_check/route-readout-delivery` and
`build_check/fire-ship-routing`. The previous six-game candidate is
recorded below.

## November 26 narration and routing

Source `616d697232d172abd5973740e0f25d02fc8ee2c8` produced a
21,545,984-byte DLL with SHA-256
`5d7e7b3a22c7cff3a5e25fb5d3d0b4fd7495d721f5cab803d61b3a60c51427ba`.
The focused build took 71.3 seconds and peaked at 505,663,488 bytes in
the one-worker, 2 GB, 25% CPU job. Six focused fixtures, 9,146 native
name checks, 73 embedded resources, the source boundary gate and all
47 isolated smoke exports passed.

Defender signatures `1.463.485.0` reported no threats and zero matching
detections across all 22 exact payload files. Their hashes remained stable.
Windows denied the exclusion query and no signing certificate was
available. The closed-game install verified 132 file hashes across the six
Steam folders, and all 138 protected file states matched their pre-install
values. No game was launched. Recovery uses `7b9a893` for FFIV and
`6a4a100` for the five other games. Compact receipts are in
`../tools/narration_and_routing_20261126`. [Offline evidence and gameplay checks](re/NARRATION_AND_ROUTING_20261126.md).

## November 24 FFIV narration, Magnetic Cavern and shared Autowalk

Source checkpoint `6a4a100467e98d77e86baab1dff99b78dd2f4449` produced a
21,498,880-byte DLL with SHA-256
`fc74f277ee0c9c9e694346522f3b607ea2d31eed5f17a378f4d6fb5097452ab3`.
The focused build and checks took 286.6 seconds. The 2 GB job peaked
at 506,572,800 bytes. Dialogue appearance, modal speech, all-six NPC
labels, real-map routing, native Autowalk, movement replay, all 73
embedded resources and 9,138 native-name checks passed. The installed-data
review confirmed 109 puppet and particle anchors and four color-filter
anchors in 12 locales. The isolated 47-export smoke test passed.

Defender signatures `1.463.451.0` produced zero matching detections and
stable hashes for all 22 staged files. Windows denied the exclusion query
and no signing certificate was available. The installer verified all
22 hashes in FFI, FFII, FFIII, FFV and FFVI, and preserved all 138
protected file states. FFIV is still running and awaits closure.
Gameplay confirmation is pending. Compact receipts are in
`../tools/ff4_cavern_narration_20261124`. Recovery sources are
`d1beccae` for the five games and `7b9a893c` for FFIV.

## November 24 NPC dialogue and Baron apparition

Source checkpoint `d1beccae8ee400624507bbe7c07c3f90d6d9a9a8` produced a
21,483,008-byte DLL with SHA-256
`4d151784e612c7647160d8a0e515ba1339b65c47f5633f12f0400b9c5db1b09c`.
The focused build finished in 65.2 seconds with a 370,851,840-byte peak
under the enforced 2 GB job limit. Dialogue appearance, battle focus,
107 field cue anchors, 73 embedded resources, 9,137 native-name checks
and the isolated 47-export smoke test passed.

Defender signatures `1.463.451.0` reported no threats across 22 exact
payload files, with stable hashes and zero matching detection events.
Windows denied the exclusion query. No signing certificate was available.
The five closed games passed the 22-file installed verification and all
138 protected state checks. That delivery omitted the still-running FFIV.
The newer candidate above carries the FFIV change. Audible timing remains
pending. Compact evidence is in `../tools/dialogue_speaker_20261124`.

## November 24 FFIV hovercraft and boss cues

Source checkpoint `7b9a893cd564f03c10c5a8d33024c4eb6cebb3f2` produced a
21,477,888-byte DLL with SHA-256
`e7803c929679607ef4d78ca4d6b2bbfab26427e3e58dba19c271ab7b1c9e1ed3`.
The focused build took 118.3 seconds under the enforced 2 GB job limit.
It peaked at 508,579,840 bytes. The landing guide, browse route and boss
visual fixtures, 73 embedded resources, 9,131 native-name checks and
isolated 47-export smoke test passed.

Defender signatures `1.463.451.0` reported no threats across 22 exact
payload files, with stable hashes and zero matching detection events.
Windows denied the exclusion query. No signing certificate was available.
After game closure, the FFIV installer verified 22 file hashes and all
138 protected file states. It preserved the other five installations.
In-game directions and speech timing await confirmation.

Compact results are in `../tools/hovercraft_adamant_20261124`. Recovery
uses the prior installed FFIV checkpoint from the six-game major-scene
audit below. The verified FFVI boss-form installation is documented below.

## November 24 FFIV Leviathan and Asura update

Source checkpoint `aa6d37f6375fb3f7ff26401d17925ba49c46909b` produced a
21,477,376-byte DLL with SHA-256
`9818d03305042a1038546db7d82f34f8698bf5a2985933993ae59e33cf2f242c`.
The focused build passed in 28.0 seconds, with a one-worker peak of
315,576,320 bytes under the enforced 2 GB limit. The boss visual fixture,
73 embedded resources, 9,131 native-name checks and 47-export smoke
test passed. Both cues use the native boss name in all twelve languages.

Defender signatures `1.463.451.0` reported no threats across 22 exact
payload files, with stable hashes and zero matching detection events.
Windows denied the exclusion query. No signing certificate was available.
FFIV was running and the installer deferred. The combined hovercraft
build carries these fixes. Compact receipts for this intermediate candidate
are in `../tools/leviathan_windup_20261124`. In-game speech timing remains
pending.

## November 24 boss form announcements

Source checkpoint `e531611d528b2d0a22188b706618e06d3855caac` produced a
21,474,816-byte DLL with SHA-256
`1eaa8d5e44ab349243ddbc825c05a14dfae35e742207012291210d433b3d38e4`.
The focused boss visual fixture passed, along with 73 embedded resources,
9,131 native-name checks and the isolated 47-export smoke test. The build
took 53.9 seconds, with one worker and a 360,083,456-byte peak under the
enforced 2 GB job limit.

Defender signatures `1.463.451.0` reported no threats across 22 exact
payload files, with stable hashes and zero matching detection events.
Windows denied the exclusion query. No signing certificate was available.
FFVI installation verified 22 hashes and all 138 protected file states.
The combined Leviathan and Asura build above carries the FFIV portion.
Audible gameplay confirmation is pending. Compact receipts are in
`../tools/boss_forms_20261124` relative to the checkout. The previous
installed hash is the November 23 six-game major-scene build below.

## November 23 six-game major-scene audit

Source checkpoint `1cf5c81a2d7494a90fc5435e6e87052c4bbb289f` produced a
21,469,696-byte DLL with SHA-256
`f8fbc50499aa06893cf732d296c789ebecd5dea8d08997a9c1ea9775a536bbf7`.
The focused build passed in 48.4 seconds, with one worker and a 360,595,456-byte
peak under the enforced 2 GB job limit. The dialogue appearance, boss visual,
Storyline and battle focus checks passed, along with 73 embedded resources,
9,131 native-name checks and the isolated 47-export smoke test.

Defender signatures `1.463.439.0` reported no threats across 22 exact
payload files, with stable hashes and zero matching detection events.
Windows denied the exclusion query. No signing certificate was available.
The guarded installer verified all 22 file hashes in each of the six Steam
installations and preserved all 138 protected states. It verified Prism
read-only. No game was launched. Audible timing remains unconfirmed.

Compact build, smoke, scan and install receipts are in
`../tools/major_scene_recheck_20261123/final-delivery` relative to the
checkout. For recovery, rebuild the verified prior checkpoint below with
the focused build, smoke test, exact-payload scan and guarded installer.
That checkpoint carries the enemy target and FFIV Storyline fixes.

## November 23 Giant aftermath, Moon return and focused enemy descriptions

The 21,371,392-byte candidate from source checkpoint `d7f92e6d8e2c058ea0373ccd3a7998b10dc2aced`
has SHA-256 `a31cc20effc91609bedf98b299207285a3eacd60f073ee56780b0bc8bbf0199f`.
The focused build verified 73 embedded resources. The dialogue cue, six
Storyline replays, fresh enemy focus in all six games, 9,136 native names
and all 47 proxy exports passed. The enforced job peaked at 498,520,064
bytes with one worker under the 2 GB aggregate limit and 25 percent CPU cap.

Defender definitions `1.463.439.0` scanned the 22 exact candidate files
with stable hashes and zero matching detection events. The OS denied the
exclusion query. The machine has no signing certificate. The FFIV installer
matched all 22 hashes and preserved 138 checked file states. The previous
FFIV DLL hash is `55117bcab1da5acb1dc0c9b59bd1608560408324e9248542be0e6b83f652dcb7`.
The owner then authorized the other five installs. They passed the same
22-file verification against the exact candidate, with FFIV untouched
during that second install. The source checkpoint is verified on the owner
remote. In-game audible timing and the route remain pending confirmation.

## November 23 FFIV Elemental Lords narration

Source `7fdf8d60f88b77edeecb7003ebd4a38bc95f4003`. The focused build passed
in 35.4 seconds with an enforced 2 GB limit, one worker and a 25 percent CPU
cap. Peak aggregate memory was 366,133,248 bytes. The boss and dialogue
checks passed, together with 73 embedded resources, 9,136 native name
bindings and 47 forwarded exports. The four defeat effects were checked
against their exact installed particle assets and 12 localized cues each.

The 21,348,352-byte unsigned `hid.dll` has SHA-256
`55117bcab1da5acb1dc0c9b59bd1608560408324e9248542be0e6b83f652dcb7`.
Defender definitions `1.463.429.0` reported no threats or matching events
for all 22 exact files. The scan preserved their hashes. The guarded FFIV
installation verified those files and 138 protected file states across
all six games. This also installs the previously pending Autowalk, enemy
appearance, Lunar Whale and Crystal Palace updates in FFIV. Actual in-game
speech remains to be confirmed. Recovery uses `05e9956`.
Receipts are in `../tools/elemental_lords_20261123/delivery`. Cleanup
removed 74,657,417 bytes of disposable output and retained the production
compiler cache.

## November 23 enemy-target description update

Source `12c55d0a547c85775d14dfa7c7296a0391660173` supersedes the shortcut
candidate below. All six focused checks passed, including an I-key replay
with the Giant Soldier in the filtered native selector. The 45.8-second
build used the enforced 2 GB, one-worker and 25 percent CPU limits, with
368,209,920 bytes peak aggregate memory. It verifies all 73 embedded
resources, 9,130 native name bindings and 47 forwarded exports.

The 21,338,624-byte unsigned DLL SHA-256 is
`d0997746cb8aba9903ecc072351544affb5e9233e895a5ab02eb12f8c2dfe12e`.
Defender definitions `1.463.429.0` reported no threats and no matching
detection events on all 22 exact payload files. Staged hashes were stable.
The individually guarded installs verified 110 payload hashes across
FF1, FFII, FFIII, FFV and FFVI, and 138 protected states across all six.
FFIV remained open and awaits installation. The verified candidate and
its scan manifest are retained for that install. Recovery for the five
installed builds uses `fceb1fe`. The prior FFIV install uses `05e9956`.
Receipts are in `../tools/autowalk_shortcut_20261123/enemy-description-final`.
Cleanup reclaimed 142,322,966 bytes of disposable output. Gameplay and
audible timing remain unverified.

## November 23 Autowalk shortcut and FFIV follow-up

Source `fceb1fe860684c550092496b7826546d551d0999`. The focused build passed in
72.2 seconds under the enforced 2 GB, one-worker and 25 percent CPU limits.
Peak aggregate memory was 492,236,800 bytes. Global input, native Autowalk,
dialogue descriptions, the six Storyline campaigns and the saved vehicle
reader passed. All 73 embedded resources, 9,113 native name bindings and
47 forwarded exports verified. Game-frame and audible timing are unmeasured.

The 21,338,112-byte unsigned DLL SHA-256 is
`557e9c24c01d2658a5899207e9d201564d543271f5c304579a95ea3675b9af20`.
Defender definitions `1.463.429.0` reported no threats in the 22 exact files
and no matching detection events. The staged hashes were stable. The
exclusion query was denied. The individual guarded installs in FF1, FFII,
FFIII, FFV and FFVI verified 110 payload hashes and 138 protected file
states across all six. FFIV deployment waits for the running game to close.
Recovery uses `05e9956`. Compact receipts are under
`../tools/autowalk_shortcut_20261123`. Gameplay confirmation is pending.

## November 23 Visual descriptions switch

Source `05e9956b4b28b3fde14647029ebff6b43aa0888c`. The focused build
passed in 269.9 seconds using the enforced 2 GB, one-worker and 25 percent
CPU limits. Peak aggregate memory was 455,184,384 bytes. The modal menu,
dialogue appearance, battle focus and boss visual fixtures passed. All 36
new localized entries, 73 embedded resources, 9,113 native names and
47 forwarded exports verified. All-six menu construction in the fixture
peaked at 0.021 ms. Game-frame and audible timing remain unmeasured.

The 21,332,480-byte unsigned DLL SHA-256 is
`36da15bf8fa543a1eb6608e5846805634b1edce3fe2b732431cc117a8fc5b8de`.
Defender definitions `1.463.429.0` reported no threats in the 22 exact
files and no matching detection events. Staged hashes were stable. The
exclusion query was denied. The guarded installation verified all 22
files in each Steam game and 138 protected states. The final DLL hash
was verified in all six games. Gameplay confirmation is pending.

Recovery uses `9e172d3` for FFIII and FFV, `0433a1c` for FFIV and
`3c31c01` for FFI, FFII and FFVI. Compact comparison, check and scan
receipts are under `../tools/visual_descriptions_toggle_20261123`.
Cleanup reclaimed 83,591,284 bytes and retained the production cache.

## November 22 skipped Storyline conversations

Source `9e172d3eb669e112c45e052b16e39bf707405e46`. The focused
`build_local.bat storyline_check` passed in 67.0 seconds with the 2 GB,
one-worker and 25 percent CPU limits enforced. Peak aggregate job memory
was 513,105,920 bytes. All six campaign replays passed, including the exact
Karnak save progression and first two route legs, the FFIII resume cases,
the FFV fleet and the existing FFIV conversation gates. All 73 embedded
resources, 9,113 native name bindings and 47 forwarded exports verified.
The replay exercised production planning with saved-state inputs offline.
Updated frame and audible response timing remain unmeasured.

The 21,328,896-byte unsigned DLL SHA-256 is
`a82f2c6ca4afc4249beec3408f6b740a5e441a48ad26834f5faf9eabdb70eb53`.
Defender definitions `1.463.421.0` reported no threats in the 22 exact
files and no matching detection events. Staged hashes were stable. The
exclusion query was denied. The guarded installs ran FFV first and then
FFIII. Each verified its 22 installed files, 138 protected file states and
the other five games. The final read verified all six installed DLL hashes.
Gameplay confirmation is pending. Recovery for both targets uses `3c31c01`.
Compact evidence is under `../tools/storyline_progression_20261122`.
Cleanup reclaimed 113,954,852 bytes and retained the production cache.

## November 22 FFIV Lunar Whale bed routing

Source `0433a1c75bd913eef9f10b4c56ac93e172a92f69`. The focused
`build_local.bat browse_route_check` passed in 296.6 seconds under the
enforced 2 GB, one-worker and 25 percent CPU limits. Peak aggregate job
memory was 531,140,608 bytes. The all-six browse replay passed all cases,
including the 12 beds and both one-step approaches. Worst direct browse
compute in the offline fixture was 0.433 ms. Game-frame and audible
response were unmeasured. All 73 embedded resources, 9,113 native name
bindings and 47 forwarded exports verified.

The 21,328,384-byte unsigned DLL SHA-256 is
`b7f02fe00c058bfed8267c81f92397ba7962917ecfbb6ec2f0046e68b95b0066`.
Defender definitions `1.463.417.0` reported no threats in the 22 exact
files and no matching detection events. The staged hashes were stable.
The exclusion query was denied. The guarded `deploy.bat ff4` installation
verified FFIV's 22 files, 138 protected file states and the other five
installations. FFIV retains the Storyline spoilers setting. Gameplay
confirmation is pending. Recovery uses `3c31c01`. Compact receipts for
the map-data round trip and delta, replays, scan and installation are under
`../tools/lunar_whale_beds_20261122`. Cleanup reclaimed 339,958,695 bytes
of disposable outputs from the spoiler and Lunar Whale builds and kept
the production cache.

## November 22 Storyline spoilers

Source `3c31c016e52ed4526f361921f1b67ee233432b82`. The focused
`build_local.bat storyline_check modal_input_check` passed in 307 seconds
under the enforced 2 GB, one-worker and 25 percent CPU limits. Peak aggregate
memory was 521,535,488 bytes. Both checks passed in all six games. All 73
embedded resources, 9,113 name bindings and 47 forwarded exports verified.

The 21,327,872-byte unsigned DLL SHA-256 is
`a77fdf06ed58af55de26d64109d5769b2727fc49e82e20b02ef73e12dc7dc242`.
Defender definitions `1.463.417.0` reported no threats in the 22 exact files
and no matching detection events. The staged hashes were stable. The
exclusion query was denied. The guarded installation verified the 22 files
in all six games and 138 protected file states. Gameplay confirmation is
pending. Recovery uses `e524351` for FFIII and `5efb0d3` for the other five.
Compact evidence is under `../tools/storyline_spoilers_20261122`.

## November 21 FFIII Storyline clues

Source `e5243511b334977fa13b058c3f375e187a7ecc64`. The focused
`build_local.bat storyline_check story_filter_check` passed in 115.2
seconds under the enforced 2 GB, one-worker and 25 percent CPU limits.
Peak aggregate memory was 516,616,192 bytes. The campaign replay passed
86 FFIII objectives and five clue routes. Story-filter and live-trigger
fixtures passed for all six games. The largest gate batch took 2.329 ms
in the offline fixture. The build verified all 73 embedded resources
and the isolated smoke test verified all 47 forwarded exports.

The unsigned DLL SHA-256 is
`d24853b083d40ced2b5cf693e19c9fc85b3a4c463db5302f5b9298185534378b`.
Defender definitions `1.463.397.0` reported no threats in the 22 exact
files and no matching detection events. Staged hashes were stable. The
exclusion query was denied. The guarded install ran `deploy.bat ff3`.
It verified 22 FFIII payload hashes, 138 protected states and the existing
installations for the other five games. Gameplay confirmation remains pending.

Recovery uses the previous build source `5efb0d3`. Compact evidence is
under `../tools/ff3_storyline_clues_20261121`. Cleanup reclaimed 306,545,596
bytes from test artifacts and staging and retained the production cache.

## November 20 visual descriptions and Storyline

Built source `5efb0d37099f633c9306a78f11a51b9c624f3134` on master.
The 21,318,144-byte unsigned DLL SHA-256 is
`bb8b5356300e117231568a354174cc0b0e2cdfdd86e40fe7ac74d6700b1c9b9b`.
The canonical focused build used `build_local.bat` with 16 check targets.
The resource receipt records 287.0 seconds, peak aggregate memory of
525,459,456 bytes, a 2 GB cap, one worker and a 25 percent CPU cap.
It verified 73 embedded resources and 9,113 native-name bindings. The
isolated `smoketest.bat` loaded the same DLL and forwarded all 47 exports.

Defender definitions `1.463.387.0` reported no threats in the 22 exact
staged files and no matching detection events. Every staged hash was
unchanged. The exclusion query was denied. The guarded `deploy.bat`
installation verified all 22 files in each of the six Steam game folders
and 138 protected file states. The installer verified Prism as read-only.
The game processes remained closed.

The full procedure, maintained check names, installed hashes, scan
result, frozen corpus and compact check results are in the local
`../tools/visual_audit_20261119/final-delivery` evidence folder.
The reserved resource job and tested build inputs are reproducible
from the source checkpoint, the existing pinned dependencies and the
verified installed game inputs. Recovery sources for the preceding
payload are `270661f` for FFIV and `8f061ac` for the other five games.
Recovery of this build uses the exact source checkpoint above.

The offline scheduler fixture ran 300 synthetic callbacks across 132
native updates and measured a maximum dispatch of 0.528 ms. The movement
fixture ran 2,400 warm owner reads in 0.070 ms total with no queued work.
The world benchmark passed 24 worlds and 16 routes, with a worst worker
flood of 17.399 ms and route of 49.391 ms under the same resource caps.
The route-worker fixture observed 148.902 ms for its longest full
vehicle route, 25.436 ms for its longest filter and 0.829 ms for its
longest parked cancellation. Scene observation tests cover the loading
gate, delayed and cancelled speech, exact draw state and the bounded
scan of up to eight emitters per frame for 16 frames. These measurements
are from offline fixtures. In-game combined lag, audible timing and
end-to-end gameplay confirmation remain pending.

The cleanup receipt records 1,848,933,018 bytes reclaimed from generated
builds, test output, serial project files and payload staging. The
source, frozen input evidence and installed files remain available.

## November 19 FFIV hovercraft journeys

The focused browse, landing and route worker checks passed with 67 verified
resources and 47 forwarded exports. The unsigned DLL SHA-256 is
`10462480d1dac8ce81f0c2ec3effcf59d2b9e8cc3c0b8e305f126b39e9437e87`.
Defender found no threats on the 22 exact payload files. The exclusion query
was denied. The installer verified all FFIV payload hashes, the 138 protected
file states, and the other five games. Recovery uses `8f061ac`. Receipts are
under `../tools/karnak_routing_20261119/ffiv-hovercraft-journey`.
Gameplay confirmation remains pending.

## November 19 vehicle destination focus and FFIV markers

The focused scanner, filter and browse checks passed with 67 verified
resources and 47 forwarded exports. The unsigned DLL SHA-256 is
`f39aed2e86ce0f50d0619453684e044d49883da055954d00115f8f0df7e72c2b`.
Defender found no threats on the 22 exact payload files. The exclusion query
was denied. The installer verified all 22 payload files in each of the six
games and 138 protected file states. Recovery uses `aa7d358` for FFIV and
`10ace35` for the other five. Receipts are under
`../tools/karnak_routing_20261119/vehicle-marker-focus`.
Gameplay confirmation remains pending.

## November 19 FFIV Sealed Cavern rope crossings

The focused browse, trap and route worker checks passed. All 67 resources and
47 forwarded exports verified. The unsigned DLL SHA-256 is
`2a6aa8a941543f14a195955f8cfb6039c58380531ccd65b4061e16fa5d8a28f8`.
Defender found no threats on the 22 exact payload files. The exclusion query
was denied. All 22 FFIV payloads matched the scanned files, and the installer
verified 138 protected file states and the other five games. Recovery source
is `10850d9`. Receipts are under `../tools/karnak_routing_20261119/ffiv-sealed-cavern`.
Gameplay confirmation remains pending.

## November 19 FFIV Moon entrances

The focused browse and vehicle landing checks passed. All 67 resources and
47 forwarded exports verified. The unsigned DLL SHA-256 is
`135850aca7858b90cff6d17dff5d7ed0f96004376a5ad0056c4d35f48a7c88fd`.
Defender found no threats and reported zero matching events in the 22 exact
payload files. The exclusion query was denied. The installer verified all
22 files in FFIV, all 138 protected file states and the other five DLLs.
Recovery source is `10ace35`. Receipts are under
`../tools/karnak_routing_20261119/ffiv-moon`. Gameplay confirmation remains
pending.

## November 19 field pause and spell targeting

The focused build passed pause opening, all-six field magic range ownership,
command context and native name checks. It verified all 67 resources and
47 forwarded exports. The unsigned DLL SHA-256 is
`9701e3afd36abd0ffa2998c4ed0c4c733368c3bdd18738f41dd176be6d89f9cc`.
Defender found no threats and reported zero matching events on the 22
payload files. The separate exclusion query was denied. All six installed
copies match the scanned payload, and 138 protected file states match the
initial inventory. Recovery source is `6ecf964`. Receipts are under
`../tools/karnak_routing_20261119/field-menu`. Gameplay confirmation remains
pending. Remote `master` was verified at `10ace35a583208e5e9d79bef846d91c7fe2babe6`.

## November 19 shared save-point and FFV navigation fixes

The focused build verified 67 embedded resources and completed in 159.2
seconds with one worker, a 25% CPU cap and a 513,232,896-byte peak job.
FFV story contacts passed 49 assertions and 31 route legs. The browse,
scanner, filter and separate trap checks passed. The smoke host verified
47 exports. The 13,475,328-byte unsigned DLL SHA-256 is
`38e01de3caab8c27f27f3583f083e0b5a6ffcf8a3a274d1279f1906ef64b0586`.

Defender found no threats in 22 exact payload files and reported no matching
detection events. The separate exclusion query was denied. The installer
hash-verified the 22 files in all six Steam targets and preserved 138
protected file states. For recovery use `f7d0043` for FFV and `a6008be` for
the other five games. Installation receipts are under
`../tools/karnak_routing_20261119/ffv-navigation`. Gameplay confirmation
remains pending. Remote `master` was verified at
`6ecf964424e71fb9953e2bbeb4012650a89d58e8`.

## November 19 FFV Karnak world routing

The focused build passed FFV story contacts, browse routing and route
worker, verified 67 embedded resources and completed in 192.1 seconds.
It used one worker with a 25% CPU cap and a 514,588,672-byte peak job.
The isolated smoke host resolved all 47 exports. The 13,474,304-byte
unsigned DLL SHA-256 is
`b2c9ed50cdf980c99e83d48317e0346c83750723001500adb963c36fa94cf638`.

Defender definitions `1.463.368.0` found no threats in the 22 exact
payload files. All file hashes stayed stable, and there were zero matching
detection events. The separate exclusion query was denied. FFV's installed
hashes matched all scanned files. The other five DLLs and 138 protected
file states matched the pre-install inventory. The previous FFV DLL was
`7c4580631476988bd9fcf0c3755142e55e5848686e549dea72924fdc62c79192`
from `a6008be`. Rebuild that commit for recovery. Evidence is under
`../tools/karnak_routing_20261119`. Gameplay confirmation remains pending.

## November 13 combined door, route and boss update

The focused build ran five offline checks, matched 67 embedded resources,
and verified 8,450 native names. The isolated smoke host resolved all
47 exports. Build time was 203.3 seconds with one worker, a 25% CPU cap
and peak job memory of 523,952,128 bytes. The unsigned 13,474,304-byte
DLL SHA-256 is
`7c4580631476988bd9fcf0c3755142e55e5848686e549dea72924fdc62c79192`.
Defender definitions `1.463.284.0` found no threats in the 22 exact
payload files. Hashes stayed stable and no matching detection event was
recorded. The OS denied the separate exclusion query.

The established installer updated all six Steam copies after the games
closed. All 22 installed files matched the scanned bytes in each game,
and all 138 protected file states matched the pre-install inventory.
Receipts and prior per-game hashes are under
`../tools/boss_visuals_20261112/walk-open-delivery`. Source recovery starts
from `8d7143c7642a70e237a8648b6f6626902c98d2ef` for the previous battle
fix, `993e06e` for the previous FFIV build, and the per-game delivery
records for other previous builds. No game was launched for verification.

## November 13 FFIV and FFV boss sprite correction

The focused build passed the production boss sprite, battle entry and
battle feedback checks in 51.7 seconds. It verified 67 resources and
8,450 native names. The 47-export smoke test passed. Defender definitions
`1.463.284.0` found no threats across all 22 files, with stable hashes and
zero matching detection events. The DLL is unsigned and the exclusion
query was denied. SHA256 is
`caaccaad05f650eaeb14267aa37c5c7f57acbd16672c45c727d45c9fa28933a4`.

FFV matched all 22 hashes and the installer verified 138 protected file
states across all six games. FFIV received the fix with the later combined
door and navigation update. Recovery starts from `993e06e`
for source and the previous per-game delivery records for installed hashes.
Receipts are in `../tools/boss_visuals_20261112/sprite-fix-delivery`.

## November 13 FFIV Castle Baron and hovercraft

The focused build took 67.7 seconds and passed the browse-route, vehicle
landing, entity scanner, fade readiness and equipment/party fixtures.
The smoke test passed all 47 exports and the native-name audit checked
8,445 names. The candidate is 13,453,312 bytes with SHA256
`820eae2cc028ea9aebf81d153bd9d4a787232d13831c4b9c59f3ad5d026b71f9`.
Defender definitions `1.463.281.0` reported no threats on the 22 exact
files. Hashes stayed stable and there were zero matching detection events.
The OS denied the exclusion query. The DLL is unsigned.

The FFIV Steam installation matched all 22 scanned files after the game
closed. The installer verified 138 protected file states across all six
games and verified the prior DLL hashes in the other five installations.
Delivery receipts and source locators are under
`../tools/ff4_underworld_20261112/doors-hovercraft-20261113` relative to
the checkout. Recovery uses prior source checkpoint
`311a9f5` and the verified previously installed DLL hash
`b99cc005befc5c759a66ff4d88f5a5cdf01866a0320d7626aaf474bf95823e11`.

## November 13 map close and field input

The focused build passed three context fixtures, 8,439 native-name checks
and the 47-export smoke test. The DLL is 13,439,488 bytes with SHA256
`b99cc005befc5c759a66ff4d88f5a5cdf01866a0320d7626aaf474bf95823e11`.
Defender definitions `1.463.281.0` reported no threats on the 22 exact files,
with zero matching events and stable hashes. The OS denied the exclusion
query. The DLL is unsigned.

All 22 installed hashes matched in each of the six games. The installer
verified Prism read-only and preserved 138 protected file states. FFIV
was installed after the process exited. Recovery starts from the prior source checkpoint
`87d6c46002361ff442001e83f8e0673e5bba68c1`. Per-game prior DLL hashes and
delivery receipts are in the external map-panels archive.

## November 12 FFIV–VI boss animation cues

The focused boss-visual, battle-entry and battle-feedback checks
passed in 46.0 seconds with the linked production DLL. The job
peaked at 303,001,600 bytes with one worker and the 25% CPU cap.
All 67 embedded resources matched their inputs and all 47 exports
resolved in the isolated smoke host. Defender found no threats
in the 22 exact payload files. The exclusion query was unavailable
and no signing certificate was present.

The FFIV, FFV and FFVI Steam installations each matched all 22
scanned files. All 69 protected file checks passed, and the FF1–III
DLL and SDL hashes matched their pre-installation values. No game
was launched. The installed SHA-256 is
`c9f1072d36f1f1c3b43c2b0f3833632c8bef3483c28eef68babf35f4d1d17acb`.
Concise receipts are in the workspace's
`tools/boss_visuals_20261112/delivery` directory.

## November 12 FFIV Dwarven Castle chests

The warm focused build and three route and map-state checks completed in
103.0 seconds. Peak job memory was 494,252,032 bytes with one worker and the
25% CPU cap. All 67 embedded resources matched their source bytes. The
isolated host resolved 47 exports and booted successfully. Defender found
no threats in the 22 exact payload files and their hashes remained stable.
The exclusion query was unavailable and no signing certificate was present.
The DLL SHA-256 is
`5fb04b743a0fc2f8e4817b3cfbfe979aa821f2797355271359f1c5a7229fcf98`.
After the user closed FFIV, the established installer applied the
DLL and verified all 22 scanned files and 138 protected file checks.
The later boss-cue build includes this route fix and supersedes this
DLL in FFIV. The separate route delivery receipt is in the workspace's
`tools/dwarven_castle_20261112` directory.

## November 12 FFIV Castle Baron gate

Production source 27572a4 plus the focused delivery entry e3b5082.
The user approved stopping the earlier full 281-target job. The focused
production DLL, smoke host and four named route/state/filter checks
completed in 595.7 seconds. The enforced job peaked at 926,883,840 bytes,
with 25% CPU and one worker. All 67 embedded resources matched their
source files and all 47 exports resolved in the isolated smoke host.

Defender found no threats in 22 exact staged files with stable hashes.
Exclusion status was unavailable. No signing certificate was present.
Guarded deploy.bat ff4 installed SHA-256 d33c195037659787dd9ed35641fb09869724590d4564a817f09813624f7a08ef.
All 22 installed files, 138 protected file checks and the other five
installations verified. Concise receipts are in the workspace's
tools/baron_gate_20261112 directory. Gameplay confirmation is pending.


## November 11 FFIV Tower of Zot chest

FFIV now uses the 13,390,336-byte DLL with SHA-256
`8e6cf822bdc5eaf2f73d8610fc2de4270f193eba552785ba7f7d902e84ed7c77`.
The route source is in checkpoint `1016b7d08d9c20e8a958215237926dd96b58d19e`.
The exact source fingerprints and receipts are in
`build_check/ff4_zot_chest_20261111`.

Reproduce with the enforced runner and `build.bat`, then
`smoketest.bat`. The corrected canonical build completed 281 serial
targets and 8,366 native-name checks, with zero missing or undefined wiring
names. The full Zot, Dream and shared route checks passed. It took
7,059.075 seconds, peaked at 794,390,528 bytes and exited 0 with the
process tree drained. The built DLL retained 67 byte-matched resources,
47 forwarded exports and the verified FFIV labels in all 12 locales.

The isolated smoke host loaded the same DLL. The signed Defender scanner
used definitions 1.463.246.0 and reported zero matching detections on all
22 exact payload files, with stable hashes. Its exclusion query was
unavailable and no signing certificate was present. The guarded
`deploy.bat ff4` installed the verified payload. All 22 files matched
afterward, and all 144 protected fingerprints and the other five
installations matched their preinstall checks.

Cleanup removed 35,548,493 bytes of temporary build groups, smoke and
scan staging, and the one-off verification helper. The installed hash
was checked again afterward. Keep the canonical incremental build and
the source, deployment and Git checkpoint receipts.

## November 11 FFIV Kain's Airship

The locally installed FFIV DLL is 13,389,312 bytes with SHA-256
`1bb6cf58617ea34f2cea242bdd5c5cae94ff13d5b5aba18a11d35f1cc523bbcc`.
All 281 canonical build targets compiled. The tool session ended after
the final NPC label check. The same frozen candidate passed the remaining
canonical name, wiring and soundscape asset checks in the enforced runner.
The PE check matched all 67 embedded resources and 47 forwarded exports.
Only the two FFIV label and language resources differ from the previous
verified installation. Both contacts and all 12 locales pass.

The canonical smoke test loaded that DLL. The signed Defender scanner
reported zero detections for the exact 22 staged files, with stable hashes.
The exclusion query was unavailable and no signing certificate was present.
The guarded `deploy.bat ff4` installed the exact scanned payload. All 22
installed files matched, and the protected files and five other installations
matched their preinstall fingerprints. Rebuild inputs, scan and installation
receipts are in `build_check/ff4_kain_airship_20261111`.

## November 10 FFIV navigation and battle

The local FFIV Steam installation has the 13,388,800-byte DLL with SHA-256
`863953f692f48fe4a2f2a03d45f612dd8e02ce3aa99016b1277f549712a01d7e`.
The canonical build completed 281 serial projects, 8,366 native-name
checks, and all offline checks. It had zero missing names and zero undefined
wiring names. The built PE matched 67 embedded resources and 47 forwarded
exports. The new guide and bearing strings cover all 12 locales.

The source base is `5f1cc7c3dbd2251e572c3dc0f42f557f45191d9d` plus the
preserved working-tree sources. The 1,301 build-input hashes are in the
delivery receipt. Visual Studio 18 Community, MSVC 19.50.35721.0 and CMake
4.1.1-msvc1 built x64 Release. Run `build.bat` and `smoketest.bat` under
`scripts/run-build.py`. The final build took 5,482.012 seconds and peaked at
792,875,008 bytes with exit 0 and the tree drained. Smoke loaded the same
DLL in 5.286 seconds and checked the exports, forwarding and startup log.
The first combined candidate was withheld when the raw travel audit failed.
The final suite retains 190 tagged scripted returns in the raw inventory
and passes across 2,454 master roots.

Fingerprint the established game roots, payload, preferences and waypoints.
Use `tools/security_payload_check.ps1 -BuiltPayload` with that preinstall
receipt. The signed Defender scanner checked all 22 staged files with
definitions 1.463.227.0, exit 0, zero matching detections and stable hashes.
The exclusion query was unavailable and no signing certificate was present.
After rechecking the exact source hashes, run the guarded `deploy.bat ff4`
under the same runner while FFIV is closed. The installed 22 files match
the scanned payload. All 144 protected files and the other five game
installations match their preinstall fingerprints. The canonical,
smoke, scan, deployment and recovery receipts are in
`build_check/ff4_navigation_20261110`.

Cleanup removed 57,129,667 bytes of scratch project groups, staging,
isolated smoke output and one-off verification helpers. The canonical
incremental build and active output are retained with the source and
verification receipts. The installed DLL hash was checked again afterward.

## November 10 FFV and shared controls

All six installations matched the 13,354,496-byte DLL at that deployment,
with SHA-256
`4b4d23779b2444a0819891e97b50f5f72ab1367d789ba3acd462131e5501530c`.
The canonical build completed 281 projects and 8,362 native-name checks with
zero missing and zero undefined wiring names. The built PE has all 47
forwarded exports and 67 byte-matched embedded resources. The three changed
audio and bearing entries cover 12 locales.

The source base is `5f1cc7c3dbd2251e572c3dc0f42f557f45191d9d` plus the active
working-tree inputs, fingerprinted in 1,307 entries. Visual Studio 18
Community, MSVC 19.50.35721.0 and CMake 4.1.1-msvc1 built x64 Release.
Run `build.bat` from the repository through the enforced runner, then
`smoketest.bat` in its own bounded job. The canonical job took 7,807.648 seconds,
peaked at 963,600,384 bytes and drained with exit 0 at the 2 GB and 25% CPU
limits. The isolated smoke job passed in 8.490 seconds.

Capture the established game roots and protected-file fingerprints, then
run `tools/security_payload_check.ps1` with BuiltPayload and the preinstall
receipt. The exact 22-file stage passed the signed Defender scanner using
definitions 1.463.227.0. It reported zero matching detections and stable
hashes. The system denied the exclusion query and exposed no signing
certificate. The guarded `deploy.bat` installed the scanned payload after
the closed-game and dependency checks. All 132 installed file hashes match
and 144 protected files retained their fingerprints.

The build inputs, limits, concise test results, resource and scan manifests,
and preinstall and installed receipts live in `build_check/bug_reports_20261110/`.
Use the verified v1.0 commit `2fcf0f6f9b6d890abaa5e4886836df6670ab19a5` and the
same build, smoke, scan and deployment procedure for release recovery.
The current local build also includes later working-tree changes. The shared
canonical build cache remains the reusable build tree. Temporary rollback
copies, scanned payload copies, isolated smoke copies, generated serial
project files and one-off verification tooling are disposable after the
installed hashes and protected-file checks pass.

November3UTC custom/shared candidate canonical/offline/smoke/scan Closed,
not installed:12146688B SHA300ff3dfbebb647ae814baa13a171545533a2ae915236b33b1daeada9cc9d484,
834 frozen inputs/205targets/242freshreports/67resources/12languages/8340names
0missing/0undefined/47exports. Canonical passed1272.039s. The first scan setup
lacked the required dependency snapshot, so no scan ran; failed evidence kept.
Read-only installed-dependency inventory plus exact22-file Defender scan/output
verification then passed38.070s/101339136B/exit0/drained under2GB/25%CPU. No threats,
0 matching detection events, stable bytes, valid/current enabled scanner;
exclusions unverified/signing0. No game/install/upload/security change.
Exact build_check/custom_sounds_20261102/canonical_completion.json and security_final.

November2 isolated FF1 Shrine/Ship/service/EXP delivery Closed21:57UTC:
DLL11625984B SHA b62ed342de0f689673ce7a5a629e588e994477fa1aacde48f13ca3529f180a96.
724 frozen inputs/169 compiler targets/178 fresh reports/47exports/67resources/
12languages/8326names0missing/0undefined. Canonical/smoke qualification passes;
Defender22 exact files no threats/0 matching events/stable hashes, valid scanner
signature, exclusions unverified/signing0.22 installed hashes match,144 protected
files and other five games unchanged. No game/probe/upload/security change.
Full resumed qualification710.831s/801751040B; install12.235s/115920896B,
both2GB/25%CPU/one worker/exit0/drained. Original2400s compiler timeout preserved.
Exact Stage ff1_sunken_shrine_20261102/completion.json; Main delivery receipt in
sunken_shrine_20261102/delivery_completion.json. Natural performance unclaimed.

November1 isolated FF1 class/gates/animated-object delivery:11502080-byte DLL,
SHA2562b7c5f50f0a1c30ba0367d36d67c0fcdeedc3eb33a553b4c8f6eb6d17e929284.
699 frozen inputs/165 canonical reports,47-export smoke,67 resources/12 locales
pass. Enabled/current Defender1.463.72.0 reports no threats/0 matching detections
and stable hashes for22 exact staged files. Scanner signature Valid; exclusions
OS-denied/unverified, signing identity0. Guarded FF1 installation matches all22
hashes;144 protected files and the other5 installations unchanged. No game
launch/probe, external upload, dependency/security change or public release.
Build4075.394s/930578432B peak and verification/deploy38.671s/124035072B, both
serial enforced1 GB/exit0/drained. Isolated source/evidence/recovery retained in
../FFPRCore-Class-Delivery/build_check/ff1_class_description_20261101/.
[Scope and qualified cases](re/FF1_GATE_FOLLOWUPS_20261101.md).

October29 final six-game map audit delivery:11374080 bytes, SHA256
cf805c2e8e05ff0235f51f5228a916bb23c80e1e6251e31c95bc86cf34a5e86b.
Canonical/offline/isolated smoke,67 resources and12 locales pass. Defender
reported no threats in22 exact staged files, stable hashes/0 matching detection
events. All132 installed payload hashes match;144 protected files unchanged.
Evidence/recovery: build_check/map_audit_final_20261029/. First full compile
21m42s; two legacy test assumptions corrected, production candidate unchanged;
final canonical2m37s pass. One compiler /m:1 /MP1 retained. Exclusion inspection
remains OS-denied/unknown, signing certificates0, no outer-package/reputation
claim. No game launch, protection change, prerequisite repair or upload.
[Current content cleanup and deferred historical-content issue](re/SOURCE_CONTENT_REVIEW_20261029.md):
200 raw files preserved externally;30 source-free tracked references, old bodies
still in existing history. No destructive history action was performed.

## Earlier security receipts

October29 Invincible FFIII delivery:11327488 bytes, SHA256
ad0d80c154698e08a954ac820341c8e522211c0f5c538ad2ece19e8bdf0d0555.
Serial build/smoke,67 exact resources and12 locales pass. Defender reports no
threats for22 staged final files; hashes unchanged,0 matching detections.
All22 installed hashes match,144 protected files/other5 games unchanged.
Evidence/recovery: build_check/invincible_20261029/. Exclusion status remains
OS-denied/unknown and no signing certificate is available. No outer package,
external upload, dependency installation, security change, game launch or probe.

October28 equipment/vehicle FFIII delivery:11311104 bytes, SHA256
d3053479822a982e454e10e243bfb665a96d87dcbe6d4c545d2f8bd78b686200.
Full serial build and smoke pass; Defender reports no threats for22 exact staged
files, hashes unchanged/0 matching detections. Installed22 hashes match;
144 protected files and other5 installations unchanged. Evidence/recovery:
build_check/item_buffer_pages_20261028/. Authorized local scan used protected
status access; exclusion status remains OS-denied/unknown, signing identity0.
No security setting, dependency, outer package, upload, game launch or probe.
Deployment's process guard passed without an additional close request.

October28 Boost/Guard/category FFIII delivery:11107328 bytes, SHA256
9146ae033c305a4564f9f26bc5df2b003d210ad1c2f0bc4b2823ca2ed9f7ba6a.
Full serial/offline/smoke/resource/localization checks pass; Defender reports
no threats for22 exact staged files with unchanged hashes/no matching detections.
Evidence/recovery: build_check/boost_use_20261028/. The first restricted status
query was denied; its partial evidence is retained in security_predeploy_restricted.
The normal authorized scan then completed with protected status access. Exclusion
visibility remains OS-denied/unknown; no signing identity, outer-package or
reputation certification. No security setting, dependency, upload or game launch
changed. Installation followed human save/close and verified process closure;
all22 installed payload hashes match.144 protected files and the other five
game payloads are unchanged. Source/delivery Closed; gameplay/audio unconfirmed.

October28 Nautilus/startup FFIII delivery:11103232 bytes, SHA256
b2cacd6fab1b71d4d7cab5ff52567c151d8c0e24b2e2ea1d549a49e71b1a257b.
Full serial build/offline checks, isolated47-export smoke and67-resource/locales
verification pass. Defender reports no threats for22 exact staged files; hashes
remain stable. All22 installed FFIII hashes match;144 protected files and the
other five game payloads are unchanged. Evidence/recovery:
build_check/nautilus_access_20261028/. No signing identity, outer-package or
reputation certification; protected-exclusion inspection remains unavailable.
No protection setting, dependency prerequisite, game launch/control, upload or
publication changed. [Scope and native limits](re/NAUTILUS_ACCESS_20261028.md).

October28 cross-floor NPC candidate:11098112 bytes, SHA256
c23a8fa9bca219e5c41b104eb6a9984822d661a67391c2ab775a7c7e63a78b59.
Full canonical/smoke/resources/locales pass. Fresh Defender scan reports no
threats for22 exact staged files; stable hashes/no matching detection events.
Evidence/recovery:build_check/cross_floor_npc_20261028/. Exclusions remain
OS-denied/unknown; no signing identity, outer package/reputation check, upload
or game probe. Installation waits for game closure; the running-game guard
blocked the first copy without installing the update.

October28 Boost sentence update supersedes the preceding FFIII payload:
11097600 bytes, SHA256a7a97a14d23101e044fbb1825c9222741e33ad873a0464924aa103981c50a6b1.
Full build/smoke/resources/12 locales pass; Defender reports no threats for22
exact staged files, unchanged hashes and no matching detections.22 installed
FFIII hashes match;144 protected unchanged, other five payloads unchanged.
Evidence/recovery:build_check/boost_wording_20261028/. Exclusion visibility
OS-denied/unknown; no signing certificate, outer package/reputation test, upload
or game probe. The actual action/result producer is unchanged.

Latest October28 FFIII delivery:11096576-byte DLL, SHA256
9aff428068b6a6f37d795f91a73f67dfc74ed5db7a989d6cdc6c27c46e16aa62.
Full canonical/smoke/resources/locale checks pass. Fresh Defender scan reports
no threats for22 exact staged files; hashes unchanged, no matching detections.
All22 FFIII installed payload hashes match the scanned manifest;144 protected
files unchanged and other five games' payloads unchanged. Recovery, scanner/
definition/time records, signatures and coverage limits are preserved under
build_check/map_event_audit_20261028/. Exclusions remain OS-denied/unknown,
no signing certificate; no outer package/reputation test or external upload.
No game launch/control/probe. Earlier delivery records below remain historical.

October26 navigation maintenance: final DLL11032064 bytes, SHA256
73115338cf025dc45b46673fbaabcf69dca62730756c623fcd42530359154013. Canonical8287/0 names/142/349/0 wiring,
47-export smoke and67 resources pass. Exact22-file built payload scan with enabled,
current Defender1.461.216.0 reports no threats/zero matching detections/stable hashes.
Installed132 hashes match all6 games;144 protected settings/dependency files
unchanged. Evidence/recovery:build_check/ff3_navigation_20261026/. Exclusion query
remains denied/unverified, signing certificates0; DLL unsigned. No outer archive,
download reputation or other scanner result is claimed. No game launch/probe,
security/dependency installation or public-release replacement. Detailed source
scope and remaining native/gameplay timing limits are linked from memory.

Release1.0 candidate, October26: x64 DLL10993152 SHA256
35a59650e5d86cfded076263d5f2b58c7352eaf218ca3a861ee83af1f03565e4;
6199100-byte ZIP SHA256
a3b3c385bb446f0746cdcd14f9ee0ddb8e037604bc950b75f042f98eb795419f.
Full canonical checks/smoke, exact28-file package/CRCs/manifest/locked runtimes/
notices and PE1.0.0.0/ASLR/NX/high-entropy VA pass. Exact29-file Defender scan
includes the final outer ZIP and all contained payload: no threats/zero matching
detections/stable hashes, enabled/current definitions1.461.211.0. Evidence:
build_check/v10_20261026/security_release/ and package_verification.json.
No signing identity available; DLLs unsigned, exclusions unverified after denied
query. Download reputation/other scanner acceptance remain untested. No protection
or dependency change. User-authorized [public V1.0](https://github.com/bladestorm360/FFPRCore-Screen-Reader/releases/tag/v1.0)
is published and Latest, with draft and anonymous public downloaded bytes matching
the scanned archive. Six prior releases preserved; no game launch/probe.
Microsoft [signing guidance](https://learn.microsoft.com/en-us/windows/apps/package-and-deploy/code-signing-options)
and [MpCmdRun guidance](https://learn.microsoft.com/en-us/defender-endpoint/command-line-arguments-microsoft-defender-antivirus)
rechecked October26. No paid signing service/tool install is introduced.

October26 [beacon movement/spatial payload](re/BEACON_MOVEMENT_20261026.md):
DLL10993152 SHA256
ea355feca25bf1c7bad59630a2c994ec0fb711a1c3cdd8d75fab111742c64079.
Full checks/47-export smoke pass; exact22-file enabled/current Defender scan
reports no threats/zero matching detections/unchanged hashes. After the user
closed III, all six verify132 stage hashes and144 protected entries unchanged.
Evidence/recovery:build_check/beacon_movement_20261026/. Exclusions unverified,
certificates0; package/reputation/other scanner acceptance untested. No protection,
dependency, upload, release or game launch/control change.

October26 [locked-door approach payload](re/LOCKED_DOORS_20261026.md): DLL10983424,
SHA256574da7fc17ed8c8a0b2dcc7697566b0833370263f8b31f1bf61cd322da77aa2b.
Full canonical checks,47-export smoke and49data/18sound resources pass. Enabled,
current Defender1.461.211.0 reports no threats/zero matching detections on22 exact
staged files; hashes unchanged. All132 installed hashes match/144 protected files
unchanged after guarded deployment. Includes Warehouse/remote-return and prior
fixes below. Evidence/recovery:build_check/locked_doors_20261026/. Exclusion query
denied/unverified, signing certificates0; outer package/download reputation and
other scanner acceptance untested. No protection/dependency change, external
upload, release or game launch/control/probe.

October26 [Warehouse/remote-return combined payload](re/WAREHOUSE_20261026.md):
DLL10983424 SHA256
bc93b87173047349cf8d6e74ca3a7b1eb654445c72d5812f7fbafa740db3b8e4.
Canonical8275/0 names,141/348/0 wiring,47-export smoke and49data/18sound resource
checks pass. Exact22-file staged Defender scan reports no threats/zero matching
detections/hashes unchanged. All132 installed stage hashes match/144 protected
files unchanged after the user closed FFIII. Evidence/recovery and exact scanner
readiness/signatures:build_check/remote_returns_20261026/. No signing certificate;
protected exclusion queries and outer-package/reputation tests remain explicit
limits. No protection/dependency change, external upload, release or game probe.

October26 [combined ally status/world-event payload](re/ALLY_STATUS_20261026.md):
canonical full checks/47-export smoke pass;49 data/18 sound resources match source.
DLL10959872 bytes, SHA256
b88ebc08a531a1bb841aa99942da0ba54d85750fb0c49a5fbf7d8bfcd669cf74.
Enabled/current Defender1.461.211.0 reports no threats, exit0/no matching detection
events/all22 staged hashes unchanged. Installed all six after the user's close
confirmation;132 stage-to-installed hashes match/144 protected files unchanged.
Recovery, exact scan and final receipts:build_check/ally_status_20261026/.
Existing unsigned/no signing certificate, protected exclusion-query denial and
outer-package/download-reputation limits remain; no settings/protection/dependency
change, external upload, publication, release or game control/probe.

October26 [shop Content-type correction](re/SHOP_COMPARISON_20261026.md):
full build/checks/47-export smoke and49data/18sound resource checks pass. Exact
22-file predeploy stage scanned with enabled/current Defender1.461.211.0,
exit0/no threats/no matching detections/unchanged hashes. DLL10950144 bytes,
SHA2561b5f454bc8d4f3e0c7e9f482c5a634f9ee855c8336fb2e8d1d349299dad637b7.
Five installed games I/II/IV/V/VI match all110 staged payload hashes; running FFIII
was refused by the deployment guard and retains its prior DLL.144 protected files
unchanged against deploy_finalbefore.json. Evidence/recovery/final scan/partial
receipt:build_check/shop_comparison_20261026/. Existing signing, protected
exclusion-query and outer-package/reputation limits remain. No protection change,
external upload, dependency update or game launch/control/probe.

October25 [battle title/party shortcut repair](re/BATTLE_TITLE_PARTY_20261025.md):
10949632-byte DLL SHA256
ca11df243fda6fb1b90ae5405974080e6ed7facfcc7cf0783f7d4d9495ed56bd.
Canonical checks/47-export smoke/49data+18sounds match current sources. Enabled
Defender:22 exact staged files, no threats/zero matching detections/stable hashes.
Guarded all-six delivery:132 installed hashes match/144 protected files unchanged.
Evidence/recovery:build_check/battle_title_party_20261025/verification.json,
security_final_predeploy/, deploy_after.json, installed_payloads_verified.json.
No game launch/probe, dependency/protection change, upload or release. Signing0
and exclusion-query verification false remain limits; no universal scanner claim.

October25 [chocobo/Owen final build](re/CHOCOBO_OWEN_20261025.md):10948608-byte
DLL SHA256807984be33160338bef7f87e4a5fdf5fe2d818dc5a121f250208157b5fc733ad.
Full canonical checks/47-export smoke/49data+18sound resource checks pass.
Enabled Defender found no threats on22 exact staged files, zero matching
detections and stable hashes. All132 installed payload hashes match;144 protected
files retain bytes/timestamps. Final evidence:build_check/chocobo_owen_20261025/
security_final_predeploy2/ and final deploy_after/installed_payloads_verified
receipts. Prior candidate scan/install remains historical. No launch/probe,
dependency upgrade, security change, upload or release. Signing0/exclusion-query
limits remain explicit; no universal scanner/reputation claim is made.

October25 [terminal-transition combined build](re/TRANSITION_ROUTES_20261025.md):
10948096-byte DLL SHA256
0a58ff0667c5f5bcd4ec0674e7026423fa4c0d87317f430fefe8b71241905265.
Full canonical checks/47-export smoke pass;49data+18sounds match. Enabled Defender
found no threats on22 exact staged files, zero matching detections, stable hashes.
All132 installed hashes match and144 protected files retain bytes/timestamps.
III was closed when deployment ran; normal guard preserved. No dependency upgrade,
game launch/probe, security change, upload or release. Signing certificates0 and
exclusion enumeration unverified remain explicit limits. Evidence/recovery and
final receipts:build_check/transition_routes_20261025/.

October25 [patrol/companion/field-menu follow-up](re/NPC_PATROL_TARGETS_20261025.md):
full canonical checks/47-export smoke pass;49data+18sound resources match source.
DLL10944000 bytes SHA256
37ab60d98b07119717a883e49fd540a22d7a5b2a4d1e8511721897f34cb9e09a.
Exact22-file enabled/current Defender scan: no threats/zero detections/stable
hashes. I/II/IV/V/VI installed/hash-verified (110 payload hashes,120 protected
files unchanged); III remains deferred by running-process protection. Evidence:
build_check/npc_patrol_companion_20261025/. No protection/dependency/upload/game
control change; signing certificate unavailable, exclusion enumeration unverified.

October25 [connected floors/treasure/map/shop follow-up](re/NPC_FLOORS_SHOP_LANDING_20261025.md):
canonical build/all offline checks/47-export smoke pass;49 data and18 sounds match
source. Exact22-file Defender scan reports no threats/zero detections/stable
hashes. DLL10932224 bytes SHA256
a9f44da03d374418d02e031f17256ee0f34190915c0d33d4c8516a6e42aaefee.
After the user closed III, all132 installed hashes match;144 protected files are
unchanged. Receipts/recovery/source hashes/native provenance and final scan:
build_check/npc_floors_shop_landing_20261025/. Prior partial III deferral retained.
No game launch/control/probe, dependency upgrade, upload or security-setting change.
No signing certificate; exclusions remain unverified and reputation untested.

October25 [startup diagnostics and silent landing initialization](re/STARTUP_HANG_20261025.md):
full checks/47-export smoke pass. Exact22-file Defender stage/no threats/stable
hashes. DLL10918912 bytes SHA256
07d54d2c8069fa309cd739e8c558e95d47ccbac1949c047fd3a4121fc407ece3.
All132 installed payload hashes match;144 protected files unchanged. Evidence:
build_check/startup_hang_20261025/. The user-approved read-only FFIII snapshot
is outside Git; no game launch/input, dependency install, upload or protection
change. Existing signing/exclusion/reputation limits remain. Startup cause is
unresolved despite the subsequent successful user run.

October25 [floor labels](re/MAP_FLOORS_20261025.md) and
[battle hands/controls](re/BATTLE_GEAR_CONTROLS_20261025.md): full build/checks and
47-export smoke pass. Final DLL10902016 bytes SHA256
8e47ebf353835ccb715241973848462bc2e06f885ae099b73debf516d32a1155
matches the exact22-file Defender stage (enabled/current definitions1.461.186.0,
exit0/no threats/no matching detection events/hashes stable). All six games match
every staged file, including FFII after the user's deploy reply.144 protected
files unchanged against deploy_preff2.json. Evidence/recovery/final receipts:
build_check/map_floor_20261025/. Four unsigned DLLs/no signing certificate,
protected exclusion-query/unverified coverage and outer package/reputation limits
remain. No protections changed, upload, game probe or dependency update.

October24 [Object vehicle routes](re/OBJECT_VEHICLE_SHORTCUTS_20261024.md) and
[NPC name masks](re/NPC_SPOILERS_20261024.md): full checks/smoke pass, exact22-file
Defender stage/no threats/hashes unchanged; every installed file matches in all
six games.144 protected files unchanged. DLL10874880 bytes SHA256
 d75864ec918d7eaeb0300d5a342ff3e9a520983b3aadd27f8554d7117535d627.
Evidence: build_check/emperor_spoiler_20261024/security_final_predeploy/ and
installed_payloads_verified.json. Prior signing/exclusion limits remain; no
security changes, upload, dependency upgrade or game probe.


October24 [combined maintenance delivery](re/COMBINED_MAINTENANCE_20261024.md):
exact22-file predeploy stage scanned with current enabled Defender1.461.181.0,
exit0/no matching detections/unchanged hashes. DLL10871808 bytes SHA256
cac7266d799931e353f9a445498ee57abc4e417b5a145ee582f74804a533870b.
All22 installed files match in all six games;144 protected files unchanged against
the fresh post-close baseline. FFII was deployed after the user closed it.
Receipts: build_check/stat_effects_20261024/deploy_after.json and
installed_payloads_verified.json.
Four unsigned DLLs/no signing certificate and exclusion-query0x80070005 limits
remain; no security changes, upload or outer archive/reputation test.


October24 [Roundworm/H delivery](re/ROUNDWORM_STATUS_20261024.md): exact22-file
stage scanned before deployment with enabled/current Defender1.461.181.0,
scan exit0, no matching detection events and unchanged hashes. DLL10805760 bytes,
SHA2560c5721b60b27935db3a5912ac68c54302f9c1c421b00a6196f54b83db822fe9f.
Receipts: build_check/roundworm_room_20261024/security_predeploy/.
Five games updated; FFII process guard deferred installation until closing.
Installed manifests/protected-file verification are recorded separately.
Existing signing/exclusion limits below remain; no protection changes or upload.

October24 combined [Leviathan/MP delivery](re/LEVIATHAN_20261024.md):
final22-file stage scanned before installation with enabled/current Defender,
no threats or matching detection events, unchanged hashes. All six installed
payloads match that stage;144 protected files unchanged. DLL SHA256
c3a7160030c86c010aad513c139f3a8b9b78d01a3a68c350724657773b3aede7.
Receipts: build_check/leviathan_20261024/security_predeploy/ and deploy_after.json.
Existing signing/exclusion-query limits below remain; no protection changes,
external upload or outer package/reputation test.


October24 [three-part MP correction](re/PARASITE_THREE_PARTS_20261024.md):
the final phase-specific DLL/dependencies were scanned before installation;
security_final_predeploy under build_check/parasite_three_parts_20261024/ binds
the22-file stage to DLL73c8332982e078689efd6e6d0c14452503cfdad00948cc1b14305171e646fafc.
Enabled/current Defender1.461.181.0 reports no threats, unchanged bytes and no
matching detection events. security_predeploy in that task is an earlier
unshipped candidate, not the final payload. Existing signing/exclusion limits
remain. No protection changes or external upload.

October24 subsequent [equipment/MP delivery](re/BATTLE_ITEM_EQUIPMENT_20261024.md)
was scanned before installation using security_payload_check.ps1 -BuiltPayload.
This mode takes the fresh canonical out/hid.dll plus verified identical installed
dependencies, using deploy_before.json; it does not claim all games are already
updated.22-file stage, current definitions1.461.181.0, no threats, unchanged bytes
and no matching detection events. Final deployed hashes match the scanned stage.
Evidence: build_check/battle_item_equipment_20261024/security_predeploy/ and
deploy_after.json. Existing unsigned/no certificate and protected exclusion-query
limits below remain; no new external upload or security-setting change.

October24 user requirement applies to subsequent development and deliveries.
The current follow-up was already installed when the requirement arrived; its
exact final installed payload was then checked before this handoff. This record
does not certify previous releases or universal scanner acceptance.

December 11 FFVI Storyline delivery through the entrance to Figaro Castle.
The smoke host resolved all 47 exports. Defender reported zero detections
and unchanged hashes for the 22 staged files. The installed files matched
the manifest and 27 saved and configuration file states matched the
preflight snapshot. The installed DLL SHA-256 is
`b9a7ceb67b1f7e0a470832c7a40dfe7a372805d416dd4b91db51187bc324e804`.
The scanner receipts and install record are under
`build_check/ff6-figaro-20261211`. No signing certificate was available.

The subsequent FFVI Figaro Castle Storyline delivery uses DLL SHA-256
`2f3a6d7dfaa12c9e2ac45a010e4bd88c6b663624857b4c71c7a90aa857390043`.
The smoke test resolved all 47 exports and Defender found zero detections.
All 22 exact files matched after both the scan and installation. The
27 protected file states matched before and after installation. Evidence
is under `build_check/ff6-figaro-interior-20261211`.

The FFVI Returners and Arvis follow-up used DLL SHA-256
`98285e7879f71c325047770da36c1a0af082a505dc55c2bfad01b2ca8ff47380`.
The smoke test resolved all 47 exports. Defender scanned all 22 exact
files with zero detections and unchanged hashes. The installation
matched those 22 files and preserved 27 protected file states. Evidence
is under `build_check/ff6-returners-20261211`.

The FFVI Sabin and Nikeah follow-up used DLL SHA-256
`e579d2d4d103c05179a06fd500e889273577220375ab6bd40d852fd2e507e78d`.
The smoke test resolved all 47 exports. Defender reported zero detections
and unchanged hashes on the 22 exact files. The installation matched all
22 and preserved 27 protected file states. Evidence is under
`build_check/ff6-sabin-20261211`.

The FFVI Narshe to Opera House follow-up used DLL SHA-256
`86b751747cc6436535e57b592b7371ce0292db453d741d2d889de7e47d3684ee`.
The smoke test resolved all 47 exports. Defender reported zero detections
and unchanged hashes on the 22 exact files. The installation matched all
22 and preserved 27 protected file states. Evidence is under
`build_check/ff6-narshe-opera-20261211`.

The FFVI Vector and Magitek Factory follow-up used DLL SHA-256
`a874612fcb782711ac4777e3773b97fdbe81a3d5f94aec108eac587d8c1e0994`.
The smoke test resolved all 47 exports. Defender reported zero detections
and unchanged hashes on the 22 exact files. The installation matched all
22 and preserved 27 protected file states. Evidence is under
`build_check/ff6-vector-factory-20261211`.

The FFVI Maduin memory and Narshe follow-up used DLL SHA-256
`561b23da99624f3d1f4e565484705b96b6c67361dcc7ba34d60458595a810b99`.
The smoke test resolved all 47 exports. Defender reported zero detections
and unchanged hashes on the 22 exact files. The installation matched all
22 and preserved 27 protected file states. Evidence is under
`build_check/ff6-esper-memory-20261211`.

The FFVI Narshe departure and Sealed Gate approach used DLL SHA-256
`cff1991e6f1fc3e33fd62703039b35899756340345f123edec946c56b1647b46`.
Smoke resolved all 47 exports. Defender reported zero detections and
unchanged hashes across 22 exact files. The installation matched all 22
and preserved 27 protected file states. Evidence is under
`build_check/ff6-sealed-gate-20261211`.

The FFVI grounded Blackjack, Palace and Albrook voyage update used DLL
SHA-256 `98a9fe6ce3a3e632f6812d88a5969e22a0f65a3b41a10850c2df7d7d6ab18169`.
Smoke resolved all 47 exports. Defender reported zero detections and
unchanged hashes across 22 exact files. The installation matched all 22
and preserved 27 protected file states. Evidence is under
`build_check/ff6-palace-20261212`.

## Loading, privileges and build inputs

The mod is an ordinary native x64 DLL using the game's established hid.dll
proxy-loading route. All47 system HID exports forward unchanged. MinHook hooks
the verified local game's methods for accessibility. Company/file description
identify the FFPR Screen Reader Project and accessibility mod; required proxy
filename does not claim Microsoft or Square Enix authorship. No executable
packer, obfuscated downloader or additional launcher is introduced.

build.bat uses the installed Visual Studio18/CMake toolchain, compiles mod-owned
source, embeds checked data/sounds and runs the offline suite. deploy.bat is
separate, refuses running games and writes only approved mod/runtime payloads.
Preference/dependency receipts verify preservation. Deployment never launches
games, installs/repairs Prism, changes security settings or requests Windows UAC.
Existing filesystem access remains subject to the host's permissions.

SDL3 has its established runtime hash. OpenAL Soft's eight-file pinned payload
and Prism0.18.3 upstream release/commit/hash are verified by the existing
dependency tools and prism.lock.json. Native game source remains outside Git.
The PE evidence records x64, ASLR, high-entropy VA, DEP/NX and a security cookie.
Control Flow Guard is not enabled in this established build; no hardening was
weakened for this task, and no new CFG compatibility claim is made.

## Exact local delivery check, October24

Final DLL10793984 bytes, SHA256
3c8562206a2fe22ca9540a4349cff82ec04c68ee645e34db8f7e5f8df73b5b82.
All six installed copies match. The local scan staging manifest contains22
exact installed files: hid.dll, SDL3.dll, private OpenAL Soft and Prism runtime/
license payload. Each staged hash matches every installed game's corresponding
file. Game executables, game code, saves, settings and waypoints were excluded.

Windows Defender is the registered antivirus, with antivirus and real-time
protection enabled. Engine1.1.26090.9/product4.18.26090.9 used signatures1.461.179.0,
updated October23 at19:46 Pacific; reported age0 and not out of date. Microsoft's
installed MpCmdRun utility has a valid Microsoft Windows signature.

Its custom directory scan returned0 and explicitly reported no threats. All22
staged hashes were unchanged afterward. Matching detection/remediation events
were not found. Scan times, version/definition state, output/events, manifest,
signatures and PE hardening are retained in ignored
build_check/mysidia_objects_20261024/security_verified/. The initial exclusion
preflight and first successful scan are separately preserved in security/.

Coverage limit: Windows permits this user's custom scan but requires admin rights
to inspect exclusions. The exclusion query returned0x80070005; the exclusion list
is unverified. This is a permissions limitation, not a malware detection. No
protection/exclusion setting was changed and remediation was not disabled.
The record says Defender reported no threats; it does not claim full visibility
into administrator policy or acceptance by other products.

## Signatures and remaining distribution gaps

The mod DLL, SDL3, OpenAL Soft and Prism report NotSigned. Third-party bytes and
provenance were preserved; no dependency signature was stripped or replaced.
CurrentUser/My and LocalMachine/My contain no available code-signing certificate.
No trusted signature/timestamp can be produced with the available identity.
Do not substitute a self-signed public-trust claim or obtain signing credentials/
services/tools without authorization. Unsigned status is distinct from a malware
detection or downloaded-file reputation verdict.

No installer/archive was created in this follow-up. Outer-package scanning,
download-origin/SmartScreen reputation and installation/update/uninstall under
downloaded-file trust prompts remain untested. No private binary/source was
uploaded to a public scanner or vendor, and no game was launched or probed.

## Maintained workflow and safe extension

October28 per-target Draw/Boost candidate:11095040 bytes, SHA256
3e3be68a07fe9b2cb6ffa506724c8f2f0582c6b06134ef2fda62422457280d72.
Fresh Defender scan reports no threats across22 exact staged payload files;
all hashes remain unchanged, with no matching detection/remediation events.
Evidence:build_check/ability_targets_20261028/security_predeploy/ contains the
manifest, scanner/version/definition/time records, signatures and coverage limits.
Exclusion query remains OS-denied/unknown; no signing certificate, outer package,
reputation test or external upload. After player closure, FFIII-only installation
passes22 scanned installed hashes,144 protected unchanged and other five games'
payloads unchanged. The running-game guard blocked the first copy. No game
launched/probed. Receipts/recovery are adjacent to the scan evidence.

tools/security_payload_check.ps1 accepts a fresh EvidenceDirectory under the
workspace, adjacent to the verified deployment receipt. It stages only intended
payload files, compares all-six hashes, records Authenticode/certificate capability
and Defender readiness, scans locally, records coverage limits, and verifies bytes
after scanning. It neither signs nor changes protection. Preserve every prior
evidence folder and investigate errors/detections before interpreting results.

For future releases, validate source/dependency provenance and hardening; use the
established trusted signing identity if one becomes available; verify signatures
and timestamps, then scan the exact final contained payload and outer package.
Any changed artifact needs new hashes and applicable checks. Record scanner/
definitions/time/results and test installation with protections enabled within
existing permissions. The current extracted-file scan does not cover a future ZIP.

Retain any detection's exact name/hash and investigate code, dependency and
installer behavior. Do not rename/repack/rebuild merely to change a verdict,
disable protections, add blanket exclusions or silently submit samples. Vendor
false-positive submission and artifact uploads require existing authorization.
An unresolved detection is distinct from the unsigned/reputation gaps above.

## November 12 FFIV Underworld routing

Focused build, three navigation fixtures, 8,427 native-name checks and the
47-export smoke test passed. The installed FFIV `hid.dll` is 13,438,976 bytes
with SHA256 `6db637319016d3dc187e8725e717664b130f1d6ad6f2cad76546f4f187fe076c`.
Defender definitions `1.463.267.0` reported no threats on the 22 exact files,
with zero matching detection events and stable hashes. The OS denied the
exclusion query. The build has no signing certificate or outer package.
All 22 FFIV installed hashes matched. The installer preserved 138 protected
file states and the other five game payloads. It verified Prism read-only.

Evidence is in `../tools/ff4_underworld_20261112/delivery` relative to the
checkout. Recovery uses source checkpoint `cc1ce8d0cb76ab48738199a53203e95879521277`
with the documented focused build, smoke, scan and FFIV deploy sequence.
Its prior installed DLL hash is
`c9f1072d36f1f1c3b43c2b0f3833632c8bef3483c28eef68babf35f4d1d17acb`.

## December 10 FFV Fork Tower and battle Items

The FFV-only update includes Fork Tower Storyline and Left/Right event labels,
the battle Items entry change, the Pirates' Hideout route, and the Kuza
altar-room exit label. Six named checks and seven executions passed. The
production DLL embeds 79 verified assets. The smoke test resolved and
forwarded 47 exports.

Installed DLL SHA256
`8b2a532d95539285cdc873b6456d4b38c2787026eee0d0bcbf7e20be9084224a`.
Defender definitions 1.465.33.0 reported no threats for the 22 exact files.
All installed hashes, 27 protected file states, and seven save files
matched. Windows denied the exclusion query. No signing certificate was
available. The game stayed closed during the guarded installation.

Receipts are in `build_check/ff5-pirates-route-20261210/fork-and-items-install`.
The previous installed DLL SHA256 was
`73f760366032e8da55210af3d72d82bf08a0dc86bce1cb7b7c49c939cda97131`.

## December 11 FFV Rift Ruins chest

The focused route checks, all 79 embedded resource comparisons and the
47-export smoke test passed. Defender definitions `1.465.48.0` reported no
threats across the 22 install files, with no matching detection events.
The exclusion query was unavailable and there was no signing certificate.
The guarded FFV installation matched all 22 checked payload hashes and
preserved 27 protected file states and all seven saves.

Installed DLL SHA256
`b5b48f848d7aa87efd7a78e65fcb90dd670f9fbdaed2a8ce14665134ce2cece8`.
Prior installed DLL SHA256
`c34cbe815b1efc40168c0bbc7d5945216244f84ddf0552a81960c06eba81112e`.
Receipts are in `build_check/ff5-rift-chest-20261211/rift-chest-install`.

## December 11 confirmed enemy status and Rift labels

The focused battle, native cues, NPC naming and scanner checks passed.
The build verified 79 embedded resources and the smoke host resolved all
47 exports. Defender definitions `1.465.48.0` reported no threats across
the 22 exact payload files. The exclusion query was unavailable and
there was no signing certificate. Both installed payloads matched the
scan. Each installation preserved its 27 protected file states, plus
seven saves in FFV and eight saves in FFVI.

Installed DLL SHA256
`3e9e0a2e6065226b44f04b4fd23ee265668f583cedba74bb296d5cd6a261ef8d`.
The previous installs and verified receipts are recorded in
`build_check/visible-enemy-status-20261211`.
