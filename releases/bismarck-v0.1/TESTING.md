# BISMARCK COMMAND v0.1 verification — 2026-11-18

## Build

Real-mode DOS COM, GNU `.arch i8086` / `.code16`, **34,189 bytes**. SHA256 `cf3a802d95c17d5dd23cf81d98a93d28ec085fbfbc2ffa573246db278471925f`. Two consecutive builds match. Image end is869Dh, leaving about30KiB before the top of the COM segment for the stack. The program retains its64KiB DOS block and allocates two16KiB buffers. All art, map, navigation fields and PC Speaker effect sequences are embedded.

`scripts/build-bismarck.ps1` generates deterministic art/map tables and assembles the standalone COM. `scripts/build.ps1` still builds the original SHIPS v0.14 with SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`; the installed campaign binary matches it. Extracting shared speaker and angle code did not alter campaign bytes.

## DOS and visual checks

DOSBox-X, machine=cga, cputype=8086, fixed4770 and fixed240. `/TEST PASS` covers11 stages: terrain classification, different weapon ranges, coast/mountain blocking, arrow and Tab latching, rejected orders without reload consumption, real gun damage, mortar impact against a crag, a homing kill, target-slot generation protection, radar detection/expiry, and ownship-centred projection/range clipping.

`/VIS` writes24 actual16KiB B800 captures. `tools/audit-command.mjs` checks:

- Active but unscanned enemies do not change the initial frame.
- Arrows move chart selection; changing from guns to mortar changes range indication.
- Mortar fire hits the mountain, leaves the covered enemy at3HP and player at36HP; range and impact state are logged in SCENE.BIN.
- A contact appears after the beam scans it, fades from white to magenta to cyan after45/75 steps, and disappears after90. The ownship marker stays in the centre.
- East, south and west sweep directions are rendered correctly.
- Dirty and forced-full rendering produce identical complete frames during flight, after debris clears and after rotating the radar beam. There are no intermediate erase frames; drawing happens in RAM before dirty spans reach VRAM.

Visual review includes the complete instrument panel, native Bismarck drawing, matching chart coordinates/PPI selection, a detected contact, missile launch, mountain impact, western heading, and the victory screen. The PPI uses cyan in the available CGA palette. Its48×36-pixel rim accounts for the aspect ratio of a320×200 image on a4:3 display. This is a stylised gameplay radar, not a physical radio-propagation simulation.

## Full simulated battle

`scripts/check-command-wave.ps1` runs the same8-raider battle at4770 and240. Its diagnostic fire-control bot uses scanned positions, recorded course, weapon ranges, reloads and terrain checks. It does not grant invulnerability or force kills. Both runs finish at **960 logic steps, 8 sunk, 34/36 hull, victory**. Every logic step is recorded; visual presentation is sampled every8 steps, so this test is not a real-time performance measurement or a human balance acceptance test.

The trace audit checks the full14-pixel enemy hull clearance against map tiles and other ships, including the256×56 Bismarck hull. Result:15,986 terrain-tile checks, minimum enemy separation115 world pixels, minimum player-hull gap54, maximum consecutive stuck count0, all8 spawn generations observed and1,712 moving-enemy steps. Maximum4 concurrent enemies. Wave results and traces are archived with the release.

## Performance

Same DOSBox-X settings,200 unpaced logic/render steps, sound off, BIOS-tick timing excludes initialisation and file output. This is the opening scene with progressive enemy spawns and no player fire orders; saturated combat rendering has not been benchmarked separately. Live play is capped to the18.2Hz simulation clock. Benchmark FPS describes rendering capacity in this diagnostic, not live gameplay speed or physical XT performance.

Before optimisation (`b8fefbb645bb59ed99f792bd4f51754e05a05d1a7b25b822edfe667c8a8a6f73`), dirty rendering at4770 used61 BIOS ticks for200 frames; the final build uses39 ticks. Full rendering used106 and98 ticks respectively. The old and new final CGA frames are byte-identical.

The final build caches the radar grid in the RAM backdrop until ship motion shifts it by a pixel, restores only the circular instrument bounds during normal sweeps, and limits aim-line dirty spans to their actual bounds.

At fixed240, two runs per mode agree: old dirty rendering667 BIOS ticks /183.18ms per frame, final dirty470 ticks /129.07ms per frame, a29.5% reduction. Final diagnostic capacity is7.75 frames/s at240; normal4770 capacity is93.37 frames/s before the live18.2Hz cap. Forced-full rendering at240 used905 ticks before and770 after. Final dirty/full CGA frames are byte-identical. Reports preserve hashes and raw timing counts. Low-cycle saturation remains a limitation; fixed cycles do not certify physical4.77MHz acceptance.

## Install and open acceptance

Local-only release stage: `releases/bismarck-v0.1`; installed separately as `play/BISMARCK.COM`. The install script verifies the release checksum, backs up an existing add-on, creates the BISMARCK shortcut with normal4770 launch and reruns the installed COM `/TEST` at240. The installation record is `play/COMMAND-INSTALL.json`.

Physical XT/8088 timing, actual PC Speaker listening acceptance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music, and human balance/playthrough acceptance remain open. The add-on currently uses PC Speaker effects. No SLOW1, TANKS or GitHub deployment is performed.
