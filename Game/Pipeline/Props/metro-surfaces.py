"""The subway's own surfaces: glazed brick tile, ribbed train steel and ballast. All procedural, in world space.
UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi
Ends with the same surface pass as Pipeline/Surface/surfaces.py, without touching any other material."""
import os, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__))
src=open(os.path.join(HERE,"materials.py"),encoding="utf8").read(); exec(src[:src.index("def common(mat)")]) # node, wire, prop, custom, begin, NOISE
BASE="/Game/Night/Metro"; LIB.make_directory(BASE)
# along: where we are along a wall. px: about how wide a pixel is here in cm, so that fine lines fade instead of crawling.
HEAD=NOISE.split("float3 q=P;")[0]+"""
#define FEW(p) (n.V(p)*.66+n.V((p)*2.37+3)*.34)
float3 q=P;float up=smoothstep(.6,.8,abs(N.z));float2 A2=float2(-N.y,N.x);float along=dot(q.xy,A2);float3 Side=float3(A2,0);
float px=max(Depth,30)*.0012;float b=n.F(q/170),f=n.F(q/31),g=n.F(q/8);
"""
# The same patches from fewer octaves, with the same spread, for the tile and the stone.
LIGHT=HEAD.replace("b=n.F(q/170),f=n.F(q/31),g=n.F(q/8)","b=FEW(q/170)*.8+.1,f=FEW(q/31)*.8+.1,g=n.V(q/7)*.6+.2")
ONLY=os.environ.get("METRO_ONLY","").split(",") if os.environ.get("METRO_ONLY") else None # e.g. SubwayTile,Ballast
def surface(name,code,colour,rough,normal,metal=None,HEAD=HEAD):
    if ONLY and name not in ONLY: return
    mat=begin(name); mat.set_editor_property("tangent_space_normal",False)
    s=dict(T=(node(mat,ue.MaterialExpressionVertexColor),""),P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),Depth=(node(mat,ue.MaterialExpressionPixelDepth),""))
    prop(custom(mat,HEAD+code+colour,3,**s),"","BASE_COLOR"); prop(custom(mat,HEAD+code+rough,1,**s),"","ROUGHNESS"); prop(custom(mat,HEAD+code+normal,3,**s),"","NORMAL")
    if metal: prop(custom(mat,HEAD+code+metal,1,**s),"","METALLIC")
    LIB.save_loaded_asset(mat); ue.log("SURFACE metro "+name)

# 15.2 x 7.6 tiles in running bond, pillowed edges. Clumps have come off and left the mortar bed;
# single tiles are cracked or replaced by a slightly different white. Water runs leave dirt, lime and a wet shine.
TILE="""
float2 w=lerp(float2(along,q.z),q.xy,step(.7,up));float2 e=float2(w.x/15.2,w.y/7.6);float row=floor(e.y);e.x+=frac(row*.5);float2 id=floor(e);
float2 c=(e-id-.5)*float2(15.2,7.6);float2 in2=float2(7.6,3.8)-abs(c);float edge=min(in2.x,in2.y);
float near=saturate(1.5-px/1.1);float grout=(1-smoothstep(.16,.16+.14+px,edge))*lerp(.35,1,near);
float h=n.H(float3(id,3)),h2=n.H(float3(id.yx,11));
float loose=n.V(float3(id*float2(.23,.13),2))*.62+n.V(float3(id*float2(.6,.4),5))*.2+h*.18;float gone=smoothstep(.79,.80,loose);
float chip=step(.90,h2)*smoothstep(1.6,1.2,length((abs(c)-float2(7.6,3.8))*float2(.7,1))+n.V(q*1.7)*.9);
float2 cd;sincos(h*61,cd.x,cd.y);float wob=(n.V(float3(c*.45+h*40,h*9))-.5)*3.2;float hair=min(abs(dot(c,cd)+wob+(h2-.5)*5),abs(dot(c,float2(cd.y,-cd.x*.7))+wob*.8+1.5)+step(0,dot(c,cd))*9);float crack=step(.84,h)*smoothstep(.10+px*.8,.03,hair)*near;
float run=FEW(float3(along/14,q.z/190,3))*(1-up);float dirt=smoothstep(.42,.72,b*.45+f*.25+run*.36);float lime=smoothstep(.63,.75,n.V(float3(along/8,q.z/230,8))*.74+.13)*(1-up);
float wet=smoothstep(.50,.66,n.V(float3(along/23,q.z/200,14))*.45+.08+b*.45);gone=saturate(gone+chip);
"""
surface("SubwayTile",TILE,
 "float3 glaze=T*lerp(.68,.84,h2)*lerp(1,.90,step(.93,h));glaze=lerp(glaze,glaze*float3(.62,.53,.40),dirt*.72);float3 joint=float3(.090,.080,.064)*lerp(.6,1.3,f);float3 bed=float3(.30,.275,.235)*lerp(.55,1.15,g)*lerp(1,.6,dirt);"
 "float3 k=lerp(glaze,joint,max(grout,crack*.85));k=lerp(k,float3(.52,.50,.45)*lerp(.8,1.1,g),lime*.45);k=lerp(k,bed,gone);k*=lerp(1,lerp(.80,.52,max(gone,grout)),wet);return k;",
 "float r=lerp(.34,.50,smoothstep(.35,.65,f));r=lerp(r,.72,dirt*.55);r=lerp(r,.85,lime*.5);r=lerp(r,.90,max(grout,gone));return lerp(r,lerp(.31,.45,max(grout,gone)),wet*.85);",
 "float2 lean=(1-smoothstep(.12,.75,in2))*sign(c)*.42*near+(float2(h,h2)-.5)*.035;lean*=1-gone;"
 "float d=.35;float m0=n.V(q*.9),mx=n.V((q+Side*d)*.9),mz=n.V((q+float3(0,0,d))*.9);lean+=float2(m0-mx,m0-mz)*gone*near*1.1;"
 "return normalize(N+(up>.7?float3(lean,0):Side*lean.x+float3(0,0,lean.y)));",HEAD=LIGHT)

# Bright steel pressed into ribs along the car. Cloudy from years of the washer; black in the grooves,
# orange where the sheets meet and at anything that let water in.
STEEL="""
float v=lerp(q.z,q.y,step(.7,up));float near=saturate(1.6-px/1.6);float ph=v/5.6*6.2832;float rib=cos(ph);float groove=smoothstep(.35,.95,-rib)*lerp(.5,1,near);
float sx=lerp(along,q.x,step(.7,up));float seam=abs(frac(sx/150)-.5)*150;seam=75-seam;float joint=1-smoothstep(.25,.5+px,seam);
float run=FEW(float3(sx/7,q.z/140,3))*(1-up);float grime=smoothstep(.40,.74,b*.40+f*.22+run*.42);float brush=n.V(float3(sx/60,v*3.1,1));
float rot=smoothstep(.60,.76,b*.36+f*.26+g*.12+run*.12+.26*(1-smoothstep(0,9,seam))+.06*groove);
"""
surface("TrainSteel",STEEL,
 "float3 k=T*lerp(.78,1.04,b)*lerp(.94,1.05,brush);k=lerp(k,float3(.075,.068,.056),grime*.55);k*=lerp(1,.42,groove*.75);k=lerp(k,lerp(float3(.075,.030,.014),float3(.30,.115,.040),f)*lerp(.6,1.25,g),rot*.85);return lerp(k,float3(.02,.018,.016),joint*.8);",
 "float r=lerp(.27,.44,f)+(brush-.5)*.10;r=lerp(r,.70,grime*.7);r=lerp(r,.75,groove*.4);return lerp(r,.92,max(rot*.9,joint*.6));",
 "float lean=sin(ph)*.42*near;float flat=(n.V(q/36)-n.V((q+Side*7)/36))*.10;float dip=(n.V(q/36)-n.V((q+float3(0,0,7))/36))*.08;return normalize(N+(up>.7?float3(flat,lean,0):Side*flat+float3(0,0,lean+dip)));",
 "return .92*(1-rot*.85)*(1-grime*.45)*(1-joint*.6);")

# Crushed stone: every lump is a small solid cut by flat planes, thrown in at its own height and angle, and
# the highest one shows. So outlines are straight, faces meet in hard ridges and lumps bury each other.
BALLAST="""
float2 w=q.xy+float2(q.z*.37,q.z*.21);float near=saturate(1.5-px/2.2);float2 e=w/5.0,i=floor(e);float best=-9,next=-9;float2 lean=0,who=0;float face=0;
for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){float2 k=i+float2(x,y);float a=n.H(float3(k,1)),c=n.H(float3(k,7)),m=n.H(float3(k,4));float2 v=e-k-.08-.84*float2(a,c);
 float2 r;sincos(m*6.2832,r.x,r.y);float2 u=float2(dot(v,r.yx*float2(1,-1)),dot(v,r));float lift=frac(m*7.3+a)*.42;
 float2 tilt=float2(frac(a*13.7),frac(c*17.3))*.9-.45;float2 cut=float2(lerp(.9,1.5,frac(c*5.1)),lerp(1.3,2.1,frac(a*9.7)));float2 sg=step(0,u)*2-1;
 float3 pl=float3(dot(tilt,u)*-1,.50-cut.x*abs(u.x),.52-cut.y*abs(u.y));float cor=.40-dot(u,float2(.95,.80)*(c>.5?1:-1));
 float2 t=tilt;float low=pl.x,id=.1;if(pl.y<low){low=pl.y;t=float2(cut.x*sg.x,.15);id=.35+.2*sg.x;}if(pl.z<low){low=pl.z;t=float2(-.1,cut.y*sg.y);id=.65+.2*sg.y;}if(cor<low){low=cor;t=float2(.95,.80)*(c>.5?1:-1);id=.98;}
 low+=lift;if(low>best){next=best;best=low;who=k;face=id;lean=t.x*float2(r.y,-r.x)+t.y*r;}else next=max(next,low);}
float h=n.H(float3(who,3)),h2=n.H(float3(who,5));float deep=smoothstep(-.42,.24,best)*lerp(.45,1,smoothstep(0,.07,best-next));
float oil=smoothstep(.52,.70,b*.62+f*.38);
"""
surface("Ballast",BALLAST,
 "float3 k=T*.30*lerp(.68,lerp(.40,1.0,h)*lerp(.78,1.12,frac(face*3.7+h2)),near)*lerp(.78,1.15,g);k*=lerp(float3(1.06,.97,.88),float3(.95,.99,1.03),h2);k*=lerp(.62,lerp(.07,1,deep),near);"
 "float dust=smoothstep(.56,.76,n.V(q/80+4)*.74+.13);k=lerp(k,float3(.105,.092,.072),dust*.30*deep);return lerp(k,k*.35+float3(.003,.0025,.002),oil*.85);",
 "return lerp(lerp(.80,.97,g),lerp(.30,.52,g),oil*.8);",
 "float2 chip=float2(n.V(q*1.1),n.V(q*1.1+9))-.5;return normalize(N+float3((lean*.62+chip*.30)*near,0));",HEAD=LIGHT)

# ---- the surface pass, from its own script
s2=open(os.path.join(HERE,"../Surface/surfaces.py"),encoding="utf8").read()
cut=lambda a,b: s2[s2.index(a):s2.index(b)]
exec(cut("def must(","# ---- maps, skies")); BASE="/Game/Night/Surface"; MAP={k:must(LIB.load_asset(BASE+"/T_"+k),k) for k in ("Grit","Scratch","Soil")}; WEATHER=must(LIB.load_asset(BASE+"/Weather"),"Weather")
NIGHT="/Game/Night/"; MP=ue.MaterialProperty; LINEAR=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
exec(cut("def rain(","# The sky takes")); exec(cut('NOISE = """',"# Bare town ground")); G,W,M="Grit","Fibre","Scratch"
exec("METRO="+s2[s2.index("[",s2.index("METRO = ")):s2.index("]",s2.index("METRO = "))+1])
for row in [r for r in METRO if not ONLY or r[0].split("M_")[1] in ONLY]: save(dress(*row))
ue.log("METRO SURFACES COMPLETE")
