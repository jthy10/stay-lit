"""Surface pass: procedural detail, relief, cavity shading and scattering on every material, and weather particles.

Run make-surface.py first, then from the project root:
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path to this file> -nullrhi
It wraps what each material already outputs, so it can be run again after any of the older scripts. SURFACE_ONLY=M_Metal,M_Brick does only those, =all every material;
both leave pictures, skies and particles alone. Maps/ may be missing: what is in the game already is used then. matcheck.sh after it, then the cook.
Collection Surface/Look, "Truth": 0 the builder's colours as they always were (too pale: screen colours taken for light), 1 read rightly.
"""
import os
import unreal as ue
HERE = os.path.dirname(os.path.abspath(__file__))
MAPS, NIGHT, BASE = os.path.join(HERE, "Maps"), "/Game/Night/", "/Game/Night/Surface"
LIB, TOOLS, EDIT, MP = ue.EditorAssetLibrary, ue.AssetToolsHelpers.get_asset_tools(), ue.MaterialEditingLibrary, ue.MaterialProperty
LINEAR = ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR
LIB.make_directory(BASE)
ONLY = [x for x in os.environ.get("SURFACE_ONLY", "").split(",") if x]
def want(path): return not ONLY or ONLY == ["all"] or path.split("/")[-1] in ONLY

def must(x, what):
    if not x: raise RuntimeError(what)
    return x
def bring(name, ext):
    if ONLY or not os.path.exists(os.path.join(MAPS, name + "." + ext)): return must(LIB.load_asset(BASE + "/" + name), "no file and no asset for " + name)
    t = ue.AssetImportTask(); t.filename = os.path.join(MAPS, name + "." + ext); t.destination_path, t.destination_name = BASE, name
    t.automated = t.replace_existing = t.save = True; TOOLS.import_asset_tasks([t]); return must(LIB.load_asset(BASE + "/" + name), "import " + name)
def node(m, cls, **props):
    n = EDIT.create_material_expression(m, cls, 0, 0)
    for k, v in props.items(): n.set_editor_property(k, v)
    return n
def wire(a, out, b, pin): must(EDIT.connect_material_expressions(a, out, b, pin), "pin " + pin)
def prop(m, a, out, name): must(EDIT.connect_material_property(a, out, getattr(MP, "MP_" + name)), m.get_name() + " " + name)
def custom(m, code, kind, tag="", more=(), **src):
    n = node(m, ue.MaterialExpressionCustom, code=code, description=tag or "Custom", output_type=getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(kind))); pins = []
    for k in src: p = ue.CustomInput(); p.set_editor_property("input_name", k); pins.append(p)
    n.set_editor_property("inputs", pins); extra = []
    for k, size in more: p = ue.CustomOutput(); p.set_editor_property("output_name", k); p.set_editor_property("output_type", getattr(ue.CustomMaterialOutputType, "CMOT_FLOAT" + str(size))); extra.append(p)
    if extra: n.set_editor_property("additional_outputs", extra)
    for k, (s, o) in src.items(): wire(s, o, n, k)
    return n
def const(m, v): return (node(m, ue.MaterialExpressionConstant, r=v), "")
def colour(m, *v): return (node(m, ue.MaterialExpressionConstant3Vector, constant=ue.LinearColor(*v)), "")
def scalar(m, n, v): return (node(m, ue.MaterialExpressionScalarParameter, parameter_name=n, default_value=v), "")
def vector(m, n, v): return (node(m, ue.MaterialExpressionVectorParameter, parameter_name=n, default_value=ue.LinearColor(*v)), "RGB")
def tex(m, t, kind=None): return (node(m, ue.MaterialExpressionTextureObject, texture=t, sampler_type=kind or ue.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR), "")
def old(m, name, fallback):
    """What feeds a property now, looking through this script's own earlier wrapping."""
    p = getattr(MP, "MP_" + name); n = EDIT.get_material_property_input_node(m, p)
    if n is None: return fallback
    if isinstance(n, ue.MaterialExpressionCustom) and str(n.get_editor_property("description")).startswith("SURFACE"):
        i = ("BASE_COLOR", "ROUGHNESS", "NORMAL", "AMBIENT_OCCLUSION").index(name) if str(n.get_editor_property("description")) == "SURFACE2" else 0
        return (EDIT.get_inputs_for_material_expression(m, n)[i], EDIT.get_input_node_output_names_for_material_expression(n)[i])
    return (n, EDIT.get_material_property_input_node_output_name(m, p))
def layer_of(m):
    """the nodes of this script's own earlier layer"""
    out = []
    for k in ("BASE_COLOR", "ROUGHNESS", "NORMAL", "AMBIENT_OCCLUSION"):
        n = EDIT.get_material_property_input_node(m, getattr(MP, "MP_" + k))
        if isinstance(n, ue.MaterialExpressionCustom) and str(n.get_editor_property("description")).startswith("SURFACE") and n not in out: out.append(n)
    return out
def fresh(name, **props):
    path = BASE + "/" + name; m = LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset(name, BASE, ue.Material, ue.MaterialFactoryNew())
    EDIT.delete_all_material_expressions(m)
    for k, v in props.items(): m.set_editor_property(k, v)
    return m

# ---- maps, skies and shared weather ------------------------------------------------------
MAP = {}
for n in ("Grit", "Soil", "Fibre", "Scratch", "Weave", "Crystal"):
    t = bring("T_" + n, "tga"); MAP[n] = t
    if ONLY: continue
    t.set_editor_property("compression_settings", ue.TextureCompressionSettings.TC_BC7); t.set_editor_property("srgb", False); LIB.save_loaded_asset(t)
for n in () if ONLY else ("night", "smoke", "polar"):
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
if not LIB.does_asset_exist("/Game/Night/Surface/Look"): # a collection of its own, so that nothing that reads the weather has to be made again
    c = TOOLS.create_asset("Look", "/Game/Night/Surface", ue.MaterialParameterCollection, ue.MaterialParameterCollectionFactoryNew()); q = []
    for name, v in (("Truth", 0.0), ("Spare", 0.0)): p = ue.CollectionScalarParameter(); p.set_editor_property("parameter_name", name); p.set_editor_property("default_value", v); q.append(p)
    c.set_editor_property("scalar_parameters", q); LIB.save_loaded_asset(c)
SWITCH = must(LIB.load_asset("/Game/Night/Surface/Look"), "Look")
def look(m, name):
    n = node(m, ue.MaterialExpressionCollectionParameter); n.set_editor_property("collection", SWITCH); n.set_editor_property("parameter_name", name); return (n, "")

# The sky takes its picture as a parameter, so each district has its own.
if not ONLY:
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
# px: how wide a pixel is on the surface, in cm, from the view itself, so that the detail is right through a film lens as well as through
# the wide eye of a player. It needs no derivatives, which ray tracing shaders do not have.
PIXEL = "float px=lerp(max(Depth,1.),1.,ResolvedView.ViewToClip[3][3])*2.*ResolvedView.ViewSizeAndInvSize.z/abs(ResolvedView.ViewToClip[0][0])*exp2(View.MaterialTextureMipBias);\n"
# Projected along the three world axes at two sizes. A side that does not face an axis is not read: a wall costs two reads, not six.
# d: what the map says here (B height, A roughness), d0 the same from the fine size alone, g the slope, in the space of P.
LOOK = NOISE + PIXEL + """
float3 q=P;float3 w=pow(abs(G),6);w/=max(dot(w,1),1e-4);w=saturate(w*1.1-.05);w/=max(dot(w,1),1e-4);
float mip=clamp(log2(max(px*1024./Tile,1e-3))+.3,0,9),far=clamp(mip-2.2,0,9);
float3 a=q/Tile,b=a.yzx*.217+.37;b=b.zxy;float4 d=0,d0=0;float3 g=0;
BRANCH if(w.x>0){float4 X=Tex.SampleLevel(TexSampler,a.yz,mip),X2=Tex.SampleLevel(TexSampler,b.yz,far);d+=lerp(X,X2,.4)*w.x;d0+=X*w.x;g.yz+=(X.rg*2-1+(X2.rg*2-1)*.8)*w.x;}
BRANCH if(w.y>0){float4 Y=Tex.SampleLevel(TexSampler,a.xz,mip),Y2=Tex.SampleLevel(TexSampler,b.xz,far);d+=lerp(Y,Y2,.4)*w.y;d0+=Y*w.y;g.xz+=(Y.rg*2-1+(Y2.rg*2-1)*.8)*w.y;}
BRANCH if(w.z>0){float4 Z=Tex.SampleLevel(TexSampler,a.xy,mip),Z2=Tex.SampleLevel(TexSampler,b.xy,far);d+=lerp(Z,Z2,.4)*w.z;d0+=Z*w.z;g.xy+=(Z.rg*2-1+(Z2.rg*2-1)*.8)*w.z;}
float fade=saturate(1.5-px/3.6),fine=saturate(1.35-px/2.8);float patch=n.V(q/730)*.6+n.V(q/190)*.4,smear=n.V(q/float3(47,47,61)+17);
"""
RIPPLE = """
float2 rip=0;if(Rain>0&&px<1.5&&Up>.8){for(int i=0;i<3;i++){float2 e=q.xy/(13+i*6.0)+i*7.3;float2 c0=floor(e),f=frac(e)-.5;float h=n.H(float3(c0,i+1)),h2=n.H(float3(c0.yx,i+9));
 float2 o=f-(float2(h,h2)-.5)*.5;float T0=frac(S*(.9+.4*h)+h2);float r0=length(o);rip+=o/max(r0,.01)*sin(clamp((r0-T0*.42)*40,-6.28,6.28))*(1-T0)*(1-T0)*smoothstep(.5,.3,r0);}}
rip*=saturate(1.4-px)*Rain;
"""
# How each kind of thing answers to light. rough: the range its own map has now and the range that is true for it; sheen: how much hands,
# water and weather have polished or dulled it in places; hollow: dirt lies dull in the joints, what stands out is worn smooth; dust: what lies on its top faces where it does not rain; shade: 1 reads the
# colours of the builder as the screen colours they are; lying: 1 turns the detail on walls, for boards whose grain runs level (only while "Truth" in the collection Look is up, so that all lamps can follow).
TRUE = dict(rough=None, hollow=.05, sheen=.06, dust=0., shade=1, lying=0, near=0)
KIND = {  # measured 31 December: brick lay between .83 and .94, plaster at .88, siding at .59, all of them one dull sheen from end to end;
    # the town's own code then multiplies by .88 to 1.06, and what lies below the range is wet and stays wet
    "Town/M_Brick": dict(rough=(.76, .98, .76, .97), sheen=.06, hollow=.07), "Town/M_Plaster": dict(rough=(.77, .99, .74, .94), sheen=.06, dust=.15, hollow=.03), "Town/M_Siding": dict(rough=(.51, .68, .42, .76), sheen=.10, lying=1),
    "Town/M_Shingle": dict(rough=(.60, .97, .70, .96), sheen=.03), "Town/M_Cobble": dict(rough=(.22, .95, .17, .93), sheen=.06, hollow=.20), "Town/M_Yard": dict(sheen=0., shade=0), "Render/M_Concrete": dict(rough=(.79, .93, .60, .93), sheen=.12, dust=.3, hollow=.07),
    "Render/M_Metal": dict(sheen=.06, dust=.5, shade=0), "Maps/M_Rust": dict(sheen=.03, dust=.3, shade=0, metal=0.), "Maps/M_Peel": dict(sheen=.10, dust=.2, shade=.7), "Maps/M_Tile": dict(sheen=.04, dust=.1, shade=.9),
    "Metro/M_SubwayTile": dict(sheen=.04, shade=.9), "Metro/M_TrainSteel": dict(sheen=.08, shade=0), "Metro/M_Ballast": dict(sheen=0., shade=0), "Maps/M_Cloth": dict(sheen=0., shade=.8), "M_Base": dict(sheen=.05, dust=.2, shade=.7),
    "NextIteration/M_weathered_planks": dict(rough=(.60, .88, .68, .96), sheen=.12, hollow=.10, dust=.25, shade=0), # the scan says .73 to .75 everywhere
    "Props/M_Prop": dict(sheen=.10, shade=0, near=1), # 28 of the hotel's furniture maps are one sheen; near: see dress()
    "Blackwood/M_Asphalt": dict(rough=(.50, .74, .36, .82), sheen=.05, hollow=.06, shade=0), # dry .71, damp .54, pools .085: dry stone is duller, damp tar smoother
    "NextIteration/M_weathered_peeling_timber": dict(sheen=.10, dust=.2, shade=0), "NextIteration/M_wood_planks": dict(sheen=.12, dust=.25, shade=0),
    "Sets/M_Set": dict(sheen=.06, shade=0), "Props/M_Own_Paint": dict(sheen=.12, shade=0, metal=0.), "Props/M_Own_Dark": dict(sheen=.05, shade=0, metal=0.)}
for p in ("NextIteration/M_worn_asphalt", "NextIteration/M_pine_bark", "NextIteration/M_forrest_ground_03", "M_Macadam", "M_Road", "Maps/M_Rock", "Maps/M_Ash", "Maps/M_Char", "Maps/M_Snow", "Props/M_SnowDeep",
          "Props/M_ForestGround", "Props/M_AshGround", "M_Foundry", "M_Oxide", "M_Frontage", "M_Steel", "M_Granite", "M_Barrier", "M_Stump", "M_Tyre", "M_Ammo", "Props/M_Own_Rubber", "Props/M_Own_Fabric"): KIND[p] = dict(sheen=.02, shade=0)
def dress(path, which, tile, bump, rough, cavity, tone, macro=.12, extra=None, local=False):
    """bump: relief, rough: roughness variation, cavity: shade in hollows, tone: dirt in hollows, macro: large patches.
    local: the detail sticks to the model instead of the world, for things that move."""
    m = must(LIB.load_asset(NIGHT + path), path); extra = extra or {}; k = dict(TRUE, **KIND.get(path, {})); before = layer_of(m)
    base, ro, no, ao = old(m, "BASE_COLOR", colour(m, .5, .5, .5)), old(m, "ROUGHNESS", const(m, .6)), old(m, "NORMAL", colour(m, 0, 0, 1)), old(m, "AMBIENT_OCCLUSION", const(m, 1))
    face = (node(m, ue.MaterialExpressionVertexNormalWS), ""); up = custom(m, "return G.z;", 1, G=face); place = (node(m, ue.MaterialExpressionWorldPosition), "")
    if local:
        t = node(m, ue.MaterialExpressionTransform, transform_source_type=ue.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD, transform_type=ue.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
        wire(face[0], "", t, ""); at = dict(P=(node(m, ue.MaterialExpressionLocalPosition), ""), G=(custom(m, "return normalize(V);", 3, V=(t, "")), ""))
    else: at = dict(P=place, G=face)
    vc = node(m, ue.MaterialExpressionVertexColor)
    at.update(N=face, Up=(up, ""), T=(vc, "RGB"), Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), Tile=const(m, tile), Tex=tex(m, MAP[which]), Rain=rain(m), Truth=look(m, "Truth"), S=(node(m, ue.MaterialExpressionTime), ""))
    at.update({a: dict(W=place, A=(vc, "A"), Rust=scalar(m, "Rust", .5), Calm=look(m, "Spare"))[a] for a in extra.get("needs", ())})
    ground = extra.get("ground", ""); wet = bool(ground or extra.get("ripples")); tangent = m.get_editor_property("tangent_space_normal")
    lo, hi, to, top = k["rough"] or (0, 1, 0, 1)
    code = LOOK
    if k["lying"]:
        for a, b in (("a.yz", "a.zy"), ("b.yz", "b.zy"), ("g.yz", "g.zy"), ("a.xz", "a.zx"), ("b.xz", "b.zx"), ("g.xz", "g.zx")): code = code.replace(a, b)
    if k["near"]: # a chair is smaller than the patches of a wall: hand-sized ones here
        for a, b in (("n.V(q/730)", "n.V(q/83)"), ("n.V(q/190)", "n.V(q/24)"), ("float3(47,47,61)", "float3(13,13,19)")):
            if a not in code: raise RuntimeError("near: " + a)
            code = code.replace(a, b)
    code += "float3 c=In;float r=R,film=smoothstep(.10,.34,R);\n"
    # the builder's colours are screen colours; what is made from them by multiplication can be put right here
    if k["shade"]: code += "float3 tl=T*(T*(T*.305306+.682171)+.012523);c*=lerp(float3(1,1,1),(tl+.004)/(T+.004),Truth*%.3f);\n" % k["shade"]
    code += "c*=(1+(d.b-.5)*%.3f*fade)*(1+(patch-.5)*%.3f);" % (tone, macro * 2)
    code += "r=R<%.3f?R*%.4f:lerp(%.3f,%.3f,saturate((R-%.3f)*%.4f));float hol=saturate((.90-AO)*3.5);r+=hol*%.3f-(1-hol)*%.3f*smoothstep(.30,.65,d.b)+(d.a-.5)*%.3f*fade+(patch-.5)*%.3f-(smoothstep(.55,.85,smear)-.15)*%.3f;r=lerp(R,r,film);\n" % (lo, to / lo if lo else 1, to, top, lo, 1. / max(hi - lo, .01), k["hollow"], k["hollow"] * .7, rough * 2, k["sheen"] * 1.5, k["sheen"])
    if k["near"]: code += "r+=(smear-.42)*.16*(1-film)*smoothstep(.04,.08,R);\n" # polish is never quite clean; a mirror stays one
    if k["dust"]: code += "float dust=smoothstep(.72,.95,Up)*smoothstep(.30,.72,patch*.6+d.b*.4)*(1-Rain)*%.3f;c=lerp(c,float3(.150,.136,.112),dust*.6);r=lerp(r,.93,dust);\n" % k["dust"]
    code += ground + extra.get("colour", "") + extra.get("rough", "")
    # nothing in the world is darker than soot or brighter than fresh snow
    code += "float l=dot(c,float3(.21,.72,.07));c*=min(1,.80/max(l,.01));c=max(c,float3(.018,.017,.016));Rough=clamp(r,.04,1);Occ=AO*lerp(1,saturate(.40+d.b*1.05),%.3f*fade);\n" % cavity
    code += "float k0=%.3f*fine*film;float3 u=normalize(Nin);" % bump
    if k["near"]: code += "k0*=smoothstep(.50,.85,R);" # varnish, leather and lacquer are not gritty
    if k["dust"]: code += "k0*=1-dust*.5;"
    code += extra.get("relief", "")
    if wet: code += RIPPLE + "float pool=smoothstep(.17,.10,min(R,r))*saturate(Up);g=g*(1-pool)+float3(rip,0)*pool*.30;k0=lerp(k0,1,pool);u=normalize(lerp(u,%s,pool*.9));" % ("float3(0,0,1)" if tangent else "N")
    if local: code += "{float gl=length(g);g=TransformLocalVectorToWorld(Parameters,g);g*=gl*rsqrt(max(dot(g,g),1e-8));}"
    code += "float3 t=mul(Parameters.TangentToWorld,g);Nrm=normalize(float3(u.xy-t.xy*k0,max(u.z,.05)));" if tangent else "g-=N*dot(g,N);Nrm=normalize(u-g*k0);"
    n = custom(m, code + "return c;", 3, "SURFACE2", more=(("Rough", 1), ("Nrm", 3), ("Occ", 1)), In=base, R=ro, Nin=no, AO=ao, **at)
    for o, p in (("", "BASE_COLOR"), ("Rough", "ROUGHNESS"), ("Nrm", "NORMAL"), ("Occ", "AMBIENT_OCCLUSION")): prop(m, n, o, p)
    if k.get("metal") is not None: prop(m, *const(m, k["metal"]), "METALLIC")
    for x in before: EDIT.delete_material_expression(m, x)
    return m
def save(m): LIB.save_loaded_asset(m); ue.log("SURFACE " + m.get_name())

# Bare town ground: dark earth instead of pale sand, with mud and standing water where it rains.
MUD = """
float hollow=n.V(float3(q.xy/340,4))*.60+n.V(float3(q.xy/105,5))*.27+n.V(float3(q.xy/33,6))*.13;
float mud=smoothstep(.40,.60,hollow)*Rain,pond=smoothstep(.640,.675,hollow)*Rain*saturate(G.z*4-3);
"""
# Wet mud is smooth: water has closed it. What breaks it are soles and wheels, pressed in with a low rim, and a few stones.
PRINTS = """
float2 mg=0;BRANCH if(mud>.02&&px<1.25){float e0=3;float h0=n.V(float3(q.xy/26,12));mg=float2(n.V(float3((q.xy+float2(e0,0))/26,12)),n.V(float3((q.xy+float2(0,e0))/26,12)))-h0;mg*=1.1;
 for(int i=0;i<2;i++){float2 s=q.xy/float2(74,58)+i*float2(.47,.53);float2 id=floor(s);float h1=n.H(float3(id,i+21)),h2=n.H(float3(id.yx,i+33)),h3=n.H(float3(id,i+47));
  if(h1>.48){float an=h2*6.283,co=cos(an),si=sin(an);float2 o=(frac(s)-.5-float2(h3-.5,h2-.5)*.25)*float2(74,58);o=float2(o.x*co+o.y*si,o.y*co-o.x*si);o.x+=n.V(float3(q.xy/4,3))*1.2;
   float2 o1=(o-float2(5,0))/float2(8.6,4.9),o2=(o+float2(8.4,0))/float2(4.6,3.9);float d1=length(o1),d2=length(o2);bool heel=d2<d1;float dd=min(d1,d2);float2 w0=(heel?o2:o1)/max(dd,.05);
   float wall=smoothstep(.55,.95,dd)*smoothstep(1.35,1.0,dd),rim=smoothstep(1.0,1.2,dd)*smoothstep(1.7,1.25,dd);float2 sl=w0*(wall*.36-rim*.14);sl+=float2(1,0)*(dd<.9?sin(o.x*3.3)*.16*saturate(1.2-px*3):0);
   mg+=float2(sl.x*co-sl.y*si,sl.x*si+sl.y*co)*lerp(.45,1,h3);}}
 mg*=saturate(2.5-px*2);
}"""
YARD = {"ground": MUD, "colour": "float tuft=smoothstep(.50,.66,n.V(q/150+9)*.55+n.V(q/29+4)*.3+n.V(q/8)*.15);c*=lerp(float3(.46,.43,.38),float3(.62,.57,.49),patch);c=lerp(c,dot(c,float3(.3,.59,.11))*float3(.62,.74,.38),tuft*.6);c*=lerp(1,.52,mud)*lerp(1,.42,pond);",
        "rough": "r=lerp(r,lerp(.30,.52,patch),mud*.85);r=lerp(r,.055,pond);", "relief": PRINTS + "k0*=1-mud*.82;g=g*k0+float3(mg,0)*mud*(1-pond);k0=1;"}
G, W, M = "Grit", "Fibre", "Scratch"
# Rain runs down outside walls in streaks: darker, and glossy enough to catch a lamp.
RUN = {"ground": "float run=smoothstep(.36,.66,n.V(float3(q.xy/21,q.z/260))*.6+n.V(q/float3(90,90,190)+5)*.4)*Rain;", "colour": "c*=lerp(1,.62,run);", "rough": "r=lerp(r,.24,run*.8);"}
TABLE = [  # material, detail map, tile in cm, relief, roughness, cavity, tone, large patches
    ("Town/M_Brick", G, 74, .48, .18, .65, .32, .18, RUN), ("Town/M_Plaster", G, 96, .15, .16, .50, .22, .16), ("Town/M_Siding", W, 118, .48, .18, .65, .36, .18, RUN), ("Town/M_Shingle", G, 66, .24, .16, .60, .30, .16, RUN),
    ("Render/M_Concrete", G, 84, .48, .18, .65, .30, .18), ("Render/M_Metal", M, 92, .30, .24, .30, .10), ("NextIteration/M_weathered_planks", W, 112, .32, .28, .50, .22),
    ("NextIteration/M_weathered_peeling_timber", W, 112, .28, .14, .45, .18), ("NextIteration/M_wood_planks", W, 112, .28, .14, .45, .18), ("NextIteration/M_worn_asphalt", G, 48, .30, .14, .5, .2),
    ("NextIteration/M_pine_bark", W, 80, .40, .12, .55, .24),
    ("Maps/M_Rust", G, 60, .42, .18, .55, .28), ("Maps/M_Peel", G, 88, .30, .14, .45, .16), ("Maps/M_Tile", M, 80, .10, .16, .20, .06), ("Maps/M_Rock", G, 150, .85, .16, .75, .40, .26),
    ("Maps/M_Ash", "Soil", 128, .60, .10, .70, .36, .22), ("Maps/M_Char", W, 92, .60, .20, .65, .40),
    ("M_Foundry", M, 90, .26, .2, .35, .12), ("M_Oxide", W, 110, .26, .14, .45, .2), ("M_Frontage", G, 90, .22, .12, .4, .14), ("M_Steel", M, 80, .24, .2, .3, .1), ("M_Base", G, 60, .20, .14, .35, .10),
    ("M_Granite", G, 90, .5, .14, .6, .26), ("M_Barrier", G, 70, .4, .14, .5, .2), ("M_Stump", W, 80, .4, .12, .5, .24), ("M_Tyre", G, 40, .24, .12, .4, .12), ("M_Ammo", M, 70, .22, .18, .3, .1)]
# The subway's own surfaces, made by Pipeline/Props/metro-surfaces.py, which reads this list too.
METRO = [("Metro/M_SubwayTile", M, 80, .08, .06, .18, .05, .12), ("Metro/M_TrainSteel", M, 92, .22, .20, .25, .08, .10), ("Metro/M_Ballast", G, 74, .55, .12, .60, .28, .20)]
# ---- painted steel ------------------------------------------------------------------------------
# One photo of flaking paint over metres of wall is a blur from close by. So the photo only says where the paint has gone; fine grit decides
# the edge, which stays crisp at any distance. Paint and rust are two things: a smooth film that shines, and a dull crust a little below it.
# The vertex alpha says how much has come off: 255 as the photo has it, 0 hardly anything. No metal shows: paint is no metal and rust is none.
PAINT = NOISE + PIXEL + """
float4 k1=Grit.SampleLevel(GritSampler,UV*3.1,clamp(log2(max(px*11.3,1e-3))+.2,0,9)),k2=Grit.SampleLevel(GritSampler,UV*11.3+.31,clamp(log2(max(px*41,1e-3))+.2,0,9));
float3 pic=Texture2DSample(C,CSampler,UV).rgb,mk=Texture2DSample(M,MSampler,UV).rgb;float2 dent=Texture2DSample(Nm,NmSampler,UV).rg*2-1;const float e=.0024;
#define PAINT_OX(v) saturate(((v).g-.53)*2.9)
float ox=PAINT_OX(mk),oxu=PAINT_OX(Texture2DSample(M,MSampler,UV+float2(e,0))),oxv=PAINT_OX(Texture2DSample(M,MSampler,UV+float2(0,e)));
float3 q=P;float big=n.V(q/170)*.6+n.V(q/37)*.4;float th=lerp(1.02,.52,saturate(A)),sw=.03+saturate(px*1.5)*.22;
float m=ox+(k1.b-.5)*.62+(k2.b-.5)*.62+(big-.5)*.30+More*(big-.36)*1.5;
float rust=smoothstep(th-sw,th+sw,m),stain=smoothstep(th-.62,th-.02,m+(k1.a-.5)*.25)*(1-rust),lip=smoothstep(th-.55,th,m)*(1-rust),under=rust*(1-smoothstep(th,th+.45,m));
float wet=Rain*smoothstep(.3,.8,Gn.z)*smoothstep(.40,.60,n.V(q/63)*.65+k1.b*.35);
float3 tl=T*(T*(T*.305306+.682171)+.012523);float look0=clamp(dot(pic,float3(.3,.59,.11))*2.3,.72,1.15);
float3 film=lerp(T*.46,tl*.74,Truth)*lerp(look0,1,rust);film*=lerp(float3(1,1,1),float3(.52,.33,.19),stain*.85);film=lerp(film,film*1.06,lip*.5);
float age=saturate(.5+(n.V(q/9.3+3)-.5)*1.5+(k1.b-.5)*1.1),crumb=saturate(.5+(k2.b-.5)*1.9);float3 crust=lerp(lerp(float3(.024,.012,.009),float3(.085,.033,.016),crumb),lerp(float3(.11,.038,.014),float3(.30,.115,.034),crumb),age*age);crust=lerp(crust,pic*.85,.35);
float3 c=lerp(film,crust*(1-under*.38),rust);c*=lerp(1,lerp(.80,.55,rust),wet);
float worn=saturate((mk.g-.44)*5),oil=smoothstep(.55,.25,crumb)*smoothstep(.55,.30,age);Rough=lerp(.27+(k1.a-.5)*.14+worn*.14+smoothstep(.40,.75,big)*.22+stain*.24,.92+(k2.a-.5)*.12-oil*.30,rust);Rough=lerp(Rough,.09,wet);
float edge=saturate(lip*.8+under)*saturate(1.3-px*.8);float2 s0=dent*lerp(.95,1.05,rust)+clamp(float2(oxu-ox,oxv-ox)*1.5,-.7,.7)*edge-((k1.rg*2-1)*.45+(k2.rg*2-1)*.35)*rust*saturate(1.2-px)-(k1.rg*2-1)*.05;s0*=1-wet*.8;
Nrm=normalize(float3(s0,1));Occ=lerp(1,mk.r,.5)*lerp(1,saturate(.45+k2.b),rust*.6)*(1-under*.30);
#undef PAINT_OX
return c;"""
def painted(path, more):
    m = must(LIB.load_asset(NIGHT + path), path); EDIT.delete_all_material_expressions(m); m.set_editor_property("two_sided", True); m.set_editor_property("tangent_space_normal", True); vc = node(m, ue.MaterialExpressionVertexColor); K = ue.MaterialSamplerType
    t = lambda k, kind: tex(m, must(LIB.load_asset(NIGHT + "Render/T_painted_" + k), k), kind)
    n = custom(m, PAINT, 3, "PAINT", more=(("Rough", 1), ("Nrm", 3), ("Occ", 1)), UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), T=(vc, "RGB"), A=(vc, "A"), P=(node(m, ue.MaterialExpressionWorldPosition), ""), Gn=(node(m, ue.MaterialExpressionVertexNormalWS), ""),
               Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), C=t("C", K.SAMPLERTYPE_COLOR), M=t("M", K.SAMPLERTYPE_MASKS), Nm=t("N", K.SAMPLERTYPE_NORMAL), Grit=tex(m, MAP["Grit"]), Rain=rain(m), Truth=look(m, "Truth"), More=const(m, more))
    for o, p in (("", "BASE_COLOR"), ("Rough", "ROUGHNESS"), ("Nrm", "NORMAL"), ("Occ", "AMBIENT_OCCLUSION")): prop(m, n, o, p)
    prop(m, *const(m, 0), "METALLIC"); prop(m, *const(m, .5), "SPECULAR")
if want("M_Metal"): painted("Render/M_Metal", 0)
if want("M_Rust"): painted("Maps/M_Rust", 1)

# ---- old painted plaster --------------------------------------------------------------------------
# For rooms the camera goes close to. Three things lie on each other and each answers light in its own way: the last coat of oil paint with the
# skin a roller left and a worn gloss, an older coat below it, and chalky plaster where both have let go. Edges are cut by fine grit and stay
# crisp from a hand's width. Nothing repeats: it is made in place, along the wall. Vertex alpha 255 a neglected wall, 0 a kept one.
OLDWALL = NOISE + PIXEL + """
float up=step(.7,abs(N.z));float2 A2=normalize(float2(-N.y,N.x)+float2(1e-5,0));float3 Sx=up>.5?float3(1,0,0):float3(A2,0),Sy=up>.5?float3(0,1,0):float3(0,0,1);float3 q=P+(float3(n.V(P/37+40),n.V(P/37+60),n.V(P/37+80))-.5)*34+(float3(n.V(P/11+13),n.V(P/11+33),n.V(P/11+53))-.5)*7;float2 w=float2(dot(P,Sx),dot(P,Sy));
float4 k1=Grit.SampleLevel(GritSampler,w/84.,clamp(log2(max(px*12.2,1e-3))+.2,0,9)),k2=Grit.SampleLevel(GritSampler,w.yx/21.+.31,clamp(log2(max(px*48.8,1e-3))+.2,0,9));k2.rg=k2.gr;
float age=saturate(A),b1=n.V(q/131),b2=n.V(q/43+5),b3=n.V(q/14+9),b4=n.V(q/5.2+2);float e=1.1,e4=.5;
float2 gb=float2(n.V((q+Sx*e)/14+9),n.V((q+Sy*e)/14+9))-b3,gc=float2(n.V((q+Sx*e4)/5.2+2),n.V((q+Sy*e4)/5.2+2))-b4;
float m=b1*.42+b2*.26+b3*.20+b4*.12+(k1.b-.5)*.055+(k2.b-.5)*.030;float th=lerp(.80,.615,age),sw=.006+saturate(px*1.5)*.06;
float off=smoothstep(th-sw,th+sw,m),bare=smoothstep(th+.045-sw,th+.045+sw,m+(k1.a-.5)*.03),soft=smoothstep(th-.10,th,m)*(1-off);
float run=up>.5?0:smoothstep(.60,.84,n.V(float3((w.x+(b2-.5)*5)/8.5,w.y/120,3))*.56+n.V(float3((w.x+(b2-.5)*5)/2.3,w.y/60,8))*.24+b1*.26)*lerp(.35,1,age);
float crack=smoothstep(.0026+px*.016,.0008,abs(n.V(P/71+(float3(n.V(P/9+3),n.V(P/9+23),n.V(P/9+43))-.5)*.11+(k1.b-.5)*.012+21)-.5))*smoothstep(.50,.66,b2*.6+b1*.4)*saturate(1.3-px*3)*lerp(.4,1,age);
float2 cell=w/float2(61,53),ci=floor(cell),cf=(cell-ci-.5)*float2(61,53);float hx=n.H(float3(ci,7)),hy=n.H(float3(ci,19)),hz=n.H(float3(ci,31));float2 hole=cf-float2(hx-.5,hy-.5)*float2(38,32);float fill=up>.5?0:step(.84,hz)*smoothstep(1.,.72,length(hole*float2(1,1.25))/(1.1+hx*1.9)+(b4-.5)*.9+(k1.b-.5)*.8);
float hand=smoothstep(.50,.74,n.V(q/float3(29,29,23)+51)*.60+n.V((q+(k1.b-.5)*3)/float3(4.3,4.3,6.1)+71)*.20+b1*.12);float chalk=smoothstep(.45,.70,b2*.5+b1*.5),touch=smoothstep(.55,.80,n.V(q/float3(47,47,61)+17)*.8+k1.a*.2);
float3 tl=T*(T*(T*.305306+.682171)+.012523);float lum=dot(tl,float3(.21,.72,.07));
float3 coat=tl*lerp(.90,1.06,b2)*(1+(k1.b-.5)*.10);coat*=lerp(float3(1,1,1),float3(.74,.60,.42),run*.55);coat=lerp(coat,lerp(coat,float3(lum,lum,lum)*1.15,.35),chalk*.5);coat*=lerp(1,.90,touch);coat*=lerp(float3(1,1,1),float3(.86,.82,.76),hand*.75);coat=lerp(coat,lerp(float3(.46,.44,.40),coat,.55),fill*.6);coat*=lerp(1,.84,soft);
float3 older=lerp(tl*.62,float3(.115,.150,.118)*(.55+lum),.65)*lerp(.85,1.12,k1.a);float3 chalky=lerp(float3(.265,.235,.190),float3(.43,.40,.35),saturate(.5+(k2.b-.5)*1.3+(b4-.5)*.6))*lerp(1,.80,run);
float3 c=lerp(lerp(coat,older,off),chalky,bare);c*=1-crack*.72;
Rough=lerp(.40+chalk*.20+(k1.a-.5)*.10+run*.12-touch*.10-hand*.07+fill*.30+soft*.08,.66+(k1.a-.5)*.12,off);Rough=clamp(lerp(Rough,.92+(k2.a-.5)*.10,bare),.22,1);Rough=lerp(Rough,.9,crack*.8);
// the roller's skin on the paint, sand in the plaster, and the thickness of the coats at every edge
float2 way=gb*.20/e*14+gc*.12/e4*5.2+(k1.rg-.5)*.35;way/=sqrt(max(dot(way,way),1e-5));float rimA=4*off*(1-off),rimB=4*bare*(1-bare),near=saturate(1.25-px*2.2);
float2 lean=way*(rimA*.30+rimB*.40)*near-(k2.rg*2-1)*lerp(.055,.42,bare)*near-(k1.rg*2-1)*lerp(.040,.22,bare)*saturate(1.4-px)-gb*.10*(1-bare)-gc*.05;
Nrm=normalize(N+Sx*lean.x+Sy*lean.y);Occ=lerp(1,saturate(.50+k2.b),bare*.7)*(1-.35*rimA*near)*(1-crack*.5);return max(c,float3(.018,.017,.016));"""
if want("M_OldPlaster"):
    path = BASE + "/M_OldPlaster"; m = fresh("M_OldPlaster", tangent_space_normal=False, used_with_instanced_static_meshes=True, used_with_nanite=True); vc = node(m, ue.MaterialExpressionVertexColor)
    n = custom(m, OLDWALL, 3, "OLDWALL", more=(("Rough", 1), ("Nrm", 3), ("Occ", 1)), T=(vc, "RGB"), A=(vc, "A"), P=(node(m, ue.MaterialExpressionWorldPosition), ""), N=(node(m, ue.MaterialExpressionVertexNormalWS), ""), Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), Grit=tex(m, MAP["Grit"]))
    for o, p in (("", "BASE_COLOR"), ("Rough", "ROUGHNESS"), ("Nrm", "NORMAL"), ("Occ", "AMBIENT_OCCLUSION")): prop(m, n, o, p)
    save(m)

for row in TABLE + METRO:
    if want(row[0]): save(dress(*row))
if want("Town/M_Yard"): save(dress("Town/M_Yard", G, 96, .30, .14, .75, .42, .26, YARD))
FLOOR = dict(YARD); FLOOR["colour"] = YARD["colour"].replace("float3(.46,.43,.38),float3(.62,.57,.49)", "float3(.34,.31,.27),float3(.52,.46,.38)")
if want("NextIteration/M_forrest_ground_03"): save(dress("NextIteration/M_forrest_ground_03", "Soil", 122, .80, .14, .80, .50, .30, FLOOR))
# The scanned ground of the finished maps already has its relief; it only needs the weather and the glow.
WILD = dict(YARD); WILD["colour"] = "c*=lerp(1,.50,mud)*lerp(1,.42,pond);"
if want("Props/M_ForestGround"): save(dress("Props/M_ForestGround", "Soil", 122, .30, .10, .40, .20, .16, WILD))
if want("M_SnowDeep"):
    m = dress("Props/M_SnowDeep", "Crystal", 96, .34, .08, .20, .06, .08, {"rough": "float spark=smoothstep(.45,.9,d0.a)*saturate(1.2-px/.73);r=lerp(r,.10,spark);"})
    m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
    prop(m, colour(m, .30, .46, .66)[0], "", "SUBSURFACE_COLOR"); prop(m, const(m, .42)[0], "", "OPACITY"); save(m)
if want("Town/M_Cobble"): save(dress("Town/M_Cobble", G, 58, .17, .14, .55, .20, .14, {"ripples": 1}))
if want("Blackwood/M_Asphalt"): save(dress("Blackwood/M_Asphalt", G, 46, .46, .24, .60, .30, .18, {"ripples": 1}))
for p in [p for p in ("M_Macadam", "M_Road") if want(p)]: save(dress(p, G, 50, .40, .14, .55, .24, .14, {"ripples": 1}))

# ---- light through surfaces ------------------------------------------------------------------
# Snow glows from inside, and single crystals catch the torch.
if want("M_Snow"):
    m = dress("Maps/M_Snow", "Crystal", 96, .62, .10, .30, .10, .10, {"rough": "float spark=smoothstep(.45,.9,d0.a)*saturate(1.2-px/.73);r=lerp(r,.10,spark);"})
    m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_SUBSURFACE)
    prop(m, colour(m, .30, .46, .66)[0], "", "SUBSURFACE_COLOR"); prop(m, const(m, .42)[0], "", "OPACITY"); save(m)
# Cloth, tents, weeds and needles let light through to the far side.
if want("M_Cloth"):
    m = dress("Maps/M_Cloth", "Weave", 26, .22, .08, .35, .16, .10); m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    b, o = old(m, "BASE_COLOR", None); prop(m, custom(m, "return C*float3(1.0,.80,.58)*.62;", 3, C=(b, o)), "", "SUBSURFACE_COLOR"); save(m)
if want("M_PineNeedles"):
    m = must(LIB.load_asset(NIGHT + "NextIteration/Pines/M_PineNeedles"), "needles"); m.set_editor_property("shading_model", ue.MaterialShadingModel.MSM_TWO_SIDED_FOLIAGE)
    b, o = old(m, "BASE_COLOR", None); prop(m, custom(m, "return C*float3(.80,1.0,.42)*.85;", 3, C=(b, o)), "", "SUBSURFACE_COLOR"); save(m)
# The grey card of SurfaceTest.cpp: left what the vertex colour 128 arrives as, right above .502 and below .216. Whichever half vanishes is the truth.
if want("M_Card"):
    m = fresh("M_Card", two_sided=True); prop(m, custom(m, "return UV.x<.5?T:(UV.y<.5?float3(.502,.502,.502):float3(.216,.216,.216));", 3, UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), T=(node(m, ue.MaterialExpressionVertexColor), "RGB")), "", "BASE_COLOR")
    prop(m, *const(m, 1), "ROUGHNESS"); prop(m, *const(m, 0), "SPECULAR"); save(m)
# ---- things, and people's clothes ---------------------------------------------------------------
# Models move and are seen from a hand's width, so their detail sticks to them. Enamel and paint: a film with the faint skin of a brush or a
# spray gun, rubbed bright where hands go. The printed sheets, leather, wood and cloth of the sets share one master.
# enamel and bakelite are smooth, scratches made them look hammered; brass and steel keep a breath of them. Spare 0: as before, 1: mended
if want("M_Set"): save(dress("Sets/M_Set", M, 24, .035, .07, .10, .05, .04, extra={"relief": "k0*=lerp(1,lerp(.25,1,smoothstep(.50,.85,R)),Calm);", "needs": ("Calm",)}, local=True))
# The photograph behind this paint is of a wall that peels all over, and its relief lay on sound paint as well: a locker looked like crumpled foil.
# ill and eat are the same sums as in Pipeline/Props/materials.py own("Paint"): how sick the paint is, and where rust has come through. Keep them alike. lift: a narrow seam round the rust.
# Sound paint: smooth, a few round dents from knocks, and edges rubbed down to the steel (bend: how sharply the surface turns, 1/cm; a car roof is .02, a folded sheet 1 to 3). Spare 0: as before, 1: mended.
MEND = """
#define F4(p) (n.V(p)*.5+n.V((p)*2.13+3)*.27+n.V((p)*4.31+7)*.15+n.V((p)*9.1+1)*.08)
float bend=(length(ddx(G))+length(ddy(G)))/max(px,.01);
BRANCH if(Calm>0){g*=lerp(1,.65,Calm);float wb=F4(W/95),wf=F4(W/21),wg=F4(W/5),hid=1-A,run=F4(float3((W.x*.71+W.y*.70)/9,W.z/110,3))*(1-saturate(N.z));
 float ill=wb*.50+wf*.30+wg*.14+hid*.34+run*.16+Rust*.24-.06,eat=smoothstep(.70,.80,ill),lift=smoothstep(.67,.77,ill);
 u=normalize(float3(u.xy*lerp(1,max(eat,lift*.8),Calm),u.z));
 float3 e=q/29;float3 id=floor(e);float h1=n.H(id+3);if(h1>.74){float3 o=frac(e)-.5-(float3(n.H(id+11),n.H(id+23),n.H(id+37))-.5)*.4;float r1=length(o)/(.16+.14*frac(h1*37));g+=o/max(length(o),.01)*r1*smoothstep(1,.55,r1)*1.5*Calm*(1-eat);}
 float worn=smoothstep(.12,.45,bend)*smoothstep(.56,.70,d.b*.45+wg*.30+wf*.25)*(1-eat)*Calm;
 c=lerp(c,float3(.15,.155,.16)*(.7+.6*d.b),worn*.75);Rough=lerp(Rough,.40,worn*.8);}
"""
if want("M_Own_Paint"): save(dress("Props/M_Own_Paint", M, 46, .07, .14, .18, .08, .08, extra={"relief": MEND, "needs": ("W", "A", "Rust", "Calm")}, local=True))
if want("M_Own_Dark"): save(dress("Props/M_Own_Dark", G, 40, .12, .12, .30, .12, .08, local=True))
if want("M_Own_Rubber"): save(dress("Props/M_Own_Rubber", G, 30, .10, .10, .30, .12, .06, local=True))
if want("M_Own_Fabric"): save(dress("Props/M_Own_Fabric", "Weave", 9, .40, .06, .40, .14, .08, local=True))
if want("M_Prop"): save(dress("Props/M_Prop", G, 52, .10, .10, .20, .08, .06, local=True))
# Clothes: threads from close by, a soft edge where loose fibres catch the light, never a shine. Run again after Pipeline/Cast/import.py.
def clothes(path, threads, relief):
    m = must(LIB.load_asset(NIGHT + path), path); before = layer_of(m); base, ro, no = old(m, "BASE_COLOR", colour(m, .2, .2, .2)), old(m, "ROUGHNESS", const(m, .8)), old(m, "NORMAL", colour(m, 0, 0, 1))
    n = custom(m, NOISE + PIXEL + """
float4 d=Tex.SampleLevel(TexSampler,UV*Turns,clamp(log2(max(px*1024*Turns/165.,1e-3))+.2,0,9)),d2=Tex.SampleLevel(TexSampler,UV.yx*Turns*.31+.4,clamp(log2(max(px*1024*Turns*.31/165.,1e-3))+.2,0,9));
float cloth=1-(1-smoothstep(.58,.68,R))*smoothstep(1.12,1.30,In.r/max(In.g,.001)),near=saturate(1.4-px/.16)*cloth;float3 u=normalize(In_N); // skin: smooth and reddish; wet cloth is smooth too, but not reddish
u.xy=u.xy*1.0-((d.rg*2-1)*.8+(d2.rg*2-1)*.35)*Relief*near;Nrm=normalize(u);
float rim=1-saturate(dot(V,G));rim*=rim;rim*=rim;float3 c=In*(1+(d.b-.5)*.55*near)*(1+(d2.b-.5)*.20*cloth);c+=(In*.55+.008)*rim*smoothstep(.5,.75,R)*cloth;
float lum=dot(c,float3(.21,.72,.07));c*=min(1,.75/max(lum,.01));c=max(c,float3(.018,.017,.017));
Rough=clamp(lerp(R,lerp(.74,.96,saturate((R-.45)*2)),smoothstep(.40,.55,R)*cloth)+(d2.a-.5)*.10*cloth,.1,1);Occ=AO*lerp(1,saturate(.45+d.b),.5*near);return c;""", 3, "SURFACE2", more=(("Rough", 1), ("Nrm", 3), ("Occ", 1)), In=base, R=ro, In_N=no, AO=old(m, "AMBIENT_OCCLUSION", const(m, 1)),
        UV=(node(m, ue.MaterialExpressionTextureCoordinate), ""), V=(node(m, ue.MaterialExpressionCameraVectorWS), ""), G=(node(m, ue.MaterialExpressionVertexNormalWS), ""), Depth=(node(m, ue.MaterialExpressionPixelDepth), ""), Tex=tex(m, MAP["Weave"]), Turns=const(m, threads), Relief=const(m, relief))
    for o, p in (("", "BASE_COLOR"), ("Rough", "ROUGHNESS"), ("Nrm", "NORMAL"), ("Occ", "AMBIENT_OCCLUSION")): prop(m, n, o, p)
    for x in before: EDIT.delete_material_expression(m, x)
    return m
if want("M_CastBody") and LIB.does_asset_exist(NIGHT + "Cast/M_CastBody"): save(clothes("Cast/M_CastBody", 15., .30))
if ONLY: ue.log("SURFACE PASS COMPLETE"); raise SystemExit(0) # the skin of the infected, weather and smoke below are their own affair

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
