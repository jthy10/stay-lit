"""Poly Haven models fitted to the hotel's sizes: one mesh each, centred, on the floor, front facing -Y.
blender -b --factory-startup -P scans.py -- <output folder> [only,these] ; reads <output folder>/../raw/<asset>/<asset>.gltf
Writes sources.json beside the models, which import.py and sheet.py use to find the textures."""
import bpy, json, os, re, sys
from mathutils import Matrix, Vector
HERE=os.path.dirname(os.path.abspath(__file__)); A=sys.argv[sys.argv.index('--')+1:]; out=A[0]; raw=out+'/../raw'; only=A[1].split(',') if len(A)>1 else None
SIZE={r[0]:[float(x)/100 for x in r[1:4]] for r in (l.strip().split(';') for l in open(HERE+'/props.txt') if l.strip() and l[0]!='#')}
# name: asset, parts to keep, most triangles, quarter turns
ROWS=dict(h_easychair=('modern_arm_chair_01','',9000,0),h_sofa=('sofa_02','',9000,0),h_coffeetable=('modern_coffee_table_01','',6000,1),h_sidetable=('side_table_01','',6000,0),h_dining_chair=('dining_chair_02','',10000,0),
 h_picture_a=('fancy_picture_frame_01','',4000,0),h_picture_b=('hanging_picture_frame_02','',5000,0),h_picture_c=('fancy_picture_frame_02','',14000,0),h_vase=('antique_ceramic_vase_01','',9500,0),h_vase_tall=('brass_vase_01','',9000,0),h_plant_a=('potted_plant_01','',26000,0),h_plant_b=('potted_plant_02','',22000,0))
J=out+'/sources.json'; S=json.load(open(J)) if os.path.exists(J) else {}
for name,(src,keep,cap,quarter) in ROWS.items():
    if only and name not in only: continue
    bpy.ops.wm.read_factory_settings(use_empty=True); bpy.ops.import_scene.gltf(filepath=f'{raw}/{src}/{src}.gltf')
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH' and re.search(keep or '.',o.name)]; total=0
    import bmesh
    for o in obs:   # panes in front of pictures would be opaque in the game
        G=[i for i,sl in enumerate(o.material_slots) if sl.material and sl.material.name.endswith('_glass')]
        if G:
            o.data=o.data.copy(); bm=bmesh.new(); bm.from_mesh(o.data); bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.material_index in G],context='FACES'); bm.to_mesh(o.data); bm.free()
            for i in reversed(G): o.data.materials.pop(index=i)
    for o in obs: o.data=o.data.copy(); o.data.calc_loop_triangles(); total+=len(o.data.loop_triangles)
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs:
        n=len(o.data.loop_triangles); o.select_set(True); bpy.context.view_layer.objects.active=o
        # leaves are single cards: thin them last, the pot and the stem first
        if total>cap: m=o.modifiers.new('d','DECIMATE'); m.ratio=max(.05,cap/total); bpy.ops.object.modifier_apply(modifier='d')
    for o in obs: o.select_set(True)
    bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM')
    if len(obs)>1: bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active; me=o.data; me.transform(Matrix.Rotation(quarter*1.5707963,4,'Z')@o.matrix_world); o.matrix_world=Matrix.Identity(4)
    lo=[min(v.co[i] for v in me.vertices) for i in range(3)]; hi=[max(v.co[i] for v in me.vertices) for i in range(3)]; k=[SIZE[name][i]/(hi[i]-lo[i]) for i in range(3)]
    me.transform(Matrix.Diagonal((*k,1))@Matrix.Translation((-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2]))); o.name=me.name=name; me.calc_loop_triangles()
    for a in list(me.color_attributes): me.color_attributes.remove(a)
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb',use_selection=True,export_format='GLB',export_image_format='NONE',export_apply=True)
    S[name]=src; print('MODEL',name,src,'was',['%.0f'%((hi[i]-lo[i])*100) for i in range(3)],'stretch',['%.2f'%x for x in k],total,'->',len(me.loop_triangles),[s.material.name for s in o.material_slots],flush=True)
json.dump(S,open(J,'w'),indent=1)
