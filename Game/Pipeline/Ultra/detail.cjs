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
  if(op==2)p+=32;else if(op==3)p+=24;else if(op==4){p+=20;let len=i(),label=b.toString("utf8",p,p+len);p+=len;if(/RELAY   09|X I I I|POOL   \/   24 H|LAST SHOWING/.test(label))continue;if(label.includes("SUPPLY"))b.writeFloatLE(145,start+12)}else if(op==5)p+=16;else throw Error(op)
  o+=b.copy(out,o,start,p)
 }
 bone=0
}
const white=0xffffff

function loft(rows,l,q,c,tex,steps=22,rings=20,detail=0){
 grid(l,q,c,steps,rings,(u,v)=>{
  let a=PI-u*TAU,ix=clamp(v)*(rows.length-1),j=min(rows.length-2,Math.floor(ix)),k=ix-j
  let [z,w,d,x,y]=rows[j].map((h,i)=>h+(rows[j+1][i]-h)*k)
  let ripple=(sin(v*32+2*sin(3*a)+1.3*sin(a+v*9))+.4*sin(v*67+4*a)) * detail
  let pos=[x+(d+ripple)*cos(a),y+(w+ripple)*sin(a),z]
  return [pos,...tex(a,v,pos)]
 })
}
function infected(kind){
 let woman=kind==1||kind==3,face=woman?1:0,shirt=kind==0||kind==3||kind==4?2:3
 let w=kind==4?1.23:woman?.89:1
 let skin=(a,v)=>[.46+.18*sin(a),.025+v*.195]
 let denim=(a,v)=>[.15+.12*sin(a),.125+.8*v]
 let tint=[0xffffff,0xded3b5,0xa6bdb5,0x939da7,0xda8564][kind]
 joint(1,[0,0,91]);joint(2,[4,0,149])
 bone=1
 loft([[154,5,5,3,0],[149,6,6,3,0],[140,10,9,1,0]],7,face,0xcfaca5,skin)
 loft([[146,10,9,1,0],[143,18*w,11,1,0],[139,21*w,12,0,0],[133,21*w,13,0,0],[126,20*w,14,0,0],[119,18*w,12,0,0],[108,16*w,11,1,0],[100,17*w,12,1,0],[94,18*w,12,0,0],[89,17*w,11,0,0],[87,16*w,11,0,0]],7,shirt,tint,(a,v,p)=>{
  p[2]+=max(0,v-.84)*10*sin(a*13)
  return [.5+.482*sin(a),v]
 },36,42,.48)
 for(let s of [-1,1]){
  tube([8,s*6,147],[13,s*10,138],1.9,7,shirt,tint,9,.48)
  if(kind==4||kind==2){
   box([12,s*12,113],[5,8,13],9,2,0x9d9476)
   tube([9,s*14,142],[13,s*11,114],2.6,9,2,0x82745a)
  }
 }
 bone=0
 oval([0,0,91],[11,16*w,10],9,2,0x343e4b)
 oval([0,0,94],[12,17*w,3.6],8,0,0x443529)
 box([12,0,94],[1.2,6.2,4.5],8,0,0xbbafa4)
 bone=2
 const shape=[[0,.3,.3,1],[.04,4.2,5.5,1],[.105,6.7,8.55,2],[.21,8.1,10.1,2.7],[.335,8.5,10.6,3.3],[.44,8.33,10.25,3.6],[.54,8.17,10.1,3.7],[.64,7.84,9.65,4.1],[.76,7.15,8.5,5.1],[.85,6.46,6.8,6.9],[.91,5.3,5.2,8.1],[.97,3.56,3.54,9],[1,.5,.5,9.2]]
 grid(7,face,white,64,60,(u,v)=>{
  let a=PI-u*TAU,k=1;while(k<shape.length-1&&shape[k][0]<v)k++
  let b=shape[k-1],d=shape[k],t=(v-b[0])/(d[0]-b[0])
  let [,width,depth,x]=b.map((z,j)=>{
   let a=shape[max(0,k-2)],e=shape[min(shape.length-1,k+1)],dt=d[0]-b[0]
   let m=dt*(d[j]-a[j])/(d[0]-a[0]),n=dt*(e[j]-b[j])/(e[0]-b[0])
   return z+(d[j]-z)*t*t*(3-2*t)+m*t*(1-t)*(1-t)-n*t*t*(1-t)
  })
  let y=width*sin(a)*(woman?.93:1),z=174.8-25.2*v,front=cos(a)
  let V=v*(woman?1.015:1.079)-.164
  let Y=abs(y),eye=woman?.35:.316,nose=woman?.48:.443,mouth=woman?.65:.64
  let g=(u,w)=>exp(-u*u-w*w)
  let sculpt=2.78*g(y/1.42,(V-nose)/.066)+1.33*g(y/1.18,(V-.356)/.123)+.97*g((Y-1.3)/.68,(V-nose-.015)/.04)
  sculpt+=.94*g((Y-3.45)/2.33,(V-eye+.068)/.05)-1.19*g((Y-3.5)/2.14,(V-eye)/.045)
  sculpt+=.83*g((Y-4.45)/1.86,(V-.434)/.075)-.83*g((Y-4.5)/1.45,(V-.558)/.078)
  sculpt+=.84*g(y/3.65,(V-mouth+.068)/.076)-1.04*g(y/2.32,(V-mouth)/.035)+.98*g(y/2.9,(V-mouth-.065)/.042)+1.24*g(y/2.6,(V-.804)/.063)
  x+=depth*front+sculpt*clamp(front*2)
  let U=(woman?.522:.513)+y*(woman?.042:.0403)
  if(V<.03){V=.03+(.03-V)*.65;U+=(woman?.48-U:.51-U)*clamp((.19-v)*5)}
  if(front<.24){
   let blend=clamp((.24-front)*2.8)
   U+=( (woman?.182:.37)+.055*sin(a)-U)*blend
   V+=(.04+.125*v-V)*blend
  }
  return [[x,y,z],U,V]
 })
 for(let s of [-1,1]){
  oval([3.1,8.25*s,161.55],[1.85,1.18,3.28],7,0,0xcbbca4,10,9,[.135,.353,.046,.195])
  oval([4.2,8.85*s,161.86],[.72,.61,1.69],7,0,0x743637,9,7,[.293,.04,.102,.1])
  if(woman){
   for(let h=0;h<20;h++){
    let x=rand()*9-3,y=s*(6+rand()*2.3)
    tube([x,y,167+rand()*3],[x+rand()*3,s*(7+rand()*3),143+rand()*15],.29+rand()*.54,0,0,0x070605,6,.05)
   }
  }
 }
 if(kind==4||kind==2){
  // Battered hard hat, headlamp and retaining band
  oval([1,0,170],[12.8,10.1,6.8],8,1,kind==4?0xe7a138:0x526f73,32,14)
  oval([3,0,168],[15,10.8,1.07],8,1,0x957f56,32,8)
  oval([1,0,170],[13,10.32,2.23],9,2,0x4a4743,32,8)
  oval([14,0,170],[1.8,3.8,2.53],8,0,0x616262)
  oval([15.44,0,170],[.33,2.17,1.39],2,0,0xfaa34e)
 }
 if(kind==3)for(let j=0;j<18;j++){
   let a=TAU*j/18
   tube([3+7*cos(a),6*sin(a),171],[3+9*cos(a),8*sin(a),155+rand()*9],.78,0,0,0x130d09,6,.13)
 }
 if(woman){oval([-2,0,166],[7.3,8.44,9.5],9,2,0x1b100d);oval([-8,0,158],[4,5,6],9,2,0x271916)}
 for(let side=0;side<2;side++){
  let s=side?1:-1,y=s*8.8*w,id=3+4*side
  joint(id,[0,y,91]);joint(id+1,[.5,y,48]);joint(id+2,[0,s*20*w,138]);joint(id+3,[1,s*22*w,107])
  bone=id
  loft([[97,7,9,0,y],[89,9.6,11.6,-1,y],[80,9.3,11,0,y],[68,8.3,9.2,1,y],[54,7.1,8.2,1,y],[45,7.1,7,.7,y]],9,2,0x637383,denim,18,24,.51)
  box([-1,y+s*8,74],[12,3,14],9,2,0x655f53);box([-1,y+s*9,79],[13,2,3],9,2,0x3a3834)
  bone++
  loft([[52,6.8,7.5,1,y],[46,7,7,1,y],[36,7.2,8.5,-1,y],[22,5.9,6,-1,y],[12,6.4,6.8,0,y]],9,2,0x556275,denim,16,24,.56)
  oval([4,y,7],[14,7,6.8],8,0,0x372923);oval([4,y,3.3],[14.7,7.1,3],8,0,0x171512)
  oval([0,y,13],[7.3,7,7],9,2,0x433829)
  for(let j=0;j<4;j++)tube([6+j,y-4,14-j*.68],[7+j,y+4,13.5-j*.68],.34,0,0,0x332925)
  bone++
  y=s*22*w
  loft([[145,1,3,0,y*.86],[142,6,8,0,y*.89],[136,7.1,8.2,0,y],[128,6.6,7,0,y],[119,6.3,6.7,1,y],[110,5.1,5.8,1,y],[105,5.5,5.4,1,y]],7,shirt,tint,(a,v)=>[.157+.137*sin(a),.06+.85*v],18,22,.53)
  bone++
  loft([[110,4.8,5,1,y],[103,5.3,5.1,1,y],[97,5.5,6.1,1,y],[87,4,4.2,2,y],[80,3,3,2,y],[75,3.9,2.48,3,y],[72,3.95,2.3,3,y]],7,0,0x988980,skin,18,18,.12)
  let tone=0x90766c
  oval([3,y,74.4],[2.4,4.1,4.41],7,0,tone,16,9,[.3,.041,.32,.144])
  for(let j=0;j<4;j++){
   let rootY=y+(j-1.5)*2,midY=y+(j-1.5)*2.58,len=[8.25,9.15,8.51,6.5][j],curve=.67+rand()*.87
   let at=(v,r,x)=>[72.3-len*v,r,r*1.08,3+curve*x,rootY+(midY-rootY)*v]
   loft([at(-.25,.95,0),at(0,1.14,0),at(.28,.96,.12),at(.45,.99,.3),at(.57,.87,.52),at(.71,.83,1.14),at(.82,.79,1.69),at(.96,.69,2.56),at(1,.36,2.93),at(1.025,.06,3.06)],7,0,tone,skin,10,14,.02)
   oval([3+curve*2.7,midY,72.3-len*.96],[.75,.65,.51],7,0,0x5a3830,8,5,[.4,.06,.1,.08])
  }
  loft([[78,1.7,1.6,3,y-s*2.2],[76,1.73,2,3.5,y-s*3.35],[73,1.34,1.41,4.5,y-s*5.36],[71,1.16,1.13,5.29,y-s*5.65],[69.8,.99,.91,6.45,y-s*5.57],[69.5,.08,.13,7,y-s*5.4]],7,0,tone,skin,11,11,.02)
 }
 save('Dead'+kind)
}
for(let j=0;j<5;j++)infected(j)

function bounds(v){
 let a=[1e8,1e8,1e8],b=a.map(x=>-x)
 for(let p of v)for(let j=0;j<3;j++){a[j]=min(a[j],p[j]);b[j]=max(b[j],p[j])}
 return [a,b,mul(add(a,b),.5),sub(b,a)]
}
function project(v,q,center,span,random=.06){
 let dx=(rand()-.5)*random,dy=(rand()-.5)*random
 for(let p of v){
  let [x,y,z]=sub(p,center),n=p.slice(3,6).map(abs),d=n.indexOf(max(...n))
  let a=(d==0?y:x),b=d==2?y:-z
  ;[p[6],p[7]]=uv(q,.5+a/span+dx,.5+b/span+dy)
 }
}
for(let i=0;i<6;i++){
 let name='Hand'+i
 read(name,(l,c,v,idx)=>{
  if(l===2)return [l,c,v,idx]
  let [a,b,p,size]=bounds(v),[x,y,z]=p
  let cloth=i>1&&(z< -7||y< -5.7||y>6.8)&&x<36
  let receiver=i>1&&size[0]>21&&size[1]>6&&size[2]>6&&z<0
  let q=cloth?2:receiver&&i!=4?1:0
  let tint=cloth?(z< -14?0xd7c29e:0x62584d):receiver?[0,0,0xa3af8c,0xb67a53,0x62acc5,0xe9c88d][i]:(c&255)>90?white:(c&255)<40?0x474947:0xa7acb1
  if(cloth){
   for(let h of v){[h[6],h[7]]=uv(q,h[6],h[7])}
  }else project(v,q,p,max(5,max(...size)*1.14),.09)
  return [cloth?9:8,tint,v,idx]
 })
 if(i>1){
  // Scope body. Continuous blackened alloy housing, worn edges and adjustment ring.
  tube([-5.64,0,13.5],[2.82,0,13.5],5.077,8,0,0x91999b,56)
  for(let x of [-5.73,-5.57,2.84]){
   tube([x,0,13.5],[x+.11,0,13.5],5.14,8,0,0xddd7cd,56)
  }
  for(let s of [-1,1]){
   box([-2.9,s*4.09,10.4],[7.8,1.73,5.2],8,0,0x545755)
   for(let z of [9,11.4]){
    oval([-6.82,s*4.1,z],[.21,.61,.61],8,0,0xb1a79a,12)
    box([-7.02,s*4.1,z],[.075,.67,.14],0,0,0x060706)
   }
   for(let k=0;k<14;k++){
    let t=k/14*TAU
    box([-2+1.72*sin(t),s*6.17,13+1.72*cos(t)],[.24,.69,.24],8,0,0x808383)
   }
   // Raised cheek panels, seams and fasteners.
   box([-6.6,4.38*s,-1.7],[20,.33,4.6],8,0,0x545555)
   for(let k=0;k<3;k++){
    let x=-14+k*7.2
    oval([x,s*4.61,-1.7],[.67,.24,.67],8,0,0xbdbab3)
    box([x,s*4.84,-1.7],[.72,.04,.17],0,0,0x080908)
   }
   for(let j=0;j<7;j++)box([15+j*2.9,s*3.78,1.68],[2,.21,.93],0,0,0x060707)
  }
  box([-3,0,18.95],[3.7,3.1,.85],8,0,0x75726d)
  for(let j=0;j<10;j++)box([-4+j*.22,0,19.4],[.083,2.6,.09],8,0,0x979898)
  box([-6.22,0,7.58],[.11,6.4,1.13],0,0,0x090a0a)
  for(let j=0;j<31;j++)box([-6.3,-2.6+j*.169,7.61],[.04,.036+rand()*.083,j%7==0?.64:.49],0,0,0xa39874)
 }
 save(name)
}

function district(map){
 let name='Map'+map
 function bulb(p,color,radius,strength){I(3);p.forEach(F);C(color);F(radius);F(strength)}
 if(map===2){
  for(let s of [-1,1])for(let x of [-900,0,900]){
   let y=s*326
   bulb([x,y,246],x==0?0xffa669:0xffcf92,805,10.2)
   box([x,y,347],[110,28,18],8,1,0x79786a)
   box([x,y,336],[98,23,5],2,0,0xffb872)
   for(let k of [-1,1])tube([x+k*44,y,355],[x+k*44,y,617],1.5,8,0,0x605d54)
  }
 }
 if(map==3){
  // Below-deck service runs seen through the intentional fall hazards.
  box([0,0,-628],[4300,4300,36],11,3,0x33323a)
  for(let x of [-1550,-350,50,1250])box([x,750,-309],[17,804,609],11,3,0x464442)
  for(let y of [350,1150]){
   box([0,y,-310],[3850,18,610],11,3,0x656869)
   for(let x=-1530;x<1330;x+=122){
    box([x,y,-125],[20,44,244],8,1,0x825229)
    box([x,y,1],[72,10,2],8,1,0xffb43b)
   }
  }
  for(let j=0;j<6;j++){
   let y=425+j*125,z=-227-(j%3)*95
   tube([-1830,y,z],[1830,y,z],43,8,1,0x84674e,20)
   for(let x=-1580;x<=1620;x+=264)tube([x,y,z],[x+14,y,z],48,8,0,0x88837b,16)
  }
  for(let x of [-1300,-680,125,915]){
   box([x,750,-143],[24,817,35],8,1,0x826954)
   bulb([x,750,-120],0xff722a,620,8)
   for(let y of [350,1150])box([x,y,5],[23,9,7],2,0,0xff6021)
  }
 }
 // Supply counter with stacked steel doors, vents, latches and guard rails
 for(let s of [-1,1]){
   tube([-254,400+s*95,0],[-254,400+s*95,194],3.6,8,0,0x919498)
   for(let j=0;j<3;j++){
    let z=24+39*j
    box([-251,400+s*43,z],[6,79,35],8,1,0x62736b)
    box([-255,400+s*43,z+6],[4,28,5],8,0,0x4a4e52)
    for(let k=0;k<3;k++)box([-254.4,400+s*43,z-3-k*3],[1,55,1.4],0,0,0x070808)
    for(let k of [-1,1])oval([-254,400+s*43+k*35,z+13],[1,1.1,1.1],8,0,0xc9c4ba,6,4)
   }
 }
 box([-251,400,146],[4,176,36],8,0,0x202425)
 bulb([-308,400,157],0x6cdad4,273,1.39)

 read(name,(l,c,v,idx)=>{
  if(v.length==2088)return // replace old billboard trees with branched geometry
  if(l===2)return [l,c,v,idx]
  if(l===1||l===4||l===6)return [l===1?13:l===4?12:6,c,v,idx]
  let [a,b,p,size]=bounds(v),span=max(...size),near=hypot(p[0],p[1])<155
  if(map<2&&size[2]>600&&size[0]<48&&size[1]<48&&hypot(p[0],p[1])>2200)return
  let grey=(c>>16)+((c>>8)&255)+(c&255)
  if(span<6||grey<22)return [l,c,v,idx]
  let steel=span<140||near||min(...size)<8
  let q=steel?(near&&grey>195?1:0):3
  project(v,q,p,max(22,span*1.15))
  let col=0
  for(let k=0;k<3;k++)col|=min(255,Math.round(((c>>8*k)&255)*(q===0?3.7:2.4)+12))<<8*k
  return [steel?8:11,col,v,idx]
 })
 // Perimeter structures and utility networks. Local X runs along facade, Y away from lot.
 for(let side=0;side<4;side++){
  let forward=[[1,0,0],[0,1,0],[-1,0,0],[0,-1,0]][side],right=[-forward[1],forward[0],0]
  let at=(x,y,z)=>add(add(mul(forward,y),mul(right,x)),[0,0,z])
  let block=(x,y,z,a,b,c,l,q,col)=>box(at(x,y,z),side%2?[a,b,c]:[b,a,c],l,q,col)
  let last
  for(let j=-2;j<=2;j++){
   let q=map===1?1:map===3?2:map===2&&side%2===0?3:(j+side)%2==0?0:2
   let y=map===3?3840+rand()*1300:2110+rand()*540
   let x=j*970, w=q==1?389:482, h=[1040,660,735,1135][q]*(.87+rand()*.26),bottom=map===3?-380:0
   h+=bottom
   block(x,y+310,(h+bottom)*.5,w*2,614,h-bottom,11,3,0x756764)
   let faceCol=[0xd5d3d2,0x8e909a,0xded4c0,0xdeded3][q]
   quad([at(x-w,y,h),at(x+w,y,h),at(x+w,y,bottom),at(x-w,y,bottom)],10,q,faceCol)
   block(x,y+275,h,2*w+22,615,19,8,0,0x58504b)
   if(q==1){
    for(let s of [-1,1])quad([at(x,y-46,h+185),at(x+s*(w+37),y-46,h-7),at(x+s*(w+37),y+656,h-7),at(x,y+656,h+185)],8,0,0x756953)
    block(x,y-40,h+68,2*w*.53,79,126,9,2,0x48372c)
    block(x,y-61,326,329,144,19,8,0,0x60382a)
    for(let s of [-1,1])block(x+s*144,y-116,163,14,14,326,11,3,0x8c8b87)
   }else{
    if(rand()<.76)block(x+160,y+140,h+78,201,144,148,8,1,0xaaa69b)
    for(let s of [-1,1]){
     let z=h+12
     tube(at(x+s*(w-24),y-8,bottom),at(x+s*(w-24),y-8,z),6,8,0,0x827868)
     if(q==0)for(let row=0;row<3;row++)for(let u of [.245,.715]){
      block(x+s*w*u,y-9,h*(.075+row*.31),122,21,10,11,3,0x927e70)
     }
    }
    if(q==3)for(let s of [-1,1])block(x+s*w*.31,y-26,h*.46,40,55,h*.92,11,3,0x746961)
   }
   if(q==2||q==0){
    for(let k=0;k<3;k++)tube(at(x-w+58+k*9,y-10,bottom),at(x-w+58+k*9,y-10,h+5),3.4,8,1,0x564a41)
    block(x-w+76,y-21,bottom+149,64,33,86,8,1,0x76766b)
    if(j%2)tube(at(x-60,y+120,h),at(x-60,y+120,h+226),28,8,1,0x7d5a42)
   }
   if(map==3&&side%2==0)continue
   if(j%2===0&&map!=3){
    I(3);at(x+150,y-373,334).forEach(F);C(j==0?0xffbf77:0x93b5fe);F(1060);F(27)
   }
   let top=710+rand()*200
   let pole=at(x+151,1770,top)
   tube(at(x+151,1770,-5),pole,12,11,3,0x443834,9,8)
   block(x+151,1770,top-39,19,154,12,8,0,0x8e7767)
   for(let u of [-57,0,57]){
    let b=add(pole,add(mul(forward,u),[0,0,-21]))
    tube(add(b,[0,0,-17]),b,6,8,0,0x676865)
    if(last){
     let a=add(last,add(mul(forward,u),[0,0,-21])),prev=a
     for(let k=1;k<=14;k++){
      let t=k/14,cur=add(add(mul(a,1-t),mul(b,t)),[0,0,-t*(1-t)*(245+u)])
      tube(prev,cur,1.1,0,0,0x030405,4);prev=cur
     }
    }
   }
   last=pole
  }
 }
 // Pine crowns with irregular drooping boughs and bare limbs.
 let count=[31,26,15,0][map]
 for(let k=0;k<count;k++){
  let a=k*TAU/count+.025*rand(),r=(map==0?1740:1815)+rand()*530
  r/=max(abs(cos(a)),abs(sin(a)))
  let p=[cos(a)*r,sin(a)*r,-10],h=740+rand()*980
  let loc=(x,y,z)=>add(p,[x,y,z])
  tube(p,loc(0,0,h),17,11,3,0x49392a,10,1)
  for(let j=0;j<94;j++){
   let angle=j*2.4+rand()*.6,t=j/94,z=(.22+.77*t)*h,d=[cos(angle),sin(angle),0],e=[-sin(angle),cos(angle),0],w=h*(.087+.124*rand())*pow(1-t,.7)
   let pt=(v,u,dz)=>add(loc(0,0,z+dz-w*(.46*v-.16*v*v)),add(mul(d,v*w),mul(e,u)))
   tube(pt(0,0,0),pt(1,0,1),2.8,0,0,0x100e09,4,.34)
   if(rand()<.1)continue
   let shade=[0x091309,0x121a0f,0x0d1c15,0x111e18][j%4]
   for(let l=0;l<8;l++){
    let step=l*.115,s=l%2?1:-1,sw=(1-step)*w*.31
    let b=pt(step+.25,s*sw,-sw*(.25+rand()*.63))
    quad([pt(step,0,0),pt(step+.32,0,-4),b,pt(step+.135,s*sw*.7,-sw*.29)],0,0,shade)
    quad([pt(step+.11,s*sw*.4,0),pt(step+.2,s*sw*.85,-sw*.38),add(b,[2,4,-sw*.6]),pt(step+.19,s*sw*.56,-sw*.59)],0,0,shade)
   }
  }
 }
 // Debris and curb-side rubble, worn paint stripes and drains.
 for(let n=0;n<760;n++){
  let x=(rand()-.5)*3260,y=(rand()-.5)*3240
  if(n%2)y=(n%4==1?-1:1)*(740+rand()*320)
  let ang=rand()*TAU,dir=[cos(ang),sin(ang),0],lat=[-dir[1],dir[0],0],p=[x,y,.7+rand()*.55]
  let size=2+rand()**3*12
  let q=(a,b,c)=>add(add(add(p,mul(dir,size*a)),mul(lat,b*size)),[0,0,c])
  if(n%7==0)oval(p,[size*.68,size*.43,size*.4],11,3,0x79766f,6,3)
  else quad([q(-1,0,0),q(-.2,-.48,.92),q(.8,0,.52),q(.12,.44,.13)],11,3,[0xbe8034,0x574630,0xaca998,0x5f5b38,0x654636][n%5])
 }
 if(map===0||map===3){
  for(let s of [-1,1]){
   for(let j=-3;j<=3;j++){
    let x=j*384,y=602*s
    for(let k=0;k<24;k++)if(rand()>.13)
     box([x,y+s*k*28,.93],[6+rand()*4,27.4,.19],11,3,0xdcc989)
    if(j%2)continue
    box([x,510*s,1],[67,46,1],0,0,0x030406)
    for(let n=0;n<12;n++)box([x-31+n*5.5,510*s,2],[2.7,45,1],8,0,0x8f7560)
   }
  }
 }
 // Emergency light towers and hanging power leads
 for(let s of [-1,1])for(let j=-1;j<=1;j++){
  let x=900*j,y=s*1450
  tube([x,y,0],[x,y,818],8,8,1,0x847964,9,5)
  tube([x,y,750],[x,y-s*170,750],4,8,0,0x797367)
  tube([x,y,668],[x,y-s*125,750],3,8,0,0x645952)
  box([x,y-s*170,740],[93,47,24],8,0,0x74716c)
  for(let k=-3;k<=3;k++)box([x+12*k,y-s*170,727],[10,39,3],2,0,j==0?0xffbd70:0xbbdeff)
  box([x-9,y,136],[20,29,51],8,1,0x796d5c)
  for(let k=0;k<2;k++)tube([x-8,y+6*k,0],[x-8,y+6*k,124],2.4,8,0,0x575656)
 }
 save(name)
}
for(let m=0;m<4;m++)district(m)

