// Night Shift geometry pass. All positions in UE centimetres. 
const fs=require('fs'),path=require('path'),src=process.argv[2],dest=process.argv[3]
const {sin,cos,PI,abs,sqrt,pow,exp,min,max,hypot}=Math,TAU=2*PI
let seed=38591, rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
const clamp=x=>max(0,min(1,x)),add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i]),mul=(a,k)=>a.map(v=>v*k),unit=a=>mul(a,1/(hypot(...a)||1)),cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const out=Buffer.alloc(88000000)
let o=0,bone=0
function I(n){o=out.writeInt32LE(n,o)}
function F(n){if(!Number.isFinite(n))throw Error('invalid coordinate');o=out.writeFloatLE(n,o)}
function C(col){for(let b of [16,8,0])out[o++]=(col>>>b)&255;out[o++]=255}
function save(name){I(0);fs.writeFileSync(path.join(dest,name+'.bin'),out.subarray(0,o));console.log(name,o);o=0;bone=0}
function mesh(l,col,v,idx){I(1);I(l);I(bone);C(col);I(v.length);for(let row of v)row.forEach(F);I(idx.length);idx.forEach(I)}
function read(name,change){
 let b=fs.readFileSync(path.join(src,name+'.bin')),p=0
 const i=()=>{p+=4;return b.readInt32LE(p-4)},f=()=>{p+=4;return b.readFloatLE(p-4)}
 for(;;){
  let start=p,op=i();if(!op)break
  if(op===1){
   let l=i();bone=i();let c=(b[p]<<16)+(b[p+1]<<8)+b[p+2];p+=4
   let n=i(),v=[],idx=[]
   for(let a=0;a<n;a++)v.push([f(),f(),f(),f(),f(),f(),f(),f()])
   let count=i();for(let a=0;a<count;a++)idx.push(i())
   let opt=change(l,c,v,idx);if(opt)mesh(...opt)
   continue
  }
  if(op==2)p+=32;else if(op==3)p+=24;else if(op==4){p+=20;let len=i(),label=b.toString("utf8",p,p+len);p+=len}else if(op==5)p+=16;else throw Error(op)
  o+=b.copy(out,o,start,p)
 }
 bone=0
}

function prop(name,x,y,z,deg=0,k=1,solid){
 let b=fs.readFileSync(path.join(__dirname,name+'.dat')),a=deg*PI/180,c=cos(a),s=sin(a)
 for(let j=0;j<b.readInt32LE(16);j++){
  let r=20+j*32
  for(let i=0;i<2;i++,r+=12){
   let u=b.readFloatLE(r),v=b.readFloatLE(r+4),w=b.readFloatLE(r+8)
   b.writeFloatLE((u*c-v*s)*(i?1:k)+(i?0:x),r)
   b.writeFloatLE((u*s+v*c)*(i?1:k)+(i?0:y),r+4)
   if(!i)b.writeFloatLE(z+w*k,r+8)
  }
 }
 o+=b.copy(out,o)
 if(solid){I(2);[x,y,z+solid[2]*k/2,...mul(solid,k),deg].forEach(F);I(0)}
}
for(let j=0;j<5;j++){
 read('Dead'+j,(l,c,v,t)=>bone==2&&l==7||bone==6||bone==10?null:[l,c,v,t])
 let head=fs.readFileSync(path.join(__dirname,'skull'+j+'.dat'))
 o+=head.copy(out,o)
 for(let i of [6,10])prop('arm'+i,0,(i==6?-22:22)*(j==4?.23:j%2?-.11:0),0)
 save('Dead'+j)
}
for(let j=0;j<6;j++){
 read('Hand'+j,(l,c,v,t)=>{
  if(l==8){
   l=v[0][6]>.5&&v[0][7]<.5&&rand()<.14?17:16
   for(let p of v){p[6]=(p[6]*2)%1;p[7]=(p[7]*2)%1}
  }
  return [l,c,v,t]
 })
 save('Hand'+j)
}
for(let j=0;j<4;j++){
 read('Map'+j,(l,c,v,t)=>{
  if(j<2&&(l==13||l==12)&&v.every(p=>abs(p[2])<9&&abs(p[5])>.9)){
   l=15;for(let p of v){p[6]=p[0]/245;p[7]=p[1]/245}
  }
  return [l,c,v,t]
 })
 let crate=(x,y,z,a)=>prop('old_military_crate',x,y,z,a,1,[78,43,24])
 let tire=(x,y,a)=>prop('old_tyre',x,y,0,a)
 let stack=(x,y,n,a)=>{for(let i=0;i<n;i++)crate(x,y,24*i,a+rand()*9)}
 stack(-275,306,2,10+j*18)
 stack(-425-j*55,-262,3,-29+j*17)
 stack(565,260+j*25,2,74)
 if(j<2){
  for(let d of [-1,1]){
   prop('coast_land_rocks_02',d*1210,-1610,-17,90,0.56)
   prop('dead_tree_trunk_02',d*690,1490,-13,d*25,.76)
   prop('concrete_road_barrier',d*(221+155*j),d*514,0,-20+d*15,1,[151,49,81])
   tire(313*d,433*d,54);tire(370*d,421*d,22)
  }
  tire(-333,-257,-28)
 }else if(j==2){stack(914,-322,3,5);stack(-875,320,2,0)}
 else stack(955,-521,3,45)
 save('Map'+j)
}
