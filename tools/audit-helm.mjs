import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
const folder=process.argv[2]||'build';
const b=fs.readFileSync(folder+'/PILOT.BIN'),t=fs.readFileSync(folder+'/PILOT.TRK'),scroll=fs.readFileSync(folder+'/SCROLL.TRK');
const pilot={ticks:b.readUInt16LE(0),sunk:b[2],lives:b[3],base:b[4],state:b[5],x:b.readUInt16LE(6),y:b.readUInt16LE(8)};
assert.equal(pilot.state,2,'Autopilot did not clear the real first wave');assert.equal(pilot.sunk,6);assert.ok(pilot.lives>0&&pilot.base>0);
assert.equal(t.length,pilot.ticks*16);assert.equal(scroll.length,480*8);
let maxStep=0,reversals=0,phase2=0;
for(let i=8;i<scroll.length;i+=8){const dx=scroll.readUInt16LE(i)-scroll.readUInt16LE(i-8),dy=scroll.readUInt16LE(i+2)-scroll.readUInt16LE(i-6);maxStep=Math.max(maxStep,Math.abs(dx),Math.abs(dy));if(dx<0)reversals++;if(scroll.readUInt16LE(i)&2)phase2++;}
assert.ok(maxStep<=2,'Camera exceeded two pixels per presentation');assert.equal(reversals,0,'Camera moved backwards while steering east');assert.ok(phase2>0,'No half-byte scrolling phase was tested');
const art=fs.readFileSync('src/campaign-art.inc','utf8'),maps=fs.readFileSync('src/campaign-maps.inc','utf8');
const data=(source,name)=>[...source.match(new RegExp(name+':\\n([\\s\\S]*?)(?=\\n[^ ]|$)'))[1].matchAll(/\.byte ([^\n]+)/g)].flatMap(m=>m[1].split(',').map(Number));
const tiles=Array.from({length:41},(_,i)=>data(art,'terrain_'+i)),map=data(maps,'world_map_0');
for(const [name,cx]of [['PHASE2',274],['PHASE0',276]]){
 const screen=fs.readFileSync(`${folder}/${name}.BIN`);
 for(let y=0;y<192;y++)for(let x=0;x<256;x++){
  const wx=x+cx,wy=y+200,tile=map[(wy>>4)*48+(wx>>4)],byte=tiles[tile][(wy&15)*4+((wx&15)>>2)],expected=(byte>>(6-2*(wx&3)))&3;
  const actual=(screen[(y>>1)*80+(y&1)*8192+(x>>2)]>>(6-2*(x&3)))&3;assert.equal(actual,expected,`${name} world pixel ${wx},${wy}`);
 }
}
assert.deepEqual(fs.readFileSync(folder+'/PHASE2.BIN'),fs.readFileSync(folder+'/PHASEC.BIN'),'Half-phase dirty restore left a player artifact');
const result={binarySHA256:createHash('sha256').update(fs.readFileSync(folder+'/SHIPS.COM')).digest('hex'),pilot,camera:{presentations:480,maxStep,reversals,halfPhaseFrames:phase2,worldPixelsVerified:98304,dirtyRestore:'PASS'}};
fs.writeFileSync(folder+'/helm-audit.json',JSON.stringify(result,null,2));console.log(JSON.stringify(result,null,2));
