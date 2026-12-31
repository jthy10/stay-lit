# The running tunnel repeats its pieces as instances, so every surface on it must allow that.
import unreal as ue
for p in ("/Game/Night/M_Glow","/Game/Night/Maps/M_Grime"):
    m=ue.load_asset(p); m.set_editor_property("used_with_instanced_static_meshes",True)
    ue.log("SOUND IN usage %s saved %s"%(p,ue.EditorAssetLibrary.save_loaded_asset(m,False)))
ue.log("SOUNDS COMPLETE")
