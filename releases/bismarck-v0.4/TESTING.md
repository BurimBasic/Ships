# BISMARCK COMMAND v0.4 verification — 2026-11-18

## Exact build

GNU `.arch i8086`, real-mode DOS COM: **47,487 bytes**, SHA256 `512c03cb596779e4b22d1623285e1f57b012e7e4a15afd000e57008d68c9e25e`. Reproducible build, image end BA7Fh,17,793 bytes remain before segment end for stack. Embedded assets only; two16KiB offscreen/backdrop buffers. SHIPS v0.14 remains56,305 bytes / checksum `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`.

## Confirmed firing issue

The user confirmed that arrows/Tab worked, firing caused no message change, and R followed by Enter restored firing. The battle had ended. Old `command_fire` silently returned for both win/loss while selection controls still worked.

Ended battles now display a large result and ENTER/SHIFT/R: NEW BATTLE over the sea scene. A fresh fire press starts a new battle and fires the default gun immediately. A key already held when defeat occurs does not restart automatically. The upper title visibly identifies version0.4.

## Missiles without a target

All weapons may fire at an empty selected cell within their own range. A missile uses homing when a scanned target exists in that cell, otherwise it steers to the assigned coordinates and detonates with area damage. Lost/dead/reused targets fall back to the original coordinate instead of retargeting the new slot occupant. Original targetY and generation are separate fields in the22-byte shot record.

The final approach checks the assigned tile for a high crag before detonating, so an eight-unit arrival tolerance cannot bypass rock cover. Ordinary coast can be overflown; mountains still stop the missile. Clear-path HUD distinguishes CELL GUIDANCE and TARGET LOCK. Physical impacts do not draw live objects on the paper chart.

## DOSBox checks

CGA /8086 at fixed4770 and fixed240: **/TEST PASS,17 stages**. New cases cover held-key refusal versus fresh-key restart, restart-and-fire after both defeat and victory, blind coordinate missile launch/detonation, a blind hit on an unscanned ship, preserved original targetY after generation loss, and a blind missile stopped by a crag. Earlier latching/range/projectile/radar/hull-hit checks remain.

`/VIS`: **46 real B800 captures**,7 dirty/full comparisons. LOST/LOSTFULL and RETRY/RETRYFUL match exactly; restart removes the large end-state panel cleanly. END.BIN = state0, hull36, launchAge32, gunReload36. BLIND.BIN records active1, target255, message6 at launch, active0, message13, explosion-kind1 at impactX416/Y96 and unchanged player hull36. BLIND0/BLIND1/BLINDEND show launch, flight and the impact report. Shared grid, grey smoke, large fading echoes, no radar aiming, pencil-only chart and other46-frame audits pass.

## Real keyboard/timer recovery test

`check-command-live.ps1 -Cycles 4770 -Ended` instruments the normal game loop and keyboard/timer IRQs, injects a defeated state once at simulation step36, then uses DOSBox-X AUTOTYPE for Enter, left Shift, Enter, right Shift, Enter. It does not write key state directly.

The trace observes defeat/hull0, then a fresh physical press restores state0/hull36 and launches a shell. Result:413 recorded frames,826 timer IRQs, max round tick360,5 physical fire makes,5 received fire orders and5 accepted shots. Four contacts are observed. This is a controlled injected-defeat regression, not a claim that a human fight or real XT was tested. Raw LIVEEND.B8 and recovered frames/traces are archived.

## Full battle and timing

At both240 and4770, the normal-damage bot completes950 logic steps,8 sunk,36/36 hull and victory. No invulnerability or forced kills in this test. Every step is logged; images are sampled every8 steps. Full-hull audit:15,380 terrain checks,8 spawn generations, minimum enemy separation139, minimum ownship gap158, maximum stuck count0 and1,732 moving-enemy steps.

Same normal4770 opening benchmark as v0.3:200 unpaced steps, sound off, no player fire. Dirty44 BIOS ticks /12.08ms per frame; forced-full98 ticks /26.91ms. Both counts match v0.3 and final frames are identical between dirty/full modes. The live game is capped to18.2Hz; diagnostic capacity is not physical XT speed. This release also passes actual gameplay checks at240, but the240 rendering benchmark was not repeated for this transition/missile change.

## Installation and open acceptance

Versioned local stage `releases/bismarck-v0.4`, previous COM backup, checksum verification and installed `/TEST` at240. Normal launch4770. Separate source/evidence archives and installation/launch records accompany release. No SLOW1, TANKS or GitHub changes.

Physical XT4.77MHz, actual speaker listening acceptance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music and human gameplay balance remain open. PC Speaker effects and CGA/8086 software are implemented. Saturated low-cycle rendering remains limited.