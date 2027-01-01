"""The street's three maps cooked at 2048 instead of 4096: about 28 MB less to download. They repeat every 210 cm, so 2048 still gives 9.8 pixels
a centimetre, more than a standing player can see at 1440p. The sources stay at full size; 0 as the number brings them back. No files needed."""
import unreal as ue
for name in ("Color", "Normal", "ARM"):
    t = ue.EditorAssetLibrary.load_asset("/Game/Night/Blackwood/T_Asphalt_" + name)
    if not t: raise RuntimeError("missing T_Asphalt_" + name)
    t.set_editor_property("max_texture_size", 2048); ue.EditorAssetLibrary.save_loaded_asset(t); ue.log("ASPHALT %s max %d" % (name, t.get_editor_property("max_texture_size")))
ue.log("ASPHALT SIZE DONE")
