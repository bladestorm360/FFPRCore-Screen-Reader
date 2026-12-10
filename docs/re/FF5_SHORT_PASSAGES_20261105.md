# Ordinary FFV doors and hidden passages

This slice covers the Bal treasury and basement, the pirate hideout door,
the Phantom Village box, the Ronka switch and the two Rift doors. Each
passage uses one ordinary control and the native state governs what lies
beyond it. None needs a new Shift+G guide. The source check pins each
contact and the corresponding native initializer.

The Bal treasury uses one area-local latch. The basement door opens from
the Jachol side and retains its locked dialogue from the castle side. The
Phantom Village box clears its local obstacle. The pirate door and Ronka
switch each use their own persistent receipt. The two Rift doors share
their original receipt. The focused checks distinguish route access to the
Bal basement door from access to the passage beyond it.

Ten assertions over three route legs passed. All seven before-and-after
state checks matched the native initializers. The ten source dispositions
and 117 canonical producer guards passed. The production data already
represents these passages correctly. No production change was needed in
this slice. 88 FFV discovery leads remain in the broader audit.

## December 10 Phantom Village accessory counter

After the box moved, the field log recorded successful routes to the
accessory counter while the browse announcement reported that the shop
was unreachable. The same party position worked on the next browse
press. A second false warning occurred while the party was already at
the counter. The accessory seller is actor 19 on map 183. Its four
native counter contacts use one aisle. The seller's movement between
route capture and speech could veto a successfully computed route.
The browse producer now accepts direct route evidence for that exact
local shop while retaining the box gate and normal movement checks.
`ff5_short_passages_check` replays the gate and the logged approaches.
`navigation_speech_check` reproduces the move between route capture and
announcement.

Two display chests behind the same counter have no item or interaction
script. The native and connected-map scanners omit those exact actors
from browsing. Native collision and the separate pub treasure remain
in the map data.
