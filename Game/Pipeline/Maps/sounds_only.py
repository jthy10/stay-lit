"""Bring in the soundscapes alone. UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi"""
import glob, os, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__)); BASE="/Game/Night/Maps/Audio"
for f in sorted(glob.glob(HERE+"/Sounds/*.wav")):
    n=os.path.basename(f)[:-4]
    if ue.EditorAssetLibrary.does_asset_exist(BASE+"/"+n): continue
    t=ue.AssetImportTask(); t.filename=f; t.destination_path=BASE; t.destination_name=n; t.automated=t.replace_existing=t.save=True; ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); s=ue.EditorAssetLibrary.load_asset(BASE+"/"+n)
    s.set_editor_property("looping",n in ("Winch","Carrier","TunnelWind","ElectricHum","TunnelDrip","DreadLow","DreadStrings","DreadDrums","DreadRise","HordeNear","HordeFar","LastOne","BossBed","Boss3Low","Boss3Hot","Boss4Low","Boss4Hot","Boss5Low","Boss5Hot","Boss6Low","Boss6Hot")); ue.EditorAssetLibrary.save_loaded_asset(s); ue.log("SOUND IN "+n)
ue.log("SOUNDS COMPLETE")
