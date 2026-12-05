import fs from 'node:fs';
import path from 'node:path';
const folder='build/command-live/sound';
const name=fs.readdirSync(folder).filter(n=>n.endsWith('.wav')).sort().at(-1);
const b=fs.readFileSync(path.join(folder,name));
if(b.toString('ascii',0,4)!=='RIFF'||b.readUInt16LE(20)!==1||b.readUInt16LE(34)!==16)throw Error('Expected actual PCM WAV capture');
const channels=b.readUInt16LE(22),rate=b.readUInt32LE(24),pcm=b.subarray(44);
// DOSBox-X may leave the capture sizes unfinalised when its native-window exit
// fallback is used. Samples are retained verbatim; only RIFF sizes are fixed.
const spans=[];let start=null;
for(let bin=0;bin<280;bin++){
 const first=Math.round(bin*rate/100),last=Math.round((bin+1)*rate/100),samples=[];
 for(let i=first;i<last;i++)samples.push(pcm.readInt16LE(i*channels*2));
 const mean=samples.reduce((a,v)=>a+v,0)/samples.length;
 const rms=Math.sqrt(samples.reduce((a,v)=>a+(v-mean)**2,0)/samples.length);
 if(rms>1000&&start===null)start=bin;
 if(rms<=1000&&start!==null){spans.push([start/100,bin/100]);start=null;}
}
if(start!==null)spans.push([start/100,2.8]);
if(spans.length!==8)throw Error(`Expected eight CQ tones, found ${spans.length}`);
const expected=[3,1,3,1,3,3,1,3],unit=1/18.2065;
for(let i=0;i<8;i++)if(Math.abs(spans[i][1]-spans[i][0]-unit*expected[i])>0.035)throw Error('Morse dash/dot timing differs');
if(spans.at(-1)[1]>2)throw Error('CQ repeated or ran too long');
const segment=pcm.subarray(Math.round(spans[0][0]*rate)*channels*2,Math.round(spans[0][1]*rate)*channels*2);
let changes=0,previous=null;
const values=Array.from({length:segment.length/(channels*2)},(_,i)=>segment.readInt16LE(i*channels*2));
const mean=values.reduce((a,v)=>a+v,0)/values.length;
for(const v of values){const positive=v>mean;if(previous!==null&&positive!==previous)changes++;previous=positive;}
const frequency=changes/2/(values.length/rate);
if(frequency<480||frequency>610)throw Error('Unexpected radio tone frequency');
const out=b.subarray(0,44+Math.round(2.8*rate)*channels*2);
out.writeUInt32LE(out.length-8,4);out.writeUInt32LE(out.length-44,40);
fs.mkdirSync('docs/audio/bismarck-v06',{recursive:true});
fs.writeFileSync('docs/audio/bismarck-v06/morse.wav',out);
const result={source:name,channels,rate,tones:8,pattern:'-.-. --.-',spans,frequency:Math.round(frequency),finite:true,pcmUnmodified:true};
fs.writeFileSync('build/command-live/morse-audit.json',JSON.stringify(result,null,2));
console.log(JSON.stringify(result));
