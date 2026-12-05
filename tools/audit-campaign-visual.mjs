import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
const folder=process.argv[2]||'build';
const names=['ARCH','RANKS','TAKEOFF','CARRIER','CARDIR','AIRBOMB','BISMARCK','BISSALVO','BISDRCT','BISREV','REVDRCT','RKT0','RKT1','RKT2','RKT3','RKTHIT','SINK1','SINK2','DIRTY','FULL','GUN0','GUN8','GUN16','GUNHIT','COVER0','COVERHIT','COVERC','COVERF'];
names.push('RADIO0','RADIO1','RADIO2','RADIOC','RADIOF','RADAR0','RADAR1','RADAR2','RADAR3','GRAZE','HARBOR');
names.push('RMIS0','RMIS1','RMISHIT');
const frames={};const hashes={};
for(const name of names){frames[name]=fs.readFileSync(`${folder}/${name}.BIN`);assert.equal(frames[name].length,16384);hashes[name]=createHash('sha256').update(frames[name]).digest('hex');}
assert.deepEqual(frames.DIRTY,frames.FULL,'Dirty renderer left residual pixels');
const missile=fs.readFileSync(folder+'/RLOG.BIN');assert.equal(missile.length,63);for(let i=0;i<3;i++){const p=i*21;assert.equal(missile[p+1],4);assert.equal(missile[p+13],1);assert.equal(missile[p+20],3,'Covered player was damaged');assert.equal(missile.readUInt16LE(p+4),[124,127,130][i]*8);}assert.equal(missile[0],1);assert.equal(missile[21],1,'Low coast incorrectly blocked missile');assert.equal(missile[42],0,'Bismarck missile crossed crag');assert.notEqual(hashes.RMIS1,hashes.RMISHIT,'No visible rock impact');
assert.deepEqual(frames.RADIOC,frames.RADIOF,'Radio overlay left residual pixels');
const pixel=(b,x,y)=>(b[(y>>1)*80+(y&1)*8192+(x>>2)]>>(6-2*(x&3)))&3;
for(const name of names){let ink=0;for(let y=192;y<200;y++)for(let x=264;x<304;x++)if(pixel(frames[name],x,y)===3)ink++;assert.ok(ink>24,`${name}: bottom HUD help missing or drawn outside row 24`);}
assert.ok(pixel(frames.RADAR0,288,138)<=1,'Unscanned contact was disclosed');
assert.equal(pixel(frames.RADAR1,288,138),3,'North contact was not detected by the beam');
assert.equal(pixel(frames.RADAR2,293,144),3,'East contact was not detected by the beam');
assert.ok(pixel(frames.RADAR3,288,138)<=1,'Expired north contact stayed visible');
assert.ok(pixel(frames.RADAR3,293,144)<=1,'Expired east contact stayed visible');
for(const [a,b]of [['RADIO0','RADIO1'],['RADIO1','RADIO2']])assert.notEqual(hashes[a],hashes[b],'Radio text did not type progressively');
assert.deepEqual(frames.BISMARCK,frames.BISDRCT,'Cached boss differs from direct drawing');
assert.deepEqual(frames.CARRIER,frames.CARDIR,'Cached carrier differs from direct drawing');
assert.deepEqual(frames.COVERC,frames.COVERF,'Rock impact dust left an artifact');
const air=fs.readFileSync(folder+'/AIRLOG.BIN');let bombs=0,planes=0;for(let p=0;p<320;p+=20)if(air[p]&&air[p+1]===3)bombs++;for(let p=352;p<400;p+=12)if(air[p]&&air[p+7])planes++;assert.ok(bombs>=2&&planes>=2,'Real carrier sortie did not drop two bombs');
for(let y=20;y<76;y++)for(let x=0;x<64;x++){const p=(y>>1)*80+(y&1)*8192+x;assert.equal(frames.BISREV[p],frames.REVDRCT[p],'Reversed cached boss differs');}
for(const [a,b]of [['RKT0','RKT1'],['RKT1','RKT2'],['RKT2','RKT3'],['RKTHIT','SINK1'],['SINK1','SINK2']])assert.notEqual(hashes[a],hashes[b],`${a}/${b}: animation did not advance`);
const title=b=>{const p=[];for(let y=0;y<16;y++)for(let x=66;x<80;x++)p.push(b[(y>>1)*80+(y&1)*8192+x]);return p;};
for(const name of names)assert.deepEqual(title(frames[name]),title(frames.ARCH),'Effect corrupted HUD title');
const result={binarySHA256:createHash('sha256').update(fs.readFileSync(folder+'/SHIPS.COM')).digest('hex'),dirtyCleanup:'PASS',hudTitle:'PASS',animationAdvance:'PASS',frames:hashes};
fs.writeFileSync(folder+'/visual-audit.json',JSON.stringify(result,null,2));console.log('PASS: CGA frames, turret, native boss cache/reverse, HUD, dirty/full equality');
