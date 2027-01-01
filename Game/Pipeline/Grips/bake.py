"""Solves one gun for one person, both hands, best of several starts; keeps the finger on the trigger as well."""
import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from hand import *;from holds import *;from sdf import Field;from views import *;import pickle
def quat(m):
    t=np.trace(m);q=np.array([m[2,1]-m[1,2],m[0,2]-m[2,0],m[1,0]-m[0,1],1+t])
    if q[3]<.2:
        w,v=np.linalg.eigh(np.array([[m[0,0]-m[1,1]-m[2,2],0,0,0],[m[0,1]+m[1,0],m[1,1]-m[0,0]-m[2,2],0,0],[m[0,2]+m[2,0],m[1,2]+m[2,1],m[2,2]-m[0,0]-m[1,1],0],[m[2,1]-m[1,2],m[0,2]-m[2,0],m[1,0]-m[0,1],t]])/3,UPLO='L');q=v[:,-1]
    return q/np.linalg.norm(q)
def bake(g,who,seeds=(2,5,9),tries=240):
    P,T,M=gun(g);D=Field(P,T,name='g'+g);out={}
    for s,k in ((1,'right'),(0,'left')):
        if k not in GUNS[g]:continue
        D_=D
        if k=='left' and GUNS[g][k].get('round'): # the other hand is already there: this one closes round both
            r=out['right'];n=len(P);i=Hand(who,1);own=np.isin(i.own,range(16))&(i.P[:,1]*i.r>1.5);t=i.T[own[i.T].all(1)];D_=Field(np.concatenate([P,r['X']]),np.concatenate([T,t+n]),name=None)
        h=Hand(who,s);best=None
        for q in seeds:
            G=Grip(h,D_,GUNS[g][k]);r=G.solve(tries,q);c=r['cost']+.6*r['G'][0]['cost']+8*max(0,r['deep']-.45)
            if best is None or c<best[0]:best=(c,r,G)
        c,r,G=best;r['T']=h.T;r['side']=s
        if k=='right' and 'trigger' in GUNS[g]: # the same hand with the finger on the trigger
            G.k=dict(G.k,tips={1:(GUNS[g]['trigger']+V(.55,.35,0),3.)});f=G.finger(1,r['Q'],r['w'],3);r['G'][1]=f;r['pull']=h.turns(r['G'])[1];print('   trigger',f['ang'].round(),'%.2f'%f['cost'])
        out[k]=r
    pickle.dump(out,open(__import__('os').environ['GRIPS']+'/out/%s_%s.pkl'%(g,who),'wb'));return out
if __name__=='__main__':
    for a in sys.argv[1:]:g,w=a.split(',');print('=====',g,w);bake(g,w);print('BAKED',a,flush=True)
