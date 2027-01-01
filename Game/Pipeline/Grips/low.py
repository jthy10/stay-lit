import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import sim;from sim import *;import itertools
def nums(q):
    p=q.p;u,f,h=(q.X[p.b[11+i]] for i in range(3));g=lambda a,b:np.degrees(np.arccos(np.clip(nz(a)@nz(b),-1,1)));l=[q.X[p.b[7+i]] for i in range(3)]
    return dict(out=np.degrees(np.arcsin(nz(f-u)[1])),up=h[2]-f[2],lb=g(l[1]-l[0],l[2]-l[1]),rb=g(f-u,h-f),wr=q.tell[1],wl=q.tell[0])
def cost(way,butt,pole,ar):
    c=0;N=[]
    for w,g in (('Fields',5),('Tompkins',3)):
        q=Pose(w,g,place(g,way,butt),blade=12,roll=0,around=ar,pole=pole);n=nums(q);N.append(n);o=lambda v,f,s:(max(0,abs(v)-f)/s)**2
        c+=o(n['out']-19,5,6)+(max(0,1-n['up'])/3)**2+o(n['lb']-72,18,12)+o(n['rb']-98,12,12)
        for W in (n['wr'],n['wl']):c+=o(W[0],70,12)+o(W[1],42,12)+o(W[2],24,8)
    return c,N
if __name__!="__main__":raise SystemExit
B=[]
for pi,ya,ro,bx,by,bz,ar in itertools.product((-28,-38,-48),(-40,-52,-62),(0,14),(8,12),(17,21),(-6,0),(-44,)):
    c,N=cost((pi,ya,ro),(bx,by,bz),(V(0,-.35,-1),V(-.45,.15,-1)),ar);B.append((c,(pi,ya,ro),(bx,by,bz),N))
B.sort(key=lambda b:b[0])
for p in (-28,-38,-48):
    for c,w,b,N in [x for x in B if x[1][0]==p][:3]:print('%.1f'%c,w,b,[{k:np.round(v).tolist() for k,v in n.items()} for n in N])
