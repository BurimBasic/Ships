# SHIPS v0.12 verification — 2026-11-17

## Exact release

- Real DOS COM, 8086/8088, CGA 320×200; `.code16` / GNU `.arch i8086`, no extender or external runtime assets.
- **56,921 bytes**, SHA256 `c0fee3baed23775b354e59c94fc1246690367880f5d4d638dabc4ecfc928d5ab`.
- Image end DF59h, **8,359 bytes** remaining to the COM segment top for stack/free space. Below the 56KiB image limit.
- Two consecutive Windows GNU Binutils 2.47 builds are identical. DOS allocations remain 16KiB frame, two 96KiB background phases, 8KiB native boss buffer; SB adds 128KiB for aligned DMA storage. Physical XT acceptance is open.
- Local install uses a backup and checksum, then retests `play/SHIPS.COM /TEST` with Desktop DOSBox-X. Installation status is archived in `installation.json`. SLOW1 and TANKS are unchanged.

## Executed checks

DOSBox-X 2026.10.01, CGA, 8086. Logic/visual/navigation tests use fixed8000; audio/installation/timing use fixed4770. Those emulator settings do not certify real 4.77MHz speed.

`/TEST` PASS, including all previous controls/ranks/campaign/bonuses cases and new stages 19–24:

- Heavy enemy shell component is 18 fixed units = 2.25 pixels/tick, rather than 24 = 3 pixels/tick.
- A long mortar trajectory takes over 128 ticks rather than the previous fixed 32; both components are bounded by 20 fixed units = 2.5 pixels/tick in the tested shot.
- A mortar is stopped by a rock and does not damage the protected player. The control shot crosses lower coastal land.
- Carrier aircraft start on separate deck lanes. A normal aircraft creates a 32-tick bomb and records its drop.
- Carrier drift stops before the launch corridor reaches the world edge.
- The four-bit laugh decoder returns correct extreme code steps.
- A full enemy projectile allocation still leaves a usable player shell slot.

Enemy ordinary/heavy shell lifetime increases approximately preserve their former range. Rockets, torpedoes and the player's gun retain their speeds. Mortar range is still restricted by boss firing logic, keeping age within its byte budget. Impact marks are shown in the last 48 ticks. Bombs now fall from aircraft height instead of using the mortar's rising arc.

## Actual CGA frames and cover

`/VIS` records **28 real 16KiB B800 frames**. Reviewed the native 128×40 carrier, on-deck takeoff, banked aircraft and bombs, the retained native Bismarck, four 64×64 island crags, rock impact/debris and clean recovery.

- Cached carrier matches direct drawing byte-for-byte.
- Cached Bismarck matches direct drawing; reverse-heading ship pixels also match.
- `DIRTY.BIN` equals `FULL.BIN`, including clipped large-hull cleanup.
- Rock dust expires cleanly: `COVERC.BIN` equals `COVERF.BIN` exactly.
- HUD title and animation progression checks pass.
- `AIRLOG.BIN` from a real carrier sortie contains **two active bomb projectiles and two aircraft that have dropped a bomb**. `/VIS` does not manually place these bombs.

The crags occupy four-by-four existing land tiles (64×64); no sea lanes were converted into land. Their tile volume stops mortars/bombs, including flights over low shoreline. Normal guns already stop on land. Rockets keep their previous ability to overfly islands. This is an arcade cover model, not a full height-based ballistic simulator.

Native carrier artwork is authored at full resolution in `tools/carrier-art.mjs`, not expanded from the old 56-pixel model. Both bosses share a decoded sprite buffer and cache their finished world pixels until they move, preserving scrolling performance. Ordinary NPC hull clearance uses the new carrier's full 128×44 collision envelope.

## Navigation, camera and bot behavior

Final-checksum traces: levels 7/8/9/5 for 1800 steps each, level 10 for 3600. **10,800 steps: zero NPC hull overlaps and zero full-hull terrain intrusions.** The undamaged carrier deliberately stays still and is exempted from the stuck-ship assertion; all other active slots visit more than 30 positions and avoid 600-step continuous stops.

`/SCROLL`: 480 presentations, maximum camera step 2 pixels, zero reversal during held east helm, 78 half-byte-phase records. **98,304 exact background pixel comparisons**, including the new terrain tiles. Shifted-phase dirty cleanup matches the clean frame.

`/BOT`: the ordinary level-one wave is won after **1125 simulation ticks**, 6/6 targets, 3 lives and 8 harbor HP. No diagnostic invulnerability is applied in this battle. Navigation-only captures separately keep the player invulnerable to inspect NPC movement.

Additional ordinary bot battles are archived separately. They are observations, not pass/fail certifications: level five destroys the carrier but does not clear every escort within the bounded run; level ten is still lost by the bot. This release does not promise automatic victory through all ten levels or prove full manual balance. Exact final results are in `battle-level5.json` and `battle-level10.json`.

## Laugh and nonblocking audio

The final laugh is a continuous offline formant synthesis of three low "ha" envelopes, with smooth attack/release and no SAPI sentence splices or ring modulation. It becomes **4951 samples at 4500Hz**, about 1.1 seconds. Four-bit differential coding lowers quantization noise; the other English phrases remain their previous one-bit recordings. SB decodes into DMA memory at initialization; PC Speaker decodes one sample per bounded PWM IRQ. Actual recordings, not only reference WAVs, are archived.

| Mode, fixed4770 | Output | PWM samples | Game / BIOS ticks | Renders / presentation slots |
| --- | --- | ---: | ---: | ---: |
| pwm | PC Speaker | 4951 | 20 / 20 | 20 / inactive |
| sb | SB2 220h IRQ7 DMA1 | 0 | 19 / 19 | 19 / inactive |
| adlib | PC Speaker fallback | 4951 | 20 / 20 | 20 / inactive |
| morse | PC Speaker tone | 0 | 68 / 68 | 68 / inactive |
| pwm-scroll | PC Speaker + clock | 4951 | 20 / 20 | 38 / 40 |
| sb-scroll | SB + clock | 0 | 19 / 19 | 37 / 39 |
| hit | PC Speaker HIT | 2056 | 8 / 8 | 8 / inactive |
| hit-sb | SB HIT | 0 | 8 / 8 | 8 / inactive |
| carrier-scroll | SB, carrier combat load | 0 | 19 / 19 | 38 / 39 |

All phrases complete, PCM signal audit passes, movement continues, and the recorded game ticks equal elapsed BIOS ticks in these runs. Scrolling scenes miss 1–2 presentation slots rather than claiming locked 36.4fps. The short sound tests and fixed-cycle profile do not certify worst-case physical XT performance.

A diagnostic queue race that could replay the directly invoked test laugh was removed. PC Speaker sample count is checked against the embedded phrase length to detect repeats or truncation. The actual trimmed final recordings are `docs/audio/v012/laugh-final-sb.wav` and `laugh-final-pwm.wav`. Smooth envelope generation and signal checks are verified; whether the laugh sounds appropriate remains a listening judgment, not a machine-certified result.

Morse remains low-pitched and rare as in v0.11. M mutes everything. SB software paths support 220h/240h, configured IRQ 2–7, DMA 1/3. Physical speakers/cards, AdLib music/chip detection and native EGA/VGA remain open.

## Same-profile timing

`scripts/benchmark.ps1` reconstructs archived v0.11 source. Both versions run 300 identical held-D simulation steps and 600 presentations, after initialization, without per-frame trace writes; same CGA/8086/fixed4770 profile.

| Version | Loop BIOS ticks, runs 1 / 2 | ms per simulation step | ms per presentation including game work |
| --- | ---: | ---: | ---: |
| v0.11 | 86 / 86 | 15.745 | 7.873 |
| v0.12 | 86 / 86 | 15.745 | 7.873 |

No measurable loop change at this BIOS-tick resolution. Startup-inclusive process times are in `benchmark.json`. This test uses level one and is not a worst-case boss benchmark; separate carrier/Bismarck scrolling-with-speech counters are above. No actual XT FPS, CGA snow acceptance or new online CI result is claimed.

## Reproduction

`build.ps1`, `verify.ps1`, `check-campaign.ps1`, `check-helm.ps1`, `check-audio.ps1`, `check-boss-battles.ps1`, `benchmark.ps1` under `scripts`. Embedded graphics: `tools/generate-campaign.mjs`. Laugh: `tools/generate-laugh.mjs`; other English recordings: `scripts/generate-voice.ps1`; encoding: `tools/encode-voice.mjs`. The game needs none of these tools or external assets at runtime.

Raw traces, CGA snapshots, actual WAVs, reports and installed test are collected in `releases/v0.12/dosbox-evidence.zip`; source snapshot, checksum and individual JSONs are alongside it. Previous verification is preserved in `releases/v0.11/TESTING.md`.
