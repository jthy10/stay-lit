# The gloved hands that hold the tablet, and the fist that breaks it. Run with Blender:
#   blender -b D:/StayLitArsenal/set5.blend --python tablet_hands.py -- <left|right|fist> <out.png> <scale> <samples>
# left and right share the framing of tablet.py, so they lie exactly over tablet.png.
import bpy,bmesh,math,sys,numpy as np
from mathutils import Vector,Matrix
WHAT,OUT,SCALE,SPP=(sys.argv[sys.argv.index('--')+1:]+['right','//hand.png','1','64'][len(sys.argv[sys.argv.index('--')+1:]):])[:4]
SCALE=float(SCALE);SPP=int(SPP);FIST=WHAT=='fist'
arm=next(o for o in bpy.data.objects if o.type=='ARMATURE');view=next(o for o in bpy.data.objects if o.type=='MESH' and any(m.type=='ARMATURE' for m in o.modifiers))
arm.animation_data_clear()
bone={b.name.rsplit('_',1)[0]:b for b in arm.data.bones if b.name.startswith('R_')}
# Every bone hangs straight off the root, so the finger chains are put together here. A bone's own
# Y axis is the hinge of its joint; positive closes the hand. Then a turn about X and Z, in degrees.
if FIST:POSE={'thumb1':(12,0,0),'thumb2':(24,0,0),'thumb3':(38,0,0),
 'point1':(58,0,0),'point2':(72,0,0),'point3':(38,0,0),'middle1':(52,0,0),'middle2':(68,0,0),'middle3':(38,0,0),
 'ring1':(44,0,0),'ring2':(62,0,0),'ring3':(36,0,0),'pink1':(36,0,0),'pink2':(56,0,0),'pink3':(34,0,0)}
else:POSE={'thumb1':(-14,0,0),'thumb2':(-8,0,0),'thumb3':(-6,0,0)}
CHAIN={'thumb1':'wrist','thumb2':'thumb1','thumb3':'thumb2','palm':'wrist','elbow':None,'wrist':None,'arm':None}
for f in ('point','middle','ring','pink'):CHAIN.update({f+'1':'palm' if f in('ring','pink') else 'wrist',f+'2':f+'1',f+'3':f+'2'})
D={}
def delta(n):
    if n is None:return Matrix.Identity(4)
    if n in D:return D[n]
    b=bone['R_'+n];M=b.matrix_local;r=Matrix.Identity(4)
    if n in POSE:y,x,z=POSE[n];r=Matrix.Rotation(math.radians(y),4,'Y')@Matrix.Rotation(math.radians(x),4,'X')@Matrix.Rotation(math.radians(z),4,'Z')
    D[n]=delta(CHAIN[n])@M@r@M.inverted();return D[n]
for n in CHAIN:
    b=bone['R_'+n];arm.pose.bones[b.name].matrix_basis=b.matrix_local.inverted()@delta(n)@b.matrix_local
bpy.context.view_layer.update();dg=bpy.context.evaluated_depsgraph_get()
me=bpy.data.meshes.new_from_object(view.evaluated_get(dg),depsgraph=dg)
gi=[i for i,m in enumerate(me.materials) if m and m.name.split('.')[0]=='gloves'][0]
mine={g.index for g in view.vertex_groups if g.name.startswith('R_')}
upper=next(g.index for g in view.vertex_groups if g.name.startswith('R_arm')) # would leave the picture on the right
bm=bmesh.new();bm.from_mesh(me);dl=bm.verts.layers.deform.active
bmesh.ops.delete(bm,geom=[f for f in bm.faces if f.material_index!=gi],context='FACES')
bmesh.ops.delete(bm,geom=[v for v in bm.verts if not any(k in mine and w>.3 for k,w in v[dl].items()) or (FIST and any(k==upper and w>.5 for k,w in v[dl].items()))],context='VERTS')
bm.to_mesh(me);bm.free()
def at(n):return (delta(n)@bone['R_'+n].matrix_local).translation
S=bpy.context.scene
for o in list(bpy.data.objects):bpy.data.objects.remove(o,do_unlink=True)
hand=bpy.data.objects.new('hand',me);S.collection.objects.link(hand)
for p in me.polygons:p.use_smooth=True
def frame(F,N):F=F.normalized();Z=F.cross(N).normalized();return Matrix((F,Z.cross(F),Z)).transposed().to_4x4()
def area(at_,to,size,power,color,sy=None):
    d=bpy.data.lights.new('a','AREA');d.energy=power;d.color=color;d.size=size
    if sy:d.shape='RECTANGLE';d.size_y=sy
    o=bpy.data.objects.new('a',d);S.collection.objects.link(o);o.location=at_;o.rotation_euler=(Vector(to)-Vector(at_)).to_track_quat('-Z','Y').to_euler()
area((-5,15,15),(0,2,0),16,4200,(.62,.78,1),5);area((17,-7,10),(6,0,0),6,2000,(1,.52,.24));area((-17,1,9),(-7,0,0),4,1100,(.45,.68,1));area((0,9,24),(0,5,0),22,1500,(.8,.9,1),2)
# Black gloves on a dark case need more light than the case did.
for o in S.collection.objects:
    if o.type=='LIGHT':o.data.energy*=2.0
w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.10,.14,.20,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35
c=bpy.data.cameras.new('c');cam=bpy.data.objects.new('c',c);S.collection.objects.link(cam);S.camera=cam;c.sensor_width=36;c.clip_end=200
if FIST:
    K=.42;knuckles=(at('point1')+at('middle1')+at('ring1')+at('pink1'))/4
    hand.matrix_world=Matrix.Translation((0,0,2))@frame(Vector((-.13,.6,-.75)),Vector((-.12,-.8,-.6)))@Matrix.Scale(K,4)@Matrix.Translation(-knuckles)
    cam.location=(0,0,22);c.lens=36*20/9.5;c.shift_x=.5-.42;c.shift_y=-(.5-.38);S.render.resolution_x=S.render.resolution_y=1000
else:
    K=.37;tip=at('thumb3')
    hand.matrix_world=Matrix.Translation((8.27,-1.0,.72))@Matrix.Rotation(math.radians(-36),4,'Z')@frame(Vector((-.12,.72,-.62)),Vector((-1,-.1,.1)))@Matrix.Scale(K,4)@Matrix.Translation(-tip)
    if WHAT=='left':hand.matrix_world=Matrix.Scale(-1,4,(1,0,0))@hand.matrix_world
    # The case itself: hides the fingers behind it and catches the shadow of the thumb.
    for x,y,z,sx,sy,sz in ((0,.15,-.4,17.24,10.02,1.2),)+tuple((s*8.47,-4.24,-.34,.62,1.75,1.36) for s in (-1,1)):
        bpy.ops.mesh.primitive_cube_add(size=1,location=(x,y,z));o=bpy.context.object;o.scale=(sx,sy,sz);o.is_shadow_catcher=True
    cam.location=(0,0,46);c.lens=36*46/19.2;S.render.resolution_x=1920;S.render.resolution_y=1260
S.render.engine='CYCLES';S.cycles.device='CPU';S.cycles.samples=SPP;S.cycles.use_denoising=True;S.render.threads_mode='FIXED';S.render.threads=8;S.render.film_transparent=True;S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast'
S.render.resolution_percentage=int(SCALE*100);S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGBA';S.render.image_settings.compression=90;S.render.filepath=OUT
bpy.ops.render.render(write_still=True)
if not FIST: # nothing of the hand or its shadow may touch the screen
    im=bpy.data.images.load(OUT);W,H=im.size;P=np.empty(W*H*4,np.float32);im.pixels.foreach_get(P);P=P.reshape(H,W,4);a=P[:,:,3]
    x0,x1,y0,y1=[int(v*W/1920) for v in (192,1728,1260-1036,1260-172)];print('OVER SCREEN',int((a[y0:y1,x0:x1]>.5).sum()))
    a[y0:y1,x0:x1]=0;a[a<.012]=0;P[a==0]=0;im.pixels.foreach_set(P.ravel());im.save()
