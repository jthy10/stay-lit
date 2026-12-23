"""Import the generated town surfaces and build their vertex-tinted materials.

Run from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file>
"""
import os
import unreal as ue

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Textures")
BASE = "/Game/Night/Town"
LIB = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDIT = ue.MaterialEditingLibrary
MODES = {
    "C": (ue.TextureCompressionSettings.TC_DEFAULT, True, ue.MaterialSamplerType.SAMPLERTYPE_COLOR),
    "N": (ue.TextureCompressionSettings.TC_NORMALMAP, False, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL),
    "M": (ue.TextureCompressionSettings.TC_MASKS, False, ue.MaterialSamplerType.SAMPLERTYPE_MASKS),
}

def texture(name, kind):
    asset = "T_{}_{}".format(name, kind)
    task = ue.AssetImportTask()
    task.filename = os.path.join(ROOT, "{}_{}.png".format(name, kind))
    task.destination_path = BASE
    task.destination_name = asset
    task.automated = task.replace_existing = task.save = True
    TOOLS.import_asset_tasks([task])
    result = LIB.load_asset(BASE + "/" + asset)
    if result is None:
        raise RuntimeError("Texture import failed: " + asset)
    mode, srgb, _ = MODES[kind]
    result.set_editor_property("compression_settings", mode)
    result.set_editor_property("srgb", srgb)
    LIB.save_loaded_asset(result)
    return result

def material(name):
    path = BASE + "/M_" + name
    mat = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(mat)
    return mat

def node(mat, cls, **props):
    result = EDIT.create_material_expression(mat, cls, 0, 0)
    for key, value in props.items():
        result.set_editor_property(key, value)
    return result

def wire(a, output, b, pin):
    if not EDIT.connect_material_expressions(a, output, b, pin):
        raise RuntimeError("Cannot connect " + pin)

def prop(a, output, name):
    if not EDIT.connect_material_property(a, output, getattr(ue.MaterialProperty, "MP_" + name)):
        raise RuntimeError("Cannot connect " + name)

def custom(mat, code, kind, **sources):
    """An HLSL node whose named inputs are (expression, output) pairs."""
    result = node(mat, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind)))
    pins = []
    for key in sources:
        pin = ue.CustomInput()
        pin.set_editor_property("input_name", key)
        pins.append(pin)
    result.set_editor_property("inputs", pins)
    for key, (source, output) in sources.items():
        wire(source, output, result, key)
    return result

# Smooth world-space noise shared by the weathering nodes.
NOISE = """
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);} } n;
"""
# Steep parallax with an interpolated hit. The mip is chosen from distance so the node
# also works in ray tracing shaders, and relief fades out before it could shimmer.
RELIEF = """
float fade=saturate(1.6-Depth/900.0)*Amount;
if(fade<=0.0005)return UV;
float3 V=mul(Parameters.TangentToWorld,Parameters.CameraVector);
float mip=clamp(log2(max(Depth,1)/260.0)+1,0,6);
const int S=14;
float2 d=V.xy/max(abs(V.z),.32)*fade/S;
float2 p=UV;float layer=0,h=1-Tex.SampleLevel(TexSampler,p,mip).b,ph=h;
for(int i=0;i<S&&layer<h;i++){p-=d;ph=h;layer+=1.0/S;h=1-Tex.SampleLevel(TexSampler,p,mip).b;}
float a=h-layer,b=ph-layer+1.0/S;
return p+d*saturate(a/min(a-b,-1e-4));
"""
COLOUR = NOISE + """
float3 q=P;float up=saturate(N.z);
float broad=n.V(q/190)*.6+n.V(q/53)*.4;
float3 t=lerp(dot(T,float3(.3,.59,.11)).xxx,T,.74);
float3 c=C*t*lerp(.70,1.16,broad);
c=lerp(c,dot(c,float3(.3,.59,.11))*float3(1.02,1,.95),.22*n.V(q/340+7));
float side=1-up;
float run=n.V(float3((q.x+q.y)/9,(q.x-q.y)/9,q.z/210));
c*=1-side*.30*smoothstep(.55,.85,run);
float splash=side*smoothstep(95,4,q.z)*(.35+.65*n.V(q/23));
c=lerp(c,c*float3(.42,.39,.35),splash);
float wet=Wet*lerp(.35*smoothstep(.5,.8,run),smoothstep(.38,.62,n.V(q/150)),up);
return c*Dim*lerp(1,.62,wet);
"""
ROUGH = NOISE + """
float3 q=P;float up=saturate(N.z);
float run=n.V(float3((q.x+q.y)/9,(q.x-q.y)/9,q.z/210));
float wet=Wet*lerp(.35*smoothstep(.5,.8,run),smoothstep(.38,.62,n.V(q/150)),up);
// Water settles into the low parts of the surface first.
wet*=saturate(1.35-M.b*.7*up);
return clamp(lerp(M.g*lerp(.88,1.06,n.V(q/41)),.13,wet),.08,1);
"""
# UV scale from the builder's nominal tile to the authored size, relief depth, wetness.
SURFACES = {"Brick": (300 / 180, .011, .55), "Siding": (300 / 180, .010, .40), "Shingle": (1.15, .014, .85),
            "Plaster": (1.0, .003, .45), "Cobble": (1.25, .022, .85), "Yard": (1.6, .016, .8)}
DIM = {"Yard": .42, "Siding": .74, "Plaster": .78, "Cobble": .8}
LIB.make_directory(BASE)
for name, (scale, relief, wetness) in SURFACES.items():
    mat = material(name)
    maps = {k: texture(name, k) for k in MODES}
    uv = node(mat, ue.MaterialExpressionTextureCoordinate, u_tiling=scale, v_tiling=scale)
    height = node(mat, ue.MaterialExpressionTextureObject, texture=maps["M"], sampler_type=MODES["M"][2])
    depth = node(mat, ue.MaterialExpressionPixelDepth)
    place = custom(mat, RELIEF, 2, UV=(uv, ""), Tex=(height, ""), Depth=(depth, ""), Amount=(node(mat, ue.MaterialExpressionConstant, r=relief), ""))
    samples = {k: node(mat, ue.MaterialExpressionTextureSample, texture=maps[k], sampler_type=MODES[k][2]) for k in MODES}
    for item in samples.values():
        wire(place, "", item, "UVs")
    world, normal = node(mat, ue.MaterialExpressionWorldPosition), node(mat, ue.MaterialExpressionVertexNormalWS)
    wet = node(mat, ue.MaterialExpressionConstant, r=wetness)
    prop(custom(mat, COLOUR, 3, C=(samples["C"], "RGB"), T=(node(mat, ue.MaterialExpressionVertexColor), ""), P=(world, ""), N=(normal, ""), Wet=(wet, ""), Dim=(node(mat, ue.MaterialExpressionConstant, r=DIM.get(name, 1.0)), "")), "", "BASE_COLOR")
    prop(custom(mat, ROUGH, 1, M=(samples["M"], "RGB"), P=(world, ""), N=(normal, ""), Wet=(wet, "")), "", "ROUGHNESS")
    prop(samples["N"], "RGB", "NORMAL")
    prop(samples["M"], "R", "AMBIENT_OCCLUSION")
    LIB.save_loaded_asset(mat)
    ue.log("TOWN SURFACE " + name)

mat = material("Glass")
pane = node(mat, ue.MaterialExpressionMultiply, const_b=.10)
wire(node(mat, ue.MaterialExpressionVertexColor), "", pane, "A")
prop(pane, "", "BASE_COLOR")
prop(custom(mat, NOISE + "float3 q=P;return .07+.22*smoothstep(.45,.8,n.V(q/37)*.6+n.V(q/9)*.4);", 1, P=(node(mat, ue.MaterialExpressionWorldPosition), "")), "", "ROUGHNESS")
LIB.save_loaded_asset(mat)

# Lit window: vertex colour drives a dim curtain-like glow.
mat = material("Lit")
mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
prop(custom(mat, NOISE + """
// A lamp somewhere inside: folds of curtain, a darker sill and uneven falloff.
float3 q=P;float along=dot(q.xy,normalize(float2(-N.y,N.x)+1e-4));
float fold=.72+.28*sin(along*.42+3*n.V(float3(along/26,q.z/90,1)));
float pool=.30+.90*n.V(float3(along/58,q.z/64,4));
float dust=.80+.20*n.V(q/7);
float3 c=T*fold*pool*dust;
return lerp(c,c*float3(1,.72,.45),saturate(1-pool))*.95;
""", 3, T=(node(mat, ue.MaterialExpressionVertexColor), ""), P=(node(mat, ue.MaterialExpressionWorldPosition), ""), N=(node(mat, ue.MaterialExpressionVertexNormalWS), "")), "", "EMISSIVE_COLOR")
LIB.save_loaded_asset(mat)
ue.log("TOWN SURFACES COMPLETE")
