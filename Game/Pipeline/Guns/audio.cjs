// Cuts the licensed field recordings listed in audio-sources.txt into game one-shots.
// Usage: node audio.cjs RECORDINGS_DIR OUTPUT_DIR. Nothing here is synthesized: shots are
// recorded close-mic bodies layered over the same recordings' own tails.
const fs=require('fs'),path=require('path'),[src,dst]=process.argv.slice(2),R=48000;fs.mkdirSync(dst,{recursive:true});
const cache={};
function load(name){
 if(cache[name])return cache[name];
 const b=fs.readFileSync(path.join(src,name+'.wav'));let o=12,f,d;
 while(o+8<=b.length){const n=b.readUInt32LE(o+4),t=b.toString('latin1',o,o+4);if(t==='fmt ')f=b.subarray(o+8,o+8+n);if(t==='data'){d=b.subarray(o+8,Math.min(b.length,o+8+n));break}o+=8+n+n%2}
 const ch=f.readUInt16LE(2),rate=f.readUInt32LE(4),by=f.readUInt16LE(14)/8,n=Math.floor(d.length/ch/by),step=Math.round(rate/R),m=Math.floor(n/step);
 const out=[0,1].map(c=>{const a=new Float32Array(m),k=Math.min(c,ch-1);for(let i=0;i<m;i++){let s=0;for(let j=0;j<step;j++)s+=d.readIntLE(((i*step+j)*ch+k)*by,by);a[i]=s/step/2**(by*8-1)}return a});
 return cache[name]=out;
}
const cut=(name,from,len,fadeIn=.0008,fadeOut=.03)=>load(name).map(a=>{const n=Math.round(len*R),s=Math.round(from*R),q=new Float32Array(n);for(let i=0;i<n;i++)q[i]=(a[s+i]||0)*Math.min(1,(i+1)/(fadeIn*R),(n-i)/(fadeOut*R));return q});
// First sample of the crack at or after a time.
function onset(name,near,window=.12){const a=load(name)[0],s=Math.round(near*R),e=Math.min(a.length,s+window*R);let p=0;for(let i=s;i<e;i++)p=Math.max(p,Math.abs(a[i]));for(let i=s;i<e;i++)if(Math.abs(a[i])>p*.25)return Math.max(0,i/R-.0015);return near}
function shots(name,floor=.45,gap=.12){const a=load(name)[0],h=48,L=[];for(let i=0;i+h<a.length;i+=h){let p=0;for(let j=i;j<i+h;j++)p=Math.max(p,Math.abs(a[j]));L.push(p)}const top=Math.max(...L),r=[];for(let i=1;i<L.length;i++){const before=Math.max(.02,...L.slice(Math.max(0,i-12),i-1));if(L[i]>top*floor&&L[i]>before*1.8&&(!r.length||i/1000-r.at(-1)>gap))r.push(i/1000-.0015)}return r}
const mix=(...layers)=>{const n=Math.max(...layers.map(([x,,d=0])=>x[0].length+Math.round(d*R)));return[0,1].map(c=>{const q=new Float32Array(n);for(const[x,g,d=0]of layers){const s=Math.round(d*R);for(let i=0;i<x[c].length;i++)q[s+i]+=x[c][i]*g}return q})};
const drive=(x,k)=>x.map(a=>a.map(v=>Math.tanh(v*k)/Math.tanh(k)));
// Low shelf: brings the chest thump of the recording forward.
const thump=(x,g,hz=130)=>x.map(a=>{let l=0;const k=1-Math.exp(-2*Math.PI*hz/R);return a.map(v=>{l+=k*(v-l);return v+l*g})});
const dull=(x,hz)=>x.map(a=>{let l=0,m=0;const k=1-Math.exp(-2*Math.PI*hz/R);return a.map(v=>{l+=k*(v-l);m+=k*(l-m);return m})});
const pitch=(x,k)=>x.map(a=>{const n=Math.floor(a.length/k),q=new Float32Array(n);for(let i=0;i<n;i++){const p=i*k,j=Math.floor(p);q[i]=a[j]+(a[Math.min(j+1,a.length-1)]-a[j])*(p-j)}return q});
const norm=(x,p=1)=>{let m=1e-6;for(const a of x)for(const v of a)m=Math.max(m,Math.abs(v));return x.map(a=>a.map(v=>v*p/m))};
function save(name,x,peak=.9,mono=false){
 x=norm(x,peak);const ch=mono?1:2,n=x[0].length,b=Buffer.alloc(44+n*ch*2);b.write('RIFF');b.writeUInt32LE(b.length-8,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(ch,22);b.writeUInt32LE(R,24);b.writeUInt32LE(R*ch*2,28);b.writeUInt16LE(ch*2,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(n*ch*2,40);
 for(let i=0;i<n;i++)if(mono)b.writeInt16LE(Math.round((x[0][i]+x[1][i])*16383),44+i*2);else for(let c=0;c<2;c++)b.writeInt16LE(Math.round(x[c][i]*32767),44+i*4+c*2);
 fs.writeFileSync(path.join(dst,name+'.wav'),b);console.log(name,(n/R).toFixed(2));
}
const body=(name,t,len)=>cut(name,t,len,.0004,len*.55);
{ // Pistol: Glock 18, close; M1911 in a warehouse for the indoor tail.
 const near=shots('glock_near'),far=shots('glock_far',.4),room=[6.88,15.71,22.75,30.52,37.8,44.86].map(t=>onset('m1911_room',t-.06,.2));console.log('glock',near.length,far.length);
 for(let i=0;i<5;i++)save('ShotPistol'+i,drive(thump(mix([norm(body('glock_near',near[i%near.length],.19)),1],[norm(body('m1911_room',room[i],.16)),.42]),.9),1.7),.95);
 const last=near.at(-1);for(let i=0;i<2;i++)save('TailOutPistol'+i,mix([norm(cut('glock_near',last+.03+i*.01,1.5,.02,.9)),.8],[norm(cut('glock_far',far.at(-1)+.02,1.7,.02,1)),.55+.25*i]),.55);
 for(let i=0;i<2;i++)save('TailInPistol'+i,cut('m1911_room',room[i*2+1]+.03,2,.02,1.1),.7);
 for(let i=0;i<3;i++)save('FarPistol'+i,cut('glock_far',far[i?Math.max(0,far.length-1-i):far.length-1],i?.2:1.4,.0005,i?.06:.8),.85,true);
}
{ // Shotgun: 12 gauge slug and buck outdoors; Remington 870 in a warehouse.
 const room=[22.25,28.98,34.4,38.57,43.13,46.7].map(t=>onset('r870_room',t-.06,.2)),out=[onset('sg_slug',0,.3),onset('sg_eject',0,.3)];
 for(let i=0;i<4;i++)save('ShotShotgun'+i,drive(thump(mix([norm(body(i%2?'sg_eject':'sg_slug',out[i%2],.42)),1],[norm(body('r870_room',room[i],.36)),.7]),1.25,110),2.2),.98);
 save('TailOutShotgun0',cut('sg_slug',out[0]+.05,2.8,.03,1.6),.72);save('TailOutShotgun1',cut('sg_eject',out[1]+.05,1.9,.03,1),.72);
 for(let i=0;i<2;i++)save('TailInShotgun'+i,cut('r870_room',room[i*3+1]+.06,2.3,.03,1.2),.82);
 for(let i=0;i<2;i++)save('FarShotgun'+i,dull(cut(i?'sg_eject':'sg_slug',out[i],1.8,.0005,1.1),2600),.9,true);
}
{ // Rifle: M4 outdoors with an L85 close layer; HK416 indoors for the tail.
 const m4=[1.03,6.48,10.06].map(t=>onset('m4_ext',t-.06,.2)),l85=shots('l85_near',.5,.15),hk=onset('hk416_room',3.75,.2);console.log('l85',l85.map(x=>x.toFixed(2)).join());
 for(let i=0;i<6;i++)save('ShotRifle'+i,drive(thump(mix([norm(body('m4_ext',m4[i%3],.2)),1],[norm(body('l85_near',l85[i%l85.length],.15)),.62]),.75,150),1.9),.95);
 for(let i=0;i<2;i++)save('TailOutRifle'+i,cut('m4_ext',m4[i]+.03,1.9,.02,1.1),.62);
 save('TailInRifle0',cut('hk416_room',hk+.03,1.5,.02,.9),.75);save('TailInRifle1',pitch(cut('hk416_room',hk+.035,1.5,.02,.9),.96),.75);
 for(let i=0;i<3;i++)save('FarRifle'+i,dull(cut('m4_ext',m4[i],1.3,.0005,.8),3200),.85,true);
}
const clip=(n,f,a,b,p=.8,k=1,mono=false)=>save(n,k===1?cut(f,a,b-a,.003,.04):pitch(cut(f,a,b-a,.003,.04),k),p,mono);
clip('MagOutRifle','g36_mag',4.10,4.48,.6);clip('MagInRifle','g36_mag',6.34,7.02,.72);clip('BoltRifle','ar_handle',5.24,5.86,.8);
clip('MagOutPistol','g36_mag',18.24,18.62,.5,1.16);clip('MagInPistol','g36_mag',15.62,16.32,.62,1.2);clip('SlidePistol','tmp_dry',.12,.74,.75);
clip('ShellIn0','sg_load',.48,.78,.55);clip('ShellIn1','mag_unload',2.06,2.44,.55);clip('ShellIn2','mag_unload',.2,.56,.55);clip('ShellIn3','mag_unload',2.82,3.16,.55);
clip('Pump0','sg_pump',.03,.46,.8);clip('Pump1','sg_pump',1.03,1.48,.8);clip('Pump2','sg_load',2.52,3.1,.8);
clip('Dry0','tmp_dry',6.9,7.04,.5);clip('Dry1','tmp_dry',14.6,14.74,.5);clip('Dry2','tmp_dry',1.96,2.1,.5);clip('Draw','ar_handle',.03,.4,.35);
[.17,2.32,4.8,7.97].forEach((t,i)=>clip('Case'+i,'case_9mm',t,t+.75,.6,1,true));clip('CaseWood0','case_wood',0,.8,.55,1,true);clip('CaseWood1','case_wood',1.57,2.4,.55,1,true);
clip('Shell0','shell_conc',0,.85,.6,1,true);clip('Shell1','shell_lino',0,.85,.6,1,true);
clip('HitStone0','imp_brick',0,.3,.8,1,true);clip('HitStone1','imp_rock',.5,1.1,.8,1,true);clip('HitMetal0','imp_metal',0,.7,.75,1,true);clip('HitMetal1','imp_metal',0,.7,.75,1.13,true);
clip('HitDirt0','imp_dirt',.3,.9,.8,1,true);clip('HitDirt1','imp_dirt',.3,.9,.8,.9,true);clip('HitGlass0','imp_glass',.1,1.1,.7,1,true);
{const t=onset('imp_wood',0,3);clip('HitWood0','imp_wood',t,t+.5,.8,1,true);clip('HitWood1','imp_wood',t,t+.5,.8,1.18,true)}
clip('HitFlesh0','imp_flesh',.18,.75,.85,1,true);clip('HitFlesh1','imp_body',0,.45,.85,1,true);save('HitFlesh2',mix([cut('imp_flesh',.18,.5),.8],[cut('gore_punch',0,.45),.8]),.85,true);
save('HitHead0',mix([norm(cut('gore_crunch',.62,.6)),.9],[norm(cut('imp_flesh',.18,.5)),.8]),.9,true);save('HitHead1',mix([norm(cut('gore_crunch',1.42,.36)),.9],[norm(cut('gore_squish',1.25,.6)),.8]),.9,true);
clip('Feed0','gore_squish',3.4,5.6,.5,1,true);clip('Feed1','gore_squish',7.2,9.6,.5,1,true);clip('Feed2','gore_squish',9.4,11.4,.5,1,true);
clip('Alert0','z_rage',0,2.2,.85,1,true);clip('Alert1','z_monster',4.85,7,.85,1,true);clip('Alert2','z_female',.1,2.3,.85,.92,true);clip('Alert3','z_ag32',2.6,4.8,.85,1,true);
clip('Pain0','z_ag02',1,2,.75,1.05,true);clip('Pain1','z_groan_low',0,1.1,.75,1.12,true);clip('Pain2','z_ag34',2,3,.75,1,true);
clip('Death0','z_groan_low',0,1.3,.8,.9,true);clip('Death1','z_hiss',0,1.6,.75,.86,true);clip('Death2','z_groan_c',.6,1.7,.8,.82,true);
clip('Idle0','z_groan_b',0,1.7,.6,.84,true);clip('Idle1','z_hiss',0,1.6,.5,.75,true);clip('Idle2','z_groan_c',0,1.7,.6,.8,true);clip('Idle3','z_monster',0,2.2,.5,.9,true);
save('HordeCall',dull(pitch(cut('z_monster',4.85,3.5,.01,1.2),.8),1500),.8);
