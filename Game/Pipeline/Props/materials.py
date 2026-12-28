"""Author the prop materials. UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi (after import.py textures exist, or alone)."""
import unreal as ue
BASE="/Game/Night/Props"; LIB,TOOLS,EDIT=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(),ue.MaterialEditingLibrary
LIB.make_directory(BASE)
def node(mat,cls,**props):
    n=EDIT.create_material_expression(mat,cls,0,0)
    for k,v in props.items(): n.set_editor_property(k,v)
    return n
def wire(a,out,b,pin):
    if not EDIT.connect_material_expressions(a,out,b,pin): raise RuntimeError("Cannot connect "+pin)
def prop(a,out,name):
    if not EDIT.connect_material_property(a,out,getattr(ue.MaterialProperty,"MP_"+name)): raise RuntimeError("Cannot connect "+name)
def custom(mat,code,kind,**src):
    n=node(mat,ue.MaterialExpressionCustom,code=code,output_type=getattr(ue.CustomMaterialOutputType,"CMOT_FLOAT"+str(kind))); pins=[]
    for k in src: p=ue.CustomInput(); p.set_editor_property("input_name",k); pins.append(p)
    n.set_editor_property("inputs",pins)
    for k,(s,o) in src.items(): wire(s,o,n,k)
    return n
def begin(name):
    path=BASE+"/M_"+name
    mat=LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_"+name,BASE,ue.Material,ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat); mat.set_editor_property("used_with_instanced_static_meshes",True); mat.set_editor_property("used_with_nanite",True); return mat
NOISE="""
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);}
 float F(float3 p){return V(p)*.5+V(p*2.13+3)*.27+V(p*4.31+7)*.15+V(p*9.1+1)*.08;} } n;
float3 q=P;float b=n.F(q/95),f=n.F(q/21),g=n.F(q/5);float up=saturate(N.z);
float snow=smoothstep(.42,.60,up*.72+b*.30-.10+(f-.5)*.22)*Snow;float soot=saturate(Soot*(.45+.75*smoothstep(.34,.66,b*.6+f*.4)));
"""
def common(mat):
    return dict(P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),Snow=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Snow",default_value=0.0),""),Soot=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Soot",default_value=0.0),""),Wet=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Wet",default_value=0.0),""))
OVER="c*=lerp(1,.62,Wet);c=lerp(c,c*float3(.16,.15,.14)+.006,soot);c=lerp(c,lerp(float3(.58,.65,.74),float3(.80,.85,.90),g),snow);return c;"
def tint(mat): return (node(mat,ue.MaterialExpressionPerInstanceCustomData3Vector,data_index=0,const_default_value=ue.LinearColor(1,1,1,1)),"")
def scanned(name,masks):
    mat=begin(name); s={}
    for k,kind,d in (("Diff","COLOR","/Engine/EngineMaterials/DefaultDiffuse"),("Nor","NORMAL","/Engine/EngineMaterials/DefaultNormal"),("Arm","MASKS",masks)):
        s[k]=node(mat,ue.MaterialExpressionTextureSampleParameter2D,parameter_name=k,texture=LIB.load_asset(d) if d.startswith("/Game") else ue.load_object(None,d+"."+d.split("/")[-1]),sampler_type=getattr(ue.MaterialSamplerType,"SAMPLERTYPE_"+kind))
    c=common(mat); src=dict(C=(s["Diff"],"RGB"),M=(s["Arm"],"RGB"),T=tint(mat),D=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Dirt",default_value=.35),""),**c)
    prop(custom(mat,NOISE+"float3 c=C*T;float dirt=smoothstep(.40,.72,b*.5+f*.3+(1-M.r)*.4)*D;c=lerp(c,c*float3(.42,.36,.30)+float3(.010,.008,.006),dirt);"+OVER,3,**src),"","BASE_COLOR")
    prop(custom(mat,NOISE+"float r=saturate(M.g+D*.12*f);r=lerp(r,r*.42+.05,Wet*(.35+.65*up)*smoothstep(.25,.6,b*.6+f*.4+up*.15));r=lerp(r,.94,soot*.8);return lerp(r,.72,snow);",1,**src),"","ROUGHNESS")
    prop(custom(mat,NOISE+"return M.b*(1-soot*.8)*(1-snow);",1,**src),"","METALLIC")
    prop(custom(mat,"return lerp(B,float3(0,0,1),smoothstep(.5,.8,N.z)*Snow*.7);",3,B=(s["Nor"],"RGB"),N=c["N"],Snow=c["Snow"]),"","NORMAL"); prop(s["Arm"],"R","AMBIENT_OCCLUSION")
    LIB.save_loaded_asset(mat); return mat
def own(name,colour,rough,metal,tinted=False,emissive=None,bump=0.0,tex="Render/T_painted_"):
    mat=begin("Own_"+name); c=common(mat); uv=node(mat,ue.MaterialExpressionTextureCoordinate); s={}
    for k,kind in (("C","COLOR"),("N","NORMAL"),("M","MASKS")):
        s[k]=node(mat,ue.MaterialExpressionTextureSample,texture=LIB.load_asset("/Game/Night/"+tex+k),sampler_type=getattr(ue.MaterialSamplerType,"SAMPLERTYPE_"+kind)); wire(uv,"",s[k],"UVs")
    vc=node(mat,ue.MaterialExpressionVertexColor); one=node(mat,ue.MaterialExpressionConstant3Vector,constant=ue.LinearColor(1,1,1,1))
    src=dict(T=(vc,"RGB"),A=(vc,"A"),K=tint(mat) if tinted else (one,""),X=(s["C"],"RGB"),M=(s["M"],"RGB"),Rust=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Rust",default_value=.5),""),**c)
    head=NOISE+"float lum=dot(X,float3(.3,.59,.11));float hid=1-A;float along=q.x*.71+q.y*.70;float run=n.F(float3(along/9,q.z/110,3))*(1-up);float eat=smoothstep(.70,.80,b*.50+f*.30+g*.14+hid*.34+run*.16+Rust*.24-.06);float bub=smoothstep(.60,.72,b*.50+f*.30+g*.14+hid*.34+run*.16+Rust*.24-.06);\n"
    prop(custom(mat,head+colour+OVER,3,**src),"","BASE_COLOR"); prop(custom(mat,head+"float r;"+rough+"r=lerp(r,r*.42+.05,Wet*(.35+.65*up)*smoothstep(.25,.6,b*.6+f*.4+up*.15));r=lerp(r,.95,soot*.8);return lerp(saturate(r),.72,snow);",1,**src),"","ROUGHNESS"); prop(custom(mat,head+"float m;"+metal+"return m*(1-soot*.7)*(1-snow);",1,**src),"","METALLIC")
    if bump: prop(custom(mat,"return normalize(float3(B.xy*K,B.z));",3,B=(s["N"],"RGB"),K=(node(mat,ue.MaterialExpressionConstant,r=bump),"")),"","NORMAL")
    if emissive: prop(custom(mat,"return T*K*Glow*A;",3,T=src["T"],K=src["K"],A=src["A"],Glow=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Glow",default_value=emissive),"")),"","EMISSIVE_COLOR")
    LIB.save_loaded_asset(mat)
RUSTC="float3 rust=lerp(float3(.050,.020,.011),float3(.21,.078,.028),f)*lerp(.55,1.4,g);"
own("Paint",RUSTC+"float3 p=T*K*lerp(.80,1.06,b)*lerp(.92,1.06,lum);p=lerp(p,p*float3(.50,.42,.34),smoothstep(.46,.72,run*.6+b*.3+hid*.5)*.7);p=lerp(p,p*.45+rust*.35,bub*(1-eat));float3 c=lerp(p,rust,eat);","r=lerp(lerp(.34,.62,saturate(f*.8+hid*.6)),.94,eat);","m=.15*(1-eat);",True,None,.5)
own("Chrome",RUSTC+"float3 c=lerp(T*lerp(.8,1.15,f),rust,smoothstep(.62,.76,b*.45+f*.3+hid*.3+Rust*.2));","r=lerp(.30,.85,smoothstep(.45,.76,b*.45+f*.3+hid*.3+Rust*.2));","m=1-smoothstep(.62,.76,b*.45+f*.3+hid*.3+Rust*.2)*.8;",bump=.35)
own("Rubber","float3 c=T*lerp(.7,1.5,b)+float3(.05,.042,.032)*smoothstep(.45,.7,f)*.6;","r=lerp(.72,.95,f);","m=0;")
own("Fabric","float3 c=T*lerp(.45,1.12,b)*lerp(.75,1.1,g);c*=lerp(1,.5,hid);","r=.93;","m=0;",True)
own("Dark","float3 c=T*lerp(.6,1.5,f)+float3(.05,.02,.01)*smoothstep(.55,.7,b);","r=lerp(.5,.9,f);","m=.3;")
own("Glass","float dust=smoothstep(.35,.75,b*.5+f*.3+hid*.3+(1-frac(q.z*0))*.05);float3 c=lerp(T*.5,float3(.10,.095,.085),dust*.55);","r=lerp(.05,.55,smoothstep(.35,.75,b*.5+f*.3+hid*.3));","m=0;")
own("Lamp","float3 c=T;","r=.18;","m=0;",True,.02)
scanned("Prop","/Game/Night/Render/T_painted_M")
# ---- lettering: paint that has weathered on its board, and glowing tube or lamp-lit letters
def letters(name,code,rough,glow):
    mat=begin(name); mat.set_editor_property("blend_mode",ue.BlendMode.BLEND_MASKED); mat.set_editor_property("used_with_nanite",False); mat.set_editor_property("used_with_instanced_static_meshes",False); mat.set_editor_property("opacity_mask_clip_value",.36)
    font=node(mat,ue.MaterialExpressionFontSampleParameter,parameter_name="Font",font=LIB.load_asset("/Engine/EngineFonts/RobotoDistanceField"),font_texture_page=0); vc=node(mat,ue.MaterialExpressionVertexColor); zero=node(mat,ue.MaterialExpressionConstant,r=0)
    src=dict(T=(vc,"RGB"),A=(font,"A"),P=(node(mat,ue.MaterialExpressionWorldPosition),""),N=(node(mat,ue.MaterialExpressionVertexNormalWS),""),Age=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Age",default_value=.5),""),Glow=(node(mat,ue.MaterialExpressionScalarParameter,parameter_name="Glow",default_value=glow),""),Snow=(zero,""),Soot=(zero,""))
    prop(custom(mat,NOISE+code,3,**src),"","BASE_COLOR"); prop(node(mat,ue.MaterialExpressionConstant,r=rough),"","ROUGHNESS")
    if glow: prop(custom(mat,"return T*Glow*(.45+.55*smoothstep(.50,.75,A));",3,**src),"","EMISSIVE_COLOR"); prop(custom(mat,"return smoothstep(.45,.55,A);",1,A=(font,"A")),"","OPACITY_MASK")
    else: prop(custom(mat,NOISE+"float flake=n.F(q/3.1),run=n.F(float3((q.x+q.y)/2.5,(q.x-q.y)/2.5,q.z/26));return smoothstep(.45,.57,A)-smoothstep(.60,.74,flake*.42+b*.30+run*.22+Age*.20)*Age*1.3;",1,**src),"","OPACITY_MASK")
    LIB.save_loaded_asset(mat)
letters("Lettering","return T*lerp(.62,1.02,b)*lerp(.82,1.05,g);",.82,0.0)
letters("LetteringLit","return T*.2;",.3,1.7)
ue.log("PROP MATERIALS COMPLETE")
