"""Turn downloaded Poly Haven glTF models into clean single meshes for the game.
blender -b --factory-startup -P prepare.py -- <raw folder> <output folder> [part] [parts]
Every model comes out centred, standing on zero, front facing -Y, capped in triangles, with its size in sizes_<part>.txt."""
import bpy, bmesh, os, re, sys
from mathutils import Matrix, Vector
HERE=os.path.dirname(os.path.abspath(__file__))
raw,out,part,parts=(sys.argv[sys.argv.index('--')+1:]+['0','1'])[:4]
rows=[l.rstrip('\n').split(';') for l in open(HERE+'/props.txt') if l.strip() and l[0]!='#'][int(part)::int(parts)]
sizes=[]
for name,src,keep,cap,scale in rows:
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=f'{raw}/{src}/{src}.gltf')
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH' and re.search(keep or '.',o.name)]
    if not obs: raise RuntimeError('no parts for '+name)
    bpy.ops.object.select_all(action='DESELECT')
    for o in bpy.context.scene.objects:
        if o.type=='MESH' and o not in obs: o.hide_set(True)
    for o in obs:
        o.data=o.data.copy(); o.select_set(True)
        if o.data.shape_keys: o.shape_key_clear()
    bpy.context.view_layer.objects.active=obs[0]
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    if len(obs)>1: bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active
    o.data.transform(Matrix.Scale(float(scale or 1),4)@o.matrix_world); o.matrix_world=Matrix.Identity(4)
    o.data.calc_loop_triangles(); n=len(o.data.loop_triangles); cap=int(cap or 9000)
    if n>cap:
        m=o.modifiers.new('d','DECIMATE'); m.ratio=cap/n; bpy.ops.object.modifier_apply(modifier='d')
    lo=[min(v.co[i] for v in o.data.vertices) for i in range(3)]; hi=[max(v.co[i] for v in o.data.vertices) for i in range(3)]
    o.data.transform(Matrix.Translation((-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2])))
    o.name=o.data.name=name
    sizes.append('%s|%s|%.1f|%.1f|%.1f'%(name,src,*[(hi[i]-lo[i])*100 for i in range(3)]))
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb',use_selection=True,export_format='GLB',export_image_format='NONE',export_apply=True)
    print('PROP',sizes[-1],n,[s.material.name for s in o.material_slots],flush=True)
open(f'{out}/sizes_{part}.txt','w').write('\n'.join(sizes)+'\n')
print('PREPARED',len(rows))
