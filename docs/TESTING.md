# SHIPS v0.14 verification — 2026-11-17

The separate BISMARCK COMMAND v0.6 add-on (2026-12-06) has its own [test report](BISMARCK-TESTING.md). Shared speaker/angle routines were extracted into includes; rebuilding SHIPS still produces the exact v0.14 checksum below. The add-on uses a separate COM and shortcut.

## Exact build

- Real DOS COM: **56,305 bytes**, SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`.
- GNU `.arch i8086`, `.code16`; two consecutive builds match. No DOS extender,186+ instruction or external runtime asset.
- Image end DCF1h, below reserved runtime data at E100h. Navigation/map/radar/particle data end at ED20h, leaving4,832 bytes for stack through FFFFh. COM remains below56KiB.
- DOS allocations unchanged: frame16KiB, world phases192KiB, boss12KiB, sprite8KiB, radio4KiB; speech adds32KiB for PC Speaker or128KiB for aligned SB DMA. Short effects add no DOS allocation.
- Previous installed v0.13 and its complete source/evidence remain preserved. Local install makes another timestamped COM backup. SLOW1/TANKS are unchanged.

## Bismarck missile regression

Root cause: projectile type4 jumped directly to player collision and bypassed terrain. It now checks crag tiles25–40 before testing player collision. Ordinary coast can still be crossed. This check applies to Bismarck's hostile homing missiles.

DOS `/TEST` adds stages32–35:

1. Keep one real missile created by `enemy_fire` for Bismarck. At x192 it advances from y124 to127 above low shoreline, then hits the high crag at y130. It becomes inactive, creates rock debris and leaves the covered player at3 lives.
2. The same missile at x144 crosses the lower shoreline and stays active; the fix does not make all island tiles tall obstacles.
3. With no intervening crag, the missile still hits and damages the player. Terrain handling does not bypass ordinary damage.
4. Repeated equal-priority sounds do not restart their envelope, a blast overrides a gunshot, muting stops a pending effect, and speech blocks a new effect.

`/TEST` and **42 real B800 captures pass at fixed240** in DOSBox-X CGA/8086. `/VIS` adds `RMIS0`, `RMIS1`, `RMISHIT` and `RLOG.BIN`. The log records actual shot type4/owner1, positions124/127/130, active states1/1/0 and unchanged3 lives at all stages. Visual review shows the incoming missile and its impact on the crag.

All prior audits pass: cached/direct bosses, reversed boss, dirty/full equality, dust cleanup, progressive radio text and clean dismissal, radar detection/expiry, correct bottom HUD help and two real aircraft bomb drops.

## New combat effects

Nine short procedural PC Speaker envelopes: gun, heavy gun, splash, metal impact, rock impact, explosion, missile launch, mine placement and bonus pickup. Pattern lengths are3–8 frames, including short silent gaps. An equal/lower-priority event cannot repeatedly restart an active pattern. Speech preempts effects. Offscreen distant shots/impacts are filtered. Expired bonuses do not trigger pickup audio.

The **existing36.4Hz frame IRQ** advances each pattern. There is no new high-rate interrupt and no busy wait in effect playback. The handler preserves its registers, sets DF for the sample-table read and performs no DOS call. Each PIT2 divisor is programmed only when its envelope advances. A rest gates the speaker without prematurely cancelling the remaining envelope.

`scripts/check-sfx.ps1` captures real DOSBox audio with no SB or OPL and records9 events over54 BIOS ticks. All9 finish,54 envelope steps are executed, and the player's ship moves while sound plays:

| Cycles | frame IRQ ticks | rendered/game steps | effect steps | pending | player X |
| --- | --- | --- | --- | --- | --- |
|240 |109 |39 |54 |0 |432 |
|4770 |108 |54 |54 |0 |469 |

Frame/BIOS timing stays at the expected2:1 ratio within a tick. `tools/audit-sfx.mjs` checks the actual16-bit WAV signal and exact effect count. Both captured signals pass. The low-cycle renderer presents fewer frames, while effect durations remain governed by the same36.4Hz clock. This is not a claim that saturated combat reaches36fps at240 cycles.

The nine existing speech/Morse audio profiles also pass at fixed4770: PWM, SB, AdLib fallback, Morse, PWM/SB scrolling, HIT/PWM, HIT/SB and carrier scrolling. Speech consumes its full sample count and stops; realtime profiles retain41/41,39/39 and40/40 frames. English voice recordings/codec and rare Morse are unchanged from v0.13.

## Gameplay and timing

Complete first wave at fixed240 with normal damage and a rendered frame per simulation step: **1,132 steps,6 ships sunk,3 lives,harbor8/8,victory**. This diagnostic runs simulated steps as fast as it can; its wall duration includes initialization and logging and is not the live-game tick rate.

Camera audit:480 presentations, maximum2px motion, no reverse camera motion while steering east,98,304 checked world pixels and clean half-phase restoration.

Same silent scrolling benchmark against preserved **v0.13** source, two runs each,100 simulation steps/200 presentations at fixed240:

| Version | BIOS ticks, runs1/2 | presentations/s |
| --- | --- | --- |
|0.13 |351/351 |10.37 |
|0.14 |351/351 |10.37 |

No measurable regression in this scene. Active-effect timing/movement is checked separately above; the silent scrolling test does not certify the cost of every combat scene.

Full-hull enemy navigation captures cover10,800 steps over levels7/8/9/5/10. No NPC overlaps or land intrusions. Undamaged carrier immobility is intentional. Ordinary ship stalls remain under600 steps.

Boss diagnostics retain ordinary lives/damage: level5 loses at544 steps with carrier4HP; level10 sinks9 escorts and retains3 lives but loses its harbor at4,052 steps. The bot does not guarantee campaign completion. These checks do not certify manual difficulty balance.

## Launch, installation and limits

**Normal launch is fixed4770** by the user's latest instruction. Both desktop SHIPS and RUN-LOCAL.cmd use this profile. Fixed240 remains a test profile; the installer retests the installed COM at240 without changing normal launch speed.

Installation is local only, with backup, exact checksum and installed `/TEST` result in `installation.json`. Release artifacts include source, raw graphics/audio, shot observations, navigation traces and test records.

Open: saturated combat and voice PWM performance at240, physical XT4.77MHz acceptance, actual speaker/card sound, manual campaign balance, native EGA/VGA, hardware acceptance of AdLib/SB auto-detection/music. DOSBox cycle settings are not proof of physical XT speed. The December Command release publishes the accumulated sources and release history to GitHub; its separate report records the current checks.

Reproduce: `scripts/build.ps1`; `scripts/verify.ps1 -Cycles 240`; `scripts/check-sfx.ps1`; `scripts/check-audio.ps1`; `scripts/check-slow.ps1 -Cycles 240`; `scripts/check-helm.ps1`; `scripts/check-boss-battles.ps1`; `scripts/check-campaign.ps1`; `scripts/benchmark.ps1 -Cycles 240 -Runs 2`.
