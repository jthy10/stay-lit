"""Bring in only the sounds named in TRANSIT_ONLY (commas), from Pipeline/Transit/Sounds into /Game/Night/Transit/Audio, same names. Like Pipeline/Transit/sounds_only.py, which takes them all."""
import os, unreal as ue
HERE="C:/Users/jthy1/StayLitNext/Game/Pipeline/Transit/Sounds"; BASE="/Game/Night/Transit/Audio"; n_in=0
for n in os.environ.get("TRANSIT_ONLY","Board_6,Boss_6,Last_6,Arrive_6").split(","):
    t=ue.AssetImportTask(); t.filename=HERE+"/"+n+".wav"; t.destination_path=BASE; t.destination_name=n; t.automated=t.replace_existing=t.save=True; ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); s=ue.EditorAssetLibrary.load_asset(BASE+"/"+n)
    s.set_editor_property("looping",False); ue.EditorAssetLibrary.save_loaded_asset(s); n_in+=1; ue.log("SOUND IN %s %.2f s"%(n,s.get_editor_property("duration")))
ue.log("SOUNDS COMPLETE %d"%n_in)
