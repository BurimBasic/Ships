# SHIPS v0.10 — verified local release, 2026-11-17

## Binary and platform

- `dist/SHIPS.COM`, staged `build/release-v0.10/SHIPS.COM`, installed `play/SHIPS.COM`: **47,101 bytes**.
- SHA256: `23f2a8097dcafbc5beeeaf90c11e57646fc82ab33cadf6e1c82d1290fa1c55e5`.
- Real-mode 8086/8088 DOS COM at 0100h; CGA 320×200. `.code16` / `.arch i8086` used by GNU Binutils 2.47 Windows assembler. No DOS extender or external runtime game assets.
- The image ends at offset B8FDh, leaving 18,179 bytes to the top of the COM segment for stack and free space. DOS additionally allocates a 16KiB frame and 96KiB world cache. SB speech allocates 128KiB to obtain a DMA-safe aligned 64KiB window; PC Speaker needs no PCM allocation.
- Two consecutive builds produced the exact checksum above. Linux build/CI configuration was updated; no online CI pass or physical XT acceptance is claimed.

## Actual DOSBox-X checks

Emulator: local DOSBox-X 2026.10.01, CGA, `cputype=8086`. Logic/navigation/render captures use fixed8000; audio and installed-binary tests use fixed4770. These cycle settings do not establish real 4.77MHz hardware performance.

1. `/TEST` PASS: full-hull water clearance, opposing helm keys, delayed turn, rank hit counts, fire only for ranks 1/2, life/rocket drops, one rocket and Shift edge, nearest aircraft targeting, missile destruction, carrier drift/air waves/escort spawning, Bismarck mixed salvo, voice repetition limits, ten complete quota/score/victory transitions, shared scout contacts, event-based tactics and distinct class salvos.
2. `/VIS`: 15 actual 16KiB B800 captures. Reviewed models/ranks, deck takeoff, carrier aircraft, Bismarck mixed salvo, four missile-flight stages, impact, sinking. `DIRTY.BIN` equals `FULL.BIN` byte-for-byte after effects/entities and a clipped giant hull have been removed. HUD title stays unchanged across captures. All missile/sinking stage hashes differ, confirming advancement.
3. Five `/CAP` navigation runs, **1,800 simulation steps each**, recording all six 24-byte NPC slots at every step. Audit checks every tile touched by each oriented hull and every active ship pair. **9,000 steps total: zero overlaps, zero terrain intrusions.**
4. Installed binary retested through Desktop DOSBox-X: `/TEST` PASS and checksum equal to release. Previous executable backed up under `play/backups`; Desktop SHIPS shortcut points at local `play` with CGA/8086/fixed4770.

| Level | Map variant | Maximum active ships | Hull overlaps | Terrain intrusions | Longest regular stop, steps |
| --- | ---: | ---: | ---: | ---: | ---: |
| 7 | 0 | 5 | 0 | 0 | 63 |
| 8 | 1 | 6 | 0 | 0 | 206 |
| 9 | 2 | 6 | 0 | 0 | 127 |
| 5, carrier | 1 | 5 | 0 | 0 | 160 |
| 10, Bismarck | 0 | 6 | 0 | 0 | 63 |

An undamaged carrier deliberately remains stationary for 1,799 recorded intervals. The audit exempts that intended behavior from its stuck-ship assertion. Other active slots must visit over 30 positions and avoid continuous stops of 600 steps. Yielding, slower movement, formation holds and turning still produce short stops.

Navigation captures keep the player invulnerable to observe NPC behavior. Quota tests use controlled damage/spawning, not a human winning the campaign. They do not certify tactical balance, every possible collision configuration or all ten levels' manual playability.

## Nonblocking audio under visible combat load

The diagnostic starts with six ships including Bismarck and four aircraft in/near the viewport, holds the player's D helm, renders and updates normal game logic during playback. Actual WAV output is recorded by `DX-CAPTURE /-V /A`; raw statuses and recordings are archived with the release.

| Configuration, fixed4770 | Selected output | PCM samples via IRQ | Game steps / elapsed BIOS ticks | Player x, start 400 |
| --- | --- | ---: | ---: | ---: |
| No sound card | PC Speaker PWM | 11,127 | 44 / 44 | 442 |
| SB2, 220h, IRQ7, DMA1 | SB digital DMA | 0 | 45 / 45 | 445 |
| AdLib OPL2, no SB | PC Speaker PWM | 11,127 | 44 / 44 | 442 |
| No card, CQ Morse | PC Speaker tone | 0 | 89 / 89 | 589 |

All phrases finished (`voiceStillActive=0`), player movement continued, and no BIOS simulation steps were skipped in these scenes. The PWM sample count equals the entire 4500Hz laughter recording. This is emulator evidence, not an intelligibility/listening review or a physical XT CPU measurement.

Speech is embedded one-bit delta PCM, expanded once at initialization for SB DMA. PC Speaker decodes one bit per bounded IRQ0 at PIT divisor 265 (~4502.6Hz). Original BIOS timing is chained by a fractional accumulator; the normal timer/vector are restored when speech ends. Outside speech the high-frequency timer is disabled. Sound effects and Morse yield to speech. SB detection probes DSP 220h/240h; configured IRQ 2–7 and DMA 1/3 are read from BLASTER. Other addresses/DMA configurations are not supported by this version.

Laughter is limited to once per boss appearance; base warning to roughly once per 30 seconds; tactic phrases to roughly once per 50 seconds. Low-priority voice also has a 20-second global gap. Boss/base requests have priority. CQ Morse first becomes eligible after about 66 seconds, then has a 132-second interval. M stops/mutes speech, effects and Morse.

## Timing comparison

`scripts/benchmark.ps1` reconstructs archived v0.9 source and the current source, creates 300-step timing variants with per-frame trace writes removed, and runs each twice on the same host/DOSBox CGA/8086/fixed4770. BIOS timing brackets the loop after initialization; process duration also includes startup, map cache generation and final captures.

| Version | Loop ticks, runs 1 / 2 | Mean ms per simulation + rendered frame | Process seconds, runs 1 / 2 |
| --- | ---: | ---: | ---: |
| v0.9 | 66 / 66 | 12.084 | 4.815 / 4.592 |
| v0.10 | 14 / 14 | 2.563 | 1.878 / 1.947 |

This is a diagnostic comparison, not an equal-scene speedup claim: v0.9 uses its small map and old wave; v0.10 uses level 7, a stationary southern viewport, and culls many northern ships. Camera scrolling and a viewport full of large ships have different costs. BIOS ticks also quantize these short runs. The loaded speech test above separately exercises visible large ships and aircraft with no skipped 18.2Hz updates. Neither result certifies physical XT frame rate, CGA snow behavior or worst-case performance.

## Reproduction and evidence

- Build: `scripts/build.ps1`; full logical and visual checks: `scripts/verify.ps1`.
- Navigation: `scripts/check-campaign.ps1`; full-hull audit: `tools/audit-campaign.mjs`.
- Sound: `scripts/check-audio.ps1`. Requires local DOSBox-X and records WAVs as well as status.
- Timing: `scripts/benchmark.ps1`; old source retained in `releases/v0.9/source-backup.zip`.
- Raw data: `releases/v0.10/dosbox-evidence.zip`, `benchmark.json`, `visual-audit.json`, navigation/audio JSONs, `installation.json` and `SHA256SUMS`.
- Rendered captures: `docs/screenshots/v010`. The seven-frame GIF is slowed, selected diagnostic stages, not continuous human gameplay.

Still open: full manual campaign/balance acceptance, real speaker intelligibility and audio-card hardware, physical XT 4.77MHz performance, native EGA/VGA, AdLib/SB music. CGA/8086 software, PC Speaker effects/PWM speech and SB digital speech are implemented. SLOW1 was not updated under the user's local-only instruction. TANKS was not modified. No new commit/push or online CI is claimed.

Previous checks are preserved in `releases/v0.9/TESTING.md`.
