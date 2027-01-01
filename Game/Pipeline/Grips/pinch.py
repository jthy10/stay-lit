"""Key and note between thumb and fingers, in cinema's form. Right hand."""
import sys,pickle;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from hand import *;from things import thing,S as SETS;from sdf import Field;from bake import quat;from kit import picture,save,glb
V=lambda *a:np.array(a,float);O=__import__('os').environ['GRIPS']+'/out/';h=Hand('Fields',1);I3=np.eye(3)
q4=lambda v:'{'+','.join('%.4ff'%x for x in v)+'}'
def pose(a):return [None]+[dict(ang=np.array(a[f],float),spread=float(a[f][3]) if len(a[f])>3 else 0.) for f in range(4)]
def fit(G):
    for g in G[1:]:g['ang']=g['ang'][:3]
    return G
def finish(n,src,M,c_hand,c_thing,G,thumb,th0,P=None,T=None,h_=.12,t_=.16,views=None,soft=None):
    """M: the thing's axes in the hand, as columns. c_hand and c_thing are the same point"""
    Q=M.T;w=c_thing-Q@c_hand;D=Field(P,T,h=h_,t=t_,name=None);best=None
    for s in range(4):
        g=Grip(h,D,dict(thumb=thumb,thumb0=th0,grab=8));G[0]=g.thumb(Q,w,G,seed=s+1)
        if best is None or G[0]['cost']<best['cost']:best=G[0]
    G[0]=best;R=h.turns(G);X=h.skinned(R)@Q.T+w;d=D(X);pads=[round(float(np.sort(d[h.pads[f][2]])[:4].mean()),2) for f in range(5)];own=[round(float(d[np.isin(h.own,(1+3*f,2+3*f,3+3*f))].min()),2) for f in range(5)]
    print('##',n,'thumb cost %.2f'%best['cost'],best['q'].round(),'pads',pads,'nearest skin of each finger',own,'palm %.2f'%d[h.own==0].min());mid=(P.min(0)+P.max(0))/2
    open(O+'held_%s.txt'%n,'w').write('// %s: middle, turn, joints (right hand, as FHeldShape)\nFVector(%s),FQuat(%s),{\n%s}\n'%(n,','.join('%.3f'%x for x in Q.T@(mid-w)),','.join('%.5f'%x for x in quat(Q.T)),',\n'.join('  {'+','.join(q4(quat(R[f,j])) for j in range(3))+'}' for f in range(5))))
    c=(X[np.isin(h.own,range(1,16))].mean(0)*2+c_thing)/3;Xh=X@Q-w@Q;Ph=P@Q-w@Q;ch=c@Q-w@Q # drawn in the hand's space: fingers up
    save(O+'held_%s.png'%n,np.concatenate([picture([(Ph,T,(.42,.46,.52) if n=='key' else (.80,.78,.70)),(Xh,h.T,(.80,.56,.46))],ch+V(*e),ch,views or 19,(400,400),up=(0,1,0)) for e in ((60,5,6),(30,5,55),(0,8,-60),(-20,5,60))],1))
def skin_hand(G):
    G=[dict(first=I3,ang=np.zeros(3))]+G[1:];return h.skinned(h.turns(G))
def key():
    P,T=thing('arsenal_key');G=pose([(40,64,40),(52,74,44),(60,76,44),(62,72,42)]);X=skin_hand(G);i=(h.own==5)|(h.own==6);J=X[(h.Wall[:,5]>.3)&(h.Wall[:,6]>.3)].mean(0);q=X[i];near=q[np.linalg.norm((q-J)[:,1:],axis=1)<.7]
    top=near[:,0].max();c=np.array([top+.17,J[1],J[2]]);M=np.stack([h.N,h.F,h.L],1);M=M@rod((0,0,1),-18) # the shank a little down
    b=P[(P[:,1]<-2.5)&(P[:,1]>-5.6)&(abs(P[:,0])<1.6)];print('bow z',b[:,2].min(),b[:,2].max(),'det',np.linalg.det(M));cz=(b[:,2].max()+.05)/2
    finish('key','arsenal_key',M,c,V(0,-4.,cz),G,(V(0,-4.,b[:,2].max()),2.),(0,0,0,20,20),P,T)
def note():
    P,T=thing('note');V_,I_,j=glb(SETS+'note.glb');G=pose([(54,12,4),(58,14,5),(64,40,20),(66,52,28)]);X=skin_hand(G);R=h.turns([dict(first=I3,ang=np.zeros(3))]+G[1:])
    c=(X[h.pads[1][2]].mean(0)+X[h.pads[2][2]].mean(0))/2;n=sum(un(np.cross(R[f,0]@R[f,1]@R[f,2]@h.hinge[f,2],X[h.own==3+f*3].mean(0)-X[h.own==2+f*3].mean(0))) for f in (1,2));n=un(n);print('front of the paper in the hand',n.round(2))
    l=X[h.pads[1][2]].mean(0)-X[h.pads[2][2]].mean(0);u=un(h.L*.9+un(X[h.own==6].mean(0)-X[h.own==5].mean(0)));u=un(u-n*(u@n));M=np.stack([np.cross(u,n),u,n],1);k=P[(abs(P[:,0]-2)<2.5)&(P[:,1]<-4)];z=k[:,2].mean();print('paper there z',z,'det',np.linalg.det(M))
    finish('note','note',M,c,V(2,-5.6,z-.03),G,(V(2,-5.4,z+.1),2.),(0,0,0,20,20),P,T,h_=.2,t_=.22,views=27)
if __name__=="__main__":[globals()[a]() for a in sys.argv[1:]]
