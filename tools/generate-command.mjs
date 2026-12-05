import fs from 'node:fs';
import {buildBismarck} from './bismarck-art.mjs';
import {turretAssets} from './command-cinema-art.mjs';
const asm=fs.readFileSync('src/campaign-maps.inc','utf8').replaceAll('\r\n','\n');
const raw=asm.match(/world_map_0:\n([\s\S]*?)(?=world_map_1:)/)[1];
const map=[...raw.matchAll(/\.byte ([^\n]+)/g)].flatMap(m=>m[1].split(',').map(Number));
if(map.length!==1536)throw Error('Map size');
const bytes=(name,a)=>name+':\n'+Array.from({length:Math.ceil(a.length/16)},(_,i)=>' .byte '+a.slice(i*16,i*16+16).join(',')).join('\n')+'\n';
function rle(a){const out=[];let p=0;while(p<a.length){let n=1;while(p+n<a.length&&a[p+n]===a[p]&&n<127)n++;if(n>=3){out.push(128+n,a[p]);p+=n;continue;}const s=p;p+=n;while(p<a.length&&p-s<127){let k=1;while(p+k<a.length&&a[p+k]===a[p]&&k<3)k++;if(k>=3)break;p++;}out.push(p-s,...a.slice(s,p));}return out;}
const bg=Array(16384).fill(0),put=(x,y,c)=>{if(x<0||x>=320||y<0||y>=200)return;const p=(y>>1)*80+(y&1)*8192+(x>>2),s=6-2*(x&3);bg[p]=(bg[p]&~(3<<s))|(c<<s);};
// A printed chart: pale paper, ink coastlines and hatched mountain contours.
for(let y=0;y<80;y++)for(let x=0;x<144;x++){const tx=Math.floor(x/3),ty=Math.floor(y*32/80),tile=map[ty*48+tx];let c=3;if(tile>=4){const coast=[[1,0],[-1,0],[0,1],[0,-1]].some(([dx,dy])=>(map[(ty+dy)*48+tx+dx]??4)<4);if(coast&&(x%3===0||y%5===0))c=0;else if(tile>=25&&(x+y)%4===0)c=0;else if(tile>=4&&(x+y)%9===0)c=1;}put(x+8,y+88,c);}
for(let x=0;x<144;x++)for(let y=0;y<80;y++)if(((x%12===0||x===143)&&y%2===0)||((y%10===0||y===79)&&x%2===0))put(8+x,88+y,1);
// Offset radar plot: identical A-L / 1-8 coordinates, CRT grid and range arcs.
for(let x=0;x<144;x++)for(let y=0;y<80;y++)if(x%12===0||x===143||y%10===0||y===79)put(168+x,88+y,1);
const boss=buildBismarck({mainGuns:false});for(let y=0;y<56;y++)for(let x=0;x<256;x++)put(x+32,y+8,boss[y][x]);
const pack=g=>g.flatMap(row=>Array.from({length:row.length/4},(_,i)=>row.slice(i*4,i*4+4).reduce((a,b)=>(a<<2)|b,0)));
const clear=(x,y)=>{if(x-14<16||x+14>=752||y-14<0||y+14>=496)return false;for(let yy=(y-14)>>4;yy<=(y+14)>>4;yy++)for(let xx=(x-14)>>4;xx<=(x+14)>>4;xx++)if(map[yy*48+xx]>=4)return false;return true;};
const dirs=[[0,-1],[1,0],[0,1],[-1,0]],goals=[[3,3],[9,3],[15,3],[20,3]],spawns=[[112,400],[304,464],[496,464],[656,464]],flows=[];
for(let i=0;i<8;i++){const lane=i%4,[gx,gy]=i<4?goals[lane]:spawns[lane].map(v=>v>>5),q=[gy*24+gx],dist=Array(384).fill(-1),f=Array(384).fill(4);dist[q[0]]=0;f[q[0]]=5;for(let at=0;at<q.length;at++){const p=q[at],x=p%24,y=p/24|0;for(let d=0;d<4;d++){const nx=x+dirs[d][0],ny=y+dirs[d][1],j=ny*24+nx;if(nx<0||nx>=24||ny<0||ny>=16||dist[j]>=0||!clear(nx*32+16,ny*32+16))continue;dist[j]=dist[p]+1;f[j]=(d+2)&3;q.push(j);}}const [sx,sy]=spawns[lane];if(!clear(sx,sy)||dist[(sy>>5)*24+(sx>>5)]<0)throw Error('Disconnected lane '+i);if(i<4&&!clear(gx*32+48,gy*32+16))throw Error('Patrol hull blocked');flows.push(f);}
let out='# Standalone Bismarck command assets; all embedded.\n'+bytes('command_background',rle(bg))+bytes('command_boss_e',rle(pack(boss)))+bytes('command_boss_w',rle(pack(boss.map(r=>[...r].reverse()))))+bytes('command_map',map);
out+=bytes('command_scope_rows',rle(Array.from({length:80},(_,y)=>bg.slice(((y+88)>>1)*80+((y+88)&1)*8192+42,((y+88)>>1)*80+((y+88)&1)*8192+78)).flat()));
out+=bytes('command_paper_rows',rle(Array.from({length:80},(_,y)=>bg.slice(((y+88)>>1)*80+((y+88)&1)*8192+2,((y+88)>>1)*80+((y+88)&1)*8192+38)).flat()));
// Signed word offsets keep the ten-cell mortar arc from wrapping at 128px.
out+='command_reach_points:\n'+[256,640,384,0,320,128].map(r=>' .word '+Array.from({length:64},(_,i)=>[Math.round(Math.sin(i*Math.PI/32)*r*3/16),Math.round(-Math.cos(i*Math.PI/32)*r*5/32)]).flat().join(',')).join('\n')+'\n';
flows.forEach((f,i)=>out+=bytes('command_flow_'+i,f));out+='command_flow_ptrs: .word '+flows.map((_,i)=>'command_flow_'+i).join(',')+'\n';
out+='command_goal_x: .word 112,304,496,656\ncommand_spawn_x: .word 112,304,496,656\ncommand_spawn_y: .word 400,464,464,464\n';
const lut=fs.readFileSync('src/helm-data.inc','utf8').replaceAll('\r\n','\n').split('gun_points:')[0];out+=lut;
out+='command_radar_dx: .word '+Array.from({length:64},(_,i)=>Math.round(Math.sin(i*Math.PI/32)*8)).join(',')+'\ncommand_radar_dy: .word '+Array.from({length:64},(_,i)=>Math.round(-Math.cos(i*Math.PI/32)*20/3)).join(',')+'\n';
out+=bytes('command_sector_arcs',[128,256,384,512].flatMap(r=>Array.from({length:64},(_,i)=>[Math.round(Math.sin(i*Math.PI/32)*r*3/16)&255,Math.round(-Math.cos(i*Math.PI/32)*r*5/32)&255]).flat()));
out+=bytes('command_scope_halfwidth',Array.from({length:73},(_,y)=>Math.floor(48*Math.sqrt(Math.max(0,1-((y-36)/36)**2)))));
out+=turretAssets(bytes,rle);
const rotate=shape=>Array.from({length:5},(_,y)=>Array.from({length:5},(_,x)=>(shape[4-x]>>(4-y))&1).reduce((a,v)=>(a<<1)|v,0));
const echoPixels=[];
// Four independently drawn silhouettes: fast boat, destroyer, cruiser, flagship.
for(const north of [[4,4,14,4,10],[4,14,14,14,10],[4,14,31,21,14],[14,31,21,31,14]]){
 let shape=north;
 for(let dir=0;dir<4;dir++,shape=rotate(shape))for(let phase=0;phase<4;phase++)for(let y=0;y<5;y++){
 const colors=[0,0],masks=[255,255];for(let x=0;x<5;x++)if(shape[y]&(16>>x)){const pixel=x+phase,b=pixel>>2,s=6-2*(pixel&3);colors[b]|=3<<s;masks[b]&=~(3<<s);}echoPixels.push(...colors,...masks);
 }
}
out+=bytes('command_echo_sprites',echoPixels);
fs.writeFileSync('src/command-data.inc',out);fs.writeFileSync('build/command-map.json',JSON.stringify(map));console.log('Command background, native Bismarck and four full-hull routes generated');
