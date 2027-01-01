"""The handle of the pickaxe as the game builds it (UI/MenuStage.inl, Pickaxe), as a mesh like the guns'."""
import os,numpy as np
W=os.environ.get('GRIPS','.');S=.87;n=28;P=[];T=[]
def lathe(pr,z0=0):
    o=len(P);a=np.linspace(0,2*np.pi,n,False)
    for r,z in pr:P.extend([[r*S*np.cos(t),r*S*np.sin(t),(z+z0)*S+9] for t in a])
    for i in range(len(pr)-1):
        for j in range(n):q=o+i*n+j;r=o+i*n+(j+1)%n;T.extend([[q,r,r+n],[q,r+n,q+n]])
lathe([(.01,-30),(2.4,-29.6),(2.9,-27),(2.2,-20),(1.9,0),(2.1,20),(2.7,30),(2.9,37),(.01,37.4)])
for i in range(7):lathe([(2.1,0),(2.7,.4),(2.7,1.7),(2.1,2.1)],-24+i*2.1)
P=np.array(P);P[:,1]*=-1;np.savez(W+'/guns/g0.npz',P=P/100,T=np.array(T)[:,::-1],M=np.zeros(len(T),int))
