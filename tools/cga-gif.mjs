import fs from 'node:fs';
const [output,...entries]=process.argv.slice(2),scale=2,w=320*scale,h=200*scale;
const word=n=>[n&255,n>>8&255],chunks=[];
chunks.push(Buffer.from('GIF89a'),Buffer.from([...word(w),...word(h),0x91,0,0,0,0,170,0,170,170,170,0,170,170,170,170]));
chunks.push(Buffer.from([0x21,0xff,11,...Buffer.from('NETSCAPE2.0'),3,1,0,0,0]));
for(const entry of entries){const [file,delayText]=entry.split('@'),delay=Number(delayText||20),src=fs.readFileSync(file),packed=[];let bits=0,count=0;
 const code=n=>{bits|=n<<count;count+=3;while(count>=8){packed.push(bits&255);bits>>>=8;count-=8;}};
 // Frequent clear codes bound this small 4-colour encoder to 3-bit codes.
 code(4);let pair=0;for(let y=0;y<h;y++)for(let x=0;x<w;x++){const sx=x/scale|0,sy=y/scale|0;code((src[(sy>>1)*80+(sy&1)*8192+(sx>>2)]>>(6-2*(sx&3)))&3);if(++pair===2){code(4);pair=0;}}
 code(5);if(count)packed.push(bits&255);
 chunks.push(Buffer.from([0x21,0xf9,4,4,...word(delay),0,0,0x2c,0,0,0,0,...word(w),...word(h),0,2]));
 for(let i=0;i<packed.length;i+=255){const b=packed.slice(i,i+255);chunks.push(Buffer.from([b.length,...b]));}chunks.push(Buffer.from([0]));
}
chunks.push(Buffer.from([0x3b]));fs.writeFileSync(output,Buffer.concat(chunks));
