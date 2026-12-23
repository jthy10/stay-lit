// Night Shift geometry pass. All positions in UE centimetres. 
const fs=require('fs'),path=require('path'),src=process.argv[2],dest=process.argv[3]
const {sin,cos,PI,abs,sqrt,pow,exp,min,max,hypot}=Math,TAU=2*PI
let seed=38591, rand=()=>((seed=Math.imul(seed,1664525)+1013904223>>>0)/4294967296)
const clamp=x=>max(0,min(1,x)),add=(a,b)=>a.map((v,i)=>v+b[i]),sub=(a,b)=>a.map((v,i)=>v-b[i]),mul=(a,k)=>a.map(v=>v*k),unit=a=>mul(a,1/(hypot(...a)||1)),cross=([x,y,z],[a,b,c])=>[y*c-z*b,z*a-x*c,x*b-y*a]
const out=Buffer.alloc(220000000)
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

function keep(x,y,z){return z<=2||abs(x)>=1780||abs(y)>=1780||hypot(x,y)<180||hypot(x+200,y-400)<145||hypot(x-1100,y)<180||hypot(x+1500,y+1300)<305}
read('Map1',(l,c,v,t)=>{
 let p=[0,1,2].map(i=>v.reduce((a,b)=>a+b[i],0)/v.length)
 if(p[2]<=2||abs(p[0])>=1780||abs(p[1])>=1780)for(let pt of v){pt[0]*=2;pt[1]*=2;if(l==15){pt[6]*=2;pt[7]*=2}}
 return keep(...p)?[l,c,v,t]:null
})
function wall(x,y,z,a,b,h,col,l=11,q=3){
 box([x,y,z],[a,b,h],l,q,col)
 I(2);[x,y,z,a,b,h,0].forEach(F);I(0)
}
function light(x,y,z,c,r,p){I(3);[x,y,z].forEach(F);C(c);F(r);F(p)}
for(let d of [-1,1])for(let block=0;block<3;block++){
 let x=[d*634,-d*2240,d*1720][block],y=[d*1010,d*1260,d*2670][block],c=d<0?0xa25938:0x397b85
 let trim=0xd3c9ac
 if(!block){
 // Curb seams, roadside drainage and edge weeds
 for(let j=-19;j<=19;j++){
  let px=182*j
  box([px,d*317,2],[179,25,7],11,2,0x918d84)
  if(j%4===0){
   box([px,d*287,1],[68,34,3],8,0,0x161719)
   for(let t=-6;t<=6;t++)box([px+5*t,d*287,3],[2,32,2],8,1,0x676461)
  }
  if(abs(px-x)<150||abs(px)<220)continue
  for(let k=0;k<36;k++){
   let u=px+rand()*168-84,v=d*(335+rand()*38)
   for(let b=0;b<5;b++){
    let h=7+rand()*32,r=rand()*TAU
    quad([[u-1,v,0],[u+1,v,0],[u+cos(r)*14+.1,v+sin(r)*14,h],[u+cos(r)*14-.1,v+sin(r)*14,h]],9,1,rand()<.5?0x757345:0x515839)
   }
  }
 }
 let pole=x+d*571,py=d*470
 tube([pole,py,0],[pole,py,648],12,11,3,0x69523a,18,8)
 for(let z of [563,628]){
  box([pole,py,z],[144,13,12],11,3,0x655847)
  for(let j of [-1,1]){
   let u=pole+j*54
   tube([u,py,z],[u,py,z+23],5,8,1,0xa9a59b,12)
   for(let n=0;n<20;n++){
    let pt=t=>[u,py-2140*d*t,z+18-119*sin(PI*t)]
    tube(pt(n/20),pt((n+1)/20),1.3,8,0,0x222126,6)
   }
  }
 }
 tube([pole,py,440],[pole,py-d*145,489],4,8,1,0x776755)
 box([pole,py-d*145,488],[40,84,14],8,0,0x48484a)
 box([pole,py-d*145,480],[35,71,5],2,0,0xffbc72)
 light(pole,py-d*145,435,0xffb366,890,65)
 }
 for(let a of [-1,1]){
  let u=x+a*415,v=y-d*354
  tube([u,v,0],[u,v,307],5,8,0,0x85827b)
  for(let z of [43,151,246])tube([u,v,z],[u,v,z+6],6,8,1,0x514d46)
  for(let j=0;j<12;j++)box([x+a*267,y-d*346,231+j*5],[352,3,1.5],8,1,0x776254)
 }
 for(let k=0;k<19;k++)box([x-414+46*k,y,2],[45,665,4],9,1,0x806249)
 for(let a of [-1,1]){
  for(let j of [-1,1])for(let b=0;b<4;b++)box([x+a*269+123*j+b*13*j,y-d*356,160],[11,9,141],8,1,0x294440)
  box([x+a*272,y-d*365,92],[224,32,8],8,1,trim)
  for(let k=0;k<3;k++)prop('old_military_crate',x+a*342,y-d*421,k*24,4*a*k,1,[79,44,24])
 }
 wall(x+282,y+99,101,315,13,202,c)
 for(let j=0;j<6;j++)box([x+370,y-136,22+j*39],[111,63,6],8,1,0x494842)
 for(let a of [-1,1])box([x+370+a*55,y-136,113],[5,62,224],8,1,0x706e59)
 prop("old_tyre",x+281,y-131,5,72)
 for(let a of [-1,1]){
  wall(x+a*449,y,150,18,698,300,c)
  for(let b of [-1,1]){
   let u=x+a*269,v=y+b*335
   wall(u,v,49,359,18,98,c)
   wall(u,v,260,359,18,80,c)
   for(let sign of [-1,1])wall(u+sign*135,v,159,90,18,122,c)
   for(let dz of [99,219])box([u,v,dz],[192,32,8],8,1,trim)
   for(let n of [-1,0,1])box([u+86*n,v,161],[6,23,120],8,1,trim)
   box([u,v,161],[180,21,6],8,1,trim)
   for(let k=0;k<5;k++)box([u,v+b*11,9+k*19],[359,6,3],8,1,trim)
  }
  wall(x,y+a*335,264,182,18,72,c)
  for(let b of [-1,1])box([x+b*94,y+a*335,115],[9,30,230],8,1,trim)
  box([x+a*405,y-d*429,137],[14,14,274],8,1,trim)
  let e=y+a*404
  quad([[x-496,e,309],[x+496,e,309],[x+496,y,495],[x-496,y,495]],11,3,0x534744)
  for(let n=-480;n<=480;n+=48)tube([x+n,e,310],[x+n,y,496],2,8,0,0x888984,6)
  box([x,e,305],[994,13,19],8,1,trim)
  quad([[x+a*450,y-404,302],[x+a*450,y,495],[x+a*450,y+404,302],[x+a*450,y+404,302]],11,3,c)
 }
 wall(x,y,299,920,713,14,trim)
 box([x,y-d*390,278],[918,146,14],8,1,trim)
 box([x,y-d*420,267],[160,13,8],2,0,0xffb970)
 light(x,y-d*455,232,0xffbf83,570,22)
 light(x,y,245,d<0?0xff9f61:0x87e2ee,500,26)
 for(let j=0;j<3;j++)prop('old_military_crate',x-306,y,24*j,9*j,1,[79,44,24])
 const furniture=(a,b,z,w,h,k,col=0x845a40,l=9,q=1)=>box([x+a,y+b,z],[w,h,k],l,q,col)
 const oak=0x88664b,paint=0xbdb599
 for(let a of [-1,1]){
  furniture(a*430,0,12,7,641,18,paint)
  furniture(a*430,0,282,9,641,13,paint)
  for(let b of [-1,1]){
   for(let n=0;n<8;n++)furniture(a*(365+n*5),b*303,149,6,7,207,n%2?0x8c674f:0x6e4a37,9,2)
   furniture(a*270,b*304,258,290,5,5,0x535754,8)
  }
 }
 // galley with sink and cupboard pulls
 wall(x-398,y,48,59,430,92,oak,9,1)
 furniture(-394,0,97,76,443,8,paint,11,2)
 for(let i=-3;i<=3;i++){
  for(let z of [51,206]){
   furniture(-366,i*61,z,7,58,78,block==2?0x47706b:oak)
   furniture(-360,i*61+19,z+8,3,3,18,0x999997,8,0)
  }
  furniture(-401,i*61,207,59,60,87,oak)
 }
 furniture(-396,-99,101,42,62,3,0x252933,8,0)
 tube([x-420,y-99,99],[x-420,y-99,133],2,16,0,paint)
 tube([x-420,y-99,133],[x-395,y-99,133],2,16,0,paint)
 for(let j=0;j<22;j++){
  let u=x-405+rand()*32,v=y+rand()*146+31
  tube([u,v,101],[u,v,107+rand()*18],3+rand()*3,8,1,[0x918567,0x566559,0x744c42][j%3],9)
 }
 // pooled light and suspended shade
 tube([x-201,y-135,292],[x-201,y-135,214],1.2,8,0,0x473735)
 tube([x-201,y-135,214],[x-201,y-135,195],5,8,1,0x735741,24,25)
 oval([x-201,y-135,195],[11,11,6],2,0,0xffbc73)
 light(x-201,y-135,177,0xffbc73,395,24)
 furniture(211,-129,7,199,235,2,0x955440,9,2)
 for(let a of [-1,1])furniture(211+a*88,-129,8.5,6,221,1,0xb08b61,9,2)
 if(block==1){
  wall(x+241,y-169,32,124,204,50,0x66584b)
  furniture(241,-169,64,127,209,22,0xb1aaa0,9,2)
  oval([x+241,y-230,80],[43,22,10],9,2,paint)
  furniture(241,-119,77,132,116,8,0x61534a,9,2)
 }else{
  wall(x+221,y-189,79,167,85,8,oak,9,1)
  for(let a of [-1,1])for(let b of [-1,1])furniture(221+a*73,-189+b*33,42,7,7,77)
  for(let j=0;j<9;j++)furniture(162+rand()*95,-190+rand()*30,84+j*.48,23,31,.5,paint,9,2)
  furniture(217,86,177,132,8,82,0x332b24)
  furniture(217,81,177,118,4,69,0x838481,10,block)
 }
 for(let j=0;j<21;j++)furniture(365,-183+4*j,39,33,3,23+rand()*11,[0x803634,0x505c55,0xbaa380][j%3])
 if(block)continue
 prop('concrete_road_barrier',-x,d*451,0,14,1,[150,54,80])
 prop('dead_tree_trunk_02',-x,d*1320,-9,22,.88)
 prop('coast_land_rocks_02',-x,d*1584,-17,85,.55)
 for(let n=-7;n<=7;n++)box([n*219,d*199,2],[109,7,1],8,1,0xc9994a)
 for(let j=0;j<23;j++)box([-x+j*19-209,d*995,54],[16,8,108+rand()*7],9,1,0x8f8869)
 for(let z of [27,82])box([-x,d*990,z],[450,9,9],8,1,trim)
 I(2);[-x,d*990,54,450,14,108,0].forEach(F);I(0)
}







function bush(x,y,z,r,h,n){
 for(let j=0;j<n;j++){
  let a=rand()*TAU,w=r*sqrt(rand()),base=[x+w*cos(a),y+w*sin(a),z],top=add(base,[cos(a)*r*.39,sin(a)*r*.39,h*(.39+rand()*.68)])
  tube(base,top,1.35,11,3,0x59402c,4,.31)
  for(let m=0;m<13;m++){
   let t=.24+m*.059,b=a+m*2.4,p=add(base,mul(sub(top,base),t)),L=(1-t*.58)*(12+rand()*26)
   let e=[L*cos(b),L*sin(b),rand()*16-3],v=[-sin(b)*L*.24,cos(b)*L*.24,1],mid=add(p,mul(e,.54))
   quad([p,add(mid,v),add(p,e),sub(mid,v)],9,1,[0x708343,0x385831,0x808238,0x496340,0x916432][Math.floor(rand()*5)])
  }
 }
}
function pine(x,y,h){
 let r=h*.029
 tube([x,y,-12],[x+14,y,h],r,11,3,0x56402e,12,2)
 I(2);[x,y,h*.45,r*1.6,r*1.6,h*.9,0].forEach(F);I(0)
 for(let k=0;k<98;k++){
  let t=Math.max(.29,285/h)+k*(.98-Math.max(.29,285/h))/98,a=k*2.4,root=[x+t*14,y,h*t],L=h*(1.09-t)*(.245+rand()*.11)
  let dir=[cos(a),sin(a),-.1-rand()*.19],end=add(root,mul(dir,L))
  tube(root,end,4.4,11,3,0x513e29,5,.4)
  for(let j=0;j<12;j++)for(let d of [-1,1]){
   let u=j/12,p=add(root,mul(dir,u*L)),q=add(p,mul(dir,L*.24)),f=(1.16-u)*L*(.18+rand()*.23)*d
   let v=[-sin(a)*f,cos(a)*f,-abs(f)*.44]
   let tip=add(add(p,v),[0,0,-rand()*L*.13])
   if(t>.59)quad([p,q,add(q,mul(v,.61)),tip],9,1,[0x26432b,0x35573c,0x42562d,0x465c36][j%4])
   if(t<=.59){
    let dir=unit(sub(tip,p)),across=mul([-dir[1],dir[0],0],3.6)
    for(let g=0;g<4;g++){
     let start=add(p,mul(sub(tip,p),g*.19))
     let far=add(add(start,mul(dir,13+rand()*26)),[cos(a)*rand()*14,sin(a)*rand()*14,-rand()*12])
     quad([start,add(start,across),far,sub(start,across)],9,1,[0x355933,0x587038,0x4f683e,0x304729][g])
     quad([start,add(start,[0,0,4]),far,sub(start,[0,0,3])],9,1,0x345332)
    }
   }
   if(t>.59&&j%2==0){
    let tail=add(tip,[cos(a)*19,sin(a)*19,-rand()*L*.29])
    quad([p,tip,tail,add(p,[0,0,-16])],9,1,0x293f29)
   }
  }
 }
}
for(let d of [-1,1]){
 for(let j=0;j<11;j++)pine(-d*(610+rand()*2570),d*(1870+rand()*1370),620+rand()*610)
 for(let u of [-3120,-1510,1450,3020])pine(u,d*(780+rand()*345),650+rand()*422)
 for(let j=0;j<48;j++){
  let u=rand()*6040-3020
  if(abs(u)<168||abs(u-d*634)<167||abs(u+d*2240)<148)continue
  bush(u,d*(409+rand()*110),1,60,43+rand()*66,16)
 }
 for(let j=0;j<34;j++)bush(-d*(500+rand()*2400),d*(1840+rand()*1300),0,122,140,19)
 for(let x of [-2220,2150])prop('concrete_road_barrier',x,d*470,0,26*d,1,[150,54,80])
}
save('Map5')


