"""Import the district wall marks and soundscapes, then author the grime and weathered surfaces.
Run marks.ps1 and sounds.py first, then from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
"""
import glob, os
import unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__))
BASE = "/Game/Night/Maps"
LIB, TOOLS, EDIT = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary
COLOR, NORMAL, MASKS = (getattr(ue.MaterialSamplerType, "SAMPLERTYPE_" + k) for k in ("COLOR", "NORMAL", "MASKS"))
LIB.make_directory(BASE)

def bring(file, base):
    name = os.path.splitext(os.path.basename(file))[0]
    task = ue.AssetImportTask(); task.filename = file; task.destination_path = base; task.destination_name = name
    task.automated = task.replace_existing = task.save = True
    TOOLS.import_asset_tasks([task])
    asset = LIB.load_asset(base + "/" + name)
    if asset is None: raise RuntimeError("Import failed: " + name)
    return asset

for f in sorted(glob.glob(HERE + "/Sounds/*.wav")):
    s = bring(f, BASE + "/Audio")
    s.set_editor_property("looping", os.path.basename(f)[:-4] in ("Buzz", "Rain", "Wind", "Blizzard", "Embers", "Below", "Flies", "Winch", "Carrier"))
    LIB.save_loaded_asset(s)
marks = bring(HERE + "/Textures/Marks.png", BASE)
marks.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7)
LIB.save_loaded_asset(marks)

def node(mat, cls, **props):
    n = EDIT.create_material_expression(mat, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def wire(a, out, b, pin):
    if not EDIT.connect_material_expressions(a, out, b, pin): raise RuntimeError("Cannot connect " + pin)
def prop(a, out, name):
    if not EDIT.connect_material_property(a, out, getattr(ue.MaterialProperty, "MP_" + name)): raise RuntimeError("Cannot connect " + name)
def custom(mat, code, kind, **src):
    n = node(mat, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in src: p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins)
    for k, (s, o) in src.items(): wire(s, o, n, k)
    return n
def const(mat, v): return (node(mat, ue.MaterialExpressionConstant, r=v), "")
def begin(name):
    path = BASE + "/M_" + name
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    return mat
NOISE = """
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);}
 float F(float3 p){return V(p)*.5+V(p*2.13+3)*.27+V(p*4.31+7)*.15+V(p*9.1+1)*.08;} } n;
"""
# ---- Mesh decals. The whole part of U picks the kind of grime, vertex alpha is its seed.
GRIME = NOISE + """
float k=floor(UV.x+.001);float2 q=float2(frac(UV.x),saturate(UV.y));float s=S*97+k*13;float2 c=q*2-1;float r=length(c);
float rim=saturate((1-max(abs(c.x),abs(c.y)))*5),soft=saturate(1.25-r*1.25);
float a=0,rough=.82;float3 t=T;
float big=n.F(float3(q*4.2,s)),fine=n.F(float3(q*19,s+5));
if(k<.5){float col=n.F(float3(q.x*13,q.y*.9,s));float len=.25+.95*n.V(float3(q.x*9,s,2));a=smoothstep(.40,.72,col)*saturate((len-q.y)*2.6)*saturate(q.y*22)*rim*.75;rough=.7;}
else if(k<1.5){float ang=atan2(c.y,c.x);float edge=.26+.55*pow(n.V(float3(ang*3.2,s,1)),2.2)+.10*n.V(float3(ang*11,s,3));float core=smoothstep(edge,edge-.10,r);
 float2 g=q*13;float2 id=floor(g),f=frac(g)-.5;float h=n.H(float3(id,s));float d=smoothstep(.34*h*h,.18*h*h,length(f+(h-.5)*.3))*step(.5,n.H(float3(id.yx,s+2)))*saturate(1.35-r*1.3);
 float run=smoothstep(.62,.7,n.V(float3(q.x*15,s,8)))*step(0,c.y)*smoothstep(.9,.1,c.y)*step(abs(c.x),.34);a=max(max(core,d),run*.9)*.96;rough=lerp(.16,.42,fine);t*=lerp(.55,1.1,big);}
else if(k<2.5){float v=big*.62+fine*.38;float m=smoothstep(.40,.60,v+soft*.32-.16);a=m*rim*.86*lerp(.65,1,fine);t*=lerp(.45,1.25,fine);rough=.95;}
else if(k<3.5){float e=soft+(big-.5)*1.05;a=smoothstep(.36,.46,e)*rim*.90;rough=.035;t*=.55;}
else if(k<4.5){float e=big*.7+fine*.3+(soft-.6)*.35;a=smoothstep(.50,.515,e)*rim;float lip=smoothstep(.50,.515,e)-smoothstep(.535,.56,e);t=lerp(t*lerp(.8,1.12,fine),t*1.75,lip*.7);rough=.9;}
else if(k<5.5){float col=n.F(float3(q.x*20,q.y*.7,s));float len=.35+.8*n.V(float3(q.x*13,s,2));a=smoothstep(.42,.66,col)*saturate((len-q.y)*2)*saturate(q.y*18)*rim*.88;a=max(a,smoothstep(.24,.05,length(float2(c.x,(q.y-.06)*3)))*.9);t=lerp(t,t*float3(1.5,1.05,.7),fine);rough=.88;}
else if(k<6.5){float2 w=q*3.1+float2(n.V(float3(q*5,s)),n.V(float3(q*5,s+9)))*.75;float l=abs(n.V(float3(w,s))-.5);float l2=abs(n.V(float3(w*2.3,s+4))-.5);a=max(smoothstep(.024,.006,l),smoothstep(.016,.003,l2)*.7)*saturate(soft*1.6)*rim*.95;}
else if(k<7.5){float w=.16+.72*(1-q.y);float e=saturate((w-abs(c.x))*2.6+(big-.5)*.8);a=e*saturate(q.y*3)*saturate((1-q.y)*9+.25)*.93*rim;t*=lerp(.6,1,fine);rough=.96;}
else if(k<8.5){a=smoothstep(.46,.74,big*.55+fine*.45)*rim*.74;rough=.93;t*=lerp(.7,1.2,fine);}
else if(k<9.5){float lane=smoothstep(.52,.12,abs(c.x+.22*(n.V(float3(q.y*3,s,1))-.5)));a=lane*smoothstep(.30,.62,n.F(float3(q.x*24,q.y*2.4,s))*.8+(1-q.y)*.45)*rim*.95;rough=.3;}
else if(k<10.5){float v=fine*.55+big*.45;a=smoothstep(.40,.52,v+(q.y-.5)*.42)*rim*.94;t*=lerp(.35,1.35,n.F(float3(q*46,s)));rough=.97;}
else if(k<11.5){float e=soft+(big-.5)*.7;float ring=smoothstep(.30,.38,e)*smoothstep(.56,.40,e);a=(ring*.8+smoothstep(.36,.6,e)*.34)*rim;}
else if(k<12.5){float x=c.x*2.6+c.y*.7;float f=abs(frac(x)-.5);a=smoothstep(.12*(1-abs(c.y)),.0,f)*step(abs(x),2)*saturate(1.1-abs(c.y))*.95;}
else if(k<13.5){float e=soft+(big-.5)*.85;a=smoothstep(.26,.62,e)*rim*.96;rough=.62;t*=lerp(.86,1.06,fine);}
else if(k<14.5){a=smoothstep(.30,.80,big+soft*.35)*rim*.82;rough=.98;t*=lerp(.75,1.15,fine);}
else if(k<15.5){float w=abs(abs(c.x)-.55);a=smoothstep(.16,.12,w)*(.45+.55*step(.38,frac(q.y*22+abs(c.x)*3)))*smoothstep(.2,.55,big+.18)*saturate((1-abs(c.y))*6)*.8;rough=.6;}
else{a=M.a*lerp(.45,1,smoothstep(.22,.52,big*.5+fine*.5));t*=M.rgb;rough=.72;}
"""
mat = begin("Grime")
mat.set_editor_property("material_domain", ue.MaterialDomain.MD_DEFERRED_DECAL)
mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
uv, tint = node(mat, ue.MaterialExpressionTextureCoordinate), node(mat, ue.MaterialExpressionVertexColor)
place = custom(mat, "float i=max(0,floor(UV.x+.001)-16);float2 q=float2(frac(UV.x),saturate(UV.y));return (float2(fmod(i,4),floor(i/4+.001))+clamp(q,.012,.988))/4;", 2, UV=(uv, ""))
sheet = node(mat, ue.MaterialExpressionTextureSample, texture=marks, sampler_type=COLOR); wire(place, "", sheet, "UVs")
src = dict(UV=(uv, ""), T=(tint, ""), S=(tint, "A"), M=(sheet, "RGBA"))
prop(custom(mat, GRIME + "return t;", 3, **src), "", "BASE_COLOR")
prop(custom(mat, GRIME + "return rough;", 1, **src), "", "ROUGHNESS")
prop(custom(mat, GRIME + "return saturate(a);", 1, **src), "", "OPACITY")
prop(const(mat, 0)[0], "", "METALLIC")
LIB.save_loaded_asset(mat)

# ---- Weathered surfaces. UVs come from the builder at 300 cm a tile unless noted.
def tex(path): 
    t = LIB.load_asset(path)
    if t is None: raise RuntimeError("Missing " + path)
    return t
def surface(name, tile, colour, rough, scale=1.0, bend=1.0, metal=None, twosided=False, normal=None):
    mat = begin(name); mat.set_editor_property("two_sided", twosided)
    mat.set_editor_property("used_with_instanced_static_meshes", True)
    uv = node(mat, ue.MaterialExpressionTextureCoordinate, u_tiling=scale, v_tiling=scale)
    s = {}
    for k, kind in (("C", COLOR), ("N", NORMAL), ("M", MASKS)):
        s[k] = node(mat, ue.MaterialExpressionTextureSample, texture=tex("/Game/Night/" + tile + k), sampler_type=kind); wire(uv, "", s[k], "UVs")
    src = dict(C=(s["C"], "RGB"), M=(s["M"], "RGB"), T=(node(mat, ue.MaterialExpressionVertexColor), ""), P=(node(mat, ue.MaterialExpressionWorldPosition), ""), N=(node(mat, ue.MaterialExpressionVertexNormalWS), ""))
    head = NOISE + "float3 q=P;float up=saturate(N.z);float lum=dot(C,float3(.3,.59,.11));float b=n.F(q/170),f=n.F(q/31),g=n.F(q/8);float along=dot(q.xy,float2(-N.y,N.x));\n"
    prop(custom(mat, head + colour, 3, **src), "", "BASE_COLOR"); prop(custom(mat, head + rough, 1, **src), "", "ROUGHNESS")
    prop(custom(mat, (normal or "return normalize(float3(B.xy*K,B.z));"), 3, B=(s["N"], "RGB"), K=const(mat, bend), P=src["P"], W=src["N"]), "", "NORMAL")
    prop(s["M"], "R", "AMBIENT_OCCLUSION")
    if metal: prop(custom(mat, head + metal, 1, **src), "", "METALLIC")
    LIB.save_loaded_asset(mat); ue.log("MAP SURFACE " + name)

RUST = "float eat=smoothstep(.40,.60,b*.5+f*.34+g*.16+(1-saturate(q.z*0))*.03);float drip=smoothstep(.55,.8,n.F(float3(along/11,q.z/160,3)))*(1-up);eat=saturate(eat+drip*.5);"
surface("Rust", "Render/T_painted_", RUST + "float3 rust=lerp(float3(.055,.022,.012),float3(.23,.085,.030),f)*lerp(.6,1.35,g);return lerp(C*T*1.15*lerp(.7,1.05,b),rust,eat);", RUST + "return lerp(clamp(M.g,.25,.8),.93,eat);", metal=RUST + "return .55*(1-eat);", twosided=True)
# Painted plaster coming off a damp wall, dark mould rising from the skirting.
PEEL = "float off=b*.55+f*.35+g*.10;float bare=smoothstep(.535,.55,off),lip=bare-smoothstep(.565,.60,off);float damp=smoothstep(.45,.8,n.F(float3(along/60,q.z/240,5))),mould=smoothstep(.52,.70,f*.5+g*.2+damp*.42);"
surface("Peel", "Town/T_Plaster_", PEEL + "float3 paint=T*lerp(.62,1.06,b)*lerp(.85,1.1,lum);float3 under=float3(.23,.20,.165)*lerp(.6,1.2,g);float3 c=lerp(paint,under,bare)*(1-.35*damp);c=lerp(c,paint*1.35,lip*.55);return lerp(c,float3(.022,.027,.019),mould*.82);", PEEL + "return lerp(.72,.93,bare)-damp*.22;", bend=1.4)
# Old ceramic tiles with dirty grout; some are gone.
TILE = "float2 w=abs(N.z)>.7?q.xy:float2(along,q.z);float2 e=w/15.2;float2 id=floor(e),r=min(frac(e),1-frac(e));float grout=1-smoothstep(.035,.06,min(r.x,r.y));float h=n.H(float3(id,abs(N.z)>.7?3:9));float gone=step(.93,h*.7+n.V(float3(id/5,2))*.42);"
surface("Tile", "Render/T_concrete_", TILE + "float3 glaze=T*lerp(.72,1.02,frac(h*7.3))*lerp(.66,1.04,b);float3 c=lerp(glaze,float3(.052,.045,.036),grout);c=lerp(c,C*.42,gone);return c*lerp(1,.45,smoothstep(.5,.74,f*.6+b*.4));", TILE + "return lerp(lerp(.13,.42,smoothstep(.35,.65,f)),.92,max(grout,gone));", bend=.35)
surface("Rock", "Render/T_concrete_", "float strata=n.F(float3(q.xy/260,q.z/34));return T*lerp(.35,1.2,strata)*lerp(.55,1.2,f)*lerp(.8,1.1,lum);", "return lerp(.55,.95,f);", bend=2.4)
surface("Snow", "Town/T_Yard_", "float bare=smoothstep(.63,.74,b*.6+f*.4)*(1-up*.4);float3 c=lerp(float3(.60,.67,.76),float3(.80,.85,.90),f)*lerp(.80,1,b)*T;return lerp(c,C*.32,bare*.8);", "return lerp(.52,.80,g);", bend=.45)
surface("Ash", "Town/T_Yard_", "float w=smoothstep(.42,.62,b*.5+f*.5);float3 soil=C*float3(.40,.33,.28)*T;float3 ash=float3(.215,.205,.19)*lerp(.7,1.15,g)*T;float ember=0;return lerp(soil,ash,w);", "return lerp(.86,.98,f);", scale=1.4, bend=1.1)
surface("Char", "Town/T_Siding_", "float cell=smoothstep(.34,.50,abs(n.V(q/float3(5,5,9))-.5)*2);float3 c=lerp(float3(.012,.011,.010),float3(.055,.050,.046),lum)*lerp(.7,1.3,f);float grey=smoothstep(.55,.72,b)*up;return lerp(c*T*1.6,float3(.16,.155,.15),grey*.7)*lerp(.6,1,cell);", "return lerp(.62,.95,f);", bend=1.5)
# Standing water: near black, mirror smooth, with a slow ripple.
mat = begin("Water"); mat.set_editor_property("used_with_instanced_static_meshes", True)
at = dict(P=(node(mat, ue.MaterialExpressionWorldPosition), ""), T=(node(mat, ue.MaterialExpressionVertexColor), ""), S=(node(mat, ue.MaterialExpressionTime), ""))
prop(custom(mat, NOISE + "float3 q=P;float scum=smoothstep(.56,.68,n.F(float3(q.xy/90,S*.01)));return lerp(T*.10,T*.42,scum);", 3, **at), "", "BASE_COLOR")
prop(custom(mat, NOISE + "float3 q=P;return lerp(.03,.55,smoothstep(.56,.68,n.F(float3(q.xy/90,S*.01))));", 1, **at), "", "ROUGHNESS")
prop(custom(mat, NOISE + "float2 p=P.xy/26;float h=n.V(float3(p,S*.8)),x=n.V(float3(p+float2(.12,0),S*.8)),y=n.V(float3(p+float2(0,.12),S*.8));return normalize(float3((h-x)*.55,(h-y)*.55,1));", 3, **at), "", "NORMAL")
LIB.save_loaded_asset(mat)
# Hanging cloth, tarpaulin and curtains move in the wind; the loose end is marked by U.
mat = begin("Cloth"); mat.set_editor_property("two_sided", True); mat.set_editor_property("used_with_instanced_static_meshes", True)
at = dict(P=(node(mat, ue.MaterialExpressionWorldPosition), ""), T=(node(mat, ue.MaterialExpressionVertexColor), ""))
prop(custom(mat, NOISE + "float3 q=P;float w=frac(q.x/1.7+q.y/1.7)*.12+.94;return T*w*lerp(.45,1.1,n.F(q/38))*lerp(1,.42,smoothstep(.55,.7,n.F(q/70+4)));", 3, **at), "", "BASE_COLOR")
prop(const(mat, .93)[0], "", "ROUGHNESS")
flap = custom(mat, "float s=S*1.7+(P.x+P.y)*.011;return float3(sin(s)+.4*sin(s*2.7),cos(s*.8),.25*sin(s*1.9))*9*saturate(U.y);", 3, P=at["P"], S=(node(mat, ue.MaterialExpressionTime), ""), U=(node(mat, ue.MaterialExpressionTextureCoordinate), ""))
prop(flap, "", "WORLD_POSITION_OFFSET")
LIB.save_loaded_asset(mat)
# Falling snow and ash: additive specks whose motion lives in the vertex shader.
for name, sway, fall, colour in (("SnowFall", 60, 210, (.50, .58, .70)), ("AshFall", 34, 46, (.40, .33, .28))):
    mat = begin(name); mat.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT); mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT); mat.set_editor_property("two_sided", True)
    tint = node(mat, ue.MaterialExpressionVertexColor); uv = node(mat, ue.MaterialExpressionTextureCoordinate)
    prop(custom(mat, "float3 c=float3(%f,%f,%f)*(.35+.5*T.g);return lerp(c,float3(2.6,.72,.12),step(.93,T.r)*E)*.16;" % colour, 3, T=(tint, ""), E=const(mat, 1.0 if name == "AshFall" else 0)), "", "EMISSIVE_COLOR")
    prop(custom(mat, "return smoothstep(1,.35,length(UV*2-1))*.8*saturate((D-60)/160)*saturate((1900-D)/500);", 1, UV=(uv, ""), D=(node(mat, ue.MaterialExpressionPixelDepth), "")), "", "OPACITY")
    move = custom(mat, "float z=T.b*900;float d=frac(T.b+S*%f*(.7+.6*T.g)/900)*900;float s=S*(.6+T.r)+T.g*40;return float3(sin(s)*%f+(%f)*(d/900),cos(s*.83)*%f,z-d);" % (fall, sway, 420 if name == "SnowFall" else 60, sway), 3, T=(tint, ""), S=(node(mat, ue.MaterialExpressionTime), ""))
    prop(move, "", "WORLD_POSITION_OFFSET"); LIB.save_loaded_asset(mat)
# Existing surfaces that the instanced clutter also uses.
for path in ("Town/M_Brick", "Town/M_Plaster", "Town/M_Siding", "Town/M_Shingle", "Town/M_Cobble", "Town/M_Yard", "Town/M_Glass", "Town/M_Lit", "Render/M_Concrete", "Render/M_Metal", "NextIteration/M_weathered_planks", "M_Base"):
    mat = LIB.load_asset("/Game/Night/" + path); mat.set_editor_property("used_with_instanced_static_meshes", True); LIB.save_loaded_asset(mat)
ue.log("DISTRICT MATERIALS COMPLETE")
