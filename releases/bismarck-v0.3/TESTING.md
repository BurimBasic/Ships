# BISMARCK COMMAND v0.3 verification — 2026-11-18

## Build and release

Real-mode DOS COM, GNU `.arch i8086` / `.code16`: **46,471 bytes**, SHA256 `3b03a569a3464d86a8f3b1b2cd16eee5899d4f1dff3811626a5549695bab836d`. Two consecutive builds match. Image end B687h leaves18,809 bytes before the segment end for the stack. Two16KiB RAM buffers remain the only separate rendering allocations. Runtime graphics, map, navigation, sounds and masked sprites are embedded.

Original SHIPS v0.14 stays56,305 bytes / SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`. No SLOW1, TANKS or GitHub deployment. Local stage `releases/bismarck-v0.3` preserves previous releases. Installation backs up the previous add-on, verifies checksum, reruns the installed COM `/TEST` at240 and keeps normal launch4770.

## Reproduced problems and fixes

The open DOSBox instance predated installation of v0.2 and still held the previous executable in memory. Updating the file does not update that running instance; the corrected version is restarted after install.

The old fire controls polled held-key state only once per simulation frame. A complete key-down/key-up between slow frames disappeared. An actual IRQ/timer AUTOTYPE run at240 recorded only one accepted shot for five spaced Enter presses. The game now latches fresh key-down events in its keyboard IRQ and atomically consumes them during controls. Enter, both Shift keys, Tab, R, M, arrows and Escape retain short presses; OS auto-repeat does not create fresh commands while a key remains held.

Radar contacts previously occupied3 pixels and could blend into the grid. New5×5 course-oriented silhouettes have14 bright pixels in the controlled fresh-contact frame, then12 magenta and6 sparse magenta pixels in the fading fixture. They still appear only when scanned and expire after90 simulation steps. The aiming reticle is removed completely from the radar. The pencil trajectory remains on paper.

Smoke now uses colour3 (CGA light grey), becoming sparse instead of switching to the cyan hull colour. The default message distinguishes RADAR SCANNING from CONTACTS with a count; fire, reload and range refusals retain separate messages. Reload time has a separating space before the ownship coordinate.

## DOS and visual checks

DOSBox-X CGA /8086, fixed4770 and fixed240: **/TEST PASS,13 stages**. New stage13 covers a queued Enter tap with the held state already released, a queued Shift tap across an existing fire latch, and two distinct queued Tab taps. Prior terrain, ranges, actual shot damage, rock collision, homing generation safety, radar, off-chart projection and real-hit/near-miss checks remain.

`/VIS` writes38 actual16KiB B800 captures. The visual audit checks shared A–L /1–8 axes and visible radar grid lines, scanned contact fade/expiry, pencil-only paper changes, actual gun/mortar/missile effects and real Bismarck hull impacts. It explicitly compares START/CURSOR radar crops to ensure aiming does not appear there, checks grey-only smoke changes in a muzzle region, and requires a large bright echo. Five dirty/full cleanup/flight comparisons are identical.

The new larger echoes use precomputed phase-aligned packed CGA colour/mask rows rather than per-pixel plotting. All38 frames before/after this optimisation are byte-identical. Frames were visually reviewed for contacts, grey smoke, salvo, launch and hull-hit effects.

## Live keyboard, timer and audio-path regression

`scripts/check-command-live.ps1` compiles an instrumented copy of the normal game loop, keyboard IRQ and36.4Hz speaker/BIOS timer. It adds trace writes/captures and an automatic diagnostic stop. DOSBox-X AUTOTYPE injects five real guest key makes: Enter, left Shift, Enter, right Shift, Enter, followed by Escape. This does not directly set game key-state bytes. Sound remains enabled.

| Profile | Physical fire presses | Fire orders received | Accepted shots | Contacts observed |
| --- | --- | --- | --- | --- |
|240 |5 |5 |3 |1 |
|4770 |5 |5 |5 |4 |

At240 two correctly received orders arrive before reload ends and are refused; no physical fire press is lost. The normal-speed run reaches360 simulation steps /720 timer IRQs. The240 run exits at130 steps /820 IRQs. First detection remains simulation step102: about5.6s at normal speed, longer in wall time when rendering is saturated at240. Raw24-byte per-frame traces, final B800 frames and results are archived. This is emulator input/IRQ verification, not physical keyboard or XT acceptance.

## Full simulated battle and clearance

At240 and4770, the normal-damage fire-control test completes950 steps,8 sunk,36/36 hull, victory. No invulnerability or forced kills. Each logic step is logged; presentation is sampled every8 steps. The full-hull audit performs15,380 terrain checks, observes all8 spawn generations, minimum enemy separation139, minimum ownship-hull gap158, maximum stuck count0 and1,732 moving-enemy steps. Real collision fixtures separately demonstrate that hostile shells can damage Bismarck and a close miss cannot.

## Timing

Same DOSBox-X settings,200 unpaced opening-scene steps, sound off and no player fire orders; initialisation and file output excluded. Live play is capped to18.2Hz. These are diagnostic rendering capacities, not physical XT performance.

| Build/mode | Cycles | BIOS ticks /200 frames | ms/frame | Diagnostic frames/s |
| --- | --- | --- | --- | --- |
|v0.2 dirty |240 |517 |141.98 |7.04 |
|v0.3 dirty |240 |497 |136.49 |7.33 |
|v0.3 forced full |240 |770 |211.46 |4.73 |
|v0.2 dirty |4770 |45 |12.36 |80.92 |
|v0.3 dirty |4770 |44 |12.08 |82.76 |
|v0.3 forced full |4770 |98 |26.91 |37.16 |

About3.9% fewer BIOS ticks in the240 opening benchmark despite larger echoes. Final dirty/full frames match. Physical4.77MHz acceptance and saturated combat throughput remain open. Actual PC Speaker listening acceptance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music and human balance acceptance also remain open. The add-on currently uses PC Speaker effects.