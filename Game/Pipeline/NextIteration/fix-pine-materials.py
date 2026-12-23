"""Enable cooked Nanite and instancing shaders on the imported pine materials."""
import unreal as u
lib=u.EditorAssetLibrary
edit=u.MaterialEditingLibrary
base='/Game/Night/NextIteration/Pines'
for variant in 'abc':
    mesh=lib.load_asset(base+'/Pine_'+variant)
    if not mesh: raise RuntimeError('Missing pine mesh '+variant)
    for index,slot in enumerate(mesh.get_editor_property('static_materials')):
        material=slot.material_interface
        u.log('PINE MATERIAL TYPE '+material.get_class().get_name()+' '+material.get_path_name())
        source=material
        while isinstance(source,u.MaterialInstance):
            source=source.get_editor_property('parent')
        if not isinstance(source,u.Material): raise RuntimeError('Unexpected material '+str(source))
        if not source.get_path_name().startswith('/Game/Night/NextIteration/'):
            dest=base+'/M_Pine_'+variant+'_'+str(index)
            source=lib.load_asset(dest) if lib.does_asset_exist(dest) else lib.duplicate_asset(source.get_path_name(),dest)
            if isinstance(material,u.MaterialInstanceConstant): edit.set_material_instance_parent(material,source)
            else: mesh.set_material(index,source)
        for usage in (u.MaterialUsage.MATUSAGE_NANITE,u.MaterialUsage.MATUSAGE_INSTANCED_STATIC_MESHES):
            if not edit.has_material_usage(source,usage):
                try: edit.set_base_material_usage(source,usage,True)
                except RuntimeError:
                    if not edit.has_material_usage(source,usage): raise
            if not edit.has_material_usage(source,usage): raise RuntimeError('Missing usage '+str(usage))
        lib.save_loaded_asset(source)
        if material!=source: lib.save_loaded_asset(material)
        u.log('PINE MATERIAL READY '+source.get_path_name()+' blend '+str(source.get_editor_property('blend_mode')))
    lib.save_loaded_asset(mesh)
u.log('PINE MATERIALS COMPLETE')
