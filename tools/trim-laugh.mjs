import fs from 'node:fs';
fs.mkdirSync('docs/audio/v012',{recursive:true});
for(const mode of ['sb','pwm']){
 const dir=(process.argv[3]||'build/audio-')+mode,r=JSON.parse(fs.readFileSync(dir+'/result.json','utf8').replace(/^\uFEFF/,'')),b=fs.readFileSync(dir+'/'+r.recording);
 let fmt,data,rate,channels;for(let p=12;p+8<b.length;){const n=b.readUInt32LE(p+4),tag=b.toString('ascii',p,p+4);if(tag==='fmt '){fmt=b.subarray(p+8,p+8+n);channels=fmt.readUInt16LE(2);rate=fmt.readUInt32LE(4);}if(tag==='data')data=b.subarray(p+8,p+8+n);p+=8+n+(n&1);}
 const block=Math.floor(rate/100)*channels*2,active=[];
 for(let p=0;p<data.length;p+=block){let sum=0,n=0;for(let i=p;i<Math.min(p+block,data.length);i+=2){const v=data.readInt16LE(i);sum+=v*v;n++;}if(Math.sqrt(sum/n)>200)active.push(p);}
 const start=Math.max(0,active[0]-block*5),end=Math.min(data.length,active.at(-1)+block*11),cut=data.subarray(start,end),h=Buffer.alloc(12),f=Buffer.alloc(8),d=Buffer.alloc(8);
 h.write('RIFF');h.writeUInt32LE(4+8+fmt.length+8+cut.length,4);h.write('WAVE',8);f.write('fmt ');f.writeUInt32LE(fmt.length,4);d.write('data');d.writeUInt32LE(cut.length,4);
 fs.writeFileSync(`docs/audio/v012/laugh${process.argv[2]||''}-${mode}.wav`,Buffer.concat([h,f,fmt,d,cut]));
}
