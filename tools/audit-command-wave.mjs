import fs from 'node:fs';
import path from 'node:path';
const root=process.argv[2],b=fs.readFileSync(path.join(root,'WAVE.TRK')),map=JSON.parse(fs.readFileSync('build/command-map.json'));
const stride=140,enemySize=32,tactics=process.argv[3]==='tactics';
if(b.length%stride)throw Error('Incomplete wave trace');
let maxStuck=0,minSeparation=Infinity,minPlayerGap=Infinity,terrainChecks=0,moves=0,maxLive=0;
const generations=new Set(),ranks=new Set(),roles=new Set(),phases=new Set(),firingRanges=[1024,1296,1600,1936];let shots=0,withdrawMoves=0,attackMoves=0,regroups=0;
for(let at=0;at<b.length;at+=stride){const bb=b.readUInt16LE(at),live=[];for(let i=0;i<4;i++){const p=at+12+i*enemySize;if(!b[p])continue;const x=b.readUInt16LE(p+2),y=b.readUInt16LE(p+4),gen=b[p+22],hp=b[p+21],phase=b[p+24];live.push([x,y]);generations.add(i+':'+gen);ranks.add(6-hp);roles.add(b[p+25]);phases.add(phase);maxStuck=Math.max(maxStuck,b.readUInt16LE(p+12));
if(hp<2||hp>5||b[p+1]>hp||b[p+20]!==hp-1)throw Error('Invalid rank health/speed');
if(b.readUInt16LE(p+30)>firingRanges[hp-2])throw Error('Enemy fired beyond its weapon range');
if(at>=stride&&b[p-stride]&&b[p-stride+22]===gen){shots+=b.readUInt16LE(p+28)-b.readUInt16LE(p-stride+28);if(y>b.readUInt16LE(p-stride+4)&&phase===2)withdrawMoves++;if(y<b.readUInt16LE(p-stride+4)&&phase===0)attackMoves++;if(phase===3&&b[p-stride+24]!==3)regroups++;}
if(x-14<16||x+14>751||y-14<0||y+14>495)throw Error('Hull outside navigable world');
for(let yy=(y-14)>>4;yy<=(y+14)>>4;yy++)for(let xx=(x-14)>>4;xx<=(x+14)>>4;xx++){terrainChecks++;if(map[yy*48+xx]>=4)throw Error('Full enemy hull intersects terrain at tick '+b.readUInt16LE(at+2));}
const gap=Math.max(Math.abs(x-bb)-142,Math.abs(y+48)-42);minPlayerGap=Math.min(minPlayerGap,gap);if(gap<0)throw Error('Enemy hull overlaps Bismarck');
if(at>=stride&&b[p-stride]&&b[p-stride+22]===gen&&(x!==b.readUInt16LE(p-stride+2)||y!==b.readUInt16LE(p-stride+4)))moves++;
}maxLive=Math.max(maxLive,live.length);for(let i=0;i<live.length;i++)for(let j=i+1;j<live.length;j++){const d=Math.max(Math.abs(live[i][0]-live[j][0]),Math.abs(live[i][1]-live[j][1]));minSeparation=Math.min(minSeparation,d);if(d<28)throw Error('Enemy hulls overlap');}}
const r=fs.readFileSync(path.join(root,'WAVE.BIN'));if(!tactics&&(r[2]!==r[7]||r[3]===0||r[4]!==1||r[5]!==r[7]))throw Error('Complete battle not won');if(maxStuck>=180)throw Error('Enemy stalled for ten seconds');
if(tactics&&(shots<6||withdrawMoves<100||attackMoves<100||regroups<2||phases.size!==4||roles.size<2))throw Error('No sustained attack / withdraw / regroup tactics');
const playerOrders=r.length>=14?{guns:r.readUInt16LE(8),mortar:r.readUInt16LE(10),missile:r.readUInt16LE(12)}:null;
const result={level:r[6],goal:r[7],steps:b.length/stride,sunk:r[2],hull:r[3],victory:r[4]===1,tactics,ranks:[...ranks].sort(),roles:[...roles].sort(),phases:[...phases].sort(),shots,withdrawMoves,attackMoves,regroups,playerOrders,spawnGenerations:generations.size,maxLive,terrainChecks,minEnemySeparation:Number.isFinite(minSeparation)?minSeparation:null,minPlayerHullGap:minPlayerGap,maxConsecutiveStuck:maxStuck,movementSteps:moves};
fs.writeFileSync(path.join(root,'wave-audit.json'),JSON.stringify(result,null,2));console.log(JSON.stringify(result));
