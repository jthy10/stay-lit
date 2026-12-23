const fs = require('node:fs');
const path = require('node:path');
const directory=process.argv[2], map=fs.readFileSync(process.argv[3]);
const alpha=fs.readFileSync(process.argv[4]);
const rows=[];
let pos=0;
const read=()=>{const v=map.readInt32LE(pos);pos+=4;return v;};
while(pos<map.length){
 const op=read();if(!op)break;
 if(op===1){const layer=read(),bone=read(),color=map.subarray(pos,pos+3).toString('hex');pos+=4;const count=read(),v=pos;pos+=count*32;const indices=read();pos+=indices*4;
  if(layer===11&&bone===0&&((color==='67543b'&&count===22)||(color==='56402e'&&count===26))){
   const segments=count/2-1; const ring=Array.from({length:segments},(_,i)=>[0,1,2].map(k=>map.readFloatLE(v+i*32+4*k)));
   const center=ring.reduce((a,b)=>a.map((x,k)=>x+b[k]/segments),[0,0,0]);
   const h=map.readFloatLE(v+(segments+1)*32+8)-center[2];if(h>400)rows.push([center[0],center[1],h]);
  }
 }else if(op===2)pos+=32;else if(op===3)pos+=24;else if(op===4){pos+=20;const length=read();pos+=length;}else if(op===5)pos+=16;else throw Error(op);
}
if(rows.length<50)throw Error('Unexpected pine count '+rows.length);
fs.writeFileSync(process.argv[5], '// Generated from Blackwood visual trunk locations, in centimeters.\n'+rows.map(r=>'    {'+r.map(x=>x.toFixed(2)).join(',')+'},').join('\n')+'\n');
for(const variant of 'abc'){
 const file=path.join(directory,'Pine_'+variant+'.glb'), b=fs.readFileSync(file), size=b.readUInt32LE(12), j=JSON.parse(b.toString('utf8',20,20+size));
 const data=b.subarray(28+size), offset=(data.length+3)&~3;
 const m=j.materials.find(x=>x.name==='pine_tree_01_twig');if(m.alphaMode==='MASK')continue; m.alphaMode='MASK';m.alphaCutoff=.45;
 const image=j.images[j.textures[m.pbrMetallicRoughness.baseColorTexture.index].source];
 image.bufferView=j.bufferViews.length;j.bufferViews.push({buffer:0,byteOffset:offset,byteLength:alpha.length});
 for(const n of j.nodes)delete n.translation;
 const payload=Buffer.concat([data,Buffer.alloc(offset-data.length),alpha,Buffer.alloc((4-alpha.length%4)%4)]);j.buffers[0].byteLength=payload.length;
 const json=Buffer.from(JSON.stringify(j)), padded=Buffer.alloc((json.length+3)&~3,32);json.copy(padded);
 const head=Buffer.alloc(20),bin=Buffer.alloc(8);head.writeUInt32LE(0x46546c67,0);head.writeUInt32LE(2,4);head.writeUInt32LE(28+padded.length+payload.length,8);head.writeUInt32LE(padded.length,12);head.writeUInt32LE(0x4e4f534a,16);bin.writeUInt32LE(payload.length,0);bin.writeUInt32LE(0x004e4942,4);
 fs.writeFileSync(file,Buffer.concat([head,padded,bin,payload]));
}
console.log(rows.length+' pine locations');