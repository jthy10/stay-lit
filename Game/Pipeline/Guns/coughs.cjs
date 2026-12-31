// Cuts single coughs out of the recordings in cough-sources.txt: CoughM0 to 2 for the men, CoughF0 to 2 for the women.
// Usage: node coughs.cjs RECORDINGS_DIR OUTPUT_DIR. Every m_*.wav and f_*.wav in the folder is searched; the first file by name comes
// first, so the best voice belongs in m_1 and f_1. One voice is used for all three takes when it has three coughs.
// The game plays three takes in a row .34 s apart, so each is short, dry and starts at once. Then run coughs_import.py.
const fs=require('fs'),path=require('path'),[src,dst]=process.argv.slice(2),R=48000;if(!src||!dst){console.log('node coughs.cjs RECORDINGS_DIR OUTPUT_DIR');process.exit(1);}fs.mkdirSync(dst,{recursive:true});
function load(file){ // any plain WAV, 16 to 32 bits, as one channel at 48 kHz
 const b=fs.readFileSync(file);let o=12,f,d;while(o+8<=b.length){const n=b.readUInt32LE(o+4),t=b.toString('latin1',o,o+4);if(t==='fmt ')f=b.subarray(o+8,o+8+n);if(t==='data'){d=b.subarray(o+8,Math.min(b.length,o+8+n));break}o+=8+n+n%2}
 if(!f||!d)throw Error(file+' is not a WAV');let kind=f.readUInt16LE(0);if(kind===65534)kind=f.readUInt16LE(24);const ch=f.readUInt16LE(2),rate=f.readUInt32LE(4),by=f.readUInt16LE(14)/8,n=Math.floor(d.length/ch/by),x=new Float32Array(n);
 for(let i=0;i<n;i++){let s=0;for(let c=0;c<ch;c++){const p=(i*ch+c)*by;s+=kind===3?d.readFloatLE(p):d.readIntLE(p,by)/2**(by*8-1)}x[i]=s/ch}
 const m=Math.floor(n*R/rate),y=new Float32Array(m);for(let i=0;i<m;i++){const p=i*rate/R,j=Math.floor(p);y[i]=x[j]+((x[j+1]||0)-x[j])*(p-j)}return y;
}
const top=(x,a,b)=>{let p=0;for(let i=Math.max(0,a);i<Math.min(x.length,b);i++)p=Math.max(p,Math.abs(x[i]));return p};
// Where each cough begins and ends: loud after it was quiet, or a jump to twice what it was.
function coughs(x){
 const h=Math.round(R*.005),L=[];for(let i=0;i<x.length;i+=h)L.push(top(x,i,i+h));const most=Math.max(...L),out=[];let last=-99;
 for(let i=0;i<L.length;i++){const before=Math.max(...L.slice(Math.max(0,i-12),i),0);if(L[i]>.3*most&&before<.5*L[i]&&i-last>32){last=i;let e=i+20;while(e<L.length&&e-i<92&&Math.max(...L.slice(e,e+8))>.07*most)e++;out.push({at:Math.max(0,i*h-Math.round(R*.006)),n:0,end:e*h})}}
 for(let i=0;i<out.length;i++){out[i].end=Math.min(out[i].end,out[i+1]?out[i+1].at-240:x.length);out[i].n=out[i].end-out[i].at}return out.filter(c=>c.n>R*.09);
}
function save(name,x,c,pitch){
 const n=Math.floor(c.n/pitch),y=new Float32Array(n);for(let i=0;i<n;i++){const p=c.at+i*pitch,j=Math.floor(p);y[i]=(x[j]||0)+((x[j+1]||0)-(x[j]||0))*(p-j)}
 let low=0,was=0;const k=Math.exp(-2*Math.PI*90/R);for(let i=0;i<n;i++){low=k*(low+y[i]-was);was=y[i];y[i]=low*Math.min(1,(i+1)/(.003*R),(n-i)/(.05*R))} // rumble of the room out, soft ends
 const g=.85/Math.max(1e-6,top(y,0,n)),b=Buffer.alloc(44+n*2);b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);b.writeUInt32LE(R,24);b.writeUInt32LE(R*2,28);b.writeUInt16LE(2,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(n*2,40);
 for(let i=0;i<n;i++)b.writeInt16LE(Math.round(y[i]*g*32767),44+i*2);fs.writeFileSync(path.join(dst,name+'.wav'),b);console.log(name,(n/R).toFixed(2)+' s');
}
for(const who of ['m','f']){
 const all=[];for(const f of fs.readdirSync(src).filter(f=>f.toLowerCase().startsWith(who+'_')&&/\.wav$/i.test(f)).sort()){const x=load(path.join(src,f)),c=coughs(x);console.log(f,(x.length/R).toFixed(2)+' s',c.map(q=>(q.at/R).toFixed(2)+'+'+(q.n/R).toFixed(2)).join(' '));for(const q of c)all.push({x,q})}
 if(!all.length){console.log('no cough for '+who);continue}
 for(let i=0;i<3;i++){const {x,q}=all[i%all.length];save('Cough'+who.toUpperCase()+i,x,q,1+[0,-.045,.05][Math.floor(i/all.length)])}
}
