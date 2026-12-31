// Forges the reward emblems: a metal plate for each tier and a raised figure for each thing that can be earned.
//   node emblems.mjs <Content/Ward/UI/Feats> <Content/Ward/UI/Rewards> [sheet.png]
// The figures are the flat ones feats.py draws, plus a few new ones below. Everything is lit from height, as real metal would be.
// plateN.png: the plate in colour. maskN.png: its outline in white, for when it is still glowing. fire3.png: the cracks in the
// Blackout plate. <name>.png: the figure in grey, tinted by the game. Tiers: 0 bronze, 1 silver, 2 gold, 3 blackout, 4 plain steel.
import fs from 'fs';import path from 'path';import zlib from 'zlib';
const [flat,out,sheet]=process.argv.slice(2),PI=Math.PI;fs.mkdirSync(out,{recursive:true});
// ---- pictures
function png(file,w,h,px,k=4){const raw=Buffer.alloc((w*k+1)*h);for(let y=0;y<h;y++)Buffer.from(px.buffer,px.byteOffset+y*w*k,w*k).copy(raw,y*(w*k+1)+1);const ch=(t,d)=>{const b=Buffer.concat([Buffer.from(t),d]),l=Buffer.alloc(4),c=Buffer.alloc(4);l.writeUInt32BE(d.length);c.writeUInt32BE(zlib.crc32(b));return Buffer.concat([l,b,c])},i=Buffer.alloc(13);i.writeUInt32BE(w);i.writeUInt32BE(h,4);i[8]=8;i[9]=k===4?6:2;fs.writeFileSync(file,Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]),ch('IHDR',i),ch('IDAT',zlib.deflateSync(raw,{level:9})),ch('IEND',Buffer.alloc(0))]))}
function alphaOf(file){const b=fs.readFileSync(file);let o=8,w,h,z=[];while(o<b.length){const n=b.readUInt32BE(o),t=b.toString('latin1',o+4,o+8),d=b.subarray(o+8,o+8+n);if(t==='IHDR'){w=d.readUInt32BE(0);h=d.readUInt32BE(4);if(d[8]!==8||d[9]!==6)throw file}if(t==='IDAT')z.push(d);o+=12+n}
 const r=zlib.inflateSync(Buffer.concat(z)),s=w*4,a=new Float32Array(w*h),q=new Uint8Array(s*h);for(let y=0;y<h;y++){const f=r[y*(s+1)];for(let i=0;i<s;i++){const A=i>3?q[y*s+i-4]:0,B=y?q[(y-1)*s+i]:0,C=i>3&&y?q[(y-1)*s+i-4]:0;let v=r[y*(s+1)+1+i];if(f===1)v+=A;if(f===2)v+=B;if(f===3)v+=(A+B)>>1;if(f===4){const p=A+B-C,x=Math.abs(p-A),g=Math.abs(p-B),c=Math.abs(p-C);v+=x<=g&&x<=c?A:g<=c?B:C}q[y*s+i]=v}}for(let i=0;i<w*h;i++)a[i]=q[i*4+3]/255;return{w,h,a}}
// ---- shapes: distances, below zero is inside, y up, from -1 to 1
const hyp=Math.hypot,disc=(x,y,r)=>(X,Y)=>hyp(X-x,Y-y)-r;
const poly=P=>(X,Y)=>{let d=9,ins=false;for(let i=0,n=P.length;i<n;i++){const[a,b]=P[i],[c,e]=P[(i+1)%n],u=c-a,v=e-b,k=Math.max(0,Math.min(1,((X-a)*u+(Y-b)*v)/(u*u+v*v+1e-12)));d=Math.min(d,hyp(X-a-k*u,Y-b-k*v));if(b>Y!==e>Y&&X<(c-a)*(Y-b)/(e-b)+a)ins=!ins}return ins?-d:d};
const box=(x,y,w,h,t=0,r=0)=>{const c=Math.cos(t*PI/180),s=Math.sin(t*PI/180);return(X,Y)=>{const a=(X-x)*c+(Y-y)*s,b=-(X-x)*s+(Y-y)*c,p=Math.abs(a)-w+r,q=Math.abs(b)-h+r;return hyp(Math.max(p,0),Math.max(q,0))+Math.min(Math.max(p,q),0)-r}};
const bar=(a,b,c,d,r,q=r)=>(X,Y)=>{const u=c-a,v=d-b,k=Math.max(0,Math.min(1,((X-a)*u+(Y-b)*v)/(u*u+v*v)));return hyp(X-a-k*u,Y-b-k*v)-r-(q-r)*k};
const U=(...s)=>(X,Y)=>{let m=9;for(const f of s)m=Math.min(m,f(X,Y));return m},I=(...s)=>(X,Y)=>{let m=-9;for(const f of s)m=Math.max(m,f(X,Y));return m},cut=(a,...b)=>(X,Y)=>{let m=a(X,Y);for(const f of b)m=Math.max(m,-f(X,Y));return m};
const flip=f=>(X,Y)=>Math.min(f(X,Y),f(-X,Y)),ring=(n,r,a0=90)=>[...Array(n)].map((_,i)=>[r*Math.cos((a0+i*360/n)*PI/180),r*Math.sin((a0+i*360/n)*PI/180)]);
const star=(n,r,q,a0=90)=>poly([...Array(n*2)].map((_,i)=>{const a=(a0+i*180/n)*PI/180,R=i%2?q:r;return[R*Math.cos(a),R*Math.sin(a)]}));
const oval=(x,y,a,b)=>(X,Y)=>(hyp((X-x)/a,(Y-y)/b)-1)*Math.min(a,b);
const skull=(x,y,k)=>cut(U(oval(x,y+.2*k,.68*k,.62*k),box(x,y-.42*k,.37*k,.32*k,0,.09*k),box(x,y-.12*k,.52*k,.2*k,0,.12*k)),oval(x-.27*k,y+.03*k,.2*k,.17*k),oval(x+.27*k,y+.03*k,.2*k,.17*k),poly([[x,y-.12*k],[x-.1*k,y-.32*k],[x+.1*k,y-.32*k]]),...[-.17,0,.17].map(q=>box(x+q*k,y-.62*k,.032*k,.17*k)));
const NEW={
 // A skull with a bolt through it: something more than ordinary.
 elite:U(cut(skull(0,-.12,.92),poly([[.36,1],[-.02,.42],[.2,.42],[.02,.02],[.52,.56],[.28,.56],[.6,1]])),poly([[.42,.98],[.10,.48],[.29,.48],[.16,.2],[.46,.52],[.24,.52],[.56,.98]])),
 // Horns.
 boss:U(skull(0,-.22,.86),flip(cut(disc(.62,.42,.5),disc(.44,.62,.5),box(.2,.2,.24,.5)))),
 // A sight with the job done in the middle of it.
 job:U(cut(disc(0,0,.86),disc(0,0,.72),box(0,0,.12,1),box(0,0,1,.12)),bar(-.36,-.02,-.1,-.3,.1),bar(-.1,-.3,.42,.32,.1),box(0,.84,.05,.13),box(0,-.84,.05,.13),box(.84,0,.13,.05),box(-.84,0,.13,.05)),
 boon:U(poly([[0,.92],[-.62,.3],[-.62,.02],[0,.62],[.62,.02],[.62,.3]]),poly([[0,.38],[-.62,-.24],[-.62,-.52],[0,.08],[.62,-.52],[.62,-.24]]),poly([[0,-.14],[-.36,-.5],[-.36,-.76],[0,-.4],[.36,-.76],[.36,-.5]])),
 // Rails that come back to where they began.
 lap:U(cut(disc(0,0,.92),disc(0,0,.80),poly([[0,0],[.75,1.3],[1.4,.55]])),cut(disc(0,0,.62),disc(0,0,.50),poly([[0,0],[.75,1.3],[1.4,.55]])),...[...Array(13)].map((_,i)=>{const a=(75+i*23)*PI/180;return bar(.44*Math.cos(a),.44*Math.sin(a),.97*Math.cos(a),.97*Math.sin(a),.045)}),poly([[.98,.52],[.38,.2],[.98,.02]]),disc(0,0,.17)),
 // Morning over the line.
 dawn:U(I(disc(0,-.3,.5),(X,Y)=>-.24-Y),box(0,-.36,.95,.055),box(0,-.56,.66,.045),box(0,-.72,.38,.04),...[90,60,120,30,150,8,172].map((a,i)=>{const c=Math.cos(a*PI/180),s=Math.sin(a*PI/180);return bar(c*.62,-.28+s*.62,c*(i<3?1.12:.94),-.28+s*(i<3?1.12:.94),.075,.02)})),
 forge:U(poly([[-.9,.12],[-.5,.22],[.86,.22],[.86,.02],[.42,-.08],[.24,-.36],[.52,-.62],[.52,-.78],[-.4,-.78],[-.4,-.62],[-.1,-.36],[-.2,-.06],[-.56,-.02]]),bar(.30,.62,.92,.86,.06),box(.18,.56,.12,.25,21),...[[-.3,.42,-.46,.62],[-.16,.62,-.2,.88],[-.44,.32,-.74,.42]].map(p=>bar(...p,.04,.015))),
};
// ---- plates: what lies on top of what. d: shape, h: how high it stands, w: how wide its edge is
const hex=(r,a=90)=>poly(ring(6,r,a)),blade=(x,y,l,w,t)=>{const c=Math.cos(t*PI/180),s=Math.sin(t*PI/180),q=(a,b)=>[x+a*c-b*s,y+a*s+b*c];return poly([q(0,-w),q(l*.72,-w*1.05),q(l,w*.55),q(l*.6,w),q(0,w)])};
const rivets=(r,n,s,a0)=>U(...ring(n,r,a0).map(([x,y])=>disc(x,y,s)));
let seed=5;const rnd=()=>{seed=(seed*16807)%2147483647;return seed/2147483647};
const spikes=[...Array(26)].map((_,i)=>{const a=i*360/26+(rnd()-.5)*7,R=i%2?.80+.08*rnd():.90+.095*rnd(),w=6+3*rnd(),p=(r,b)=>[r*Math.cos(b*PI/180),r*Math.sin(b*PI/180)];return poly([p(.5,a-w*1.5),p(R,a+(rnd()-.5)*5),p(.5,a+w*1.5)])});
const PLATES=[
 {tone:[.80,.44,.23],parts:[{d:hex(.80),h:.10,w:.05},{d:cut(hex(.80),hex(.66)),h:.16,w:.035},{d:rivets(.73,6,.036,90),h:.21,w:.03}]},
 {tone:[.70,.77,.84],parts:[{d:flip(U(blade(.42,.22,.55,.10,24),blade(.45,-.02,.53,.10,4),blade(.42,-.26,.50,.10,-16))),h:.09,w:.05},{d:hex(.74),h:.17,w:.05},{d:cut(hex(.74),hex(.62)),h:.23,w:.03},{d:poly([[0,.97],[-.17,.66],[0,.56],[.17,.66]]),h:.29,w:.05},{d:poly([[0,-.97],[-.12,-.66],[0,-.58],[.12,-.66]]),h:.29,w:.04}]},
 {tone:[1,.60,.15],parts:[{d:star(12,.99,.60),h:.08,w:.07},{d:flip(U(blade(.36,.36,.62,.085,40),blade(.42,.12,.57,.095,18),blade(.42,-.14,.55,.095,-4),blade(.36,-.38,.52,.085,-28))),h:.15,w:.045},{d:hex(.70),h:.22,w:.05},{d:cut(hex(.70),hex(.59)),h:.29,w:.028},{d:rivets(.645,6,.03,90),h:.33,w:.026},{d:poly([[0,.99],[-.10,.74],[-.22,.80],[-.17,.58],[.17,.58],[.22,.80],[.10,.74]]),h:.35,w:.045}]},
 {tone:[.20,.195,.21],cracks:true,parts:[{d:U(...spikes),h:.10,w:.05},{d:disc(0,0,.70),h:.20,w:.05},{d:cut(disc(0,0,.70),disc(0,0,.585)),h:.29,w:.035},{d:U(...ring(8,.64,22.5).map(([x,y],i)=>box(x,y,.05,.028,22.5+i*45,.01))),h:.34,w:.02}]},
 {tone:[.50,.51,.52],parts:[{d:flip(poly([[0,.56],[.5,.62],[.96,.30],[.80,.04],[.90,-.16],[.44,-.34],[0,-.42]])),h:.09,w:.045},{d:poly([[0,.86],[.52,.60],[.60,-.12],[0,-.94],[-.60,-.12],[-.52,.60]]),h:.17,w:.05},{d:cut(poly([[0,.86],[.52,.60],[.60,-.12],[0,-.94],[-.60,-.12],[-.52,.60]]),poly([[0,.73],[.42,.52],[.49,-.10],[0,-.77],[-.49,-.10],[-.42,.52]])),h:.22,w:.026}]},
];
// ---- noise for scratches, grain and dirt
const hash=(x,y)=>{let h=Math.imul(x|0,374761393)+Math.imul(y|0,668265263);h=Math.imul(h^h>>>13,1274126177);return((h^h>>>16)>>>0)/4294967296};
const value=(x0,y0)=>{const x=x0*.819+y0*.574,y=y0*.819-x0*.574;const i=Math.floor(x),j=Math.floor(y),u=x-i,v=y-j,s=u*u*(3-2*u),t=v*v*(3-2*v);return(hash(i,j)*(1-s)+hash(i+1,j)*s)*(1-t)+(hash(i,j+1)*(1-s)+hash(i+1,j+1)*s)*t},cloud=(x,y)=>value(x,y)*.5+value(x*2.1+7,y*2.1)*.25+value(x*4.3,y*4.3+9)*.15+value(x*9,y*9)*.1;
const crack=(x,y)=>{x+=.35*cloud(x*1.3,y*1.3);y+=.35*cloud(x*1.3+20,y*1.3);let a=9,b=9;const i=Math.floor(x),j=Math.floor(y);for(let p=-1;p<2;p++)for(let q=-1;q<2;q++){const d=hyp(i+p+hash(i+p,j+q)-x,j+q+hash(i+p+91,j+q)-y);if(d<a){b=a;a=d}else if(d<b)b=d}return b-a};
const edge=t=>{t=Math.max(0,Math.min(1,t));return t*(2-t)};
// Light on metal: what a curved mirror in a dark room with one strip light and an ember glow would show.
function shine(nx,ny,nz){const rx=2*nz*nx,ry=2*nz*ny,up=ry*.8-rx*.45;const strip=Math.exp(-(((up-.52)/.20)**2))*1.15,sky=Math.max(0,up)*.38,floor=Math.max(0,-up-.25)*.30,k=Math.max(0,nx*-.45+ny*.62+nz*.64);return .10+strip+sky+floor+.30*k+.9*k**26}
// H: height at every point. Returns light, with the dirt that collects in the corners.
function relief(N,H,A,grain,deep){const L=new Float32Array(N*N),px=N/2;for(let y=0;y<N;y++)for(let x=0;x<N;x++){const i=y*N+x;if(!A[i])continue;const X=Math.max(1,Math.min(N-2,x)),Y=Math.max(1,Math.min(N-2,y));let gx=(H[Y*N+X+1]-H[Y*N+X-1])*.5*px,gy=(H[(Y-1)*N+X]-H[(Y+1)*N+X])*.5*px;gx+=(value(x*.55,y*.035)-.5)*grain;gy+=(value(x*.09,y*.6+50)-.5)*grain*.7+(cloud(x*.02,y*.02)-.5)*grain*1.6;const n=1/Math.sqrt(gx*gx+gy*gy+1);L[i]=shine(-gx*n,-gy*n,n);
  let o=0;for(const[r,w]of[[5,.6],[12,.4]])for(const[a,b]of[[1,0],[-1,0],[0,1],[0,-1]]){const u=Math.max(0,Math.min(N-1,x+a*r)),v=Math.max(0,Math.min(N-1,y+b*r));o+=Math.max(0,Math.min(.12,H[v*N+u]-H[i]))*w}L[i]*=1-Math.min(.72,o*deep)}return L}
const Q=2;
function plate(p,k,N0=512){
 const N=N0*Q,H=new Float32Array(N*N),A=new Uint8Array(N*N),D=new Float32Array(N*N).fill(9),F=new Float32Array(N*N);
 for(const s of p.parts)for(let y=0;y<N;y++)for(let x=0;x<N;x++){const d=s.d((x+.5)/N*2-1,1-(y+.5)/N*2);if(d<0){const i=y*N+x;H[i]=s.h-.07+.07*edge(-d/s.w);A[i]=1;D[i]=-d}}
 if(p.cracks)for(let y=0;y<N;y++)for(let x=0;x<N;x++){const i=y*N+x;if(!A[i])continue;const X=x/N*2-1,Y=1-y/N*2,r=hyp(X,Y),c=crack(X*4.1+3,Y*4.1+8),w=.045+.05*cloud(X*3,Y*3);if(r>.72){F[i]=Math.max(0,1-c/(w*1.3))*Math.max(0,1-(r-.72)/.24);}else F[i]=Math.max(0,1-c/w)*(r<.5?.85:1);H[i]-=.035*Math.min(1,F[i]*1.6)}
 const L=relief(N,H,A,p.cracks?.42:.26,5),px=new Uint8Array(N0*N0*4),mask=new Uint8Array(N0*N0*4),fire=new Uint8Array(N0*N0*4);
 for(let y=0;y<N0;y++)for(let x=0;x<N0;x++){let a=0,f=0;const c=[0,0,0];for(let u=0;u<Q;u++)for(let v=0;v<Q;v++){const i=(y*Q+u)*N+x*Q+v;if(!A[i])continue;a++;f+=F[i];const X=(x*Q+v)/N,Y=(y*Q+u)/N,dirt=.72+.42*cloud(X*7,Y*7),worn=Math.exp(-D[i]/.010)*.30*value(X*40,Y*40),l=1.12*(L[i]*dirt)**1.45+worn;for(let k2=0;k2<3;k2++){let t=p.tone[k2]*l;t+=Math.max(0,l-1.05)*.55;/* the brightest parts go white */ t=t*(1-F[i])+F[i]*[1.5,.42+.3*F[i],.05][k2]*F[i];c[k2]+=t}}
  const o=(y*N0+x)*4;if(a){for(let k2=0;k2<3;k2++)px[o+k2]=255*Math.min(1,Math.max(0,c[k2]/a))**(1/1.9)}px[o+3]=255*a/Q/Q;mask[o]=mask[o+1]=mask[o+2]=255;mask[o+3]=px[o+3];fire[o]=255;fire[o+1]=120+100*Math.min(1,f/Q/Q);fire[o+2]=40;fire[o+3]=255*Math.min(1,f/Q/Q*1.4)}
 // Colour runs out past the edge, so nothing dark shows when it is made smaller.
 png(path.join(out,`plate${k}.png`),N0,N0,px);png(path.join(out,`mask${k}.png`),N0,N0,mask);if(p.cracks)png(path.join(out,`fire${k}.png`),N0,N0,fire);return px;
}
// Distance from the outline, both ways, out of a flat picture.
function field(a,N){const INF=1e9,run=src=>{const g=new Float64Array(N*N);const line=(f,n,put)=>{const v=new Int32Array(n),z=new Float64Array(n+1);let k=0;v[0]=0;z[0]=-INF;z[1]=INF;for(let q=1;q<n;q++){let s;while((s=((f[q]+q*q)-(f[v[k]]+v[k]*v[k]))/(2*q-2*v[k]))<=z[k])k--;k++;v[k]=q;z[k]=s;z[k+1]=INF}k=0;for(let q=0;q<n;q++){while(z[k+1]<q)k++;put(q,(q-v[k])**2+f[v[k]])}};for(let x=0;x<N;x++){const f=new Float64Array(N);for(let y=0;y<N;y++)f[y]=src(y*N+x)?0:1e7;line(f,N,(y,d)=>g[y*N+x]=d)}for(let y=0;y<N;y++){const f=g.slice(y*N,y*N+N);line(f,N,(x,d)=>g[y*N+x]=d)}return g};const i=run(k=>a[k]<.5),o=run(k=>a[k]>=.5),d=new Float32Array(N*N);for(let k=0;k<N*N;k++)d[k]=(a[k]>=.5?-Math.sqrt(i[k]):Math.sqrt(o[k]))/(N/2);return d}
function figure(name,N0=256){
 const N=N0*Q;let d;if(NEW[name]){d=new Float32Array(N*N);for(let y=0;y<N;y++)for(let x=0;x<N;x++)d[y*N+x]=NEW[name]((x+.5)/N*2-1,1-(y+.5)/N*2)}
 else{const s=alphaOf(path.join(flat,name+'.png')),a=new Float32Array(N*N);for(let y=0;y<N;y++)for(let x=0;x<N;x++){const u=Math.max(0,Math.min(s.w-1.001,(x+.5)/N*s.w-.5)),v=Math.max(0,Math.min(s.h-1.001,(y+.5)/N*s.h-.5)),i=u|0,j=v|0,p=u-i,q=v-j,g=(a,b)=>s.a[b*s.w+a];a[y*N+x]=(g(i,j)*(1-p)+g(i+1,j)*p)*(1-q)+(g(i,j+1)*(1-p)+g(i+1,j+1)*p)*q}d=field(a,N)}
 const H=new Float32Array(N*N),A=new Uint8Array(N*N);for(let i=0;i<N*N;i++)if(d[i]<0){A[i]=1;H[i]=.10*edge(-d[i]/.085)}
 const L=relief(N,H,A,.20,2.5),px=new Uint8Array(N0*N0*4);
 for(let y=0;y<N0;y++)for(let x=0;x<N0;x++){let a=0,l=0,s=0;for(let u=0;u<Q;u++)for(let v=0;v<Q;v++){const i=(y*Q+u)*N+x*Q+v;if(A[i]){a++;l+=Math.min(1.25,.30+L[i]*.78)}const j=(Math.max(0,y*Q+u-9))*N+Math.max(0,x*Q+v-3);s+=Math.max(0,1-Math.max(0,d[j])/.075)}a/=Q*Q;s=Math.min(1,s/Q/Q)*.8;const o=(y*N0+x)*4,all=a+(1-a)*s,c=a?Math.min(1,l/(a*Q*Q))**(1/1.7):0;px[o]=px[o+1]=px[o+2]=all?255*c*a/all:0;px[o+3]=255*all}
 png(path.join(out,name+'.png'),N0,N0,px);if(!fs.existsSync(path.join(flat,name+'.png'))||NEW[name]){const w=new Uint8Array(N0*N0*4).fill(255);for(let i=0;i<N0*N0;i++){const y=(i/N0|0)*Q,x=i%N0*Q;let a=0;for(let u=0;u<Q;u++)for(let v=0;v<Q;v++)a+=A[(y+u)*N+x+v];w[i*4+3]=255*a/Q/Q}png(path.join(flat,name+'.png'),N0,N0,w)}return px;
}
const plates=PLATES.map((p,k)=>plate(p,k)),names=[...new Set([...fs.readdirSync(flat).filter(f=>f.endsWith('.png')&&f[0]!=='_').map(f=>f.slice(0,-4)),...Object.keys(NEW)])],figs=names.map(n=>figure(n));
if(sheet){const C=8,S=200,R=Math.ceil(names.length/C)+1,W=C*S,H=R*S,b=new Uint8Array(W*H*3).fill(26);const put=(px,n,x0,y0,s,t)=>{const q=n/s;for(let y=0;y<s;y++)for(let x=0;x<s;x++){let c=[0,0,0,0];const m=Math.max(1,Math.floor(q));for(let u=0;u<m;u++)for(let v=0;v<m;v++){const o=((y*q|0)+u)*n*4+((x*q|0)+v)*4,a=px[o+3];for(let k=0;k<3;k++)c[k]+=px[o+k]*a;c[3]+=a}const a=c[3]/m/m/255;for(let k=0;k<3;k++){const o=((y0+y)*W+x0+x)*3+k;b[o]=b[o]*(1-a)+(c[3]?c[k]/c[3]:0)*t[k]*a}}};
 const T=[[1,.78,.58],[.93,.97,1],[1,.88,.55],[1,.62,.36],[.92,.94,.96]];plates.forEach((p,k)=>put(p,512,k*S,0,S,[1,1,1]));names.forEach((n,i)=>{const x=i%C*S,y=(1+(i/C|0))*S,k=i%5;put(plates[k],512,x+4,y+4,S-8,[1,1,1]);const z=k===4?86:92;put(figs[i],256,x+(S-z)/2,y+(S-z)/2-(k===4?6:0),z,T[k])});png(sheet,W,H,b,3)}
console.log(names.length,'figures:',names.join(' '));
