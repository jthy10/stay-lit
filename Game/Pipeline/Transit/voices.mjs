/* The conductor: joins the spoken phrases, ages and pushes the voice, then sends it through the town's horn loudspeakers or the small speaker in the car.
   node voices.mjs <phrases dir> <dir with Horn/*.wav (decoded) and Sounds/ of Pipeline/Maps> <recordings/wav dir> <dry out> <out> [name filter] */
import {R,len,zeros,readWav,writeWav,mono,resample,vary,hp,lp,pk,bq,conv,stretch,cut,fade,add,mul,peak,rms,dB,active,sat,comp,level,bands,rnd,setSeed} from './lib.mjs'
import {f0} from './voice.mjs';import {LINES,SHOUT} from './lines.mjs';import fs from 'fs'
const [PH,MAPS,REC,DRY,OUT,only]=process.argv.slice(2),rd=p=>mono(readWav(p));fs.mkdirSync(DRY,{recursive:true});fs.mkdirSync(OUT,{recursive:true})
const EG=+(process.env.EG??.36),CK=+(process.env.CK??1),DK=+(process.env.DK??.8);
const env=(x,t)=>{const y=new Float64Array(x.length),a=Math.exp(-1/t/R);let e=0;for(let i=0;i<x.length;i++){e=Math.max(Math.abs(x[i]),e*a);y[i]=e}return y}
const trim=(x,th=.02)=>{const l=peak(x)*th;let a=0,b=x.length-1;while(Math.abs(x[a])<l)a++;while(Math.abs(x[b])<l)b--;return fade(x.slice(Math.max(0,a-len(.02)),Math.min(x.length,b+len(.05))),.012,.045)}
/** runs of speech with at least g seconds of quiet between them */
function runs(x,g=.11){const n=len(.01),t=active(x)*.09,o=[];for(let i=0,q=1e9;i+n<x.length;i+=n){if(rms(x.subarray(i,i+n))>t){if(q>=g*100)o.push([i,i+n]);o.at(-1)[1]=i+n;q=0}else q++}return o}
function call(x,k){const r=runs(x);let y=new Float64Array(0),p=0;r.forEach(([a,b],i)=>{a=Math.max(p,a-len(.02));const e=Math.min(x.length,b+len(.05)),s=x.slice(a,e),m=k[i];let z=s;if(m){const c=Math.floor(s.length*.40),f=len(.02),A=stretch(s.slice(0,c+f),m,.06),B=stretch(s.slice(c),1+(m-1)*.5,.06);z=new Float64Array(A.length-f+B.length);z.set(A.subarray(0,A.length-f));for(let j=0;j<f;j++)z[A.length-f+j]=A[A.length-f+j]*(1-j/f)+B[j]*j/f;z.set(B.subarray(f),A.length)}z=fade(z,.008,.04);y=add(y,z,i?y.length/R+.24:0);p=e});return y}
/** gravel: every other beat of the vocal folds is weaker, more so when he pushes, and the pitch shakes a little */
function old(x,shout,seed){setSeed(seed);const a=rnd()*6,b=rnd()*6;x=vary(x,t=>(shout?.95:.92)*(1+.010*Math.sin(t*x.length/R*2*Math.PI*5.3+a)+.006*Math.sin(t*x.length/R*2*Math.PI*1.7+b)));const f=f0(x),y=new Float64Array(x.length);let ph=0,g=0,h=0,hold=0;for(let i=0;i<x.length;i++){const k=f[Math.min(f.length-1,Math.floor(i/480))],v=k&&k[1]?1:0,p=v?k[1]:110;if(--hold<0){h=rnd()<.6?.5+.5*rnd():.12;hold=len(.09+.16*rnd())}g+=(v*h-g)/2400;ph+=p/2/R;y[i]=x[i]*(1-(shout?.36:.26)*g*(.5+.5*Math.cos(2*Math.PI*ph)))}return y}
function dry(n){const S=SHOUT(n);let y=new Float64Array(0),t=0;LINES[n].forEach(([,gap,o],i)=>{let x=rd(PH+'/'+n+'.'+i+'.wav');x=o?.call?call(trim(x),o.call):trim(x);x=mul(x,1/active(x));y=add(y,x,t);t=y.length/R+gap});y=old(y,S,n.length*77+n.charCodeAt(n.length-1)*13)
 y=hp(y,75,2);if(S){y=pk(y,300,.8,-3);y=pk(y,1500,.7,5);y=pk(y,2900,.9,6)}else{y=pk(y,2600,.8,3)} // a raised voice is brighter, not only louder
 y=mul(y,.12/active(y));y=comp(y,-26,S?5:3.5,.004,.08);y=mul(y,.25/active(y));y=sat(y,S?2.6:1.5);return level(y,-17,.84)}
const TUN=(()=>{let k=rd(MAPS+'/Horn/846029.wav');let p=0;for(let i=0;i<k.length;i++)if(Math.abs(k[i])>Math.abs(k[p]))p=i;k=k.slice(p,p+len(3.6));return k})().map((v,i,k)=>v*Math.exp(-i/R/1.1)*(1-i/k.length)),TUNN=mul(TUN,1/Math.sqrt(TUN.reduce((a,b)=>a+b*b,0)))
const RELAY=(()=>{const x=hp(rd(MAPS+'/Sounds/Breaker.wav'),180);let p=0;for(let i=0;i<x.length;i++)if(Math.abs(x[i])>Math.abs(x[p]))p=i;const y=fade(x.slice(Math.max(0,p-len(.004)),p+len(.11)),.002,.07);return mul(y,1/peak(y))})()
const hum=(s,g)=>{const x=zeros(s);for(let i=0;i<x.length;i++){const t=i/R;x[i]=g*(Math.sin(2*Math.PI*120*t)*.5+Math.sin(2*Math.PI*240*t+1)*.5+Math.sin(2*Math.PI*360*t+2)*.5+Math.sin(2*Math.PI*600*t)*.25)}return x}
/** a horn cannot say s and f: fold those hisses down into the band it has, or half the consonants are lost */
const SG=+(process.env.SG??1.2);const fold=(x,down=2600)=>{const h=lp(hp(x,4000,2),7600);const y=h.map((v,i)=>v*2*Math.cos(2*Math.PI*down*i/R));return add(x,lp(y,5000),0,SG)}
/** an old re-entrant horn: nothing under 350, a bark at 900 and 2100, torn when pushed */
const horn=(x,d)=>{x=fold(x);x=hp(x,350,2);x=lp(x,3400,2);x=pk(x,880,2.2,5);x=pk(x,1450,3,-3);x=pk(x,2150,2.4,6);x=mul(x,.3/active(x));x=sat(x,d);x=lp(hp(x,320),3600,2);return x}
/** the start of a howl: the loop gain creeps over one, somebody backs off */
const howl=(s,f,g)=>{const x=zeros(s);let p=0;for(let i=0;i<x.length;i++){const u=i/x.length;p+=f*(1+.004*Math.sin(u*9))/R;x[i]=g*Math.sin(2*Math.PI*p)*Math.sin(Math.PI*u**.55)**2*(u<1?1:0)}return x}
function town(x,n){setSeed(n.charCodeAt(n.length-1)*31+n.length);const pre=.26
 let v=horn(x,1.7),y=add(new Float64Array(0),v,pre);y=add(y,RELAY.map(q=>q*.5*CK),.03);y=add(y,hum(y.length/R-.02,.012*CK),.05);if(/Board_[46]|Boss_5|Lost|Last_3/.test(n))y=add(y,howl(.28,n[n.length-1]=='6'?1310:1180,.13),pre-.24);y=lp(hp(y,300,1),3800);y=add(y,RELAY.map(q=>q*.35*CK),y.length/R+.02)
 // other horns further off say it again, later, duller, and never over the words: they sink while he speaks
 let w=zeros(y.length/R+1.15);for(const [t,g,c] of [[.093,.34,2600],[.171,.27,2100],[.262,.24,1700],[.388,.20,1350],[.61,.11,1000]]){w=add(w,lp(y,c),t*(1+.03*(rnd()-.5)),g*EG)}
 const far=conv(lp(y,2200),TUNN);w=add(w,far.slice(0,w.length),.03,.42*EG);w=add(w,lp(far,1200).slice(0,Math.max(0,w.length-len(.45))),.45,.22*EG);w=w.slice(0,len(y.length/R+1.15))
 const e=env(y,.11),top=active(y),z=new Float64Array(w.length);let duck=1;for(let i=0;i<w.length;i++){const q=1-DK*Math.min(1,(e[i]||0)/top);duck+=(q-duck)/(q<duck?300:4500);z[i]=(y[i]||0)+w[i]*duck}
 return fade(z,.004,.8)}
const HISS=(()=>{const x=hp(rd(REC+'/349145.wav').slice(len(32),len(34.6)),500);return x})()
function car(x,n){setSeed(n.charCodeAt(n.length-1)*17+n.length*5);const pre=.22;let v=hp(fold(x,2000),430,2);v=lp(v,5600,2);v=pk(v,1150,3,6);v=pk(v,2700,3,5);v=mul(v,.32/active(v));v=sat(v,1.2);v=lp(hp(v,380),5600)
 let y=add(new Float64Array(0),v,pre);y=add(y,RELAY.map(q=>q*.22*CK),.02);const L=y.length/R+.10;y=add(y,lp(hum(L-.06,.007),900),.04);for(let i=0;i<L*7;i++){const m=len(.001+.002*rnd()),q=new Float64Array(m),g=.05*rnd()**2+.008;for(let k=0;k<m;k++)q[k]=(rnd()*2-1)*g*CK*(1-k/m);y=add(y,hp(q,600),rnd()*(L-.05))} // crackle: dirt on the volume knob
 for(const [t,g] of [[.0041,.12],[.0087,-.10],[.0152,.12],[.0236,-.08],[.037,.05]])y=add(y,lp(v,2600),pre+t,g);y=add(y,RELAY.map(q=>q*.18),y.length/R+.01);return fade(y,.004,.05)}
for(const n in LINES){if(only&&!n.match(only))continue;const d=dry(n);writeWav(DRY+'/'+n+'.wav',d);let y=SHOUT(n)?town(d,n):car(d,n);y=level(y,-16,.86);writeWav(OUT+'/'+n+'.wav',y);console.log(n.padEnd(9),(d.length/R).toFixed(1)+'s dry',(y.length/R).toFixed(1)+'s peak',dB(peak(y)).toFixed(1),'speaking',dB(active(y)).toFixed(1),bands(y,[60,300,1000,2000,4000,8000]).join(' '))}
