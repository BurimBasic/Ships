# SHIPS v0.14 — Rock Shield

Bismarck's hostile homing missiles now collide with high island crags. The terrain bypass is removed without skipping ordinary player damage. Low coast remains passable. A real salvo missile is checked before the crag, over coast and after impact, with unchanged covered-player lives.

Replaced the shared sliding tone with nine short procedural combat/UI envelopes. The existing36.4Hz IRQ advances effects independently of rendering; no new high-rate interrupt or busy wait. Priority, muting, voice preemption and distant-event filtering prevent repeated overlapping beeps. Normal launch is restored to fixed4770; fixed240 is for tests.

56,305-byte8086 COM, SHA256 `04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6`. Reproducible build; installed checksum and `/TEST` at240 pass. `/TEST`35 stages and42 actual CGA captures pass at240. Nine captured effects finish all54 envelope steps on both240 and4770 while the ship moves. Silent scrolling remains10.37 presentations/s at240, equal to v0.13 in two runs per version.

Complete first wave, camera, navigation and voice compatibility checks are retained. Saturated combat/voice PWM at240, physical XT/card/speaker acceptance and full manual campaign balance remain open. Previous v0.13 is preserved. Local installation only; no SLOW1, TANKS or GitHub changes.
