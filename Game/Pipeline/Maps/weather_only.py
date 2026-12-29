"""Bring in the recorded weather. Set STAYLIT_WEATHER to the folder weather.py wrote, then
UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi"""
import glob, os, unreal as ue
BASE="/Game/Night/Maps/Audio"; LIB=ue.EditorAssetLibrary
for f in sorted(glob.glob(os.environ["STAYLIT_WEATHER"]+"/*.wav")):
    n=os.path.basename(f)[:-4]
    t=ue.AssetImportTask(); t.filename=f; t.destination_path=BASE; t.destination_name=n; t.automated=t.replace_existing=t.save=True; ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); s=LIB.load_asset(BASE+"/"+n)
    if not isinstance(s,ue.SoundWave): raise RuntimeError("Import failed: "+n)
    # The engine repeats a bed itself, to the sample. Thunder plays once.
    s.set_editor_property("looping",not (n[:5]=="Storm" and n[5:].isdigit())); LIB.save_loaded_asset(s)
    ue.log("WEATHER IN %s %.1fs looping %s"%(n,s.get_editor_property("duration"),s.get_editor_property("looping")))
ue.log("SOUNDS COMPLETE")
