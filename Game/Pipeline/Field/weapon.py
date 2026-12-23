import bpy,math,mathutils,os,struct,numpy as np
from mathutils import Vector,Matrix
root=os.path.dirname(os.path.abspath(__file__))
def write(out,mat,joint,verts,tri,col=0xffffff):
 out.write(struct.pack('<iii4Bi',1,mat,joint,col>>16,(col>>8)&255,col&255,255,len(verts)))
 out.write(np.asarray(verts,dtype='<f4').tobytes());out.write(struct.pack('<i',len(tri)));out.write(np.asarray(tri,dtype='<i4').tobytes())


for gun in ['cz','long']:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.gltf(filepath=os.path.join(root,gun+'.glb'))
 with open(os.path.join(root,gun+'.dat'),'wb') as out:
  for o in list(bpy.context.scene.objects):
   if o.type!='MESH':continue
   if gun=='long':
    bpy.context.view_layer.objects.active=o
    mod=o.modifiers.new('Simplify','DECIMATE');mod.ratio=.24
    bpy.ops.object.modifier_apply(modifier=mod.name)
   m=o.data;m.calc_loop_triangles()
   layer=25 if gun=='long' else 23+int('material1' in o.name)
   pts=[];ids=[];lookup={};uv=m.uv_layers.active.data
   for tri in m.loop_triangles:
    row=[]
    for li in tri.loops:
     vi=m.loops[li].vertex_index
     u,v=uv[li].uv
     key=(vi,u,v)
     if key not in lookup:
      vert=m.vertices[vi]
      x,y,z=o.matrix_world@vert.co
      a,b,c=(o.matrix_world.to_3x3()@vert.normal).normalized()
      if gun=='cz':
       pos=(5.6-x*90,(y-.001)*90,z*90+.65,-a,b,c)
      else:
       def basis(x,y,z):
        r=-.948*x+.316*y
        return .985*r+.172*z,.316*x+.948*y+.015*r,.985*z-.172*r
       p,q,r=basis(x,y,z)
       if z<.59 or abs(q+.023)>.067:break
       pos=((p+.173)*86,(q+.023)*86,(r-.772)*86,*basis(a,b,c))
      lookup[key]=len(pts)
      pts.append((*pos,u,1-v))
     row.append(lookup[key])
    if len(row)==3:ids.extend(row)
   if ids:write(out,layer,0,pts,ids);print('EXPORTED',layer,len(ids)//3)

