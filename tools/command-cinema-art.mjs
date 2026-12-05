export function turretAssets(bytes,rle){
 let out='',names=[];
 for(let recoil=0;recoil<2;recoil++)for(let d=0;d<8;d++){
  const name=`command_turret_${recoil}_${d}`,a=d*Math.PI/4,dx=Math.sin(a),dy=-Math.cos(a),g=[],m=[];
  for(let y=0;y<48;y++){const colors=[],masks=[];for(let x=0;x<36;x++){
   const xx=x-16,yy=y-24,u=Math.round(xx*dx+yy*dy),v=Math.round(-xx*dy+yy*dx);
   const body=u>=-7&&u<=7&&Math.abs(v)<=7&&!(Math.abs(u)>5&&Math.abs(v)>5);
   const barrel=u>=6&&u<=17-recoil*4&&Math.abs(v)>=2&&Math.abs(v)<=3;
   let c=0;if(body)c=Math.abs(u)>=5||Math.abs(v)>=5?3:1;if(body&&u===-3&&Math.abs(v)<3)c=0;if(barrel)c=3;
   colors.push(c);masks.push(body||barrel?0:3);
  }const pack=row=>Array.from({length:9},(_,i)=>row.slice(i*4,i*4+4).reduce((a,b)=>(a<<2)|b,0));g.push(...pack(colors),...pack(masks));}
  names.push(name);out+=bytes(name,rle(g));
 }
 out+='command_turret_ptrs: .word '+names.join(',')+'\n';
 out+='command_cinema_dx: .word 0,1,1,1,0,-1,-1,-1\ncommand_cinema_dy: .word -1,-1,0,1,1,1,0,-1\n';
 out+='command_muzzle_dx: .word '+Array.from({length:8},(_,i)=>Math.round(Math.sin(i*Math.PI/4)*17)).join(',')+'\ncommand_muzzle_dy: .word '+Array.from({length:8},(_,i)=>Math.round(-Math.cos(i*Math.PI/4)*17)).join(',')+'\n';
 return out;
}
