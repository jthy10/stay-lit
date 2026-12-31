"""Bring in the sheets of bullet marks and author the two decals that draw them.

Run make-marks.cjs first, then from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
Needs no window and answers no questions; it can be run again. Look for MARKS DONE in the log.
Every number below is set for each mark by GunFX.cpp. Without these files the game falls back to M_HoleDecal.
"""
import os
import unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__))
BASE = "/Game/Night/Guns/FX"
LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty

def must(x, what):
    if not x: raise RuntimeError(what)
    return x
for name in ("T_MarkShape", "T_MarkRelief"):
    t = ue.AssetImportTask(); t.filename = os.path.join(HERE, "Maps", name + ".tga"); t.destination_path, t.destination_name = BASE, name
    t.automated = t.replace_existing = t.save = True; TOOLS.import_asset_tasks([t]); t = must(LIB.load_asset(BASE + "/" + name), "import " + name)
    t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", False); LIB.save_loaded_asset(t)

def node(m, cls, **props):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def custom(m, code, kind, **src):
    n = node(m, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in src: p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins)
    for k, (s, o) in src.items(): must(EDIT.connect_material_expressions(s, o, n, k), "pin " + k)
    return (n, "")
def scalar(m, n, v): return (node(m, ue.MaterialExpressionScalarParameter, parameter_name=n, default_value=v), "")
def vector(m, n, v): return (node(m, ue.MaterialExpressionVectorParameter, parameter_name=n, default_value=ue.LinearColor(*v)), "")
def sheet(m, n, t): return (node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name=n, texture=must(LIB.load_asset(BASE + "/" + t), t), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
def prop(m, src, name): must(EDIT.connect_material_property(src[0], src[1], getattr(MP, "MP_" + name)), m.get_name() + " " + name)

READ = "float2 o=float2(fmod(C,8),floor(C/8+.001));return Texture2DSample(T,TSampler,(saturate(UV)*.984+.008+o)*.125);"
# Thrown dust first, soot over it, the broken part over that, the hole on top. XYZ colour, W how much of the wall is covered.
MIX = """float t=R.b;float so=saturate(S.b*Soot),b=S.g,d=saturate(S.a*Spread),h=saturate(S.r*Hole);float4 c=0;
c=lerp(c,float4(Dust*(.55+.9*t),1),d);c=lerp(c,float4(.006,.0055,.005,1),so);c=lerp(c,float4(Bare*(.45+1.1*t)*(1-.45*so),1),b);c=lerp(c,float4(.004,.004,.004,1),h);
return float4(c.rgb/max(c.a,.002),c.a);"""
# A face that turns away from the mark would smear it, so there it goes. How far a face is turned follows from how fast
# the sheet runs over it compared with the ground it covers; Side is the width of the mark in cm.
TURN = """float3 a=ddx(P),b=ddy(P);float2 u=ddx(UV),v=ddy(UV);float ground=length(cross(a,b));float facing=saturate(abs(u.x*v.y-u.y*v.x)*Side*Side/max(ground,1e-7));
return M.a*Fade*lerp(1,smoothstep(.22,.48,facing),Guard);"""
def mark(name, hot):
    path = BASE + "/" + name; m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(must(m, name)); m.set_editor_property("material_domain", ue.MaterialDomain.MD_DEFERRED_DECAL); m.set_editor_property("blend_mode", ue.BlendMode.BLEND_TRANSLUCENT)
    uv = (node(m, ue.MaterialExpressionTextureCoordinate), ""); cell = scalar(m, "Cell", 4)
    s, r = custom(m, READ, 4, UV=uv, C=cell, T=sheet(m, "Shape", "T_MarkShape")), custom(m, READ, 4, UV=uv, C=cell, T=sheet(m, "Relief", "T_MarkRelief"))
    soot, hole = scalar(m, "Soot", .9), scalar(m, "Hole", 1)
    c = custom(m, MIX, 4, S=s, R=r, Soot=soot, Hole=hole, Spread=scalar(m, "Spread", .8), Bare=vector(m, "Bare", (.46, .43, .38, 1)), Dust=vector(m, "Dust", (.40, .38, .34, 1)))
    prop(m, custom(m, "return M.rgb;", 3, M=c), "BASE_COLOR")
    prop(m, custom(m, "return lerp(.96,Rough+.25*(R.b-.5)*Rough,S.g*(1-saturate(S.r*Hole)));", 1, S=s, R=r, Rough=scalar(m, "Rough", .94), Hole=hole), "ROUGHNESS")
    prop(m, custom(m, "return Metal*S.g*(1-saturate(S.r*Hole))/max(M.a,.05);", 1, S=s, M=c, Metal=scalar(m, "Metal", 0), Hole=hole), "METALLIC")
    prop(m, custom(m, "float2 n=(R.rg*255-128)/127;return normalize(float3(n*2,1));", 3, R=r), "NORMAL")
    where = node(m, ue.MaterialExpressionWorldPosition); where.set_editor_property("world_position_shader_offset", ue.WorldPositionIncludedOffsets.WPT_CAMERA_RELATIVE)
    prop(m, custom(m, TURN, 1, UV=uv, P=(where, ""), M=c, Fade=scalar(m, "Fade", 1), Side=scalar(m, "Side", 20), Guard=scalar(m, "Guard", 1)), "OPACITY")
    # Fresh from the ray gun: white, then orange, then a dull red at the last. The cold marks do without this, as it costs a second pass.
    if hot: prop(m, custom(m, "float h=saturate(R.a*H);return (float3(5,1.3,.22)*h*h+pow(h,6)*float3(3,3,3))*4*saturate(H*4);", 3, R=r, H=scalar(m, "Heat", 1)), "EMISSIVE_COLOR")
    EDIT.layout_material_expressions(m); must(LIB.save_loaded_asset(m), "save " + name); ue.log("MARKS material " + name)
mark("M_Mark", False); mark("M_MarkHot", True)
ue.log("MARKS DONE")
