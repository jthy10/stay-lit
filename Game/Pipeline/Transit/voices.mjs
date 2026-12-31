/* The station announcer: joins the spoken phrases, evens them out, then sends them through the station's loudspeakers (after two notes) or the speaker in the car.
   node voices.mjs <phrases dir> <Pipeline/Maps, for Horn/846029.wav decoded> <dry out> <out> [name filter] */
import {R,len,zeros,readWav,writeWav,mono,hp,lp,pk,conv,fade,add,mul,peak,rms,dB,active,sat,comp,level,bands,rnd,setSeed} from './lib.mjs'
import {LINES,SHOUT} from './lines.mjs';import fs from 'fs'
const [PH,MAPS,DRY,OUT,only]=process.argv.slice(2),rd=p=>mono(readWav(p));fs.mkdirSync(DRY,{recursive:true});fs.mkdirSync(OUT,{recursive:true})
/** cut the quiet at both ends, by 5 ms blocks. The lips of "Please" and the breath of "Stand" are 40 dB under the vowels: a higher threshold eats them and leaves "lease" */
const trim=x=>{const n=len(.005),t=active(x)*10**(-42/20);let a=0,b=x.length-n;while(a<b&&rms(x.subarray(a,a+n))<t)a+=n;while(b>a&&rms(x.subarray(b,b+n))<t)b-=n;return fade(x.slice(Math.max(0,a-len(.03)),Math.min(x.length,b+n+len(.04))),.01,.035)}
/** the voice as it is: no lowering, no shaking, no roughness, only an even level. A breath of line hiss, 48 dB down, lies under it: out of dead silence the first consonant is taken for a click, by the recogniser at least */
function dry(n){let y=new Float64Array(0),t=.1;LINES[n].forEach(([,gap],i)=>{let x=trim(rd(PH+'/'+n+'.'+i+'.wav'));x=mul(x,1/active(x));y=add(y,x,t);t=y.length/R+gap})
 y=pk(hp(y,80,2),3000,.7,2);y=comp(mul(y,.12/active(y)),-22,2,.008,.12);y=level(add(y,zeros(.08),y.length/R),-17,.84);setSeed(1987);const h=lp(hp(y.map(()=>rnd()*2-1),300),5000);return fade(add(y,h,0,10**(-65/20)/rms(h)),.03,.06)}
/** the hall: a second of a real tunnel's echo */
const HALL=(()=>{let k=rd(MAPS+'/Horn/846029.wav'),p=0;for(let i=0;i<k.length;i++)if(Math.abs(k[i])>Math.abs(k[p]))p=i;k=k.slice(p,p+len(1.6)).map((v,i,k)=>v*Math.exp(-i/R/.45)*(1-i/k.length));return mul(k,1/Math.sqrt(k.reduce((a,b)=>a+b*b,0)))})()
/** the two notes before a station announcement: struck bars, high then low */
const CHIME=(()=>{const y=zeros(1.6);for(const [t,f] of [[0,659.3],[.42,523.3]])for(let i=0;i<y.length-len(t);i++){const u=i/R;y[i+len(t)]+=Math.min(1,u/.004)*(Math.sin(2*Math.PI*f*u)*Math.exp(-u/(t?.24:.38))+.22*Math.sin(2*Math.PI*f*2.76*u)*Math.exp(-u/.12)+.12*Math.sin(2*Math.PI*f*2*u)*Math.exp(-u/.25))}return fade(mul(y,.36/peak(y)),.001,.3)})()
/** a good ceiling loudspeaker: no deep bass, a little forward, the hiss of s and f kept */
const speaker=(x,lo,hi)=>{x=pk(lp(hp(x,lo,2),hi),1800,.8,2.5);return sat(mul(x,.25/active(x)),1.2)}
const EG=+(process.env.EG??.09)
function town(x){let y=add(add(new Float64Array(0),CHIME,.03,.85),speaker(x,200,8000),1.05);const w=lp(hp(conv(y,HALL),250),3200),z=zeros(y.length/R+.45),g=EG*active(y)/active(w);for(let i=0;i<z.length;i++)z[i]=(y[i]||0)+(w[i]||0)*g;return fade(z,.004,.4)}
function car(x){const v=speaker(x,190,8000);let y=v;for(const [t,g] of [[.0087,-.06],[.0152,.07],[.0236,-.05]])y=add(y,lp(v,2600),t,g);return fade(y,.01,.05)}
for(const n in LINES){if(only&&!n.match(only))continue;const d=dry(n);writeWav(DRY+'/'+n+'.wav',d);const y=level(SHOUT(n)?town(d):car(d),-16,.84);writeWav(OUT+'/'+n+'.wav',y);console.log(n.padEnd(9),(d.length/R).toFixed(1)+'s dry',(y.length/R).toFixed(1)+'s peak',dB(peak(y)).toFixed(1),'speaking',dB(active(y)).toFixed(1),bands(y,[60,300,1000,2000,4000,8000]).join(' '))}
