// The infected face of Game/Art/infected.png lit again: a lantern close on one side, night on the other, one eye burning.
// relight(img, out size, options) -> canvas. Everything is worked out in the face's own pixels (627 a side).
const N=627;
const clamp=(x,a=0,b=1)=>x<a?a:x>b?b:x, mix=(a,b,t)=>a+(b-a)*t, step=(a,b,x)=>{x=clamp((x-a)/(b-a));return x*x*(3-2*x)};
function blur(src,r){let a=Float32Array.from(src),b=new Float32Array(N*N);for(let k=0;k<3;k++){for(const [sx,sy] of [[1,N],[N,1]]){for(let j=0;j<N;j++){let s=0,o=j*sy;for(let i=-r;i<=r;i++)s+=a[o+clamp(i,0,N-1)*sx];for(let i=0;i<N;i++){b[o+i*sx]=s/(2*r+1);s+=a[o+Math.min(N-1,i+r+1)*sx]-a[o+Math.max(0,i-r)*sx];}}[a,b]=[b,a];}}return a;}
// half width of the skull at height y: crown, temples, cheekbones, jaw, chin
const PROFILE=[[0,146],[36,186],[84,212],[150,224],[230,222],[320,216],[400,206],[470,192],[530,168],[580,136],[610,100],[640,60]];
function half(y){const P=PROFILE,n=P.length;for(let i=1;i<n;i++)if(y<=P[i][0]){const [a,p]=P[i-1],[b,q]=P[i],h=b-a,t=(y-a)/h,m=(j)=>j<=0||j>=n-1?(P[Math.min(n-1,j+1)][1]-P[Math.max(0,j-1)][1])/(P[Math.min(n-1,j+1)][0]-P[Math.max(0,j-1)][0]):(P[j+1][1]-P[j-1][1])/(P[j+1][0]-P[j-1][0]);
 return (2*t*t*t-3*t*t+1)*p+(t*t*t-2*t*t+t)*h*m(i-1)+(3*t*t-2*t*t*t)*q+(t*t*t-t*t)*h*m(i);}return 60;}
function maps(img,which=0,o={deep:84,pores:20}){
 const c=document.createElement('canvas');c.width=c.height=N;const g=c.getContext('2d');g.drawImage(img,which*N,0,N,N,0,0,N,N);const d=g.getImageData(0,0,N,N).data;
 const L=new Float32Array(N*N);for(let i=0;i<N*N;i++)L[i]=(d[i*4]*.3+d[i*4+1]*.59+d[i*4+2]*.11)/255;
 const fine=blur(L,1),mid=blur(L,5),wide=blur(L,16);
 // height: a skull, a nose ridge and cheekbones, then the picture itself (dark = deep)
 const H=new Float32Array(N*N);const bump=(x,y,cx,cy,sx,sy)=>Math.exp(-(((x-cx)/sx)**2)-((y-cy)/sy)**2);
 for(let y=0;y<N;y++)for(let x=0;x<N;x++){const w=half(y)+8,u=(x-318)/w,v=(y-300)/420;
  let h=170*Math.sqrt(Math.max(.0,1-u*u*.98))*Math.sqrt(Math.max(.05,1-v*v));
  h+=46*bump(x,y,322,300,34,62)+26*bump(x,y,322,230,20,80)+20*bump(x,y,170,300,56,46)+20*bump(x,y,470,300,56,46)+22*bump(x,y,230,165,72,22)+22*bump(x,y,412,165,72,22)+16*bump(x,y,318,590,70,40);
  h-=26*bump(x,y,218,222,48,26)+26*bump(x,y,430,222,48,26)+30*bump(x,y,322,470,66,46);
  H[y*N+x]=h+o.deep*(mid[y*N+x]-wide[y*N+x])*(y<190?mix(.45,1,step(90,190,y)):1)+o.pores*(fine[y*N+x]-mid[y*N+x])+60*wide[y*N+x];}
 return {d,L,H,mid,wide,near:blur(L,2)};
}
function relight(m,o={}){
 o=Object.assign({lamp:[720,250,330],warm:[1,.60,.24],power:1.5,rim:[.10,.42,.44],rimPower:.55,eye:0,eyeColor:[1,.66,.22],glow:1,fill:.03,gamma:1,contrast:1,alpha:false,ears:1},o);
 const c=document.createElement('canvas');c.width=c.height=N;const g=c.getContext('2d'),I=g.createImageData(N,N),p=I.data,{d,L,H}=m;
 const ex=o.eye?430:219,ey=219;
 for(let y=0;y<N;y++)for(let x=0;x<N;x++){const i=y*N+x,x0=Math.max(0,x-1),x1=Math.min(N-1,x+1),y0=Math.max(0,y-1),y1=Math.min(N-1,y+1);
  let nx=-(H[y*N+x1]-H[y*N+x0])/(x1-x0),ny=-(H[y1*N+x]-H[y0*N+x])/(y1-y0),nz=1.0;let q=1/Math.hypot(nx,ny,nz);nx*=q;ny*=q;nz*=q;
  let lx=o.lamp[0]-x,ly=o.lamp[1]-y,lz=o.lamp[2]-H[i]*.6,r=Math.hypot(lx,ly,lz);lx/=r;ly/=r;lz/=r;
  const nl=nx*lx+ny*ly+nz*lz,dif=clamp(nl*1.12-.12),fall=1/(.35+(r/420)**2);
  const hx=lx,hy=ly,hz=lz+1,hq=1/Math.hypot(hx,hy,hz),sp=clamp((nx*hx+ny*hy+nz*hz)*hq)**26*.5*dif;
  const back=clamp(-nx*.92-ny*.25-.42)**1.5*2.2*step(.0,.25,1-Math.abs(ny));            // night behind the dark side
  // skull and ears cut from the plain backdrop
  const w=half(y),e=Math.abs(x-318)-w;let cut=1-step(-7,3,e);
  const earL=(x-68)/40,earR=(x-560)/40,ev=(y-308)/104,ear=Math.min(earL*earL,earR*earR)+ev*ev;if(o.ears)cut=Math.max(cut,(1-step(.72,1.0,ear))*(L[i]<.62?1:.8));
  cut*=1-step(560,626,y)*.9;
  const solid=cut,a=clamp(clamp((L[i]-.10)*2.35,0,2)**1.25,0,1.4)*o.contrast,cr=d[i*4]/255/(L[i]+.04),cg=d[i*4+1]/255/(L[i]+.04),cb=d[i*4+2]/255/(L[i]+.04);
  let R=a*(cr*(dif*fall*o.power*o.warm[0]+o.fill*.5)+back*o.rimPower*o.rim[0])+sp*fall*o.power*o.warm[0]*L[i];
  let G=a*(cg*(dif*fall*o.power*o.warm[1]+o.fill)+back*o.rimPower*o.rim[1])+sp*fall*o.power*o.warm[1]*L[i];
  let B=a*(cb*(dif*fall*o.power*o.warm[2]+o.fill*1.1)+back*o.rimPower*o.rim[2])+sp*fall*o.power*o.warm[2]*L[i];
  if(x<200&&o.lamp[0]>318){const sh=mix(1,.22,step(-16,2,e));cut*=sh;R*=mix(1,.6,step(-16,2,e));}   // the far ear lies in the skull's shadow
  R*=cut;G*=cut;B*=cut;
  // the burning eye: the ball itself, then what it throws on the lids
  const dx=(x-ex)/31,dy=(y-ey)/(17),el=dx*dx+dy*dy,ball=(1-step(.55,1.05,el))*step(.33,.47,m.near[i]+.10*(1-el)),far=Math.hypot(x-ex,(y-ey)*1.15);
  const halo=Math.exp(-far/26)*.62+Math.exp(-far/74)*.20;const hot=clamp(1.25-Math.hypot((x-ex)/20,(y-ey)/13)*.85);
  const lit=o.glow*(halo*(.35+a*.9)*cut);R+=lit*o.eyeColor[0];G+=lit*o.eyeColor[1]*.72;B+=lit*o.eyeColor[2]*.45;
  const b=ball*o.glow;R=mix(R,mix(o.eyeColor[0]*1.5,2.2,hot),clamp(b));G=mix(G,mix(o.eyeColor[1]*.72,1.5,hot),clamp(b));B=mix(B,mix(o.eyeColor[2]*.35,.62,hot),clamp(b));
  const t=v=>255*clamp(Math.pow(1-Math.exp(-v*1.55),o.gamma/1.12));
  p[i*4]=t(R);p[i*4+1]=t(G);p[i*4+2]=t(B);p[i*4+3]=o.alpha?255*solid:255;}
 g.putImageData(I,0,0);return c;
}
