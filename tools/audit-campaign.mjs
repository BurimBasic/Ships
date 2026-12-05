import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
const folder=process.argv[2]||'build',level=Number(process.argv[3]||7),variant=(level-1)%3;
const source=fs.readFileSync('src/campaign-maps.inc','utf8').split('flow_0:')[0];
const maps=[...source.matchAll(/world_map_\d+:\n([\s\S]*?)(?=world_map_|$)/g)].map(m=>[...m[1].matchAll(/\.byte ([^\n]+)/g)].flatMap(x=>x[1].split(',').map(Number)));
const map=maps[variant],raw=fs.readFileSync(folder+'/TRACE.BIN'),length=[256,44,36,28,22,128],beam=[60,18,14,12,10,44];
assert.equal(map.length,1536);assert.equal(raw.length%144,0);
let overlaps=0,terrain=0,maxConcurrent=0;const histories=Array.from({length:6},()=>[]),ranks=new Set();
for(let offset=0;offset<raw.length;offset+=144){const ships=[];
 for(let slot=0;slot<6;slot++){const p=offset+slot*24,e={active:raw[p],rank:raw[p+1],x:raw.readUInt16LE(p+2),y:raw.readUInt16LE(p+4),dir:raw[p+6]};e.rx=beam[e.rank]/2;e.ry=length[e.rank]/2;if(e.dir&1)[e.rx,e.ry]=[e.ry,e.rx];ships.push(e);
  if(e.active){ranks.add(e.rank);histories[slot].push([e.x,e.y,e.rank]);assert.ok(e.x>=16&&e.x<752&&e.y>=0&&e.y<496,'World bounds');for(let y=(e.y-e.ry)>>4;y<=(e.y+e.ry)>>4;y++)for(let x=(e.x-e.rx)>>4;x<=(e.x+e.rx)>>4;x++)if(map[y*48+x]>=4)terrain++;}
 }
 for(let i=0;i<6;i++)for(let j=i+1;j<6;j++)if(ships[i].active&&ships[j].active&&Math.abs(ships[i].x-ships[j].x)<ships[i].rx+ships[j].rx&&Math.abs(ships[i].y-ships[j].y)<ships[i].ry+ships[j].ry)overlaps++;
 maxConcurrent=Math.max(maxConcurrent,ships.filter(e=>e.active).length);
}
const movement=histories.map((h,slot)=>{let stop=0,longestStop=0;for(let j=1;j<h.length;j++){stop=h[j][0]===h[j-1][0]&&h[j][1]===h[j-1][1]?stop+1:0;longestStop=Math.max(longestStop,stop);}return {slot,rank:h[0]?.[2],positions:new Set(h.map(p=>p.slice(0,2).join(','))).size,longestStop,first:h[0],last:h.at(-1)};});
const result={binarySHA256:createHash('sha256').update(fs.readFileSync(folder+'/SHIPS.COM')).digest('hex'),level,variant,frames:raw.length/144,maxConcurrent,overlaps,terrainIntrusions:terrain,ranks:[...ranks].sort(),movement};
fs.writeFileSync(folder+'/audit.json',JSON.stringify(result,null,2));
console.log(JSON.stringify(result,null,2));assert.equal(overlaps,0,'NPC hull overlap');assert.equal(terrain,0,'NPC hull entered terrain');
assert.ok(maxConcurrent>=3,'Escort/attack groups failed to deploy');
for(const m of movement)if(m.positions&&m.rank!==5){assert.ok(m.positions>30,'NPC did not leave spawn');assert.ok(m.longestStop<600,'NPC remained stuck over 600 steps');}
