import glob
import os
import unreal as ue

ROOT=os.path.dirname(os.path.abspath(__file__))
BASE="/Game/Night/Blackwood/Audio"
LIB=ue.EditorAssetLibrary
TOOLS=ue.AssetToolsHelpers.get_asset_tools()
LIB.make_directory(BASE)
for filename in sorted(glob.glob(os.path.join(ROOT,"AudioCooked","*.wav"))):
    name=os.path.splitext(os.path.basename(filename))[0]
    path=BASE+"/"+name
    if LIB.does_asset_exist(path):
        continue
    task=ue.AssetImportTask()
    task.filename=filename
    task.destination_path=BASE
    task.destination_name=name
    task.automated=True
    task.save=True
    TOOLS.import_asset_tasks([task])
    wave=LIB.load_asset(path)
    if not isinstance(wave,ue.SoundWave):
        raise RuntimeError("Sound import failed: "+filename)
    LIB.save_loaded_asset(wave)
    ue.log("BLACKWOOD RECORDING: "+name)
ue.log("BLACKWOOD AUDIO COMPLETE")
