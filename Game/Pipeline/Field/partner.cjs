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


read("Dead0",(l,c,v,t)=>{
 if(bone===2)return null
 if(bone===6||bone===10){
  let indices=[]
  for(let j=0;j<t.length;j+=3)if(t.slice(j,j+3).every(i=>v[i][2]>82))indices.push(...t.slice(j,j+3))
  return indices.length?[9,0x686359,v.map(p=>[...p.slice(0,6),p[6]%.5,.5+p[7]%.5]),indices]:null
 }
 if(l===7){
  let jacket=[1,5,9].includes(bone)
  for(let p of v){p[6]=p[6]%0.5;p[7]=.5+p[7]%0.5}
  return [9,jacket?0xcf8646:0x616368,v,t]
 }
 return [l,c,v,t]
})
bone=2
oval([2,0,160],[10,9.2,12],9,2,0x474747,28,22)
oval([2,0,167],[12,11,8],16,0,0xbd793c,32,20)
oval([4,0,164],[13,12,1.5],16,0,0x635648)
oval([11,0,161],[4,10,4.5],16,0,0x172832,28,18)
oval([12,0,155],[5.3,6.7,5.5],16,0,0x393940)
for(let d of [-1,1]){
 oval([13,6*d,155],[3.6,3,3.2],16,0,0x666564)
 oval([2,d*10,161],[4,2,5],16,0,0x353639)
}
bone=1
oval([-13,0,121],[8,15.4,23],9,2,0x495454,24,24)
box([-21,0,130],[1,20,2.2],2,0,0x269997)
for(let d of [-1,1]){
 oval([10,11*d,122],[4,3.6,20],9,2,0x383e3d)
 box([13,8*d,117],[6,12,13],9,2,0x676153)
 box([16,8*d,120],[1.5,12.4,4.5],9,2,0x908369)
 box([14,10*d,135],[1,5,1.2],2,0,0x22acbf)
 bone=d<0?5:9;oval([1,20*d,125],[8,7.1,2],9,2,0xd5c7a9)
 bone=1
}
for(let d of [-1,1]){
 bone=d<0?6:10
 oval([1,d*22,78],[5,4.4,6],9,2,0x77756c,18,14)
 oval([1,d*22,84],[4.8,4.65,2],9,2,0x413f3a,18,12)
 for(let i=0;i<4;i++)oval([4,d*21,75+i*1.8],[2.1,3.9,1.3],9,2,0x958d79,12,8)
}
save('Responder')
for(let n=0;n<6;n++){
 read('Hand'+n,(l,c,v,t)=>{
  if(l==9&&n>=2)return null
  bone=0
  return [l,c,v,t]
 })
 save('Carry'+n)
}


