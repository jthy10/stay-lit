"""Imports what viewmodels.py built: animated first-person sets, carried guns, textures and materials.
    STAYLIT_ARSENAL=<viewmodels.py output> UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file> -nullrhi
"""
import glob, json, os
import unreal as ue
SRC = os.environ["STAYLIT_ARSENAL"].replace("\\", "/"); BASE = "/Game/Night/Guns/View"
LIB, TOOLS, EDIT = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary
MP, ST = ue.MaterialProperty, ue.MaterialSamplerType
def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(files, options=None, factory=None):
    tasks = []
    for f in files:
        t = ue.AssetImportTask(); t.filename = f; t.destination_path = BASE; t.destination_name = os.path.splitext(os.path.basename(f))[0]
        t.automated = True; t.save = True; t.replace_existing = True
        if options: t.options = options
        tasks.append(t)
    TOOLS.import_asset_tasks(tasks)
# --- sounds from raygun-audio.py
for f in sorted(glob.glob(SRC + "/snd/*.wav")):
    n = os.path.splitext(os.path.basename(f))[0]; t = ue.AssetImportTask(); t.filename = f; t.destination_path = "/Game/Night/Guns/Audio"; t.destination_name = n; t.automated = t.save = t.replace_existing = True
    TOOLS.import_asset_tasks([t]); must(isinstance(LIB.load_asset("/Game/Night/Guns/Audio/" + n), ue.SoundWave), n)
if os.environ.get("STAYLIT_SOUNDS_ONLY"): ue.log("ARSENAL sounds done"); raise SystemExit
ONLY = os.environ.get("STAYLIT_MESHES_ONLY")  # just the meshes found in SRC, with the materials as they are
# --- textures: _C colour, _N normal (OpenGL green, flipped here), _R occlusion/roughness/metal, _E glow
pics = [] if ONLY else sorted(glob.glob(SRC + "/tex/*.png")); bring(pics)
SIDE = glob.glob(SRC + "/SK_View21.fbx")  # the other starting pistols (sidearms.py); import them alone with STAYLIT_MESHES_ONLY
if ONLY and SIDE: pics = [f for f in sorted(glob.glob(SRC + "/tex/*.png")) if os.path.basename(f)[:4] in ("T_21", "T_22", "T_23")]; bring(pics)
for f in pics:
    n = os.path.splitext(os.path.basename(f))[0]; t = must(LIB.load_asset(BASE + "/" + n), n)
    if n.endswith("_N"): t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb", False); t.set_editor_property("flip_green_channel", True)
    elif n.endswith("_R"): t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb", False)
    else: t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", True)
    LIB.save_loaded_asset(t)
# --- materials
def material(name, **props):
    path = BASE + "/" + name
    m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    for k, v in props.items(): m.set_editor_property(k, v)
    m.set_editor_property("used_with_skeletal_mesh", True); return m
def node(m, cls, **props):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def tex(m, name, asset, kind): return node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name=name, texture=must(LIB.load_asset(BASE + "/" + asset), asset), sampler_type=kind)
def scalar(m, n, v): return node(m, ue.MaterialExpressionScalarParameter, parameter_name=n, default_value=v)
def custom(m, code, sources, out, kind=3):
    n = node(m, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in sources:
        p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins)
    for k, (s, o) in sources.items(): must(EDIT.connect_material_expressions(s, o, n, k), "pin " + k)
    must(EDIT.connect_material_property(n, "", out), "output"); return n
def finish(m): EDIT.layout_material_expressions(m); LIB.save_loaded_asset(m); ue.log("ARSENAL material " + m.get_name())
def surface(name, stem, glow=False):
    m = material(name); c = tex(m, "Color", stem + "_C", ST.SAMPLERTYPE_COLOR); n = tex(m, "Normal", stem + "_N", ST.SAMPLERTYPE_NORMAL); r = tex(m, "Rough", stem + "_R", ST.SAMPLERTYPE_MASKS)
    must(EDIT.connect_material_property(n, "RGB", MP.MP_NORMAL), "normal")
    custom(m, "return C*T;", {"C": (c, "RGB"), "T": (scalar(m, "Tone", 1), "")}, MP.MP_BASE_COLOR)
    custom(m, "return clamp(R.g*S,.06,1);", {"R": (r, "RGB"), "S": (scalar(m, "Gloss", 1), "")}, MP.MP_ROUGHNESS, 1); custom(m, "return R.b;", {"R": (r, "RGB")}, MP.MP_METALLIC, 1)
    if glow:  # Heat runs 0 to 1: the tubes turn from cyan to white-orange and the front coils begin to glow
        e = tex(m, "Glow", stem + "_E", ST.SAMPLERTYPE_COLOR); pre = node(m, ue.MaterialExpressionPreSkinnedPosition); via = node(m, ue.MaterialExpressionVertexInterpolator); must(EDIT.connect_material_expressions(pre, "", via, ""), "interp")
        custom(m, """float l=max(E.r,max(E.g,E.b));float h=saturate(H);float3 cool=E*(2.2+5*K),hot=l*lerp(float3(4,1.6,.3),float3(16,4.2,.7),h);
float coil=smoothstep(9,15.5,P.x)*h*h*(.55+.45*sin(T*17+P.x*2));return lerp(cool,hot,smoothstep(.15,.7,h))+coil*float3(5.5,.85,.09);""",
               {"E": (e, "RGB"), "H": (scalar(m, "Heat", 0), ""), "K": (scalar(m, "Charge", 0), ""), "P": (via, ""), "T": (node(m, ue.MaterialExpressionTime), "")}, MP.MP_EMISSIVE_COLOR)
    finish(m); return m
def plain(name, stem):  # the pistol scan has colour only
    m = material(name); c = tex(m, "Color", stem + "_C", ST.SAMPLERTYPE_COLOR); must(EDIT.connect_material_property(c, "RGB", MP.MP_BASE_COLOR), "colour")
    custom(m, "return .40+.22*saturate(1-dot(C,float3(.4,.4,.4))*3);", {"C": (c, "RGB")}, MP.MP_ROUGHNESS, 1);
    k = node(m, ue.MaterialExpressionConstant, r=.7 if stem.endswith("1") else .1); must(EDIT.connect_material_property(k, "", MP.MP_METALLIC), "metal"); finish(m); return m
def lens(name, stem):
    m = material(name, blend_mode=ue.BlendMode.BLEND_ADDITIVE, shading_model=ue.MaterialShadingModel.MSM_UNLIT, two_sided=True); c = tex(m, "Color", stem + "_C", ST.SAMPLERTYPE_COLOR)
    custom(m, "return C*A*9;", {"C": (c, "RGB"), "A": (c, "A")}, MP.MP_EMISSIVE_COLOR); finish(m); return m
LOOK = {"gloves": LIB.load_asset(BASE + "/M_Gloves"), "carbine": LIB.load_asset(BASE + "/M_Rifle"), "lens": LIB.load_asset(BASE + "/M_Lens")} if ONLY else {"gloves": surface("M_Gloves", "T_5_gloves"), "carbine": surface("M_Rifle", "T_5_carbine"), "lens": lens("M_Lens", "T_5_lens"), "shotgun": surface("M_Shell", "T_3_shotgun"), "lambert4": surface("M_Shotgun", "T_3_lambert4"),
        "talon": surface("M_PistolMag", "T_2_talon"), "material0": plain("M_PistolFrame", "T_2_material0"), "material1": plain("M_PistolSlide", "T_2_material1"), "checker": surface("M_RayGun", "T_4_checker", True)}
if SIDE:  # M_Pistol... names take a gun finish
    LOOK.update({k: surface(m, t) for k, m, t in (("marks_slide", "M_PistolMarksSlide", "T_21_marksslide"), ("marks_body", "M_PistolMarksBody", "T_21_marksbody"), ("marks_mag", "M_PistolMarksMag", "T_21_marksmag"), ("snap_slide", "M_PistolSnapSlide", "T_22_snapslide"), ("snap_frame", "M_PistolSnapFrame", "T_22_snapframe"), ("watch_gun", "M_PistolWatch", "T_23_watchgun"), ("watch_can", "M_Silencer", "T_23_watchcan"))})
# --- meshes
def options(skeletal):
    o = ue.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = skeletal; o.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH if skeletal else ue.FBXImportType.FBXIT_STATIC_MESH
    o.import_materials = False; o.import_textures = False; o.import_animations = skeletal; o.create_physics_asset = False; o.automated_import_should_detect_type = False
    d = o.skeletal_mesh_import_data if skeletal else o.static_mesh_import_data; d.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    if skeletal: o.anim_sequence_import_data.set_editor_property("import_bone_tracks", True); o.anim_sequence_import_data.set_editor_property("use_default_sample_rate", False); o.anim_sequence_import_data.set_editor_property("custom_sample_rate", 60)
    else: d.set_editor_property("combine_meshes", True); d.set_editor_property("auto_generate_collision", False); d.set_editor_property("build_nanite", False)
    return o
for f in sorted(glob.glob(SRC + "/SK_*.fbx")): bring([f], options(True))
bring(sorted(glob.glob(SRC + "/SM_*.fbx")), options(False))
def key(slot):
    s = str(slot).split(".")[0]; return next((v for k, v in LOOK.items() if s.lower().startswith(k)), None)
for path in LIB.list_assets(BASE, False):
    if ONLY and not any(path.split(".")[0].split("/")[-1].startswith(os.path.splitext(os.path.basename(f))[0]) for f in glob.glob(SRC + "/*.fbx")): continue
    a = LIB.load_asset(path.split(".")[0]); n = a.get_name()
    if isinstance(a, ue.SkeletalMesh):
        slots = list(a.get_editor_property("materials"))
        for s in slots: s.set_editor_property("material_interface", must(key(s.get_editor_property("material_slot_name")), "slot %s" % s.get_editor_property("material_slot_name")))
        a.set_editor_property("materials", slots); b = a.get_bounds(); ue.log("ARSENAL %s slots %s centre %s half %s" % (n, [str(s.get_editor_property("material_slot_name")) for s in slots], b.origin, b.box_extent))
    elif isinstance(a, ue.StaticMesh):
        for i, s in enumerate(a.get_editor_property("static_materials")): a.set_material(i, must(key(s.get_editor_property("material_slot_name")), str(s.get_editor_property("material_slot_name"))))
        b = a.get_bounding_box(); ue.log("ARSENAL %s box %s %s" % (n, b.min, b.max))
    elif isinstance(a, ue.AnimSequence): ue.log("ARSENAL anim %s length %.3f" % (n, a.get_play_length()))
    else: continue
    LIB.save_loaded_asset(a)
ue.log("ARSENAL complete")
