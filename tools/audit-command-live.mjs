import fs from 'node:fs';
const b=fs.readFileSync('build/command-live/REAL.TRK');
if(b.length%24)throw Error('Truncated live trace');
let contacts=0,shots=0,keys=0,firstContact=null,spawned=0,maxTick=0,maxClock=0,attempts=0,makes=0;
let endedSeen=false,restarted=false;
for(let p=0;p<b.length;p+=24){const tick=b.readUInt16LE(p);maxTick=Math.max(maxTick,tick);maxClock=Math.max(maxClock,b.readUInt16LE(p+2));spawned=Math.max(spawned,b[p+4]);if(b[p+6]===31)shots++;if(b[p+12]||b[p+13])keys++;const n=[14,15,16,17].filter(i=>b[p+i]>0).length;contacts=Math.max(contacts,n);if(n&&firstContact===null)firstContact=tick;attempts=Math.max(attempts,b.readUInt16LE(p+20));makes=Math.max(makes,b.readUInt16LE(p+22));}
for(let p=0;p<b.length;p+=24){if(b[p+7]===2&&b[p+19]===0)endedSeen=true;if(endedSeen&&b[p+7]===0&&b[p+19]===36&&b[p+6]>0)restarted=true;}
const result={cycles:Number(process.argv[2]),records:b.length/24,maxTick,maxClock,spawned,contacts,firstContactTick:firstContact,acceptedShots:shots,keyFrames:keys,physicalFirePresses:makes,fireOrders:attempts,endedScenario:process.argv[3]==='1',endedSeen,restarted};
result.rawDeliveredMakes=Math.max(...Array.from({length:b.length/24},(_,i)=>b[i*24+18]));
console.log(JSON.stringify(result));fs.writeFileSync('build/command-live/result.json',JSON.stringify(result,null,2));
if(maxTick<100||maxClock<200||spawned<2||contacts===0||shots<2||makes!==5||attempts!==makes)throw Error('Real timer/input gameplay lost a physical fire press');
if(process.argv[3]==='1'&&(!endedSeen||!restarted))throw Error('Fire press did not recover from ended battle');
