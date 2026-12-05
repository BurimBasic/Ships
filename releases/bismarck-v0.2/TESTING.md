# BISMARCK COMMAND v0.2 verification — 2026-11-18

## Exact build

8086 real-mode DOS COM, GNU `.arch i8086` / `.code16`, **44,836 bytes**. SHA256 `7cf8b027d7726e6cbe481e64604d01ad8c8703fc98e4223d4f37d0b49b2caba8`. Two consecutive builds match. Image end B024h leaves20,444 bytes before the end of the COM segment for stack space. All art, maps, navigation and PC Speaker effects are embedded. Two16KiB RAM buffers are allocated outside the retained64KiB program block.

The original SHIPS v0.14 remains56,305 bytes, SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`. The default Bismarck art generator keeps the original campaign model; only the command-mode version omits fixed guns so its turrets can rotate separately.

## Changed behaviour

- The two panels share the exact A–L /1–8 chart projection. The radar now has full visible cyan grid lines and matching column/row labels. It is an offset sector plot with range arcs and a rotating sweep, not the previous ownship-centred circular display. A contact in E6 corresponds to E6 on the paper chart.
- The paper chart contains coastline/mountain ink and the requested pencil-like firing solution. Ships, live projectile dots and combat explosions are absent from it. The selected aiming reticle is on the radar.
- Bismarck sails at worldY=-48; its full56-pixel hull is outside the chart, ending20 world units north of its edge. The north-sea strip remains traversable by shells/missiles and hostile shots. N:G0 in the status line identifies the ship north of G1.
- Native masked gun sprites replace the fixed barrels. Four mounts rotate toward the order, fire in sequence, recoil, emit flashes and drifting smoke. Mortars and the missile have separate launch presentation. Idle sea/funnel motion continues.
- A real hostile shell collision creates a flash, debris/smoke and a remaining mark on Bismarck's plating in the upper sea scene. A close miss does not damage the ship or create a hit effect. These effects are not placed randomly.

## DOSBox and visual checks

DOSBox-X CGA /8086 at fixed4770 and fixed240: **/TEST PASS,12 stages**. Stages cover terrain, weapon ranges, input latching, rejected orders, actual gun damage, mortar/rock collision, homing damage and generation protection, radar detection/expiry, chart-aligned radar projection, shots crossing the off-chart sea, and a close miss versus an actual Bismarck hit.

`/VIS` writes **38 actual16KiB B800 frames**. `tools/audit-command.mjs` verifies matching axis glyphs and continuous radar grid lines, contact fade/expiry, weapon/obstacle states, paper-chart changes limited to dark pencil ink, changing salvo animation and a real hull impact. Dirty versus forced-full frames are identical during flight, after debris clears, after the radar sweep, after salvo cleanup and after hull-impact smoke clears.

CINEMA.BIN records: close-miss hull36, real-hit hull35, expired impact age0, completed launch age0, and signed ownshipY=-48. The test uses an actual projectile created through the normal enemy-shot path, first at X+132 (outside the128-unit half-hull) and then X+40 (a genuine hit).

Visual review covers the shared coordinate grid, static paper terrain with pencil trajectory, native rotated guns, staged salvo, mortar launch, rocket launch, close miss, hull-impact flash/smoke/cleanup and victory. GIF previews use sampled real DOSBox frames; they are illustrative playback, not a timing benchmark.

## Complete simulated battle

At both4770 and240, the normal-damage diagnostic fire-control bot completes **950 logic steps,8 sunk,36/36 hull, victory**. It uses radar snapshots, reported course, weapon ranges, reloads and terrain. No invulnerability or forced kills. Visual presentation is sampled every8 logic steps, so this is not a full-rate timing measurement or a human balance acceptance test.

Every logic step is audited for14-pixel full-hull terrain clearance, separation, movement and stalls:15,380 tile checks, minimum enemy separation139, minimum player-hull gap158, maximum consecutive stuck count0,8 spawn generations, maximum4 concurrent enemies and1,732 moving-enemy steps. Separate collision fixtures verify that enemy hits remain possible despite the lossless automated battle.

## Timing and limits

Same DOSBox-X settings,200 unpaced opening-scene logic/render steps, sound off, no player fire orders. BIOS-tick timing excludes initialisation and file writes. Live play is capped to18.2Hz; diagnostic capacity is not the live frame rate or physical XT speed.

| Build/mode | Cycles | BIOS ticks /200 frames | ms/frame | Diagnostic frames/s |
| --- | --- | --- | --- | --- |
| v0.1 dirty |240 |470 |129.07 |7.75 |
| v0.2 dirty |240 |517 |141.98 |7.04 |
| v0.2 forced full |240 |790 |216.96 |4.61 |
| v0.1 dirty |4770 |39 |10.71 |93.37 |
| v0.2 dirty |4770 |45 |12.36 |80.92 |
| v0.2 forced full |4770 |100 |27.46 |36.41 |

The wider explicit grid, idle smoke and new presentation cost about10% in the opening240-cycle benchmark compared with v0.1. Dirty spans remain materially cheaper than full-frame commits. Idle gun art and radar range arcs are cached in RAM; no expensive drawing occurs directly in VRAM. Saturated salvo/impact rendering and physical4.77MHz acceptance remain open; no claim that fixed cycles represent a real XT.

## Release and installation

Local-only stage `releases/bismarck-v0.2`, separate `play/BISMARCK.COM` and desktop BISMARCK shortcut. Backup previous add-on, verify checksum, then installed-binary `/TEST` at240. Launch remains fixed4770. The source backup, raw CGA captures, complete wave traces, timing reports and installation record accompany the release. v0.1 is preserved.

Physical XT and actual speaker listening acceptance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music and human gameplay balance remain open. This add-on currently uses PC Speaker effects. No SLOW1, TANKS or GitHub deployment.