import fs from 'node:fs';
import assert from 'node:assert/strict';
import {createHash} from 'node:crypto';
for(const mode of ['pwm','sb','adlib','morse','pwm-scroll','sb-scroll','hit','hit-sb','carrier-scroll']){
 const dir=`build/audio-${mode}`,result=JSON.parse(fs.readFileSync(dir+'/result.json','utf8').replace(/^\uFEFF/,'')),b=fs.readFileSync(dir+'/'+result.recording);
 let bits,rate,data;for(let p=12;p+8<b.length;){const n=b.readUInt32LE(p+4),tag=b.toString('ascii',p,p+4);if(tag==='fmt '){rate=b.readUInt32LE(p+12);bits=b.readUInt16LE(p+22);}if(tag==='data')data=b.subarray(p+8,p+8+n);p+=8+n+(n&1);}
 assert.equal(bits,16);assert.ok(data);let sum=0,nonzero=0;
 for(let i=0;i<data.length;i+=2){const v=data.readInt16LE(i);sum+=v*v;if(Math.abs(v)>64)nonzero++;}
 const rms=Math.round(Math.sqrt(sum/(data.length/2)));assert.ok(rms>50&&nonzero>500,mode+': missing audible signal');
 result.audio={sampleRate:rate,bits,rms,nonzeroSamples:nonzero,recordingSHA256:createHash('sha256').update(b).digest('hex')};fs.writeFileSync(dir+'/result.json',JSON.stringify(result,null,2));
 console.log(`${mode}: captured signal PASS, RMS ${rms}`);
}
