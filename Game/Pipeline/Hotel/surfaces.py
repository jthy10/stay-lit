"""The surfaces of the hotel (map 8): sixteen opaque materials and the window glass, all placed by world position.
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
Needs surfaces_maps/T_*.tga beside it, made by surfaces_maps.py from the scans listed in SOURCES.md. The look itself is in surfaces_code.py.
HOTEL_ONLY=Carpet,Marble remakes only those and leaves the textures. HOTEL_COUNT=1 with -AllowCommandletRendering instead of -nullrhi compiles them and logs their cost."""
import os, unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__)); MAPS = os.path.join(HERE, "surfaces_maps"); BASE = "/Game/Night/Hotel"
LIB, TOOLS, EDIT = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary
exec(open(os.path.join(HERE, "surfaces_code.py"), encoding="utf8").read())
ONLY = os.environ["HOTEL_ONLY"].split(",") if os.environ.get("HOTEL_ONLY") else None
LIB.make_directory(BASE); LINEAR = ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR; F = ue.CustomMaterialOutputType

def must(x, what):
    if not x: raise RuntimeError("Hotel surfaces: " + what)
    return x
def bring(name): # BC7, because all four channels carry something of their own
    path = BASE + "/T_" + name
    if ONLY and LIB.does_asset_exist(path): return LIB.load_asset(path)
    t = ue.AssetImportTask(); t.filename = os.path.join(MAPS, "T_" + name + ".tga"); must(os.path.exists(t.filename), "no " + t.filename); t.destination_path, t.destination_name = BASE, "T_" + name
    t.automated = t.replace_existing = t.save = True; TOOLS.import_asset_tasks([t]); a = must(LIB.load_asset(path), "import " + name)
    a.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); a.set_editor_property("srgb", False); LIB.save_loaded_asset(a); return a
MAP = {k: bring(k) for k in sorted({m for maps, code in S.values() for m in maps.split()})}
WEATHER = must(LIB.load_asset("/Game/Night/Surface/Weather"), "Weather")

def surface(name, maps, code):
    path = BASE + "/M_" + name; glass = name == "Pane"
    m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("M_" + name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m); m.set_editor_property("used_with_instanced_static_meshes", True); m.set_editor_property("used_with_nanite", not glass); m.set_editor_property("tangent_space_normal", False)
    if glass: # lit from the volume that all glass shares, which costs next to nothing per lamp; both sides, one quad
        m.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT); m.set_editor_property("two_sided", True); m.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_SURFACE)
    def node(cls, **props):
        n = EDIT.create_material_expression(m, cls, 0, 0)
        for k, v in props.items(): n.set_editor_property(k, v)
        return n
    vc = node(ue.MaterialExpressionVertexColor)
    src = dict(T=(vc, ""), A=(vc, "A"), P=(node(ue.MaterialExpressionWorldPosition), ""), N=(node(ue.MaterialExpressionVertexNormalWS), ""), V=(node(ue.MaterialExpressionCameraVectorWS), ""), Depth=(node(ue.MaterialExpressionPixelDepth), ""),
               Rain=(node(ue.MaterialExpressionCollectionParameter, collection=WEATHER, parameter_name="Rain"), ""), Time=(node(ue.MaterialExpressionTime), ""))
    for k in maps.split(): src[k] = (node(ue.MaterialExpressionTextureObject, texture=MAP[k], sampler_type=LINEAR), "")
    body = LIB_HLSL + HEAD_HLSL + START + code + END + "\n#undef HTL_HASH\n#undef HTL_LINE\n#undef HTL_GRID\n#undef HTL_STOREY\n#undef HTL_TQ\n#undef HTL_TX\n"
    c = node(ue.MaterialExpressionCustom, code=body, description="HOTEL " + name, output_type=F.CMOT_FLOAT3); pins = []; more = []
    for k in src: p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    for k, kind in (("Rough", 1), ("Metal", 1), ("Spec", 1), ("Emit", 3), ("Opac", 1), ("Nrm", 3)): o = ue.CustomOutput(); o.set_editor_property("output_name", k); o.set_editor_property("output_type", getattr(F, "CMOT_FLOAT%d" % kind)); more.append(o)
    c.set_editor_property("inputs", pins); c.set_editor_property("additional_outputs", more)
    for k, (s, o) in src.items(): must(EDIT.connect_material_expressions(s, o, c, k), name + " pin " + k)
    use = [("", "BASE_COLOR"), ("Rough", "ROUGHNESS"), ("Nrm", "NORMAL"), ("Spec", "SPECULAR")] + [("Metal", "METALLIC")] * ("Metal=" in code) + [("Emit", "EMISSIVE_COLOR")] * ("Emit=" in code) + [("Opac", "OPACITY")] * glass
    for o, k in use: must(EDIT.connect_material_property(c, o, getattr(ue.MaterialProperty, "MP_" + k)), name + " " + k)
    if os.environ.get("HOTEL_COUNT"):
        EDIT.recompile_material(m); s = EDIT.get_statistics(m); ue.log("HOTEL COST %s pixel %d vertex %d samples %d" % (name, s.num_pixel_shader_instructions, s.num_vertex_shader_instructions, s.num_pixel_texture_samples))
    LIB.save_loaded_asset(m); ue.log("HOTEL SURFACE " + name)

for name, (maps, code) in S.items():
    if not ONLY or name in ONLY: surface(name, maps, code)
ue.log("HOTEL SURFACES COMPLETE")
