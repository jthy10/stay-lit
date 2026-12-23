// Generate a jointed emergency responder in centimeters. +X faces forward.
const fs=require('fs'),buf=Buffer.alloc(5000000)
let at=0
function i(n){at=buf.writeInt32LE(n,at)}
function f(n){at=buf.writeFloatLE(n,at)}
function joint(j,x,y,z){i(5);i(j);[x,y,z].forEach(f)}
const black=0x060809,cloth=0x101918,orange=0x994000,metal=0x383d40,light=0x0eaec6
function shape(j,x,y,z,a,b,c,color=black,p=0.75,glow=false){
 const n=20,m=12,idx=[]
 i(1);i(glow?2:0);i(j);i(((color&255)<<16)+(color&65280)+(color>>16));i((m+1)*(n+1))
 const pow=(x,e)=>Math.sign(x)*Math.abs(x)**e
 for(let r=0;r<=m;r++)for(let k=0;k<=n;k++){
  const h=(r/m-.5)*Math.PI,t=2*Math.PI*k/n,u=Math.cos(h)*Math.cos(t),v=Math.cos(h)*Math.sin(t),w=Math.sin(h)
  let normal=[pow(u,2-p)/a,pow(v,2-p)/b,pow(w,2-p)/c],l=Math.hypot(...normal)
  ;[x+a*pow(u,p),y+b*pow(v,p),z+c*pow(w,p),...normal.map(e=>e/l),k/n,r/m].forEach(f)
  let s=r*(n+1)+k
  if(r&&k)idx.push(s-n-2,s,s-n-1,s-n-2,s-1,s)
 }
 i(idx.length);idx.forEach(i)
}
joint(1,0,0,98);joint(2,0,0,150)
shape(0,0,0,91,14,18,14,cloth)
shape(1,0,0,123,14,21,29,orange)
shape(1,0,0,123,16,20,22,cloth,.48)
shape(1,-16,0,124,9,17,24,black,.48)
shape(1,-24,0,132,2,14,2,light,.4,true)
shape(1,0,0,99,16,20,5,black,.5)
shape(2,0,0,164,13,12,16,cloth)
shape(2,0,0,173,15,14,9,orange)
shape(2,2,0,170,16,15,2,black)
shape(2,11,0,165,4,12,5,black,.5)
shape(2,15,0,165,1,10,3,0x142935,.6)
shape(2,12,0,156,6,8,7,black)
shape(2,18,0,157,2,4,4,metal)
for(let s of [-1,1]){
 let j=s<0?3:7
 joint(j,0,s*10,88);joint(j+1,1,s*10,49)
 joint(j+2,0,s*23,139);joint(j+3,3,s*24,110)
 shape(j,0,10*s,70,11,10,24,cloth)
 shape(j,-1,18*s,71,7,4,9,black,.48)
 shape(j+1,0,10*s,31,9,8,22,cloth)
 shape(j+1,7,10*s,48,5,8,10,black)
 shape(j+1,0,10*s,16,10,8,12)
 shape(j+1,5,10*s,7,16,9,7,black,.63)
 shape(j+1,5,10*s,3,16.2,9.2,3,0x030405,.45)
 shape(j+2,1,23*s,127,9,8,19,orange)
 shape(j+2,1,23*s,127,9.4,8.4,3,metal,.6)
 shape(j+2,1,23*s,127,9.6,8.6,1,light,.6,true)
 shape(j+3,3,24*s,100,8,7,16,cloth)
 shape(j+3,3,24*s,84,6,5,8)
 shape(2,10,8*s,156,5,5,5,metal)
 shape(1,0,12*s,139,14,4,13,black,.65)
 shape(1,15,10*s,118,5,8,10,black,.35)
 shape(1,19,10*s,123,1.5,8,3,cloth,.35)
 shape(1,16,10*s,136,1,6,1,light,.45,true)
}
i(0);fs.writeFileSync(process.argv[2],buf.subarray(0,at))
