// Rebuild Hand3.bin for shell-by-shell loading: the primitive hands are replaced with the rifle's
// gloves, the fore-end slides (bone 3), the left hand is bone 1 and carries a shell on bone 2.
// node shotgun.cjs ORIGINAL_Hand3.bin Hand5.bin OUT_Hand3.bin
const fs=require('fs'),[,,shotgun,rifle,dest]=process.argv
function read(file){
 const b=fs.readFileSync(file);let o=0;const I=()=>b.readInt32LE((o+=4)-4),parts=[]
 for(let op=I();op;op=I()){
  const start=o-4
  if(op==1){
   const l=I(),bone=I(),col=b.subarray(o,o+4);o+=4;const v=[],n=I()
   for(let i=0;i<n;i++){v.push([]);for(let k=0;k<8;k++){v[i].push(b.readFloatLE(o));o+=4}}
   const idx=[];for(let k=I();k>0;k--)idx.push(I())
   const lo=[0,1,2].map(k=>Math.min(...v.map(p=>p[k]))),hi=[0,1,2].map(k=>Math.max(...v.map(p=>p[k])))
   parts.push({l,bone,col:Buffer.from(col),v,idx,lo,hi})
  }else if(op==4){o+=20;const n=I();o+=n;parts.push({raw:b.subarray(start,o)})}
  else throw Error('op '+op)
 }
 return parts
}
const move=(p,d,bone)=>({...p,bone,v:p.v.map(q=>[q[0]+d[0],q[1]+d[1],q[2]+d[2],...q.slice(3)])})
const gun=[],hands=read(rifle).filter(p=>p.l==9)
for(const p of read(shotgun)){
 if(p.l==9)continue
 if(p.l==16&&p.v.length==204)continue // stand-in fingers
 if(p.l==16&&p.lo[0]>25&&p.hi[0]<50.2)p.bone=3
 gun.push(p)
}
for(const h of hands)gun.push(move(h,h.bone==1?[2,0,-.4]:[-10,0,-.6],h.bone))
// a twelve gauge shell held at the fingertips
function tube(x0,x1,r,l,col,cap){
 const v=[],idx=[],m=18
 for(let i=0;i<=m;i++)for(const x of [x0,x1]){const a=i/m*2*Math.PI,y=Math.cos(a),z=Math.sin(a);v.push([x,-1+y*r,1.1+z*r,0,y,z,.2+.05*i/m,x==x0?.2:.25])}
 for(let i=0;i<m;i++)idx.push(2*i,2*i+1,2*i+2,2*i+1,2*i+3,2*i+2)
 for(const [x,n] of [[x0,-1],[x1,1]]){const s=v.length;v.push([x,-1,1.1,n,0,0,.22,.22]);for(let i=0;i<=m;i++){const a=i/m*2*Math.PI;v.push([x,-1+Math.cos(a)*r,1.1+Math.sin(a)*r,n,0,0,.22,.22]);if(i)idx.push(s,s+i,s+i+1)}}
 return{l,bone:2,col:Buffer.from(col),v,idx}
}
gun.push(tube(34,36.2,1.08,16,[182,122,83,255]),tube(36.2,41,1.0,0,[122,20,15,255]))
const out=[],I=n=>{const b=Buffer.alloc(4);b.writeInt32LE(n);out.push(b)},F=n=>{const b=Buffer.alloc(4);b.writeFloatLE(n);out.push(b)}
for(const p of gun){if(p.raw){out.push(p.raw);continue}I(1);I(p.l);I(p.bone);out.push(p.col);I(p.v.length);p.v.forEach(q=>q.forEach(F));I(p.idx.length);p.idx.forEach(I)}
I(0);fs.writeFileSync(dest,Buffer.concat(out));console.log('parts',gun.length,'pump',gun.filter(p=>p.bone==3).length)
