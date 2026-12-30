"""Surface pass: procedural detail, relief, cavity shading and scattering on every material, and weather particles.

Run make-surface.py first, then from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
It wraps what each material already outputs, so it can be run again after any of the older scripts.
"""
import os
import unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__))
MAPS, NIGHT, BASE = os.path.join(HERE, "Maps"), "/Game/Night/", "/Game/Night/Surface"
LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty
LINEAR = ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
LIB.make_directory(BASE)

def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(name, ext):
    t = ue.AssetImportTask(); t.filename = os.path.join(MAPS, name + "." + ext); t.destination_path, t.destination_name = BASE, name
    t.automated = t.replace_existing = t.save = True; TOOLS.import_asset_tasks([t]); return must(LIB.load_asset(BASE + "/" + name), "import " + name)
def node(m, cls, **props):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def wire(a, out, b, pin): must(EDIT.connect_material_expressions(a, out, b, pin), "pin " + pin)
def prop(m, a, out, name): must(EDIT.connect_material_property(a, out, getattr(MP, "MP_" + name)), m.get_name() + " " + name)
def custom(m, code, kind, tag="", **src):
    n = node(m, ue.MaterialExpressionCustom, code=code, description=tag or "Custom", output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in src: p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins)
    for k, (s, o) in src.items(): wire(s, o, n, k)
    return n
def const(m, v): return (node(m, ue.MaterialExpressionConstant, r=v), "")
def colour(m, *v): return (node(m, ue.MaterialExpressionConstant3Vector, constant=ue.LinearColor(*v)), "")
def scalar(m, n, v): return (node(m, ue.MaterialExpressionScalarParameter, parameter_name=n, default_value=v), "")
def vector(m, n, v): return (node(m, ue.MaterialExpressionVectorParameter, parameter_name=n, default_value=ue.LinearColor(*v)), "RGB")
def tex(m, t): return (node(m, ue.MaterialExpressionTextureObject, texture=t, sampler_type=LINEAR), "")
def old(m, name, fallback):
    """What feeds a property now, looking through this script's own earlier wrapping."""
    p = getattr(MP, "MP_" + name); n = EDIT.get_material_property_input_node(m, p)
    if n is None: return fallback
    if isinstance(n, ue.MaterialExpressionCustom) and str(n.get_editor_property("description")).startswith("SURFACE"):
        first = EDIT.get_inputs_for_material_expression(m, n)[0]; return (first, EDIT.get_input_node_output_names_for_material_expression(n)[0])
    return (n, EDIT.get_material_property_input_node_output_name(m, p))
def fresh(name, **props):
    path = BASE + "/" + name; m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    for k, v in props.items(): m.set_editor_property(k, v)
    return m

# ---- maps, skies and shared weather ------------------------------------------------------
MAP = {}
for n in ("Grit", "Soil", "Fibre", "Scratch", "Weave", "Crystal"):
    t = bring("T_" + n, "tga"); t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", False); LIB.save_loaded_asset(t); MAP[n] = t
for n in ("night", "smoke", "polar"):
    c = bring("T_sky_" + n, "hdr"); must(isinstance(c, ue.TextureCube), "sky is not a cube")
    c.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_HDR_COMPRESSED); c.set_editor_property("max_texture_size", 2048)
    c.set_editor_property("mip_gen_settings", ue.TextureMipGenSettings.TMGS_SIMPLE_AVERAGE); LIB.save_loaded_asset(c)
CLOUD = must(LIB.load_asset("/Game/Night/Guns/FX/T_Noise"), "T_Noise")
path = BASE + "/Weather"
WEATHER = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("Weather", BASE, ue.MaterialParameterCollection, ue.MaterialParameterCollectionFactoryNew())
if not len(WEATHER.get_editor_property("scalar_parameters")):
    p = ue.CollectionScalarParameter(); p.set_editor_property("parameter_name", "Rain"); p.set_editor_property("default_value", 0.0); WEATHER.set_editor_property("scalar_parameters", [p]); LIB.save_loaded_asset(WEATHER)
def rain(m):
    n = node(m, ue.MaterialExpressionCollectionParameter); n.set_editor_property("collection", WEATHER); n.set_editor_property("parameter_name", "Rain"); return (n, "")

# The sky takes its picture as a parameter, so each district has its own.
m = must(LIB.load_asset(NIGHT + "M_Sky"), "M_Sky"); EDIT.delete_all_material_expressions(m)
ray = custom(m, "float s,c;sincos(Angle*PI/180,s,c);float3 d=-V;return float3(d.x*c-d.y*s,d.x*s+d.y*c,d.z);", 3, V=(node(m, ue.MaterialExpressionCameraVectorWS), ""), Angle=scalar(m, "Angle", 209.2))
s = node(m, ue.MaterialExpressionTextureSampleParameterCube, parameter_name="Picture", texture=LIB.load_asset(BASE + "/T_sky_night"), sampler_type=LINEAR); wire(ray, "", s, "UVs")
prop(m, custom(m, "return C*Tint*Level;", 3, C=(s, "RGB"), Tint=vector(m, "Tint", (1, 1, 1, 1)), Level=scalar(m, "Level", 1)), "", "EMISSIVE_COLOR"); LIB.save_loaded_asset(m)

# ---- detail ---------------------------------------------------------------------------------
NOISE = """
struct FN { float H(float3 p){p=frac(p*.1031);p+=dot(p,p.zyx+31.32);return frac((p.x+p.y)*p.z);}
 float V(float3 p){float3 c=floor(p),f=frac(p);f=f*f*(3-2*f);
  return lerp(lerp(lerp(H(c),H(c+float3(1,0,0)),f.x),lerp(H(c+float3(0,1,0)),H(c+float3(1,1,0)),f.x),f.y),
   lerp(lerp(H(c+float3(0,0,1)),H(c+float3(1,0,1)),f.x),lerp(H(c+float3(0,1,1)),H(c+1),f.x),f.y),f.z);} } n;
"""
# Projected along the three world axes at two sizes. The mip follows distance, so it also works in ray tracing.
LOOK = """
float3 q=P;float3 w=pow(abs(G),5);w/=max(dot(w,1),1e-4);
float mip=clamp(log2(max(Depth,1)*1.13/Tile)+.25,0,9),far=clamp(mip-2.2,0,9);
float3 a=q/Tile,b=a.yzx*.217+.37;b=b.zxy;
float4 X=Tex.SampleLevel(TexSampler,a.yz,mip),Y=Tex.SampleLevel(TexSampler,a.xz,mip),Z=Tex.SampleLevel(TexSampler,a.xy,mip);
float4 X2=Tex.SampleLevel(TexSampler,b.yz,far),Y2=Tex.SampleLevel(TexSampler,b.xz,far),Z2=Tex.SampleLevel(TexSampler,b.xy,far);
"""
SLOPE = LOOK + """
X.rg=X.rg*2-1+(X2.rg*2-1)*.8;Y.rg=Y.rg*2-1+(Y2.rg*2-1)*.8;Z.rg=Z.rg*2-1+(Z2.rg*2-1)*.8;
float3 g=float3(0,X.r,X.g)*w.x+float3(Y.r,0,Y.g)*w.y+float3(Z.r,Z.g,0)*w.z;
float fade=saturate(1.35-Depth/2600);
"""
RIPPLE = NOISE + """
float2 rip=0;if(Rain>0&&Depth<1400&&G.z>.8){for(int i=0;i<3;i++){float2 e=q.xy/(13+i*6.0)+i*7.3;float2 c=floor(e),f=frac(e)-.5;float h=n.H(float3(c,i+1)),h2=n.H(float3(c.yx,i+9));
 float2 d=f-(float2(h,h2)-.5)*.5;float T=frac(S*(.9+.4*h)+h2);float r=length(d);rip+=d/max(r,.01)*sin(clamp((r-T*.42)*40,-6.28,6.28))*(1-T)*(1-T)*smoothstep(.5,.3,r);}}
rip*=saturate(1.4-Depth/1000)*Rain;
"""
def dress(path, which, tile, bump, rough, cavity, tone, macro=.12, extra=None):
    """bump: relief, rough: roughness variation, cavity: occlusion in hollows, tone: colour in hollows, macro: large patches."""
    m = must(LIB.load_asset(NIGHT + path), path); extra = extra or {}
    base, ro, no, ao = old(m, "BASE_COLOR", colour(m, .5, .5, .5)), old(m, "ROUGHNESS", const(m, .6)), old(m, "NORMAL", colour(m, 0, 0, 1)), old(m, "AMBIENT_OCCLUSION", const(m, 1))
    at = dict(P=(node(m, ue.MaterialExpressionWorldPosition), ""), G=(node(m, ue.MaterialExpressionVertexNormalWS), ""), Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), Tile=const(m, tile), Tex=tex(m, MAP[which]))
    wet = dict(Rain=rain(m), S=(node(m, ue.MaterialExpressionTime), ""))
    mean = "float4 d=lerp(X,X2,.4)*w.x+lerp(Y,Y2,.4)*w.y+lerp(Z,Z2,.4)*w.z;float fade=saturate(1.5-Depth/3400);"
    ground = extra.get("ground", ""); weather = wet if ground else {}
    prop(m, custom(m, LOOK + mean + NOISE + "float patch=n.V(q/730)*.6+n.V(q/190)*.4;float3 c=In*(1+(d.b-.5)*%.3f*fade)*(1+(patch-.5)*%.3f);" % (tone * 2, macro * 2) + ground + extra.get("colour", "") + "return max(c,0);", 3, "SURFACE colour", In=base, **at, **weather), "", "BASE_COLOR")
    prop(m, custom(m, LOOK + mean + NOISE + "float r=In+(d.a-.5)*%.3f*fade*smoothstep(.10,.34,In);" % (rough * 2) + ground + extra.get("rough", "") + "return clamp(r,.04,1);", 1, "SURFACE roughness", In=ro, **at, **weather), "", "ROUGHNESS")
    tangent = m.get_editor_property("tangent_space_normal")
    bend = "float3 t=mul(Parameters.TangentToWorld,g);float3 u=normalize(In);return normalize(float3(u.xy-t.xy*k,max(u.z,.05)));" if tangent else "g-=G*dot(g,G);return normalize(In-g*k);"
    shine = "float k=%.3f*fade*smoothstep(.10,.34,R);" % bump
    if extra.get("ripples") or ground: shine = RIPPLE + ground + extra.get("rough", "").replace("r=lerp(r,", "R2=lerp(R2,") + shine + "float pool=smoothstep(.17,.10,min(R,R2))*saturate(G.z);g=g*(1-pool)+float3(rip,0)*pool*.30;k=lerp(k,1,pool);In=lerp(In,float3(0,0,1),pool*.9);" ; shine = "float R2=R;" + shine
    prop(m, custom(m, SLOPE + shine + bend, 3, "SURFACE normal", In=no, R=ro, **at, **(wet if extra.get("ripples") or ground else {})), "", "NORMAL")
    prop(m, custom(m, LOOK + mean + "return In*lerp(1,saturate(.40+d.b*1.05),%.3f*fade);" % cavity, 1, "SURFACE occlusion", In=ao, **at), "", "AMBIENT_OCCLUSION")
    return m
def save(m): LIB.save_loaded_asset(m); ue.log("SURFACE " + m.get_name())

# Bare town ground: dark earth instead of pale sand, with mud and standing water where it rains.
MUD = """
float hollow=n.V(float3(q.xy/340,4))*.60+n.V(float3(q.xy/105,5))*.27+n.V(float3(q.xy/33,6))*.13;
float mud=smoothstep(.40,.60,hollow)*Rain,pond=smoothstep(.640,.675,hollow)*Rain*saturate(G.z*4-3);
"""
YARD = {"ground": MUD, "colour": "float tuft=smoothstep(.50,.66,n.V(q/150+9)*.55+n.V(q/29+4)*.3+n.V(q/8)*.15);c*=lerp(float3(.46,.43,.38),float3(.62,.57,.49),patch);c=lerp(c,dot(c,float3(.3,.59,.11))*float3(.62,.74,.38),tuft*.6);c*=lerp(1,.52,mud)*lerp(1,.42,pond);",
        "rough": "r=lerp(r,.40,mud*.75);r=lerp(r,.055,pond);"}
G, W, M = "Grit", "Fibre", "Scratch"
# Rain runs down outside walls in streaks: darker, and glossy enough to catch a lamp.
RUN = {"ground": "float run=smoothstep(.36,.66,n.V(float3(q.xy/21,q.z/260))*.6+n.V(q/float3(90,90,190)+5)*.4)*Rain;", "colour": "c*=lerp(1,.62,run);", "rough": "r=lerp(r,.24,run*.8);"}
TABLE = [  # material, detail map, tile in cm, relief, roughness, cavity, tone, large patches
    ("Town/M_Brick", G, 74, .48, .18, .65, .32, .18, RUN), ("Town/M_Plaster", G, 96, .32, .16, .50, .22, .16), ("Town/M_Siding", W, 118, .48, .18, .65, .36, .18, RUN), ("Town/M_Shingle", G, 66, .48, .16, .60, .30, .16, RUN),
    ("Render/M_Concrete", G, 84, .48, .18, .65, .30, .18), ("Render/M_Metal", M, 92, .30, .24, .30, .10), ("NextIteration/M_weathered_planks", W, 112, .32, .16, .50, .22),
    ("NextIteration/M_weathered_peeling_timber", W, 112, .28, .14, .45, .18), ("NextIteration/M_wood_planks", W, 112, .28, .14, .45, .18), ("NextIteration/M_worn_asphalt", G, 48, .30, .14, .5, .2),
    ("NextIteration/M_pine_bark", W, 80, .40, .12, .55, .24),
    ("Maps/M_Rust", G, 60, .42, .18, .55, .28), ("Maps/M_Peel", G, 88, .30, .14, .45, .16), ("Maps/M_Tile", M, 80, .10, .16, .20, .06), ("Maps/M_Rock", G, 150, .85, .16, .75, .40, .26),
    ("Maps/M_Ash", "Soil", 128, .60, .10, .70, .36, .22), ("Maps/M_Char", W, 92, .60, .20, .65, .40),
    ("M_Foundry", M, 90, .26, .2, .35, .12), ("M_Oxide", W, 110, .26, .14, .45, .2), ("M_Frontage", G, 90, .22, .12, .4, .14), ("M_Steel", M, 80, .24, .2, .3, .1), ("M_Base", G, 60, .20, .14, .35, .10),
    ("M_Granite", G, 90, .5, .14, .6, .26), ("M_Barrier", G, 70, .4, .14, .5, .2), ("M_Stump", W, 80, .4, .12, .5, .24), ("M_Tyre", G, 40, .24, .12, .4, .12), ("M_Ammo", M, 70, .22, .18, .3, .1)]
# The subway's own surfaces, made by Pipeline/Props/metro-surfaces.py, which reads this list too.
METRO = [("Metro/M_SubwayTile", M, 80, .08, .06, .18, .05, .12), ("Metro/M_TrainSteel", M, 92, .22, .20, .25, .08, .10), ("Metro/M_Ballast", G, 74, .55, .12, .60, .28, .20)]
for row in TABLE + METRO: save(dress(*row))
save(dress("Town/M_Yard", "Soil", 122, .72, .14, .75, .42, .26, YARD))
FLOOR = dict(YARD); FLOOR["colour"] = YARD["colour"].replace("float3(.46,.43,.38),float3(.62,.57,.49)", "float3(.34,.31,.27),float3(.52,.46,.38)")
save(dress("NextIteration/M_forrest_ground_03", "Soil", 122, .80, .14, .80, .50, .30, FLOOR))
# The scanned ground of the finished maps already has its relief; it only needs the weather and the glow.
WILD = dict(YARD); WILD["colour"] = "c*=lerp(1,.50,mud)*lerp(1,.42,pond);"
save(dress("Props/M_ForestGround", "Soil", 122, .30, .10, .40, .20, .16, WILD))
m = dress("Props/M_SnowDeep", "Crystal", 96, .34, .08, .20, .06, .08, {"rough": "float spark=smoothstep(.45,.9,(Z.a*w.z+Y.a*w.y+X.a*w.x))*saturate(1.2-Depth/700);r=lerp(r,.10,spark);"})
m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
prop(m, colour(m, .30, .46, .66)[0], "", "SUBSURFACE_COLOR"); prop(m, const(m, .42)[0], "", "OPACITY"); save(m)
save(dress("Town/M_Cobble", G, 58, .34, .14, .55, .20, .14, {"ripples": 1}))
save(dress("Blackwood/M_Asphalt", G, 46, .46, .16, .60, .30, .18, {"ripples": 1}))
for p in ("M_Macadam", "M_Road"): save(dress(p, G, 50, .40, .14, .55, .24, .14, {"ripples": 1}))

# ---- light through surfaces ------------------------------------------------------------------
# Snow glows from inside, and single crystals catch the torch.
m = dress("Maps/M_Snow", "Crystal", 96, .62, .10, .30, .10, .10, {"rough": "float spark=smoothstep(.45,.9,(Z.a*w.z+Y.a*w.y+X.a*w.x))*saturate(1.2-Depth/700);r=lerp(r,.10,spark);"})
m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
prop(m, colour(m, .30, .46, .66)[0], "", "SUBSURFACE_COLOR"); prop(m, const(m, .42)[0], "", "OPACITY"); save(m)
# Cloth, tents, weeds and needles let light through to the far side.
m = dress("Maps/M_Cloth", "Weave", 26, .22, .08, .35, .16, .10); m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
b, o = old(m, "BASE_COLOR", None); prop(m, custom(m, "return C*float3(1.0,.80,.58)*.62;", 3, C=(b, o)), "", "SUBSURFACE_COLOR"); save(m)
m = must(LIB.load_asset(NIGHT + "NextIteration/Pines/M_PineNeedles"), "needles"); m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
b, o = old(m, "BASE_COLOR", None); prop(m, custom(m, "return C*float3(.80,1.0,.42)*.85;", 3, C=(b, o)), "", "SUBSURFACE_COLOR"); save(m)
# Skin: pale and bloodless, so red travels only a little further than the rest.
def profile(name, albedo, free, distance):
    path = BASE + "/" + name; p = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, BASE, ue.SubsurfaceProfile, ue.SubsurfaceProfileFactory())
    s = p.get_editor_property("settings")
    for k, v in (("surface_albedo", ue.LinearColor(*albedo)), ("mean_free_path_color", ue.LinearColor(*free)), ("mean_free_path_distance", distance), ("enable_burley", True), ("enable_mean_free_path", True)): s.set_editor_property(k, v)
    p.set_editor_property("settings", s); LIB.save_loaded_asset(p); return p
DEAD = profile("SSP_Infected", (.42, .40, .36, 1), (1.0, .42, .30, 1), .85)
m = must(LIB.load_asset(NIGHT + "Infected/M_Infected"), "M_Infected"); stem = "/Game/Night/Infected/Textures/T_Business_Male_06_body_D"
m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE_PROFILE); m.set_editor_property("subsurface_profile", DEAD)
skin = (node(m, ue.MaterialExpressionTextureSampleParameter2D, parameter_name="Color", texture=must(LIB.load_asset(stem), stem)), "A")
prop(m, custom(m, "return saturate(S*.85);", 1, S=skin), "", "OPACITY")
near = dict(UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), S=skin, Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), Cloth=tex(m, MAP["Weave"]), Pore=tex(m, MAP["Grit"]))
PICK = "float mip=clamp(log2(max(Depth,1)/190),0,9);float4 d=lerp(Cloth.SampleLevel(ClothSampler,UV*17,mip+1),Pore.SampleLevel(PoreSampler,UV*9,mip),S);float fade=saturate(1.3-Depth/900);"
prop(m, custom(m, PICK + "float3 u=normalize(In);return normalize(float3(u.xy-(d.rg*2-1)*lerp(.30,.34,S)*fade,u.z));", 3, "SURFACE normal", In=old(m, "NORMAL", colour(m, 0, 0, 1)), **near), "", "NORMAL")
prop(m, custom(m, PICK + "return clamp(In+(d.a-.5)*.22*fade,.12,1);", 1, "SURFACE roughness", In=old(m, "ROUGHNESS", const(m, .7)), **near), "", "ROUGHNESS")
prop(m, custom(m, PICK + "return In*lerp(1,saturate(.42+d.b*1.05),.55*fade);", 1, "SURFACE occlusion", In=old(m, "AMBIENT_OCCLUSION", const(m, 1)), **near), "", "AMBIENT_OCCLUSION"); save(m)
for p in ("M_Patient", "Blackwood/M_Skin"):
    m = must(LIB.load_asset(NIGHT + p), p); m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE_PROFILE); m.set_editor_property("subsurface_profile", DEAD); prop(m, const(m, .5)[0], "", "OPACITY"); save(m)

# ---- grime gets relief: peeling lifts, cracks sink, puddles lie flat ---------------------------
m = must(LIB.load_asset(NIGHT + "Maps/M_Grime"), "M_Grime")
prop(m, custom(m, NOISE + """float k=floor(UV.x+.001);float2 q=float2(frac(UV.x),saturate(UV.y));float s=V*97+k*13;
float K=(k>2.5&&k<3.5)||(k>.5&&k<1.5)?.05:k>15.5?.12:.55,z=k>9.5&&k<10.5?46:19,e=.05;
float h=n.V(float3(q*z,s))+.5*n.V(float3(q*z*2.2,s)),x=n.V(float3(q*z+float2(e*4,0),s))+.5*n.V(float3(q*z*2.2+float2(e*8,0),s)),y=n.V(float3(q*z+float2(0,e*4),s))+.5*n.V(float3(q*z*2.2+float2(0,e*8),s));
return normalize(float3((h-x)*K*1.6,(h-y)*K*1.6,1));""", 3, UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), V=(node(m, ue.MaterialExpressionVertexColor), "A")), "", "NORMAL"); save(m)

# ---- particles that live in the vertex shader (see Particles.inl) --------------------------------
# UV1 and UV2.x hold where a speck belongs in a box that wraps around the viewer, UV2.y its seed.
def sprite(name, additive=False, **more):
    m = fresh(name, blend_mode=ue.BlendMode.BLEND_ADDITIVE if additive else ue.BlendMode.BLEND_TRANSLUCENT, two_sided=True, shading_model=ue.MaterialShadingModel.MSM_UNLIT if additive else ue.MaterialShadingModel.MSM_DEFAULT_LIT, **more)
    if not additive: m.set_editor_property("translucency_lighting_mode", ue.TranslucencyLightingMode.TLM_VOLUMETRIC_NON_DIRECTIONAL)
    uv = [(node(m, ue.MaterialExpressionTextureCoordinate, coordinate_index=i), "") for i in range(3)]
    return m, dict(UV=uv[0], A=uv[1], B=uv[2], S=(node(m, ue.MaterialExpressionTime), "")), dict(UV=uv[0], A=uv[1], B=uv[2], Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), S=(node(m, ue.MaterialExpressionTime), ""))
FACE = "float2 k=UV*2-1;float a0=B.y*40+Turn;float2 r=float2(k.x*cos(a0)-k.y*sin(a0),k.x*sin(a0)+k.y*cos(a0));at+=(ResolvedView.ViewRight*r.x+ResolvedView.ViewUp*r.y)*Size*(.45+1.1*frac(B.y*7.7));return at-P;"
AROUND = """float3 home=float3(A.xy,B.x)*Box+Drift*S*(.6+.8*frac(B.y*3.3));float t=S*(.3+.5*frac(B.y*5.1))+B.y*60;home+=float3(sin(t),cos(t*.83),sin(t*.61+2))*Sway;
float3 at=Eye+(frac((home-Eye)/Box)-.5)*Box;float Turn=0;"""
def around(name, opacity, tint, soft, kind):
    m, v, p = sprite(name); place = dict(P=(node(m, ue.MaterialExpressionWorldPosition), ""), Eye=(node(m, ue.MaterialExpressionCameraPositionWS), ""), Box=vector(m, "Box", (900, 900, 500, 0)), Drift=vector(m, "Drift", (6, 3, -2, 0)), Sway=scalar(m, "Sway", 12), Size=scalar(m, "Size", .3))
    prop(m, custom(m, AROUND + FACE, 3, **v, **place), "", "WORLD_POSITION_OFFSET"); prop(m, vector(m, "Tint", tint)[0], "RGB", "BASE_COLOR")
    fade = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=soft); a = custom(m, opacity, 1, **p, Noise=tex(m, CLOUD), Reach=scalar(m, "Reach", 420), Amount=scalar(m, "Amount", 1)); wire(a, "", fade, "Opacity" if kind else "Opacity"); prop(m, fade, "", "OPACITY"); save(m)
around("M_Motes", "float r=length(UV*2-1);return Amount*(1-r*r)*step(r,1)*(.25+.75*frac(B.y*9.1))*smoothstep(18,70,Depth)*smoothstep(Reach,Reach*.6,Depth);", (.75, .72, .66, 1), 3, 0)
around("M_Wisp", """float2 q=UV*2-1;float r=length(q);float2 o=B.y*float2(7.1,3.7);float w=Noise.SampleLevel(NoiseSampler,UV*.35+o+S*.006,1).r,d=Noise.SampleLevel(NoiseSampler,UV*.55+o.yx+(w-.5)*.3-S*.009,1).g;
return Amount*smoothstep(.18,.95,(1-r)*(.55+d))*smoothstep(60,340,Depth)*smoothstep(Reach,Reach*.55,Depth);""", (.55, .60, .66, 1), 60, 1)
# A fire's column: embers that spiral up and cool, and smoke lit by the flame below it.
RISE = "float t=frac(S*Rate*(.6+.8*frac(B.y*3.7))+B.x);float a1=B.y*50+t*(2+4*frac(B.y*9.7));float wide=Spread*(.25+t*1.6);float3 at=P+float3(cos(a1),sin(a1),0)*A.x*wide+float3(Drift.xy*t*t,Height*t*(.5+.7*A.y));at.xy+=float2(sin(S*2.1+B.y*30+t*7),cos(S*1.7+B.y*21+t*6))*6*t;"
def plume(name, additive, size, turn, code, target, defaults):
    m, v, p = sprite(name, additive); place = dict(P=(node(m, ue.MaterialExpressionWorldPosition), ""), Drift=vector(m, "Drift", (60, 26, 0, 0)), Rate=scalar(m, "Rate", defaults[0]), Height=scalar(m, "Height", defaults[1]), Spread=scalar(m, "Spread", defaults[2]), Size=scalar(m, "Size", defaults[3]))
    prop(m, custom(m, RISE + "float Turn=%s;" % turn + FACE.replace("*Size*", "*Size*%s*" % size), 3, **v, **place), "", "WORLD_POSITION_OFFSET"); a = custom(m, code, 3 if additive else 1, **p, Rate=scalar(m, "Rate", defaults[0]), Noise=tex(m, CLOUD))
    if additive: prop(m, a, "", target)
    else: prop(m, colour(m, .16, .15, .145)[0], "", "BASE_COLOR"); f = node(m, ue.MaterialExpressionDepthFade, fade_distance_default=30); wire(a, "", f, "Opacity"); prop(m, f, "", target)
    save(m)
AGE = "float t=frac(S*Rate*(.6+.8*frac(B.y*3.7))+B.x);"
plume("M_Embers", True, "(1-t*.6)", "0", AGE + "float r=length(UV*2-1);float flick=.55+.45*sin(S*(14+20*frac(B.y*4.3))+B.y*90);return lerp(float3(1,.42,.09),float3(.7,.07,.01),t)*saturate(1-r)*flick*smoothstep(0,.05,t)*(1-t)*26;", "EMISSIVE_COLOR", (.30, 260, 34, .9))
plume("M_Plume", False, "(.35+t*1.9)", "t*2", AGE + "float2 q=UV*2-1;float r=length(q);float2 o=B.y*float2(5.3,8.1);float w=Noise.SampleLevel(NoiseSampler,UV*.4+o+t*.1,1).r,d=Noise.SampleLevel(NoiseSampler,UV*.6+o.yx+(w-.5)*.3-t*.12,1).g;return .30*smoothstep(.15+t*.3,.95,(1-r)*(.55+d))*smoothstep(0,.12,t)*(1-t)*smoothstep(60,220,Depth);", "OPACITY", (.13, 420, 26, 34))
# Drifting banks inside the volumetric fog, so beams and shafts have something to cut through.
m = fresh("M_Bank", material_domain=ue.MaterialDomain.MD_VOLUME, blend_mode=ue.BlendMode.BLEND_ADDITIVE)
prop(m, vector(m, "Tint", (.80, .86, .92, 1))[0], "RGB", "BASE_COLOR")
prop(m, custom(m, NOISE + "float3 q=P;q+=float3(38,17,4)*S;float b=n.V(q/float3(520,520,230))*.6+n.V(q/float3(190,190,110)+3)*.28+n.V(q/71+7)*.12;float low=exp(-max(P.z-Floor,0)/Tall);return smoothstep(.44,.74,b)*(.18+low)*Thick;", 1, P=(node(m, ue.MaterialExpressionWorldPosition), ""), S=(node(m, ue.MaterialExpressionTime), ""), Floor=scalar(m, "Floor", 0), Tall=scalar(m, "Tall", 260), Thick=scalar(m, "Thick", .0009)), "", "SUBSURFACE_COLOR"); save(m)
ue.log("SURFACE PASS COMPLETE")
