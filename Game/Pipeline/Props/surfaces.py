"""Ground, rock and sky for the outlying districts, from Poly Haven textures (CC0).
STAYLIT_TEX=<folder of tex.cjs downloads> STAYLIT_SKY=<folder> UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi"""
import glob, os, re, unreal as ue
src=open(os.path.join(os.path.dirname(os.path.abspath(__file__)),"materials.py"),encoding="utf8").read()
exec(src[:src.index("def common(mat)")]) # node, wire, prop, custom, begin, NOISE, BASE
TEX,SKY=os.environ["STAYLIT_TEX"],os.environ["STAYLIT_SKY"]
def bring(file,name):
    path=BASE+"/"+name
    if LIB.does_asset_exist(path): return LIB.load_asset(path)
    t=ue.AssetImportTask(); t.filename=file; t.destination_path=BASE; t.destination_name=name; t.automated=t.replace_existing=True; t.save=False; TOOLS.import_asset_tasks([t]); a=LIB.load_asset(path)
    if a is None: raise RuntimeError("import "+name)
    return a
def texture(name,k):
    file=glob.glob(f"{TEX}/{name}/{name}_{k}.*")[0]; new=not LIB.does_asset_exist(f"{BASE}/T_{name}_{k}"); t=bring(file,f"T_{name}_{k}")
    if new:
        if k=="N": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb",False); t.set_editor_property("lod_group",ue.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
        if k=="M": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb",False)
        LIB.save_loaded_asset(t)
    return t
KIND=dict(C="COLOR",N="NORMAL",M="MASKS")
def obj(mat,tex,k):
    n=node(mat,ue.MaterialExpressionTextureObject,texture=tex,sampler_type=getattr(ue.MaterialSamplerType,"SAMPLERTYPE_"+KIND[k])); return (n,"")
# Two scales turned against each other and mixed by noise, so no patch repeats next to itself.
FLATS="""
float2 w=P.xy/Tile;float2 w1=float2(w.x*.819-w.y*.574,w.x*.574+w.y*.819)*.618+.37;float mixer=smoothstep(.40,.60,n.F(P/310));
#define PICK(X) lerp(Texture2DSample(X,X##Sampler,w),Texture2DSample(X,X##Sampler,w1),mixer)
"""
WALLS="""
float3 bl=pow(abs(N),4);bl/=dot(bl,1);float3 qa=P/Tile,qb=P/(Tile*2.7)+.31;float mixer=smoothstep(.42,.58,n.F(P/420));
#define TRI(X,p) (Texture2DSample(X,X##Sampler,float2(p.y,-p.z))*bl.x+Texture2DSample(X,X##Sampler,float2(p.x,-p.z))*bl.y+Texture2DSample(X,X##Sampler,p.xy)*bl.z)
#define PICK(X) lerp(TRI(X,qa),TRI(X,qb),mixer)
"""
FIELD=NOISE.split("float3 q=P;")[0]
def tint4(mat):
    v=node(mat,ue.MaterialExpressionVertexColor); j=node(mat,ue.MaterialExpressionAppendVector); wire(v,"",j,"A"); wire(v,"A",j,"B"); return j
def ground(name,sets,tile,wall,colour,rough,normal,emissive=None):
    """sets: letter -> texture name; code sees A C/N/M as AC, AN, AM and so on"""
    mat=begin(name); s=dict(P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),T=(tint4(mat),""),Tile=(node(mat,ue.MaterialExpressionConstant,r=tile),""))
    for l,t in sets.items():
        for k in "CNM": s[l+k]=obj(mat,texture(t,k),k)
    head=FIELD+(WALLS if wall else FLATS)+"float up=saturate(N.z);float b=n.F(P/230),f=n.F(P/47),g=n.F(P/9);\n"
    prop(custom(mat,head+colour,3,**s),"","BASE_COLOR"); prop(custom(mat,head+rough,1,**s),"","ROUGHNESS")
    # Everything is mapped in world space, so the normal is too.
    mat.set_editor_property("tangent_space_normal",False)
    prop(custom(mat,head+"float3 d;"+normal,3,**s),"","NORMAL")
    if emissive: prop(custom(mat,head+emissive,3,**s,S=(node(mat,ue.MaterialExpressionTime),"")),"","EMISSIVE_COLOR")
    LIB.save_loaded_asset(mat); ue.log("SURFACE "+name)
# texture normals arrive unpacked from Texture2DSample as raw BC5 here, so unpack by hand
UN="\n#define UNP(v) float3((v).xy*2-1,sqrt(saturate(1-dot((v).xy*2-1,(v).xy*2-1))))\n"
LAY="float3 a=UNP(PICK(AN));"
def onto(k): return "d=float3(a.xy*%s,0);return normalize(N+(abs(N.z)>.6?float3(d.x,-d.y,0):(abs(N.x)>abs(N.y)?float3(0,d.x,d.y):float3(d.x,0,d.y))));"%k
WIND="float2 wd=float2(.80,.60),wc=float2(-.60,.80);float2 wp=float2(dot(P.xy,wd)/210,dot(P.xy,wc)/34);float rip=n.F(float3(wp,P.z/90));float ice=smoothstep(.60,.66,b*.72+n.F(P/120+5)*.28)*step(.93,up);"
ground("SnowDeep",dict(A="snow_02",B="snow_field_aerial"),340,False,
 WIND+"float3 s=PICK(AC).rgb;float3 m=Texture2DSample(BC,BCSampler,P.xy/2300).rgb;float3 c=lerp(float3(.50,.58,.70),float3(.80,.86,.92),saturate(dot(s,.33)*.8+rip*.45))*lerp(.78,1.06,dot(m,.33))*T.rgb*1.18;c=lerp(c,float3(.16,.25,.33)*lerp(.7,1.25,f)+smoothstep(.02,.0,abs(n.V(P/float3(60,60,900))-.5))*.18,ice*.9);return c;",
 WIND+"return lerp(lerp(.55,.82,g),.13+f*.22,ice);",UN+WIND+LAY+"float2 e=float2(6,0);float r1=n.F(float3((wp+float2(0,.12)),P.z/90)),r2=n.F(float3((wp+float2(.05,0)),P.z/90));a.xy=a.xy*lerp(.55,.12,ice)+(wc*(rip-r1)*2.1+wd*(rip-r2)*.8)*(1-ice)*float2(1,-1);"+onto("1.0"))
CLIFF="float3 r=PICK(AC).rgb;float str=n.F(float3(P.xy/900,P.z/70));r*=lerp(.55,1.25,str)*lerp(.75,1.15,b);"
ground("CliffIce",dict(A="cliff_side"),640,True,
 CLIFF+"r=lerp(r,dot(r,.33)*float3(.80,.95,1.12),.65)*T.rgb*2.1;float snow=smoothstep(.40,.58,up+(b-.5)*.5+(f-.5)*.35);float ice=smoothstep(.60,.72,n.F(float3(P.xy/70,P.z/520)))*(1-up)*smoothstep(.35,.6,b);r=lerp(r,float3(.24,.40,.50)*lerp(.7,1.4,g),ice*.85);return lerp(r,float3(.66,.74,.84)*lerp(.8,1.12,f),snow);",
 "float snow=smoothstep(.40,.58,up+(b-.5)*.5+(f-.5)*.35);float ice=smoothstep(.60,.72,n.F(float3(P.xy/70,P.z/520)))*(1-up)*smoothstep(.35,.6,b);return lerp(lerp(.86,.16,ice),.74,snow);",UN+LAY+onto("1.5*(1-smoothstep(.40,.58,up+(b-.5)*.5+(f-.5)*.35)*.8)"))
ground("Cliff",dict(A="cliff_side"),640,True,CLIFF+"r*=T.rgb*2.0;float soot=smoothstep(.42,.64,n.F(float3(P.xy/140,P.z/420)));r*=lerp(1,.38,soot);float lie=smoothstep(.55,.72,up+(f-.5)*.4);return lerp(r,float3(.105,.098,.090)*lerp(.6,1.3,f),lie);","return lerp(.82,.97,f);",UN+LAY+onto("1.5"))
ground("CliffAsh",dict(A="cliff_side"),640,True,CLIFF+"r=lerp(dot(r,float3(.3,.59,.11)).xxx,r,.38)*T.rgb*1.55*float3(1,.97,.94);float soot=smoothstep(.36,.60,n.F(float3(P.xy/140,P.z/420)));r*=lerp(1,.30,soot);float lie=smoothstep(.55,.72,up+(f-.5)*.4);return lerp(r,float3(.075,.068,.062)*lerp(.6,1.3,f),lie);","return lerp(.82,.97,f);",UN+LAY+onto("1.5"),
 "float far=smoothstep(6900,9500,length(P.xy))*smoothstep(-3500,2500,P.x);if(far<.01)return 0;float rim=n.F(float3(P.xy/2600,3));float front=smoothstep(.07,.0,abs(rim-.5));float t=S*.35;float lick=n.F(float3(P.xy/160,P.z/90-t))*.6+n.V(float3(P.xy/40,t*3))*.4;return float3(6.0,1.15,.12)*far*(front*smoothstep(.38,.62,lick)*1.5+smoothstep(.60,.68,n.F(float3(P.xy/420,t*.2)))*.14*lick);")
# Burnt ground: charcoal soil, drifts of dirty ash in the hollows, embers alive under the crust.
ASH="float burn=smoothstep(.22,.62,T.a+(b-.5)*.55+(f-.5)*.25);float hot=smoothstep(.62,.95,T.a);float lie=smoothstep(.45,.60,b*.62+f*.38)*burn;float crust=smoothstep(.70,.76,n.F(P/160+9)*.7+f*.3)*burn;"
ground("AshGround",dict(A="burned_ground_01",B="forest_ground_04"),310,False,
 ASH+"float3 c=PICK(AC).rgb;float3 e=PICK(BC).rgb;float3 live=e*lerp(float3(.44,.42,.32),float3(.30,.34,.20),smoothstep(.45,.6,n.F(P/140+3)));c=c*float3(.50,.44,.40);float3 ash=float3(.070,.067,.064)*lerp(.5,1.25,g)*lerp(.7,1.25,dot(c,2.6));c=lerp(c,ash,lie*.72);c=lerp(live,c,burn);c=lerp(c,float3(.010,.009,.009),crust*.85);return c*T.rgb*1.35;",
 ASH+"return lerp(.80,.97,lie);",UN+"float burn0=smoothstep(.3,.6,T.a);float3 a=lerp(UNP(PICK(BN)),UNP(PICK(AN)),burn0);"+onto("1.15"),
 ASH+"float cell=abs(n.V(P/11)-.5)*2;float live2=crust*hot*smoothstep(.16,.03,cell)*smoothstep(.46,.64,n.V(float3(P.xy/70,S*.10)));return float3(4.2,.70,.08)*live2;")
# Bark: scanned, blackened from the foot up, cracked into plates that still hold heat low down.
mat=begin("BurntBark"); mat.set_editor_property("two_sided",True); uv=node(mat,ue.MaterialExpressionTextureCoordinate); s={}
for k in "CNM":
    s[k]=node(mat,ue.MaterialExpressionTextureSample,texture=texture("pine_bark",k),sampler_type=getattr(ue.MaterialSamplerType,"SAMPLERTYPE_"+KIND[k])); wire(uv,"",s[k],"UVs")
src=dict(C=(s["C"],"RGB"),M=(s["M"],"RGB"),T=(node(mat,ue.MaterialExpressionVertexColor),""),P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),S=(node(mat,ue.MaterialExpressionTime),""))
BARK=FIELD+"float b=n.F(P/130),f=n.F(P/26);float plate=abs(n.V(P/float3(7,7,13))-.5)*2;float char0=smoothstep(.30,.55,b*.5+f*.3+.22);"
prop(custom(mat,BARK+"float3 c=C*.55;c=lerp(c,float3(.020,.018,.017)*lerp(.6,1.9,dot(C,1)),char0);c*=lerp(.35,1,smoothstep(.04,.22,plate));float grey=smoothstep(.60,.74,f*.6+b*.4);return lerp(c,float3(.105,.10,.095),grey*.55);",3,**src),"","BASE_COLOR"); prop(custom(mat,BARK+"return lerp(.68,.95,f);",1,**src),"","ROUGHNESS"); prop(s["N"],"RGB","NORMAL"); prop(s["M"],"R","AMBIENT_OCCLUSION")
prop(custom(mat,BARK+"float low=smoothstep(170,10,P.z)*step(-20,P.z);float live=low*smoothstep(.055,.0,plate)*smoothstep(.58,.70,n.F(float3(P.xy/55,S*.05)));return float3(3.4,.55,.06)*live;",3,**src),"","EMISSIVE_COLOR"); LIB.save_loaded_asset(mat)
# Needles after the fire has passed: scorched rust-brown, or all but gone.
PINES="/Game/Night/NextIteration/Pines/Pine_a/Textures/pine_tree_01_twig_"
for name,left,colour in (("NeedlesScorched",.36,"C*float3(1.5,.62,.30)*lerp(.4,1.1,b)"),("NeedlesDead",.88,"float3(.030,.024,.020)*lerp(.6,1.6,b)")):
    mat=begin(name); mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_MASKED); mat.set_editor_property("two_sided",True); mat.set_editor_property("opacity_mask_clip_value",.45)
    d=node(mat,ue.MaterialExpressionTextureSample,texture=LIB.load_asset(PINES+"diff"),sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_COLOR); w=node(mat,ue.MaterialExpressionTextureSample,texture=LIB.load_asset(PINES+"nor_gl"),sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    src=dict(C=(d,"RGB"),A=(d,"A"),P=(node(mat,ue.MaterialExpressionWorldPosition),""))
    prop(custom(mat,FIELD+"float b=n.F(P/60);return "+colour+";",3,**src),"","BASE_COLOR"); prop(custom(mat,FIELD+"return A*step(%f,n.V(P/34)*.6+n.V(P/9)*.4+.22*(1-%f));"%(left*.62,left),1,**src),"","OPACITY_MASK"); prop(node(mat,ue.MaterialExpressionConstant,r=.92),"","ROUGHNESS"); prop(w,"RGB","NORMAL"); LIB.save_loaded_asset(mat)
# A column of smoke: soft at its edges, rolling upwards, lit from below by the fire.
mat=begin("Smoke"); mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT); mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT); mat.set_editor_property("two_sided",False); mat.set_editor_property("used_with_nanite",False)
src=dict(UV=(node(mat,ue.MaterialExpressionTextureCoordinate),""),P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),V=(node(mat,ue.MaterialExpressionCameraVectorWS),""),S=(node(mat,ue.MaterialExpressionTime),""),D=(node(mat,ue.MaterialExpressionPixelDepth),""))
ROLL=FIELD+"float3 u=float3(P.xy/210,P.z/300-S*.16);float a=n.F(u)*.65+n.F(u*2.3+4)*.35;"
prop(custom(mat,ROLL+"float low=pow(saturate(1-UV.y),5);return lerp(float3(.020,.017,.016),float3(.055,.046,.042),a)+float3(1.0,.24,.04)*low*.55*a;",3,**src),"","EMISSIVE_COLOR")
prop(custom(mat,ROLL+"float edge=pow(saturate(abs(dot(normalize(N),V))),1.7);return saturate(smoothstep(.34,.66,a)*edge*1.25)*smoothstep(0,.05,UV.y)*pow(saturate(1-UV.y),.8)*.82*saturate((D-120)/500);",1,**src),"","OPACITY"); LIB.save_loaded_asset(mat)
# Wet woodland floor: needles and leaf mould, darker and shinier where water stands.
ground("ForestGround",dict(A="forest_ground_04",B="burned_ground_01"),330,False,
 "float wet=smoothstep(.50,.72,b*.7+f*.3);float moss=smoothstep(.55,.72,n.F(P/210+5));float3 c=PICK(AC).rgb*float3(.42,.38,.30);c=lerp(c,PICK(BC).rgb*float3(.34,.27,.21),smoothstep(.45,.65,n.F(P/380+11)));c=lerp(c,float3(.034,.046,.018)*lerp(.6,1.5,g),moss*.55);return c*T.rgb*2.1*lerp(1,.45,wet);",
 "float wet=smoothstep(.50,.72,b*.7+f*.3);return lerp(.88,.24,wet);",UN+"float3 a=UNP(PICK(AN));"+onto("1.2"))
# Rain coming off a roof edge: thin broken threads that fall and thin out.
mat=begin("Runoff"); mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT); mat.set_editor_property("two_sided",True); mat.set_editor_property("used_with_instanced_static_meshes",True)
try: mat.set_editor_property("translucency_lighting_mode",ue.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
except Exception as e: ue.log_warning(str(e))
src=dict(UV=(node(mat,ue.MaterialExpressionTextureCoordinate),""),P=(node(mat,ue.MaterialExpressionWorldPosition),""),S=(node(mat,ue.MaterialExpressionTime),""))
FALL=FIELD+"float2 q=float2(P.x+P.y,P.z);float thread=n.V(float3(q.x/3.2,3,7));float run=n.V(float3(q.x/2.4,q.y/26+S*13,1))*.6+n.V(float3(q.x/6,q.y/70+S*9,5))*.4;"
prop(node(mat,ue.MaterialExpressionConstant3Vector,constant=ue.LinearColor(.62,.70,.74,1)),"","BASE_COLOR"); prop(node(mat,ue.MaterialExpressionConstant,r=.15),"","ROUGHNESS")
prop(custom(mat,FALL+"float side=smoothstep(0,.22,UV.x)*smoothstep(1,.78,UV.x);return saturate(smoothstep(.40,.72,thread)*smoothstep(.34,.72,run))*side*.62;",1,**src),"","OPACITY"); LIB.save_loaded_asset(mat)
cube=bring(glob.glob(SKY+"/*/*.hdr")[0],"T_arctic")
if not isinstance(cube,ue.TextureCube): raise RuntimeError("sky is not a cube")
cube.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_HDR_COMPRESSED); cube.set_editor_property("max_texture_size",1024); cube.set_editor_property("mip_gen_settings",ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); LIB.save_loaded_asset(cube)
mat=begin("ArcticSky"); mat.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT); mat.set_editor_property("two_sided",True); mat.set_editor_property("used_with_nanite",False); mat.set_editor_property("used_with_instanced_static_meshes",False)
par=lambda n,v:(node(mat,ue.MaterialExpressionScalarParameter,parameter_name=n,default_value=v),"")
V=(node(mat,ue.MaterialExpressionCameraVectorWS),""); time=(node(mat,ue.MaterialExpressionTime),"")
ray=custom(mat,"float s,c;sincos(Angle*PI/180,s,c);float3 d=-V;d.z=abs(d.z);return float3(d.x*c-d.y*s,d.x*s+d.y*c,d.z);",3,V=V,Angle=par("Angle",0))
sky=node(mat,ue.MaterialExpressionTextureSample,texture=cube,sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR); wire(ray,"",sky,"UVs")
# Storm cloud racing over, and an aurora behind the gaps on a calm night.
prop(custom(mat,FIELD+"""float3 d=-V;d.z=abs(d.z)+.06;float2 u=d.xy/d.z;float t=S*.012;float c=n.F(float3(u*.8+float2(t*2.4,t),t*.7))*.6+n.F(float3(u*2.1+float2(t*4,t*1.3),t))*.4;float cloud=smoothstep(.56-.34*Storm,.80-.30*Storm,c);
float2 a=float2(dot(u,float2(.5,.87)),dot(u,float2(-.87,.5)));float curtain=0;for(int i=0;i<3;i++){float x=a.y-1.1-i*.55+.55*(n.V(float3(a.x*.9+i*4,t*2,i))-.5)*2;curtain+=exp(-x*x*(34-i*6))*(.45+.55*n.V(float3(a.x*13,i,t*5)))*(1-i*.25);}curtain*=smoothstep(.06,.22,d.z)*smoothstep(3.6,1.4,length(u));
float3 col=C*Level+float3(.05,.62,.34)*curtain*Aurora*.10*(1-Storm);return lerp(col,float3(.060,.078,.098)*(.55+c*.9)*Level*3,cloud*.93);""",3,C=(sky,"RGB"),V=V,S=time,Level=par("Level",1),Storm=par("Storm",.3),Aurora=par("Aurora",1)),"","EMISSIVE_COLOR")
LIB.save_loaded_asset(mat); ue.log("SURFACES COMPLETE")
