import fs from 'node:fs';
import crypto from 'node:crypto';
const read=p=>JSON.parse(fs.readFileSync(p,'utf8').replace(/^\uFEFF/,''));
const hash=crypto.createHash('sha256').update(fs.readFileSync('build/bismarck/BISMARCK.COM')).digest('hex');
const build=read('build/command-build.json');
if(build.sha256.toLowerCase()!==hash||!build.reproducible)throw Error('Missing reproducible build proof');
const campaigns={},timing={};
for(const cycles of [240,4770]){
 const v=read(`build/command-visual-${cycles}/verification.json`);
 if(v.test!=='PASS'||v.sha256.toLowerCase()!==hash||v.frames!==58)throw Error('Missing graphics verification');
 const waves=read(`build/command-campaign-${cycles}.json`);
 if(waves.length!==10||waves.some((r,i)=>r.level!==i+1||!r.victory||r.hull===0))throw Error('Missing ten complete wins');
 for(let i=1;i<=10;i++)if(read(`build/command-wave-${cycles}-level${i}/result.json`).sha256.toLowerCase()!==hash)throw Error('Wave uses a different binary');
 const tactics=read(`build/command-wave-${cycles}-tactics/wave-audit.json`);
 if(tactics.regroups<2||tactics.withdrawMoves<100||read(`build/command-wave-${cycles}-tactics/result.json`).sha256.toLowerCase()!==hash)throw Error('Missing real tactics test');
 campaigns[cycles]=waves;
 timing[cycles]=read(`build/command-benchmark-${cycles}.json`);
 if(timing[cycles].some(r=>r.sha256.toLowerCase()!==hash))throw Error('Benchmark uses a different binary');
}
const outcomes=c=>campaigns[c].map(r=>[r.level,r.goal,r.steps,r.sunk,r.hull]);
if(JSON.stringify(outcomes(240))!==JSON.stringify(outcomes(4770)))throw Error('Profiles produced different outcomes');
for(const suffix of ['4770','4770-ended']){
 const live=read(`build/command-live/result-${suffix}.json`);
 if(live.physicalFirePresses!==5||live.fireOrders!==5||live.acceptedShots!==5)throw Error('Missing live keyboard proof');
 if(suffix.endsWith('ended')&&(!live.restarted||!live.endedSeen||live.rawDeliveredMakes!==5))throw Error('Missing ended-battle delivery proof');
}
const morse=read('build/command-live/morse-audit.json');
if(morse.tones!==8||!morse.finite||!morse.pcmUnmodified)throw Error('Missing recorded Morse proof');
const rows=campaigns[4770].map(r=>`| ${r.level} | ${r.goal} | ${r.steps} | ${r.hull}/36 | ${r.playerOrders.guns}/${r.playerOrders.mortar}/${r.playerOrders.missile} |`).join('\n');
const times=[240,4770].flatMap(c=>timing[c].map(r=>`| v0.6 ${r.mode} | ${c} | ${r.biosTicks} | ${r.msPerFrame} | ${r.fps} |`)).join('\n');
const report=`# BISMARCK COMMAND v0.6 verification — 2026-12-06

## Exact release

Real-mode DOS COM, GNU .arch i8086 / .code16: **53,992 bytes**, SHA256 **${hash}**. Consecutive builds match. Image end D3E8h leaves **11,288 bytes** before the 64KiB segment end for stack. Under the 56KiB limit, no DOS extender, no 186+ instructions, no external runtime assets. The two 16KiB offscreen/backdrop allocations remain separate. Main SHIPS v0.14 remains byte-identical: 56,305 bytes / 04b4ad990847f0580a77ada82846be62b48012891466488a9d980be45adb7fc6.

## Gameplay and graphics

Guns 0–4 cells, mortar 5–10, missile 2–6. The actual order path rejects both minimum and maximum violations before reload/ammunition changes. All weapons support empty cells; missiles retain contact guidance and coordinate fallback. Mortars now bypass mountain collisions in both the pencil prediction and actual flight; shells and missiles keep cover collisions. Damage is 1/3/2; reload periods are 36/72/126 simulation steps.

At fixed240 and fixed4770, DOSBox-X CGA/8086 **/TEST PASS** (six grouped rule suites). Tests exercise the public fire order, radial reach, minimum-range rejection, a real mortar killing a target beyond a mountain, coordinate missile travel/impact, all level goals and rank generation, next-sector transition, latched restart/fire/F10, an out-of-range enemy refusing fire and an in-range enemy firing then withdrawing.

Each profile produces **58 actual 16KiB B800 frames**, audited and visually reviewed. Ten dirty/full comparisons match. New OVER0/OVER1 show a valid mortar trajectory over rock and a sunk target; OVER1/OVERFULL match. RANKS/RANKFULL match; four independently drawn silhouettes have 8/12/15/19 bright pixels. Paper receives only ink/pencil marks; radar has the matching coordinate grid, fading contacts and no aiming overlay. Existing gun/recoil/smoke animation, real Bismarck hits, near misses, end-state recovery, coordinate missiles and range-arc restoration remain checked.

## Ten complete simulated sectors

Both profiles produce the same outcomes below with ordinary damage, reloads and finite projectiles. The diagnostic commander aims from last-scanned positions, course and speed, and skips contacts whose ship is already dead; no invulnerability or forced kills. Presentation is sampled every eight logic steps; every logic step is traced.

| Sector | Goal / sunk | Logic steps | Hull at victory | Gun / mortar / missile orders |
| --- | --- | --- | --- | --- |
${rows}

Full half-hull14 terrain checks and minimum Chebyshev separation28 are audited at every step. No overlap, off-map hull or ten-second stuck sequence occurs in these runs. This demonstrates these deterministic waves; it is not a guarantee of every manual playthrough or difficulty preference.

## Tactics and bounded hostile fire

Separate **3,600-step level10 runs without player fire**, on both profiles: four ranks, three roles, all four phases (approach, attack, withdraw, regroup), **22 enemy shots**, **1,040 southward withdrawal steps**, **12 regroups**, hull17/36, no stuck frames. Minimum enemy separation96, minimum gap to the Bismarck hull118; 75,968 terrain-tile checks. Actual emitted shots are counted; their recorded firing distances must fit each rank's weapon limit. Periodic real B800 captures accompany the trace.

Ranks have HP2/3/4/5, periods1/2/3/4, ranges4/4.5/5/5.5 cells and reload216/198/180/162 steps. Light bait delays its attack while other lanes approach; attackers withdraw after a shot, heavy hulls after two. Return flowfields and a finite regroup pause make the manoeuvre repeat. Direction changes occur at route nodes and each physical step checks full hull and separation. More intelligent behavior and manual balance can still be refined.

## Live input and sound

Instrumented live gameplay, with the normal timer IRQ and real DOSBox AUTOTYPE keyboard delivery, detects **five fresh fire presses, five orders and five accepted shots** in normal play; the final ended-battle scenario also detects five delivered/fresh makes, five orders and successful recovery from zero hull. Two earlier injection runs captured fewer input events; the final run records raw delivered makes separately. Deterministic /TEST independently covers the restart/latch path. Hardware input acceptance remains open.

Actual PC Speaker PCM recording (SB/OPL disabled): a finite **CQ (-.-. --.-)**, eight tones between0.11s and1.60s, dot/dash durations verified, no repeat before first gun order. The existing 36.4Hz IRQ plays a 56-step PIT2 envelope; no high-rate timer or busy wait is added. Effects preempt it; M gates sound. The documentation excerpt retains the original PCM; its RIFF sizes are finalized because the native-window exit fallback left the capture header open. This is a tone call, not digitized speech or hardware audio-card auto-detection.

## Timing under matching emulator settings

200 unpaced opening logic/render steps, sound off, no player orders; initialization/file output excluded. Fixed240 and4770 refer to DOSBox settings, **not measured physical XT speed**. Live game timing remains capped at18.2Hz. Opening composition/ship mix changed between versions, so this is an observed opening workload comparison rather than an isolated AI cost measurement.

| Version / mode | Cycles | BIOS ticks /200 frames | ms/frame | Diagnostic frames/s |
| --- | --- | --- | --- | --- |
| v0.5 dirty | 240 | 512 | 140.61 | 7.11 |
| v0.5 full | 240 | 785 | 215.58 | 4.64 |
| v0.5 dirty | 4770 | 45 | 12.36 | 80.92 |
| v0.5 full | 4770 | 99 | 27.19 | 36.78 |
${times}

Dirty/full final frames match on both profiles. Packed rank echoes apply fade masks without three full sprite-style tables; routes are precomputed, range arcs cached in the RAM backdrop. No per-frame path search or whole-screen VRAM repaint was added. Slow240 remains below real-time presentation capacity.

## Release, installation and reproduction

Versioned local stage releases/bismarck-v0.6; previous installed COM backed up, checksum verified, installed /TEST at240. Desktop launch remains fixed4770. Source, both graphics profiles, all twenty full-wave traces, tactics captures, live-input records, sound audit and timing evidence accompany the release. GitHub gets accumulated source/history plus the new version, binary and notes. Linux CI rebuilds both COMs and checks the regenerated embedded command data.

Reproduce in PowerShell with execution policy enabled for the process: scripts/build-bismarck.ps1; scripts/verify-bismarck.ps1 -Cycles 240 (also4770); scripts/check-command-campaign.ps1 -Cycles 240 (also4770); scripts/check-command-wave.ps1 -Cycles 240 -Tactics (also4770); scripts/benchmark-command.ps1 -Cycles 240 (also4770); scripts/check-command-live.ps1 -Cycles 4770 -RecordAudio; scripts/check-command-live.ps1 -Cycles 4770 -Ended; node tools/audit-command-morse.mjs. Linux static/release guard: make all test; make generate-command, then check the embedded data diff.

Open: physical XT4.77MHz acceptance, actual speaker/card quality, manual balance, native EGA/VGA, AdLib/Sound Blaster auto-detection/music. Fixed-cycle DOSBox tests do not close these items.
`;
fs.writeFileSync('docs/BISMARCK-TESTING.md',report);
console.log(`Release proof ready: ${hash}`);
