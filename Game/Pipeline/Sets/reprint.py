"""Bring printed sheets in again whose words have changed, and nothing else: STAYLIT_SETS_TEX=<folder of the textures> SHEETS=Booth,Pub. Same assets, same settings; the materials that use them stay as they are."""
import os, unreal as ue
BASE="/Game/Night/Sets"; SRC=os.environ["STAYLIT_SETS_TEX"]; LIB,TOOLS=ue.EditorAssetLibrary,ue.AssetToolsHelpers.get_asset_tools(); KEEP=("compression_settings","srgb","lod_group","mip_gen_settings","max_texture_size","lod_bias","never_stream","virtual_texture_streaming"); done=0
for n in os.environ["SHEETS"].split(","):
    path=f"{BASE}/T_{n}_Diff"; a=LIB.load_asset(path)
    if not a: ue.log_error("REPRINT no asset "+path); continue
    was={k:a.get_editor_property(k) for k in KEEP}; size=(a.blueprint_get_size_x(),a.blueprint_get_size_y())
    t=ue.AssetImportTask(); t.filename=f"{SRC}/{n}_Diff.png"; t.destination_path,t.destination_name=BASE,f"T_{n}_Diff"; t.automated=t.replace_existing=True; t.save=False; TOOLS.import_asset_tasks([t]); a=LIB.load_asset(path)
    for k,v in was.items():
        if a.get_editor_property(k)!=v: ue.log(f"REPRINT {n} puts back {k}"); a.set_editor_property(k,v)
    if size!=(a.blueprint_get_size_x(),a.blueprint_get_size_y()) or not t.imported_object_paths: ue.log_error(f"REPRINT {n}: other size or nothing came in"); continue
    LIB.save_loaded_asset(a,False); done+=1; ue.log(f"REPRINT {n} {size} {was['compression_settings']}")
ue.log("REPRINT COMPLETE %d"%done)
