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
import re
f=open(os.path.join(root,"Expression.bin"),"wb")
for kind in range(1):
 female=kind in [1,3]
 with open(os.path.join(root,'test%d.dat'%kind),'wb') as out:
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
      weights=[(face.vertex_groups[g.group].name.lower(),g.weight) for g in face.data.vertices[i].groups]
      def wgt(pattern):return min(1,sum(w for n,w in weights if re.search(pattern,n)))
      f.write(struct.pack('<6f',wgt('jaw|chin|lowerlip|liplower|teethlower|tongue'),wgt('upperlid|lidupper|eyelidupper'),wgt('lowerlid|lidlower|eyelidlower'),wgt('brow'),wgt('cheek|nose|lipupper|upperlip'),wgt('corner|mouthstretch')))
      lookup[i]=len(v)
      v.append((*pos,-b,-a,c,*uv(0 if mat else int(female),U,V)))
     indices.append(lookup[i])
   if indices:write(out,7,2,v,indices,0xf2ebe8 if mat!=1 else 0xb3a280)

f.close()
print(np.fromfile(os.path.join(root,"Expression.bin"),dtype='<f4').reshape(-1,6).sum(axis=0))
