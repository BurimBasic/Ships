import fs from 'node:fs';
const RATE=4500;
function wav(path){const b=fs.readFileSync(path);let rate=22050,data;for(let p=12;p+8<b.length;){const size=b.readUInt32LE(p+4),id=b.toString('ascii',p,p+4);if(id==='fmt ')rate=b.readUInt32LE(p+12);if(id==='data')data=b.subarray(p+8,p+8+size);p+=8+size+(size&1);}if(!data)throw Error('Missing WAV samples');return {rate,samples:Array.from({length:data.length/2},(_,i)=>data.readInt16LE(i*2)/32768)};}
function header(data,rate){const h=Buffer.alloc(44);h.write('RIFF');h.writeUInt32LE(36+data.length,4);h.write('WAVEfmt ',8);h.writeUInt32LE(16,16);h.writeUInt16LE(1,20);h.writeUInt16LE(1,22);h.writeUInt32LE(rate,24);h.writeUInt32LE(rate,28);h.writeUInt16LE(1,32);h.writeUInt16LE(8,34);h.write('data',36);h.writeUInt32LE(data.length,40);return Buffer.concat([h,data]);}
let text='# Embedded 4500Hz 3-bit delta PCM. Decoded once before play.\n',desc=[],decodedOffset=0,preview=[];
for(let id=0;id<7;id++){
 const {rate,samples}=wav(`build/voice/${id}.wav`),out=[];let filtered=0;
 for(let p=0;p<samples.length;p++){filtered+=.42*(samples[p]-filtered);if(p%Math.max(1,Math.floor(rate/RATE))===0){} }
 let start=samples.findIndex(v=>Math.abs(v)>.013),end=samples.length-1;while(end>start&&Math.abs(samples[end])<.013)end--;start=Math.max(0,start-rate*.035|0);end=Math.min(samples.length,end+rate*.09|0);
 // Offline anti-alias filter preserves consonants without metallic ring modulation.
 const taps=63,fc=1900/rate,kernel=Array.from({length:taps},(_,k)=>{const x=k-(taps-1)/2;return (x===0?2*fc:Math.sin(2*Math.PI*fc*x)/(Math.PI*x))*(.54-.46*Math.cos(2*Math.PI*k/(taps-1)));});const norm=kernel.reduce((a,b)=>a+b,0);const clean=samples.map((_,i)=>kernel.reduce((a,k,j)=>a+k*(samples[i+j-31]||0),0)/norm);
 const peak=Math.max(.1,...clean.map(Math.abs));
 const length=Math.ceil((end-start)*RATE/rate),pcm=[],comp=[];let amplitude=128,bits=0,n=0;
 for(let i=0;i<length;i++) {
  const pos=start+i*rate/RATE,j=pos|0,t=pos-j,v=((clean[j]||0)*(1-t)+(clean[j+1]||0)*t)/peak;
  const target=128+Math.round(Math.tanh(v*1.6)*84),steps=[-32,-12,-4,-1,1,4,12,32];let best=0,error=Infinity;for(let k=0;k<8;k++){const next=amplitude+steps[k],e=Math.abs(target-next);if(next>=0&&next<=255&&e<error){best=k;error=e;}}amplitude+=steps[best];
  for(let bit=2;bit>=0;bit--){bits=(bits<<1)|((best>>bit)&1);if(++n===8){comp.push(bits);bits=0;n=0;}}pcm.push(amplitude);
 }
 if(n)comp.push(bits<<(8-n));
 text+='voice_data_'+id+':\n'+Array.from({length:Math.ceil(comp.length/16)},(_,i)=>' .byte '+comp.slice(i*16,i*16+16).join(',')).join('\n')+'\n';
 desc.push(` .word voice_data_${id},${length},${decodedOffset}`);decodedOffset+=length;
 fs.writeFileSync(`build/voice/robot-${id}.wav`,header(Buffer.from(pcm),RATE));preview.push(...pcm,...Array(450).fill(128));
 console.log({id,samples:length,bytes:comp.length});
}
if(decodedOffset>60000)throw Error('Voice DMA buffer too large');text+='voice_table:\n'+desc.join('\n')+'\n.equ VOICE_PCM_BYTES, '+decodedOffset+'\n';fs.writeFileSync('src/voice-data.inc',text);fs.writeFileSync('build/voice/preview.wav',header(Buffer.from(preview),RATE));
