/* Export Blackwood's unchanged visual triangles as glTF static-mesh inputs.
 * The game's original Ward map remains the authoritative collision/light data.
 */
const fs = require('node:fs');
const path = require('node:path');
const source = process.argv[2];
const output = process.argv[3];
if (!source || !output) throw Error('Usage: node export-meshes.cjs Map6.bin output');
const data = fs.readFileSync(source);
const layers = new Map();
const selected = new Set([11]);
let pos = 0;
const i32 = () => { const v = data.readInt32LE(pos); pos += 4; return v; };
const f32 = (at) => data.readFloatLE(at);
while (pos < data.length) {
    const op = i32();
    if (!op) break;
    if (op === 1) {
        const layer = i32(), bone = i32(), color = pos;
        pos += 4;
        const count = i32(), verts = pos;
        pos += count * 32;
        const indices = i32(), indexData = pos;
        pos += indices * 4;
        if (!selected.has(layer) || bone !== 0) continue;
        const rgb=data.subarray(color,color+3).toString("hex"); const key = rgb === "81806a" ? "forrest_ground_03" : ["6e5140","485957","77574d","5c6058"].includes(rgb) ? "weathered_peeling_timber" : ["a25938","397b85"].includes(rgb) ? "weathered_planks" : rgb === "7e7a6c" ? "wood_planks" : ["67543b","594936","56402e","513e29"].includes(rgb) ? "pine_bark" : "Original"; if (!layers.has(key)) layers.set(key, {groups: [], verts: 0, indices: 0});
        const batch = layers.get(key);
        batch.groups.push({color, count, verts, indices, indexData});
        batch.verts += count;
        batch.indices += indices;
    } else if (op === 2) pos += 32;
    else if (op === 3) pos += 24;
    else if (op === 4) { pos += 20; const count = i32(); pos += count; }
    else if (op === 5) pos += 16;
    else throw Error(`Invalid opcode ${op} at ${pos}`);
}
fs.mkdirSync(output, {recursive:true});
for (const [layer, batch] of layers) {
    const name = 'SM_' + layer;
    const positions = Buffer.allocUnsafe(batch.verts * 12);
    const normals = Buffer.allocUnsafe(batch.verts * 12);
    const uv = Buffer.allocUnsafe(batch.verts * 8);
    const colors = Buffer.allocUnsafe(batch.verts * 4);
    const indices = Buffer.allocUnsafe(batch.indices * 4);
    let vertex = 0, index = 0;
    const min = [Infinity,Infinity,Infinity], max = [-Infinity,-Infinity,-Infinity];
    for (const group of batch.groups) {
        for (let v = 0; v < group.count; v++) {
            const t = group.verts + v * 32;
            const p = [f32(t)*.01, f32(t+8)*.01, f32(t+4)*.01];
            const n = [f32(t+12), f32(t+20), f32(t+16)];
            for (let k=0;k<3;k++) {
                positions.writeFloatLE(p[k],vertex*12+k*4);
                normals.writeFloatLE(n[k],vertex*12+k*4);
                min[k] = Math.min(min[k],p[k]); max[k] = Math.max(max[k],p[k]);
            }
            uv.writeFloatLE(layer === "Original" ? f32(t+24) : layer === "forrest_ground_03" || Math.abs(n[1])>.8 ? p[0]/2 : (Math.abs(n[0])>Math.abs(n[2])?p[2]:p[0])/1.5, vertex*8);
            uv.writeFloatLE(layer === "Original" ? f32(t+28) : layer === "forrest_ground_03" || Math.abs(n[1])>.8 ? p[2]/2 : p[1]/1.5, vertex*8+4);
            data.copy(colors,vertex*4,group.color,group.color+4);
            colors[vertex*4+3]=255;
            vertex++;
        }
        const base = vertex-group.count;
        for (let k=0;k<group.indices;k+=3) {
            const a = data.readInt32LE(group.indexData+k*4);
            let b = data.readInt32LE(group.indexData+k*4+4);
            let c = data.readInt32LE(group.indexData+k*4+8);
            if (a===b || a===c || b===c) continue;
            if ([a,b,c].some(v=>v<0||v>=group.count)) throw Error('Index outside group');
            const edge = (z)=>[0,1,2].map(axis=>f32(group.verts+z*32+axis*4)-f32(group.verts+a*32+axis*4));
            const u=edge(b),v=edge(c),n=[0,1,2].map(axis=>f32(group.verts+a*32+12+axis*4));
            const normalDot=(u[1]*v[2]-u[2]*v[1])*n[0]+(u[2]*v[0]-u[0]*v[2])*n[1]+(u[0]*v[1]-u[1]*v[0])*n[2];
            if(normalDot>0) [b,c]=[c,b];
            for(const z of [a,b,c]) indices.writeUInt32LE(base+z,index++*4);
        }
    }
    const buffers=[positions,normals,uv,colors,indices.subarray(0,index*4)];
    let offset=0;
    const views=buffers.map((b,k)=>{const view={buffer:0,byteOffset:offset,byteLength:b.length,target:k===4?34963:34962};offset+=b.length;return view;});
    const gltf={
        asset:{version:'2.0',generator:'Stay Lit Blackwood visual conversion'},
        buffers:[{byteLength:offset}],bufferViews:views,
        accessors:[
            {bufferView:0,componentType:5126,count:vertex,type:'VEC3',min,max},
            {bufferView:1,componentType:5126,count:vertex,type:'VEC3'},
            {bufferView:2,componentType:5126,count:vertex,type:'VEC2'},
            {bufferView:3,componentType:5121,normalized:true,count:vertex,type:'VEC4'},
            {bufferView:4,componentType:5125,count:index,type:'SCALAR'}
        ],
        meshes:[{name,primitives:[{attributes:{POSITION:0,NORMAL:1,TEXCOORD_0:2,COLOR_0:3},indices:4,mode:4}]}],
        nodes:[{mesh:0,name}],scenes:[{nodes:[0]}],scene:0
    };
    const json=Buffer.from(JSON.stringify(gltf));
    const padded=Buffer.alloc((json.length+3)&~3,32);json.copy(padded);
    const header=Buffer.alloc(20);header.writeUInt32LE(0x46546c67,0);header.writeUInt32LE(2,4);header.writeUInt32LE(20+padded.length+8+offset,8);header.writeUInt32LE(padded.length,12);header.writeUInt32LE(0x4e4f534a,16);
    const bin=Buffer.alloc(8);bin.writeUInt32LE(offset,0);bin.writeUInt32LE(0x004e4942,4);
    fs.writeFileSync(path.join(output,name+'.glb'),Buffer.concat([header,padded,bin,...buffers]));
    console.log(name,vertex,'vertices',index/3,'triangles');
}
