import fs from 'node:fs';
import assert from 'node:assert/strict';
const folder=process.argv[2]||'build';
const a=fs.readFileSync(folder+'/TRACE.BIN');
const map=[...fs.readFileSync('src/navigation.inc','utf8').matchAll(/\.ascii "([^"]+)"/g)].map(x=>x[1]);
const histories=[[],[],[],[]];let overlaps=0,intrusions=0;
assert.equal(a.length%56,0,'Trace must contain complete four-ship records');
for(let offset=0;offset<a.length;offset+=56) {
  const enemies=[];
  for(let i=0;i<4;i++) {
    const p=offset+i*14,e={on:a[p],x:a.readUInt16LE(p+2),y:a.readUInt16LE(p+4)};enemies.push(e);
    if(e.on) {histories[i].push([e.x,e.y]);for(const dx of [-11,11])for(const dy of [-11,11])if(map[(e.y+dy)>>4]?.[(e.x+dx)>>4]!=='.')intrusions++;}
  }
  for(let i=0;i<4;i++)for(let j=i+1;j<4;j++)if(enemies[i].on&&enemies[j].on&&Math.abs(enemies[i].x-enemies[j].x)<23&&Math.abs(enemies[i].y-enemies[j].y)<21)overlaps++;
}
assert.equal(overlaps,0,'NPC hull overlaps');assert.equal(intrusions,0,'NPC hulls entered terrain');
const movement=histories.map((h,slot)=>({slot,positions:new Set(h.map(p=>p.join(','))).size,first:h[0],last:h.at(-1)}));
for(const m of movement)assert.ok(m.positions>30,'NPC must navigate, not remain at spawn');
// Effects must restore the exact cached water pixels after their lifetime.
const end=fs.readFileSync(folder+'/FX4.BIN'),bg=fs.readFileSync(folder+'/BG0.BIN');
for(let y=124;y<144;y++)for(let x=48/4;x<116/4;x++){const pos=(y>>1)*80+(y&1)*8192+x;assert.equal(end[pos],bg[pos],'Expired splash/blast left an artifact');}
const hud=(b)=>{const pixels=[];for(let y=0;y<192;y++)for(let x=64;x<80;x++)pixels.push(b[(y>>1)*80+(y&1)*8192+x]);return pixels;};
assert.deepEqual(hud(fs.readFileSync(folder+'/FX1.BIN')),hud(end),'Effects damaged the HUD');
console.log(JSON.stringify({frames:a.length/56,overlaps,terrainIntrusions:intrusions,effectCleanup:'PASS',hudPreserved:'PASS',movement},null,2));
