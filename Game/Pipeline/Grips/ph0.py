import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from hand import *
import numpy as np
z=np.load(__import__('os').environ['GRIPS']+'/scene/receiver.npz');A,o=z['A'],z['o'];h=Hand('Fields',1);m=body('Fields');ix={b.replace('Bip01 ',''):i for i,b in enumerate(m['bones'])};at=m['at'];H=at[ix['Head']]
sh,el,wr=at[ix['R UpperArm']]-H,at[ix['R Forearm']]-H,at[ix['R Hand']]-H;L1,L2=np.linalg.norm(el-sh),np.linalg.norm(wr-el);rest=-un(h.elbow)
def arm(Q,w,sw,tilt=8,up=(1.5,-.3,1.)):
    T=rod([1,0,0],tilt);Q=T@A@Q;w=T@(A@w+o);s=sh+np.array(up);d=w-s;L=np.linalg.norm(d);u=d/L;k=(L1*L1-L2*L2+L*L)/(2*L);hg=np.sqrt(max(0,L1*L1-k*k));p=np.array([.25,.1,-1.]);p=un(p-u*(p@u));p=rod(u,sw)@p;e=s+u*k+p*hg;f=un(w-e);a=un(e-s);g=Q.T@f;return np.degrees([np.arccos(np.clip(f@(Q@rest),-1,1)),np.arctan2(a[1],-a[2]),np.arctan2(a[0],-a[2])]),T.T@p,g,(T@A).T@f,e,w,Q
if __name__=='__main__':
    print('L',L1,L2,'sh',sh,'rest forearm in hand',rest.round(2),'F',h.F,'L',h.L.round(2))
    for roll in (0,15,30,45,60):
        for beta in (-20,0,15,30):
            r,b=np.radians([roll,beta]);N=np.array([np.sin(r),np.cos(r),0]);F=np.array([-np.cos(r),np.sin(r),0]);F=F*np.cos(b)+np.array([0,0,1])*np.sin(b);Q=xz(F,N)@xz(h.F,h.N).T;w=np.array([0,-3,0])-N*3.2-Q@(h.F*h.size*.85)
            print(roll,beta,'  '.join('%d: bend %.0f out %.0f'%(s,*arm(Q,w,s)[0][:2]) for s in (-30,-15,0,15,30,45,60)))
