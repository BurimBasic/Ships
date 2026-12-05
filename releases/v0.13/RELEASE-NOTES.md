# SHIPS v0.13 — Tactical Radio

English typewritten mission radio messages; short rare CQ; improved3-bit English speech; sweep radar with stale contacts; predictive bot maneuvers and engine coasting; harbor-directed enemy routes; slow shore guns; offscreen arrivals; honest surface projectile rendering and hull-row collision; tapered rank1 art; new aircraft silhouettes; stronger carrier sorties and return attacks on the harbor.

240-cycle optimization covers CGA span copies, particles, transparent sprite margins, aligned blits, HUD text/state, navigation neighbor masks, boss cache visibility and the PWM IRQ. A visual review found and corrected bottom-HUD row24 addressing before installation; all39 frames now check that the F1–F10 help is in the bottom HUD.

The installed55,209-byte COM has SHA256 `56a684b88b912b1282e9d9cd31d182640542afab0749147e15e25cdd8f1f5e13`. Two builds match. `/TEST`,39 captures and the full first wave pass at fixed240. In two scrolling comparisons,8.24→10.37 presentations/s versus v0.12. Installed `/TEST` and checksum also pass; previous local COM is backed up.

This release does not certify smooth saturated combat at240 cycles. The PC Speaker stress scene still misses ticks. The bot clears level1, loses to carrier aircraft in the level5 diagnostic, and on level10 sinks nine escorts while surviving but loses the harbor. Further performance work, manual campaign balance and physical XT/AdLib/SB acceptance remain open. Local installation only; no remote deployment or GitHub publish.
