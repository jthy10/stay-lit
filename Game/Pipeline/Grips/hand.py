"""A hand that closes round a thing until its skin touches. Engine directions (x ahead, y right, z up), centimetres.
Everything that goes to the game is in the hand's own canonical axes of Mocap.cpp: fingers along +-y, palm to -z."""
import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import numpy as np
from kit import load
un=lambda v:np.asarray(v,float)/(np.linalg.norm(v)+1e-12)
def rod(ax,deg):
    a=un(ax);t=np.radians(deg);K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]]);return np.eye(3)+np.sin(t)*K+(1-np.cos(t))*K@K
def vec(v):
    d=np.linalg.norm(v);return rod(np.asarray(v)/d,d) if d>1e-6 else np.eye(3)
def rods(ax,deg):
    a=un(ax);t=np.radians(np.asarray(deg,float));K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]]);return np.eye(3)+np.sin(t)[:,None,None]*K+(1-np.cos(t))[:,None,None]*(K@K)
def xz(X,Z):X=un(X);Y=un(np.cross(Z,X));return np.stack([X,Y,np.cross(X,Y)],1)
K3=('','1','2')
MOST=np.array([90,100,70.])
_body={}
def body(who):
    if who not in _body:_body[who]=load(__import__('os').environ['PEOPLE']+'/%s_1.npz'%who)
    return _body[who]
class Hand:
    def __init__(s,who,side):
        m=body(who);s.who=who;s.side=side;p='Bip01 %s '%'LR'[side];ix={b:i for i,b in enumerate(m['bones'])};b=lambda n:m['at'][ix[p+n]];s.w=b('Hand');s.r=1 if side else -1
        s.A=xz((0,s.r,0),(0,0,-1))@xz(b('Finger2')-s.w,b('Palm')-s.w).T # the same as FRig::Align of the hand
        can=lambda q:(np.asarray(q)-s.w)@s.A.T
        s.J=np.array([[can(b('Finger%d%s'%(f,k))) for k in K3] for f in range(5)]);s.elbow=can(b('Forearm'))
        c=[ix[p+'Hand']-1]+[ix[p+'Finger%d%s'%(f,k)]-1 for f in range(5) for k in K3];W=m['W'][:,c];s.at=np.nonzero(W.sum(1)>.35)[0];s.P=can(m['P'][s.at]);W=W[s.at];s.Wall=W/W.sum(1,keepdims=True)
        pa=ix.get(p+'Palm');q=np.full(len(m['P']),-1);q[s.at]=np.arange(len(s.at));T=q[m['T']];s.T=T[(T>=0).all(1)]
        s.own=s.Wall.argmax(1);s.N=np.array([0,0,-1.]);s.F=np.array([0,s.r,0.]);s.L=un(s.J[1,0]-s.J[4,0]-s.F*((s.J[1,0]-s.J[4,0])@s.F)) # towards the thumb
        s.hinge=np.zeros((5,3,3))
        for f in range(5):
            for j in range(3):
                a=un(s.J[f,min(j+1,2)]-s.J[f,min(j,1)]);s.hinge[f,j]=un(np.cross(a,s.N if f else un(s.N*.55-s.L*.8)))
        # Fingers bent round a thing lie side by side. Seen along a bent finger it is a tilt about the way ahead and downwards, not about the palm's normal, which would only twist it.
        s.ax=-s.N*s.r;s.splay=np.zeros(5)
        # skin that touches: the palm's lowest points in cells of .5 cm, and for each finger joint the side to the palm
        o=s.own==0;c=np.stack([s.P[:,1]*s.r,s.P[:,0]],1);reach=s.J[2,0][1]*s.r;key=np.round(c/.55).astype(int);k=key[:,0]*1000+key[:,1];s.palm=[]
        for u in np.unique(k[o]):
            i=np.nonzero(o&(k==u))[0];i=i[s.P[i,2].argmin()]
            if 1.2<c[i,0]<reach+.8:s.palm.append(i)
        s.palm=np.array(s.palm);s.pads=[];s.skin=[]
        for f in range(5):
            row=[];ski=[]
            for j in range(3):
                i=np.nonzero((s.own==1+f*3+j)&(s.Wall[:,1+f*3+j]>.55))[0];a0=s.J[f,j];a=un(s.J[f,min(j+1,2)]-s.J[f,min(j,1)]);d=s.P[i]-a0;d=d-np.outer(d@a,a);out=un(np.cross(s.hinge[f,j],a));t=d@out;row.append(i[t>np.quantile(t,.72)]);ski.append(i[::max(1,len(i)//40)])
            s.pads.append(row);s.skin.append(ski)
        s.size=reach;i=np.nonzero(o&(s.P[:,1]*s.r>-.5))[0];s.flesh=i[::max(1,len(i)//160)]
    def together(s,bend=(48,48,28),apart=(0,1.9,0,-1.85,-3.5)):
        d=s.F*np.cos(np.radians(60))+s.N*np.sin(np.radians(60));s.ax=un(np.cross(d,s.L));x=np.linspace(-14,14,113);mid=lambda f,u:np.array([((a@((s.J[f,1]+s.J[f,2])/2)+t)@s.L) for a,t in [(A[0],B[0]) for A,B in [s.chain(f,np.array([bend],float),np.array([u]))[1]]]])[0];m=mid(2,0.)
        for f in (1,3,4):s.splay[f]=x[np.argmin([abs(mid(f,u)-m-apart[f]) for u in x])]
    def chain(s,f,ang,spread=0,first=None):
        """ang (n,3) degrees -> per joint rotation (n,3,3) and offset (n,3) of the three segments"""
        n=len(ang);A=np.broadcast_to(np.eye(3),(n,3,3));t=np.zeros((n,3));out=[]
        for j in range(3):
            r=rods(s.hinge[f,j],ang[:,j])
            if j==0:
                if first is not None:r=first@r if first.ndim==3 else np.einsum('ij,njk->nik',first,r)
                elif np.any(spread):r=rods(s.ax,np.broadcast_to(spread,(n,)))@r
            p=s.J[f,j];t=np.einsum('nij,nj->ni',A,p-np.einsum('nij,j->ni',r,p))+t;A=A@r;out.append((A,t))
        return out
    def seg(s,f,ch,idx):
        return [np.einsum('nij,kj->nki',ch[j][0],s.P[idx[j]])+ch[j][1][:,None] for j in range(3)]
    def turns(s,G):
        """15 joint turns (canonical) of a solved grip"""
        R=np.zeros((5,3,3,3))
        for f in range(5):
            g=G[f]
            for j in range(3):
                r=rod(s.hinge[f,j],g['ang'][j])
                if j==0:
                    if 'first' in g:r=g['first']@r
                    elif g.get('spread',0):r=rod(s.ax,g['spread'])@r
                R[f,j]=r
        return R
    def skinned(s,R):
        A=[np.eye(3)];t=[np.zeros(3)]
        for f in range(5):
            a,b=np.eye(3),np.zeros(3)
            for j in range(3):p=s.J[f,j];r=R[f,j];b=a@(p-r@p)+b;a=a@r;A.append(a);t.append(b)
        return sum(s.Wall[:,i:i+1]*(s.P@A[i].T+t[i]) for i in range(16))
def press(d,soft=.10):return np.maximum(-soft-d,0)
class Grip:
    """One hand on one thing. D: distance function of the thing. Q, w: the hand's turn and wrist in the thing's space."""
    def __init__(s,hand,D,spec):
        s.h=hand;s.D=D;s.k=spec
        if spec.get('together'):hand.together()
    def dist(s,Q,w,X,f=0):
        X=X@Q.T+w;d=s.D(X)
        if f!=1 and 'guard' in s.k: # only the first finger may go where the trigger is
            a,b=s.k['guard'];q=np.maximum(a-X,X-b);d=np.minimum(d,np.linalg.norm(np.maximum(q,0),axis=-1)+np.minimum(q.max(-1),0))
        return d
    def finger(s,f,Q,w,rounds=3):
        h=s.h;k=s.k;tip=k.get('tips',{}).get(f);c=np.array([35,45,25.]);st=np.array([40,48,28.]);spr=k.get('together',0)*h.splay[f];best=None;lim=k.get('most',MOST)
        for r in range(rounds):
            a=[np.linspace(-1,1,n) for n in (7,7,3)];g=np.stack(np.meshgrid(*a,indexing='ij'),-1).reshape(-1,3)*st+c;g=np.clip(g,(0,0,0),lim);sp=np.full(len(g),spr)
            if tip is not None:
                u=np.linspace(-1,1,5)*(12/1.8**r)+spr;sp=np.repeat(u.clip(-16,16),len(g));g=np.tile(g,(5,1))
            ch=h.chain(f,g,sp);S=h.seg(f,ch,h.skin[f]);cost=np.zeros(len(g))
            for j in range(3):
                d=s.dist(Q,w,S[j],f);cost+=(press(d)**2).sum(1)*60
            if tip is None:
                V=h.seg(f,ch,h.pads[f])
                for j in range(3):d=np.sort(s.dist(Q,w,V[j],f),1)[:,:4].mean(1);cost+=np.minimum(np.maximum(d,0),2.5)**2*(1.,1.2,1.6)[j]
                if 'over' in k and f>1:cost+=np.maximum(k['over'][1]-(V[2].mean(1)@Q.T+w)@k['over'][0],0)**2*1.5 # the tips come round to the other side
                cost+=((g[:,1]-g[:,0]*.9-8)/60)**2*.35+((g[:,2]-g[:,1]*.55)/35)**2*.35
            else:
                V=h.seg(f,ch,h.pads[f])[2].mean(1)@Q.T+w;cost+=((V-tip[0])**2).sum(1)*tip[1]+((g[:,1]-g[:,0]*.8)/60)**2*.3+((g[:,2]-g[:,1]*.55)/30)**2*.3+(sp/15)**2*.2
            i=cost.argmin()
            if best is None or cost[i]<best[0]:best=(cost[i],g[i].copy(),sp[i])
            c=best[1];spr=best[2];st=st/3.2
        return dict(ang=best[1],spread=best[2],cost=best[0])
    def thumb(s,Q,w,G,tries=500,seed=1):
        h=s.h;r=np.random.default_rng(seed);tries=s.k.get('tries',1800);tipT=s.k.get('thumb');oth=[]
        for f in (1,2):ch=h.chain(f,G[f]['ang'][None],G[f]['spread']);oth.append(np.concatenate([x[0] for x in h.seg(f,ch,h.skin[f])])@Q.T+w)
        oth=np.concatenate(oth);start=np.array(s.k.get('thumb0',(0,0,0,15,18)),float);st=np.array([24,24,24,18,20.]);B=start;c=1e9
        for rnd in range(6):
            q=B+r.normal(size=(tries//6,5))*st;q[0]=B;q[:,3]=q[:,3].clip(0,60);q[:,4]=q[:,4].clip(0,75);ln=np.linalg.norm(q[:,:3],axis=1);q[:,:3]*=np.minimum(1,s.k.get('wide',48)/(ln+1e-9))[:,None]
            first=np.stack([vec(v[:3]) for v in q]);ch=h.chain(0,np.stack([np.zeros(len(q)),q[:,3],q[:,4]],1),0,first);S=h.seg(0,ch,h.skin[0]);V=h.seg(0,ch,h.pads[0]);cost=np.zeros(len(q))
            for j in range(3):
                d=s.dist(Q,w,S[j]);cost+=(press(d)**2).sum(1)*60;W=S[j]@Q.T+w;g=np.sqrt(((W[:,::3,None]-oth[None,None,::2])**2).sum(-1)).reshape(len(q),-1).min(1);cost+=np.maximum(.25-g,0)**2*60
            for j in (1,2):d=np.sort(s.dist(Q,w,V[j]),1)[:,:4].mean(1);cost+=np.minimum(np.maximum(d,0),3)**2*(0,.7,1.6)[j]*s.k.get('grab',1)
            T=V[2].mean(1)@Q.T+w
            if tipT is not None:cost+=((T-np.array(tipT[0]))**2).sum(1)*tipT[1]
            if 'into' in s.k:
                C=S[2].mean(1)@Q.T+w;n=T-C;n/=np.linalg.norm(n,axis=1)[:,None];i=np.asarray(s.k['into'][0])-T;i[:,2]=0;i/=np.linalg.norm(i,axis=1)[:,None];cost+=(1-(n*i).sum(1))*s.k['into'][1] # the pad looks at the middle of the thing
            cost+=(np.linalg.norm(q[:,:3],axis=1)/45)**2*.5+((q[:,3]-15)/40)**2*.3+((q[:,4]-18)/40)**2*.3
            i=cost.argmin()
            if cost[i]<c:c=cost[i];B=q[i].copy()
            st=st*.6
        return dict(first=vec(B[:3]),ang=np.array([0,B[3],B[4]]),cost=c,q=B)
    def place(s,v):
        """v: three small turns about the hand's own axes (deg), and the thing's point under the palm shifted (cm)"""
        h=s.h;k=s.k;B=xz(k['F'],k['N'])@xz(h.F,h.N).T;Q=B@vec(v[:3]);P0=h.F*(h.size*k.get('along',.72))+h.L*k.get('side',0.);d=s.k['P']+np.asarray(v[3:6]);return Q,d-Q@P0
    def settle(s,Q,w):
        """Along the palm's normal until the skin lies on the surface."""
        n=Q@s.h.N;X=s.h.P[s.h.palm]@Q.T+w;lo,hi=-9.,5. # lo: far away
        t=-3.5
        while t<5 and np.sort(s.D(X+n*t))[:4].mean()>-.22:t+=.4
        lo,hi=t-.4,t
        for _ in range(7):
            m=(lo+hi)/2
            if np.sort(s.D(X+n*m))[:4].mean()<-.22:hi=m
            else:lo=m
        return w+n*lo
    def score(s,v,full=False):
        h=s.h;k=s.k;Q,w=s.place(v);w=s.settle(Q,w);d=np.maximum(s.D(h.P[h.palm]@Q.T+w),0);n=int(len(d)*k.get('cover',.45));c=(np.minimum(np.sort(d)[:n],2)**2).mean()*6
        c+=(np.linalg.norm(v[:3])/k.get('free',14))**2*.5+(np.asarray(v[3:6])**2/np.array(k.get('stay',(9,9,9)))).sum()*.5
        c+=(press(s.D(h.P[h.flesh]@Q.T+w),.3)**2).sum()*12
        if 'arm' in k:  # the wrist must stay near straight for the forearm this hold is made for
            a=un(k['arm']);b=-(Q@un(h.elbow));c+=(max(0,np.degrees(np.arccos(np.clip(a@b,-1,1)))-12)/22)**2*k.get('wrist',1.)
        if 'web' in k:W=Q@(h.J[1,0]*.55+h.J[0,1]*.45)+w;c+=((W-k['web'][0])**2*np.asarray(k['web'][1])).sum()
        G=[None]+[s.finger(f,Q,w,3 if full else 2) for f in range(1,5)];c+=sum(G[f]['cost'] for f in range(1,5))*.5
        return c,Q,w,G
    def solve(s,tries=160,seed=2,say=True):
        r=np.random.default_rng(seed);st=np.array([9,9,9,1.,1.,1.])*np.concatenate([[1,1,1],s.k.get('slip',(1,1,1))]);B=np.zeros(6);c=s.score(B)[0]
        for i in range(tries//3): # anywhere near first
            v=r.normal(size=6)*st*1.2;e=s.score(v)[0]
            if e<c:c,B=e,v
        for i in range(tries):
            v=B+r.normal(size=6)*st*(.12**(i/tries));e=s.score(v)[0]
            if e<c:c,B=e,v
        c,Q,w,G=s.score(B,True);G[0]=s.thumb(Q,w,G);h=s.h;R=h.turns(G);X=h.skinned(R)@Q.T+w;d=s.D(X)
        s.res=dict(Q=Q,w=w,R=R,G=G,X=X,cost=c,deep=-d.min());pd=np.sort(np.maximum(s.D(h.P[h.palm]@Q.T+w),0));gaps=[]
        for f in range(5):
            i=np.isin(h.own,(1+f*3,2+f*3,3+f*3));gaps.append([round(float(d[h.own==1+f*3+j].min()),2) for j in range(3)])
        b=-(Q@un(h.elbow));s.res['gaps']=gaps;s.res['palm']=float(pd[:len(pd)//2].mean())
        if say:print(h.who,'LR'[h.side],'cost %.2f'%c,'deepest %.2f'%-d.min(),'palm half %.2f'%s.res['palm'],'v',B.round(1),'\n   gaps',gaps,'\n   angles',[G[f]['ang'].round().astype(int).tolist() for f in range(5)],'wrist to arm %.0f'%(np.degrees(np.arccos(np.clip(un(s.k['arm'])@b,-1,1))) if 'arm' in s.k else -1),flush=True)
        return s.res
