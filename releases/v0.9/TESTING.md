# SHIPS v0.9 verification — 2026-11-17

## Exact local release

- `dist/SHIPS.COM` and `play/SHIPS.COM`: **49,179 bytes**.
- SHA256: `82d15fb38c1ebddf6ec317487a5286870e469a8ee3419021d4ebf1e66092adae`.
- 8086/8088, DOS COM origin 0100h, CGA 320×200, 4 colors.
- The image leaves 16,101 bytes below the top of its 64KiB COM segment for stack/remaining space. A separate 16KiB DOS allocation holds the composed CGA frame.
- Two consecutive GNU Binutils 2.47 Windows builds were byte-identical. The `image_end` symbol trims PE section padding explicitly. The Linux workflow is configured for this checksum; no new online CI run is claimed.

## Executed checks

1. GNU assembly with `.code16` and `.arch i8086`; COM below 56KiB. `scripts/build.ps1` checks assembler/linker failures, the end symbol and image size.
2. Actual DOSBox-X 2026.10.01, 8086, CGA, fixed8000: `/TEST` PASS. Extended cases cover hull clearance, diagonal shell displacement, splash creation/expiry, two-hit destroyer damage, distinct torpedo speed, M edge-triggering, and the 12-enemy spawn/damage/score/victory cycle.
3. Actual `/CAP`, 600 simulation steps: every frame records four 14-byte NPC records. `tools/audit-cga.mjs` found **zero enemy hull overlaps and zero full-hull terrain intrusions** over all 600 records. It also confirms every slot moved through more than 30 positions.
4. Unique NPC positions by slot: **113, 177, 145, 65**. Start/end positions are in `releases/v0.9/verification.json`. Intentional station holds and yielding still occur; movement does not imply every frame changes position.
5. Actual `/VIS` B800 captures: plume, spray, rings, blast/smoke and eight player headings. The final expired splash/blast region matches the cached background byte-for-byte; HUD columns match before/after effects.
6. Reviewed rendered CGA captures under `docs/screenshots/v09/`. The GIF crops and enlarges the actual diagnostic frames and slows their playback; it is not generated artwork or a human play recording.
7. After local installation, `play/SHIPS.COM /TEST` PASS through `Desktop/DOSBox-X/dosbox-x.exe`, 8086/CGA fixed4770. Installed file hash equals release hash. Desktop `SHIPS.lnk` points to this emulator and uses `play` as its working directory.

## Comparable diagnostic timing

Two runs per source, same host, emulator, CGA/8086, fixed240, 120-step `/CAP`; trace writes are disabled for the timing variant. Source HEAD is v0.8; current source is v0.9. Both timing builds omit no gameplay updates within those 120 steps.

| Version | Run 1 | Run 2 | Mean |
| --- | ---: | ---: | ---: |
| v0.8 | 10.214 s | 10.174 s | 10.194 s |
| v0.9 | 10.384 s | 10.493 s | 10.439 s |

Approximately +2.4% elapsed time. Startup and snapshot overhead are included. Two host-time measurements are not an FPS benchmark and do not certify physical XT speed. Raw data: `releases/v0.9/benchmark.json`.

## Limits and pending acceptance

The 12-target wave test uses deliberately arranged targets and the normal projectile/damage/scoring functions. It validates progression, not tactical difficulty or human victory. The navigation run is unattended and can lose the player/harbor; it continues movement recording for diagnostic purposes.

Full manual combat victory, a listening review of audio, physical XT timing, native EGA/VGA, AdLib/Sound Blaster auto-detection and music remain open. A previous interactive launch was visually inspected, but native window inspection later timed out; final release evidence uses deterministic DOSBox CGA captures and the installed DOS self-test.

SLOW1 was **not updated**, per the user's instruction to install locally only. TANKS files were not modified. Existing local executables are backed up under `play/backups` when reinstalling.

Previous release evidence is retained in `releases/v0.8/TESTING.md`.
