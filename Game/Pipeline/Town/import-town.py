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

LIB.make_directory(BASE)
for name in ("Brick", "Siding", "Shingle", "Plaster", "Cobble", "Yard"):
    mat = material(name)
    samples = {k: node(mat, ue.MaterialExpressionTextureSample, texture=texture(name, k), sampler_type=MODES[k][2]) for k in MODES}
    tinted = node(mat, ue.MaterialExpressionMultiply)
    wire(samples["C"], "RGB", tinted, "A")
    wire(node(mat, ue.MaterialExpressionVertexColor), "", tinted, "B")
    prop(tinted, "", "BASE_COLOR")
    prop(samples["N"], "RGB", "NORMAL")
    prop(samples["M"], "R", "AMBIENT_OCCLUSION")
    prop(samples["M"], "G", "ROUGHNESS")
    LIB.save_loaded_asset(mat)
    ue.log("TOWN SURFACE " + name)

mat = material("Glass")
prop(node(mat, ue.MaterialExpressionVertexColor), "", "BASE_COLOR")
prop(node(mat, ue.MaterialExpressionConstant, r=.09), "", "ROUGHNESS")
LIB.save_loaded_asset(mat)

# Lit window: vertex colour drives a dim curtain-like glow.
mat = material("Lit")
mat.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT)
glow = node(mat, ue.MaterialExpressionMultiply, const_b=2.2)
wire(node(mat, ue.MaterialExpressionVertexColor), "", glow, "A")
prop(glow, "", "EMISSIVE_COLOR")
LIB.save_loaded_asset(mat)
ue.log("TOWN SURFACES COMPLETE")
