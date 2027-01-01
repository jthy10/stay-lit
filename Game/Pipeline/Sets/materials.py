"""Materials of the story sets (/Game/Night/Sets). UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi
STAYLIT_SETS=<folder with the models in out/>, STAYLIT_SETS_TEX=<folder of the textures>. Run before import.py. SETS_ONLY=Clear,Screen remakes only those.
M_Set: a scan or a printed sheet times the vertex colour; the vertex alpha says how sheltered a spot is, which is where dirt stays."""
import os, unreal as ue
BASE="/Game/Night/Sets"; SRC=os.environ.get("STAYLIT_SETS_TEX") or os.environ["STAYLIT_SETS"]+"/set"; LIB,TOOLS,EDIT=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(),ue.MaterialEditingLibrary
ONLY=os.environ["SETS_ONLY"].split(",") if os.environ.get("SETS_ONLY") else None; LIB.make_directory(BASE); MP=ue.MaterialProperty
def must(x,what):
    if not x: raise RuntimeError("Sets: "+what)
    return x
def bring(name,kind):
    path=f"{BASE}/T_{name}"; f=f"{SRC}/{name}.png"
    if not os.path.exists(f): return None
    if LIB.does_asset_exist(path) and not os.environ.get("SETS_TEXTURES"): return LIB.load_asset(path)
    t=ue.AssetImportTask(); t.filename=f; t.destination_path,t.destination_name=BASE,"T_"+name; t.automated=t.replace_existing=True; t.save=False; TOOLS.import_asset_tasks([t]); a=must(LIB.load_asset(path),"import "+name)
    if kind=="Nor": a.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_NORMALMAP); a.set_editor_property("srgb",False); a.set_editor_property("flip_green_channel",True); a.set_editor_property("lod_group",ue.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
    if kind=="Arm": a.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_MASKS); a.set_editor_property("srgb",False)
    if name in ("Booth_Diff","Pub_Diff","Tale_Diff"): a.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_BC7) # small print stays clean
    LIB.save_loaded_asset(a); return a
def begin(name,nanite=True):
    path=f"{BASE}/M_{name}"; m=LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_"+name,BASE,ue.Material,ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m); m.set_editor_property("used_with_instanced_static_meshes",True); m.set_editor_property("used_with_nanite",nanite); return m
def node(m,cls,**p):
    n=EDIT.create_material_expression(m,cls,0,0)
    for k,v in p.items(): n.set_editor_property(k,v)
    return n
def scalar(m,n,v): return (node(m,ue.MaterialExpressionScalarParameter,parameter_name=n,default_value=v),"")
def custom(m,code,kind,**src):
    n=node(m,ue.MaterialExpressionCustom,code=code,output_type=getattr(ue.CustomMaterialOutputType,"CMOT_FLOAT%d"%kind)); pins=[]
    for k in src: p=ue.CustomInput(); p.set_editor_property("input_name",k); pins.append(p)
    n.set_editor_property("inputs",pins)
    for k,(s,o) in src.items(): must(EDIT.connect_material_expressions(s,o,n,k),"pin "+k)
    return n
def prop(a,out,name): must(EDIT.connect_material_property(a,out,getattr(MP,"MP_"+name)),name)
def tex(m,key,kind,d): return node(m,ue.MaterialExpressionTextureSampleParameter2D,parameter_name=key,texture=ue.load_object(None,d),sampler_type=getattr(ue.MaterialSamplerType,"SAMPLERTYPE_"+kind))
def keep(m): EDIT.recompile_material(m); LIB.save_loaded_asset(m)
def local(m): # the place on the model. Only the vertex shader knows it, so it has to be handed on through an interpolator
    n=node(m,ue.MaterialExpressionVertexInterpolator); must(EDIT.connect_material_expressions(node(m,ue.MaterialExpressionPreSkinnedPosition),"",n,""),"interpolator"); return (n,"")
def eye(m): return dict(T=(node(m,ue.MaterialExpressionVertexColor),"RGB"),P=local(m),N=(node(m,ue.MaterialExpressionPixelNormalWS),""),V=(node(m,ue.MaterialExpressionCameraVectorWS),""))
NOISE="""struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);} } n;
float b=n.V(P/23)*.6+n.V(P/9.7+4)*.4,g=n.V(P/2.6)*.6+n.V(P/.9)*.4;
"""
def master():
    m=begin("Set"); D=tex(m,"Diff","COLOR","/Engine/EngineMaterials/DefaultDiffuse.DefaultDiffuse"); R=tex(m,"Arm","MASKS","/Game/Night/Render/T_painted_M.T_painted_M"); B=tex(m,"Nor","NORMAL","/Engine/EngineMaterials/DefaultNormal.DefaultNormal")
    vc=node(m,ue.MaterialExpressionVertexColor); s=dict(C=(D,"RGB"),M=(R,"RGB"),T=(vc,"RGB"),A=(vc,"A"),P=local(m),N=(node(m,ue.MaterialExpressionVertexNormalWS),""),Dirt=scalar(m,"Dirt",.35),Wear=scalar(m,"Wear",1),Snow=scalar(m,"Snow",0),Wet=scalar(m,"Wet",0)); H="float hid=saturate((1-A)*1.25);float up=saturate(N.z);float s=smoothstep(.45,.62,up*.75+b*.3-.1)*Snow;"
    # dust and hand dirt in the corners, a little all over; snow and wet where the set asks for it
    prop(custom(m,NOISE+H+"float3 c=C*T;float d=saturate(smoothstep(.30,.95,hid*.9+b*.35)*(.5+Dirt)*Wear);c=lerp(c,c*float3(.44,.38,.31)+float3(.006,.005,.0035),d*.8);c*=lerp(1,lerp(.90,1.05,b),Wear);c*=lerp(1,.66,Wet);return lerp(c,float3(.74,.80,.86),s);",3,**s),"","BASE_COLOR")
    prop(custom(m,NOISE+H+"float r=saturate(M.g+(g-.5)*.05*Wear+smoothstep(.35,.9,hid*.8+b*.3)*.22*Wear);r=lerp(r,r*.4+.05,Wet*(.4+.6*up));return lerp(r,.75,s);",1,**s),"","ROUGHNESS")
    prop(custom(m,"return M.b*(1-Snow*saturate(N.z));",1,M=s["M"],Snow=s["Snow"],N=s["N"]),"","METALLIC"); prop(B,"RGB","NORMAL"); prop(R,"R","AMBIENT_OCCLUSION"); keep(m)
def glass(name,fine):
    """Clear: a window, lit cheaply. Crystal: bottles and drinking glasses, lit per pixel because the camera comes to 40 cm"""
    m=begin(name,False); m.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("two_sided",not fine)
    m.set_editor_property("translucency_lighting_mode",ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING if fine else ue.TranslucencyLightingMode.TLM_VOLUMETRIC_PER_VERTEX_DIRECTIONAL)
    s=eye(m); s["Dirt"]=scalar(m,"Dirt",.35); F=NOISE+"float k=1-saturate(abs(dot(N,V)));float f=k*k*k*k*k;float sat=max(max(T.r,T.g),T.b)-min(min(T.r,T.g),T.b);"
    prop(custom(m,F+("return T*lerp(.05,.45,sat)*lerp(1,.35,k);" if fine else "return lerp(T*.03,float3(.20,.19,.17),smoothstep(.45,.85,b)*.35);"),3,**s),"","BASE_COLOR")
    prop(custom(m,F+("return saturate(.045+f*.55+pow(k,2.2)*.30+sat*(.62+.3*k));" if fine else "return saturate(.035+f*.5+smoothstep(.45,.95,b*.8+g*.3)*.10*(.4+Dirt));"),1,**s),"","OPACITY")
    prop(custom(m,F+"return lerp(.03,.16,smoothstep(.5,.9,b*.7+g*.3));",1,**s),"","ROUGHNESS"); prop(node(m,ue.MaterialExpressionConstant,r=.9),"","SPECULAR"); keep(m)
def drink(): # beer and spirit seen through the glass: opaque, but light seems to stand in it
    m=begin("Drink"); s=eye(m); prop(custom(m,"return T*lerp(.35,.9,saturate(dot(N,V)));",3,**s),"","BASE_COLOR"); prop(custom(m,"float k=saturate(dot(N,V));return T*T*(.05+.22*k*k*k)+T*pow(1-k,3)*.10;",3,**s),"","EMISSIVE_COLOR"); prop(node(m,ue.MaterialExpressionConstant,r=.06),"","ROUGHNESS"); keep(m)
def foam():
    m=begin("Foam"); s=eye(m); prop(custom(m,NOISE+"float q=n.V(P/.16)*.6+n.V(P/.07)*.4;return T*lerp(.78,1.05,q);",3,**s),"","BASE_COLOR"); prop(node(m,ue.MaterialExpressionConstant,r=.55),"","ROUGHNESS"); prop(custom(m,"return T*.035;",3,T=s["T"]),"","EMISSIVE_COLOR"); keep(m)
def glow():
    m=begin("Glow"); T=(node(m,ue.MaterialExpressionVertexColor),"RGB"); prop(custom(m,"return T*.3;",3,T=T),"","BASE_COLOR"); prop(custom(m,"return pow(T,1.3)*G*On;",3,T=T,G=scalar(m,"Glow",9),On=scalar(m,"On",1)),"","EMISSIVE_COLOR"); prop(node(m,ue.MaterialExpressionConstant,r=.25),"","ROUGHNESS"); keep(m)
def screen(): # an old picture tube: the picture rolls a little, lines, snow; On 0 is grey glass
    m=begin("Screen"); D=node(m,ue.MaterialExpressionTextureObjectParameter,parameter_name="Diff",texture=ue.load_object(None,"/Engine/EngineMaterials/DefaultDiffuse.DefaultDiffuse"))
    s=dict(D=(D,""),U=(node(m,ue.MaterialExpressionTextureCoordinate),""),Time=(node(m,ue.MaterialExpressionTime),""),On=scalar(m,"On",1),Glow=scalar(m,"Glow",3.2),P=local(m))
    prop(custom(m,"float t=Time;float2 u=U;float l=frac(sin(dot(floor(float2(P.z*7,t*24)),float2(12.9898,78.233)))*43758.5453);u.x+=(l-.5)*.0007*(1+6*step(.985,frac(t*.13)));float3 c=Texture2DSample(D,DSampler,u).rgb;float g=frac(sin(dot(floor(P.xz*6)+floor(t*24)*7.1,float2(12.9898,78.233)))*43758.5453);float roll=smoothstep(.0,.12,abs(frac(P.z/42-t*.11)-.5));c=c*lerp(.72,1.05,roll)*(.86+.14*sin(P.z*18.8))+g*.05;c*=.93+.07*sin(t*47)*sin(t*13.7);return pow(saturate(c),1.25)*float3(.86,.98,1.18)*Glow*On;",3,**s),"","EMISSIVE_COLOR")
    prop(node(m,ue.MaterialExpressionConstant3Vector,constant=ue.LinearColor(.012,.014,.014,1)),"","BASE_COLOR"); prop(node(m,ue.MaterialExpressionConstant,r=.08),"","ROUGHNESS"); keep(m)
def blur(): # what the eye makes of rotor blades: a dark veil, thicker where a blade has just been
    m=begin("Blur",False); m.set_editor_property("blend_mode",ue.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("two_sided",True); m.set_editor_property("shading_model",ue.MaterialShadingModel.MSM_UNLIT); s=dict(U=(node(m,ue.MaterialExpressionTextureCoordinate),""),Time=(node(m,ue.MaterialExpressionTime),""))
    prop(node(m,ue.MaterialExpressionConstant3Vector,constant=ue.LinearColor(.006,.007,.008,1)),"","EMISSIVE_COLOR")
    prop(custom(m,"float2 p=(U-.5)*2;float r=length(p),a=atan2(p.y,p.x);float k=pow(abs(cos(a-Time*7.3)),5)*.6+pow(abs(cos(a+Time*3.1+1)),9)*.4;float tip=smoothstep(.94,.965,r)*(1-smoothstep(.985,1,r));return (.10+.20*k)*smoothstep(.05,.16,r)*(1-smoothstep(.985,1,r))*lerp(1.15,.75,r)+tip*.07;",1,**s),"","OPACITY"); keep(m)
for n,f in dict(Blur=blur,Set=master,Clear=lambda:glass("Clear",False),Crystal=lambda:glass("Crystal",True),Drink=drink,Foam=foam,Glow=glow,Screen=screen).items():
    if not ONLY or n in ONLY: f(); ue.log("SETS MATERIAL "+n)
# one instance for every scanned or printed surface there are textures for
def instance(name,parent):
    path=f"{BASE}/MI_{name}"; mi=LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("MI_"+name,BASE,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew()); EDIT.set_material_instance_parent(mi,LIB.load_asset(f"{BASE}/M_{parent}")); return mi
for f in sorted(os.listdir(SRC)):
    n=f[:-9]
    if not f.endswith("_Diff.png") or (ONLY and n not in ONLY): continue
    mi=instance(n,"Set")
    for k in ("Diff","Nor","Arm"):
        t=bring(f"{n}_{k}",k)
        if t: EDIT.set_material_instance_texture_parameter_value(mi,k,t)
    LIB.save_loaded_asset(mi)
if LIB.does_asset_exist(BASE+"/T_Pub_Diff"): mi=instance("Screen","Screen"); EDIT.set_material_instance_texture_parameter_value(mi,"Diff",LIB.load_asset(BASE+"/T_Pub_Diff")); LIB.save_loaded_asset(mi)
ue.log("SETS MATERIALS COMPLETE")
