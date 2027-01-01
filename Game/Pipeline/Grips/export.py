"""Writes GripPoints.inl from the solved grips."""
import pickle,os,sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import numpy as np
from bake import quat
def n(x):
    s=('%.4f'%x).rstrip('0').rstrip('.');return s+'f' if '.' in s else ('0' if s=='-0' else s)
f4=lambda v:','.join(n(x) for x in v);rows=[]
for w in ('Fields','Tompkins'):
    for g in ('0','2','3','4','5','21','22','23','30'):
        p=__import__('os').environ['GRIPS']+'/out/%s_%s.pkl'%(g,w)
        if not os.path.exists(p):continue
        o=pickle.load(open(p,'rb'))
        for a,b in (("front","left"),("low","side")):
            q=__import__('os').environ['GRIPS']+"/out/%s_%s_%s.pkl"%(a,g,w)
            if os.path.exists(q):o[b]=dict(pickle.load(open(q,"rb"))["left"],side=2 if b=="side" else 0)
        for k in ("left","right","side"):
            if k not in o:continue
            r=o[k];R=r['R'].reshape(15,3,3);pull=r.get('pull');I=np.tile(np.eye(3),(3,1,1))
            rows.append(' {TEXT("SK_%s"),%s,%d,{%s},{%s},{%s},{%s},%s},'%(w,g,r.get('side',int(k=='right')),f4(r['w']),f4(quat(r['Q'])),','.join('{%s}'%f4(quat(m)) for m in R),','.join('{%s}'%f4(quat(m)) for m in (I if pull is None else pull)),'false' if pull is None else 'true'))
open(__import__('os').environ['GAME']+'/Source/StayLit/GripPoints.inl','w',newline='\n').write('// Made by Pipeline/Grips/export.py, do not edit: who, gun, hand (0 left, 1 right, 2 left at the side of the gun), wrist, its turn, fifteen finger joints, first finger on the trigger.\n'+'\n'.join(rows)+'\n');print(len(rows),'rows')
