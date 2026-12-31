"""Bring the coughs in. COUGHS=<output folder of coughs.cjs>, then
    UnrealEditor-Cmd StayLit.uproject -run=pythonscript -script=<this file>
"""
import glob, os
import unreal as ue
LIB, BASE = ue.EditorAssetLibrary, "/Game/Night/Guns/Audio"
files = sorted(glob.glob(os.environ["COUGHS"] + "/Cough[MF][0-2].wav")); tasks = []
for f in files:
    t = ue.AssetImportTask(); t.filename = os.path.abspath(f); t.destination_path = BASE; t.destination_name = os.path.splitext(os.path.basename(f))[0]
    t.automated = t.save = t.replace_existing = True; tasks.append(t)
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)
for t in tasks:
    if not isinstance(LIB.load_asset(BASE + "/" + t.destination_name), ue.SoundWave): raise RuntimeError(t.destination_name)
ue.log("COUGHS COMPLETE {}".format(len(tasks)))
