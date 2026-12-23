import bpy,os
root=os.path.dirname(os.path.abspath(__file__))
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.fbx(filepath=os.path.join(root,'colin_shape_data','colin_anim_dst_facecap.fbx'))
for m in bpy.data.shape_keys:
 print("SHAPES",len(m.key_blocks),[x.name for x in m.key_blocks][:8],m.animation_data.action.frame_range if m.animation_data and m.animation_data.action else None)


import numpy as np
keys=list(m.key_blocks)[1:]
print(','.join(k.name for k in keys))
rows=[]
for i in range(1,1101):
 bpy.context.scene.frame_set(i)
 rows.append([k.value for k in keys])
a=np.asarray(rows,dtype='<f4')
print(a.max(),a.std(),bpy.context.scene.render.fps)
a.tofile(os.path.join(root,"Act.bin"))
