"""Everything that breaking things needs from the editor: the two materials, the sheet of holes, the pieces, the sounds. Can be run again.
The .glb files of bits.py are looked for in the folder models beside this file (or in STAYLIT_BREAK).
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi        BREAK DONE in the log says that all of it went well
M_Blast (Night/Bodycam) lights the pictures of Ward/Blast.bin, M_Hole (Night/Marks) is the decal for holes; BlastFX.inl sets all their numbers."""
import glob, os, unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__)); SRC = os.environ.get("STAYLIT_BREAK", os.path.join(os.path.dirname(os.path.abspath(__file__)), "models")); LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty
def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(file, base, name, save=True):
    t = ue.AssetImportTask(); t.filename = file; t.destination_path, t.destination_name = base, name; t.automated = t.replace_existing = True; t.save = save; TOOLS.import_asset_tasks([t]); return [LIB.load_asset(p) for p in t.imported_object_paths]
def begin(base, name, **props):
    path = base + "/" + name; m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, base, ue.Material, ue.MaterialFactoryNew()); EDIT.delete_all_material_expressions(must(m, name))
    for k, v in props.items(): m.set_editor_property(k, v)
    return m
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
def prop(m, src, name): must(EDIT.connect_material_property(src[0], src[1], getattr(MP, "MP_" + name)), m.get_name() + " " + name)
def close(m): EDIT.recompile_material(m); must(LIB.save_loaded_asset(m), "save"); ue.log("BREAK material " + m.get_name())
# ---- holes
FX = "/Game/Night/Marks"; LIB.make_directory(FX); t = must(bring(HERE + "/Maps/T_Hole.tga", FX, "T_Hole")[0], "T_Hole"); t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", False); LIB.save_loaded_asset(t)
# P and Cam arrive in a Custom node as plain float3 (the engine puts the exact ones beside them as LWCP and LWCCam); on maps of 250 m that is exact to a hundredth of a millimetre.
# Down into the hole along the line of sight: first the slope of the lip, step by step, then what lies behind it at its true size: laths, stuffing, or nothing.
HOLE = """struct FH {Texture2D T;SamplerState S;float C;float2 dx,dy;float4 at(float2 q){float2 o=float2(fmod(C,4),floor(C*.25+.001));return T.SampleGrad(S,(clamp(q,.006,.994)+o)*.25,dx,dy);}} h;
h.T=T;h.S=TSampler;h.C=floor(Cell+.5);float3 V=normalize(Cam-P),rel=P-Mid.xyz;float2 q=float2(dot(rel,AU.xyz),dot(rel,AV.xyz))/Side+.5;h.dx=ddx(q)*.25;h.dy=ddy(q)*.25;
float2 s=-float2(dot(V,AU.xyz),dot(V,AV.xyz))/max(dot(V,AN.xyz),.25)/Side;int kind=h.C<8?0:h.C<12?1:2;float th=kind==0?1.7:kind==1?1.2:.9;float3 rim=kind==0?float3(.60,.56,.48):kind==1?float3(.46,.31,.17):float3(.24,.22,.19);
float4 top=h.at(q);float3 c=0;N=AN.xyz;bool hit=false;
[loop]for(int k=0;k<6;k++){float d=th*k/5.;float2 p=q+s*d;float4 t=h.at(p);float deep=t.r>=.499?(1-t.r)*2*th:99;if(d>=deep-th*.12){float e=.006;float gu=h.at(p+float2(e,0)).r-h.at(p-float2(e,0)).r,gv=h.at(p+float2(0,e)).r-h.at(p-float2(0,e)).r;
 N=normalize(AN.xyz-(AU.xyz*gu+AV.xyz*gv)*5);c=rim*t.g*(1-.55*d/th);hit=true;break;}}
if(!hit){float2 p=q+s*th,cm=(p-.5)*Side;float row=floor(cm.x/4.3),a=cm.x/4.3-row;float g=h.at(frac(float2(p.x*Side/30,p.y*Side/90+row*.37))*.9+.05).b;
 if(kind==0){float far=length(cm)+2.5*sin(row*7.3)+3*(g-.5);bool lath=a<.79&&!(far<Side*.155&&Side>34);c=lath?float3(.27,.18,.10)*(.55+.8*g)*(1-.55*smoothstep(.62,.79,a)-.3*smoothstep(.1,0,a))*.5:.007;}
 else if(kind==1)c=.006;else c=float3(.50,.40,.22)*(.35+.7*h.at(p*.7+.1).b)*.45;}
float3 A=ddx(rel),B=ddy(rel);float2 u=ddx(q),v=ddy(q);float facing=saturate(abs(u.x*v.y-u.y*v.x)*Side*Side/max(length(cross(A,B)),1e-7));
float edge=max(abs(q.x-.5),abs(q.y-.5))<.5?1:0;Rest=top.a*edge*smoothstep(.22,.48,facing);return c;"""
m = begin(FX, "M_Hole", material_domain=ue.MaterialDomain.MD_DEFERRED_DECAL, blend_mode=ue.BlendMode.BLEND_TRANSLUCENT, tangent_space_normal=False)
sheet = (node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name="Sheet", texture=t, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
where = (node(m, ue.MaterialExpressionWorldPosition), ""); eye = (node(m, ue.MaterialExpressionCameraPositionWS), "")
n, _ = custom(m, HOLE, 3, T=sheet, P=where, Cam=eye, Cell=scalar(m, "Cell", 0), Side=scalar(m, "Side", 20), Deep=scalar(m, "Deep", 4), AU=vector(m, "AxisU", (0, 0, 1, 0)), AV=vector(m, "AxisV", (0, 1, 0, 0)), AN=vector(m, "AxisN", (1, 0, 0, 0)), Mid=vector(m, "Mid", (0, 0, 0, 0)))
outs = []
for name, kind in (("N", 3), ("Rest", 1)): o = ue.CustomOutput(); o.set_editor_property("output_name", name); o.set_editor_property("output_type", getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT%d" % kind)); outs.append(o)
n.set_editor_property("additional_outputs", outs); EDIT.connect_material_property(n, "", MP.MP_BASE_COLOR); names = [str(k) for k in EDIT.get_material_expression_output_names(n)] if hasattr(EDIT, "get_material_expression_output_names") else []; ue.log("BREAK outputs %s" % names)
must(EDIT.connect_material_property(n, names[0] if names else "return", MP.MP_BASE_COLOR), "colour"); prop(m, (n, "N"), "NORMAL"); prop(m, (n, "Rest"), "OPACITY"); prop(m, (node(m, ue.MaterialExpressionConstant, r=.92), ""), "ROUGHNESS"); prop(m, (node(m, ue.MaterialExpressionConstant, r=0.), ""), "METALLIC"); close(m)
# ---- the explosion
cam = "/Game/Night/Bodycam"; m = begin(cam, "M_Blast", blend_mode=ue.BlendMode.BLEND_TRANSLUCENT, shading_model=ue.MaterialShadingModel.MSM_DEFAULT_LIT, two_sided=True, translucency_lighting_mode=ue.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
sheet = (node(m, ue.MaterialExpressionTextureObjectParameter, parameter_name="Sheet", texture=t, sampler_type=ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
READ = """float2 g=float2(1/Across,1/Rows);float2 u=float2(lerp(UV.x,1-UV.x,Flip),UV.y);u=clamp(u,.004,.996);float a=floor(F+.0001),k=saturate(F-a),n=min(a+1,Across*Rows-1);float2 dx=ddx(u)*g,dy=ddy(u)*g;
float4 x=T.SampleGrad(TSampler,(u+float2(fmod(a,Across),floor(a/Across)))*g,dx,dy),y=T.SampleGrad(TSampler,(u+float2(fmod(n,Across),floor(n/Across)))*g,dx,dy);float4 r=lerp(x,y,k);r.b=lerp(r.b,1-r.b,Flip);return r;"""
r = custom(m, READ, 4, UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), T=sheet, F=scalar(m, "Frame", 0), Across=scalar(m, "Across", 8), Rows=scalar(m, "Rows", 8), Flip=scalar(m, "Flip", 0)); fade = scalar(m, "Fade", 1)
# From a dull red through orange to nearly white, as in ball.py
prop(m, custom(m, """float e=R.r;float3 c=lerp(0,float3(.10,.006,.0005),saturate(e/.10));c=lerp(c,float3(.55,.075,.004),saturate((e-.10)/.18));c=lerp(c,float3(1,.28,.03),saturate((e-.28)/.22));c=lerp(c,float3(1,.55,.16),saturate((e-.50)/.20));c=lerp(c,float3(1,.82,.50),saturate((e-.70)/.18));c=lerp(c,float3(1,.95,.85),saturate((e-.88)/.12));
return c*e*e*Most*Bright*Fade;""", 3, R=r, Most=scalar(m, "Most", 36), Bright=scalar(m, "Bright", 1), Fade=fade), "EMISSIVE_COLOR")
prop(m, custom(m, "return float3(.042,.038,.035)*(.25+.55*R.g+.35*R.b);", 3, R=r), "BASE_COLOR")
soft = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=70.0); a = custom(m, "return saturate(R.a*Fade);", 1, R=r, Fade=fade); must(EDIT.connect_material_expressions(a[0], "", soft, "Opacity") or EDIT.connect_material_expressions(a[0], "", soft, "InOpacity"), "soft"); prop(m, (soft, ""), "OPACITY"); close(m)
# ---- pieces
BASE = "/Game/Night/Props"; TMP = BASE + "/IncomingBreak"; done = 0
for f in sorted(glob.glob(SRC + "/*.glb")) if SRC else []:
    name = os.path.basename(f)[:-4]; mesh = [o for o in bring(f, TMP, name, False) if isinstance(o, ue.StaticMesh)]; must(len(mesh) == 1, name); mesh = mesh[0]
    for i, s in enumerate(mesh.get_editor_property("static_materials")):
        slot = str(s.get_editor_property("imported_material_slot_name")); slot = slot if slot not in ("None", "") else s.get_editor_property("material_interface").get_name(); mesh.set_material(i, must(LIB.load_asset(BASE + ("/M_Own_" + slot if name.startswith("own_") else "/MI_Barrel_01")), slot))
    b = mesh.get_editor_property("body_setup")
    if b: b.set_editor_property("collision_trace_flag", ue.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    path = "%s/P_%s" % (BASE, name.replace("own_", ""))
    if LIB.does_asset_exist(path): LIB.delete_asset(path)
    must(LIB.rename_loaded_asset(mesh, path), "rename " + name); LIB.save_loaded_asset(mesh, False); bb = mesh.get_bounding_box(); done += 1; ue.log("BREAK piece %s %.1f %.1f %.1f" % (name, bb.max.x - bb.min.x, bb.max.y - bb.min.y, bb.max.z - bb.min.z))
if LIB.does_directory_exist(TMP): LIB.delete_directory(TMP)
# ---- sounds
heard = 0
for f in sorted(glob.glob(HERE + "/Sounds/*.wav")): s = [o for o in bring(f, "/Game/Night/Guns/Audio", os.path.basename(f)[:-4]) if isinstance(o, ue.SoundWave)]; must(s, f); heard += 1
ue.log("BREAK DONE %d pieces, %d sounds" % (done, heard))
