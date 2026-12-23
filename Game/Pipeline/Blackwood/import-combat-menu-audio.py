import os
import glob
import unreal as ue

source = os.path.abspath(os.path.join(os.path.dirname(__file__), "../../Content/Ward/CombatAudio"))
base = "/Game/Night/CombatAudio"
assets = ue.EditorAssetLibrary
tools = ue.AssetToolsHelpers.get_asset_tools()
assets.make_directory(base)
for filename in sorted(glob.glob(os.path.join(source, "*.wav"))):
    name = os.path.splitext(os.path.basename(filename))[0]
    target = base + "/" + name
    if name == "MenuTheme" or not assets.does_asset_exist(target):
        task = ue.AssetImportTask()
        task.filename = filename
        task.destination_path = base
        task.destination_name = name
        task.automated = True
        task.save = True
        task.replace_existing = True
        tools.import_asset_tasks([task])
    wave = assets.load_asset(target)
    if not isinstance(wave, ue.SoundWave):
        raise RuntimeError("Sound import failed: " + filename)
    if name == "MenuTheme":
        wave.set_editor_property("looping", True)
    assets.save_loaded_asset(wave)
    ue.log("STAYLIT AUDIO: " + name)
