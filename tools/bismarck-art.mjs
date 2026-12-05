// Native 256x56 CGA drawing. No bitmap scaling.
export function buildBismarck({mainGuns=true}={}){
 const w=256,h=56,g=Array.from({length:h},()=>Array(w).fill(0));
 const p=(x,y,c)=>{if(g[y]?.[x]!==undefined)g[y][x]=c;};
 const r=(x,y,w,h,c)=>{for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)p(i,j,c);};
 for(let x=0;x<w;x++){
   const half=Math.min(22,x<25?8+Math.floor(x*.57):x>207?Math.max(1,Math.floor((256-x)*.46)):22);
   for(let y=28-half;y<28+half;y++)p(x,y,y===28-half||y===27+half?3:1);
 }
 // Planked decks, armor breaks and a raised forecastle.
 for(const y of [10,14,41,45])for(let x=27;x<222;x++)if(g[y][x]&&x%11<7)p(x,y,3);
 for(const x of [25,225])for(let y=18;y<38;y++)if(g[y][x])p(x,y,3);
 for(const [x,y,ww,hh]of [[94,18,61,20],[102,15,48,26]]){r(x,y,ww,hh,3);r(x+1,y+1,ww-2,hh-2,1);}
 // Fore bridge: separate platforms, bridge windows and an open lattice mast.
 r(140,17,16,22,3);r(138,21,20,4,3);r(143,18,10,3,1);
 for(let x=141;x<156;x+=3)p(x,23,0);
 r(145,25,9,10,1);r(147,28,5,4,3);
 r(147,3,1,48,3);r(140,8,15,1,3);r(143,12,9,1,3);
 p(146,5,3);p(148,5,3);r(146,0,3,2,3);
 // One unmistakable funnel, with a dark mouth and fine grill lines.
 r(116,20,14,16,3);r(118,22,10,12,0);r(120,24,6,8,1);
 for(const x of [120,123,126])r(x,23,1,10,3);
 // Aft director and mast, boats, secondary twin mounts and AA tubs.
 r(97,21,11,14,3);r(99,23,7,10,1);r(101,8,1,42,3);r(96,13,11,1,3);
 for(const x of [93,111,134,156])for(const y of [5,45]){
   r(x,y,8,6,3);r(x+2,y+2,4,2,1);
   r(x+2,y===5?1:51,1,4,3);r(x+5,y===5?1:51,1,4,3);
 }
 for(const x of [99,111,132])for(const y of [12,40]){r(x,y,9,4,3);r(x+2,y+1,5,2,1);}
 for(const x of [34,62,187,220])for(const y of [15,39]){r(x,y,4,3,3);p(x+1,y+1,0);}
 // Anton/Bruno forward, Caesar/Dora aft: native chamfered turrets and twin barrels.
 if(mainGuns)for(const [cx,aft]of [[44,true],[81,true],[174,false],[211,false]]){
   for(let y=-7;y<=7;y++)for(let x=-9;x<=9;x++){
     if(Math.abs(x)>7&&Math.abs(y)>5)continue;
     p(cx+x,28+y,Math.abs(x)>6||Math.abs(y)>4?3:1);
   }
   r(cx-4,25,8,6,3);r(cx-2,26,4,4,1);
   for(const by of [23,32]){r(aft?cx-25:cx+7,by,18,2,3);p(aft?cx-25:cx+24,by+1,0);}
   for(const y of [22,34])r(cx-5,y,10,1,0);
 }
 // Anchor chains, fore anchor fittings, stern capstan and deck hatches.
 for(let x=232;x<247;x++){p(x,23-Math.floor((x-232)/6),3);p(x,33+Math.floor((x-232)/6),3);}
 r(229,25,4,6,3);r(232,27,8,2,3);r(11,25,5,6,3);p(13,27,0);
 for(const x of [29,59,194,239]){r(x,26,3,4,3);p(x+1,27,1);}
 return g;
}
