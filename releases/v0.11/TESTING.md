# SHIPS v0.11 verification — 2026-11-17

## Exact locally installed binary

- `dist/SHIPS.COM`, `build/release-v0.11/SHIPS.COM`, `play/SHIPS.COM`: **55,090 bytes**.
- SHA256: `0321608f09f4bc8a5f836451960feb2d2a9d021cf5d3b75a6d80ec1a98522f4e`.
- Two consecutive GNU Binutils 2.47 Windows builds were byte-identical. `.code16` / `.arch i8086`, real DOS COM origin 0100h, CGA 320×200. No extender or external runtime assets.
- Image ends at D832h, leaving **10,190 bytes** to the COM segment top for stack/free space. Separate DOS allocations: 16KiB frame, two 96KiB world-background phases, 8KiB native boss buffer. Sound Blaster adds a 128KiB alignment allocation for DMA. Tested with DOSBox-X's conventional memory; physical XT memory/performance acceptance remains open.
- Local install backed up the previous executable in `play/backups`. Installed `/TEST` PASS via Desktop DOSBox-X, CGA/8086/fixed4770; installed and staged hashes match. No SLOW1 deployment or TANKS modification.

## Executed logic and visual tests

Local DOSBox-X 2026.10.01. Logic/visual/navigation diagnostics: CGA, 8086, fixed8000. Audio and installed binary: fixed4770. No physical 4.77MHz performance claim follows from these settings.

`/TEST` PASS includes v0.10 damage/bonus/rocket/carrier/campaign cases plus: independent gradual turret rotation, correct eastbound velocity while hull remains northbound, actual shell damage, HIT anti-repeat, edge-triggered Tab, F5 carrier / F10 Bismarck switching, two-pixel camera limit and dead zone, BFS navigation, and gaining turn clearance at the northern shoreline.

`/VIS` produced **22 actual 16KiB B800 captures**. Reviewed ranks, carrier, native Bismarck, mixed salvo, reverse heading, rocket stages, sinking, and three turret directions followed by a hit. Automated comparisons:

- Dirty cleanup equals forced full redraw byte-for-byte, including a clipped giant hull.
- Native Bismarck composed into the world cache equals direct drawing; reversed ship region also matches direct drawing.
- HUD title stays intact; missile and sinking stages advance.
- Rendered PNGs and four-frame turret GIF are under `docs/screenshots/v011`. GIF uses selected slowed diagnostic stages, not continuous human gameplay.

Bismarck is a **native 256×56 drawing**, authored in `tools/bismarck-art.mjs`, embedded as one packed color plane and decoded/mirrored into DOS memory. It is not a scaled smaller bitmap. Gameplay uses only its east/west patrol headings. Collision envelope is 256×60. Its finished pixels are cached until movement/heading changes, avoiding a full large-sprite shift every presentation. Earlier size previews are retained separately; the final shipped image is `BISMARCK-final.png`.

## Camera and genuine autopilot wave

`/SCROLL`: **480 presentations**, maximum camera change **2 pixels**, zero backwards movements during held east helm, 78 records in the two-pixel horizontal phase. Compared every world-background pixel at camera x=274 and x=276: **98,304 exact pixel checks**. After drawing/removing the player in the shifted phase, the frame matches the clean background exactly.

The diagnostic saves 12 consecutive CGA frames `SC00..SC11.BIN`. This is an unthrottled deterministic motion/pixel test; the real timer is separately exercised by the audio-scroll tests below.

`/BOT`: a complete level-one wave using ordinary gameplay, normal damage, live enemy spawning, aiming and projectiles. No diagnostic invulnerability is applied. Bot won after **1,125 simulation ticks**, sank **6/6**, ended with **3 lives** (including collected bonuses) and **8 harbor HP**. Full 16-byte player/navigation trace and final real CGA screen are archived. This verifies one actual wave, not autonomous victory through all ten levels.

Tab toggles a separate pilot input; it does not overwrite physical WASD states. The bot uses bounded BFS over existing clearance cells, approaches firing distance, shoots after the turret aligns, and uses a collected rocket. After a win it proceeds; after a loss it retries the current level following a five-second delay. F1–F10 reset to the selected level with three lives and zero rockets.

## Full-hull navigation audit

Every active oriented hull is tested against every touched map tile and every other NPC at every recorded step. Updated yielding tests current turn clearance as well as the intended next cell; northern boss escorts take valid positions below/beside the leader.

| Level | Steps | Maximum active ships | Hull overlaps | Terrain intrusions | Longest regular stop |
| --- | ---: | ---: | ---: | ---: | ---: |
| 7 | 1800 | 5 | 0 | 0 | 63 |
| 8 | 1800 | 6 | 0 | 0 | 176 |
| 9 | 1800 | 6 | 0 | 0 | 127 |
| 5 | 1800 | 5 | 0 | 0 | 178 |
| 10 | 3600 | 6 | 0 | 0 | 179 |

**10,800 steps**, three map variants, both bosses. Level ten includes the boss reaching the patrol end, holding for its slow turn and returning. An undamaged carrier is intentionally stationary for 1,799 intervals and is exempted from the stuck-ship assertion. Other active slots visit over 30 positions and never remain motionless for 600 steps.

Navigation captures keep the player invulnerable to isolate NPC movement; the independent BOT wave does not. These runs do not certify every possible formation or manual campaign balance.

## Audio, HIT and the presentation clock

All eight profiles recorded real WAV output with `DX-CAPTURE /-V /A`. Signal audit confirms non-silent PCM and stores recording SHA256, RMS and sample counts. Speech is embedded 4500Hz delta PCM: PC Speaker decodes under bounded PWM IRQ0; SB uses predecoded DMA. AdLib without SB falls back to PC Speaker.

| Mode, fixed4770 | Output | PWM samples | Game steps / BIOS ticks | Rendered / presentation timer ticks |
| --- | --- | ---: | ---: | ---: |
| pwm | PC Speaker | 11127 | 44 / 44 | 44 / inactive |
| sb | SB2, 220h IRQ7 DMA1 | 0 | 45 / 45 | 45 / inactive |
| adlib | PC Speaker fallback | 11127 | 44 / 44 | 44 / inactive |
| morse | PC Speaker tone | 0 | 68 / 68 | 68 / inactive |
| pwm-scroll | PC Speaker + new clock | 11127 | 44 / 44 | 84 / 89 |
| sb-scroll | SB + new clock | 0 | 44 / 45 | 84 / 90 |
| hit | PC Speaker HIT | 2056 | 8 / 8 | 8 / inactive |
| hit-sb | SB HIT | 0 | 8 / 8 | 8 / inactive |

Voice tests start with the native giant boss, five more ships and four aircraft in/near the viewport, with the D helm held. Morse uses a quiet scene because combat now interrupts it. All voices finished, and movement continued during longer phrases. HIT lasts about 0.46 seconds; the hull has not yet finished turning during this short isolated test, so unchanged player x is expected there.

The real presentation clock is nominally 36.4Hz while simulation/BIOS remain 18.2Hz. During PWM its counter is derived from the sample IRQ accumulator, and the idle timer is restored afterward. The heavy scrolling scenes delivered roughly **34 displayed frames/sec**, with 5–6 presentation slots missed and at most one simulation slot missed in the SB run. This is not a guarantee of locked 36.4fps, worst-case performance, CGA snow behavior, or physical XT speed.

HIT has a two-second repeat guard and yields to higher-priority speech. Morse CQ uses about 440Hz, shorter marks and a letter gap: first eligible after roughly 150 seconds, then at most once per 300 seconds. A target in gun range delays its start; shots and speech cancel it. PC Speaker has no software volume control here: the changes reduce pitch, duration and frequency of interruption, rather than claiming hardware volume attenuation. M stops all audio.

SB software probes 220h/240h and supports BLASTER IRQ 2–7, DMA 1/3. Those software paths are implemented; physical sound cards and real speaker intelligibility remain unverified. AdLib music/chip auto-detection and native EGA/VGA remain open.

## Same-profile old/new timing

Two runs each, DOSBox-X CGA/8086/fixed4770, 300 level-one simulation steps with the same held-D input. Timing begins after initialization; no per-frame disk trace writes. v0.10 renders once per simulation; v0.11 renders both interpolated presentation phases. Actual before/after CGA frames are saved. Source baseline is reconstructed from `releases/v0.10/source-backup.zip`.

| Version | Presentations | BIOS ticks, run 1 / 2 | ms per simulation step | ms per presentation, including game work |
| --- | ---: | ---: | ---: | ---: |
| v0.10 | 300 | 42 / 42 | 7.690 | 7.690 |
| v0.11 | 600 | 86 / 86 | 15.745 | 7.873 |

The new loop performs approximately twice as much display work; its cost per presentation in this diagnostic is about 2.4% higher. Startup-inclusive host times are recorded separately in `benchmark.json`. Short BIOS-timed runs are quantized, and the scenes are not instruction-identical because steering/aiming changed. This is an emulator comparison, not a physical XT FPS result.

## Reproduce and remaining acceptance

- `scripts/build.ps1`: fail-fast GNU build, image size/end-symbol checks.
- `scripts/verify.ps1`: actual DOS `/TEST` and visual captures/audit.
- `scripts/check-campaign.ps1`: full-hull coordinate traces.
- `scripts/check-helm.ps1`: normal bot victory, camera trace and exact background pixels.
- `scripts/check-audio.ps1`: eight actual audio configurations, clock counters and signal audit.
- `scripts/benchmark.ps1`: archived v0.10/current controlled scrolling comparison.

Raw reports, traces, B800 frames, sound recordings and installation status: `releases/v0.11/dosbox-evidence.zip`, with individual JSON reports alongside it. Source snapshot and checksum manifest are included. New online CI, commit or push is not claimed.

Still open: manual playthrough/balance of all ten levels, whole-campaign bot reliability, physical XT 4.77MHz performance, real speaker intelligibility and audio cards, native EGA/VGA and AdLib/SB music. Earlier verification is retained in `releases/v0.10/TESTING.md`.
