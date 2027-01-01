"""The shader code of the hotel's surfaces, shared by surfaces.py (Unreal) and surfaces_preview.py (a picture without Unreal).
So it keeps to what HLSL and GLSL have in common: every number has its point, no float3(.5), no implicit ints.

What a surface may use:  T tint, linear   A vertex alpha   P world, cm   N face normal   V to the eye   vn facing
  up 1 on floors and ceilings   w place on the face in cm (along the wall and up, or x and y)   fw size of a pixel there, cm   Rain   Time
  HTL_TX(map,scale,offset) samples at w*scale; HTL_TQ(map,uv,dx,dy) anywhere; HTL_HASH(float2); HTL_LINE(distance,half width,pixel); HTL_GRID(x,period,half width,pixel)
  HTL_STOREY(z) height above the hotel's own floor and what is left to its ceiling
What it sets: c colour, Rough, Metal, lean (slope along w), Spec (reflectance, .5 is usual), Emit, Opac."""

# Filtered lines: exactly the share of the pixel that a line covers, so nothing crawls however far away it is.
LIB_HLSL = """struct FHotel{
 float H(float2 p){float3 q=frac(p.xyx*.1031);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
 float L(float d,float h,float f){f=max(f,.002);return saturate((d+h)/f+.5)-saturate((d-h)/f+.5);}
 float G(float x,float p,float h,float f){return lerp(L((frac(x/p+.5)-.5)*p,h,f),2.*h/p,smoothstep(.35,.9,f/p));}
 float2 S(float z){z+=3.;float a=z<640.?0.:640.,r=z<640.?640.:460.;if(z>1100.){a=1100.;r=330.;}if(z>1430.){a=1430.;r=450.;}if(z>1880.){a=1880.;r=400.;}
  if(z>2280.){a=2280.+floor((z-2280.)/330.)*330.;r=330.;}if(z>4920.){a=4920.;r=400.;}if(z>5320.){a=5320.;r=420.;}return float2(z-3.-a,a+r-37.-z);}
} fh;
#define HTL_HASH(p) fh.H(p)
#define HTL_LINE(d,h,f) fh.L(d,h,f)
#define HTL_GRID(x,p,h,f) fh.G(x,p,h,f)
#define HTL_STOREY(z) fh.S(z)
#define HTL_TQ(t,uv,dx,dy) t.SampleGrad(t##Sampler,uv,dx,dy)
#define HTL_TX(t,s,o) t.SampleGrad(t##Sampler,w*(s)+(o),Gx*(s),Gy*(s))
"""
# How far apart two pixels lie on the surface, from the view itself. Works in every kind of shader, where ddx does not.
HEAD_HLSL = """T=T*T*(T*.305306+.682171)+T*.012523;float vn=dot(V,N);float up=step(.7,abs(N.z));float2 A2=normalize(float2(-N.y,N.x)+float2(1e-5,0));
float3 Sx=up>.5?float3(1,0,0):float3(A2,0),Sy=up>.5?float3(0,1,0):float3(0,0,1);
float px=lerp(max(Depth,1.),1.,ResolvedView.ViewToClip[3][3])*2.*ResolvedView.ViewSizeAndInvSize.z/abs(ResolvedView.ViewToClip[0][0])*exp2(View.MaterialTextureMipBias);
float3 R0=ResolvedView.ViewRight,U0=ResolvedView.ViewUp;float vk=1./(max(abs(vn),.03)*(vn<0.?-1.:1.));float3 dX=(R0-V*(dot(R0,N)*vk))*px,dY=(U0-V*(dot(U0,N)*vk))*px;
float2 w=float2(dot(P,Sx),dot(P,Sy)),Gx=float2(dot(dX,Sx),dot(dX,Sy)),Gy=float2(dot(dY,Sx),dot(dY,Sy)),fw=max(abs(Gx),abs(Gy));vn=abs(vn);
"""
START = "float3 c=T;float2 lean=float2(0.,0.);Rough=.5;Metal=0.;Spec=.5;Emit=float3(0.,0.,0.);Opac=1.;\n"
END = "\nNrm=normalize(N+Sx*lean.x+Sy*lean.y);Rough=clamp(Rough,.05,1.);c=max(c,float3(.0008,.0008,.0008));return c;"

WEAR = "float4 a=HTL_TX(Wear,1./710.,.0),b=HTL_TX(Wear,1./300.,.37);float lum=dot(T,float3(.3,.59,.11));\n"
S = {}  # name: (maps, code, what it is lit by)

# ---- carpets ------------------------------------------------------------------------------
CARPET_AGE = """
float worn=smoothstep(.46,.74,a.r*.62+b.g*.38)*age,sp=b.r*.74+a.g*.26-.09*(1.-age),stain=smoothstep(.790,.835,sp),ring=stain*(1.-smoothstep(.815,.86,sp)),damp=age*smoothstep(.74,.92,1.-a.r*.78-b.r*.16-b.g*.06);
c=lerp(c,lerp(dot(c,float3(.33,.34,.33))*float3(1.05,1.,.90),c,.62)*1.28+.004,worn*.62);c*=.28+1.44*f.b;c*=lerp(1.,.75+.5*b.g,.45);
c*=lerp(1.,.52,stain*.8)*lerp(1.,.72,ring);c*=lerp(1.,.42,damp);c*=1.-b.a*.22;float fuzz=1.-vn;fuzz*=fuzz;c+=(T*.55+.006)*fuzz*fuzz*(1.-damp)*(.5+b.g);
lean=(f.rg*2.-1.)*.85;Rough=lerp(.95,.70,damp);Spec=.14+.12*damp;"""
S["Carpet"] = ("Wear Pile Pattern", WEAR + """
float age=1.;float4 f=HTL_TX(Pile,1./42.,.0);float near=saturate(1.4-max(fw.x,fw.y)/.22);float2 g=w/.36;g=(floor(g)+.5-g)*.36*near;float4 k=HTL_TX(Pattern,1./90.,g/90.);
c=T*.60;c=lerp(c,lerp(float3(lum,lum,lum),T,.80)*1.55+.004,k.r*.78);c=lerp(c,float3(.250,.165,.062)*(.45+lum*2.2),k.g*.72);""" + CARPET_AGE)
S["CarpetPlain"] = ("Wear Pile", WEAR + """
float age=.4;float4 f=HTL_TX(Pile,1./52.,.0),f2=HTL_TX(Pile,1./17.,.41);c=T*lerp(float3(.86,.90,1.06),float3(1.16,1.05,.90),smoothstep(.42,.60,f2.b))*.95;""" + CARPET_AGE)

# ---- walls --------------------------------------------------------------------------------
S["Wallpaper"] = ("Wear Pattern Plaster", WEAR + """
float4 k=HTL_TX(Pattern,float2(1./26.5,-1./42.4),.0),p=HTL_TX(Plaster,1./170.,.0);float2 hz=HTL_STOREY(P.z);float strip=floor(w.x/53.),sx=(w.x/53.-strip-.5)*53.,side=sx<0.?-1.:1.,d=26.5-abs(sx);
float h=HTL_HASH(float2(strip,floor(P.z/320.))),h2=HTL_HASH(float2(strip+31.,floor(P.z/320.)+5.));
c=T*(.97+.10*h);c*=1.+k.b*.30-k.a*.075;c=lerp(c,c*float3(1.03,.94,.76),.35+.4*a.r);Rough=.64-k.b*.20+k.a*.03;lean=(p.rg*2.-1.)*.35;
float m=a.b*.30+a.r*.40+b.r*.22+a.g*.05+.40*exp(-max(hz.y,.0)/70.)-.14-.09*saturate((hz.y-70.)/90.),wet=smoothstep(.690,.712,m),tide=wet*(1.-smoothstep(.708,.765,m));
c=lerp(c,c*float3(.80,.66,.45),wet*.50);c=lerp(c,c*float3(.56,.40,.24),tide*.52);
float hand=(hz.x-88.-46.*a.r)/(24.+34.*b.r);hand=exp(-hand*hand)*smoothstep(.45,.85,b.g*.4+a.g*.3+b.r*.3);float foot=exp(-max(hz.x,.0)/26.)*(.35+.65*b.g);c*=1.-.17*hand-.36*foot;Rough+=hand*.05;
float lift=smoothstep(.56,.80,b.b*.5+a.g*.5)*(.5+h),lip=saturate(1.-d/(.3+1.6*lift));c*=1.-HTL_LINE(d,.05,fw.x)*.45;c*=1.-lip*lift*.24*(side>0.?1.:-.45);lean.x-=side*lip*lift*.40;
BRANCH if(A<.5){
 // Each length has let go from the top at its own height. What came down hangs from the tear, back side out, to a point.
 float tear=lerp(70.,265.,h)+(b.r-.5)*60.+sx*(h2-.5)*2.2+(b.g-.5)*9.,over=hz.x-tear,len=lerp(35.,120.,h2),drop=-over/len;
 float hole=smoothstep(.735,.741,b.r*.72+b.g*.28);float bare=max(saturate(over/max(fw.y,.05)+.5),hole);
 float reach=25.5*(1.-drop*drop*.75)-2.5*b.g,flap=saturate((reach-abs(sx+(h-.5)*22.*drop))/max(fw.x,.05)+.5)*step(.0,drop)*saturate((1.-drop)*len/max(fw.y,.05));
 float shade=saturate(1.-(abs(sx+3.+(h-.5)*22.*drop)-reach)/5.)*step(.0,drop)*saturate((1.06-drop)*8.);c*=1.-shade*.5;
 float rim=(1.-bare)*saturate(1.-min(-over,60.)/(.8+3.5*b.g*b.g))+(1.-hole)*smoothstep(.722,.735,b.r*.72+b.g*.28);c=lerp(c,float3(.43,.38,.29),saturate(rim)*.8);
 float3 wall=float3(.245,.232,.205)*(.55+.9*p.b)*(.78+.4*b.b);wall=lerp(wall,float3(.36,.31,.22),smoothstep(.55,.85,b.b)*.35);wall*=1.-p.a*.6;wall*=1.-.35*smoothstep(8.,.0,abs(over))*(over>0.?1.:0.);
 c=lerp(c,wall,bare);Rough=lerp(Rough,.90,bare);lean=lerp(lean,(p.rg*2.-1.)*.7,bare);
 float roll=(sx+(h-.5)*22.*drop)/max(reach,1.);c=lerp(c,float3(.40,.345,.255)*(.93+.12*b.g)*(.72+.5*p.b)*(1.-.45*roll*roll)*(1.-.55*exp(over*.35))*(1.-.4*drop*drop),flap);Rough=lerp(Rough,.86,flap);lean=lerp(lean,float2(roll*.75,-.15-.5*drop*drop),flap);
}""")
S["PlasterFine"] = ("Wear Plaster", WEAR + """
float4 p=HTL_TX(Plaster,1./230.,.0);c=T*(.66+.68*p.b);c*=lerp(1.,.90,a.r)*lerp(1.03,.95,b.g);c*=1.-p.a*.5;
float m=(a.r*.56+b.r*.38+b.g*.06)*lerp(.78,1.,A),wet=smoothstep(.800,.830,m),tide=wet*(1.-smoothstep(.815,.86,m)),ring=smoothstep(.866,.872,m)*(1.-smoothstep(.872,.89,m));c=lerp(c,c*float3(.87,.78,.61),wet*.7);c=lerp(c,c*float3(.66,.49,.31),max(tide,ring*.5)*.6);
c=lerp(c,c*float3(.40,.42,.35),smoothstep(.55,.95,b.g)*smoothstep(.87,.94,m)*.5);Rough=lerp(.58,.72,b.g)-wet*.10;lean=(p.rg*2.-1.)*.28;""")
S["Panel"] = ("Wear Walnut", WEAR + """
// Four leaves of one flitch, turned over to mirror each other across and up. The next four come from further down the log.
float2 size=up>.5?float2(120.,38.):float2(38.,120.),e=w/(size*2.),id=floor(e),r=abs((e-id)*2.-1.),q=r*size;float h=HTL_HASH(id+3.);float2 gx=Gx,gy=Gy;if(up<.5){q=q.yx;gx=gx.yx;gy=gy.yx;}
float4 s=HTL_TQ(Walnut,q/125.+float2(h*3.1,floor(h*7.)*.31),gx/125.,gy/125.);float t=saturate(s.b-.12);
c=T*lerp(float3(.29,.25,.24),float3(1.50,1.50,1.48),smoothstep(.0,.72,t))*(.92+.16*h);float2 j=(min(r,1.-r))*size;c*=1.-max(HTL_LINE(j.x,.035,fw.x),HTL_LINE(j.y,.035,fw.y))*.5;
float2 hz=HTL_STOREY(P.z);float dull=smoothstep(.45,.80,b.r*.55+b.g*.45),bloom=smoothstep(.68,.95,a.b*.5+a.r*.4+b.g*.1)*(1.-up),kick=exp(-max(hz.x,.0)/22.)*(1.-up)*b.g;
c=lerp(c,c*.86+.012,dull*.5);c=lerp(c,c*.70+float3(.060,.056,.050),bloom*.42);c*=1.-kick*.35;c*=1.-b.a*.10;Rough=.23+.10*dull+.26*bloom+.22*kick+b.a*.18+(s.a-.5)*.10;lean=(s.rg*2.-1.)*.22+(float2(b.g,a.g)-.5)*.012;""")

# ---- stone --------------------------------------------------------------------------------
FLOOR_DUST = """float dust=smoothstep(.36,.78,b.r*.55+b.g*.45);Rough=.10+.20*dust+.36*b.a+.05*a.r;c=lerp(c,float3(.085,.078,.066),dust*.10+b.a*.13);"""
S["Marble"] = ("Wear Stone", WEAR + """
float2 e=w/90.,id=floor(e);float h=HTL_HASH(id),h2=HTL_HASH(id.yx+7.);bool turn=h>.5;float2 q=turn?w.yx:w,gx=turn?Gx.yx:Gx,gy=turn?Gy.yx:Gy;float4 s=HTL_TQ(Stone,q/150.+float2(h2,h*3.7),gx/150.,gy/150.);
c=T*(.24+1.52*s.b)*(.90+.20*h2);c=lerp(c,c*float3(1.05,.96,.84),s.r*.6);""" + FLOOR_DUST + """
float j=max(HTL_GRID(w.x,90.,.10,fw.x),HTL_GRID(w.y,90.,.10,fw.y));c=lerp(c,float3(.050,.045,.038),j*.85);Rough=lerp(Rough,.75,j);lean=(float2(h,h2)-.5)*.010;""")
S["MarbleInlay"] = ("Wear Stone", WEAR + """
// 360 cm: a dark border with a brass line inside it, and an eight-pointed star in a brass ring.
float2 e=w/360.,id=floor(e),m=(e-id-.5)*360.;float pf=max(fw.x,fw.y),h=HTL_HASH(floor(w/90.)),h2=HTL_HASH(floor(w/90.).yx+7.);float4 s=HTL_TX(Stone,1./150.,float2(h2*.0,.0)),d=HTL_TX(Stone,1./118.,.43);
float3 light=T*(.24+1.52*s.b);light=lerp(light,light*float3(1.05,.96,.84),s.r*.6);float3 dark=float3(.016,.017,.016)*(.6+.8*d.r)+float3(.17,.165,.15)*d.a*d.a,warm=float3(.155,.062,.036)*(.45+1.1*d.b)+float3(.16,.12,.09)*d.a*.3;
float2 n=abs(m);float edge=max(n.x,n.y),r=length(m);
float band=saturate((edge-154.)/pf+.5),brass=max(HTL_LINE(edge-151.,.55,pf),HTL_LINE(edge-157.5,.30,pf));c=lerp(light,dark,band);
float key=HTL_LINE(edge-168.,4.2,pf)*saturate(1.2-pf/9.);float2 zg=abs(frac(float2(m.x+m.y,m.x-m.y)/24.)-.5)*24.;c=lerp(c,warm,key*.9);
float disc=saturate((133.-r)/pf+.5);c=lerp(c,warm,disc*saturate((r-122.)/pf+.5));brass=max(brass,max(HTL_LINE(r-133.,.55,pf),HTL_LINE(r-122.,.55,pf)));
// one point of the star, folded: x along it, y across. Lit half and dark half meet on its axis.
float2 g=n.x>n.y?n:n.yx;float turn4=((m.x>0.)==(m.y>0.))==(n.x>n.y)?1.:.0;float2 t=float2(n.x+n.y,abs(n.x-n.y))*.70711;float side2=(n.x>n.y)==((m.x>0.)==(m.y>0.))?1.:.0;
float s2=(80.-t.x)*.3550-t.y*.9349,s1=(118.-g.x)*.2425-g.y*.9701;
float in2=saturate(s2/pf+.5),in1=saturate(s1/pf+.5);c=lerp(c,lerp(warm,light*.62,side2),in2);brass=max(brass,HTL_LINE(s2,.22,pf)*(1.-in1));c=lerp(c,lerp(dark,light*1.08,turn4),in1);brass=max(brass,HTL_LINE(s1,.25,pf));brass=max(brass,HTL_LINE(r-9.,.4,pf));c=lerp(c,dark,saturate((8.6-r)/pf+.5));
float open=1.-max(band,disc);float j=max(HTL_GRID(w.x,90.,.09,fw.x),HTL_GRID(w.y,90.,.09,fw.y))*open;""" + FLOOR_DUST + """
c=lerp(c,float3(.050,.045,.038),j*.85);Rough=lerp(Rough,.75,j);c=lerp(c,float3(.42,.27,.10)*(.7+.5*b.g),brass);Metal=brass;Rough=lerp(Rough,.30+.2*b.g,brass);lean=(float2(h,h2)-.5)*.008*open;""")
S["PoolTile"] = ("Wear", WEAR + """
float2 e=w/5.,id=floor(e),q=(e-id-.5)*5.;float h=HTL_HASH(id),h2=HTL_HASH(id.yx+9.);float2 i2=2.5-abs(q),pf=fw/5.;float close=saturate(1.4-max(pf.x,pf.y)*2.2);
float j=max(HTL_GRID(w.x,5.,.17,fw.x),HTL_GRID(w.y,5.,.17,fw.y));c=T*(1.+((h-.5)*.46+(h2>.93?-.28:.0))*close);c=lerp(c,c*float3(.88,1.02,1.05),h2*.5*close);
float scum=smoothstep(.45,.80,a.b*.45*(1.-up)+a.r*(.30+.45*up)+b.g*.25),lost=step(.985,h)*step(.45,a.g)*close;c=lerp(c,c*float3(.52,.50,.36)+.004,scum*.62);
c=lerp(c,float3(.150,.140,.115)*(.7+.5*b.g)*lerp(1.,.45,scum),max(j,lost));Rough=lerp(lerp(.13,.46,scum),.80,max(j,lost));lean=((float2(h,h2)-.5)*.055+(1.-smoothstep(.15,.75,i2))*sign(q)*.34)*close*(1.-lost);""")

# ---- metal --------------------------------------------------------------------------------
S["Brass"] = ("Wear Brushed", WEAR + """
float4 s=HTL_TX(Brushed,1./48.,.0);float tar=smoothstep(.42,.74,b.r*.5+b.g*.32+s.a*.18),spot=smoothstep(.80,1.02,b.g*.7+a.g*.3);
c=T*(.62+.76*s.b);c=lerp(c,c*float3(.52,.41,.28),tar*.70);c=lerp(c,float3(.090,.052,.026),spot*.55);c=lerp(c,c*.80,s.a*.35);Metal=1.-spot*.45;Rough=.24+.17*s.a+.22*tar+.25*spot;lean=(s.rg*2.-1.)*.55;""")
S["SteelBrushed"] = ("Wear Brushed", WEAR + """
float4 s=HTL_TX(Brushed,1./60.,.0);float film=smoothstep(.40,.80,b.r*.5+b.g*.5),run=smoothstep(.58,.98,b.b*.6+a.b*.4)*(1.-up),rot=smoothstep(.86,1.,b.g*.8+a.g*.2)*film;
c=T*(.80+.40*s.b);c=lerp(c,c*float3(.74,.68,.57),film*.45);c=lerp(c,c*float3(.62,.55,.44),run*.5);c=lerp(c,float3(.130,.070,.034),rot*.45);Metal=1.-rot*.4-film*.08;Rough=.25+.15*s.a+.16*film+.14*run+.3*rot;lean=(s.rg*2.-1.)*.50+(float2(b.g,a.g)-.5)*.014;""")

# ---- outside ------------------------------------------------------------------------------
S["Terracotta"] = ("Wear Glaze", WEAR + """
float2 e=w/float2(60.,40.);float row=floor(e.y);e.x+=frac(row*.5);float2 id=float2(floor(e.x),row),q=(e-id-.5)*float2(60.,40.),i2=float2(30.,20.)-abs(q);float h=HTL_HASH(id),h2=HTL_HASH(id.yx+5.);
float4 s=HTL_TX(Glaze,1./95.,float2(h,h2));float jx=HTL_LINE(i2.x,.35,fw.x),jy=HTL_LINE(i2.y,.35,fw.y),j=max(jx,jy)*saturate(1.6-max(fw.x,fw.y)/14.)+.03*saturate(max(fw.x,fw.y)/14.-.6);
c=T*(.35+1.30*s.b)*(.86+.28*h);c=lerp(c,c*float3(1.06,.95,.80),h2*.7);
float4 far=HTL_TX(Wear,float2(1./390.,1./2900.),.21);float run=far.b*.62+a.b*.20+b.b*.18,grime=smoothstep(.30,.86,run*.50+far.r*.25+a.r*.25),near=exp(-min(i2.x,i2.y)/2.6);grime*=.35+.65*smoothstep(.25,.85,a.r*.5+far.r*.5);c*=1.-grime*.40;c=lerp(c,c*float3(.50,.46,.40),near*(.35+.5*b.g)*saturate(1.3-max(fw.x,fw.y)/6.));
float2 cn=max(5.5-i2,.0);float chip=step(.90,h2)*smoothstep(3.6,4.4,length(cn)+b.g*2.4)*saturate(1.5-max(fw.x,fw.y)/3.);c=lerp(c,float3(.33,.165,.090)*(.6+.7*b.g),chip);c=lerp(c,float3(.040,.036,.031),j);
float wet=Rain*lerp(.62+.38*smoothstep(.30,.80,run),1.,up);c*=lerp(1.,.66,wet);Rough=lerp(lerp(.40,.62,grime),.85,max(j,chip));Rough=lerp(Rough,lerp(.10,.34,max(j,chip)),wet);
lean=(s.rg*2.-1.)*lerp(.9,.35,wet)+(float2(h,h2)-.5)*.016+(1.-smoothstep(.2,1.5,i2))*sign(q)*.30*saturate(1.4-max(fw.x,fw.y)/1.6);""")
BRICK = """float2 e=w/float2(22.5,7.5);float row=floor(e.y);e.x+=frac(row*.5);float2 bi=float2(floor(e.x),row),pf=fw/float2(22.5,7.5);float close=saturate(1.35-max(pf.x,pf.y)*1.5),bh=HTL_HASH(bi);
float j=max(HTL_GRID(w.x+frac(row*.5)*22.5,22.5,.5,fw.x),HTL_GRID(w.y,7.5,.5,fw.y));"""
S["CityBrick"] = ("Wear", WEAR + BRICK + """
float4 far=HTL_TX(Wear,float2(1./430.,1./3100.),.13);float run=far.b*.65+a.b*.35,soot=smoothstep(.34,.90,run*.36+far.r*.32+a.r*.32);c=T*(1.+(bh-.5)*.62*close)*(.86+.28*b.g);c=lerp(c,float3(.085,.080,.072)*(.5+lum*2.),j*.62);c*=1.-soot*.48;
float wet=Rain*(.62+.38*smoothstep(.30,.80,run));c*=lerp(1.,.64,wet);Rough=lerp(.86,.40,wet)+j*.12;float2 q=(e-bi-.5)*float2(22.5,7.5),i2=float2(11.25,3.75)-abs(q);lean=((1.-smoothstep(.4,1.1,i2))*sign(q)*.45+(float2(bh,HTL_HASH(bi+3.))-.5)*.10)*close;""")
S["CityWindows"] = ("Wear", WEAR + BRICK + """
float2 per=float2(200.,330.),id=floor(w/per),q=(w/per-id-.5)*per;q.y+=8.;float plane=floor(dot(P.xy,N.xy)/97.+.5);id+=float2(plane*7.,plane*3.);float h=HTL_HASH(id),h2=HTL_HASH(id.yx+17.),h3=HTL_HASH(id+51.),house=HTL_HASH(float2(plane,floor(w.x/2600.)));
float run=b.b*.4+a.b*.6,soot=smoothstep(.34,.76,run*.45+a.r*.55);c=T*(1.+(bh-.5)*.50*close)*(.80+.4*a.g);c=lerp(c,T*.55+.02,j*.45);
float2 hs=float2(58.,94.);float box=HTL_LINE(q.x,hs.x,fw.x)*HTL_LINE(q.y,hs.y,fw.y);
float sill=HTL_LINE(q.x,68.,fw.x)*HTL_LINE(q.y+99.5,5.5,fw.y),head=HTL_LINE(q.x,70.,fw.x)*HTL_LINE(q.y-103.,9.,fw.y),band=HTL_GRID(w.y,330.,9.,fw.y);float under=HTL_LINE(q.x,62.,fw.x)*smoothstep(-103.,-108.,q.y)*smoothstep(-165.,-105.,q.y);
c=lerp(c,T*1.25+.012,max(max(sill,head),band)*.75);c*=1.-under*(.25+.5*b.b);c*=1.-soot*.45;float wet=Rain*(.4+.6*smoothstep(.36,.62,run));c*=lerp(1.,.60,wet);Rough=lerp(.84,.42,wet);
// The room behind: where the line of sight meets its box, 2 m wide, 3 m high, 3.2 m deep.
float3 dir=float3(dot(-V,Sx),dot(-V,Sy),max(vn,.05));dir/=dir.z;dir.xy+=float2(.0013,.0017);float2 wall=float2(96.,140.),hit=(sign(dir.xy)*wall-q)/dir.xy;float far=min(min(max(hit.x,.0),max(hit.y,.0)),320.);float3 at=float3(q+dir.xy*far,far);
float3 lamp=float3((h2-.5)*110.,h3>.5?96.:-35.,150.+80.*h3);float fall=1./(1.+dot(at-lamp,at-lamp)/9000.);float3 hue=h3<.62?float3(1.,.56,.23):h3<.90?float3(1.,.74,.44):float3(.55,.78,1.);
float side=lerp(12.,50.,frac(h2*7.3)),fold=.80+.20*sin(q.x*.62+3.*sin(q.y*.012+h*40.))*saturate(1.6-fw.x/2.5);float cloth=saturate((abs(q.x)-(58.-side))/max(fw.x,1.)+.5),blind=saturate((q.y-lerp(94.,-60.,frac(h2*3.7)*frac(h3*5.1)))/max(fw.y,1.)+.5);
bool drawn=frac(h3*9.1)>.45;float cover=drawn?cloth:blind;float slat=drawn?fold:.82+.18*sin(q.y*1.05)*saturate(1.5-fw.y/2.);
float on=step(h,.055+.075*house);float glow=lerp(fall*(far<319.?.75:1.),(.20+.34*exp(-dot(q-lamp.xy,q-lamp.xy)/5200.))*slat,cover);Emit=hue*glow*on*box*.40*(.55+.9*h2);
float3 room=lerp(float3(.006,.007,.008),float3(.070,.064,.055)*slat*(.4+.6*h2),cover);float frame=max(max(HTL_LINE(abs(q.x)-56.,2.6,fw.x),HTL_LINE(abs(q.y)-92.,2.6,fw.y)),max(HTL_LINE(q.x,1.6,fw.x)*step(.35,house),HTL_LINE(q.y-4.,2.6,fw.y)));
float reveal=saturate(1.-(94.-q.y)/14.)*.6;room*=1.-reveal;float3 wood=float3(.075,.072,.066)*(.4+.9*frac(house*5.3));c=lerp(c,lerp(room,wood,frame),box);Emit*=1.-frame*.92;Rough=lerp(Rough,lerp(.13,.45,frame),box);
float2 i2=float2(11.25,3.75)-abs((e-bi-.5)*float2(22.5,7.5));lean=lerp((1.-smoothstep(.4,1.1,i2))*sign(e-bi-.5)*.4*close,(float2(h,h2)-.5)*.030*(1.-frame),box);lean.y+=(sill-head*.3)*.25;""")
S["Pane"] = ("Wear", WEAR + """
// Drops that sit still, two sizes, and heavy ones that run down in jerks and leave a wet track.
float close=saturate(1.5-max(fw.x,fw.y)/.55);float2 slope=float2(.0,.0);float bead=.0;BRANCH if(close>.0){float2 e=w/1.7,id=floor(e),q=e-id-.5;float h=HTL_HASH(id),h2=HTL_HASH(id.yx+3.);float2 o=q-(float2(h,h2)-.5)*.55;float r=.10+.24*h*h2,k=saturate(1.-dot(o,o)/(r*r));bead=k;slope=o/r*step(.001,k);
e=w/.72+.31;id=floor(e);q=e-id-.5;h=HTL_HASH(id+11.);h2=HTL_HASH(id.yx+29.);o=q-(float2(h,h2)-.5)*.5;r=.30*h*step(.35,h2);k=saturate(1.-dot(o,o)/max(r*r,.0001));bead=max(bead,k*.8);slope+=o/max(r,.01)*step(.001,k)*.7;
float lane=floor(w.x/4.6);h=HTL_HASH(float2(lane,7.));h2=HTL_HASH(float2(lane,19.));float t=Time*(.05+.10*h)+h2*9.,y=w.y/130.+t+.10*sin(t*9.+h*30.),cell=floor(y),fy=(y-cell)*130.,live=step(HTL_HASH(float2(lane,cell)),.55)*Rain;
float x=w.x-(lane+.5)*4.6-(h-.5)*2.+.7*sin(w.y*.11+h*40.)+.3*sin(w.y*.37);float head=saturate(1.-(x*x+(fy-4.)*(fy-4.)*.35)/.30),track=saturate(1.-abs(x)/.34)*smoothstep(100.,6.,fy)*step(4.,fy)*live;head*=live;
bead*=1.-track;slope*=1.-saturate(track*3.);slope+=float2(x*2.6,.0)*track+float2(x*2.2,(fy-4.)*.8)*step(.001,head);bead=max(bead*lerp(.35,1.,Rain),max(track*.65,head));bead*=close;}
float dirt=smoothstep(.46,.86,b.r*.4+b.g*.3+b.b*.3);c=lerp(T*.35,float3(.075,.070,.060),.35+.65*dirt);Rough=lerp(.07,.40,dirt*(1.-bead));lean=slope*.55*close*saturate(bead*6.)+(float2(a.g,b.g)-.5)*.02;
Opac=saturate(.13+.24*dirt+.20*smoothstep(.0,.35,bead)*(1.-smoothstep(.35,1.,bead))+.10*bead+.45*pow(1.-vn,4.));""")

# ---- ceilings, service rooms, water --------------------------------------------------------
S["CeilingTile"] = ("Wear Fibre", WEAR + """
float2 e=w/60.,id=floor(e),q=(e-id-.5)*60.,n=abs(q);float h=HTL_HASH(id),h2=HTL_HASH(id.yx+5.),edge=30.-max(n.x,n.y);bool turn=h2>.5;float4 s=HTL_TQ(Fibre,(turn?w.yx:w)/60.+h,(turn?Gx.yx:Gx)/60.,(turn?Gy.yx:Gy)/60.);
c=T*(.30+1.40*s.b)*(.93+.10*h);float sag=smoothstep(.70,1.,h2)*.9+.04;lean=(s.rg*2.-1.)*.9-q/30.*(1.-q*q/900.)*sag*.22;c*=1.-sag*.16*smoothstep(8.,.0,edge);
float m=a.r*.38+b.r*.32+b.g*.05+sag*.26*(1.-dot(q,q)/1500.),wet=smoothstep(.760,.790,m)*step(.62,HTL_HASH(floor(w/180.)+11.)),tide=wet*(1.-smoothstep(.775,.83,m));c=lerp(c,c*float3(.88,.77,.60),wet*.5);c=lerp(c,c*float3(.70,.52,.33),tide*.55);Rough=.92;
float bar=saturate((1.25-edge)/max(fw.x,fw.y)+.5);bar=lerp(bar,.08,smoothstep(14.,40.,max(fw.x,fw.y)));float gap=HTL_LINE(edge-1.45,.28,max(fw.x,fw.y));c*=1.-gap*.75;c=lerp(c,T*.96*lerp(float3(1.,1.,1.),float3(.62,.42,.26),smoothstep(.62,.78,b.g*.6+a.r*.4)*.6),bar);Rough=lerp(Rough,.42,bar);lean*=1.-bar;""")
S["Lino"] = ("Wear Stone", WEAR + """
// Vinyl tiles, 30.5 cm, marbled in the mix. The wax is gone where people walk and yellow where they do not.
float2 e=w/30.5,id=floor(e);float h=HTL_HASH(id),h2=HTL_HASH(id.yx+5.);bool turn=frac((id.x+id.y)*.5)>.25;float2 q=turn?w.yx:w,gx=turn?Gx.yx:Gx,gy=turn?Gy.yx:Gy;float2 k=float2(1./34.,1./62.);float4 s=HTL_TQ(Stone,q*k+float2(h,h2),gx*k,gy*k);
c=T*(.58+.84*s.b)*(.93+.14*h2);c=lerp(c,T*1.35+.01,smoothstep(.72,.95,s.r)*.22);float walk=smoothstep(.40,.72,a.r*.6+b.g*.4);c=lerp(c*float3(1.02,.93,.72),c*.92,walk);c=lerp(c,c*float3(.50,.44,.35),smoothstep(.50,1.,b.r*.4+b.g*.6)*.45);c*=1.-b.a*.48;
float j=max(HTL_GRID(w.x,30.5,.045,fw.x),HTL_GRID(w.y,30.5,.045,fw.y));float2 i2=(.5-abs(e-id-.5))*30.5;float rim=exp(-min(i2.x,i2.y)/.9)*saturate(1.3-max(fw.x,fw.y)/2.);c*=1.-j*.75-rim*.20;Rough=lerp(.24,.52,walk)+b.a*.12+rim*.12;lean=(float2(h,h2)-.5)*.018;""")
S["PoolWater"] = ("Wear", """
float2 dr=float2(Time*.9,Time*.6);float4 a=HTL_TX(Wear,1./520.,dr/520.),b=HTL_TX(Wear,1./210.,.37-dr/330.);float lum=dot(T,float3(.3,.59,.11));float3 deep=lerp(float3(.0045,.0070,.0050),T*.10,.5);
float film=smoothstep(.60,.70,a.r*.55+b.g*.45),scum=smoothstep(.735,.765,a.r*.50+b.r*.22+b.g*.28);c=lerp(deep,float3(.020,.024,.012),film*.55);c=lerp(c,float3(.060,.058,.026)*(.5+b.g),scum*.85);
float2 e=w/3.1+dr*.02,id=floor(e);float speck=step(.965,HTL_HASH(id))*saturate((.16+.3*HTL_HASH(id+3.)-length((e-id-.5)*float2(1.,1.5)))*12.)*saturate(1.4-max(fw.x,fw.y)/1.8)*step(.35,b.r);c=lerp(c,float3(.10,.075,.045),speck*.8);Rough=lerp(.05,.22,film);Rough=lerp(Rough,.72,max(scum,speck));
float2 ph=w*float2(.021,.017)+float2(Time*.21,-Time*.17);lean=float2(sin(ph.x+1.7*sin(ph.y*1.3)),sin(ph.y*1.2+1.4*sin(ph.x*1.1)))*.0055+float2(cos(w.x*.083+w.y*.051+Time*.5),cos(w.y*.077-w.x*.043-Time*.43))*.003+(float2(b.r,a.g)-.5)*.006;""")
