"""Import the people of the campaign and build their materials.
Run with STAYLIT_CAST=<folder with the output of export.py>, and STAYLIT_WHO=Fields,Tompkins for only some of them:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file>
Ends with CAST COMPLETE <made> <failed>.
"""
import glob, json, os
import unreal as ue
SRC, BASE = os.environ["STAYLIT_CAST"], "/Game/Night/Cast"
LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty
CAST = json.load(open(SRC + "/cast.json")); WHO = [w for w in os.environ.get("STAYLIT_WHO", "").split(",") if w] or sorted(CAST)
def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(f, base, options=None):
    t = ue.AssetImportTask(); name = os.path.splitext(os.path.basename(f))[0]; t.filename = os.path.abspath(f); t.destination_path = base; t.destination_name = name; t.automated = True; t.save = True; t.replace_existing = True
    if options: t.options = options
    TOOLS.import_asset_tasks([t]); return must(LIB.load_asset(base + "/" + name), name)
def make(name, cls, factory): p = BASE + "/" + name; return LIB.load_asset(p) if LIB.does_asset_exist(p) else must(TOOLS.create_asset(name, BASE, cls, factory), name)
# ---- textures
C, G = ue.TextureCompressionSettings, ue.TextureGroup
for f in sorted(glob.glob(SRC + "/T_*.tga")):
    n = os.path.basename(f)[:-4]
    if n.split("_")[1] not in WHO + ["Cast"]: continue
    t = bring(f, BASE + "/Textures"); flat, colour = n.endswith("_N"), n.endswith("_D")
    t.set_editor_property("compression_settings", C.TC_NORMALMAP if flat else C.TC_BC7); t.set_editor_property("srgb", colour); t.set_editor_property("lod_group", G.TEXTUREGROUP_CHARACTER_NORMAL_MAP if flat else G.TEXTUREGROUP_CHARACTER)
    lead = n.split("_")[1] in ("Fields", "Tompkins", "Cast"); t.set_editor_property("max_texture_size", 0 if lead else 512 if n.endswith("_eye_D") else 1024 if flat or "_apron_" in n or n.endswith("_mask") else 2048) # the release may not grow: the sources stay, the cook takes less
    if n in ("T_Cast_strands", "T_Cast_curls"): t.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SHARPEN3) # hair must not dissolve with distance
    LIB.save_loaded_asset(t)
tex = lambda n: must(LIB.load_asset(BASE + "/Textures/" + n), n)
# ---- materials
def fresh(name, **p):
    m = make(name, ue.Material, ue.MaterialFactoryNew()); EDIT.delete_all_material_expressions(m)
    for k, v in dict(p, used_with_skeletal_mesh=True, used_with_morph_targets=True).items(): m.set_editor_property(k, v)
    return m
def node(m, cls, **p):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in p.items(): n.set_editor_property(k, v)
    return n
def num(m, name, v): return node(m, ue.MaterialExpressionScalarParameter, parameter_name=name, default_value=v), ""
def col(m, name, v): return node(m, ue.MaterialExpressionVectorParameter, parameter_name=name, default_value=ue.LinearColor(*v)), ""
def pic(m, name, t, normal=False):
    kind = ue.MaterialSamplerType.SAMPLERTYPE_NORMAL if normal else ue.MaterialSamplerType.SAMPLERTYPE_COLOR if t.endswith("_D") else ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
    return node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name=name, texture=tex(t), sampler_type=kind), ""
def uv(m): return node(m, ue.MaterialExpressionTextureCoordinate), ""
def code(m, text, size, **ins):
    n = node(m, ue.MaterialExpressionCustom, code=text, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT%d" % size)); q = []
    for k in ins: i = ue.CustomInput(); i.set_editor_property("input_name", k); q.append(i)
    n.set_editor_property("inputs", q)
    for k, (e, o) in ins.items(): must(EDIT.connect_material_expressions(e, o, n, k), "input " + k)
    return n
def out(m, n, where): must(EDIT.connect_material_property(n, "", getattr(MP, "MP_" + where)), where)
def done(m): EDIT.layout_material_expressions(m); EDIT.recompile_material(m); LIB.save_loaded_asset(m); return m
def profile(name, albedo, free, distance, **more):
    p = make(name, ue.SubsurfaceProfile, ue.SubsurfaceProfileFactory()); s = p.get_editor_property("settings")
    for k, v in (("surface_albedo", ue.LinearColor(*albedo)), ("mean_free_path_color", ue.LinearColor(*free)), ("mean_free_path_distance", distance), ("enable_burley", True), ("enable_mean_free_path", True)): s.set_editor_property(k, v)
    for k, v in more.items():
        try: s.set_editor_property(k, ue.LinearColor(*v) if isinstance(v, tuple) else v)
        except Exception as e: ue.log_warning("CAST profile %s does not know %s: %s" % (name, k, e))
    p.set_editor_property("settings", s); LIB.save_loaded_asset(p); return p
FAIR = profile("SSP_CastFair", (.72, .50, .40, 1), (1., .36, .20, 1), 1.0); DARK = profile("SSP_CastDark", (.34, .20, .14, 1), (1., .48, .30, 1), .35, extinction_scale=2., transmission_tint_color=(.34, .14, .07, 1)) # dark skin lets little light through, and what comes through is a dark red-brown, not pink
state = lambda m: dict(Wet=num(m, "Wet", 0), Grime=num(m, "Grime", 0), Gore=num(m, "Gore", 0))
FIRST = next(w for w in WHO if w in CAST); S0 = lambda part: "T_%s_%s" % (FIRST, part)
LAYER = "float4 t=Texture2DSample(Color,ColorSampler,UV);float3 F=Texture2DSample(Face,FaceSampler,UV*%s).rgb;float3 c=t.rgb;float r=t.a;float dirt=saturate((F.g*.65+F.b*.5)*1.5-.95+Grime*.95)*Grime,blood=smoothstep(1.02-Gore*.55,1.10-Gore*.55,F.g*.7+F.b*.45)*step(.01,Gore);"
SKIN = LAYER % "1." + "float tear=Texture2DSample(Face,FaceSampler,UV).r*Tears;c=lerp(c,float3(.055,.042,.030),dirt*.72);c=lerp(c,float3(.12,.006,.004),blood*.9);c*=1-.14*Wet-.10*tear;r=lerp(r,.86,dirt*.7);r=lerp(r,.24,saturate(Wet*.62+tear*.9));r=lerp(r,.26,blood*.7);"
m = fresh("M_CastSkin", shading_model=ue.MaterialShadingModel.MSM_SUBSURFACE_PROFILE, subsurface_profile=FAIR)
ins = lambda: dict(Color=pic(m, "Color", S0("skin_D")), Face=pic(m, "Face", "T_Cast_face"), UV=uv(m), Tears=num(m, "Tears", 0), **state(m))
out(m, code(m, SKIN + "return c;", 3, **ins()), "BASE_COLOR"); out(m, code(m, SKIN + "return clamp(r,.16,1);", 1, **ins()), "ROUGHNESS")
n = node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Normal", texture=tex(S0("skin_N")), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL); must(EDIT.connect_material_property(n, "RGB", MP.MP_NORMAL), "normal"); out(m, num(m, "Shine", .42)[0], "SPECULAR"); out(m, num(m, "Depth", .85)[0], "OPACITY"); done(m)
CLOTH = LAYER % "2.3" + "c=lerp(c,float3(.060,.047,.034),dirt*.8);c=lerp(c,float3(.10,.006,.004),blood*.92);c*=lerp(1,.46,Wet);r=lerp(r,.36,Wet*.8);r=lerp(r,.30,blood*.6);"
m = fresh("M_CastBody", two_sided=True); ins = lambda: dict(Color=pic(m, "Color", S0("body_D")), Face=pic(m, "Face", "T_Cast_face"), UV=uv(m), **state(m))
out(m, code(m, CLOTH + "return c;", 3, **ins()), "BASE_COLOR"); out(m, code(m, CLOTH + "return clamp(r,.2,1);", 1, **ins()), "ROUGHNESS")
n = node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Normal", texture=tex(S0("body_N")), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL); must(EDIT.connect_material_property(n, "RGB", MP.MP_NORMAL), "normal"); out(m, num(m, "Shine", .32)[0], "SPECULAR"); done(m)
def plain(name, param, t, rough, spec):
    global m
    m = fresh(name); n = node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name=param, texture=tex(t)); must(EDIT.connect_material_property(n, "RGB", MP.MP_BASE_COLOR), "colour"); out(m, num(m, "Rough", rough)[0], "ROUGHNESS"); out(m, num(m, "Shine", spec)[0], "SPECULAR"); return done(m)
plain("M_CastEye", "Color", S0("eye_D"), .07, .55); m = fresh("M_CastMouth"); ins = lambda: dict(Color=pic(m, "Color", "T_Cast_mouth_D"), UV=uv(m), V=(node(m, ue.MaterialExpressionVertexColor), "")) # vertex red: how much light reaches this depth; off-white and in shadow, or cold lamps turn the teeth blue
out(m, code(m, "return Texture2DSample(Color,ColorSampler,UV).rgb*float3(.56,.485,.385)*V.r*saturate(.25+V.r);", 3, **ins()), "BASE_COLOR"); out(m, code(m, "return lerp(.85,.42,V.r);", 1, V=(node(m, ue.MaterialExpressionVertexColor), "")), "ROUGHNESS"); out(m, code(m, "return .20*V.r*V.r;", 1, V=(node(m, ue.MaterialExpressionVertexColor), "")), "SPECULAR"); done(m)
# The shadow of the lids on the eye, and the wet line under it. V runs down in the engine.
m = fresh("M_CastShell", blend_mode=ue.BlendMode.BLEND_TRANSLUCENT, shading_model=ue.MaterialShadingModel.MSM_UNLIT); out(m, col(m, "Tint", (0.004, .002, .0015, 1))[0], "EMISSIVE_COLOR"); out(m, code(m, "float v=1-UV.y;return v<.5?.75*(1-v*2):.35*saturate((v-.92)/.08);", 1, UV=uv(m)), "OPACITY"); done(m)
def strips(name, t, gain):
    global m
    m = fresh(name, blend_mode=ue.BlendMode.BLEND_MASKED, two_sided=True, opacity_mask_clip_value=.36); ins = lambda: dict(Hair=pic(m, "Hair", t), UV=uv(m), Tint=col(m, "Tint", (.02, .015, .01, 1)), V=(node(m, ue.MaterialExpressionVertexColor), ""), Wet=num(m, "Wet", 0))
    out(m, code(m, "float2 t=Texture2DSample(Hair,HairSampler,UV).rg;return Tint.rgb*t.r*V.r*1.4*%s*lerp(1,.6,Wet);" % gain, 3, **ins()), "BASE_COLOR"); out(m, code(m, "return Texture2DSample(Hair,HairSampler,UV).g*1.1+(InterleavedGradientNoise(Parameters.SvPosition.xy,View.StateFrameIndexMod8)-.5)*.34;", 1, **ins()), "OPACITY_MASK"); out(m, code(m, "return lerp(.80,.42,Wet);", 1, Wet=num(m, "Wet", 0)), "ROUGHNESS"); out(m, num(m, "Shine", .08)[0], "SPECULAR"); return done(m)
strips("M_CastHair", "T_Cast_strands", "1.9"); strips("M_CastCurl", "T_Cast_curls", "3.4"); strips("M_CastLash", "T_Cast_strands", "1.")
# Tight curls: thin skins over the head; a curl shows where it is taller than the skin, and only inside the cut (Mask).
WARP = "float2 w=UV+.24*float2(sin(UV.y*2.7+1.3*sin(UV.x*1.9)),sin(UV.x*3.1+1.7*sin(UV.y*1.3)));float2 w2=w.yx*float2(.77,-.71)+.37;float mixed=smoothstep(.25,.75,.5+.5*sin(UV.x*4.3+2.*sin(UV.y*3.7)));" # the tile of curls bent and mixed with a turned copy, or close up it shows as rows of dots
m = fresh("M_CastCoil", blend_mode=ue.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.5); ins = lambda: dict(Coil=pic(m, "Coil", "T_Cast_coils"), Mask=pic(m, "Mask", "T_Cast_coils"), Cut=num(m, "Cut", 0), Tile=num(m, "Tile", 21), UV=uv(m), Tint=col(m, "Tint", (.02, .015, .01, 1)), V=(node(m, ue.MaterialExpressionVertexColor), ""), Wet=num(m, "Wet", 0))
out(m, code(m, WARP + "float g=lerp(Texture2DSample(Coil,CoilSampler,w).g,Texture2DSample(Coil,CoilSampler,w2).g,mixed);return Tint.rgb*g*V.r*1.4*2.6*lerp(1,.6,Wet);", 3, **ins()), "BASE_COLOR"); out(m, code(m, WARP + "float2 e=(w-UV)*.16+.05*(Texture2DSample(Coil,CoilSampler,w2*1.7).rg-.5);float cover=lerp(V.b,Texture2DSample(Mask,MaskSampler,float2((UV.x+e.x)/Tile,1-(1-UV.y-e.y)/Tile)).r,Cut);float h=lerp(Texture2DSample(Coil,CoilSampler,w).r,Texture2DSample(Coil,CoilSampler,w2).r,mixed);return .5+(h+cover*(1-V.g)-1)*4+(InterleavedGradientNoise(Parameters.SvPosition.xy,View.StateFrameIndexMod8)-.5)*.5;", 1, **ins()), "OPACITY_MASK"); out(m, code(m, "return lerp(.82,.45,Wet);", 1, Wet=num(m, "Wet", 0)), "ROUGHNESS"); out(m, num(m, "Shine", .18)[0], "SPECULAR"); done(m)
m = fresh("M_CastCrop", blend_mode=ue.BlendMode.BLEND_MASKED, opacity_mask_clip_value=.5); ins = lambda: dict(Crop=pic(m, "Crop", "T_Cast_crop"), UV=uv(m), Tint=col(m, "Tint", (.02, .015, .01, 1)), V=(node(m, ue.MaterialExpressionVertexColor), ""), Wet=num(m, "Wet", 0)) # short straight hair, the same way
out(m, code(m, "return Tint.rgb*Texture2DSample(Crop,CropSampler,UV).g*V.r*1.4*3.6*lerp(1,.6,Wet);", 3, **ins()), "BASE_COLOR"); out(m, code(m, "return .5+(Texture2DSample(Crop,CropSampler,UV).r+V.b*(1-V.g)-1)*4+(InterleavedGradientNoise(Parameters.SvPosition.xy,View.StateFrameIndexMod8)-.5)*.5;", 1, **ins()), "OPACITY_MASK"); out(m, code(m, "return lerp(.88,.48,Wet);", 1, Wet=num(m, "Wet", 0)), "ROUGHNESS"); out(m, num(m, "Shine", .06)[0], "SPECULAR"); done(m)
m = fresh("M_CastGear"); out(m, code(m, "return V.rrr*V.r*.16;", 3, V=(node(m, ue.MaterialExpressionVertexColor), "")), "BASE_COLOR"); out(m, code(m, "return lerp(.66,.40,saturate(V.r*2));", 1, V=(node(m, ue.MaterialExpressionVertexColor), "")), "ROUGHNESS"); out(m, num(m, "Shine", .45)[0], "SPECULAR"); done(m) # headset: soft parts dark and dull, the shell a little brighter
def instance(who, slot):
    cfg = CAST[who]; name = "MI_%s_%s" % (who, slot); i = make(name, ue.MaterialInstanceConstant, ue.MaterialInstanceConstantFactoryNew()); EDIT.set_material_instance_parent(i, LIB.load_asset(BASE + "/M_Cast" + ("Body" if slot == "apron" else slot.capitalize()))); T = lambda p, t: must(EDIT.set_material_instance_texture_parameter_value(i, p, tex(t)), name + " " + p); tint = lambda c: EDIT.set_material_instance_vector_parameter_value(i, "Tint", ue.LinearColor(*c, 1))
    if slot in ("skin", "body", "apron"): T("Color", "T_%s_%s_D" % (who, slot)); T("Normal", "T_%s_%s_N" % (who, slot))
    if slot == "skin" and cfg["dark"]: i.set_editor_property("override_subsurface_profile", True); i.set_editor_property("subsurface_profile", DARK); EDIT.set_material_instance_scalar_parameter_value(i, "Shine", .5); EDIT.set_material_instance_scalar_parameter_value(i, "Depth", .5)
    if slot == "eye": T("Color", "T_%s_eye_D" % who)
    if slot == "lash": tint((.0054, .0043, .0039))
    if slot in ("hair", "curl", "coil", "crop"): tint(cfg.get("beard", cfg["hair"]) if slot == "coil" else cfg["hair"])
    if slot == "coil" and cfg["barber"]: T("Mask", "T_%s_mask" % who); EDIT.set_material_instance_scalar_parameter_value(i, "Cut", 1)
    EDIT.update_material_instance(i); LIB.save_loaded_asset(i); return i
# ---- meshes
o = ue.FbxImportUI(); o.import_mesh = True; o.import_as_skeletal = True; o.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH; o.import_materials = False; o.import_textures = False; o.import_animations = False; o.create_physics_asset = False; o.automated_import_should_detect_type = False
for k, v in dict(normal_import_method=ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS, import_morph_targets=True, vertex_color_import_option=ue.VertexColorImportOption.REPLACE, threshold_position=.00002, preserve_smoothing_groups=True).items(): o.skeletal_mesh_import_data.set_editor_property(k, v)
sub = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem); good = bad = 0
for who in WHO:
    try:
        for n in ("SK_%s" % who, "SK_%s_Skeleton" % who): # a skeleton that is already there keeps its old bones and the new mesh misses its fingers: start clean
            if LIB.does_asset_exist(BASE + "/" + n) and not LIB.delete_asset(BASE + "/" + n): raise RuntimeError("the old %s could not be removed" % n)
        a = bring(SRC + "/SK_%s.fbx" % who, BASE, o)
        joints = [str(x) for x in ue.AnimPoseExtensions.get_bone_names(a.get_editor_property("skeleton").get_reference_pose())]; fingers = sum("Finger" in x for x in joints)
        if fingers != 30: raise RuntimeError("the skeleton has %d finger bones instead of 30" % fingers)
        LIB.save_loaded_asset(a.get_editor_property("skeleton"), False)
        for k in (1, 2):
            if sub.import_lod(a, k, SRC + "/lod/SK_%s_%d.fbx" % (who, k)) != k: raise RuntimeError("level %d did not come in" % k)
        slots = list(a.get_editor_property("materials")); names = [str(s.get_editor_property("material_slot_name")) for s in slots] # after the levels: they may bring slots of their own
        for s, n in zip(slots, names): s.set_editor_property("material_interface", instance(who, n.split("_")[0].split(".")[0].lower()))
        a.set_editor_property("materials", slots); LIB.save_loaded_asset(a, False)
        for k, size in enumerate((1., .5, .17)): sub.set_lod_properties(a, k, {"ScreenSize": "(Default=%f)" % size}) # the list lod_info itself is closed to scripts
        sizes = [round(x.get_editor_property("screen_size"), 3) for x in sub.list_lo_ds(a)] if hasattr(sub, "list_lo_ds") else [round(x.get_editor_property("screen_size"), 3) for x in sub.list_lods(a)]
        if sizes != [1., .5, .17]: raise RuntimeError("screen sizes are %s" % sizes)
        b = a.get_bounds(); shapes = [str(x.get_name()) for x in a.get_editor_property("morph_targets")]
        if len(shapes) != 23: raise RuntimeError("%d shapes instead of 23: %s" % (len(shapes), shapes))
        LIB.save_loaded_asset(a, False); good += 1
        ue.log("CAST %s slots %s levels %d points %s sizes %s shapes %d %s centre %s half %s" % (who, names, sub.get_lod_count(a), [sub.get_num_verts(a, k) for k in range(sub.get_lod_count(a))], sizes, len(shapes), " ".join(shapes), b.origin, b.box_extent))
    except Exception as e: bad += 1; ue.log_error("CAST %s failed: %s" % (who, e))
ue.log("CAST COMPLETE %d %d" % (good, bad))
