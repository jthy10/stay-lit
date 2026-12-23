"""Import the derived maps and rebuild every legacy material as a measured PBR surface.

Run make-maps.py first, then from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file>
Asset paths stay the same, so geometry, Nanite usage flags and gameplay code are untouched.
"""
import os
import unreal as ue

MAPS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Maps")
BASE, NIGHT = "/Game/Night/Render", "/Game/Night"
LIB = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDIT = ue.MaterialEditingLibrary
COLOR, NORMAL, MASKS = (getattr(ue.MaterialSamplerType, "SAMPLERTYPE_" + k) for k in ("COLOR", "NORMAL", "MASKS"))

def bring(name, ext="png"):
    task = ue.AssetImportTask()
    task.filename = os.path.join(MAPS, name + "." + ext)
    task.destination_path, task.destination_name = BASE, name
    task.automated = task.replace_existing = task.save = True
    TOOLS.import_asset_tasks([task])
    asset = LIB.load_asset(BASE + "/" + name)
    if asset is None:
        raise RuntimeError("Import failed: " + name)
    return asset

def texture(name, mode):
    asset = bring(name)
    asset.set_editor_property("compression_settings", mode)
    asset.set_editor_property("srgb", False)
    LIB.save_loaded_asset(asset)
    return asset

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
    result = node(mat, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind)))
    pins = []
    for key in sources:
        pin = ue.CustomInput(); pin.set_editor_property("input_name", key); pins.append(pin)
    result.set_editor_property("inputs", pins)
    for key, (source, output) in sources.items():
        wire(source, output, result, key)
    return result

def const(mat, value): return (node(mat, ue.MaterialExpressionConstant, r=value), "")
def sample(mat, tex, kind): return node(mat, ue.MaterialExpressionTextureSample, texture=tex, sampler_type=kind)

def begin(path):
    mat = LIB.load_asset(path)
    if mat is None:
        raise RuntimeError("Missing " + path)
    EDIT.delete_all_material_expressions(mat)
    return mat

LIB.make_directory(BASE)
MAP = {}
for name in ("patina", "district", "street", "patient", "Polymer", "Slide", "Carbine", "detail", "concrete", "painted"):
    MAP[name] = (texture("T_{}_N".format(name), ue.TextureCompressionSettings.TC_NORMALMAP), texture("T_{}_M".format(name), ue.TextureCompressionSettings.TC_MASKS))

NOISE = """
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);} } n;
"""
# Rain film: collects on upward faces in patches, darkens, smooths and flattens the relief.
WET = NOISE + "float3 q=P;float wet=Wet*saturate(U.z*1.4-.4)*smoothstep(.36,.64,n.V(q/150)*.7+n.V(q/37)*.3);\n"

def dress(mat, colour, maps, gain, wetness, relief=1.0, metal=1.0):
    N, M = sample(mat, maps[0], NORMAL), sample(mat, maps[1], MASKS)
    at = dict(P=(node(mat, ue.MaterialExpressionWorldPosition), ""), U=(node(mat, ue.MaterialExpressionVertexNormalWS), ""), Wet=const(mat, wetness))
    prop(custom(mat, WET + "return saturate(C*T*Gain)*lerp(1,.60,wet);", 3, C=(colour, "RGB"), T=(node(mat, ue.MaterialExpressionVertexColor), ""), Gain=const(mat, gain), **at), "", "BASE_COLOR")
    prop(custom(mat, WET + "return clamp(lerp(M.g,.12,wet),.06,1);", 1, M=(M, "RGB"), **at), "", "ROUGHNESS")
    prop(custom(mat, WET + "return normalize(float3(B.xy*Relief*(1-.7*wet),B.z));", 3, B=(N, "RGB"), Relief=const(mat, relief), **at), "", "NORMAL")
    prop(custom(mat, "return M.b*Metal;", 1, M=(M, "RGB"), Metal=const(mat, metal)), "", "METALLIC")
    prop(M, "R", "AMBIENT_OCCLUSION")

for name, atlas, gain, wetness, relief in (
        ("Foundry", "patina", 1.02, .6, .6), ("Canvas", "patina", 1.18, .25, .8), ("Oxide", "patina", 1.12, .6, 1),
        ("Frontage", "street", 1.2, .3, 1), ("Macadam", "district", 1.0, .9, .4), ("Rain", "district", .88, 1, 1),
        ("Road", "district", 1.0, .9, .4), ("Steel", "district", 1.0, .7, .6), ("Wet", "district", 1.0, 1, 1)):
    mat = begin(NIGHT + "/M_" + name)
    mat.set_editor_property("tangent_space_normal", True)
    dress(mat, sample(mat, LIB.load_asset(NIGHT + "/" + atlas), COLOR), MAP[atlas], gain, wetness, relief)
    LIB.save_loaded_asset(mat)
    ue.log("RENDER SURFACE " + name)

# Wrapping surfaces for built geometry, whose UVs run past one tile.
for name, tile, gain, wetness in (("Concrete", "concrete", 1.0, .8), ("Metal", "painted", 1.0, .6)):
    colour = bring("T_{}_C".format(tile))
    path = BASE + "/M_" + name
    mat = begin(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    mat.set_editor_property("two_sided", True)
    dress(mat, sample(mat, colour, COLOR), MAP[tile], gain, wetness)
    LIB.save_loaded_asset(mat)

for name in ("Polymer", "Slide", "Carbine"):
    mat = begin(NIGHT + "/M_" + name)
    mat.set_editor_property("tangent_space_normal", True)
    dress(mat, sample(mat, LIB.load_asset(NIGHT + "/T_" + name), COLOR), MAP[name], 1.0, 0, 1)
    LIB.save_loaded_asset(mat)
    ue.log("RENDER GUN " + name)

# Flat coloured parts have no useful UVs, so detail is projected along the mesh's own axes.
# The mip comes from distance, which also keeps the node valid in ray tracing shaders.
TRI = """
float3 w=pow(abs(L),6);w/=max(dot(w,1),1e-4);
float mip=clamp(log2(max(Depth,1)*.0017*512/Tile),0,8);
float3 q=P/Tile;
"""
def triplanar(mat, tile, relief):
    tex = [(node(mat, ue.MaterialExpressionTextureObject, texture=t, sampler_type=k), "") for t, k in zip(MAP["detail"], (NORMAL, MASKS))]
    local = node(mat, ue.MaterialExpressionTransform, transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    wire(node(mat, ue.MaterialExpressionVertexNormalWS), "", local, "")
    at = dict(P=(node(mat, ue.MaterialExpressionLocalPosition), ""), L=(custom(mat, "return normalize(V);", 3, V=(local, "")), ""),
              Depth=(node(mat, ue.MaterialExpressionPixelDepth), ""), Tile=const(mat, tile))
    bent = custom(mat, TRI + """
float2 x=Tex.SampleLevel(TexSampler,q.yz,mip).rg*2-1,y=Tex.SampleLevel(TexSampler,q.xz,mip).rg*2-1,z=Tex.SampleLevel(TexSampler,q.xy,mip).rg*2-1;
return normalize(L+Relief*(float3(0,x)*w.x+float3(y.x,0,y.y)*w.y+float3(z,0)*w.z));""", 3, Tex=tex[0], Relief=const(mat, relief), **at)
    world = node(mat, ue.MaterialExpressionTransform, transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL, transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    wire(bent, "", world, "")
    masks = custom(mat, TRI + "return Tex.SampleLevel(TexSampler,q.yz,mip).rgb*w.x+Tex.SampleLevel(TexSampler,q.xz,mip).rgb*w.y+Tex.SampleLevel(TexSampler,q.xy,mip).rgb*w.z;", 3, Tex=tex[1], **at)
    mat.set_editor_property("tangent_space_normal", False)
    prop(custom(mat, "return normalize(V);", 3, V=(world, "")), "", "NORMAL")
    return masks

mat = begin(NIGHT + "/M_Base")
masks = triplanar(mat, 46.0, .8)
prop(custom(mat, "return T*lerp(.86,1.08,M.b);", 3, T=(node(mat, ue.MaterialExpressionVertexColor), ""), M=(masks, "")), "", "BASE_COLOR")
prop(custom(mat, "return clamp(M.g*1.0,.18,.85);", 1, M=(masks, "")), "", "ROUGHNESS")
prop(custom(mat, "return M.r;", 1, M=(masks, "")), "", "AMBIENT_OCCLUSION")
LIB.save_loaded_asset(mat)
ue.log("RENDER SURFACE Base")

# Window panes: old rolled glass, gently uneven, so reflections bend like the real thing.
mat = begin(NIGHT + "/Town/M_Glass")
masks = triplanar(mat, 210.0, .10)
prop(custom(mat, "return T*.045;", 3, T=(node(mat, ue.MaterialExpressionVertexColor), "")), "", "BASE_COLOR")
prop(custom(mat, NOISE + "float3 q=P;return clamp(.05+.20*smoothstep(.5,.85,n.V(q/37)*.6+n.V(q/9)*.4)+.06*M.g,.05,.4);", 1, P=(node(mat, ue.MaterialExpressionWorldPosition), ""), M=(masks, "")), "", "ROUGHNESS")
prop(const(mat, .5)[0], "", "SPECULAR")
LIB.save_loaded_asset(mat)
ue.log("RENDER SURFACE Glass")

# The infected keep their aged colour graph; add relief, sweat, wet blood and cavity shading.
for path in (NIGHT + "/M_Patient", NIGHT + "/Blackwood/M_Skin"):
    mat = LIB.load_asset(path)
    base = EDIT.get_material_property_input_node(mat, ue.MaterialProperty.MP_BASE_COLOR)
    if base is None:
        raise RuntimeError("No skin colour in " + path)
    out = EDIT.get_material_property_input_node_output_name(mat, ue.MaterialProperty.MP_BASE_COLOR)
    mat.set_editor_property("tangent_space_normal", True)
    N, M = sample(mat, MAP["patient"][0], NORMAL), sample(mat, MAP["patient"][1], MASKS)
    prop(N, "RGB", "NORMAL"); prop(M, "R", "AMBIENT_OCCLUSION"); prop(const(mat, 0)[0], "", "METALLIC")
    # Dried and fresh blood is dark and strongly red: let it glisten.
    prop(custom(mat, "float blood=smoothstep(.62,.86,(C.r-max(C.g,C.b))/(C.r+.004))*smoothstep(.14,.03,C.r);return clamp(lerp(M.g,.24,blood),.15,1);", 1, C=(base, out), M=(M, "RGB")), "", "ROUGHNESS")
    LIB.save_loaded_asset(mat)
    ue.log("RENDER SKIN " + path)

# Night HDRI: one cube lights the world, fills the sky and tints the distance.
cube = bring("T_night", "hdr")
if not isinstance(cube, ue.TextureCube):
    raise RuntimeError("HDRI imported as " + cube.get_class().get_name())
cube.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_HDR_COMPRESSED)
cube.set_editor_property("max_texture_size", 1024)
cube.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE)
LIB.save_loaded_asset(cube)
mat = begin(NIGHT + "/M_Sky")
ray = custom(mat, "float s,c;sincos(Angle*PI/180,s,c);float3 d=-V;return float3(d.x*c-d.y*s,d.x*s+d.y*c,d.z);", 3, V=(node(mat, ue.MaterialExpressionCameraVectorWS), ""),
             Angle=(node(mat, ue.MaterialExpressionScalarParameter, parameter_name="Angle", default_value=209.2), ""))
sky = node(mat, ue.MaterialExpressionTextureSample, texture=cube, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
wire(ray, "", sky, "UVs")
prop(custom(mat, "return C*Tint.rgb*Level;", 3, C=(sky, "RGB"), Tint=(node(mat, ue.MaterialExpressionVectorParameter, parameter_name="Tint", default_value=ue.LinearColor(1, 1, 1, 1)), ""),
            Level=(node(mat, ue.MaterialExpressionScalarParameter, parameter_name="Level", default_value=1.0), "")), "", "EMISSIVE_COLOR")
LIB.save_loaded_asset(mat)
ue.log("RENDER MATERIALS COMPLETE")
