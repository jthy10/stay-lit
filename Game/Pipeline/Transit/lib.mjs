// Plain sound tools: WAV in and out, sinc resampler, biquads, FFT and convolution, WSOLA time stretch, loops, numbers. Mono Float64 at 48 kHz.
import fs from 'fs'
export const R=48000
export const len=s=>Math.round(s*R), zeros=s=>new Float64Array(len(s))
export function readWav(p){const b=fs.readFileSync(p);let o=12,f,d;while(o+8<=b.length){const id=b.toString('latin1',o,o+4),n=b.readUInt32LE(o+4);if(id=='fmt ')f={t:b.readUInt16LE(o+8),c:b.readUInt16LE(o+10),r:b.readUInt32LE(o+12),b:b.readUInt16LE(o+22)};if(id=='data'){d=b.subarray(o+8,o+8+n);break}o+=8+n+(n&1)}
 const w=f.b/8,N=Math.floor(d.length/w/f.c),ch=[];for(let c=0;c<f.c;c++){const x=new Float64Array(N);for(let i=0;i<N;i++){const q=(i*f.c+c)*w;x[i]=f.b==16?d.readInt16LE(q)/32768:f.b==24?d.readIntLE(q,3)/8388608:f.t==3?d.readFloatLE(q):d.readInt32LE(q)/2147483648}ch.push(x)}return{ch,r:f.r}}
export function writeWav(p,x){const n=x.length,b=Buffer.alloc(44+n*2);b.write('RIFF',0);b.writeUInt32LE(36+n*2,4);b.write('WAVEfmt ',8);b.writeUInt32LE(16,16);b.writeUInt16LE(1,20);b.writeUInt16LE(1,22);b.writeUInt32LE(R,24);b.writeUInt32LE(R*2,28);b.writeUInt16LE(2,32);b.writeUInt16LE(16,34);b.write('data',36);b.writeUInt32LE(n*2,40);let e=0;for(let i=0;i<n;i++){const d=Math.random()-Math.random();b.writeInt16LE(Math.max(-32768,Math.min(32767,Math.round(x[i]*32767+(x[i]?d*.5:0)))),44+i*2)}fs.writeFileSync(p,b)}
export const mono=w=>{const n=w.ch[0].length,y=new Float64Array(n);for(const c of w.ch)for(let i=0;i<n;i++)y[i]+=c[i]/w.ch.length;return resample(y,w.r/R)}
/** step>1 = faster and higher */
export function resample(x,step){if(Math.abs(step-1)<1e-9)return x.slice();const n=Math.floor(x.length/step),y=new Float64Array(n),k=Math.min(1,1/step),W=Math.ceil(16/k);for(let i=0;i<n;i++){const p=i*step,a=Math.floor(p);let s=0,g=0;for(let j=a-W+1;j<=a+W;j++){const t=(p-j)*k,u=(p-j)/W;if(Math.abs(u)>=1)continue;const h=(Math.abs(t)<1e-9?1:Math.sin(Math.PI*t)/(Math.PI*t))*(.5+.5*Math.cos(Math.PI*u));g+=h;if(j>=0&&j<x.length)s+=x[j]*h}y[i]=s/g}return y}
/** resample with a moving speed: f(t in 0..1) = step */
export function vary(x,f){const y=[];let p=0;const n=x.length;while(p<n-3){const a=Math.floor(p),t=p-a,q=i=>x[Math.max(0,Math.min(n-1,i))],A=q(a-1),B=q(a),C=q(a+1),D=q(a+2);y.push(B+.5*t*(C-A+t*(2*A-5*B+4*C-D+t*(3*(B-C)+D-A))));p+=f(p/n)}return Float64Array.from(y)}
export function bq(x,type,f,q=.707,g=0){const A=10**(g/40),w=2*Math.PI*f/R,c=Math.cos(w),s=Math.sin(w),al=s/2/q;let b0,b1,b2,a0,a1,a2;
 if(type=='lp'){b0=b2=(1-c)/2;b1=1-c}else if(type=='hp'){b0=b2=(1+c)/2;b1=-1-c}else if(type=='bp'){b0=al;b1=0;b2=-al}
 if(type=='pk'){b0=1+al*A;b1=a1=-2*c;b2=1-al*A;a0=1+al/A;a2=1-al/A}else if(type=='ls'||type=='hs'){const m=type=='ls'?1:-1,r=2*Math.sqrt(A)*al;b0=A*(A+1-m*(A-1)*c+r);b1=m*2*A*(A-1-m*(A+1)*c);b2=A*(A+1-m*(A-1)*c-r);a0=A+1+m*(A-1)*c+r;a1=-m*2*(A-1+m*(A+1)*c);a2=A+1+m*(A-1)*c-r}else{a0=1+al;a1=-2*c;a2=1-al}
 const y=new Float64Array(x.length);let x1=0,x2=0,y1=0,y2=0;for(let i=0;i<x.length;i++){const v=(b0*x[i]+b1*x1+b2*x2-a1*y1-a2*y2)/a0;x2=x1;x1=x[i];y2=y1;y1=v;y[i]=v}return y}
export const hp=(x,f,n=1)=>{for(let i=0;i<n;i++)x=bq(x,'hp',f);return x}, lp=(x,f,n=1)=>{for(let i=0;i<n;i++)x=bq(x,'lp',f);return x}, pk=(x,f,q,g)=>bq(x,'pk',f,q,g)
export function fft(re,im,inv){const n=re.length;for(let i=1,j=0;i<n;i++){let b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j){let t=re[i];re[i]=re[j];re[j]=t;t=im[i];im[i]=im[j];im[j]=t}}
 for(let L=2;L<=n;L<<=1){const h=L>>1,a=(inv?2:-2)*Math.PI/L,C=new Float64Array(h),S=new Float64Array(h);for(let k=0;k<h;k++){C[k]=Math.cos(a*k);S[k]=Math.sin(a*k)}for(let i=0;i<n;i+=L)for(let k=0;k<h;k++){const p=i+k,q=p+h,r=re[q]*C[k]-im[q]*S[k],m=re[q]*S[k]+im[q]*C[k];re[q]=re[p]-r;im[q]=im[p]-m;re[p]+=r;im[p]+=m}}if(inv)for(let i=0;i<n;i++){re[i]/=n;im[i]/=n}}
const up2=n=>{let m=1;while(m<n)m<<=1;return m}
export function conv(x,k){const n=up2(x.length+k.length),a=new Float64Array(n),b=new Float64Array(n),c=new Float64Array(n),d=new Float64Array(n);a.set(x);c.set(k);fft(a,b);fft(c,d);for(let i=0;i<n;i++){const r=a[i]*c[i]-b[i]*d[i];b[i]=a[i]*d[i]+b[i]*c[i];a[i]=r}fft(a,b,1);return a.slice(0,x.length+k.length-1)}
/** same sound, by times as long (WSOLA) */
export function stretch(x,by,win=.045){if(Math.abs(by-1)<.004)return x.slice();const W=len(win)&~1,H=W>>1,S=len(.012),n=Math.floor(x.length*by),y=new Float64Array(n+W);let want=0,prev=0;const hann=new Float64Array(W);for(let i=0;i<W;i++)hann[i]=.5-.5*Math.cos(2*Math.PI*i/W);
 for(let o=0;o<n;o+=H){let p=Math.round(o/by);if(o){let best=-1e9,bp=p;for(let d=-S;d<=S;d+=2){const q=p+d;if(q<0||q+W>=x.length)continue;let s=0,e=1e-9;for(let i=0;i<H;i+=4){s+=x[q+i]*(x[want+i]||0);e+=x[q+i]**2}s/=Math.sqrt(e);if(s>best){best=s;bp=q}}p=bp}for(let i=0;i<W;i++)y[o+i]+=(x[p+i]||0)*(o==0&&i<H?1:hann[i]);want=p+H}return y.slice(0,n)}
/** pitch by a factor, length kept */
export const pitch=(x,f)=>resample(stretch(x,f),f)
export const cut=(x,a,b,up=.01,down=.05)=>fade(x.slice(len(a),len(b)),up,down)
export function fade(x,up=.005,down=.05){x=x.slice();const u=Math.min(x.length,len(up)),d=Math.min(x.length,len(down));for(let i=0;i<u;i++)x[i]*=.5-.5*Math.cos(Math.PI*i/u);for(let i=0;i<d;i++)x[x.length-1-i]*=.5-.5*Math.cos(Math.PI*i/d);return x}
export function add(x,y,when=0,g=1){const a=len(when);if(a+y.length>x.length){const z=new Float64Array(a+y.length);z.set(x);x=z}for(let i=0;i<y.length;i++)x[a+i]+=y[i]*g;return x}
export const mul=(x,g)=>{const y=new Float64Array(x.length);for(let i=0;i<x.length;i++)y[i]=x[i]*(typeof g=='number'?g:g(i/R,i/x.length));return y}
export const peak=x=>{let m=0;for(const v of x)if(Math.abs(v)>m)m=Math.abs(v);return m}
export const rms=x=>{let s=0;for(const v of x)s+=v*v;return Math.sqrt(s/Math.max(1,x.length))}
export const dB=v=>20*Math.log10(v+1e-9)
/** level of the parts that sound: 50 ms blocks within 18 dB of the loudest ones */
export function active(x){const B=len(.05),e=[];for(let i=0;i<x.length;i+=B)e.push(rms(x.subarray(i,Math.min(x.length,i+B)))**2);const s=e.slice().sort((a,b)=>b-a),top=s[Math.floor(s.length*.05)]||s[0],k=e.filter(v=>v>top*.016);return Math.sqrt(k.reduce((a,b)=>a+b,0)/k.length)}
export const sat=(x,d)=>{const y=new Float64Array(x.length),t=Math.tanh(d);for(let i=0;i<x.length;i++)y[i]=Math.tanh(x[i]*d)/t;return y}
/** feed-forward compressor */
export function comp(x,thr=-24,ratio=4,att=.004,rel=.09){const y=new Float64Array(x.length),a=Math.exp(-1/att/R),r=Math.exp(-1/rel/R);let e=0;for(let i=0;i<x.length;i++){const v=x[i]*x[i];e=v>e?a*e+(1-a)*v:r*e+(1-r)*v;const d=10*Math.log10(e+1e-12)-thr;y[i]=x[i]*(d>0?10**(-d*(1-1/ratio)/20):1)}return y}
/** look-ahead limiter to a ceiling, after bringing the sounding parts to rms dB */
export function level(x,db,ceil=.84,whole=false){let g=10**(db/20)/(whole?rms(x):active(x)),y=mul(x,g);const L=len(.004);for(let pass=0;pass<4;pass++){const need=new Float64Array(y.length+L).fill(1);for(let i=0;i<y.length;i++){const a=Math.abs(y[i]);if(a>ceil){const q=ceil/a;for(let j=Math.max(0,i-L);j<=i;j++)if(q<need[j])need[j]=q}}const rl=Math.exp(-1/.06/R),at=Math.exp(-1/.0012/R);let c=1,o=new Float64Array(y.length);for(let i=0;i<y.length;i++){c=need[i]<c?at*c+(1-at)*need[i]:rl*c+(1-rl)*need[i];o[i]=y[i]*c}y=o;const now=whole?rms(y):active(y),w=10**(db/20)/now;if(w<1.02||pass==3)break;y=mul(y,Math.min(w,1.3))}for(let i=0;i<y.length;i++)if(Math.abs(y[i])>ceil){const s=Math.sign(y[i]),o=Math.abs(y[i])-ceil;y[i]=s*(ceil+.05*Math.tanh(o/.05))}return y}
/** take b-a seconds out of the middle of a recording and hide the seam: the end fades into what came before the start */
export function loop(x,a,s,fadeS=1.5){const A=len(a),n=len(s),F=len(fadeS);if(A<F||A+n>x.length)throw Error('loop needs '+(a+s)+' s and '+fadeS+' before, has '+x.length/R);const y=x.slice(A,A+n);let c=0,p=1e-9,q=1e-9;for(let i=0;i<F;i++){c+=y[n-F+i]*x[A-F+i];p+=y[n-F+i]**2;q+=x[A-F+i]**2}const r=Math.max(0,c/Math.sqrt(p*q));for(let i=0;i<F;i++){const t=(i+.5)/F,u=Math.cos(t*Math.PI/2),v=Math.sin(t*Math.PI/2),k=1/Math.sqrt(1+2*r*u*v);y[n-F+i]=(y[n-F+i]*u+x[A-F+i]*v)*k}return y}
/** run a filter chain over a loop so that its state is already round at the seam */
export const round=(x,f,pre=2)=>{const P=Math.min(x.length,len(pre)),z=new Float64Array(P+x.length);z.set(x.subarray(x.length-P));z.set(x,P);return f(z).slice(P,P+x.length)}
export function bands(x,edges=[20,80,200,500,1000,2000,4000,8000,16000]){const n=8192,p=new Float64Array(n/2);for(let o=0;o+n<=Math.max(n,x.length);o+=n){const a=new Float64Array(n),b=new Float64Array(n);for(let i=0;i<n;i++)a[i]=(x[o+i]||0)*(.5-.5*Math.cos(2*Math.PI*i/n));fft(a,b);for(let i=0;i<n/2;i++)p[i]+=a[i]**2+b[i]**2}const t=p.reduce((a,b)=>a+b,1e-20);return edges.slice(0,-1).map((e,k)=>{let s=0;for(let i=0;i<n/2;i++){const f=i*R/n;if(f>=e&&f<edges[k+1])s+=p[i]}return Math.round(10*Math.log10(s/t+1e-9))})}
/** strongest partials */
export function tones(x,k=6,lo=60){const n=32768,a=new Float64Array(n),b=new Float64Array(n),o=Math.max(0,(x.length-n)>>1);for(let i=0;i<n;i++)a[i]=(x[o+i]||0)*(.5-.5*Math.cos(2*Math.PI*i/n));fft(a,b);const m=[];for(let i=3;i<n/2-3;i++)m[i]=Math.hypot(a[i],b[i]);const r=[];for(let i=Math.ceil(lo*n/R);i<n/2-4;i++)if(m[i]>m[i-1]&&m[i]>=m[i+1]&&m[i]>m[i-2]&&m[i]>m[i+2])r.push([i*R/n,m[i]]);r.sort((a,b)=>b[1]-a[1]);return r.slice(0,k).map(([f,v])=>f.toFixed(0)+'('+dB(v/r[0][1]).toFixed(0)+')').join(' ')}
let seed=1987;export const rnd=()=>((seed=(seed*1103515245+12345)&0x7fffffff)/0x7fffffff), setSeed=s=>{seed=s}
