"""Draws people from a dump of the game (-GripDump) with their real skin and the real gun."""
import sys,json;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import numpy as np
from kit import *;from views import gun,COL
def mat(q):
    x,y,z,w=q;return np.array([[1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w)],[2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w)],[2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)]])
plain=lambda s:''.join(c for c in s.lower() if c.isalnum())
_m={}
def person(who):
    if who not in _m:_m[who]=load(__import__('os').environ['PEOPLE']+'/%s_1.npz'%who)
    return _m[who]
PAL={'Fields':{'body':(.34,.35,.38),'skin':(.80,.56,.46),'hand':(.80,.56,.46)},'Tompkins':{'body':(.25,.33,.45),'skin':(.42,.27,.19),'hand':(.42,.27,.19)}}
def figure(e):
    """everything turned so that the person looks along +x"""
    who=e['who'].replace('SK_','');m=person(who);B={plain(b[0]):b for b in e['bones']};a=np.radians(-e['face']);F=np.array([[np.cos(a),-np.sin(a),0],[np.sin(a),np.cos(a),0],[0,0,1]]);P=m['P'];X=np.zeros_like(P);W=m['W'];left=1-W.sum(1)
    for c in range(W.shape[1]):
        u=W[:,c]>0
        if not u.any():continue
        b=B[plain(m['bones'][c+1])];R=mat(b[2][3:])@mat(b[3][3:]).T;p0=np.array(b[3][:3]);X[u]+=W[u,c:c+1]*(((P[u]@F)-p0)@R.T+np.array(b[2][:3]))
    X+=left[:,None]*(P@F);X=X@F.T;col=np.full((len(m['T']),3),.5);pal=PAL[who];S=m['slots']
    for k,v in (('body',pal['body']),('skin',pal['skin']),('hair',(.1,.07,.05)),('crop',(.1,.07,.05)),('coil',(.05,.04,.03)),('eye',(.9,.9,.9)),('mouth',(.4,.1,.1)),('lash',(.05,.05,.05)),('shell',(.5,.35,.3))):
        if k in S:col[m['M']==S.index(k)]=v
    hn=W[:,[i-1 for i,b in enumerate(m['bones']) if 'Hand' in b or 'Finger' in b]].sum(1)>.55;col[hn[m['T']].all(1)]=pal['hand'];keep=~np.isin(m['M'],[S.index('shell')])
    G,T,M=gun(str(e['look']));g=e['gun'];G=(G@mat(g[3:]).T+np.array(g[:3]))@F.T
    pos={plain(b[0]).replace('bip01',''):F@np.array(b[2][:3]) for b in e['bones']}
    return X,m['T'][keep],col[keep],G,T,COL[M%4]*.55,pos
def views(e,eyes,wide,size,at=None):
    X,T,C,G,GT,GC,pos=figure(e);o=[]
    for v,w in zip(eyes,wide):
        c=np.array([12.,0,118]) if at is None or v[-1]==0 else pos[v[-1]];d=np.array(v[:3],float);q=(np.abs(X[T].mean(1)-c).max(1)<w*.9);q2=(np.abs(G[GT].mean(1)-c).max(1)<w*.9);o.append(picture([(X,T[q],C[q]),(G,GT[q2],GC[q2])],c+d,c,w,size,up=(0,0,1) if abs(d[2])<150 else (1,0,0)))
    return o
if __name__=='__main__':
    D=json.load(open(sys.argv[1]));out=sys.argv[2];rows=[]
    for a in sys.argv[3:]:
        who,look,pose=a.split(',');e=next(x for x in D if x['who']=='SK_'+who and x['look']==int(look) and x['pose']==int(pose));rows.append(np.concatenate(views(e,[(200,0,10,0),(0,-200,10,0),(0,200,10,0),(140,-120,40,0),(0,0,200,0)],[105]*5,(380,430)),1))
    save(out,np.concatenate(rows))
