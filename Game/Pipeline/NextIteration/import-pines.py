"""Import the three CC0 pine variants with masked foliage and Nanite."""
import os, unreal as u
lib=u.EditorAssetLibrary
base='/Game/Night/NextIteration/Pines'
lib.make_directory(base)
for variant in 'abc':
    name='Pine_'+variant
    path=base+'/'+name
    if lib.does_asset_exist(path): lib.delete_asset(path)
    task=u.AssetImportTask()
    task.filename=os.path.join(os.environ['STAYLIT_NEXT_MESH_CACHE'],name+'.glb')
    task.destination_path=base
    task.destination_name=name
    task.automated=True
    task.save=True
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    meshes=[lib.load_asset(p) for p in task.imported_object_paths]
    meshes=[m for m in meshes if isinstance(m,u.StaticMesh)]
    if len(meshes)!=1: raise RuntimeError('Expected one mesh '+name)
    mesh=meshes[0]
    bounds=mesh.get_bounding_box()
    u.log('PINE BOUNDS '+str(bounds))
    settings=mesh.get_editor_property('nanite_settings')
    settings.set_editor_property('enabled',True)
    mesh.set_editor_property('nanite_settings',settings)
    for slot in mesh.get_editor_property('static_materials'):
        mat=slot.material_interface
        u.log('PINE MATERIAL '+str(mat.get_name()))
    path=base+'/'+name
    if mesh.get_path_name().split('.')[0]!=path:
        if not lib.rename_loaded_asset(mesh,path): raise RuntimeError('Rename failed '+name)
    lib.save_loaded_asset(mesh)
    u.log('PINE READY '+name)
lib.save_directory(base,only_if_is_dirty=False,recursive=True)
u.log('PINES COMPLETE')

exec(compile(open(os.path.join(os.path.dirname(__file__),'import-surfaces.py'),encoding='utf-8').read(),'import-surfaces.py','exec'))
