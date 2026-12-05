import fs from 'node:fs';
const folder=process.argv[2]||'build',output=process.argv[3]||'docs/screenshots/v010/rocket.gif';
const scale=2,w=256*scale,h=192*scale,u16=n=>Buffer.from([n&255,n>>8]);
const blocks=[Buffer.from('GIF89a'),u16(w),u16(h),Buffer.from([0xf1,0,0]),Buffer.from([0,0,170,0,170,170,170,0,170,170,170,170]),Buffer.from([0x21,0xff,0x0b]),Buffer.from('NETSCAPE2.0'),Buffer.from([3,1,0,0,0])];
const sequence=process.argv[4]==='turret'?[['GUN0',55],['GUN8',45],['GUN16',35],['GUNHIT',65]]:[['RKT0',30],['RKT1',30],['RKT2',40],['RKT3',40],['RKTHIT',40],['SINK1',50],['SINK2',70]];
for(const [frame,delay]of sequence){
 const src=fs.readFileSync(folder+'/'+frame+'.BIN'),codes=[];let bits=0,used=0;
 const code=c=>{bits|=c<<used;used+=3;while(used>=8){codes.push(bits&255);bits>>>=8;used-=8;}};
 for(let y=0;y<h;y++)for(let x=0;x<w;x++){const sx=x/scale|0,sy=y/scale|0,c=(src[(sy>>1)*80+(sy&1)*8192+(sx>>2)]>>(6-2*(sx&3)))&3;code(4);code(c);}
 code(5);if(used)codes.push(bits&255);
 blocks.push(Buffer.from([0x21,0xf9,4,8]),u16(delay),Buffer.from([0,0,0x2c]),u16(0),u16(0),u16(w),u16(h),Buffer.from([0,2]));
 for(let i=0;i<codes.length;i+=255){const part=codes.slice(i,i+255);blocks.push(Buffer.from([part.length,...part]));}blocks.push(Buffer.from([0]));
}
blocks.push(Buffer.from([0x3b]));fs.writeFileSync(output,Buffer.concat(blocks));console.log(output);
