import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from kit import *
S=__import__('os').environ['SETS']+'/'
def thing(n):
    V,I,j=glb(S+n+'.glb');V=V*100;return np.stack([V[:,0],V[:,2],V[:,1]],1),I
if __name__=='__main__':
    rows=[]
    for n in sys.argv[2:]:
        P,T=thing(n);a,b=P.min(0),P.max(0);c=(a+b)/2;print(n,a.round(1),b.round(1),len(T));w=(b-a).max()*1.25
        rows.append(np.concatenate([picture([(P,T,(.5,.52,.56))],c+np.array(e,float),c,w,(380,380),up=u) for e,u in (((60,0,0),(0,0,1)),((0,60,0),(0,0,1)),((0,0,60),(1,0,0)),((40,40,25),(0,0,1)))],1))
    save(sys.argv[1],np.concatenate(rows))
