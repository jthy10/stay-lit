"""Import the prepared props: textures, one material instance per source material, one Nanite mesh each.
STAYLIT_PROPS=<prepared folder> STAYLIT_PROPS_RAW=<raw folder> STAYLIT_PART=0/2 [STAYLIT_ONLY=a,b]"""
import json, os, re, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__)); OUT,RAW=os.environ["STAYLIT_PROPS"],os.environ["STAYLIT_PROPS_RAW"]
part,parts=map(int,os.environ.get("STAYLIT_PART","0/1").split("/")); only=os.environ.get("STAYLIT_ONLY"); only=only.split(",") if only else None
BASE="/Game/Night/Props"; LIB,TOOLS,EDIT=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(),ue.MaterialEditingLibrary
TMP=BASE+"/Incoming%d"%part
def bring(file,base,name,save=True):
    t=ue.AssetImportTask(); t.filename=file; t.destination_path=base; t.destination_name=name; t.automated=t.replace_existing=True; t.save=save; TOOLS.import_asset_tasks([t]); return [LIB.load_asset(p) for p in t.imported_object_paths]
props=[l.rstrip("\n").split(";") for l in open(HERE+"/props.txt") if l.strip() and l[0]!="#"]
first={}
for r in props: first.setdefault(r[1],r[0])
# group by source so shared textures stay in one process
jobs=[r for r in props]; srcs=sorted({r[1] for r in props}); jobs=[r for r in props if srcs.index(r[1])%parts==part]
own=[(f[4:-4],None) for f in sorted(os.listdir(OUT)) if f.startswith("own_")] if part==0 else []
def look(src,mats):
    """material name -> instance"""
    d=json.load(open(f"{RAW}/{src}/{src}.gltf")); res={}
    for m in d["materials"]:
        n=m["name"]; p=m.get("pbrMetallicRoughness",{}); uri=lambda t: d["images"][d["textures"][t["index"]].get("source",0)]["uri"] if t else None
        c,a,nn=uri(p.get("baseColorTexture")),uri(p.get("metallicRoughnessTexture")),uri(m.get("normalTexture"))
        safe=re.sub(r"\W","_",n)
        if re.search(r"glass|bulb|water",n) and (m.get("alphaMode")=="BLEND" or not c or "KHR_materials_transmission" in m.get("extensions",{})) or not c: res[n]=LIB.load_asset(BASE+("/M_Own_Lamp" if re.search("bulb|flame",n) else "/M_Own_Glass")); continue
        path=f"{BASE}/MI_{safe}"
        if LIB.does_asset_exist(path): res[n]=LIB.load_asset(path); continue
        tx={}
        for k,u in (("Diff",c),("Nor",nn),("Arm",a)):
            if not u: continue
            tn="T_"+re.sub(r"_(diff|nor_gl|arm)_1k|_(diff|nor_gl|arm)_2k","",re.sub(r"\W","_",os.path.splitext(os.path.basename(u))[0]))+"_"+k
            if not LIB.does_asset_exist(BASE+"/"+tn):
                t=bring(f"{RAW}/{src}/{u}",BASE,tn,False)[0]
                if k=="Nor": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_NORMALMAP); t.set_editor_property("srgb",False); t.set_editor_property("flip_green_channel",True); t.set_editor_property("lod_group",ue.TextureGroup.TEXTUREGROUP_WORLD_NORMAL_MAP)
                if k=="Arm": t.set_editor_property("compression_settings",ue.TextureCompressionSettings.TC_MASKS); t.set_editor_property("srgb",False)
                LIB.save_loaded_asset(t)
            tx[k]=LIB.load_asset(BASE+"/"+tn)
        mi=TOOLS.create_asset("MI_"+safe,BASE,ue.MaterialInstanceConstant,ue.MaterialInstanceConstantFactoryNew()); EDIT.set_material_instance_parent(mi,LIB.load_asset(BASE+"/M_Prop"))
        for k,t in tx.items(): EDIT.set_material_instance_texture_parameter_value(mi,k,t)
        LIB.save_loaded_asset(mi); res[n]=mi
    return res
done=0
def take(name,src):
    global done
    objs=bring(f"{OUT}/{name}.glb",TMP,name,False); mesh=[o for o in objs if isinstance(o,ue.StaticMesh)]
    if len(mesh)!=1: raise RuntimeError(f"{name}: {len(mesh)} meshes")
    mesh=mesh[0]; mats=look(src,None) if src else None
    for i,s in enumerate(mesh.get_editor_property("static_materials")):
        slot=str(s.get_editor_property("imported_material_slot_name")); mi=s.get_editor_property("material_interface"); key=slot if slot not in ("None","") else mi.get_name()
        want=(mats.get(key) or mats.get(re.sub(r"_(\d+)$",r".\1",key)) or mats.get(re.sub(r"_\d+$","",key)) or next((v for k,v in mats.items() if re.sub(r"\W","_",k)==re.sub(r"\W","_",key)),None)) if mats else LIB.load_asset(BASE+"/M_Own_"+key)
        if not want: raise RuntimeError(f"{name}: no material for slot {key}, have {list(mats or [])}")
        mesh.set_material(i,want)
    n=mesh.get_editor_property("nanite_settings"); n.set_editor_property("enabled",True); mesh.set_editor_property("nanite_settings",n)
    b=mesh.get_editor_property("body_setup")
    if b: b.set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
    path=f"{BASE}/P_{name}"
    if LIB.does_asset_exist(path): LIB.delete_asset(path)
    if not LIB.rename_loaded_asset(mesh,path): raise RuntimeError("rename "+name)
    LIB.save_loaded_asset(mesh,False); bb=mesh.get_bounding_box(); done+=1
    ue.log("PROP IN %s X %.0f..%.0f Y %.0f..%.0f Z %.0f..%.0f"%(name,bb.min.x,bb.max.x,bb.min.y,bb.max.y,bb.min.z,bb.max.z))
for row in jobs+[(n,None) for n,_ in own]:
    name,src=row[0],row[1]
    if only and name not in only: continue
    if os.environ.get("STAYLIT_NEW") and LIB.does_asset_exist(f"{BASE}/P_{name}"): continue
    try: take(name,src)
    except Exception as e: ue.log_error("PROP FAILED %s %s"%(name,e))
LIB.delete_directory(TMP); ue.log("PROPS COMPLETE %d"%done)
