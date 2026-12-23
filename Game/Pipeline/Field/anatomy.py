import bpy,math,mathutils,os,struct,numpy as np
from mathutils import Vector,Matrix
root=os.path.dirname(os.path.abspath(__file__))
def write(out,mat,joint,verts,tri,col=0xffffff):
 out.write(struct.pack('<iii4Bi',1,mat,joint,col>>16,(col>>8)&255,col&255,255,len(verts)))
 out.write(np.asarray(verts,dtype='<f4').tobytes());out.write(struct.pack('<i',len(tri)));out.write(np.asarray(tri,dtype='<i4').tobytes())
def uv(q,u,v):
 return ((q%2+.013+.974*max(0,min(1,u)))/2,(q//2+.013+.974*max(0,min(1,v)))/2)
def getmodel(name):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.fbx(filepath=os.path.join(root,name+'.fbx'),use_anim=False)
 return next(o for o in bpy.context.scene.objects if o.type=='MESH')
def data(o):
 m=o.matrix_world
 return [(m@v.co*100,(m.to_3x3()@v.normal).normalized()) for v in o.data.vertices]
face=getmodel('Face')
vertices=data(face)
polys=[(p.material_index,tuple(p.vertices)) for p in face.data.polygons if p.material_index in [0,1,3,4] and min(vertices[i][0].z for i in p.vertices)>143]
for kind in range(5):
 female=kind in [1,3]
 with open(os.path.join(root,'skull%d.dat'%kind),'wb') as out:
  for mat in [0,1,3,4]:
   indices=[];v=[];lookup={}
   for material,ids in polys:
    if material!=mat:continue
    for i in ids:
     if i not in lookup:
      (x,y,z),(a,b,c)=vertices[i]
      # Pin the two measured orbital centres and lips to the two portrait patches.
      U=(.522 if female else .512)+x*(.0427 if female else .047)
      V=(.35 if female else .317)+(160.75-z)*(.038 if female else .0415)
      if V<.022:V=.022+(.022-V)*.62
      fade=max(0,min(1,(y+6.5)/5))
      if z<149:fade=max(fade,min(1,(149-z)/3))
      if mat==0:
       U+=((.17 if female else .42)+.08*math.sin(x*.31)-U)*fade
       V+=(.036+.16*((z-143)/30)-V)*fade
      if mat==1:U=.5+x*.03;V=.646+.008*(154-z)
      if mat in [3,4]:U=(.361 if x<0 else .658)+.016*(x-math.copysign(3.18,x));V=.318+(160.75-z)*.024
      z1=149.1+(z-147.4)*1.09
      # Subtle variations in cheek width and jaw.
      w=[1.05,.92,1.0,1.01,1.15][kind]
      pos=(2.05-y*1.025,-x*w,z1)
      lookup[i]=len(v)
      v.append((*pos,-b,-a,c,*uv(0 if mat else int(female),U,V)))
     indices.append(lookup[i])
   if indices:write(out,7,2,v,indices,0xf2ebe8 if mat!=1 else 0xb3a280)
body=getmodel('Body');points=data(body)
arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
for side,bone in [('l',6),('r',10)]:
 def joint(s):return arm.matrix_world@arm.data.bones[s+'_'+side].head_local*100
 elbow=joint('lowerarm'); wrist=joint('hand');direction=(wrist-elbow).normalized()
 rotation=direction.rotation_difference(Vector((0,0,-1)))
 pos=[rotation@(p-elbow) for p,n in points]
 ids=[];lookup={};v=[]
 for f in body.data.polygons:
  if not all(pos[i].z<2 and math.hypot(pos[i].x,pos[i].y)<13 and pos[i].z>-50 for i in f.vertices):continue
  for i in f.vertices:
   if i not in lookup:
    x,y,z=pos[i];a,b,c=rotation@points[i][1]
    lookup[i]=len(v)
    v.append((1-y,22*(-1 if side=='l' else 1)-x,107+z*1.12,-b,-a,c,*uv(0,.48+x*.019,.035+.147*(.5+.5*math.cos(z*.23+y*.21)))))
   ids.append(lookup[i])
 print('FOREARM',side,len(v),min(q[2] for q in v))
 with open(os.path.join(root,'arm%d.dat'%bone),'wb') as out:write(out,7,bone,v,ids,0xcdb8b0)
for num,name in enumerate(['dead_tree_trunk_02','coast_land_rocks_02','old_military_crate','concrete_road_barrier','old_tyre']):
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=os.path.join(root,name,'mesh.gltf'))
 obj=max((x for x in bpy.context.scene.objects if x.type=='MESH'),key=lambda o:len(o.data.vertices))
 bpy.context.view_layer.objects.active=obj
 if len(obj.data.polygons)>7200:
  mod=obj.modifiers.new('Game','DECIMATE')
  mod.ratio=7200/len(obj.data.polygons)
  bpy.ops.object.modifier_apply(modifier=mod.name)
 points=data(obj)
 coords=np.array([list(p) for p,n in points]);lo=coords.min(axis=0);hi=coords.max(axis=0)
 center=(lo+hi)/2;center[2]=lo[2]
 obj.data.calc_loop_triangles()
 uvs=obj.data.uv_layers.active.data
 ids=[];v=[];lookup={}
 for f in obj.data.loop_triangles:
  for index,j in zip(f.vertices,f.loops):
   u,t=uvs[j].uv;key=(index,u,t)
   if key not in lookup:
    p,n=points[index];x,y,z=np.asarray(p)-center
    lookup[key]=len(v)
    v.append([x,-y,z,n.x,-n.y,n.z,u,1-t])
   ids.append(lookup[key])
 print('PROP',name,hi-lo,len(ids)//3)
 with open(os.path.join(root,name+'.dat'),'wb') as out:write(out,18+num,0,v,ids)

