"""A picture of every surface without Unreal: the same shader code in a WebGL page, lit like a room or a street at night.
    python -I surfaces_preview.py <output folder>      then open preview.html#Carpet with the maps beside it (Edge or Chrome, --allow-file-access-from-files)
After the name: ,view  room, flat, near, wall, street or far.  Tint and alpha: ,r,g,b,a"""
import json, os, sys
exec(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "surfaces_code.py"), encoding="utf8").read())
GL = """#version 300 es
precision highp float;precision highp int;precision highp sampler2D;out vec4 Out;uniform vec2 Size;uniform vec3 Tint;uniform float Alpha,Time,Rain;uniform int View;
MAPS
#define BRANCH
#define float2 vec2
#define float3 vec3
#define float4 vec4
#define lerp mix
#define frac fract
#define saturate(x) clamp(x,0.,1.)
float HTL_HASH(vec2 p){vec3 q=fract(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}
float HTL_LINE(float d,float h,float f){f=max(f,.002);return saturate((d+h)/f+.5)-saturate((d-h)/f+.5);}
float HTL_GRID(float x,float p,float h,float f){return mix(HTL_LINE((fract(x/p+.5)-.5)*p,h,f),2.*h/p,smoothstep(.35,.9,f/p));}
vec2 HTL_STOREY(float z){return vec2(z-2280.,2280.+293.-z);}
#define HTL_TQ(t,uv,dx,dy) textureGrad(t,uv,dx,dy).bgra
#define HTL_TX(t,s,o) textureGrad(t,w*(s)+(o),Gx*(s),Gy*(s)).bgra
vec3 look(vec3 T,float A,vec3 P,vec3 N,vec3 V,vec3 dX,vec3 dY,out float Rough,out float Metal,out float Spec,out vec3 Emit,out float Opac,out vec3 Nrm){
 T=T*T*(T*.305306+.682171)+T*.012523;float vn=dot(V,N);float up=step(.7,abs(N.z));vec2 A2=normalize(vec2(-N.y,N.x)+vec2(1e-5,0));
 vec3 Sx=up>.5?vec3(1,0,0):vec3(A2,0),Sy=up>.5?vec3(0,1,0):vec3(0,0,1);vec2 w=vec2(dot(P,Sx),dot(P,Sy)),Gx=vec2(dot(dX,Sx),dot(dX,Sy)),Gy=vec2(dot(dY,Sx),dot(dY,Sy)),fw=max(abs(Gx),abs(Gy));vn=abs(vn);
 START CODE END }
"""
GL_MAIN = """
struct Lamp{vec3 p,c;float s;};
float ggx(vec3 N,vec3 V,vec3 L,float r,float widen){float a=min(r*r+widen,1.),nh=max(dot(N,normalize(V+L)),0.),nl=max(dot(N,L),0.),nv=max(dot(N,V),.02),d=nh*nh*(a*a-1.)+1.,k=a*.5;return a*a/(3.1416*d*d)*.25/((nl*(1.-k)+k)*(nv*(1.-k)+k));}
vec3 aces(vec3 x){x*=.6;return pow(saturate((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14)),vec3(1./2.2));}
void main(){
 bool outside=View>=4;vec2 s=(gl_FragCoord.xy/Size*2.-1.)*vec2(Size.x/Size.y,1);float base=outside?0.:2280.,zoom=1.5;vec3 eye,to;
 vec3 Bmin=vec3(-500,-380,base),Bmax=vec3(500,380,base+290.);
 if(View==0){eye=vec3(-330,-210,base+165.);to=vec3(260,330,base+95.);zoom=1.1;}            // a room
 if(View==1){eye=vec3(30,-20,base+150.);to=vec3(30,380,base+150.);zoom=1.38;if(FACES==1){eye=vec3(0,0,base+285.);to=vec3(1,2,base);zoom=1.9;}if(FACES==2){eye=vec3(0,0,base+3.);to=vec3(1,2,base+290.);zoom=1.9;}} // straight on, 4 by 3 m
 if(View==2){eye=vec3(40,330,base+150.);to=vec3(110,380,base+135.);zoom=1.6;if(FACES==1){eye=vec3(0,0,base+70.);to=vec3(60,60,base);}if(FACES==2){eye=vec3(0,0,base+210.);to=vec3(60,60,base+290.);}} // a hand away
 if(View==3){eye=vec3(-330,325,base+150.);to=vec3(200,380,base+130.);zoom=1.2;if(FACES==1){eye=vec3(-380,-100,base+45.);to=vec3(200,60,base+10.);}if(FACES==2){eye=vec3(-380,-100,base+240.);to=vec3(200,60,base+280.);}} // along it
 if(View==4){eye=vec3(-900,-1500,170);to=vec3(300,380,900);Bmin=vec3(-6000,-3800,0);Bmax=vec3(6000,380,3300);zoom=1.2;}
 if(View==5){eye=vec3(-9000,-19000,900);to=vec3(0,380,1500);Bmin=vec3(-14000,-39000,0);Bmax=vec3(14000,380,3960);zoom=2.2;}
 if(View==6){eye=vec3(-100,-620,170);to=vec3(100,380,330);Bmin=vec3(-6000,-3800,0);Bmax=vec3(6000,380,3300);zoom=1.2;}
 vec3 F=normalize(to-eye),R=normalize(cross(vec3(0,0,1),F))*-1.;R=normalize(cross(F,vec3(0,0,1)));vec3 U=cross(R,F);vec3 D=normalize(F*zoom+R*s.x+U*s.y);
 vec3 t3=max((Bmin-eye)/D,(Bmax-eye)/D);float t=min(t3.x,min(t3.y,t3.z));vec3 N=t==t3.x?vec3(-sign(D.x),0,0):t==t3.y?vec3(0,-sign(D.y),0):vec3(0,0,-sign(D.z));vec3 P=eye+D*t,V=-D;
 float px=t*dot(D,F)*2./(Size.y*zoom),vk=1./dot(V,N);vec3 dX=(R-V*(dot(R,N)*vk))*px,dY=(U-V*(dot(U,N)*vk))*px;
 bool mine=FACES==1?N.z>.5:FACES==2?N.z<-.5:abs(N.z)<.5;if(FACES==3)mine=true;if(FACES==4)mine=N.z>.5||abs(N.z)<.5&&P.z<base+125.;
 float Rough=.7,Metal=0.,Spec=.5,Opac=1.;vec3 Emit=vec3(0),Nr=N,c=N.z>.5?vec3(.07,.05,.035):N.z<-.5?vec3(.5):vec3(.30,.27,.22);if(outside&&!mine)c=vec3(.03);if(outside&&N.z<-.5){Out=vec4(aces(vec3(.006,.008,.012)),1);return;}
 if(mine)c=look(Tint,Alpha,P,N,V,dX,dY,Rough,Metal,Spec,Emit,Opac,Nr);if(FACES==5&&mine){vec3 sky=vec3(.012,.015,.02)+vec3(1.,.6,.25)*.35*smoothstep(60.,0.,length(P.xz-vec2(-60,base+190.)));c=mix(vec3(0),c,1.);Emit+=sky*(1.-Opac);}
 vec3 dif=c*(1.-Metal),f0=mix(vec3(.08*Spec),c,Metal),sum=Emit;if(FACES==5)dif*=Opac;
 Lamp L[3];if(!outside){L[0]=Lamp(vec3(150,150,base+262.),vec3(1.,.72,.42)*26000.,14.);L[1]=Lamp(vec3(-330,250,base+120.),vec3(1.,.62,.32)*9000.,12.);L[2]=Lamp(vec3(420,-300,base+200.),vec3(.45,.6,1.)*12000.,30.);}
 else{L[0]=Lamp(vec3(-500,-700,620),vec3(1.,.66,.34)*420000.,20.);L[1]=Lamp(vec3(1500,-900,620),vec3(1.,.70,.40)*420000.,20.);L[2]=Lamp(vec3(-2600,-1500,4000),vec3(.42,.55,.85)*900000.,200.);if(View==5){L[2]=Lamp(vec3(-9000,-14000,9000),vec3(.42,.55,.85)*9000000.,200.);}}
 float nv=max(dot(Nr,V),0.);vec3 Fr=f0+(max(vec3(1.-Rough)*min(Spec*2.,1.),f0)-f0)*pow(1.-nv,5.);
 for(int i=0;i<3;i++){vec3 l=L[i].p-P;float q=dot(l,l);l/=sqrt(q);float nl=max(dot(Nr,l),0.);if(dot(N,l)<=0.)continue;float hv=max(dot(normalize(l+V),V),0.);vec3 f=f0+(1.-f0)*pow(1.-hv,5.);sum+=L[i].c/q*nl*(dif/3.1416+f*ggx(Nr,V,l,Rough,L[i].s/sqrt(q)*.5));}
 vec3 amb=outside?vec3(.020,.026,.036):vec3(.085,.070,.055);sum+=amb*dif;
 // what it mirrors: the same box, plainly shaded, blurred by roughness
 vec3 rd=reflect(-V,Nr);if(dot(rd,N)<0.)rd-=2.*dot(rd,N)*N;vec3 r3=max((Bmin-P)/rd,(Bmax-P)/rd);vec3 h=P+rd*min(r3.x,min(r3.y,r3.z));vec3 back=outside?(rd.z>0.?vec3(.006,.009,.014):vec3(.012,.012,.012)):mix(vec3(.05,.035,.022),vec3(.16,.13,.095),saturate((h.z-base)/120.));
 for(int i=0;i<3;i++){vec3 q=h-L[i].p;back+=L[i].c/(dot(q,q)+900.)*.10*(outside?.1:1.);}sum+=back*Fr;
 Out=vec4(aces(sum*(outside?2.6:3.2)),1);}
"""
FACES = dict(Carpet=1, CarpetPlain=1, Marble=1, MarbleInlay=1, Lino=1, PoolWater=1, CeilingTile=2, PlasterFine=2, PoolTile=3, Pane=5)
JS = """const H=decodeURIComponent(location.hash.slice(1)).split(','),name=H[0],v=['room','flat','near','along','street','far','front'].indexOf(H[1]||'room'),tint=[2,3,4].map(i=>(H[i]?+H[i]:150)/255),al=(H[5]?+H[5]:255)/255;
const [maps,src]=S[name]||[],cv=document.querySelector('canvas');cv.width=innerWidth;cv.height=innerHeight;const g=cv.getContext('webgl2',{preserveDrawingBuffer:true,antialias:false});const say=t=>{document.body.innerHTML='<pre style="font-size:16px;color:#000;background:#fff">'+t+'</pre>'};
function sh(k,t){const s=g.createShader(k);g.shaderSource(s,t);g.compileShader(s);if(!g.getShaderParameter(s,g.COMPILE_STATUS))throw g.getShaderInfoLog(s).slice(0,1500);return s}
if(name=="check"){let o="";for(const n in S){const s=g.createShader(g.FRAGMENT_SHADER);g.shaderSource(s,S[n][1]);g.compileShader(s);if(!g.getShaderParameter(s,g.COMPILE_STATUS)){const e=g.getShaderInfoLog(s),k=+(e.match(/0:(\\d+)/)||[])[1];o+=n+": "+e.slice(0,500)+"\\n"}}say("CHECK "+(o||"all fine"))}else try{const p=g.createProgram();g.attachShader(p,sh(g.VERTEX_SHADER,'#version 300 es\\nvoid main(){gl_Position=vec4(vec2(gl_VertexID&1,gl_VertexID>>1)*4.-1.,0,1);}'));g.attachShader(p,sh(g.FRAGMENT_SHADER,src));g.linkProgram(p);if(!g.getProgramParameter(p,g.LINK_STATUS))throw g.getProgramInfoLog(p);g.useProgram(p);const u=n=>g.getUniformLocation(p,n);
const an=g.getExtension('EXT_texture_filter_anisotropic');maps.split(' ').forEach((m,i)=>{const x=new XMLHttpRequest();x.open('GET','maps/T_'+m+'.tga',false);x.overrideMimeType('text/plain; charset=x-user-defined');x.send();const t=x.responseText,b=new Uint8Array(t.length-18);for(let k=0;k<b.length;k++)b[k]=t.charCodeAt(k+18);const n=Math.sqrt(b.length/4);
g.activeTexture(g.TEXTURE0+i);g.bindTexture(g.TEXTURE_2D,g.createTexture());g.texImage2D(g.TEXTURE_2D,0,g.RGBA8,n,n,0,g.RGBA,g.UNSIGNED_BYTE,b);g.generateMipmap(g.TEXTURE_2D);g.texParameteri(g.TEXTURE_2D,g.TEXTURE_MIN_FILTER,g.LINEAR_MIPMAP_LINEAR);if(an)g.texParameterf(g.TEXTURE_2D,an.TEXTURE_MAX_ANISOTROPY_EXT,8);g.uniform1i(u(m),i)});
g.uniform2f(u('Size'),cv.width,cv.height);g.uniform3f(u('Tint'),...tint);g.uniform1f(u('Alpha'),al);g.uniform1f(u('Time'),+(H[7]||12.3));g.uniform1f(u('Rain'),H[6]?+H[6]:1);g.uniform1i(u('View'),v);g.viewport(0,0,cv.width,cv.height);g.drawArrays(g.TRIANGLES,0,3);g.finish()}catch(e){say(e)}"""
out = {n: (m, GL.replace("MAPS", "".join("uniform sampler2D %s;" % x for x in m.split())).replace("START", START).replace("CODE", code).replace("END", END) + GL_MAIN.replace("FACES", str(FACES.get(n, 0)))) for n, (m, code) in S.items()}
os.makedirs(sys.argv[1], exist_ok=True); open(os.path.join(sys.argv[1], "preview.html"), "w", encoding="utf8").write("<!doctype html><meta charset=utf8><body style='margin:0;background:#fff'><canvas style='display:block'></canvas><script>const S=" + json.dumps(out).replace("</", "<\\/") + ";" + JS + "</script>"); print(len(out), "surfaces")
