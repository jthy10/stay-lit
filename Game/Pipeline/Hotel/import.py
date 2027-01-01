"""Bring the hotel's models into the engine: /Game/Night/Hotel/P_<name> with materials MI_<slot> beside them.
STAYLIT_HOTEL=<folder with out/, set/ and raw/> [STAYLIT_ONLY=h_bed,h_door] [STAYLIT_NEW=1 keeps what is there]
UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file> -nullrhi -unattended
Parents are the prop materials in /Game/Night/Props (Pipeline/Props/materials.py). Ends with HOTEL COMPLETE <made> <failed>."""
import json, os, re, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__)); IN=os.environ.get("STAYLIT_HOTEL","D:/StayLitCampaign/hotel/models").replace("\\","/"); OUT,SET,RAW=IN+"/out",IN+"/set",IN+"/raw"
BASE,PROPS="/Game/Night/Hotel","/Game/Night/Props"; TMP=BASE+"/Incoming"; LIB,TOOLS,EDIT=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(),ue.MaterialEditingLibrary
only=[s for s in os.environ.get("STAYLIT_ONLY","").split(",") if s]; LIB.make_directory(BASE)
def bring(file,base,name,save=False):
    t=ue.AssetImportTask(); t.filename=file; t.destination_path=base; t.destination_name=name; t.automated=t.replace_existing=True; t.save=save; TOOLS.import_asset_tasks([t]); return [LIB.load_asset(p) for p in t.imported_object_paths]
fresh=set()
def texture(file,name,kind):
    path=f"{BASE}/T_{name}_{kind}"
    if path in fresh or (os.environ.get("STAYLIT_NEW") and LIB.does_asset_exist(path)): return LIB.load_asset(path)
    t=bring(file,BASE,f"T_{name}_{kind}")[0]
    if kind=="Nor": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb",False); t.set_editor_property("flip_green_channel",True); t.set_editor_property("lod_group",ue.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
    if kind=="Arm": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb",False)
    LIB.save_loaded_asset(t); fresh.add(path); return t
made={}
def instance(name,parent,textures={},scalars={},twosided=False):
    if name in made: return made[name]
    path=f"{BASE}/MI_{name}"; mi=LIB.load_asset(path) if LIB.does_asset_exist(path) else TOOLS.create_asset("MI_"+name,BASE,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew())
    p=LIB.load_asset(f"{PROPS}/{parent}")
    if not p: raise RuntimeError("no parent "+parent)
    EDIT.set_material_instance_parent(mi,p)
    for k,t in textures.items(): EDIT.set_material_instance_texture_parameter_value(mi,k,t)
    for k,v in scalars.items(): EDIT.set_material_instance_scalar_parameter_value(mi,k,v)
    if twosided: o=mi.get_editor_property("base_property_overrides"); o.set_editor_property("override_two_sided",True); o.set_editor_property("two_sided",True); mi.set_editor_property("base_property_overrides",o)
    EDIT.update_material_instance(mi); LIB.save_loaded_asset(mi); made[name]=mi; return mi
# How much dust and staining the shared material lays over each surface. Clean cloth and glass stay clean.
DIRT=dict(Mirror=0.,PrintLarge=.05,PrintTall=.05,PrintWide=.05,Linen=.10,Terry=.10,Porcelain=.10,Enamel=.15,Lacquer=.08,Shade=.15,Plated=.12,Gilt=.20,Brass=.22,Steel=.22,Stave=.5,Timber=.4,Canvas=.3)
OWN=dict(Paint=dict(Rust=.10),Chrome=dict(Rust=.10),Fabric={},Dark={},Glass={},Lamp={})   # tinted by vertex colour
def slot(name):
    if name in OWN: return instance(name,"M_Own_"+name,{},OWN[name])
    f={k:f"{SET}/{name}_{k}.png" for k in ("Diff","Nor","Arm")}
    if not os.path.exists(f["Diff"]): raise RuntimeError("no surface for slot "+name)
    return instance(name,"M_Prop",{k:texture(p,name,k) for k,p in f.items() if os.path.exists(p)},dict(Dirt=DIRT.get(name,.25)))
def scanned(src):
    """the materials of a Poly Haven model, by name"""
    d=json.load(open(f"{RAW}/{src}/{src}.gltf")); res={}
    for m in d["materials"]:
        n=m["name"]; p=m.get("pbrMetallicRoughness",{}); uri=lambda t: d["images"][d["textures"][t["index"]]["source"]]["uri"] if t else None
        if m.get("alphaMode")=="BLEND": continue     # panes were taken out by scans.py
        tx={}
        for k,u in (("Diff",uri(p.get("baseColorTexture"))),("Nor",uri(m.get("normalTexture"))),("Arm",uri(p.get("metallicRoughnessTexture")))):
            if not u: continue
            f=f"{RAW}/{src}/{u}"; stem=os.path.splitext(os.path.basename(u))[0]; packed=f"{SET}/{stem}_Arm.png"    # roughness alone, packed by textures.py
            tx[k]=texture(packed if k=="Arm" and os.path.exists(packed) else f,re.sub(r"\W","_",re.sub(r"_(diff|nor_gl|arm|rough)_[12]k$","",stem)),k)
        res[re.sub(r"\W","_",n)]=instance(re.sub(r"\W","_",n),"M_Prop",tx,dict(Dirt=.2),m.get("alphaMode")=="MASK")
    return res
sources=json.load(open(OUT+"/sources.json")); done=0; bad=[]
def take(name):
    path=f"{PROPS if name.startswith('piece_') else BASE}/P_{name}"   # the parts of the Zappp! lie with the props the scenes hold
    if os.environ.get("STAYLIT_NEW") and LIB.does_asset_exist(path): return
    mesh=[o for o in bring(f"{OUT}/{name}.glb",TMP,name) if isinstance(o,ue.StaticMesh)]
    if len(mesh)!=1: raise RuntimeError(f"{len(mesh)} meshes")
    mesh=mesh[0]; mats=scanned(sources[name]) if name in sources else None
    for i,s in enumerate(mesh.get_editor_property("static_materials")):
        key=str(s.get_editor_property("imported_material_slot_name"))
        if key in ("None",""): key=s.get_editor_property("material_interface").get_name()
        k=re.sub(r"\W","_",key); short=re.sub(r"_\d+$","",k)
        want=(mats.get(k) or mats.get(short)) if mats else slot(key if key in OWN or os.path.exists(f"{SET}/{key}_Diff.png") else short)
        if not want: raise RuntimeError(f"no material for slot {key}, have {list(mats)}")
        mesh.set_material(i,want)
    n=mesh.get_editor_property("nanite_settings"); n.set_editor_property("enabled",True); mesh.set_editor_property("nanite_settings",n); b=mesh.get_editor_property("body_setup")
    if b: b.set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    if LIB.does_asset_exist(path): LIB.delete_asset(path)
    if not LIB.rename_loaded_asset(mesh,path): raise RuntimeError("rename")
    LIB.save_loaded_asset(mesh,False); q=mesh.get_bounding_box(); ue.log("HOTEL IN %s X %.0f..%.0f Y %.0f..%.0f Z %.0f..%.0f"%(name,q.min.x,q.max.x,q.min.y,q.max.y,q.min.z,q.max.z))
for name in [l.split(";")[0] for l in open(HERE+"/props.txt") if l.strip() and l[0]!="#"]:
    if only and name not in only: continue
    try: take(name); done+=1
    except Exception as e: bad.append(name); ue.log_error("HOTEL FAILED %s %s"%(name,e))
LIB.delete_directory(TMP); ue.log("HOTEL COMPLETE %d %s"%(done,bad or "none failed"))
