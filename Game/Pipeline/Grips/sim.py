import os
"""The pose code of the game (Mocap.cpp, JointRules.inl, Grip.cpp) once more in Python, to tune how guns are carried without a build.
Every bone is a turn from its rest and a place; the person looks along +x."""
import sys,struct,pickle;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import numpy as np
from kit import *;from views import gun,COL;from figure import mat,PAL
V=lambda *a:np.array(a,float);nz=lambda v:v/(np.linalg.norm(v)+1e-12);I=np.eye(3)
def ax(a,t):
    a=nz(a);K=np.array([[0,-a[2],a[1]],[a[2],0,-a[0]],[-a[1],a[0],0]]);return I+np.sin(t)*K+(1-np.cos(t))*K@K
def rv(R):
    c=np.clip((np.trace(R)-1)/2,-1,1);t=np.arccos(c);v=V(R[2,1]-R[1,2],R[0,2]-R[2,0],R[1,0]-R[0,1]);return v*(.5 if t<1e-4 else t/(2*np.sin(t)+1e-12))
part=lambda R,s:ax(rv(R),np.linalg.norm(rv(R))*s)
def rot(p,y,r): # FRotator
    p,y,r=np.radians([p,y,r]);sp,cp,sy,cy,sr,cr=np.sin(p),np.cos(p),np.sin(y),np.cos(y),np.sin(r),np.cos(r)
    return np.array([[cp*cy,cp*sy,sp],[sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp],[-(cr*sp*cy+sr*sy),cy*sr-cr*sp*sy,cr*cp]]).T
def xz(x,z):x=nz(x);y=nz(np.cross(z,x));return np.stack([x,y,np.cross(x,y)],1)
def between(a,b):
    a,b=nz(a),nz(b);c=np.cross(a,b);return I if np.linalg.norm(c)<1e-7 else ax(c,np.arctan2(np.linalg.norm(c),a@b))
S=['Pelvis','Spine','Spine1','Spine2','Neck','Head','L Clavicle','L UpperArm','L Forearm','L Hand','R Clavicle','R UpperArm','R Forearm','R Hand','L Thigh','L Calf','L Foot','R Thigh','R Calf','R Foot'];N={n:i for i,n in enumerate(S)}
def clips():
    b=open(__import__('os').environ['GAME']+'/Content/Ward/Mocap.bin','rb').read();o=8;n=struct.unpack_from('<i',b,4)[0];out={}
    for _ in range(n):
        nm=b[o:o+24].split(b'\0')[0].decode();k,f,d=struct.unpack_from('<iif',b,o+24);o+=36;a=np.frombuffer(b,np.uint8,f*174,o).reshape(f,174);o+=f*174
        out.setdefault(nm,(k,a[:,:12].copy().view('<f4'),a[:,14:].copy().view('<i2').reshape(f,20,4)/32767.))
    return out
CL=clips();_p={}
class Person:
    def __init__(s,who):
        s.who=who;m=s.m=load(__import__('os').environ['PEOPLE']+'/%s_1.npz'%who);B=[b.replace('Bip01 ','') for b in m['bones']];s.ix={b:i for i,b in enumerate(B)};s.at=m['at'];s.par=m['parent'];s.b=[s.ix[n] for n in S];at=lambda n:s.at[s.ix[n]]
        s.al=[I]*20;s.gr=[I,I]
        for k,(c,o) in enumerate((('L ',V(0,-1,0)),('R ',V(0,1,0)))):
            for n,e,w in (('UpperArm','Forearm',o),('Forearm','Hand',o),('Thigh','Calf',V(0,0,-1)),('Calf','Foot',V(0,0,-1))):s.al[N[c+n]]=between(at(c+e)-at(c+n),w)
            X=at(c+'Finger2')-at(c+'Hand')
            if c+'Palm' in s.ix:Z=at(c+'Palm')-at(c+'Hand')
            else:
                Z=nz(np.cross(X,at(c+'Finger1')-at(c+'Finger4')));Z=-Z if Z[2]>0 else Z
            s.gr[k]=xz(o,V(0,0,-1))@xz(X,Z).T;s.al[N[c+'Hand']]=s.gr[k]
        s.leg=np.linalg.norm(at('L Thigh')-at('L Calf'))+np.linalg.norm(at('L Calf')-at('L Foot'));s.ank=(at('L Foot')[2]+at('R Foot')[2])/2
        s.fin=[[[s.ix.get('%sFinger%d%s'%(c,f,j or '')) for j in range(3)] for f in range(5)] for c in ('L ','R ')]
        s.kids=[[i for i in range(len(B)) if s.below(i,r)] for r in range(len(B))]
    def below(s,i,r):
        while i>=0:
            if i==r:return True
            i=s.par[i]
        return False
def person(w):
    if w not in _p:_p[w]=Person(w)
    return _p[w]
STOCK={5:V(-32.8,0,1.5),3:V(-33,0,-1.5)};LINE={5:11.3,3:8.6,4:10.}
LIFT=.3;POCKET=V(8,-9,5);CLAMP=14;NECK=.30;LEVEL=.6;TW=50;BODY=(1,17,25,26)
AXIS={5:5.65,3:1.8}
HOOK=None;WAS=False
RA=60;CA=45;DEBUG=-1;SIDE=(14,36)
class Pose:
    def __init__(s,who,look,Hold,Tilt=0,blade=34,roll=5,pull=0,shoulder=None,cheek=None,pole=None,frame=0,clip='Soldier_Ready',steady=True,shut=None,around=0):
        p=s.p=person(who);s.look=look;G=s.G={k:pickle.load(open(__import__('os').environ['GRIPS']+'/out/%d_%s.pkl'%(look,who),'rb'))[n] for k,n in ((0,'left'),(1,'right'))}
        for n,on in (("low",around==-44),("front",around==0)): # solved again where the hand has gone round, and with the fingers together
            q=__import__('os').environ['GRIPS']+"/out/%s_%d_%s.pkl"%(n,look,who)
            if on and look in STOCK and not WAS and os.path.exists(q):G[0]=pickle.load(open(q,"rb"))["left"];around=0
        k,H,Q=CL[clip];D=[mat(nz(q)) for q in Q[frame%len(Q)]];T=rot(Tilt*.55,blade,0);F=rot(Tilt*.85-2,0,roll)@T.T;s.R=[I]*len(p.at);s.X=p.at.copy();sl={b:i for i,b in enumerate(p.b)}
        for i in range(1,14):
            sh={1:.35,2:.7}.get(i,1.);D[i]=part(T,sh)@D[i]
            if i in (4,5):D[i]=part(F,.45 if i==4 else 1)@D[i]
        for i in range(len(p.at)):
            q=p.par[i];S_=sl.get(i,-1)
            if q<0:continue
            s.X[i]=s.X[q]+s.R[q]@(p.at[i]-p.at[q]);s.R[i]=D[S_]@p.al[S_] if S_>=0 else s.R[q]
            if S_==0:s.X[i]=H[frame%len(H)]*p.leg
        A=s.aim=rot(Tilt,0,0) if steady else D[3];P,Q_=Hold;long=look in STOCK;fw=Q_[:,0][0];deg=np.degrees(np.arccos(np.clip(fw,-1,1)));ss=lambda a,b,x:(lambda t:t*t*(3-2*t))(np.clip((x-a)/(b-a),0,1))
        s.sh=shoulder if shoulder is not None else (ss(-RA,-4,-deg) if long else 0);ck=cheek if cheek is not None else (0 if look==0 else ss(-CA,-4,-deg) if long else .45*ss(-30,-4,-deg));pole=pole or ((V(0,-.35,-1),V(-.45,.30,-1)) if long else (V(-.1,-.75,-1),V(-.1,.75,-1)))
        ro=ax(V(1,0,0),np.radians(around));xs=V(0,0,AXIS.get(look,0));s.L=[xs+ro@(G[0]['w']-xs),ro@G[0]['Q']];hand=[P+Q_@s.L[0],P+Q_@G[1]['w']];palm=[Q_@s.L[1],Q_@G[1]['Q']];butt=P+Q_@STOCK.get(look,V(0,0,0));line=P+Q_@V(-8,0,LINE.get(look,6.4))
        base=s.X[p.b[3]].copy();torso=s.R[p.b[3]]@p.al[3].T;off=V(0,0,0);s.gap=V(0,0,0)
        if s.sh>0:
            s.turn(p.b[10],ax(torso[:,0],LIFT*s.sh));off=s.X[p.b[11]]+torso@POCKET-(base+A@butt);n=np.linalg.norm(off);s.gap=off;off=off*min(1,7/(n+1e-9))*s.sh;s.gap=s.gap-off
        if ck>0:
            eye=s.eye();d=base+off+A@line-eye;d-=A[:,0]*(d@A[:,0]);goal=eye+d*min(1,CLAMP/(np.linalg.norm(d)+1e-9))*ck
            for _ in range(3):s.nestle(goal,A,1)
        pole=list(pole);sets=[1,1]
        if HOOK:HOOK(hand,palm,pole,sets)
        s.tell=[None,None];s.swing=[0,0]
        for k in (1,0):s.arm(k,base+off+A@hand[k],A@palm[k],A@pole[k],sets[k]);s.fingers(k,G[k],pull,shut)
        h=p.b[13];tr=G[1]['Q']@p.gr[1];s.gR=s.R[h]@tr.T;s.gP=s.X[h]-s.gR@G[1]['w']
    def eye(s):h=s.p.b[5];return s.X[h]+s.R[h]@V(9.5,3.2,9.9)*(s.p.leg/83)
    def turn(s,b,R,stay=()):
        o=s.X[b].copy()
        for i in s.p.kids[b]:
            if i not in stay:s.X[i]=o+R@(s.X[i]-o);s.R[i]=R@s.R[i]
    def nestle(s,line,A,ck):
        n=s.p.b[4];root=s.X[n].copy();eye=s.eye();a=A[:,0];off=line-eye;off-=a*(off@a);l=np.linalg.norm(off);off*=min(1,CLAMP/(l+1e-9))*ck
        if off@off<.04:return
        arm=eye-root;x=np.cross(arm,arm+off);t=min(np.arccos(np.clip(nz(arm)@nz(arm+off),-1,1)),NECK);s.turn(n,ax(x,t));s.turn(s.p.b[5],ax(x,-LEVEL*t))
    def arm(s,k,To,Palm,Pole,Set):
        p=s.p;o=11 if k else 7;T,K,H,Cl=p.b[o],p.b[o+1],p.b[o+2],p.b[o-1];at=p.at;L1=np.linalg.norm(at[T]-at[K]);L2=np.linalg.norm(at[K]-at[H]);far=np.linalg.norm(s.X[T]-To)/(L1+L2)
        if far>.84:
            x=np.cross(nz(s.X[T]-s.X[Cl]),nz(To-s.X[Cl]))
            if x@x>1e-4:s.turn(Cl,ax(x,min((far-.84)*1.9,.30)))
        top=s.X[T].copy();way=To-top;long=np.linalg.norm(way);way=nz(way);soft=(L1+L2)*.945;rest=(L1+L2)*.992-soft;span=max(13,soft+rest*(1-np.exp((soft-long)/rest)) if long>soft else long);s.miss=long-span;To=top+way*span
        Pole=nz(Pole);q_=np.clip((Pole@way-.72)/.25,0,1);q_=q_*q_*(3-2*q_);tq=s.R[p.b[3]]@p.al[3].T;Pole=Pole*(1-q_)+tq@V(-.75,.6 if k else -.6,.2)*q_;Pole=nz(Pole-way*(Pole@way));al=np.clip((L1*L1-L2*L2+span*span)/(2*span),-L1,L1);out=np.sqrt(max(0,L1*L1-al*al));U0=nz(at[K]-at[T]);F0=nz(at[H]-at[K]);N0=np.cross(U0,F0);N0=nz(N0) if np.linalg.norm(N0)>1e-3 else V(0,0,-1 if k else 1)
        up=xz(U0,N0).T;low=xz(F0,N0).T;full=Palm@p.gr[k];over=lambda v,f,m:max(0,abs(v)-f)/(m-f)
        def put(d):
            J=top+way*al+ax(way,np.radians(d))@Pole*out;F=nz(To-J);n=np.cross(nz(J-top),F);n=nz(n) if np.linalg.norm(n)>1e-3 else nz(np.cross(Pole,way));return J,F,n,xz(F,n)@low
        def wrist(free,hand,F):
            d=hand@free.T;q=rv(d);t=np.linalg.norm(q)/2;w=np.cos(t);v=np.sin(t)*nz(q);tw=2*np.arctan2(v@F,w);tw=(tw+np.pi)%(2*np.pi)-np.pi;r=rv(d@ax(F,-tw));return np.degrees([tw,r@Palm[:,0],r@Palm[:,2]])
        def cost(d):
            J,F,n,L=put(d);W=wrist(L,full,F);return Set*(over(W[0],TW,90)**2*3+over(W[1],20,60)**2*3+over(W[2],SIDE[0],SIDE[1])**2*2)+(d/32)**2+s.inside(J,To)
        c={i*16:cost(i*16) for i in range(-4,5)};b=min(c,key=c.get);a_,d_=cost(b-16),cost(b+16);q=a_+d_-2*c[b]
        if q>1e-4:b+=np.clip(8*(a_-d_)/q,-8,8)
        if DEBUG==k:
            for d in range(-64,65,16):J,F,n,L=put(d);print('   ',k,d,wrist(L,full,F).round(),'out',np.degrees(np.arcsin(nz(J-top)[1]*(1 if k else -1))).round(),'cost %.2f body %.2f'%(cost(d),s.inside(J,To)))
        J,F,n,L=put(b);s.swing[k]=b;free=L;hand=part(full@free.T,Set)@free;W=s.tell[k]=wrist(free,hand,F);o3=s.X[T].copy();UR=xz(nz(J-top),n)@up;R=UR@s.R[T].T
        fo=[i for i in p.kids[K]];s.turn(T,R,fo);s.X[K]=J;s.R[K]=ax(F,np.radians(np.clip(W[0],-85,85)*.5))@L;s.X[H]=To;s.R[H]=hand
        for i in p.kids[K]:
            if i in (K,H):continue
            q=p.par[i];s.X[i]=s.X[q]+s.R[q]@(at[i]-at[q]);s.R[i]=s.R[q]
    def inside(s,J,To): # elbow and forearm stay out of the trunk
        p=s.p;b=s.X[p.b[3]];Q=s.R[p.b[3]]@p.al[3].T;o=0
        for w,r in ((0,1.),(.33,.9),(.7,.8)):
            q=Q.T@(J+(To-J)*w-b);e=np.hypot((q[0]-BODY[0])/(BODY[1]*r),q[1]/(BODY[2]*r));o+=max(0,1.0-e)**2*BODY[3]
        return o
    def fingers(s,k,g,pull,shut):
        p=s.p;H=p.b[13 if k else 9];palm=s.R[H]@p.gr[k].T;R=g['R'].reshape(5,3,3,3)
        for f in range(5):
            A=I
            for j in range(3):
                b=p.fin[k][f][j];Q=R[f][j]
                if f==1 and k==1 and pull:Q=part(g['pull'][j]@Q.T,pull)@Q
                if shut is not None:Q=part(Q,(.45 if j else .25)*(1-shut[k][f])+shut[k][f])
                A=A@Q;q=p.par[b];s.X[b]=s.X[q]+s.R[q]@(p.at[b]-p.at[q]);s.R[b]=palm@A@p.gr[k]
    def skin(s):
        m=s.p.m;P,W=m['P'],m['W'];X=(1-W.sum(1))[:,None]*P
        for c in range(W.shape[1]):
            u=W[:,c]>0
            if u.any():X[u]+=W[u,c:c+1]*((P[u]-s.p.at[c+1])@s.R[c+1].T+s.X[c+1])
        return X
    def parts(s):
        m=s.p.m;X=s.skin();S_=m['slots'];pal=PAL[s.p.who];col=np.full((len(m['T']),3),.5)
        for k,v in (('body',pal['body']),('skin',pal['skin']),('hair',(.1,.07,.05)),('crop',(.1,.07,.05)),('coil',(.05,.04,.03)),('eye',(.9,.9,.9)),('mouth',(.4,.1,.1)),('lash',(.05,.05,.05))):
            if k in S_:col[m['M']==S_.index(k)]=v
        hn=m['W'][:,[i-1 for i,b in enumerate(m['bones']) if 'Hand' in b or 'Finger' in b]].sum(1)>.55;col[hn[m['T']].all(1)]=pal['hand'];keep=m['M']!=(S_.index('shell') if 'shell' in S_ else -1)
        G,T,M=gun(str(s.look));return [(X,m['T'][keep],col[keep]),(G@s.gR.T+s.gP,T,COL[M%4]*.55)]
    def say(s):
        p=s.p;o='%-8s %d '%(p.who,s.look)
        for k in (0,1):
            a=11 if k else 7;u,f,h=(s.X[p.b[a+i]] for i in range(3));b=np.degrees(np.arccos(np.clip(nz(f-u)@nz(h-f),-1,1)));o+=' %s elbow %3.0f out %3.0f down %3.0f wrist %s swing %3.0f |'%('LR'[k],b,np.degrees(np.arcsin(nz(f-u)[1]*(1 if k else -1))),np.degrees(np.arcsin(-nz(f-u)[2])),s.tell[k].round(),s.swing[k])
        q=s.gR.T@(s.eye()-s.gP);return o+' eye side %.1f up %.1f | butt misses %s'%(q[1],q[2]-LINE.get(s.look,6.4),s.gap.round(1))
def sheet(poses,out,eyes=((200,0,10),(0,-200,10),(0,200,10),(140,-130,40),(0,0,200)),wide=100,size=(330,390),at=(10,0,120)):
    rows=[]
    for q in poses:
        print(q.say());it=q.parts();rows.append(np.concatenate([picture(it,V(*at)+V(*e),V(*at),wide,size,up=(0,0,1) if abs(e[2])<150 else (1,0,0)) for e in eyes],1))
    save(out,np.concatenate(rows))
def place(look,way,butt):q=rot(*way);return V(*butt)-q@STOCK[look],q
if __name__=='__main__':
    L=[('aim',(0,0,0),(1,12,15),34,5),('low',(-40,-50,6),(10,18,7),12,0),('easy',(-46,-46,8),(9,20,3),6,0)]
    sheet([Pose(w,g,place(g,a,b),blade=c,roll=r) for w,g in (('Fields',5),('Tompkins',3)) for n,a,b,c,r in L],__import__('os').environ['GRIPS']+'/out/sim1.png')
