"""held.py <name>: a thing of the sets in a right hand, drawn, measured and written in cinema's form."""
import sys,os,pickle;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from hand import *;from things import thing;from sdf import Field;from bake import quat;from kit import picture,save
V=lambda *a:np.array(a,float);O=__import__('os').environ['GRIPS']+'/out/'
def rim(r,z,a):a=np.radians(a);return V(r*np.cos(a),r*np.sin(a),z)
K={ # thing, spec. Engine directions: x ahead, y right, z up, the thing as it stands on a table; the flashlight shines to +x
 'glass':('pub_pint',dict(P=V(0,3.3,7.2),F=V(1,-.05,.05),N=V(.05,-1,0),arm=V(.95,-.15,.27),cover=.4,free=14,stay=(1,1,1.2),along=.80,thumb=(rim(3.6,8.2,242),2),into=(V(0,0,0),3),wide=62,tries=9000,thumb0=(0,0,0,25,35),grab=12)),
 'tin_mug':('tin_mug',dict(P=V(0,3.95,2.6),F=V(1,-.05,.02),N=V(.05,-1,0),arm=V(.95,-.15,.27),cover=.4,free=14,stay=(1,1,.15),along=.80,grab=12,into=(V(0,0,0),3),wide=62,thumb=(rim(4.25,4.9,242),2),tries=9000,thumb0=(0,0,0,15,40)),115),
 'cup':('cup',dict(P=V(0,3.95,2.6),F=V(1,-.05,.02),N=V(.05,-1,0),arm=V(.95,-.15,.27),cover=.4,free=14,stay=(1,1,.15),along=.80,grab=12,into=(V(0,0,0),3),wide=62,thumb=(rim(4.25,4.9,242),2),tries=9000,thumb0=(0,0,0,15,40)),115),
 'handheld':('handheld',dict(P=V(-2.6,2.1,6.2),F=V(.86,.45,.08),N=V(.5,-.86,0),arm=V(.62,.30,.72),cover=.5,free=16,stay=(2,2,1.5),along=.72,grab=14,thumb=(V(-2.9,-2.2,8.6),.8),thumb0=(0,0,0,15,25),tries=5000)),
 'blueprint_roll':('blueprint_roll',dict(P=V(0,-.9,5.7),F=V(.10,.97,-.12),N=V(0,-.12,-1),arm=V(.15,.85,-.50),cover=.5,free=16,stay=(.3,1,1),along=.74,grab=4,thumb=(V(1.8,-3.1,2.4),.8),thumb0=(0,0,0,15,25),tries=5000)),
 'flashlight':('flashlight',dict(P=V(-2.9,1.2,1.2),F=V(.50,.42,-.75),N=V(.1,-.75,-.62),arm=V(.72,.10,-.67),cover=.65,free=18,stay=(1.5,.4,.4),along=.70,over=(V(0,-.8,-.1),.3),web=(V(1.0,.2,2.3),(.3,.6,.6)),thumb=(V(2.0,-1.2,1.5),.2))),
}
def go(n,seeds=(2,5)):
    src,k,*turn=K[n];P,T=thing(src)
    if turn:P=P@rod((0,0,1),turn[0]).T # where the handle points
    f=O+'fld_%s.npz'%n
    D=Field(P,T,h=.18,t=.28,name=None);h=Hand('Fields',1);best=None
    for q in seeds:
        r=Grip(h,D,k).solve(150,q);c=r['cost']+.6*r['G'][0]['cost']
        if best is None or c<best[0]:best=(c,r)
    r=best[1];r.update(T=h.T,P=P,Tt=T,turn=turn[0] if turn else 0);pads=[[round(float(np.sort(D(r['X'])[h.pads[f_][j]])[:4].mean()),2) for j in range(3)] for f_ in range(5)];pp=np.sort(D(h.P[h.palm]@r['Q'].T+r['w']))
    print('##',n,'deepest %.2f'%r['deep'],'pads',pads,'palm within 3 mm',int((pp<.3).sum()),'of',len(pp));pickle.dump(r,open(O+'held_%s.pkl'%n,'wb'))
    R0=rod((0,0,1),turn[0]) if turn else np.eye(3);P0,_=thing(src);mid=(P0.min(0)+P0.max(0))/2;q4=lambda v:'{'+','.join('%.4ff'%x for x in v)+'}'
    open(O+'held_%s.txt'%n,'w').write('// %s: middle, turn, joints (right hand, as FHeldShape)\nFVector(%s),FQuat(%s),{\n%s}\n'%(n,','.join('%.3f'%x for x in r['Q'].T@(R0@mid-r['w'])),','.join('%.5f'%x for x in quat(r['Q'].T@R0)),',\n'.join('  {'+','.join(q4(quat(r['R'][f_,j])) for j in range(3))+'}' for f_ in range(5))))
    c=r['X'][h.own>0].mean(0);save(O+'held_%s.png'%n,np.concatenate([picture([(P,T,(.42,.46,.52)),(r['X'],h.T,(.80,.56,.46))],c+V(*e),c,23,(400,400),up=u) for e,u in (((60,-8,10),(0,0,1)),((6,60,10),(0,0,1)),((-8,-60,8),(0,0,1)),((0,0,60),(1,0,0)))],1))
if __name__=='__main__':go(sys.argv[1])
