import fs from 'node:fs';
import {buildBismarck} from './bismarck-art.mjs';
import {buildCarrier} from './carrier-art.mjs';
const grid=(w,h)=>Array.from({length:h},()=>Array(w).fill(0));
const px=(g,x,y,c)=>{if(g[y]?.[x]!==undefined)g[y][x]=c;};
const rect=(g,x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)px(g,i,j,c);};
const bytes=(name,a)=>name+':\n'+Array.from({length:Math.ceil(a.length/16)},(_,i)=>' .byte '+a.slice(i*16,i*16+16).join(',')).join('\n')+'\n';
function rle(a){const out=[];let p=0;while(p<a.length){let n=1;while(p+n<a.length&&a[p+n]===a[p]&&n<127)n++;if(n>=3){out.push(128+n,a[p]);p+=n;continue;}const start=p;p+=n;while(p<a.length&&p-start<127){let q=1;while(p+q<a.length&&a[p+q]===a[p]&&q<3)q++;if(q>=3)break;p++;}out.push(p-start,...a.slice(start,p));}return out;}
function turn(g,n){for(let i=0;i<n;i++){const q=grid(g.length,g[0].length);for(let y=0;y<g.length;y++)for(let x=0;x<g[0].length;x++)q[x][g.length-y-1]=g[y][x];g=q;}return g;}
function diagonal(g,h){const q=grid(24,24),a=h*Math.PI/4,c=Math.cos(a),s=Math.sin(a);for(let y=0;y<24;y++)for(let x=0;x<24;x++){const xx=Math.round((x-11.5)*c+(y-11.5)*s+g[0].length/2-.5),yy=Math.round(-(x-11.5)*s+(y-11.5)*c+g.length/2-.5);q[y][x]=g[yy]?.[xx]||0;}return q;}
// Trim only paired transparent margins: world centers and all visible pixels stay exact.
function crop(g){let tx=0,ty=0,w=g[0].length,h=g.length;while(tx+1<w/2&&g.every(r=>!r[tx]&&!r[w-1-tx]))tx++;while(ty+1<h/2&&g[ty].every(v=>!v)&&g[h-1-ty].every(v=>!v))ty++;return g.slice(ty,h-ty).map(r=>r.slice(tx,w-tx));}
function ship(length,beam,type){const w=beam+2,g=grid(w,length),m=w/2;
  const turret=(y,size=4,barrels=1,aft=false)=>{const left=m-size/2;rect(g,left,y,size,Math.max(2,size/2),3);rect(g,left+1,y+1,Math.max(1,size-2),1,1);for(let b=0;b<barrels;b++){const x=m-Math.floor(barrels/2)+b;rect(g,x,aft?y+Math.max(2,size/2):y-3,1,3,3);}};
  for(let y=0;y<length;y++){let b=Math.max(1,Math.min(beam/2,Math.floor(y/2)+1,length-y+1));if(type===1)b=Math.max(1,Math.min(beam/2,Math.floor(y*.65)+1,Math.floor((length-y)*.85)+1));if(type===5)b=Math.min(beam/2,y<3?beam/2-2:beam/2);if(type===3&&y>length-4)b=beam/2-1;if(type===2&&y>length-5)b=Math.max(2,beam/2-2);for(let x=m-b;x<m+b;x++)px(g,x,y,x===m-b||x===m+b-1?3:1);}
  if(type===6){rect(g,m-2,9,4,5,3);rect(g,m-3,9,6,2,3);rect(g,m-1,10,2,1,0);rect(g,m-1,14,2,3,0);rect(g,m-1,4,2,3,3);rect(g,m-2,19,4,2,3);return g;}
  if(type===4){rect(g,m-2,4,4,15,3);turret(4,2,1);rect(g,m-3,9,6,3,1);rect(g,m-2,9,4,2,3);rect(g,m-1,10,2,1,0);rect(g,m-1,13,2,3,0);turret(18,2,1,true);rect(g,m-2,7,4,1,2);return g;}
  if(type===3){rect(g,3,5,w-6,length-8,3);turret(5,4,2);turret(10,4,2);rect(g,m-3,13,6,4,1);rect(g,m-2,13,4,2,3);rect(g,m-1,14,2,1,0);rect(g,m-1,18,2,2,0);rect(g,m-1,21,2,2,0);rect(g,1,18,1,5,3);rect(g,w-2,18,1,5,3);turret(24,4,2,true);return g;}
  if(type===2){rect(g,2,6,w-4,length-10,3);rect(g,3,7,w-6,length-12,1);turret(6,6,2);turret(11,6,2);rect(g,m-5,15,10,6,3);rect(g,m-4,17,8,1,0);rect(g,m-2,21,4,5,0);rect(g,m-1,18,1,10,3);for(const x of [1,w-3]){rect(g,x,23,2,7,0);for(let y=23;y<30;y+=2)rect(g,x,y,2,1,3);}turret(30,6,2,true);return g;}
  if(type===1){for(let y=8;y<length-5;y++){const b=Math.min(6,Math.floor((length-y)*.7));rect(g,m-b,y,b*2,1,1);}turret(6,6,3);turret(13,6,3);rect(g,m-4,19,8,2,3);rect(g,m-5,21,10,4,3);rect(g,m-3,22,6,1,0);rect(g,m-2,27,4,5,0);rect(g,m-1,24,1,11,3);rect(g,m-4,28,9,1,3);for(const y of [25,32]){rect(g,2,y,3,2,3);rect(g,w-5,y,3,2,3);px(g,3,y,2);px(g,w-4,y,2);}turret(37,6,3,true);return g;}
  if(type===5){rect(g,2,3,w-4,length-6,3);rect(g,3,4,w-6,length-8,1);for(let y=6;y<length-5;y+=5)rect(g,m-2,y,1,3,3);for(let y=9;y<48;y++){const x=5+Math.floor((48-y)/6);px(g,x,y,3);}rect(g,7,6,1,15,3);rect(g,14,6,1,15,3);rect(g,w-5,20,4,13,3);rect(g,w-4,22,2,8,0);for(const y of [28,39]){rect(g,3,y,7,1,3);rect(g,6,y-2,1,5,3);}rect(g,4,47,6,5,3);rect(g,5,48,4,3,1);return g;}
  throw new Error("Unknown ship class");
}
function pack(g){const a=[];for(const row of g)for(let x=0;x<row.length;x+=4){let bits=0;for(let k=0;k<4;k++)bits|=(row[x+k]||0)<<(6-2*k);a.push(bits);}return a;}
let art='# CGA art, decoded once into DOS sprite memory.\n',descriptors=[],decodeEntries=[],spriteOffset=0;
function sprite(name,g){const packed=pack(g);art+=bytes('packed_'+name,packed)+'.equ '+name+','+spriteOffset+'\n';decodeEntries.push(' .word packed_'+name+','+packed.length);spriteOffset+=packed.length*2;}
const own=ship(24,8,6);for(let h=0;h<8;h++){const g=crop(diagonal(own,h)),name='player_art_'+h;sprite(name,g);descriptors.push(' .word '+name+'\n .byte '+g[0].length+','+g.length);}
art+='player_art_table:\n'+descriptors.join('\n')+'\n';
const collision=[];for(let h=0;h<8;h++)for(const row of diagonal(own,h)){const left=row.findIndex(v=>v!==0),right=row.findLastIndex(v=>v!==0);collision.push(left<0?255:left,right<0?0:right);}art+=bytes('player_hull_rows',collision);
const scope=grid(48,32);for(let y=1;y<31;y++)for(let x=9;x<40;x++){const r=Math.hypot(x-24,y-16);if(Math.abs(r-14)<.5||Math.abs(r-7)<.35||(x===24||y===16)&&((x+y)%3===0))px(scope,x,y,1);}art+=bytes('radar_background',pack(scope));
const sizes=[null,[44,16],[36,12],[28,10],[22,8],[56,24]];
descriptors=[];for(let rank=0;rank<6;rank++){const native=rank===0||rank===5,base=native?null:ship(...sizes[rank],rank);for(let d=0;d<4;d++){const name='enemy_art_'+rank+'_'+d;if(native){art+=name+': .byte '+d+'\n';descriptors.push(' .word '+name+'\n .byte 0,0');continue;}const g=crop(turn(base,d));sprite(name,g);descriptors.push(' .word '+name+'\n .byte '+g[0].length+','+g.length);}}
// Straight wings, a long fuselage, tailplane and propeller: a naval aircraft.
const aircraft=grid(24,24);rect(aircraft,11,4,2,15,3);rect(aircraft,10,7,4,8,1);rect(aircraft,4,10,16,3,3);rect(aircraft,5,12,14,1,1);rect(aircraft,8,17,8,2,3);rect(aircraft,11,18,2,2,3);rect(aircraft,9,3,6,1,1);rect(aircraft,11,7,2,3,2);
let aircraftDesc=[];for(let h=0;h<8;h++){const full=diagonal(aircraft,h),g=crop(full.slice(2,22).map(row=>row.slice(2,22)));sprite('plane_art_'+h,g);aircraftDesc.push(' .word plane_art_'+h+'\n .byte '+g[0].length+','+g.length);}
art+='plane_art_table:\n'+aircraftDesc.join('\n')+'\n';
if(spriteOffset>8192)throw Error('Sprite cache overflow');art+='sprite_decode_table:\n'+decodeEntries.join('\n')+'\n.equ SPRITE_DECODE_COUNT, '+decodeEntries.length+'\n';
const nativeBoss=buildBismarck(),nativeBytes=[];for(const row of nativeBoss)for(let x=0;x<256;x+=4)nativeBytes.push(row.slice(x,x+4).reduce((n,c)=>(n<<2)|c,0));art+=bytes('boss_native_art',rle(nativeBytes));
const carrierBytes=[];for(const row of buildCarrier())for(let x=0;x<128;x+=4)carrierBytes.push(row.slice(x,x+4).reduce((n,c)=>(n<<2)|c,0));art+=bytes('carrier_native_art',rle(carrierBytes));
art+='enemy_art_table:\n'+descriptors.join('\n')+'\n';
const tiles=[];
// Native 64px crag: broad crown, sheer shaded faces and fissures.
const peaks=Array.from({length:64},()=>Array(64).fill(-1));
for(let y=4;y<62;y++){
 const left=y<18?20-Math.floor((y-4)*.95):y<40?6-Math.floor((y-18)/9):6+Math.floor((y-40)*.45);
 const right=y<15?38+Math.floor((y-4)*1.65):y<43?58+((y*7)%3):59-Math.floor((y-43)*.75);
 for(let x=left;x<=right;x++){
  let c=y<19?3:x<31?3:2;
  if(y<19&&(x*5+y*3)%13<3)c=1;
  if(y>=19&&x<31&&(x+y*2)%11===0)c=1;
  if(y>=19&&x>=31&&(x-y*2)%9===0)c=0;
  if(x===left||x===right)c=3;
  px(peaks,x,y,c);
 }
}
for(let y=18;y<58;y++){px(peaks,30+Math.floor((y-18)/11),y,0);px(peaks,31+Math.floor((y-18)/11),y,3);}
for(const [sx,sy,len]of [[15,24,21],[44,20,24],[23,41,13],[51,37,13]])for(let y=sy;y<sy+len;y++)px(peaks,sx+Math.floor((y-sy)/8),y,0);
for(let x=14;x<53;x++)if(x%7!==0)px(peaks,x,18+Math.floor((x-14)/10),3);
for(let id=0;id<41;id++) {const g=grid(16,16);
 for(let y=0;y<16;y++)for(let x=0;x<16;x++){
  if(id<4){if(id===0&&y===5&&x>3&&x<7||id===2&&y===12&&x>10&&x<13)px(g,x,y,1);}
  else if(id<20){const edge=id-4;let sea=false;if(edge&1&&y<2+((x*7)%3))sea=true;if(edge&2&&x>13-((y*5)%3))sea=true;if(edge&4&&y>13-((x*3)%3))sea=true;if(edge&8&&x<2+((y*3)%3))sea=true;px(g,x,y,sea?((x+y)%3===0?3:0):((x*7+y*11)%17===0?3:(x*3+y)%13===0?0:1));}
  else if(id===20){const e=[6,5,3,2,2,1,2,1,2,2,3,2,3,4,5,6][y];if(x>=e&&x<16-e)px(g,x,y,x<9?3:1);}
  else if(id===21){if(y>7)px(g,x,y,1);if(y>8&&x>1&&x<14)px(g,x,y,(y===9||y===15||x===2||x===13)?3:(x+y)%4===0?0:3);if(x>6&&x<9&&y>1&&y<8)px(g,x,y,3);}
  else if(id===22){if(x>4&&x<11)px(g,x,y,x===5||x===10?1:y%5===0?0:3);}
  else if(id===23){if((x+y*2)%7<2)px(g,x,y,1);}
  else if(id===24){if((x*3+y*5)%11<4)px(g,x,y,(x+y)%3?1:3);}
  else {const q=id-25,sx=(q&3)*16+x,sy=(q>>2)*16+y;px(g,x,y,peaks[sy][sx]>=0?peaks[sy][sx]:((x*3+y)%17===0?3:1));}
 }
 const a=[];for(const row of g)for(let x=0;x<16;x+=4)a.push(row.slice(x,x+4).reduce((a,b)=>(a<<2)|b,0));tiles.push(a);art+=bytes('terrain_'+id,a);
}
art+='terrain_ptrs:\n .word '+tiles.map((_,i)=>'terrain_'+i).join(',')+'\n';
fs.writeFileSync('src/campaign-art.inc',art);
let small='';
for(const [kind,rows]of [['rocket',[0x18,0x18,0x3c,0x3c,0x7e,0x18,0x24,0x18]],['plane',[0x18,0x18,0x18,0xff,0x7e,0x18,0x3c,0x24]],['shell',[0,0,0x18,0x18,0x18,0,0,0]],['torpedo',[0x18,0x18,0x18,0x18,0,0x24,0,0x42]]]){
 const base=rows.map(v=>Array.from({length:8},(_,x)=>(v>>(7-x))&1));
 for(let h=0;h<8;h++){const a=h*Math.PI/4,c=Math.cos(a),s=Math.sin(a),out=[];for(let y=0;y<8;y++){let v=0;for(let x=0;x<8;x++){const xx=Math.round((x-3.5)*c+(y-3.5)*s+3.5),yy=Math.round(-(x-3.5)*s+(y-3.5)*c+3.5);v=(v<<1)|(base[yy]?.[xx]||0);}out.push(v);}small+=bytes(kind+'_gfx_'+h,out);}small+=kind+'_gfx_table: .word '+Array.from({length:8},(_,h)=>kind+'_gfx_'+h).join(',')+'\n';
}
fs.appendFileSync('src/campaign-art.inc',small);

const W=48,H=32,worlds=[],fields=[];
const goals=[[12,12],[3,12],[20,12],[12,7]],dirs=[[0,-1],[1,0],[0,1],[-1,0]];
for(let variant=0;variant<3;variant++){
 const raw=Array.from({length:H},()=>Array(W).fill(0));
 for(let y=0;y<H;y++)for(let x=0;x<W;x++){
  const xx=x*16+8,yy=y*16+8;let land=x<1||x>=47||y===31;
  const islands=[[192+variant*16,160,48,48],[544-variant*16,192,64,48],[240-variant*16,304,48,48],[560+variant*16,368,48,48],[80,448,32,24]];
  for(const [cx,cy,rx,ry]of islands)if(((xx-cx)/rx)**2+((yy-cy)/ry)**2<1+((x*7+y*3)%5)*.035)land=true;
  if(land)raw[y][x]=4;
 }
 const clear=(x,y,r=24)=>{if(x-r<16||x+r>=752||y-r<0||y+r>=496)return false;for(let yy=(y-r)>>4;yy<=(y+r)>>4;yy++)for(let xx=(x-r)>>4;xx<=(x+r)>>4;xx++)if(raw[yy]?.[xx])return false;return true;};
 for(const goal of goals){const dist=Array(384).fill(-1),flow=Array(384).fill(4),q=[goal[1]*24+goal[0]];dist[q[0]]=0;flow[q[0]]=5;
  for(let at=0;at<q.length;at++){const i=q[at],x=i%24,y=i/24|0;for(let d=0;d<4;d++){const [dx,dy]=dirs[d],nx=x+dx,ny=y+dy,j=ny*24+nx;if(nx<0||nx>=24||ny<0||ny>=16||dist[j]!==-1||!clear(nx*32+16,ny*32+16))continue;dist[j]=dist[i]+1;flow[j]=(d+2)&3;q.push(j);}}
  for(const sx of [112,400,656])if(dist[24+(sx>>5)]<0)throw new Error('Disconnected approach');fields.push(flow);
 }
 const map=raw.map((row,y)=>row.map((v,x)=>{if(!v)return(x*3+y*7+variant)&3;let edge=0;if(!raw[y-1]?.[x])edge|=1;if(!raw[y]?.[x+1])edge|=2;if(!raw[y+1]?.[x])edge|=4;if(!raw[y]?.[x-1])edge|=8;return 4+edge;}));
 for(const [cx,cy]of [[192+variant*16,160],[544-variant*16,192],[240-variant*16,304],[560+variant*16,368]]){const x=(cx>>4)-2,y=(cy>>4)-2;for(let dy=0;dy<4;dy++)for(let dx=0;dx<4;dx++){if(map[y+dy][x+dx]!==4)throw Error('Mountain must stay inside existing land');map[y+dy][x+dx]=25+dy*4+dx;}}
 for(let y=29;y<=30;y++){map[y][23]=22;map[y][26]=22;}map[30][25]=21;
 for(const[x,y]of[[18,10],[29,16],[9,22]])if(map[y][x]<4)map[y][x]=24;
 worlds.push(map.flat());
}
let data='';worlds.forEach((m,i)=>data+=bytes('world_map_'+i,m));fields.forEach((f,i)=>data+=bytes('flow_'+i,Array.from({length:192},(_,j)=>(f[j*2]<<4)|f[j*2+1])));
for(let v=0;v<3;v++){const f=fields[v*4],edges=Array.from({length:384},(_,p)=>{const x=p%24,y=p/24|0;let mask=0;for(let d=0;d<4;d++){const nx=x+dirs[d][0],ny=y+dirs[d][1];if(nx>=0&&nx<24&&ny>=0&&ny<16&&f[ny*24+nx]!==4)mask|=1<<d;}return mask;});data+=bytes('nav_edges_'+v,edges);}data+='nav_edge_ptrs: .word nav_edges_0,nav_edges_1,nav_edges_2\n';
data+='world_map_ptrs: .word world_map_0,world_map_1,world_map_2\nflow_map_ptrs: .word '+fields.map((_,i)=>'flow_'+i).join(',')+'\n';
fs.writeFileSync('src/campaign-maps.inc',data);
console.log('Generated 768x512 archipelago variants, clearance routes, eight player headings and six differently sized ship classes.');
