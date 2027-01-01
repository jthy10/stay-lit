"""Bring the models of the story sets into the game: STAYLIT_SETS=<folder with out/*.glb> [STAYLIT_ONLY=a,b], after materials.py. Writes /Game/Night/Sets/P_<name>."""
import os, unreal as ue
BASE="/Game/Night/Sets"; TMP=BASE+"/Incoming"; OUT=os.environ["STAYLIT_SETS"]+"/out"; only=os.environ.get("STAYLIT_ONLY"); only=only.split(",") if only else None
LIB,TOOLS=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(); OWN=("Paint","Glass","Chrome","Fabric","Dark","Lamp"); done=0; look={}
def mat(slot):
    slot=slot.split(".")[0]
    if slot not in look: look[slot]=LIB.load_asset(f"/Game/Night/Props/M_Own_{slot}") if slot in OWN else next((LIB.load_asset(p) for p in (f"{BASE}/MI_{slot}",f"{BASE}/M_{slot}") if LIB.does_asset_exist(p)),None)
    if not look[slot]: raise RuntimeError("no material for slot "+slot)
    return look[slot]
for f in sorted(os.listdir(OUT)):
    n=f[:-4]
    if not f.endswith(".glb") or (only and n not in only): continue
    try:
        t=ue.AssetImportTask(); t.filename=f"{OUT}/{f}"; t.destination_path,t.destination_name=TMP,n; t.automated=t.replace_existing=True; t.save=False; TOOLS.import_asset_tasks([t])
        me=[o for o in (LIB.load_asset(p) for p in t.imported_object_paths) if isinstance(o,ue.StaticMesh)]
        if len(me)!=1: raise RuntimeError("%d meshes"%len(me))
        me=me[0]; clear=False
        for i,s in enumerate(me.get_editor_property("static_materials")):
            slot=str(s.get_editor_property("imported_material_slot_name")); slot=slot if slot not in ("None","") else s.get_editor_property("material_interface").get_name(); me.set_material(i,mat(slot)); clear|=slot.split(".")[0] in ("Clear","Crystal","Blur")
        q=me.get_editor_property("nanite_settings"); q.set_editor_property("enabled",not clear and me.get_num_triangles(0)>300); me.set_editor_property("nanite_settings",q) # glass cannot be Nanite, so models with glass in them are plain
        b=me.get_editor_property("body_setup")
        if b: b.set_editor_property("collision_trace_flag",ue.CollisionTraceFlag.CTF_USE_SIMPLE_AS_COMPLEX)
        path=f"{BASE}/P_{n}"
        if LIB.does_asset_exist(path): LIB.delete_asset(path)
        if not LIB.rename_loaded_asset(me,path): raise RuntimeError("rename")
        LIB.save_loaded_asset(me,False); bb=me.get_bounding_box(); done+=1; ue.log("SET IN %s X %.0f..%.0f Y %.0f..%.0f Z %.0f..%.0f"%(n,bb.min.x,bb.max.x,bb.min.y,bb.max.y,bb.min.z,bb.max.z))
    except Exception as e: ue.log_error("SET FAILED %s %s"%(n,e))
LIB.delete_directory(TMP); ue.log("SETS COMPLETE %d"%done)
