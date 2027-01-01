"""The bare hands and jacket sleeves of Fields and Tompkins (made by arms.py), one pair for each skeleton of the guns.
Run in the editor with -nullrhi after Pipeline/Cast/import.py: their material is the bodies' own
with pictures of its own (arms_tex.py). FOLK_ARMS = folder with SK_Arms_<who><0|2|3|5>.fbx and T_Arms_<who>_D/_N.tga. Writes /Game/Night/Cast/Arms, ends with "ARMS COMPLETE <in> <failed>"."""
import glob, os
import unreal as ue
SRC, BASE = os.environ["FOLK_ARMS"], "/Game/Night/Cast/Arms"
LIB, TOOLS = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools()
good = bad = 0; own = {}; C, G = ue.TextureCompressionSettings, ue.TextureGroup
def bring(f, options=None):
    t = ue.AssetImportTask(); name = os.path.splitext(os.path.basename(f))[0]; t.filename = os.path.abspath(f); t.destination_path = BASE; t.destination_name = name; t.automated = True; t.save = True; t.replace_existing = True
    if options: t.options = options
    TOOLS.import_asset_tasks([t]); a = LIB.load_asset(BASE + "/" + name)
    if not a: raise RuntimeError(name + " did not come in")
    return a
for who in ("Fields", "Tompkins"):
    try:
        body = LIB.load_asset("/Game/Night/Cast/MI_%s_body" % who)
        if not body: raise RuntimeError("MI_%s_body is missing: run the cast's import first" % who)
        pics = {}
        for k in "DN":
            t = pics[k] = bring(SRC + "/T_Arms_%s_%s.tga" % (who, k)); t.set_editor_property("compression_settings", C.TC_NORMALMAP if k == "N" else C.TC_BC7); t.set_editor_property("srgb", k == "D"); t.set_editor_property("lod_group", G.TEXTUREGROUP_WEAPON_NORMAL_MAP if k == "N" else G.TEXTUREGROUP_WEAPON); LIB.save_loaded_asset(t, False)
        n = "MI_Arms_" + who; p = BASE + "/" + n; i = LIB.load_asset(p) if LIB.does_asset_exist(p) else TOOLS.create_asset(n, BASE, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()); E = ue.MaterialEditingLibrary
        E.set_material_instance_parent(i, body.get_base_material())
        for q, k in (("Color", "D"), ("Normal", "N")):
            if not E.set_material_instance_texture_parameter_value(i, q, pics[k]): raise RuntimeError("no parameter " + q)
        E.update_material_instance(i); LIB.save_loaded_asset(i, False); own[who] = i; ue.log("ARMS material %s" % n)
    except Exception as e: bad += 1; ue.log_error("ARMS material %s failed: %s" % (who, e))
for f in sorted(glob.glob(SRC + "/SK_Arms_*.fbx")):
    name = os.path.splitext(os.path.basename(f))[0]
    try:
        o = ue.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH
        o.import_materials = False; o.import_textures = False; o.import_animations = False; o.create_physics_asset = False; o.automated_import_should_detect_type = False
        o.skeletal_mesh_import_data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
        a = bring(f, o); m = own["Fields" if "Fields" in name else "Tompkins"]
        slots = list(a.get_editor_property("materials"))
        for s in slots: s.set_editor_property("material_interface", m)
        a.set_editor_property("materials", slots); LIB.save_loaded_asset(a, False)
        b = a.get_bounds(); good += 1; ue.log("ARMS %s slots %d centre %s half %s" % (name, len(slots), b.origin, b.box_extent))
    except Exception as e: bad += 1; ue.log_error("ARMS %s failed: %s" % (name, e))
ue.log("ARMS COMPLETE %d %d" % (good, bad))
