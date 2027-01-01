"""Finishes the receiver: half open hand, key press, numbers, the text for CinemaHold.inl."""
import sys;sys.path.insert(0,__import__('os').path.dirname(__import__('os').path.abspath(__file__)))
from phone import *;from bake import quat
n=sys.argv[1];D=field();face=Face();r=pickle.load(open(O+'ph_%s.pkl'%n,'rb'));Q,w=r['Q'],r['w']
def mat(q):
    x,y,z,s=q;return np.array([[1-2*(y*y+z*z),2*(x*y-z*s),2*(x*z+y*s)],[2*(x*y+z*s),1-2*(x*x+z*z),2*(y*z-x*s)],[2*(x*z-y*s),2*(y*z+x*s),1-2*(x*x+y*y)]])
MID=(PH.min(0)+PH.max(0))/2
old=mat(np.array([.16842,.63403,.72869,.1966]));ow=np.array([11.123,14.494,-5.282]);print('check of the old one: Middle',(old.T@(A@MID+o-ow)).round(3),'should be -1.905 8.976 -5.339; Turn',quat(old.T@A).round(4),'should be -.52741 .47046 -.25944 .65818')
# ---- where the elbow goes with a given pole in the head's directions
def pole(p,tilt=8,up=(1.5,-.3,1.)):
    T=rod([1,0,0],tilt);q=T@A@Q;W=T@(A@w+o);s=sh+np.array(up);d=W-s;L=np.linalg.norm(d);u=d/L;k=(L1*L1-L2*L2+L*L)/(2*L);hg=np.sqrt(L1*L1-k*k);p=un(np.array(p,float));p=un(p-u*(p@u));e=s+u*k+p*hg;f=un(W-e);a=un(e-s);g=q.T@f
    return 'bend %.0f (to the back of the hand %.0f, to the thumb side %.0f) out %.0f ahead %.0f elbow bent %.0f'%(*np.degrees([np.arccos(f@(q@rest)),-np.arctan2(g[2],g[1]),-np.arctan2(g[0],g[1]),np.arctan2(a[1],-a[2]),np.arctan2(a[0],-a[2])]),180-np.degrees(np.arccos((L1*L1+L2*L2-L*L)/(2*L1*L2))))
for p in ((.55,.42,-.72),(.45,.5,-.72),(.35,.6,-.7),(.6,.3,-.72)):print('pole',p,pole(p))
# ---- half open: the same fingers, a third of the way, the thumb stands off
G=r['G'];I3=np.eye(3)
def openhand(k):
    a={1:(7,19,9),2:(17,29,15),3:(25,37,20),4:(29,33,17)};H_=[dict(first=vec(np.array(TH0)),ang=np.array([0,6,10.]))]
    for f in range(1,5):H_.append(dict(ang=np.array(a[f],float),spread=0.))
    return H_
TH0=(0,0,0);best=None;rr=np.random.default_rng(1)
hold=G
def slerp(R0,R1,t):
    X=R0.T@R1;an=np.degrees(np.arccos(np.clip((np.trace(X)-1)/2,-1,1)));ax=np.array([X[2,1]-X[1,2],X[0,2]-X[2,0],X[1,0]-X[0,1]]);return R0 if an<.01 else R0@rod(ax,an*t)
def fingers(R):return h.skinned(R)
RH=r['R']
for k in range(160): # the thumb: away from the forefinger, clear of the handle on the way in
    v=rr.normal(size=3)*14 if k else np.zeros(3);TH0=tuple(v);R=h.turns(openhand(0));X=fingers(R);th=np.isin(h.own,(2,3));i1=np.isin(h.own,(4,5,6));gap=np.sqrt(((X[th][::4,None]-X[i1][None,::4])**2).sum(-1)).min();c=(np.linalg.norm(v)/20)**2+max(0,4.2-gap)**2*.8
    for t in (0,.5,1):
        Y=fingers(np.array([[slerp(R[f,j],RH[f,j],t) for j in range(3)] for f in range(5)]))@Q.T+w;c+=(np.maximum(-D(Y[np.isin(h.own,(1,2,3))])-.2,0)**2).sum()*2
    if best is None or c<best[0]:best=(c,R,v,gap)
RO=best[1];print('half open: thumb turned',best[2].round(1),'thumb to forefinger %.1f cm'%best[3])
for t in (0,.25,.5,.75,1):
    Y=fingers(np.array([[slerp(RO[f,j],RH[f,j],t) for j in range(3)] for f in range(5)]))@Q.T+w;print('  closing %.2f deepest %.2f cheek %.2f'%(t,-D(Y).min(),face(Y).min()),end=';')
print()
# ---- one key: forefinger out, the others in the palm, the thumb on the middle finger
K=[None,dict(ang=np.array([16,24,12.]),spread=0.),dict(ang=np.array([62,82,42.]),spread=0.),dict(ang=np.array([66,86,44.]),spread=0.),dict(ang=np.array([66,84,44.]),spread=0.)]
K[0]=dict(first=I3,ang=np.zeros(3));X=h.skinned(h.turns(K));t=h.T[np.isin(h.own[h.T],(0,7,8,9,10,11,12)).all(1)];F2=Field(X,t,h=.2,t=.28,name=None);Gk=Grip(h,F2,dict(thumb=(X[h.pads[2][1]].mean(0)+np.array([.3,.2,-.5]),.5),thumb0=(0,0,0,30,30)));K[0]=Gk.thumb(np.eye(3),np.zeros(3),[None]+K[1:]);RK=h.turns(K);XK=h.skinned(RK);print('key: thumb',K[0]['q'].round(),'cost %.2f'%K[0]['cost'],'thumb to the others',F2(XK[np.isin(h.own,(2,3))]).min().round(2))
palm=XK[h.own==0];tips=[float(np.sqrt(((XK[h.own==3+f*3][:,None]-palm[None,::3])**2).sum(-1)).min()) for f in (2,3,4)];print('   tips to the palm',np.round(tips,2))
# ---- pictures
B=[];I4=(I3,np.zeros(3))
def pic(X,T,c,es,wide,extra=()):return np.concatenate([picture([(X,T,(.80,.56,.46)),*extra],c+np.array(e,float),c,wide,(440,440),up=u) for e,u in es],1)
ph=(PH,TH_,(.16,.17,.20));c=np.array([0,-3.,0]);XO=fingers(RO)@Q.T+w-Q@np.array([0,0,-1.])*0;back=-(Q@h.N)*5-(Q@h.F)*2
rowsP=[pic(XO+back,h.T,c+back*.5,[((-60,0,6),(0,0,1)),((0,-60,6),(0,0,1)),((60,-10,6),(0,0,1)),((0,60,6),(0,0,1))],22,(ph,)),pic(XK,h.T,XK[np.isin(h.own,range(16))].mean(0),[((-60,0,6),(0,1,0)),((60,5,10),(0,1,0)),((0,0,60),(0,1,0)),((0,0,-60),(0,1,0))],19)]
save(O+'phone_sets.png',np.concatenate(rowsP))
N=numbers(r,D,face);print('hold',N);pp=np.sort(D(h.P[h.palm]@Q.T+w));print('palm cells within 3 mm:',int((pp<.3).sum()),'of',len(pp),'nearest',pp[:6].round(2))
# ---- text
q4=lambda v:'{'+','.join('%.4ff'%x for x in v)+'}';js=lambda R:',\n'.join('  {'+','.join(q4(quat(R[f,j])) for j in range(3))+'}' for f in range(5))
W=A@w+o;HQ=quat(A@Q);M=Q.T@(MID-w);TQ=quat(Q.T)
v3=lambda v,p=3:'FVector('+','.join(('%.'+str(p)+'f')%x for x in v)+')';v4=lambda v:'FQuat('+','.join('%.5f'%x for x in v)+')'
open(O+'phone_hold.txt','w').write('// wrist, hand, middle, turn\n%s,%s,%s,%s,FVector(.55,.42,-.72),{\n%s}\n// half open\n{\n%s}\n// one key\n{\n%s}\n'%(v3(W),v4(HQ),v3(M),v4(TQ),js(RH),js(RO),js(RK)));print(open(O+'phone_hold.txt').read())
pickle.dump(dict(RH=RH,RO=RO,RK=RK,Q=Q,w=w),open(O+'phone_final.pkl','wb'))
