"""Ensure cooked Nanite permutations are available for all Blackwood meshes."""
import unreal as ue
LIB=ue.EditorAssetLibrary
EDIT=ue.MaterialEditingLibrary
NANITE=ue.MaterialUsage.MATUSAGE_NANITE
BASE="/Game/Night/Blackwood/Meshes"
for path in LIB.list_assets(BASE,recursive=True,include_folder=False):
    mesh=LIB.load_asset(path)
    if not isinstance(mesh,ue.StaticMesh):
        continue
    mat=mesh.get_material(0)
    if not isinstance(mat,ue.Material):
        raise RuntimeError("Expected base material at "+path)
    if not EDIT.has_material_usage(mat,NANITE):
        try:
            EDIT.set_base_material_usage(mat,NANITE,True)
        except RuntimeError as exc:
            # Headless editor may refuse immediate shader compilation.
            # SetBaseMaterialUsage updates the usage flag before compilation.
            if not EDIT.has_material_usage(mat,NANITE):
                raise
    if not EDIT.has_material_usage(mat,NANITE):
        raise RuntimeError("Failed to enable Nanite usage for "+mat.get_path_name())
    LIB.save_loaded_asset(mat)
    ue.log("NANITE MATERIAL VERIFIED: "+mat.get_path_name())
ue.log("BLACKWOOD NANITE MATERIALS COMPLETE")
