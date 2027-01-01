"""Contact sheet pictures of finished models. blender -b --factory-startup -P sheet.py -- <glb folder> <picture folder> <set folder> <hdr> name,name [turn in degrees] [size]
Uses the slots' own textures; backs of faces are left out, so a flipped face shows as a hole."""
import bpy, math, os, sys, json
from mathutils import Matrix, Vector
A=sys.argv[sys.argv.index('--')+1:]; SRC,DST,SET,HDR=A[:4]; names=A[4].split(','); spin=float(A[5]) if len(A)>5 else 28; px=int(A[6]) if len(A)>6 else 480; RAW=os.path.dirname(SET.rstrip('/'))+'/raw'
bpy.ops.wm.read_factory_settings(use_empty=True); sc=bpy.context.scene; sc.render.engine='BLENDER_EEVEE_NEXT'; sc.eevee.taa_render_samples=24; sc.eevee.use_raytracing=True; sc.render.resolution_x=sc.render.resolution_y=px; sc.view_settings.view_transform='AgX'; sc.view_settings.exposure=.15
w=bpy.data.worlds.new('w'); sc.world=w; w.use_nodes=True; T=w.node_tree; e=T.nodes.new('ShaderNodeTexEnvironment'); e.image=bpy.data.images.load(HDR); bg=T.nodes['Background']; T.links.new(e.outputs[0],bg.inputs[0]); bg.inputs[1].default_value=.75; m_=T.nodes.new('ShaderNodeMapping'); m_.inputs['Rotation'].default_value[2]=2.6; k_=T.nodes.new('ShaderNodeTexCoord'); T.links.new(k_.outputs['Generated'],m_.inputs[0]); T.links.new(m_.outputs[0],e.inputs[0]); mx=T.nodes.new('ShaderNodeMixRGB'); mx.inputs[0].default_value=.35; mx.inputs[2].default_value=(.55,.55,.55,1); T.links.new(e.outputs[0],mx.inputs[1]); T.links.new(mx.outputs[0],bg.inputs[0])
l=bpy.data.lights.new('s','SUN'); l.energy=2.2; l.angle=.12; s=bpy.data.objects.new('s',l); s.rotation_euler=(.85,.15,-.6); sc.collection.objects.link(s)
fl=bpy.data.meshes.new('f'); fl.from_pydata([(-60,-60,-.002),(60,-60,-.002),(60,60,-.002),(-60,60,-.002)],[],[(0,1,2,3)]); fo=bpy.data.objects.new('f',fl); sc.collection.objects.link(fo); fm=bpy.data.materials.new('floor'); fm.use_nodes=True; fm.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.19,.19,.19,1); fm.node_tree.nodes['Principled BSDF'].inputs['Roughness'].default_value=.9; fl.materials.append(fm)
cam=bpy.data.objects.new('c',bpy.data.cameras.new('c')); cam.data.lens=50; cam.data.clip_end=300; sc.collection.objects.link(cam); sc.camera=cam
OWN=dict(Paint=(.5,.1),Glass=(.06,0),Chrome=(.32,1),Fabric=(.93,0),Dark=(.65,.1),Lamp=(.2,0))
def tex(m,f,colour): n=m.node_tree.nodes.new('ShaderNodeTexImage'); n.image=bpy.data.images.load(f,check_existing=True); n.image.colorspace_settings.name='sRGB' if colour else 'Non-Color'; return n
def dress(m,src):
    name=m.name.split('.')[0]; m.use_nodes=True; t=m.node_tree; t.nodes.clear(); b=t.nodes.new('ShaderNodeBsdfPrincipled'); o=t.nodes.new('ShaderNodeOutputMaterial'); t.links.new(b.outputs[0],o.inputs[0]); m.use_backface_culling=True
    files=None
    if os.path.exists(f'{SET}/{name}_Diff.png'): files=[f'{SET}/{name}_{k}.png' for k in ('Diff','Arm','Nor')]
    elif src:
        d=json.load(open(src)); q=[x for x in d['materials'] if x['name']==m.name or x['name']==name]
        if q:
            q=q[0]; p=q.get('pbrMetallicRoughness',{}); u=lambda z: os.path.dirname(src)+'/'+d['images'][d['textures'][z['index']]['source']]['uri'] if z else ''
            files=[u(p.get('baseColorTexture')),u(p.get('metallicRoughnessTexture')),u(q.get('normalTexture'))]
            if q.get('alphaMode')=='MASK': m.use_backface_culling=False
    if files and files[0]:
        c=tex(m,files[0],True); v=t.nodes.new('ShaderNodeVertexColor'); v.layer_name='Color'; q=t.nodes.new('ShaderNodeMixRGB'); q.blend_type='MULTIPLY'; q.inputs[0].default_value=1; t.links.new(c.outputs[0],q.inputs[1]); t.links.new(v.outputs[0],q.inputs[2]); t.links.new(q.outputs[0],b.inputs['Base Color'])
        if src and files[0].endswith('.png') and not m.use_backface_culling: g=t.nodes.new('ShaderNodeMath'); g.operation='GREATER_THAN'; g.inputs[1].default_value=.4; t.links.new(c.outputs[1],g.inputs[0]); t.links.new(g.outputs[0],b.inputs['Alpha'])
        if os.path.exists(files[1]): a=tex(m,files[1],False); x=t.nodes.new('ShaderNodeSeparateColor'); t.links.new(a.outputs[0],x.inputs[0]); t.links.new(x.outputs[1],b.inputs['Roughness']); '_rough_' in files[1] or t.links.new(x.outputs[2],b.inputs['Metallic'])
        if os.path.exists(files[2]): k=tex(m,files[2],False); nm=t.nodes.new('ShaderNodeNormalMap'); t.links.new(k.outputs[0],nm.inputs[1]); t.links.new(nm.outputs[0],b.inputs['Normal'])
    else:
        v=t.nodes.new('ShaderNodeVertexColor'); v.layer_name='Color'; t.links.new(v.outputs[0],b.inputs['Base Color']); r,k=OWN.get(name,(.5,0)); b.inputs['Roughness'].default_value=r; b.inputs['Metallic'].default_value=k
        if name=='Lamp': t.links.new(v.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.7
        if name in ('Clear','Crystal','Blur'): b.inputs['Alpha'].default_value=.12 if name=='Clear' else .6; b.inputs['Roughness'].default_value=.03
        if name in ('Glow','Screen'): t.links.new(v.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=2.5
        if name not in OWN: print('PLAIN',name)
        if name=='Glass': b.inputs['Alpha'].default_value=.35
srcs=json.load(open(SRC+'/sources.json')) if os.path.exists(SRC+'/sources.json') else {}
for n in names:
    old=set(bpy.data.objects); bpy.ops.import_scene.gltf(filepath=f'{SRC}/{n}.glb'); new=[o for o in bpy.data.objects if o not in old]; me=[o for o in new if o.type=='MESH']
    for o in me:
        for sl in o.material_slots:
            if sl.material: dress(sl.material,f'{RAW}/{srcs[n]}/{srcs[n]}.gltf' if n in srcs else None)
    P=[o.matrix_world@Vector(c) for o in me for c in o.bound_box]; lo=Vector(min(p[i] for p in P) for i in range(3)); hi=Vector(max(p[i] for p in P) for i in range(3)); c=(lo+hi)/2; R=(hi-lo).length/2
    a=math.radians(-90+spin); el=math.radians(17 if hi.z>.35 else 32); d=Vector((math.cos(a)*math.cos(el),math.sin(a)*math.cos(el),math.sin(el))); cam.location=c+d*(R*2.95); cam.rotation_euler=(-d).to_track_quat('-Z','Y').to_euler(); cam.data.clip_start=max(.01,R*.05)
    # SHEET_CAM: other places to look from, x,y,z,to x,to y,to z,lens;...
    for i,V in enumerate(os.environ.get('SHEET_CAM','').split(';')):
        if V: V=[float(x) for x in V.split(',')]; cam.location=V[:3]; cam.rotation_euler=(Vector(V[3:6])-Vector(V[:3])).to_track_quat('-Z','Y').to_euler(); cam.data.lens=V[6]; cam.data.clip_start=.02; sc.render.filepath=f'{DST}/{n}_v{i}.png'; bpy.ops.render.render(write_still=True)
    if os.environ.get('SHEET_CAM'): continue
    sc.render.filepath=f'{DST}/{n}_{int(spin)}.png'; bpy.ops.render.render(write_still=True)
    for o in new: bpy.data.objects.remove(o,do_unlink=True)
    for m in list(bpy.data.materials):
        if m.users==0: bpy.data.materials.remove(m)
    print('SHOT',n,flush=True)
