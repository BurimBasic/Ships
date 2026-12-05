// Native 128x40 carrier: continuous flight deck, starboard island, clear bow.
export function buildCarrier(){
 const g=Array.from({length:40},()=>Array(128).fill(0));
 const p=(x,y,c)=>{if(g[y]?.[x]!==undefined)g[y][x]=c;};
 const r=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 for(let x=0;x<128;x++){
  const edge=x<8?7-Math.floor(x/2):x>119?Math.floor((x-120)/2)+3:3;
  for(let y=edge;y<37-edge/3;y++)p(x,y,y===edge||y===Math.ceil(36-edge/3)?3:1);
 }
 // Deck edge, landing strip, arrestor wires and two forward catapult tracks.
 r(12,6,105,1,3);r(11,31,108,1,3);
 for(let x=10;x<110;x+=9)r(x,19,5,1,3);
 for(const x of [17,23,29,35])r(x,10,1,18,3);
 for(const y of [12,24]){r(83,y,37,1,3);r(83,y+2,37,1,3);r(117,y-1,2,5,3);}
 // Elevator outlines and the separate starboard island below the flight deck.
 for(const x of [43,96]){r(x,26,10,5,3);r(x+1,27,8,3,1);}
 r(62,29,24,9,3);r(65,31,18,5,1);r(70,30,12,2,3);
 r(79,32,5,4,0);r(66,34,8,2,0);r(73,32,1,8,3);r(68,37,12,1,3);
 // Parked aircraft are small winged silhouettes rather than landing marks.
 const plane=(x,y)=>{r(x-4,y,9,1,3);r(x,y-3,1,7,3);r(x-2,y+2,5,1,3);};
 for(const [x,y]of [[48,9],[62,9],[77,9],[47,25]])plane(x,y);
 for(const x of [6,120]){r(x,29,4,4,3);p(x+1,30,0);}
 r(6,13,2,11,3);r(122,14,2,10,3);
 return g;
}
