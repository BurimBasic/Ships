import fs from 'node:fs';
import zlib from 'node:zlib';
const [output,...files]=process.argv.slice(2),columns=2,scale=2,w=640*scale,h=200*scale*Math.ceil(files.length/columns);
const palette=[[0,0,170],[0,170,170],[170,0,170],[170,170,170]],raw=Buffer.alloc((w*3+1)*h);
files.forEach((file,i)=>{const src=fs.readFileSync(file),ox=i%columns*320*scale,oy=Math.floor(i/columns)*200*scale;for(let y=0;y<200*scale;y++)for(let x=0;x<320*scale;x++){const sx=x/scale|0,sy=y/scale|0,c=(src[(sy>>1)*80+(sy&1)*8192+(sx>>2)]>>(6-2*(sx&3)))&3,p=(oy+y)*(w*3+1)+1+(ox+x)*3;for(let k=0;k<3;k++)raw[p+k]=palette[c][k];}});
function crc(b){let c=0xffffffff;for(const v of b){c^=v;for(let k=0;k<8;k++)c=(c>>>1)^((c&1)?0xedb88320:0);}return(c^0xffffffff)>>>0;}
function chunk(type,data){const t=Buffer.from(type),out=Buffer.alloc(data.length+12);out.writeUInt32BE(data.length);t.copy(out,4);data.copy(out,8);out.writeUInt32BE(crc(Buffer.concat([t,data])),data.length+8);return out;}
const ihdr=Buffer.alloc(13);ihdr.writeUInt32BE(w);ihdr.writeUInt32BE(h,4);ihdr[8]=8;ihdr[9]=2;
fs.writeFileSync(output,Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),chunk('IHDR',ihdr),chunk('IDAT',zlib.deflateSync(raw)),chunk('IEND',Buffer.alloc(0))]));
