"""Build Blackwood's dedicated presentation materials from source texture sets."""
import os
import unreal as ue

ROOT = os.path.dirname(os.path.abspath(__file__))
BASE = "/Game/Night/Blackwood"
LIB = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDIT = ue.MaterialEditingLibrary

def import_texture(name, filename, compression, srgb):
    path = BASE + "/" + name
    texture = LIB.load_asset(path) if LIB.does_asset_exist(path) else None
    if texture is None:
        task = ue.AssetImportTask()
        task.filename = os.path.join(ROOT, filename)
        task.destination_path = BASE
        task.destination_name = name
        task.automated = True
        task.save = True
        TOOLS.import_asset_tasks([task])
        texture = LIB.load_asset(path)
    if texture is None:
        raise RuntimeError("Texture import failed: " + filename)
    texture.set_editor_property("compression_settings", compression)
    texture.set_editor_property("srgb", srgb)
    texture.set_editor_property("never_stream", False)
    LIB.save_loaded_asset(texture)
    return texture

def material(name):
    path = BASE + "/M_" + name
    result = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(result)
    result.set_editor_property("two_sided", True)
    return result

def node(mat, cls, x, y):
    return EDIT.create_material_expression(mat, cls, x, y)

def wire(a, b, pin, output=""):
    if not EDIT.connect_material_expressions(a, output, b, pin):
        raise RuntimeError("Cannot connect " + pin)

def prop(a, name, output=""):
    if not EDIT.connect_material_property(a, output, getattr(ue.MaterialProperty, "MP_" + name)):
        raise RuntimeError("Cannot connect " + name)

def constant(mat, value, x, y):
    result = node(mat, ue.MaterialExpressionConstant, x, y)
    result.set_editor_property("r", value)
    return result

def sample(mat, texture, sampler, x, y):
    result = node(mat, ue.MaterialExpressionTextureSample, x, y)
    result.set_editor_property("texture", texture)
    result.set_editor_property("sampler_type", sampler)
    return result

def multiply(mat, a, b, x, y, output=""):
    result = node(mat, ue.MaterialExpressionMultiply, x, y)
    wire(a, result, "A", output)
    wire(b, result, "B")
    return result

def finish(mat):
    # Saved graphs compile for the target renderer during cooking.
    LIB.save_loaded_asset(mat)

LIB.make_directory(BASE)
diff = import_texture("T_Asphalt_Color", "Diffuse.jpg", ue.TextureCompressionSettings.TC_DEFAULT, True)
normal = import_texture("T_Asphalt_Normal", "nor_dx.jpg", ue.TextureCompressionSettings.TC_NORMALMAP, False)
arm = import_texture("T_Asphalt_ARM", "arm.jpg", ue.TextureCompressionSettings.TC_MASKS, False)

mat = material("Asphalt")
color = sample(mat, diff, ue.MaterialSamplerType.SAMPLERTYPE_COLOR, -950, -200)
norm = sample(mat, normal, ue.MaterialSamplerType.SAMPLERTYPE_NORMAL, -950, 100)
mask = sample(mat, arm, ue.MaterialSamplerType.SAMPLERTYPE_MASKS, -950, 420)
tint = node(mat, ue.MaterialExpressionVertexColor, -700, -300)
prop(multiply(mat, color, tint, -450, -200), "BASE_COLOR")
prop(mask, "AMBIENT_OCCLUSION", "R")
prop(mask, "METALLIC", "B")

position = node(mat, ue.MaterialExpressionWorldPosition, -1000, 760)
world_uv = node(mat, ue.MaterialExpressionCustom, -1200, 100)
world_uv.set_editor_property("description", "Photogrammetry tiling in world centimeters")
world_uv.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT2)
coord = ue.CustomInput()
coord.set_editor_property("input_name", "Position")
world_uv.set_editor_property("inputs", [coord])
world_uv.set_editor_property("code", "return Position.xy/240.0;")
wire(position, world_uv, "Position")
for surface_map in (color, norm, mask):
    wire(world_uv, surface_map, "UVs")
puddles = node(mat, ue.MaterialExpressionCustom, -650, 720)
puddles.set_editor_property("description", "Shallow patchy standing water")
puddles.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT1)
inp = ue.CustomInput()
inp.set_editor_property("input_name", "Position")
puddles.set_editor_property("inputs", [inp])
wire(position, puddles, "Position")
puddles.set_editor_property("code", """
float2 p=Position.xy/165.0;
float2 c=floor(p), f=frac(p); f=f*f*(3-2*f);
float4 h=frac(sin(float4(dot(c,float2(127.1,311.7)),dot(c+float2(1,0),float2(127.1,311.7)),dot(c+float2(0,1),float2(127.1,311.7)),dot(c+1,float2(127.1,311.7))))*43758.5453);
float n=lerp(lerp(h.x,h.y,f.x),lerp(h.z,h.w,f.x),f.y);
return smoothstep(0.47,0.68,n);
""")
rough = node(mat, ue.MaterialExpressionLinearInterpolate, -350, 350)
wire(multiply(mat, mask, constant(mat,.76,-600,450), -520,350,"G"), rough, "A")
wire(constant(mat,.085,-600,570), rough, "B")
wire(puddles, rough, "Alpha")
prop(rough, "ROUGHNESS")
flat = node(mat, ue.MaterialExpressionConstant3Vector, -500, 115)
flat.set_editor_property("constant", ue.LinearColor(0,0,1,1))
normal_mix = node(mat, ue.MaterialExpressionLinearInterpolate, -250, 100)
wire(norm, normal_mix, "A")
wire(flat, normal_mix, "B")
wire(puddles, normal_mix, "Alpha")
prop(normal_mix, "NORMAL")
finish(mat)

glow = material("Glow")
glow.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
color = node(glow, ue.MaterialExpressionVertexColor, -600, 0)
prop(multiply(glow, color, constant(glow,0.75,-600,180), -350,0), "EMISSIVE_COLOR")
finish(glow)

skin_path = BASE + "/M_Skin"
skin = LIB.load_asset(skin_path) if LIB.does_asset_exist(skin_path) else LIB.duplicate_asset("/Game/Night/M_Patient", skin_path)
skin.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
finish(skin)

fire = material("Fire")
fire.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
fire.set_editor_property("blend_mode", ue.BlendMode.BLEND_ADDITIVE)
uv_node = node(fire, ue.MaterialExpressionTextureCoordinate, -950, 0)
time_node = node(fire, ue.MaterialExpressionTime, -950, 240)
flame = node(fire, ue.MaterialExpressionCustom, -650, 0)
flame.set_editor_property("description", "Animated layered flame and hot core")
flame.set_editor_property("output_type", ue.CustomMaterialOutputType.CMOT_FLOAT4)
uv_input = ue.CustomInput()
uv_input.set_editor_property("input_name", "UV")
time_input = ue.CustomInput()
time_input.set_editor_property("input_name", "Seconds")
flame.set_editor_property("inputs",[uv_input,time_input])
wire(uv_node,flame,"UV")
wire(time_node,flame,"Seconds")
flame.set_editor_property("code", """
float y=1-UV.y;
float x=(UV.x-.5)*2;
float t=Seconds;
float bend=(sin(y*15-t*8)+.44*sin(y*31-t*13))*y*.18;
float width=lerp(.7,.11,saturate(y))*(.88+.12*sin(y*19-t*16));
float heat=saturate(1-abs(x-bend)/max(.035,width));
float tongue=saturate((1-y)*3.3 + .17*sin(x*22+t*10+y*16));
float fade=smoothstep(0,.09,y)*smoothstep(1,.72,y);
float alpha=pow(heat,.85)*fade*tongue;
float core=smoothstep(.42,.9,heat)*(1-y);
float3 color=lerp(float3(3.0,.15,.012),float3(19,5.8,1.25),saturate(core*1.9));
return float4(color,alpha);
""")
rgb = node(fire, ue.MaterialExpressionComponentMask, -350, 0)
for channel in ("r","g","b"):
    rgb.set_editor_property(channel, True)
wire(flame,rgb,"Input")
opacity = node(fire, ue.MaterialExpressionComponentMask, -350, 220)
for channel in ("r","g","b"):
    opacity.set_editor_property(channel, False)
opacity.set_editor_property("a",True)
wire(flame,opacity,"Input")
prop(rgb,"EMISSIVE_COLOR")
prop(opacity,"OPACITY")
finish(fire)
ue.log("BLACKWOOD MATERIALS COMPLETE")
