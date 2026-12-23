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
body=getmodel('Body');points=data(body)
arm=next(o for o in bpy.context.scene.objects if o.type=='ARMATURE')
for side,bone in [('l',6),('r',10)]:
 def joint(s):return arm.matrix_world@arm.data.bones[s+'_'+side].head_local*100
 wrist=joint('hand')
 X=(joint('middle_01')-wrist).normalized()
 Z=(joint('index_01')-joint('pinky_01')).normalized()
 Y=Z.cross(X).normalized()*(-1 if side=='l' else 1)
 Z=(Z-X*X.dot(Z)).normalized()
 def local(p):
  a=p-wrist
  return [X.dot(a),Y.dot(a),Z.dot(a)]

 for rifle in [0,1]:
  left=side=='l';sign=-1 if left else 1
  offset=Vector(([37,-.6,-2.3] if left else [4,0,-4]) if rifle else ([1,-2.2,-3.2] if left else [.3,0,-2.4]))
  pos=[]
  for i,(p,n) in enumerate(points):
   x,y,z=local(p)
   if x< -6 or x>21 or abs(y)>11 or abs(z)>10:pos.append(None);continue
   wt=sum(g.weight for g in body.data.vertices[i].groups if 'thumb' in body.vertex_groups[g.group].name)
   ind=sum(g.weight for g in body.data.vertices[i].groups if 'index' in body.vertex_groups[g.group].name)
   u=max(0,x-7.6);a=min(u*.29,2.55)*(1-wt)*(.57 if not left and ind>.55 else 1)
   f=x-6-u+u*math.cos(a*.58)
   d=(3.3 if not left else 3.7)-y-u*.54*math.sin(a*.93)+u*.25
   if x<0:d-=x*.24;z+=x*.38
   q=Vector([f,sign*d,z])
   if left and rifle:q=Vector([z+f*.15,-3.2*math.cos((x-3)*.214),-3.2*math.sin((x-3)*.214)+y*.43-1])
   pos.append(offset+q)
  ids=[];lookup={};v=[]
  for face in body.data.polygons:
   if any(pos[i] is None for i in face.vertices):continue
   for i in face.vertices:
    if i not in lookup:
     lookup[i]=len(v);x,y,z=local(points[i][0]);v.append([*pos[i],0,0,0,*uv(2,.33+x*.025,.45+z*.041+y*.013)])
    ids.append(lookup[i])
  v=np.array(v);tri=np.array(ids).reshape(-1,3)
  a,b,c=v[tri,:3].transpose(1,0,2)
  normals=np.cross(b-a,c-a)
  if np.sum(a*normals)<0:normals*=-1
  for i in range(3):np.add.at(v[:,3:6],tri[:,i],normals)
  v[:,3:6]/=np.maximum(1e-8,np.linalg.norm(v[:,3:6],axis=1)[:,None])
  with open(os.path.join(root,'mit%d%s.dat'%(rifle,side)),'wb') as out:write(out,9,int(left),v,ids,0x999891)
  print(side,rifle,len(v))

