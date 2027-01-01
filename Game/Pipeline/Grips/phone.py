"""The receiver of the telephone, held round the handle. Space: cinema's receiver axes (x across, y to the cheek, z to the earpiece)."""
import sys,os,pickle;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from ph0 import *;from sdf import Field,samples;from kit import glb,picture,save
O=__import__('os').environ['GRIPS']+'/out/'
V,I,_=glb(__import__('os').environ['GRIPS']+'/scene/phone_receiver.glb');V=V*100;PH=np.stack([V[:,0]+8.2,V[:,2]+12.8,V[:,1]-17.85],1);TH_=I
def field():
    f=O+'phone_field.npz'
    if os.path.exists(f):
        z=np.load(f);F=Field.__new__(Field);F.lo,F.h,F.D=z['lo'],float(z['h']),z['D'];return F
    F=Field(PH,TH_,h=.15,t=.24,name=None);np.savez_compressed(f,lo=F.lo,h=F.h,D=F.D);return F
class Face:
    """Signed distance to the skin of the head, from its nearest points and their normals."""
    def __init__(s):
        P=m['P'];t=m['T'][m['M']==m['slots'].index('skin')];HP=(P-H-o)@A;n=np.zeros_like(P);fn=np.cross(HP[t[:,1]]-HP[t[:,0]],HP[t[:,2]]-HP[t[:,0]]);[np.add.at(n,t[:,k],fn) for k in range(3)];n/=np.linalg.norm(n,axis=1)[:,None]+1e-9;sk=np.unique(t);q=P[sk]-H;sk=sk[(q[:,2]>-12)&(q[:,1]>-1)]
        if (n[sk]@(A.T@np.array([0,1,0.]))).mean()<0:n=-n
        FP,FN=HP[sk],n[sk];s.h=.4;s.lo=np.array([-12,-9,-14.]);N=(61,41,71);g=np.stack(np.meshgrid(*[np.arange(k)*s.h for k in N],indexing='ij'),-1).reshape(-1,3)+s.lo;out=[]
        for c in np.array_split(g,60):
            d=((c[:,None]-FP[None])**2).sum(2);k=d.argpartition(6,1)[:,:6];a=np.take_along_axis(d,k,1);w=1/(a+.05);pl=((c[:,None]-FP[k])*FN[k]).sum(2);out.append(np.where((pl*w).sum(1)>0,1,-1)*np.minimum(np.sqrt(a.min(1)),np.abs((pl*w).sum(1)/w.sum(1))+.0*0+np.maximum(np.sqrt(a.min(1))-1.2,0)))
        s.D=np.concatenate(out).reshape(N)
    __call__=Field.__call__
class Hold(Grip):
    """Skin keeps off the cheek as well, but only the handle counts as held."""
    def __init__(s,h,D,spec,face=None):super().__init__(h,D,spec);s.face=face;s.only=False
    def dist(s,Q,w,X,f=0):
        d=s.D(X@Q.T+w);return d if s.face is None else np.minimum(d,np.maximum(s.face(X@Q.T+w)-.12,-9)) if X.shape[1]>20 else d
def spec(roll=45,beta=22,z=0.,sw=25):
    r,b=np.radians([roll,beta]);N=np.array([np.sin(r),np.cos(r),0]);F=np.array([-np.cos(r),np.sin(r),0])*np.cos(b)+np.array([0,0,1])*np.sin(b);Q=xz(F,N)@xz(h.F,h.N).T;C=np.array([0,-3,z]);w=C-N*3.2-Q@(h.F*h.size*.85);f=arm(Q,w,sw)[3]
    return dict(P=C-N*1.32,F=F,N=N,arm=f,cover=.5,free=16,stay=(.5,.5,2),along=.80,over=(N,float(C@N)+.1),thumb=(C+np.array([1.15,-.7,4.6]),.12),wrist=1.6)
def numbers(r,D,face=None,who=h):
    X=r['X'];d=D(X);out=dict(deep=round(float(-d.min()),2));p=np.sort(np.maximum(D(who.P[who.palm]@r['Q'].T+r['w']),0));out['palm half']=round(float(p[:len(p)//2].mean()),2)
    R=r['R'];A_=[np.eye(3)];t=[np.zeros(3)];pads=[]
    for f in range(5):
        row=[]
        for j in range(3):
            i=who.pads[f][j];row.append(round(float(np.sort(d[i])[:4].mean()),2))
        pads.append(row)
    out['pads']=pads
    if face is not None:
        g=face(X);out['cheek']=round(float(g.min()),2)
    return out
def sheet(r,out,head=True,hand=None,col=(.80,.56,.46),wide=19,views=None,parts=()):
    hh=hand or h;X=r['X'];c=np.array([0,-3.,0]);rows=[];hp=(m['P']-H-o)@A;t=m['T'][np.isin(m['M'],[m['slots'].index(k) for k in ('skin','crop','hair')])];t=t[np.abs(hp[t].mean(1)).max(1)<17]
    ph=(PH,TH_,(.16,.17,.20))
    for e in views or ((-60,0,6),(0,-60,6),(60,-10,6),(0,60,6)):rows.append(picture([ph,(X,r['T'],col),*parts],c+np.array(e,float),c,wide,(440,440)))
    if head:
        up=np.array([0,0,1.])@A;hv=lambda v:np.array(v,float)@A
        for e in ((10,60,0),(60,30,0),(30,50,25),(-40,45,-5)):rows.append(picture([ph,(X,r['T'],col),(hp,t,(.66,.47,.39))],c+hv(e),c,30,(440,440),up=up))
    n=4;save(out,np.concatenate([np.concatenate(rows[i:i+n],1) for i in range(0,len(rows),n)]))
if __name__=='__main__':
    D=field();print('field',D.D.shape,'error',np.abs(D(samples(PH,TH_,.4))).mean().round(3));face=Face()
    roll,beta,z=map(float,sys.argv[2:5]);sw=float(sys.argv[5]);G=Hold(h,D,spec(roll,beta,z,sw),face);best=None
    for q in (2,5):
        r=G.solve(150,q);c=r['cost']+.6*r['G'][0]['cost'];
        if best is None or c<best[0]:best=(c,r)
    r=best[1];r['T']=h.T;print(sys.argv[1],'cost %.2f'%best[0],numbers(r,D,face));print('   wrist bend / elbow out',[(s,arm(r['Q'],r['w'],s)[0].round()[:2].tolist()) for s in (0,10,20,30,40)]);pickle.dump(r,open(O+'ph_%s.pkl'%sys.argv[1],'wb'));sheet(r,O+'ph_%s.png'%sys.argv[1])
