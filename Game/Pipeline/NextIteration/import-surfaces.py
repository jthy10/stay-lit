"""Import authored Blackwood visual geometry with Nanite, retaining Ward collisions."""
import glob
import json
import os
import struct
import unreal as ue

CACHE = os.environ["STAYLIT_NEXT_MESH_CACHE"]
BASE = "/Game/Night/NextIteration/Meshes"
LIB = ue.EditorAssetLibrary
TOOLS = ue.AssetToolsHelpers.get_asset_tools()
EDITOR = ue.get_editor_subsystem(ue.StaticMeshEditorSubsystem)
LAYERS = {0:"Base",6:"Steel",8:"Foundry",11:"Oxide",12:"Macadam",16:"Weapon",18:"Stump",19:"Granite",20:"Ammo",21:"Barrier",22:"Tyre"}

LIB.make_directory(BASE)
for filename in sorted(glob.glob(os.path.join(CACHE, "SM_*.glb"))):
    name = os.path.splitext(os.path.basename(filename))[0]
    layer = name[3:]
    path = BASE + "/" + name
    if LIB.does_asset_exist(path): LIB.delete_asset(path)
    if LIB.does_asset_exist(path):
        mesh = LIB.load_asset(path)
    else:
        task = ue.AssetImportTask()
        task.filename = filename
        task.destination_path = BASE
        task.destination_name = name
        task.automated = True
        task.replace_existing = False
        task.save = False
        TOOLS.import_asset_tasks([task])
        meshes = [LIB.load_asset(p) for p in task.imported_object_paths]
        meshes = [m for m in meshes if isinstance(m, ue.StaticMesh)]
        if len(meshes) != 1:
            raise RuntimeError("Expected one mesh from " + filename)
        mesh = meshes[0]
    with open(filename, "rb") as handle:
        handle.seek(12)
        size, kind = struct.unpack("<II", handle.read(8))
        bounds = json.loads(handle.read(size))["accessors"][0]
    expected_min = [bounds["min"][0]*100, bounds["min"][2]*100, bounds["min"][1]*100]
    expected_max = [bounds["max"][0]*100, bounds["max"][2]*100, bounds["max"][1]*100]
    box = mesh.get_bounding_box()
    actual = [box.min.x,box.min.y,box.min.z,box.max.x,box.max.y,box.max.z]
    expected = expected_min + expected_max
    if any(abs(a-e)>2 for a,e in zip(actual,expected)):
        raise RuntimeError("Coordinate mismatch: {} actual {} expected {}".format(name,actual,expected))
    material_path = "/Game/Night/M_Oxide" if layer=="Original" else "/Game/Night/NextIteration/M_"+layer
    mesh.set_material(0,LIB.load_asset(material_path))
    settings = mesh.get_editor_property("nanite_settings")
    settings.set_editor_property("enabled", True)
    mesh.set_editor_property("nanite_settings", settings)
    if mesh.get_path_name().split(".")[0] != path:
        LIB.rename_loaded_asset(mesh, path)
    LIB.save_loaded_asset(mesh)
    ue.log("BLACKWOOD NANITE: " + name)
ue.log("BLACKWOOD MESHES COMPLETE")
