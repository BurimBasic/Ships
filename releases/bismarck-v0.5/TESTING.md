# BISMARCK COMMAND v0.5 verification — 2026-11-30

## Exact build

Real-mode DOS COM, GNU `.arch i8086` / `.code16`: **50,487 bytes**, SHA256 `e422e495dc7680ef91905c4d4cfa8b0138aee39d8f7a9f23c752b2be0ad7210e`. Two consecutive builds match. Image end C637h leaves14,793 bytes before segment end for stack. The COM stays below56KiB; runtime assets are embedded. Two16KiB RAM buffers remain the separate rendering allocations. SHIPS v0.14 stays56,305 bytes / SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`.

## Mortar distance feedback

The weapon's four-cell range was measured from Bismarck north of the chart, while the UI only said R4. It now shows MAX4 and a distance/limit readout such as3.3/4 CELLS IN or4.3/4 CELLS OUT. The distance is radial from Bismarck, not a row count. The existing reduced squared-distance firing rule is unchanged. An8-step integer square root derives a distance rounded upward to0.1 cell; no floating point or186+ instruction.

The paper chart adds a dotted pencil arc for the selected weapon's maximum range and a small cross at the assigned point. The radar still has no aiming overlay. A compressed clean paper patch is restored in the RAM backdrop only when the projected ship position or selected weapon changes; the arc is cached, not redrawn to VRAM every frame. Trajectory/target marking is composed offscreen and committed through dirty CGA spans.

## DOSBox and graphics verification

CGA /8086, fixed4770 and fixed240: **/TEST PASS,18 stages**. New stage18 checks mortar G3 at33 tenths/in range, G4 at43/out, and near-boundary points at40/in and41/out. Prior keyboard latches, ended-battle restart, blind/homing missiles, rock cover, radar and real hull-hit/near-miss tests pass.

`/VIS` writes **53 real16KiB B800 frames**. DISTIN/DISTOUT show3.3/4 and4.3/4; EDGEIN/EDGEOUT cover the limit. DISTGUN changes the maximum-range arc. Returning to mortar produces a frame byte-identical to the earlier mortar frame. DISTBACK/DISTFULL match, proving clean cached redraw after weapon switching. Eight dirty/full comparisons and all earlier visual audits pass. The target cross uses two proper diagonals within its marked5×5 bounds. CGA captures were visually reviewed for text layout, target cross, paper range arc, clipping and unchanged radar.

## Full simulated battle

At240 and4770, the normal-damage diagnostic bot completes950 steps,8 sunk,36/36 hull and victory, without invulnerability or forced kills. Every logic step is recorded; visual presentation is sampled every8 steps. Full-hull audit:15,380 terrain-tile checks,8 spawn generations, minimum enemy separation139, minimum ownship-hull gap158, maximum stuck count0 and1,732 moving-enemy steps.

## Timing

Same DOSBox-X profiles,200 unpaced opening-scene logic/render steps, sound off and no player fire orders. Initialisation/file writes excluded. Live play is capped to18.2Hz; these capacities are not physical XT acceptance.

| Build/mode | Cycles | BIOS ticks /200 frames | ms/frame | Diagnostic frames/s |
| --- | --- | --- | --- | --- |
|v0.3 baseline dirty |240 |497 |136.49 |7.33 |
|v0.5 dirty |240 |512 |140.61 |7.11 |
|v0.5 forced full |240 |785 |215.58 |4.64 |
|v0.4 baseline dirty |4770 |44 |12.08 |82.76 |
|v0.5 dirty |4770 |45 |12.36 |80.92 |
|v0.5 forced full |4770 |99 |27.19 |36.78 |

The new guide/readout costs about3% in the240 opening benchmark versus the preserved v0.3 measurement; normal4770 differs from v0.4 by one BIOS tick over200 frames. The baseline240 benchmark belongs to v0.3, not v0.4. Dirty/full final CGA frames match. Cache updates avoid a whole-chart redraw on ordinary frames.

## Installation and open acceptance

Local-only stage `releases/bismarck-v0.5`, previous COM backup, checksum verification and installed `/TEST` at240. Normal launch4770. Source, raw CGA captures, full wave traces, benchmark reports and installation/launch records accompany the release. Previous versions remain preserved; no SLOW1, TANKS or GitHub changes.

Physical XT4.77MHz, actual speaker listening acceptance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music and human gameplay balance remain open. CGA/8086 software and PC Speaker effects are implemented. Saturated low-cycle rendering remains limited.