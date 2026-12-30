"""Import the four playable survivors and build their material.
Run with STAYLIT_SOLDIERS=<folder with the output of soldiers.py>:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file>
"""
import glob, os
import unreal as ue
SRC, BASE = os.environ["STAYLIT_SOLDIERS"], "/Game/Night/Survivors"
LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty
def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(f, base, options=None):
    t = ue.AssetImportTask(); name = os.path.splitext(os.path.basename(f))[0]; t.filename = os.path.abspath(f); t.destination_path = base; t.destination_name = name; t.automated = True; t.save = True; t.replace_existing = True
    if options: t.options = options
    TOOLS.import_asset_tasks([t]); return must(LIB.load_asset(base + "/" + name), name)
for f in [] if os.environ.get("STAYLIT_MESHES_ONLY") else sorted(glob.glob(SRC + "/T_*.tga")):
    t = bring(f, BASE + "/Textures"); flat = t.get_name().endswith("_N")
    t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP if flat else ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", not flat); t.set_editor_property("lod_group", ue.TextureGroup.TEXTUREGROUP_CHARACTER_NORMAL_MAP if flat else ue.TextureGroup.TEXTUREGROUP_CHARACTER); LIB.save_loaded_asset(t)
tex = lambda n: must(LIB.load_asset(BASE + "/Textures/" + n), n)
path = BASE + "/M_Survivor"; m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_Survivor", BASE, ue.Material, ue.MaterialFactoryNew())
EDIT.delete_all_material_expressions(m); m.set_editor_property("used_with_skeletal_mesh", True)
def node(cls, **p):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in p.items(): n.set_editor_property(k, v)
    return n
c = node(ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Color", texture=tex("T_Man1_body_D")); n = node(ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Normal", texture=tex("T_Man1_body_N"), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
must(EDIT.connect_material_property(c, "RGB", MP.MP_BASE_COLOR), "colour"); must(EDIT.connect_material_property(c, "A", MP.MP_ROUGHNESS), "rough"); must(EDIT.connect_material_property(n, "RGB", MP.MP_NORMAL), "normal")
k = node(ue.MaterialExpressionConstant, r=.35); must(EDIT.connect_material_property(k, "", MP.MP_SPECULAR), "specular"); EDIT.layout_material_expressions(m); LIB.save_loaded_asset(m)
o = ue.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH; o.import_materials = False; o.import_textures = False; o.import_animations = False; o.create_physics_asset = False; o.automated_import_should_detect_type = False
o.skeletal_mesh_import_data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
sub = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
for f in sorted(glob.glob(SRC + "/SK_*.fbx")):
    a = bring(f, BASE, o); who = a.get_name()[3:]; slots = list(a.get_editor_property("materials"))
    for s in slots:
        part = "cloth" if "cloth" in str(s.get_editor_property("material_slot_name")) else "body"; name = "MI_%s_%s" % (who, part)
        i = LIB.load_asset(BASE + "/" + name) if LIB.does_asset_exist(BASE + "/" + name) else TOOLS.create_asset(name, BASE, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew())
        EDIT.set_material_instance_parent(i, m); EDIT.set_material_instance_texture_parameter_value(i, "Color", tex("T_%s_%s_D" % (who, part))); EDIT.set_material_instance_texture_parameter_value(i, "Normal", tex("T_%s_%s_N" % (who, part))); LIB.save_loaded_asset(i); s.set_editor_property("material_interface", i)
    a.set_editor_property("materials", slots); ok = sub.regenerate_lod(a, 4, False, False) if sub else False; b = a.get_bounds()
    ue.log("SURVIVOR %s slots %s lods %s made %s centre %s half %s" % (who, [str(s.get_editor_property("material_slot_name")) for s in slots], sub.get_lod_count(a) if sub else -1, ok, b.origin, b.box_extent)); LIB.save_loaded_asset(a)
ue.log("SURVIVORS complete")
