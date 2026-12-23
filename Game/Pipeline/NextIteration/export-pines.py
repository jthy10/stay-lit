import bpy,os
out=os.environ['STAYLIT_PINE_EXPORT']
for variant in 'abc':
    obj=bpy.data.objects['pine_tree_01_'+variant+'_LOD2']
    bpy.ops.object.select_all(action='DESELECT')
    obj.hide_set(False); obj.hide_viewport=False; obj.select_set(True)
    bpy.context.view_layer.objects.active=obj
    bpy.ops.export_scene.gltf(filepath=os.path.join(out,'Pine_'+variant+'.glb'),use_selection=True,export_format='GLB',export_apply=True)
