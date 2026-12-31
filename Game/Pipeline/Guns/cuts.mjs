// The reward sound is one recording, Stings/RewardRiff.wav, picked by the owner. It is original (played by a program, in D minor at 150 beats
// a minute) and must stay exactly as it is. This only cuts the short one out of it, for the things that happen often.
//   node cuts.mjs [preview.wav]
// Import Stings/*.wav with STAYLIT_SOUNDS_ONLY=1 and arsenal.py. The last chord of the riff lands 1.20 s in; keep "lands" in step with HitTime() in UI/FeatScreens.inl.
import fs from 'fs';import path from 'path';import {fileURLToPath} from 'url';
const here=path.join(path.dirname(fileURLToPath(import.meta.url)),'Stings'),src=fs.readFileSync(path.join(here,'RewardRiff.wav')),SR=48000,n=(src.length-44)/4;
if(src.readUInt32LE(24)!==SR||src.readUInt16LE(22)!==2||src.toString('latin1',36,40)!=='data')throw 'RewardRiff.wav is not what it was';
const at=(i,c)=>i>=0&&i<n?src.readInt16LE(44+i*4+c*2):0;
// from, to: seconds in the riff. out: length of the fade at the end.
const CUTS={RewardLong:{from:.795,to:2.35,out:1.0}}; // lands .405 in
function wav(file,frames,get){const b=Buffer.alloc(44+frames*4);src.copy(b,0,0,44);b.writeUInt32LE(b.length-8,4);b.writeUInt32LE(frames*4,40);for(let i=0;i<frames;i++)for(const c of[0,1])b.writeInt16LE(Math.round(get(i,c)),44+i*4+c*2);fs.writeFileSync(file,b)}
const made=Object.entries(CUTS).map(([name,k])=>{const a=Math.round(k.from*SR),len=Math.round((k.to-k.from)*SR),f=Math.round(k.out*SR),g=i=>(k.from?Math.min(1,i/96):1)*(.5-.5*Math.cos(Math.PI*Math.min(1,(len-i)/f))),get=(i,c)=>i<len?at(a+i,c)*g(i):0;wav(path.join(here,name+'.wav'),len,get);
 let pk=0,end=0;for(let i=0;i<len;i++){const v=Math.abs(get(i,0));pk=Math.max(pk,v);if(i>len-48)end=Math.max(end,v)}console.log(name,(len/SR).toFixed(2)+' s','peak',(pk/32768).toFixed(2),'last ms',(end/32768).toFixed(5));return{name,len,get}});
if(process.argv[2]){let t=0;const list=[];for(const m of[...made,...made]){list.push({...m,at:Math.round(t*SR)});console.log('preview',t.toFixed(1),m.name);t+=m.len/SR+1}wav(process.argv[2],Math.round((t-.5)*SR),(i,c)=>{for(const m of list)if(i>=m.at&&i<m.at+m.len)return m.get(i-m.at,c);return 0})}
// Where the riff is struck, measured: sudden rises in loudness.
let e=[];for(let i=0;i+240<n;i+=240){let s=0;for(let k=i;k<i+240;k++)s+=((at(k,0)+at(k,1))/65536)**2;e.push(10*Math.log10(s/240+1e-7))}console.log('struck at',e.map((v,i)=>i>1&&v-Math.max(e[i-1],e[i-2])>2.5?(i*.005).toFixed(3)+'(+'+(v-e[i-1]).toFixed(0)+')':'').filter(Boolean).slice(0,24).join(' '));
