"""Import the infected, gun sounds and effect textures, then build their materials.
Run with STAYLIT_ASSETS=<folder holding tex, fbx, fx and snd>:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file>
"""
import glob, os
import unreal as ue
SRC = os.environ["STAYLIT_ASSETS"]
LIB, TOOLS, EDIT = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary
MP = ue.MaterialProperty
def bring(files, base, options=None, factory=None):
    tasks = []
    for f in files:
        name = os.path.splitext(os.path.basename(f))[0]
        if LIB.does_asset_exist(base + "/" + name): continue
        t = ue.AssetImportTask(); t.filename = os.path.abspath(f); t.destination_path = base; t.destination_name = name
        t.automated = True; t.save = True; t.replace_existing = True
        if options: t.options = options
        if factory: t.factory = factory
        tasks.append(t)
    if tasks: TOOLS.import_asset_tasks(tasks)
    return [os.path.splitext(os.path.basename(f))[0] for f in files]
def must(x, what):
    if not x: raise RuntimeError(what)
    return x
for name in bring(sorted(glob.glob(SRC + "/snd/*.wav")), "/Game/Night/Guns/Audio"):
    must(isinstance(LIB.load_asset("/Game/Night/Guns/Audio/" + name), ue.SoundWave), name)
for folder, base in (("/tex", "/Game/Night/Infected/Textures"), ("/fx", "/Game/Night/Guns/FX")):
    for name in bring(sorted(glob.glob(SRC + folder + "/*.tga")), base):
        t = must(LIB.load_asset(base + "/" + name), name)
        if name.endswith("_N"):
            t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb", False)
        elif folder == "/fx":
            t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", False)
        elif not name.endswith("opacity_D"):
            t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7)
        LIB.save_loaded_asset(t)
opt = ue.FbxImportUI(); opt.import_mesh = True; opt.import_as_skeletal = True; opt.mesh_type_to_import = ue.FBXImportType.FBXIT_SKELETAL_MESH
opt.import_materials = False; opt.import_textures = False; opt.import_animations = False; opt.create_physics_asset = True
opt.skeletal_mesh_import_data.set_editor_property("normal_import_method", ue.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
bring(sorted(glob.glob(SRC + "/fbx/*.fbx")), "/Game/Night/Infected", opt)

def material(path, **props):
    base, name = path.rsplit("/", 1)
    m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, base, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    for k, v in props.items(): m.set_editor_property(k, v)
    return m
def node(m, cls, **props):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def scalar(m, n, v): return node(m, ue.MaterialExpressionScalarParameter, parameter_name=n, default_value=v)
def vector(m, n, v): return node(m, ue.MaterialExpressionVectorParameter, parameter_name=n, default_value=ue.LinearColor(*v))
def texobj(m, n, path, kind=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR): return node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name=n, texture=must(LIB.load_asset(path), path), sampler_type=kind)
def custom(m, code, sources, out, kind=3):
    n = node(m, ue.MaterialExpressionCustom, code=code, output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in sources:
        p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins)
    for k, (s, o) in sources.items(): must(EDIT.connect_material_expressions(s, o, n, k), "pin " + k)
    if out: must(EDIT.connect_material_property(n, "", out), "output")
    return n
def finish(m):
    EDIT.layout_material_expressions(m); EDIT.recompile_material(m) if os.environ.get("STAYLIT_RECOMPILE") else None; LIB.save_loaded_asset(m); ue.log("STAYLIT material " + m.get_name())
FX = "/Game/Night/Guns/FX/"
NOISE = FX + "T_Noise"
# --- infected: decayed textures, per-body blood, fresh bullet wounds in the reference pose
BLOOD = """
float3 p=P*.01;float2 s=float2(frac(Seed*.37),frac(Seed*.71));
float a=Texture2DSample(Noise,NoiseSampler,p.xz*.55+s).r,b=Texture2DSample(Noise,NoiseSampler,p.yz*.62+s.yx).g,c=Texture2DSample(Noise,NoiseSampler,p.xz*2.3+s.yx).b;
float z=p.z,front=saturate(Face*3+.55),mouth=exp(-pow((z-1.48)*5.5,2))*front,chest=exp(-pow((z-1.18)*3.2,2))*front,arms=saturate(abs(Side)*2.2-.75);
float want=Gore*(.30+.52*mouth*frac(Seed*3.1+.45)+.34*chest*frac(Seed*5.7)+.30*arms*frac(Seed*2.3));
float n=(a*.55+b*.45)*.8+c*.2;float blood=smoothstep(1-want-.02,1-want+.09,n);
float tear=smoothstep(.0,.05,n-(1-want*.62));float hole=0;
float4 W[6]={W0,W1,W2,W3,W4,W5};
for(int i=0;i<6;i++){float r=W[i].w;if(r>0){float3 q=P-W[i].xyz;float d=length(q)*(1+(c-.5)*.9);float drip=length(q.xy)*(1.2+(b-.5));hole=max(hole,1-smoothstep(r*.32,r*.5,d));blood=max(blood,(1-smoothstep(r*1.4,r*3.6,d))*.96);blood=max(blood,(1-smoothstep(r*.5,r*1.1,drip))*step(q.z,0)*(1-smoothstep(r*3,r*9,-q.z)));}}
return float4(saturate(blood),saturate(tear*(1-arms*.5)),hole,c);"""
def infected(path, masked):
    m = material(path, blend_mode=ue.BlendMode.BLEND_MASKED if masked else ue.BlendMode.BLEND_OPAQUE, two_sided=masked, used_with_skeletal_mesh=True)
    any_tex = sorted(glob.glob(SRC + "/tex/*_body_D.tga"))[0]; stem = os.path.splitext(os.path.basename(any_tex))[0]
    col = node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Color", texture=LIB.load_asset("/Game/Night/Infected/Textures/" + stem))
    if masked:
        tint = custom(m, "return C*.7;", {"C": (col, "RGB")}, MP.MP_BASE_COLOR); must(EDIT.connect_material_property(col, "A", MP.MP_OPACITY_MASK), "mask")
        custom(m, "return .72;", {"C": (col, "RGB")}, MP.MP_ROUGHNESS, 1); finish(m); return
    nor = node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Normal", texture=LIB.load_asset("/Game/Night/Infected/Textures/" + stem[:-1] + "N"), sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    pre = node(m, ue.MaterialExpressionPreSkinnedPosition); via = node(m, ue.MaterialExpressionVertexInterpolator); must(EDIT.connect_material_expressions(pre, "", via, ""), "interp")
    pn = node(m, ue.MaterialExpressionPreSkinnedNormal); vn = node(m, ue.MaterialExpressionVertexInterpolator); must(EDIT.connect_material_expressions(pn, "", vn, ""), "interp n")
    fw, rt = vector(m, "Forward", (1, 0, 0, 0)), vector(m, "Right", (0, 1, 0, 0))
    face = custom(m, "return dot(N,F.xyz);", {"N": (vn, ""), "F": (fw, "")}, None, 1); side = custom(m, "return dot(P,R.xyz)*.02;", {"P": (via, ""), "R": (rt, "")}, None, 1)
    src = {"P": (via, ""), "Face": (face, ""), "Side": (side, ""), "Seed": (scalar(m, "Seed", 0), ""), "Gore": (scalar(m, "Gore", .8), ""), "Noise": (texobj(m, "NoiseMap", NOISE), "")}
    for i in range(6): src["W%d" % i] = (vector(m, "Wound%d" % i, (0, 0, 0, 0)), "RGBA")
    mask = custom(m, BLOOD, src, None, 4)
    skin, cloth, flesh = (col, "A"), vector(m, "Cloth", (1, 1, 1, 1)), vector(m, "Flesh", (1, 1, 1, 1))
    custom(m, """float3 b=C*lerp(T.rgb,F.rgb,S);float3 wet=lerp(float3(.105,.009,.006),float3(.028,.004,.003),M.a);float3 meat=lerp(float3(.17,.022,.016),float3(.06,.008,.007),smoothstep(.3,.7,M.a));
b=lerp(b,wet,M.r*.93);b=lerp(b,meat,M.g);return lerp(b,float3(.009,.002,.002),M.b);""", {"C": (col, "RGB"), "S": skin, "T": (cloth, ""), "F": (flesh, ""), "M": (mask, "")}, MP.MP_BASE_COLOR)
    custom(m, "float r=lerp(.86,.52,S);r=lerp(r,.24+.25*M.a,M.r*.85);return lerp(r,.3,max(M.g,M.b));", {"S": skin, "M": (mask, "")}, MP.MP_ROUGHNESS, 1)
    custom(m, "return lerp(.28,.5,saturate(S+M.r));", {"S": skin, "M": (mask, "")}, MP.MP_SPECULAR, 1)
    custom(m, "return normalize(float3(N.xy*(1+M.g*1.3)+(M.a-.5)*(M.g*.9+M.r*.16),N.z));", {"N": (nor, "RGB"), "M": (mask, "")}, MP.MP_NORMAL)
    finish(m)
infected("/Game/Night/Infected/M_Infected", False); infected("/Game/Night/Infected/M_InfectedHair", True)
# --- particles are quads built in GunFX.cpp: colour in vertex colour, UV1 = (age 0-1, seed)
def particle(path, additive):
    m = material(path, blend_mode=ue.BlendMode.BLEND_ADDITIVE if additive else ue.BlendMode.BLEND_TRANSLUCENT, two_sided=True)
    m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_UNLIT if additive else ue.MaterialShadingModel.MSM_DEFAULT_LIT)
    if not additive: m.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    v = node(m, ue.MaterialExpressionVertexColor); uv = node(m, ue.MaterialExpressionTextureCoordinate); age = node(m, ue.MaterialExpressionTextureCoordinate, coordinate_index=1); n = texobj(m, "NoiseMap", NOISE)
    return m, v, uv, age, n
m, v, uv, age, n = particle(FX + "M_Smoke", False)
must(EDIT.connect_material_property(v, "", MP.MP_BASE_COLOR), "smoke")
soft = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=22.0)
puff = custom(m, """float2 q=UV*2-1;float r=length(q);float2 o=float2(A.y*7.13,A.y*3.71);float w=Texture2DSample(Noise,NoiseSampler,UV*.42+o+A.x*.09).r;
float d=Texture2DSample(Noise,NoiseSampler,UV*.66+o.yx+(w-.5)*.22-A.x*.06).g;float body=saturate(1-r*(1+.5*(w-.35)));return saturate(smoothstep(A.x*.62,A.x*.62+.55,body*(.45+d))*V)*smoothstep(1,.82,r);""", {"UV": (uv, ""), "A": (age, ""), "V": (v, "A"), "Noise": (n, "")}, None, 1)
must(EDIT.connect_material_expressions(puff, "", soft, "Opacity") or EDIT.connect_material_expressions(puff, "", soft, "InOpacity"), "fade"); must(EDIT.connect_material_property(soft, "", MP.MP_OPACITY), "opacity"); finish(m)
m, v, uv, age, n = particle(FX + "M_Flash", True)
rgb, alpha = (v, ""), (v, "A")
custom(m, """float2 q=UV*2-1;float r=length(q);float a=atan2(q.y,q.x);float w=Texture2DSample(Noise,NoiseSampler,float2(a*.318+A.y,A.y*5+r*.25)).r,t=Texture2DSample(Noise,NoiseSampler,UV*.8+A.y*3).b;
float spike=pow(saturate(.5+.5*cos(a*5+A.y*40)),5)*.75+.38*w;float f=saturate(1-r/(.2+.8*spike));float core=exp(-r*r*26);
return V*(pow(f,1.7)*(.45+t)*9+core*float3(1,.86,.62)*46)*K*smoothstep(1,.8,r);""", {"UV": (uv, ""), "A": (age, ""), "V": rgb, "K": alpha, "Noise": (n, "")}, MP.MP_EMISSIVE_COLOR); finish(m)
m, v, uv, age, n = particle(FX + "M_Spark", True)
custom(m, "float2 q=UV*2-1;return V*K*exp(-q.y*q.y*5)*saturate(1-abs(q.x))*smoothstep(1,.7,abs(q.y))*30;", {"UV": (uv, ""), "V": (v, ""), "K": (v, "A")}, MP.MP_EMISSIVE_COLOR); finish(m)
m, v, uv, age, n = particle(FX + "M_Drop", False)
must(EDIT.connect_material_property(v, "", MP.MP_BASE_COLOR), "drop")
custom(m, "float2 q=UV*2-1;return K*smoothstep(1,.55,length(q));", {"UV": (uv, ""), "K": (v, "A")}, MP.MP_OPACITY, 1); finish(m)
# --- decals: Cell picks one of four shapes, Fade removes it
def decal(path, tex, colour, rough, opacity, bump):
    m = material(path, material_domain=ue.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=ue.BlendMode.BLEND_TRANSLUCENT)
    uv = node(m, ue.MaterialExpressionTextureCoordinate); t = texobj(m, "Shape", tex); cell, fade, tone = scalar(m, "Cell", 0), scalar(m, "Fade", 1), vector(m, "Tone", (1, 1, 1, 1))
    s = custom(m, "float2 o=float2(fmod(C,2),floor(C*.5))*.5;return Texture2DSample(T,TSampler,saturate(UV)*.496+.002+o);", {"UV": (uv, ""), "T": (t, ""), "C": (cell, "")}, None, 4)
    nrm = custom(m, "float2 o=float2(fmod(C,2),floor(C*.5))*.5,u=saturate(UV)*.496+.002+o;float e=.0028;float h=%s;float x=%s,y=%s;return normalize(float3((h-x)*%s,(h-y)*%s,1));" % (bump[0] % "u", bump[0] % "u+float2(e,0)", bump[0] % "u+float2(0,e)", bump[1], bump[1]), {"UV": (uv, ""), "T": (t, ""), "C": (cell, "")}, MP.MP_NORMAL)
    custom(m, colour, {"S": (s, ""), "T": (tone, "")}, MP.MP_BASE_COLOR); custom(m, rough, {"S": (s, "")}, MP.MP_ROUGHNESS, 1); custom(m, opacity, {"S": (s, ""), "F": (fade, "")}, MP.MP_OPACITY, 1); finish(m)
decal(FX + "M_BloodDecal", FX + "T_Blood", "return lerp(float3(.075,.006,.004),float3(.022,.003,.002),saturate(S.g*1.2+S.b*.4))*T.rgb;", "return lerp(.38,.13,saturate(S.g*1.6));", "return saturate(S.r*1.05-(1-F)*1.05)*.95;", ("Texture2DSample(T,TSampler,%s).g", "3.5"))
decal(FX + "M_HoleDecal", FX + "T_Hole", "return lerp(T.rgb*(.55+.6*S.b),float3(.006,.006,.006),saturate(S.r+.35*(1-S.b)));", "return .92;", "return S.a*F;", ("(Texture2DSample(T,TSampler,%s).r*-1.3-Texture2DSample(T,TSampler,u).g*.0)", "2.6"))
m = material(FX + "M_Casing"); hull = scalar(m, "Hull", 0)
z = node(m, ue.MaterialExpressionLocalPosition)
custom(m, "return lerp(float3(.78,.52,.21),float3(.34,.018,.012),H*step(-18,P.z));", {"P": (z, ""), "H": (hull, "")}, MP.MP_BASE_COLOR); custom(m, "return 1-H*step(-18,P.z);", {"P": (z, ""), "H": (hull, "")}, MP.MP_METALLIC, 1); custom(m, "return .27+.2*H;", {"H": (hull, "")}, MP.MP_ROUGHNESS, 1); finish(m)
SKEL = ue.get_editor_subsystem(ue.SkeletalMeshEditorSubsystem)
for f in sorted(glob.glob(SRC + "/fbx/*.fbx")):
    n = os.path.splitext(os.path.basename(f))[0]; mesh = must(LIB.load_asset("/Game/Night/Infected/" + n), n)
    if not mesh.get_editor_property("physics_asset"):
        must(SKEL.create_physics_asset(mesh, True), "physics " + n); ue.EditorAssetLibrary.save_directory("/Game/Night/Infected", only_if_is_dirty=True)
    slots = []
    for s in mesh.get_editor_property("materials"):
        slots.append(str(s.get_editor_property("material_slot_name")))
    ue.log("STAYLIT infected %s slots %s physics %s bounds %s" % (n, slots, mesh.get_editor_property("physics_asset"), mesh.get_bounds().box_extent))
ue.log("STAYLIT import complete")
