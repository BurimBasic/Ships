// Continuous voiced arcade laugh: three overlapping, smoothly released "ha" envelopes.
// Generated offline; the DOS game only plays the embedded 4500Hz recording.
import fs from 'node:fs';
const rate=22050,duration=1.10,n=Math.ceil(rate*duration),pcm=Buffer.alloc(n*2);
const syllables=[{s:.025,d:.29,f:112},{s:.345,d:.30,f:100},{s:.675,d:.37,f:88}];
const phase=syllables.map(()=>0);let seed=0x5219,breath=0;
for(let i=0;i<n;i++){
 const t=i/rate;let v=0;
 for(let j=0;j<syllables.length;j++){
  const a=syllables[j],u=t-a.s;if(u<0||u>a.d)continue;
  const q=u/a.d,attack=Math.min(1,u/.022),release=Math.min(1,(a.d-u)/.085),env=Math.sin(Math.PI*.5*attack)**2*Math.sin(Math.PI*.5*release)**2;
  const f=a.f-22*q+1.8*Math.sin(2*Math.PI*5*u);phase[j]+=2*Math.PI*f/rate;
  let voiced=0,norm=0;
  for(let h=1;h<=22;h++){const hz=h*f,w=.22/h+Math.exp(-(((hz-(740-150*q))/180)**2))+.65*Math.exp(-(((hz-1120)/230)**2));voiced+=w*Math.sin(phase[j]*h);norm+=w;}
  seed=(Math.imul(seed,1664525)+1013904223)>>>0;breath+=.25*(((seed>>>16)/32768-1)-breath);
  const aspirate=.025*Math.max(0,1-u/.045)*breath;
  v+=env*(.95*voiced/Math.sqrt(norm)+aspirate);
 }
 pcm.writeInt16LE(Math.round(Math.max(-.9,Math.min(.9,v)) * 24000),i*2);
}
const h=Buffer.alloc(44);h.write('RIFF');h.writeUInt32LE(36+pcm.length,4);h.write('WAVEfmt ',8);h.writeUInt32LE(16,16);h.writeUInt16LE(1,20);h.writeUInt16LE(1,22);h.writeUInt32LE(rate,24);h.writeUInt32LE(rate*2,28);h.writeUInt16LE(2,32);h.writeUInt16LE(16,34);h.write('data',36);h.writeUInt32LE(pcm.length,40);
fs.mkdirSync('build/voice',{recursive:true});fs.writeFileSync('build/voice/0.wav',Buffer.concat([h,pcm]));
