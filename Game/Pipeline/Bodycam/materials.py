"""Build the body camera lens material and the flashlight beam pattern.

Run from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file>
"""
import unreal as ue

BASE = "/Game/Night/Bodycam"
LIB = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDIT = ue.MaterialEditingLibrary

def material(name, domain):
    path = BASE + "/M_" + name
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    mat.set_editor_property("material_domain", domain)
    return mat

def node(mat, cls, **props):
    result = EDIT.create_material_expression(mat, cls, 0, 0)
    for key, value in props.items():
        result.set_editor_property(key, value)
    return result

def custom(mat, code, sources, target="EMISSIVE_COLOR", kind=3):
    result = node(mat, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind)))
    pins = []
    for key in sources:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    result.set_editor_property("inputs", pins)
    for key, source in sources.items():
        if not EDIT.connect_material_expressions(source, "", result, key):
            raise RuntimeError("Cannot connect " + key)
    if not EDIT.connect_material_property(result, "", getattr(ue.MaterialProperty, "MP_" + target)):
        raise RuntimeError("Cannot connect output")
    return result

LIB.make_directory(BASE)

# A small wide-angle lens and sensor. Ward.cpp repeats the Lens formula in
# LensPoint() so the crosshair and world markers line up; keep the two in step.
mat = material("Lens", ue.MaterialDomain.MD_POST_PROCESS)
mat.set_editor_property("blendable_location", ue.BlendableLocation.BL_SCENE_COLOR_AFTER_TONEMAPPING)
scene = node(mat, ue.MaterialExpressionSceneTexture, scene_texture_id=ue.SceneTextureId.PPI_POST_PROCESS_INPUT0)
inputs = {"Scene": scene, "Seconds": node(mat, ue.MaterialExpressionTime)}
for key in ("Lens", "Fringe", "Noise", "Shade", "Sharp"):
    inputs[key] = node(mat, ue.MaterialExpressionScalarParameter, parameter_name=key, default_value=0.0)
custom(mat, """
struct FL {
 float3 At(FMaterialPixelParameters Q,float2 uv){return SceneTextureLookup(Q,ClampSceneTextureUV(ViewportUVToSceneTextureUV(uv,14),14),14,true).rgb;}
 float H(float2 p,float t){float3 q=frac(float3(p.xyx)*.1031+t);q+=dot(q,q.yzx+33.33);return frac((q.x+q.y)*q.z);}
} L;
float2 uv=GetViewportUV(Parameters);
float4 size=GetSceneTextureViewSize(14);
float2 asp=float2(size.x/size.y,1);
float2 d=(uv-.5)*asp;
float r2=dot(d,d),corner=.25*dot(asp,asp);
float warp=(1+Lens*r2)/(1+Lens*corner);
float2 off=d*warp/asp;
float edge=r2/corner;
// Colour separation and softness grow toward the rim of a cheap wide lens.
float ca=Fringe*edge;
float3 c=float3(L.At(Parameters,.5+off*(1+ca)).r,L.At(Parameters,.5+off).g,L.At(Parameters,.5+off*(1-ca)).b);
float2 px=size.zw*(1+1.4*edge*step(.001,Fringe));
float3 around=(L.At(Parameters,.5+off+px*float2(1,0))+L.At(Parameters,.5+off-px*float2(1,0))+L.At(Parameters,.5+off+px*float2(0,1))+L.At(Parameters,.5+off-px*float2(0,1)))*.25;
// In-camera sharpening in the middle, optical blur at the edges.
c=max(0,lerp(c+clamp((c-around)*Sharp,-.09,.09),around,saturate((edge-.45)*1.1)*step(.001,Fringe)));
// Sensor noise: strongest in shadow, with blotchy colour noise from the gain.
float luma=dot(c,float3(.3,.59,.11));
float2 pix=floor(uv*size.xy*min(1,1080/size.y));
float t=frac(floor(Seconds*30)*.6180339);
float gain=Noise*lerp(1.0,.22,saturate(luma*1.7));
c+=(L.H(pix,t)+L.H(pix+71,t)-1)*gain;
float2 blot=floor(pix/3);
c+=(float3(L.H(blot,t+.1),L.H(blot+17,t+.2),L.H(blot+39,t+.3))-.5)*gain*.42;
// Highlights lose colour as the sensor clips.
c=lerp(c,luma.xxx,.35*smoothstep(.80,1,luma)*step(.0001,Noise));
c*=1-Shade*smoothstep(.30,1.08,edge);
return saturate(c);
""", inputs)
LIB.save_loaded_asset(mat)
ue.log("BODYCAM Lens")

# A weapon light: tight hot centre, wide dim spill and faint reflector rings.
mat = material("Beam", ue.MaterialDomain.MD_LIGHT_FUNCTION)
custom(mat, """
float2 p=(UV-.5)*2;
float r=length(p+float2(.012,-.018)),a=atan2(p.y,p.x);
float hot=exp(-r*r*13),spill=.17*pow(smoothstep(1.0,.25,r),1.4);
float ring=.045*exp(-pow((r-.47)*17,2))+.03*exp(-pow((r-.70)*21,2));
float uneven=1+.05*sin(a*3+1.3)+.035*sin(a*7);
return saturate((hot+spill+ring)*uneven).xxx;
""", {"UV": node(mat, ue.MaterialExpressionTextureCoordinate)})
LIB.save_loaded_asset(mat)
ue.log("BODYCAM Beam")

NOISE = """
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);} } n;
"""

# Black nylon gloves and sleeves: a fine weave with soft wear, in the mesh's own space.
mat = material("Glove", ue.MaterialDomain.MD_SURFACE)
spot = {"P": node(mat, ue.MaterialExpressionLocalPosition)}
custom(mat, NOISE + """
float3 q=P;float worn=n.V(q*.30)*.5+n.V(q*5)*.5;
float weave=.78+.22*n.V(q*16);
return lerp(float3(.017,.018,.020),float3(.029,.029,.028),worn)*weave;
""", spot, "BASE_COLOR")
custom(mat, NOISE + "float3 q=P;return .74+.16*n.V(q*9);", spot, "ROUGHNESS", 1)
custom(mat, NOISE + """
float3 q=P;float2 g=0;float2 k=float2(.9,15);float2 w=float2(.30,.22);
for(int i=0;i<2;i++){float h=n.V(q*k[i]);g+=float2(n.V(q*k[i]+float3(.35,0,0))-h,n.V(q*k[i]+float3(0,.35,.35))-h)*w[i];}
return normalize(float3(g*1.6,1));
""", spot, "NORMAL")
LIB.save_loaded_asset(mat)
ue.log("BODYCAM Glove")

# Wet asphalt from the existing scan: damp everywhere, with standing water only in the
# hollows. Replaces the earlier version, whose puddles hid most of the surface.
mat = LIB.load_asset("/Game/Night/Blackwood/M_Asphalt")
EDIT.delete_all_material_expressions(mat)
world = node(mat, ue.MaterialExpressionWorldPosition)
flat = node(mat, ue.MaterialExpressionCustom, code="return P.xy/210.0;", output_type=ue.CustomMaterialOutputType.CMOT_FLOAT2)
pin = ue.CustomInput(); pin.set_editor_property("input_name", "P"); flat.set_editor_property("inputs", [pin])
EDIT.connect_material_expressions(world, "", flat, "P")
maps = {}
for key, name, kind in (("C", "Color", "COLOR"), ("B", "Normal", "NORMAL"), ("M", "ARM", "MASKS")):
    maps[key] = node(mat, ue.MaterialExpressionTextureSample, texture=LIB.load_asset("/Game/Night/Blackwood/T_Asphalt_" + name), sampler_type=getattr(ue.MaterialSamplerType, "SAMPLERTYPE_" + kind))
    if not EDIT.connect_material_expressions(flat, "", maps[key], "UVs"):
        raise RuntimeError("Cannot connect asphalt " + key)
WATER = NOISE + """
float3 q=P;float hollow=n.V(float3(q.xy/310,1))*.62+n.V(float3(q.xy/97,2))*.26+n.V(float3(q.xy/31,3))*.12;
float pool=smoothstep(.605,.655,hollow+(M.r-.8)*-.06);
float damp=smoothstep(.36,.60,hollow);
"""
ground = {"P": world, "M": maps["M"]}
custom(mat, WATER + """
float g=dot(C,float3(.3,.59,.11));
float3 c=lerp(g.xxx,C,.35)*lerp(dot(T,float3(.3,.59,.11)).xxx,T,.3);
float patch=n.V(float3(q.xy/420,5));
float seam=smoothstep(.012,.0,abs(n.V(float3(q.xy/160,8))-.5))*smoothstep(.45,.6,patch);
c*=lerp(.62,1.12,patch)*(1-.6*seam);
return c*lerp(1,.55,damp)*lerp(1,.45,pool);
""", dict(ground, C=maps["C"], T=node(mat, ue.MaterialExpressionVertexColor)), "BASE_COLOR")
custom(mat, WATER + "return lerp(lerp(M.g*.92,.50+.25*(M.g-.6),damp),.085,pool);", ground, "ROUGHNESS", 1)
custom(mat, WATER + "return normalize(lerp(B*float3(1.35,1.35,1),float3(0,0,1),pool*.97));", dict(ground, B=maps["B"]), "NORMAL")
custom(mat, "return M.r;", {"M": maps["M"]}, "AMBIENT_OCCLUSION", 1)
LIB.save_loaded_asset(mat)
ue.log("BODYCAM Asphalt")

# The infected: bloodless skin with bruising, dirt and dried blood over the face textures.
AGED = NOISE + """
float3 q=P;float g=dot(C,float3(.3,.59,.11));
float3 c=lerp(g.xxx,C,.30)*float3(.50,.54,.47);
float bruise=smoothstep(.50,.78,n.V(q*.16)*.65+n.V(q*.6)*.35);
c=lerp(c,g*float3(.30,.25,.31),bruise*.60);
float dirt=smoothstep(.42,.80,n.V(q*.34+9)*.5+n.V(q*1.9)*.5);
c=lerp(c,c*float3(.34,.29,.23),dirt*.75);
float blood=smoothstep(.60,.70,n.V(float3(q.xy*.30,q.z*.13)+31)*.7+n.V(q*1.4)*.3);
return lerp(c,float3(.055,.006,.005),blood*.85);
"""
for path in ("/Game/Night/M_Patient", "/Game/Night/Blackwood/M_Skin"):
    mat = LIB.load_asset(path)
    ue.log("BODYCAM Skin was {} {}".format(path, mat.get_editor_property("shading_model")))
    # Living skin glows red where light passes through it. These people are bloodless.
    mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    source = EDIT.get_material_property_input_node(mat, ue.MaterialProperty.MP_BASE_COLOR)
    if source is None:
        raise RuntimeError("No skin colour in " + path)
    if isinstance(source, ue.MaterialExpressionCustom):
        source.set_editor_property("code", AGED)
        LIB.save_loaded_asset(mat)
        ue.log("BODYCAM Skin updated " + path)
        continue
    output = EDIT.get_material_property_input_node_output_name(mat, ue.MaterialProperty.MP_BASE_COLOR)
    aged = node(mat, ue.MaterialExpressionCustom, output_type=ue.CustomMaterialOutputType.CMOT_FLOAT3, code=AGED)
    pins = []
    for key in ("C", "P"):
        pin = ue.CustomInput(); pin.set_editor_property("input_name", key); pins.append(pin)
    aged.set_editor_property("inputs", pins)
    if not (EDIT.connect_material_expressions(source, output, aged, "C") and EDIT.connect_material_expressions(node(mat, ue.MaterialExpressionLocalPosition), "", aged, "P")
            and EDIT.connect_material_property(aged, "", ue.MaterialProperty.MP_BASE_COLOR)):
        raise RuntimeError("Cannot age " + path)
    LIB.save_loaded_asset(mat)
    ue.log("BODYCAM Skin " + path)
ue.log("BODYCAM MATERIALS COMPLETE")
