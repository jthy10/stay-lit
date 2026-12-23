// Night Shift geometry pass. All positions in UE centimetres. 
const fs=require('fs'),path=require('path'),src=process.argv[2],dest=process.argv[3]
const {sin,cos,PI,abs,sqrt,pow,exp,min,max,hypot}=Math,TAU=2*PI
let seed=38591, rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
const clamp=x=>max(0,min(1,x)),add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i]),mul=(a,k)=>a.map(v=>v*k),unit=a=>mul(a,1/(hypot(...a)||1)),cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const out=Buffer.alloc(250000000)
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
  if(op==2){let a=Array.from({length:7},f),r=i();if(!keep(...a)&&!r)continue;if(a[2]<0||abs(a[0])>=1780||abs(a[1])>=1780)for(let k of [0,1,3,4])b.writeFloatLE(a[k]*2,start+4+k*4);} else if(op==3){let a=[f(),f(),f()];p+=12;if(!keep(...a))continue;if(abs(a[0])>=1780||abs(a[1])>=1780)for(let k of [0,1])b.writeFloatLE(a[k]*2,start+4+k*4)}else if(op==4){p+=20;let len=i(),label=b.toString("utf8",p,p+len);p+=len;if(/WEST|EAST|NORTH|SOUTH/.test(label))continue}else if(op==5)p+=16;else throw Error(op)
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

function wall(x,y,z,a,b,h,col,l=11,q=3){
 box([x,y,z],[a,b,h],l,q,col);I(2);[x,y,z,a,b,h,0].forEach(F);I(0)
}
function light(x,y,z,c,r,p){I(3);[x,y,z].forEach(F);C(c);F(r);F(p)}
const base=fs.readFileSync(path.join(src,'Map5.bin'))
let p=0,i=()=>{p+=4;return base.readInt32LE(p-4)},f=()=>{p+=4;return base.readFloatLE(p-4)}
while(p<base.length){
 const start=p,op=i();if(!op)break;let keep=true
 if(op===1){
  p+=12;let n=i(),x=0,y=0,z=0
  for(let k=0;k<n;k++){x+=f();y+=f();z+=f();p+=20}
  let m=i();p+=4*m
  keep=!(z/n>3&&Math.max(abs(x/n),abs(y/n))>=3750)
 }else if(op===2){let v=Array.from({length:7},f);i();keep=!(v[2]>0&&Math.max(abs(v[0]),abs(v[1]))>=3950&&Math.max(abs(v[3]),abs(v[4]))>=400)}
 else if(op===3)p+=24;else if(op===4){p+=20;let n=i();p+=n}else if(op===5)p+=16;else throw Error(op)
 if(keep)o+=base.copy(out,o,start,p)
}
// Outer county: 240m square, connected cross-country roads and three outposts.
for(let x=-12000;x<12000;x+=800)for(let y=-12000;y<12000;y+=800){
 if(x>=-4000&&x<4000&&y>=-4000&&y<4000)continue
 let road=(abs(x+400)<1000||abs(y+400)<1000)
 quad([[x,y,-1],[x+800,y,-1],[x+800,y+800,-1],[x,y+800,-1]],road?12:11,road?0:2,road?0xa4a5a3:0x81806a)
}
I(2);[0,0,-51,24000,24000,100,0].forEach(F);I(0)
for(let d of [-1,1]){
 wall(d*12020,0,130,40,24100,260,0x46484a);wall(0,d*12020,130,24100,40,260,0x46484a)
 for(let j=0;j<65;j++){
  let x=d*(4400+rand()*6900),y=rand()*22400-11200
  if(abs(y)<1250||abs(y-6300)<1050||abs(y+6300)<1050)continue
  let h=520+rand()*610
  tube([x,y,0],[x+12,y,h],h*.025,11,3,0x67543b,10,4)
  I(2);[x,y,180,h*.035,h*.035,360,0].forEach(F);I(0)
  for(let k=0;k<34;k++){
   let t=.31+k*.019,a=k*2.4,L=h*(1-t)*(.34+rand()*.22)
   let a0=[x,y,h*t],end=add(a0,[cos(a)*L,sin(a)*L,-L*.24])
   tube(a0,end,2.3,11,3,0x594936,5,.5)
   for(let q=0;q<6;q++){let v=q/6,b=add(a0,mul(sub(end,a0),v)),w=L*(1-v)*.37,side=[-sin(a)*w,cos(a)*w,-w*.42]
    quad([b,add(b,side),end,sub(b,side)],9,1,[0x344b33,0x40583c,0x52623c][q%3])
   }
  }
 }
}
for(let [x,y,c] of [[6900,6300,0x6e5140],[-7200,6300,0x485957],[6500,-6300,0x77574d],[-7500,-6300,0x5c6058]]){
 // Shelters have entrances, roofs, interior partitions and crates.
 wall(x-600,y,165,26,850,330,c);wall(x+600,y,165,26,850,330,c)
 wall(x,y+420,165,1200,25,330,c)
 for(let d of [-1,1])wall(x+d*435,y-420,165,330,25,330,c)
 wall(x,y,350,1250,900,30,0x33383a,8,0)
 wall(x+330,y+140,110,21,380,220,0x7e7a6c)
 light(x,y,310,0xffb86a,870,55)
 for(let j=0;j<7;j++)prop('old_military_crate',x-485+j*102,y+325,0,j*6,1,[79,44,24])
 for(let j=0;j<4;j++)prop('concrete_road_barrier',x-770+j*460,y-740,0,0,1,[150,54,80])
 for(let j=0;j<4;j++){let u=x-1000+j*640;prop('coast_land_rocks_02',u,y+850,0,45*j,.8)}
}
save('Map6')