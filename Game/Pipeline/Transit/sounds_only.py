"""Bring in the night train's sounds. UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<abs path> -nullrhi. Replaces what is there."""
import glob, os, unreal as ue
HERE=os.path.dirname(os.path.abspath(__file__)); BASE="/Game/Night/Transit/Audio"; n_in=0
for f in sorted(glob.glob(HERE+"/Sounds/*.wav")):
    n=os.path.basename(f)[:-4]
    t=ue.AssetImportTask(); t.filename=f; t.destination_path=BASE; t.destination_name=n; t.automated=t.replace_existing=t.save=True; ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([t]); s=ue.EditorAssetLibrary.load_asset(BASE+"/"+n)
    s.set_editor_property("looping",n in ("RunIn","RunOut","Idle","Motor")); ue.EditorAssetLibrary.save_loaded_asset(s); n_in+=1; ue.log("SOUND IN %s %.2f s loop %s"%(n,s.get_editor_property("duration"),s.get_editor_property("looping")))
ue.log("SOUNDS COMPLETE %d"%n_in)
