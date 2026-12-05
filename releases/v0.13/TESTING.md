# SHIPS v0.13 verification — 2026-11-17

## Exact image and memory

- 55,209-byte real-mode DOS COM. SHA256 `56a684b88b912b1282e9d9cd31d182640542afab0749147e15e25cdd8f1f5e13`.
- GNU `.code16` / `.arch i8086`; two consecutive builds are byte-identical. No extender, 186+ instructions or external runtime game assets.
- Image end D8A9h. Runtime navigation/map/radar/particle storage occupies E100h–ED1Fh; ED20h–FFFFh leaves **4,832 bytes** for stack. Build limit remains below 56KiB, before the reserved runtime region.
- DOS allocations: frame16KiB, two world phases192KiB, native boss12KiB, generic sprite8KiB, radio4KiB; speech adds32KiB on PC Speaker or128KiB for aligned SB DMA. Including the64KiB COM segment: about328KiB /424KiB, plus DOS/environment.
- Original v0.12 COM and complete source were preserved in `releases/v0.12`; installation takes another timestamped backup. SLOW1 and TANKS are untouched.

## Requested 240-cycle test

DOSBox-X 2026.10.01, `machine=cga`, `cputype=8086`, `cycles=fixed 240`. This is an emulator configuration, **not** physical 4.77MHz XT acceptance.

`scripts/verify.ps1 -Cycles 240` completed **/TEST PASS and 39 actual16KiB B800 captures**. All graphics audits passed. `/TEST` now includes stages25–31:

- A diagonal hull rejects a projectile at an empty corner and accepts center/bow points.
- Radar withholds an unscanned contact, detects a beam crossing, retains the last detected position and expires it after the contact disappears.
- Arrival selection rejects the player/view area and uses another channel.
- A shore gun creates a friendly projectile with a126-tick reload and damages a real enemy through normal collision rules.
- Enemy fire aims at the harbor without adding the player's motion as lead; a flank station switches to a harbor approach.
- Player bot detects an approaching projectile and finds a maneuver clear of full hulls/land.
- A returning aircraft creates a real bomb aimed at the harbor and damages it after40 steps.
- Earlier controls, ranks, campaign progression, bonuses, rocks, launch lanes, reserved player shell and camera tests remain active. Speech stage23 checks actual3-bit decoding of two known codes.

`scripts/check-slow.ps1 -Cycles 240` ran the complete first wave with ordinary damage, normal movement and rendering every simulated step: **1,132 steps, six ships sunk, three lives, harbor8/8, victory**. Wall time104.37s includes initialization, rendering and diagnostic disk writes; it is not a live-game FPS claim. The final COM checksum is recorded in `slow-240/result.json`.

### Same-scene comparison

Two runs per version; each100 simulation steps /200 presentations, held D, identical240-cycle settings. Initialization and capture I/O are outside the measured BIOS tick interval. Baseline is reconstructed from the preserved v0.12 source, not changed settings. Final results: `benchmark-240-shipped.json`.

| Build | BIOS ticks, runs1/2 | ms / simulation step | presentations / second |
| --- | --- | --- | --- |
| v0.12 |442 /442 |242.770 |8.24 |
| initial v0.13, before optimization |557 |305.942 |6.54 |
| shipped v0.13 |351 /351 |192.790 |10.37 |

About26% more presentations/s than v0.12 and59% more than the initial v0.13. These numbers cover this scrolling scene, **not all battles**.

Optimizations include word copies of dirty CGA spans; a short full-board commit on camera changes; cached HUD state and direct ROM-font glyph output; masked particle rows instead of per-pixel calls; trimmed transparent sprite margins; an aligned sprite path; deferred offscreen boss painting; navigation neighbor masks replacing repeated BFS divisions; predecoded voice samples and a shorter PWM IRQ.

## Graphics review

Reviewed actual DOSBox frames for the radio message, rank1 silhouette, carrier/aircraft, harbor guns and a diagonal near miss. PNGs are in `docs/screenshots/v013`; raw B800 frames and audits are archived with the release.

- `RADIO0/1/2` show empty, partial and completed text. `RADIOC` equals forced redraw `RADIOF` byte-for-byte after dismissal.
- Radar captures verify no early north contact, its detection at the north beam, the east contact at the east beam, and both fading away.
- Cached carrier and Bismarck equal direct drawing. Reverse boss pixels also match.
- `DIRTY` equals `FULL`; rock dust cleanup `COVERC` equals `COVERF`.
- A real carrier sortie has two active bombs and two aircraft that have dropped; these bombs are not placed by the capture routine.
- HUD title and animation advance checks pass. Transparent trimming preserves ordinary visible pixels; the relative checker phase of late sinking fades changes with the cropped source.
- Camera audit:480 presentations, maximum2px step, no backward motion while steering east;98,304 background pixels and half-phase restoration verified.

The normal shell/hostile rocket image now uses the same surface point as collision. Player damage uses a filled hull row envelope, closing transparent deck holes while excluding diagonal corners. Mortars/bombs retain their separate altitude and landing collision. This remains an arcade cover/collision model.

## Enemy movement and ordinary battles

At fixed8000, 10,800 recorded simulation frames across levels7/8/9/5/10: **zero full-hull NPC overlaps and zero terrain intrusions**. Longest ordinary ship stop is248 steps; the undamaged stationary carrier is intentionally excluded from the stuck check. All ordinary active slots leave their arrival positions.

Boss battle diagnostics use normal lives and damage, no auto-killing targets or extra invulnerability:

| Level | Steps | Sunk | Lives | Harbor | Boss HP | Outcome |
| --- | --- | --- | --- | --- | --- | --- |
|5 |544 |0 |0 |5 |4 |player lost |
|10 |4052 |9 |3 |0 |36 |harbor lost |

The bot now preserves its moving escape course instead of periodically reversing into a salvo. On level10 it survives and destroys escorts, but does **not** guarantee base protection or a campaign win. Carrier aircraft are markedly more dangerous; manual difficulty balance and a complete manual campaign win remain unverified. The count on level10 is24 ordinary ships plus Bismarck.

## Sound and limits

Embedded English recordings are4500Hz3-bit delta PCM,22,440 decoded bytes total. Records are decoded once; PC Speaker uses PIT2 PWM under IRQ0, SB uses DMA. A configured BLASTER IRQ/DMA is respected. With only AdLib, speech falls back to PC Speaker. The speech IRQ operand is advanced after each sample;8088 interrupt entry flushes its prefetch queue before that operand is fetched again.

All nine strict fixed4770 audio profiles passed: PWM, SB, AdLib fallback, Morse, PWM scrolling, SB scrolling, HIT/PWM, HIT/SB and carrier scrolling. Captured signals are nonzero; PWM consumes exactly4,951 laugh samples or2,056 HIT samples and stops. Simulation continues. Realtime stress profiles presented41/41,39/39 and40/40 requested frames respectively. This is evidence for that emulator setting only.

Separate fixed240 stress measurements are retained as measurements, **not strict performance passes**. A synthetic boss scene with six ships and four aircraft still skips many presentation and simulation ticks. PC Speaker speech adds noticeable load; SB avoids the high-rate speech IRQ but does not solve the rendering bottleneck. No claim of smooth full-scale combat or negligible PWM cost at240 cycles is made. Further240-cycle combat optimization is open.

Morse is a28-tick CQ, about300Hz, with one/three-unit marks, rare idle repeats and a single request at level briefing. Voice/combat sounds preempt it. There is no per-letter Morse during typing and no PC Speaker volume control.

Hardware voice intelligibility, physical XT timing, native EGA/VGA and hardware acceptance of AdLib/SB auto-detection/music remain **open**. Sound Blaster digital speech is implemented and emulated, not certified on a physical card. Online Linux CI has not been run in this session.

## Reproduce

`scripts/build.ps1`; `scripts/verify.ps1 -Cycles 240`; `scripts/check-slow.ps1 -Cycles 240`; `scripts/check-campaign.ps1`; `scripts/check-helm.ps1`; `scripts/check-boss-battles.ps1`; `scripts/check-audio.ps1`; `scripts/benchmark.ps1 -Cycles 240 -Steps 100 -Runs 2`.

For low-cycle audio measurements: `scripts/check-audio.ps1 -Cycles 240 -Modes @('pwm-scroll','sb-scroll','carrier-scroll','morse') -MeasureOnly`. This option reports missed ticks without weakening the ordinary strict audio checks.

Install only after reviewing captures: `scripts/install-local.ps1` checks release checksum, backs up the installed COM, uses the240-cycle desktop profile, and reruns the **installed** `/TEST`. The recorded installation result belongs to the exact release hash above.
