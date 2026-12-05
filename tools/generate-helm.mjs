import fs from 'node:fs';
const bytes=(name,a)=>name+':\n'+Array.from({length:Math.ceil(a.length/16)},(_,i)=>' .byte '+a.slice(i*16,i*16+16).join(',')).join('\n')+'\n';
let s='# 64 bearing gun vectors and five-pixel rotating barrel.\n';
for(const axis of ['x','y'])s+='gun_'+axis+': .word '+Array.from({length:64},(_,i)=>Math.round(32*(axis==='x'?Math.sin(i*Math.PI/32):-Math.cos(i*Math.PI/32)))).join(',')+'\n';
s+=bytes('angle_octant',Array.from({length:65},(_,i)=>Math.round(Math.atan(i/64)*32/Math.PI)));
const points=[];for(let a=0;a<64;a++)for(let r=1;r<=5;r++)points.push(Math.round(r*Math.sin(a*Math.PI/32))&255,Math.round(-r*Math.cos(a*Math.PI/32))&255);
s+=bytes('gun_points',points);fs.writeFileSync('src/helm-data.inc',s);
