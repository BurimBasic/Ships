import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
for(const cycles of [240,4770]){
 const dir=`build/sfx-check-${cycles}`,r=JSON.parse(fs.readFileSync(dir+'/result.json','utf8').replace(/^\uFEFF/,'')),b=fs.readFileSync(dir+'/sound/'+r.recording);let data,rate,channels,bits;
 for(let p=12;p+8<b.length;){const n=b.readUInt32LE(p+4),id=b.toString('ascii',p,p+4);if(id==='fmt '){channels=b.readUInt16LE(p+10);rate=b.readUInt32LE(p+12);bits=b.readUInt16LE(p+22);}if(id==='data')data=b.subarray(p+8,p+8+n);p+=8+n+(n&1);}
 assert.equal(bits,16);assert.ok(data);let power=0,nonzero=0,first=-1;for(let i=0;i<data.length;i+=2*channels){const v=data.readInt16LE(i);power+=v*v;if(Math.abs(v)>64){nonzero++;if(first<0)first=i/(2*channels*rate);}}
 const rms=Math.sqrt(power/(data.length/(2*channels)));assert.ok(rms>50&&nonzero>1000,'Missing effect signal');assert.equal(r.effectSteps,54);assert.equal(r.events,9);assert.equal(r.pending,0);
 r.audio={rate,channels,rms:Math.round(rms),nonzeroFrames:nonzero,firstSoundSeconds:Number(first.toFixed(3)),sha256:createHash('sha256').update(b).digest('hex')};fs.writeFileSync(dir+'/result.json',JSON.stringify(r,null,2));console.log(`${cycles}: nine effects, 54 envelope steps, moving game, captured signal PASS`);
}
