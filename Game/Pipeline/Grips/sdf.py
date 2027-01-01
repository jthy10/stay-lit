"""Signed distance to a thing (negative inside), on a grid, from its real triangles. Small holes are closed. Centimetres, engine directions."""
import numpy as np, os
from views import gun
def samples(P,T,step=.1):
    A,B,C=P[T[:,0]],P[T[:,1]],P[T[:,2]];n=np.ceil(np.maximum(np.maximum(np.linalg.norm(B-A,axis=1),np.linalg.norm(C-A,axis=1)),np.linalg.norm(C-B,axis=1))/step).astype(int).clip(1,400);out=[P]
    for k in np.unique(n):
        q=n==k;i,j=np.meshgrid(np.arange(k+1),np.arange(k+1));m=i+j<=k;u,v=i[m]/k,j[m]/k;X=A[q][:,None]*(1-u-v)[None,:,None]+B[q][:,None]*u[None,:,None]+C[q][:,None]*v[None,:,None];out.append(X.reshape(-1,3))
    X=np.concatenate(out);_,i=np.unique(np.round(X/step*1.5).astype(int),axis=0,return_index=True);return X[i]
def edt(f,h,r):
    """f: squared distance seeds; lower envelope along each axis, up to r cells"""
    for ax in range(3):
        g=f.copy();n=f.shape[ax]
        for d in range(1,min(r,n-1)+1):
            a=[slice(None)]*3;b=[slice(None)]*3;a[ax]=slice(d,None);b[ax]=slice(None,-d);c=(d*h)**2
            g[tuple(a)]=np.minimum(g[tuple(a)],f[tuple(b)]+c);g[tuple(b)]=np.minimum(g[tuple(b)],f[tuple(a)]+c)
        f=g
    return f
class Field:
    def __init__(s,P,T,h=.2,t=.32,pad=3.2,name=None):
        f=__import__('os').environ['GRIPS']+'/guns/sdf_%s.npz'%name
        if name and os.path.exists(f): z=np.load(f);s.lo,s.h,s.D=z['lo'],float(z['h']),z['D'];return
        X=samples(P,T);s.h=h;s.lo=P.min(0)-pad;n=np.ceil((P.max(0)+pad-s.lo)/h).astype(int)+1;f2=np.full(n,1e6,np.float32);I=np.round((X-s.lo)/h).astype(int);R=3
        for dx in range(-R,R+1):
            for dy in range(-R,R+1):
                for dz in range(-R,R+1):
                    J=I+(dx,dy,dz);d=((J*h+s.lo-X)**2).sum(1).astype(np.float32);np.minimum.at(f2,tuple(J.T),d)
        d=np.sqrt(edt(f2,h,14)).clip(0,4);free=d>t;O=np.zeros_like(free);O[0]=O[-1]=True;O[:,0]=O[:,-1]=True;O[:,:,0]=O[:,:,-1]=True;O&=free
        while True: # what can be reached from outside
            n0=O.sum()
            for _ in range(8):
                Q=O.copy()
                for ax in range(3): a=[slice(None)]*3;b=[slice(None)]*3;a[ax]=slice(1,None);b[ax]=slice(None,-1);Q[tuple(a)]|=O[tuple(b)];Q[tuple(b)]|=O[tuple(a)]
                O=Q&free
            if O.sum()==n0:break
        g=np.where(O,(d-t)**2*0,1e6).astype(np.float32);g=np.sqrt(edt(g,h,14)).clip(0,4);s.D=np.where(O,d,t-g+h*.5*0).astype(np.float32)
        if name:np.savez_compressed(f,lo=s.lo,h=h,D=s.D)
    def __call__(s,X):
        q=(X-s.lo)/s.h;n=np.array(s.D.shape);off=np.linalg.norm(np.maximum(0,np.maximum(-q,q-(n-1.001)))*s.h,axis=-1);q=q.clip(0,n-1.001);i=q.astype(int);f=q-i;D=s.D;o=0
        for a in (0,1):
            for b in (0,1):
                for c in (0,1):o=o+D[i[...,0]+a,i[...,1]+b,i[...,2]+c]*np.where(a,f[...,0],1-f[...,0])*np.where(b,f[...,1],1-f[...,1])*np.where(c,f[...,2],1-f[...,2])
        return o+off
if __name__=='__main__':
    import sys
    for g in sys.argv[1:]:
        P,T,_=gun(g);F=Field(P,T,name='g'+g);print(g,F.D.shape,'surface error',np.abs(F(samples(P,T,.5))).mean().round(3),'inside',(F.D<0).mean().round(3))
