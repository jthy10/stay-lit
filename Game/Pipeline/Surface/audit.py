"""Reads every material and its maps and prints what light will find there. Changes nothing.
UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi      AUDIT_FFMPEG=<ffmpeg.exe> to measure the maps as well
Lines begin with AUDIT and are split by |.  M: material   I: instance   T: texture, with the 2nd, 50th and 98th percentile of each channel (0..255)."""
import os, re, subprocess, tempfile, unreal as ue
LIB, EDIT, MP = ue.EditorAssetLibrary, ue.MaterialEditingLibrary, ue.MaterialProperty
FF = os.environ.get("AUDIT_FFMPEG", r"C:\StayLitTest\tools\ffmpeg.exe"); OUT = tempfile.mkdtemp(prefix="audit_"); seen = {}
def say(*a): ue.log("AUDIT|" + "|".join(str(x) for x in a))
def short(o): return o.get_path_name().split(".")[0].replace("/Game/Night/", "") if o else "-"
def short_path(p): return p.split(".")[0].replace("/Game/Night/", "")
def enum(v): return str(v).split(".")[-1].split(":")[0].rstrip(">").strip()
def what(m, name):
    """constant value, or the kind of node that feeds the property; SURFACE when the shared layer does"""
    try: n = EDIT.get_material_property_input_node(m, getattr(MP, "MP_" + name))
    except Exception: return "?"
    if n is None: return "-"
    if isinstance(n, ue.MaterialExpressionConstant): return "%.3f" % n.get_editor_property("r")
    if isinstance(n, ue.MaterialExpressionScalarParameter): return "%s=%.3f" % (n.get_editor_property("parameter_name"), n.get_editor_property("default_value"))
    if isinstance(n, ue.MaterialExpressionConstant3Vector): c = n.get_editor_property("constant"); return "%.3f %.3f %.3f" % (c.r, c.g, c.b)
    if isinstance(n, ue.MaterialExpressionCustom): return "code " + (str(n.get_editor_property("description")).replace("|", " ") or "?")
    return type(n).__name__.replace("MaterialExpression", "")
def measure(t):
    f = os.path.join(OUT, "t%d.png" % len(seen)); k = ue.AssetExportTask(); k.object = t; k.filename = f; k.automated = True; k.prompt = False; k.replace_identical = True; k.exporter = ue.TextureExporterPNG()
    if not ue.Exporter.run_asset_export_task(k) or not os.path.exists(f): return "no picture"
    p = subprocess.run([FF, "-v", "error", "-i", f, "-vf", "scale=128:128:flags=area", "-f", "rawvideo", "-pix_fmt", "rgba", "-"], capture_output=True); os.remove(f); d = p.stdout
    if len(d) != 128 * 128 * 4: return "ffmpeg failed"
    return " ".join("%s%d/%d/%d" % (c, s[327], s[8192], s[16056]) for c, s in ((c, sorted(d[i::4])) for i, c in enumerate("RGBA")))
def picture(t):
    if t is None or short(t) in seen: return
    seen[short(t)] = 1
    try: size = "%dx%d" % (t.blueprint_get_size_x(), t.blueprint_get_size_y())
    except Exception: size = "?"
    g = lambda k: enum(t.get_editor_property(k))
    say("T", short(t), size, g("compression_settings"), "srgb" if t.get_editor_property("srgb") else "linear", g("lod_group"), measure(t) if isinstance(t, ue.Texture2D) and os.path.exists(FF) else "-")
good = bad = 0; MAPS = os.environ.get("AUDIT_MAPS", "") # 1: only the maps, no materials; or a list of folders: Town,Render
for path in sorted(LIB.list_assets("/Game/Night", True)):
    name = path.split("/")[-1].split(".")[0]
    if MAPS or not re.match(r"MI?_", name): continue
    try:
        m = LIB.load_asset(path)
        if isinstance(m, ue.Material):
            tx = list(EDIT.get_used_textures(m)) if hasattr(EDIT, "get_used_textures") else []
            say("M", short(m), enum(m.get_editor_property("blend_mode")), enum(m.get_editor_property("shading_model")), enum(m.get_editor_property("material_domain")), "tangent" if m.get_editor_property("tangent_space_normal") else "world",
                *["%s:%s" % (k, what(m, k)) for k in ("BASE_COLOR", "ROUGHNESS", "METALLIC", "SPECULAR", "NORMAL", "AMBIENT_OCCLUSION")], " ".join(short(t) for t in tx))
            for t in tx: picture(t)
        elif isinstance(m, ue.MaterialInstanceConstant):
            par = m.get_editor_property("parent"); tx = [(str(n), EDIT.get_material_instance_texture_parameter_value(m, n)) for n in EDIT.get_texture_parameter_names(m)]
            sc = ["%s=%.3f" % (n, EDIT.get_material_instance_scalar_parameter_value(m, n)) for n in EDIT.get_scalar_parameter_names(m)]
            say("I", short(m), short(par), " ".join(sc), " ".join("%s:%s" % (n, short(t)) for n, t in tx))
            for n, t in tx: picture(t)
        good += 1
    except Exception as e: bad += 1; say("E", name, str(e).replace("\n", " ")[:160])
# The call above gives nothing for most materials without a picture device, so the maps are also taken straight from their folders.
for path in sorted(LIB.list_assets("/Game/Night", True)):
    name = path.split("/")[-1].split(".")[0]
    if not name.startswith("T_") or short_path(path) in seen or (MAPS not in ("", "1") and short_path(path).split("/")[0] not in MAPS.split(",")): continue
    try: t = LIB.load_asset(path); picture(t) if isinstance(t, ue.Texture2D) else None; good += 1
    except Exception as e: bad += 1; say("E", name, str(e).replace("\n", " ")[:160])
ue.log("AUDIT COMPLETE %d %d" % (good, bad))
