import bpy,sys,os,numpy as np
D='D:/StayLitArsenal/'
for slot,f in (('2','pistol0/out'),('21','pistols/out'),('22','pistols/out'),('23','pistols/out'),('3','out'),('4','out'),('5','out')):
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    bpy.ops.import_scene.fbx(filepath=D+f+'/SM_Carry%s.fbx'%slot)
    P=[];T=[];M=[];n=0
    for o in bpy.data.objects:
        if o.type!='MESH': continue
        m=o.data;m.calc_loop_triangles();w=o.matrix_world
        v=np.array([w@x.co for x in m.vertices]);t=np.array([x.vertices[:] for x in m.loop_triangles])+n;P.append(v);T.append(t);M+= [x.material_index for x in m.loop_triangles];n+=len(v);print('MAT',slot,[q.name for q in m.materials])
    P=np.concatenate(P);T=np.concatenate(T);print('BOX',slot,len(P),P.min(0).round(2),P.max(0).round(2));np.savez(__import__('os').environ['GRIPS']+'/guns/g%s.npz'%slot,P=P,T=T,M=np.array(M))
