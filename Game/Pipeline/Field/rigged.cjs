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
function joint(id,p){I(5);I(id);p.forEach(F)}
function uv(q,u,v){return [(.013+clamp(u)*.974+(q%2))*.5,(.013+clamp(v)*.974+(q>>1))*.5]}
function grid(l,q,c,m,n,fn){
 let points=[],indices=[]
 for(let j=0;j<=n;j++)for(let i=0;i<=m;i++){
  let u=i/m,v=j/n,[p,s=u,t=v]=fn(u,v),eps=.0002
  let du=sub(fn(u+eps,v)[0],fn(u-eps,v)[0]),dv=sub(fn(u,v+eps)[0],fn(u,v-eps)[0])
  let N=unit(cross(du,dv));if(!hypot(...N))N=[0,0,v>.5?-1:1]
  points.push([...p,...N,...uv(q,s,t)])
  let a=j*(m+1)+i;if(i&&j)indices.push(a-m-2,a-1,a,a-m-2,a,a-m-1)
 }
 mesh(l,c,points,indices)
}
function quad(points,l,q,col=0xffffff,tex=[[0,0],[1,0],[1,1],[0,1]]){
 let N=unit(cross(sub(points[1],points[0]),sub(points[2],points[0])))
 mesh(l,col,points.map((p,j)=>[...p,...N,...uv(q,...tex[j])]),[0,1,2,0,2,3])
}
function box(p,size,l,q,col=0xffffff){
 let [x,y,z]=p,[a,b,c]=size.map(x=>x/2)
 let v=[];for(let i=0;i<8;i++)v.push([x+(i&1?a:-a),y+(i&2?b:-b),z+(i&4?c:-c)])
 for(let ids of [[4,6,2,0],[7,5,1,3],[5,4,0,1],[6,7,3,2],[4,5,7,6],[2,3,1,0]])quad(ids.map(i=>v[i]),l,q,col)
}
function tube(a,b,r,l=0,q=0,c=0x18191a,m=8,end=r){
 let dir=unit(sub(b,a)),d=unit(cross(dir,abs(dir[2])>.95?[0,1,0]:[0,0,1])),e=cross(dir,d)
 grid(l,q,c,m,1,(u,v)=>[add(add(a,mul(sub(b,a),v)),mul(add(mul(d,cos(TAU*u)),mul(e,sin(TAU*u))),r+(end-r)*v))])
}
function oval(p,s,l,q,c=0xffffff,m=12,n=8,patch=[0,0,1,1]){
 grid(l,q,c,m,n,(u,v)=>{
  let a=TAU*u,h=PI*v
  return [add(p,[s[0]*cos(a)*sin(h),s[1]*sin(a)*sin(h),s[2]*cos(h)]),patch[0]+u*patch[2],patch[1]+v*patch[3]]
 })
}

for(let rifle of [false,true]){
 let data=fs.readFileSync(path.join(__dirname,rifle?'long.dat':'cz.dat'))
 if(!rifle){
 let n=24+data.readInt32LE(16)*32
 data.writeInt32LE(3,n+4*data.readInt32LE(n-4)+8)
 o+=data.copy(out,o)
}
 else {
  let p=0,i=()=>{p+=4;return data.readInt32LE(p-4)},f=()=>{p+=4;return data.readFloatLE(p-4)}
  while(p<data.length){
   p+=16;let pts=Array.from({length:i()},()=>Array.from({length:8},f)),idx=[]
   for(let n=i();n>0;n-=3){
    let t=[i(),i(),i()]
    if(t.every(j=>pts[j][0]>13||pts[j][0]<-27||pts[j][2]<-4&&pts[j][0]<-9))idx.push(...t)
   }
   for(let v of pts){v[0]+=14;v[2]+=2.8}
   if(idx.length)mesh(25,0x777a7f,pts,idx)
  }
 }
 function glove(x,y,z,side,reach){
  const c=0x525760
  const pad=(p,r,col=c)=>oval(add([x,y,z],p),r,9,2,col,24,16)
  let wrist=[x-5,y+side*1.5,z-3]
  let elbow=[x-reach,y+side*14,z-19]
  tube(wrist,elbow,3.9,9,2,c,28,6.2)
  for(let j=0;j<5;j++){
   let p=add(wrist,mul(sub(elbow,wrist),.16+j*.055))
   tube(p,add(p,mul(sub(elbow,wrist),.053)),4.7+j*.15,9,2,j==1?0x999278:0x464649,30,4.86+j*.15)
  }
 }
 for(let side of [-1,1]){
  let buf=fs.readFileSync(path.join(__dirname,'mit'+Number(rifle)+(side==1?'r':'l')+'.dat'))
  o+=buf.copy(out,o)
  bone=side==-1?1:0
  if(rifle)glove(side<0?41:4,side*2,side<0?-5:-3,side,side<0?62:31)
  else glove(0,side*2.2,-2,side,30)
 }
 bone=2
 let mx=rifle?13:0
 box([mx,0,rifle?-8:-5],rifle?[7,3.4,20]:[3.2,2.45,10],16,0,0x55585a)
 box([mx,0,rifle?-18:-10],rifle?[7.5,3.8,1]:[3.8,2.9,.56],16,0,0x969694)
 for(let j=-1;j<=1;j++)box([mx+j*1.5,0,-9],[.28,rifle?3.6:2.54,rifle?14:1.7],16,0,0x969691)
 bone=0
 if(rifle){
  function casting(x,end,w,h,z,c){
   grid(16,0,c,56,12,(u,v)=>{
    let r=1-.09*Math.exp(-Math.min(v,1-v)*48),f=t=>Math.sign(t)*Math.pow(abs(t),.38)
    return [[x+(end-x)*v,w*f(cos(TAU*u))*r,z+h*f(sin(TAU*u))*r],u,v]
   })
   for(let p of [x,end])oval([p,0,z],[.38,w,h],16,0,c,32,16)
  }
  casting(-9,29,2.87,3.7,1.44,0x777e83)
  casting(-24,1,2.45,2.8,.72,0x535557)
  casting(-10,16,2.83,1.43,5.45,0x969997)
  for(let j=0;j<9;j++)tube([-20+j*1.1,0,.72],[-19.54+j*1.1,0,.72],2.9,16,0,0x4c4c4e,36)
  for(let d of [-1,1]){
   for(let j=0;j<9;j++)box([18+j,2.88*d,2],[.74,.2,2.6],16,0,0x343536)
   for(let j of [-6,-2,10,15])oval([j,d*2.84,1],[.45,.27,.45],16,0,0xbabab4)
   box([5,d*2.89,3],[9,.16,2.34],16,0,0x303031)
  }
  bone=3;box([6,-3,3],[5,.5,1.5],16,0,0xbfc0b9);tube([5,-3,3],[5,-5,3],.57,16,0,0x969899);bone=0
  box([6,0,6],[27,4.5,2.7],16,0,0x636668)
  for(let k=-7;k<19;k++)box([k,0,7.55],[.61,4.8,.5],16,0,0x94999a)
  for(let d of [-1,1]){
   tube([7,2*d,13.5],[7,4*d,13.5],1.6,16,0,0x77797c,32)
   oval([7,4*d,13.5],[1.61,.16,1.61],16,0,0x737374,32)
   for(let a of [3,12]){
    box([a,2*d,9],[3,.8,3.6],16,0,0x595b5c)
    for(let n of [-1,1])oval([a+n*.84,2.46*d,8.96],[.43,.19,.43],16,0,0x999898)
   }
  }
  for(let j=0;j<6;j++)tube([7,0,15.8+j*.36],[7,0,16.14+j*.36],2-j%2*.12,16,0,0x898989,40)
  oval([7,0,18],[2,2,.3],16,0,0x494949,28)
  for(let j=0;j<2;j++){
   box([3+9*j,0,9],[2,4,3.5],16,0,0x68686b)
   tube([1.6+9*j,0,13.5],[4.4+9*j,0,13.5],3.62,16,0,0x747879,48)
  }
  tube([-1,0,13.5],[15,0,13.5],3.13,16,0,0x828990,56)
  for(let j=0;j<5;j++)tube([-1+j*.45,0,13.5],[-.76+j*.45,0,13.5],3.34,16,0,0x555859,56)
  for(let x of [-1,15])grid(16,0,0x898d91,64,6,(u,v)=>[[x+.18*sin(PI*v),cos(u*TAU)*(2.7+.62*v),13.5+sin(u*TAU)*(2.7+.62*v)]])
  tube([-1,0,13.5],[15,0,13.5],2.72,16,0,0x222228,64)
  oval([-1.17,0,13.5],[.04,.064,.064],2,0,0xff3f15)
 }
 save(rifle?'Hand5':'Hand2')
}


