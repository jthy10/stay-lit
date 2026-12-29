# Draws the achievement emblems: bold white shapes on clear, 256 px, one per icon name in Source/StayLit/Feats.inl.
# python feats.py <Content/Ward/UI/Feats> [sheet.png]      needs only numpy
# The canvas runs from -1 to 1 with y up. Shapes are distances: below zero is inside.
import sys,zlib,struct,os
import numpy as np
N=256;Q=4;M=N*Q
g=(np.arange(M)+.5)/M*2-1;X,Y=np.meshgrid(g,-g);X=X.astype(np.float32);Y=Y.astype(np.float32)
def rot(a,cx=0,cy=0,x=None,y=None):
    x=X if x is None else x;y=Y if y is None else y;a=np.radians(a);c,s=np.cos(a),np.sin(a);return (x-cx)*c+(y-cy)*s,-(x-cx)*s+(y-cy)*c
def disc(cx,cy,r):return np.hypot(X-cx,Y-cy)-r
def oval(cx,cy,a,b,t=0):x,y=rot(t,cx,cy);return (np.hypot(x/a,y/b)-1)*min(a,b)
def box(cx,cy,w,h,r=0,t=0):
    x,y=rot(t,cx,cy);dx=np.abs(x)-w+r;dy=np.abs(y)-h+r;return np.hypot(np.maximum(dx,0),np.maximum(dy,0))+np.minimum(np.maximum(dx,dy),0)-r
def bar(x0,y0,x1,y1,r,r1=None): # a line with round ends, optionally tapering
    ax,ay=x1-x0,y1-y0;k=np.clip(((X-x0)*ax+(Y-y0)*ay)/(ax*ax+ay*ay),0,1);return np.hypot(X-x0-k*ax,Y-y0-k*ay)-(r if r1 is None else r+(r1-r)*k)
def poly(P):
    d=np.full(X.shape,9,np.float32);ins=np.zeros(X.shape,bool);n=len(P)
    for i in range(n):
        x0,y0=P[i];x1,y1=P[(i+1)%n];ax,ay=x1-x0,y1-y0;k=np.clip(((X-x0)*ax+(Y-y0)*ay)/(ax*ax+ay*ay+1e-12),0,1);d=np.minimum(d,np.hypot(X-x0-k*ax,Y-y0-k*ay))
        if y0!=y1:ins^=((y0>Y)!=(y1>Y))&(X<(x1-x0)*(Y-y0)/(y1-y0)+x0)
    return np.where(ins,-d,d)
def arc(cx,cy,r,t,a0,a1): # degrees, counter clockwise
    a=(np.degrees(np.arctan2(Y-cy,X-cx))-a0)%360;d=np.abs(np.hypot(X-cx,Y-cy)-r)-t;w=(a1-a0)%360 or 360
    ends=np.minimum(*(np.hypot(X-cx-r*np.cos(np.radians(q)),Y-cy-r*np.sin(np.radians(q))) for q in (a0,a1)))-t;return np.where(a<=w,d,ends)
def U(*s):return np.minimum.reduce(s)
def I(*s):return np.maximum.reduce(s)
def cut(a,*b):return np.maximum(a,-np.minimum.reduce(b))
def curve(P,n=14): # closed smooth outline through the points
    P=np.array(P,float);O=[]
    for i in range(len(P)):
        a,b,c,d=(P[(i+k)%len(P)] for k in (-1,0,1,2))
        for t in np.arange(n)/n:O.append(tuple(.5*((2*b)+(-a+c)*t+(2*a-5*b+4*c-d)*t*t+(-a+3*b-3*c+d)*t**3)))
    return poly(O)
def skull(cx=0,cy=0,k=1.):
    top=oval(cx,cy+.2*k,.68*k,.62*k);jaw=box(cx,cy-.42*k,.37*k,.32*k,.09*k);h=U(top,jaw,box(cx,cy-.12*k,.52*k,.2*k,.12*k))
    return cut(h,oval(cx-.27*k,cy+.05*k,.2*k,.19*k,-14),oval(cx+.27*k,cy+.05*k,.2*k,.19*k,14),poly([(cx,cy-.12*k),(cx-.1*k,cy-.32*k),(cx+.1*k,cy-.32*k)]),*[box(cx+x*k,cy-.62*k,.032*k,.17*k) for x in (-.17,0,.17)])
def flame(k=1.):
    out=curve([(0,-.86),(-.42,-.76),(-.62,-.36),(-.5,.06),(-.3,.34),(-.22,.1),(-.1,.5),(.06,.92),(.2,.5),(.36,.22),(.44,.36),(.6,-.02),(.62,-.42),(.4,-.76)])
    return cut(out,curve([(0,-.7),(-.24,-.6),(-.28,-.34),(-.12,-.08),(-.04,.1),(.1,-.1),(.26,-.32),(.24,-.6)]))
def person(cx,cy,k):return U(disc(cx,cy+.36*k,.25*k),cut(oval(cx,cy-.42*k,.46*k,.5*k),box(cx,cy-1.02*k,.8*k,.45*k)))
def star(cx,cy,r,n=5,q=.42,t=90):return poly([(cx+(r if i%2==0 else r*q)*np.cos(np.radians(t+i*180/n)),cy+(r if i%2==0 else r*q)*np.sin(np.radians(t+i*180/n))) for i in range(2*n)])
def bullet(cx,cy,k,t):
    x,y=rot(t,cx,cy);x,y=x/k,y/k;tip=np.where(y>.1,np.hypot(x/.27,np.maximum(y-.1,0)/.72)-1,9)*.27;body=np.maximum(np.abs(x)-.27,np.abs(y+.3)-.4);rim=np.maximum(np.abs(x)-.33,np.abs(y+.84)-.075)
    return np.minimum.reduce([np.where(y>.1,tip,body),rim])*k
def tree(cx,b,k):
    d=box(cx,b+.1*k,.09*k,.16*k)
    for y,w,h in ((.2,.56,.52),(.56,.45,.48),(.9,.33,.46)):d=U(d,poly([(cx-w*k,b+y*k),(cx+w*k,b+y*k),(cx,b+(y+h)*k)]))
    return d
def icons():
    D={}
    D['skull']=skull()
    # One large and two behind it.
    a=skull(0,-.12,.86);b=skull(-.56,.36,.52);c=skull(.56,.36,.52);D['multi']=U(a,cut(U(b,c),oval(0,.05,.66,.63),box(0,-.5,.42,.36)))
    # Broad shoulders, a small sunken head.
    sh=curve([(-.95,-.8),(-.97,-.1),(-.8,.3),(-.42,.46),(0,.4),(.42,.46),(.8,.3),(.97,-.1),(.95,-.8),(.56,-.8),(.5,-.3),(.44,-.8),(-.44,-.8),(-.5,-.3),(-.56,-.8)])
    hd=oval(0,.5,.27,.33);D['brute']=cut(U(cut(sh,oval(0,.5,.36,.42)),hd),oval(-.11,.5,.07,.06,-15),oval(.11,.5,.07,.06,15),bar(-.3,-.12,0,-.22,.028),bar(.3,-.12,0,-.22,.028))
    D['head']=U(skull(0,-.02,.66),*[cut(bar(*p,.055),disc(0,0,.0001)) for p in ((0,.95,0,.74),(0,-.95,0,-.74),(-.95,0,-.74,0),(.95,0,.74,0))],cut(disc(0,0,.9),disc(0,0,.8),*[box(x,y,.13,.13) for x,y in ((0,.85),(0,-.85),(.85,0),(-.85,0))]))
    # One line through two bodies.
    D['line']=U(cut(U(skull(-.42,-.06,.6),skull(.4,-.06,.6)),box(0,.2,1.2,.1)),box(-.08,.2,.84,.048),poly([(1.02,.2),(.74,.38),(.74,.02)]))
    ring=cut(disc(0,0,.78),disc(0,0,.66));D['scope']=U(ring,box(0,.66,.05,.3),box(0,-.66,.05,.3),box(.66,0,.3,.05),box(-.66,0,.3,.05),disc(0,0,.1),*[box(0,-y,w,.03) for y,w in ((.24,.12),(.4,.08))])
    D['bullet']=bullet(0,.06,1.0,-28)
    pick=I(cut(disc(-.0,-.62,1.36),disc(0,-1.02,1.52)),box(0,.5,.98,.5));px,py=X,Y
    D['pickaxe']=turned(lambda:U(I(cut(disc(0,-.5,1.22),disc(0,-.86,1.34)),box(0,.5,.95,.6)),box(0,-.16,.085,.82,.04),box(0,.62,.16,.17,.03)),-38)
    # Guns face right.
    D['pistol']=cut(U(box(.03,.33,.86,.19,.04),box(-.02,.1,.7,.12,.03),box(-.47,-.32,.215,.5,.06,-13),box(-.78,.5,.05,.05),box(.76,.53,.05,.05),cut(box(-.07,-.16,.27,.2,.09),box(-.07,-.13,.19,.13,.07))),*[box(-.68+i*.09,.36,.018,.11) for i in range(4)],box(.22,.4,.13,.045))
    D['shotgun']=turned(lambda:U(box(.36,.14,.62,.055,.02),box(.3,0,.5,.05,.02),box(.42,-.02,.23,.1,.04),cut(box(-.18,.05,.27,.15,.03),box(-.12,.1,.12,.04)),poly([(-.42,.17),(-.42,-.08),(-.62,-.2),(-.97,-.36),(-.97,-.02),(-.62,.08)]),cut(box(-.2,-.17,.15,.11,.05),box(-.2,-.15,.1,.07,.04)),box(.93,.21,.03,.03)),22,1.0)
    D['rifle']=turned(lambda:U(box(.7,.1,.28,.035),box(.94,.1,.06,.06),box(.36,.1,.26,.1,.03),cut(box(-.12,.08,.3,.14,.03),box(-.04,.12,.1,.035)),box(-.1,.3,.26,.045,.02),box(-.24,.25,.04,.06),box(.04,.25,.04,.06),box(.56,.22,.03,.09),poly([(-.4,.17),(-.4,-.02),(-.62,-.06),(-.97,-.24),(-.97,.17)]),box(-.3,-.2,.085,.2,.03,-16),poly([(-.06,-.02),(.14,-.02),(.2,-.24),(.29,-.44),(.1,-.5),(.0,-.27)])),18,1.0)
    rg=[box(-.3,.18,.4,.2,.1),cut(oval(.16,.18,.12,.31),disc(9,9,.1)),oval(.38,.18,.08,.24),oval(.56,.18,.06,.17),box(.5,.18,.32,.05),disc(.86,.18,.105),box(-.42,-.3,.14,.36,.05,-15),box(-.36,.48,.2,.05,.03),box(-.5,.42,.04,.08),box(-.2,.42,.04,.08),cut(box(-.1,-.12,.2,.15,.08),box(-.1,-.1,.13,.09,.06))]
    D['raygun']=cut(U(*rg),*[box(-.5+i*.13,.18,.03,.1,.03) for i in range(4)])
    D['flame']=flame()
    # A banded wad of notes.
    D['cash']=turned(lambda:U(cut(box(0,.14,.86,.42,.05),cut(box(0,.14,.78,.34,.03),box(0,.14,.735,.295,.02)),cut(disc(0,.14,.235),dollar(0,.14,.2))),box(0,-.4,.86,.05,.03),box(0,-.56,.86,.05,.03)),12)
    lid=poly([(-.84,.36),(-.68,.66),(.68,.66),(.84,.36)]);D['crate']=cut(U(lid,box(0,-.24,.84,.52,.03)),box(0,.31,1,.03),box(-.5,-.24,.03,.6),box(.5,-.24,.03,.6),cut(box(0,-.24,.23,.23,.02),box(0,-.24,.05,.17),box(0,-.24,.17,.05)))
    # Infected hands rising: claws over a line.
    def hand(cx,b,k,t=0):
        f=[bar(cx-.0*k,b,cx,b+.55*k,.13*k),oval(cx,b+.66*k,.21*k,.22*k)]
        for dx,h,l in ((-.2,.76,-.33),(-.075,.84,-.11),(.065,.84,.09),(.19,.76,.3)):f+=[bar(cx+dx*k,b+h*k,cx+l*k,b+(h+.34)*k,.062*k,.035*k)]
        f.append(bar(cx+.19*k,b+.6*k,cx+.42*k,b+.78*k,.06*k,.035*k));return U(*f)
    ground=curve([(-.97,-.86),(-.97,-.62),(-.6,-.5),(-.2,-.6),(.2,-.5),(.6,-.58),(.97,-.6),(.97,-.86)])
    D['wave']=U(ground,hand(0,-.6,1.16),hand(-.62,-.6,.78),hand(.64,-.6,.78))
    D['moon']=U(cut(disc(-.08,0,.82),disc(.3,.2,.68)),star(.42,.34,.24,4,.32),star(.7,-.12,.14,4,.32))
    sh=curve2shield(1.);D['shield']=U(cut(sh,curve2shield(.83)),I(curve2shield(.7),-X))
    hx=np.abs(X);heart=np.where(True,cutheart(hx),0);D['heart']=cut(heart,zig())
    D['lock']=U(cut(box(0,-.3,.6,.5,.08),disc(0,-.2,.13),poly([(-.06,-.24),(.06,-.24),(.1,-.54),(-.1,-.54)])),I(cut(U(disc(0,.34,.43),box(0,.2,.43,.16)),U(disc(0,.34,.27),box(0,.15,.27,.22))),-(Y-.1)))
    # A hand lamp throwing its beam.
    D['lamp']=turned(lambda:U(cut(box(-.5,0,.42,.15,.04),*[box(-.7+i*.11,0,.018,.1) for i in range(3)]),poly([(-.12,.15),(.1,.31),(.2,.31),(.2,-.31),(.1,-.31),(-.12,-.15)]),bar(.38,0,.94,0,.05),bar(.38,.2,.88,.44,.05),bar(.38,-.2,.88,-.44,.05)),28)
    arms=[]
    for a in range(0,180,60):
        c,s=np.cos(np.radians(a+30)),np.sin(np.radians(a+30));arms.append(bar(-c*.88,-s*.88,c*.88,s*.88,.065))
        for q in (1,-1):
            for u,l in ((.42,.24),(.66,.2)):
                for e in (1,-1):v=np.radians(a+30+e*52);arms.append(bar(q*c*u,q*s*u,q*(c*u+np.cos(v)*l),q*(s*u+np.sin(v)*l),.05))
    D['snow']=U(*arms)
    D['tree']=U(tree(-.1,-.9,1.32),cut(tree(.6,-.9,.86),*[tree(-.1,-.9,1.32)-.07]),cut(tree(-.74,-.9,.7),tree(-.1,-.9,1.32)-.07))
    win=lambda xs,ys,w,h:[box(x,y,w,h) for x in xs for y in ys]
    D['town']=cut(U(box(-.62,-.32,.3,.56),box(.06,-.06,.32,.82),poly([(-.26,.76),(.38,.76),(.06,.97)]),box(.66,-.42,.27,.46),box(.66,.12,.03,.14),box(0,-.86,.97,.05)),*win((-.73,-.51),(.02,-.24,-.5),.055,.075),*win((-.06,.18),(.52,.26,0,-.26),.06,.075),*win((.57,.75),(-.18,-.44),.05,.07),box(.06,-.68,.09,.16))
    # Down a shaft: steps and an arrow.
    D['down']=U(poly([(0,-.92),(-.46,-.4),(-.17,-.4),(-.17,.2),(.17,.2),(.17,-.4),(.46,-.4)]),box(0,.62,.92,.09),box(-.62,.3,.09,.3),box(.62,.3,.09,.3))
    run=U(disc(.2,.6,.15),bar(.1,.36,-.06,-.04,.125),bar(.1,.36,.36,.18,.06),bar(.36,.18,.56,.26,.055),bar(.06,.38,-.22,.28,.06),bar(-.22,.28,-.34,.06,.055),bar(-.04,-.06,.22,-.26,.085),bar(.22,-.26,.16,-.62,.07),bar(-.07,-.06,-.2,-.38,.085),bar(-.2,-.38,-.5,-.48,.07))
    D['exit']=U(shift(run,-.12),cut(box(.36,0,.56,.92,.02),box(.2,0,.6,.8)),bar(-.96,.34,-.66,.34,.045),bar(-.9,.08,-.62,.08,.045))
    D['clock']=U(cut(disc(0,-.08,.78),disc(0,-.08,.64)),bar(0,-.08,0,.36,.06),bar(0,-.08,.26,-.26,.06),box(0,.82,.17,.07,.03),box(0,.74,.06,.08),bar(.6,.66,.7,.56,.07),*[box(.52*np.cos(np.radians(a)),-.08+.52*np.sin(np.radians(a)),.03,.03) for a in range(0,360,90)])
    # A hand that pulls another up.
    D['revive']=U(cut(disc(0,0,.86),disc(0,0,.74),box(0,.8,.3,.2),box(0,-.8,.3,.2)),box(0,0,.15,.46,.03),box(0,0,.46,.15,.03),poly([(-.3,.98),(-.3,.62),(.02,.8)]),poly([(.3,-.98),(.3,-.62),(-.02,-.8)]))
    f=person(0,-.08,1.12);D['team']=U(f,cut(U(person(-.6,-.12,.84),person(.6,-.12,.84)),f-.075))
    r=.96;hexa=lambda q:poly([(q*np.cos(np.radians(a)),q*np.sin(np.radians(a))) for a in range(30,390,60)])
    D['_plate']=hexa(r);D['_rim']=U(cut(hexa(r),hexa(r-.075)),cut(hexa(r-.13),hexa(r-.155)))
    return D
def shift(d,x):return np.roll(d,int(round(x*M/2)),1)
def turned(F,a,k=1.):
    global X,Y;ox,oy=X,Y;X,Y=rot(a);X,Y=X/k,Y/k
    try:return F()*k
    finally:X,Y=ox,oy
def dollar(cx,cy,k):return U(arc(cx,cy+.32*k,.33*k,.1*k,20,270),arc(cx,cy-.32*k,.33*k,.1*k,200,90),box(cx,cy,.075*k,.86*k))
def curve2shield(k):
    P=[(0,.9),(.3,.76),(.74,.66),(.74,.05),(.6,-.38),(.3,-.7),(0,-.92),(-.3,-.7),(-.6,-.38),(-.74,.05),(-.74,.66),(-.3,.76)];return poly([(x*k,y*k-.0) for x,y in P])
def cutheart(x):
    t=np.linspace(0,2*np.pi,90,endpoint=False);return poly([(.056*16*np.sin(a)**3,.056*(13*np.cos(a)-5*np.cos(2*a)-2*np.cos(3*a)-np.cos(4*a))+.1) for a in t])
def zig():
    P=[(-1,.05),(-.4,.05),(-.24,.32),(-.02,-.36),(.16,.2),(.26,.05),(1,.05)];return U(*[bar(*P[i],*P[i+1],.055) for i in range(len(P)-1)])
def cover(d):a=np.clip(.5-d*M/2,0,1).reshape(N,Q,N,Q).mean((1,3));return (a*255+.5).astype(np.uint8)
def png(path,px):
    h,w,_=px.shape;raw=b''.join(b'\0'+px[y].tobytes() for y in range(h));ch=lambda t,d:struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    open(path,'wb').write(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',w,h,8,6,0,0,0))+ch(b'IDAT',zlib.compress(raw,9))+ch(b'IEND',b''))
if __name__=='__main__':
    out=sys.argv[1];os.makedirs(out,exist_ok=True);A={k:cover(v) for k,v in icons().items()}
    for k,a in A.items():png(os.path.join(out,k+'.png'),np.dstack([np.full((N,N,3),255,np.uint8),a]))
    if len(sys.argv)>2: # every one on its plate, large and at the size it is seen
        names=[k for k in A if k[0]!='_'];C=7;S=160;R=-(-len(names)//C);sheet=np.full((R*(S+60),C*S,4),255,np.uint8);sheet[...,:3]=(14,13,12)
        small=lambda a,n:a[:N//n*n,:N//n*n].reshape(n,N//n,n,N//n).mean((1,3))/255
        for i,k in enumerate(names):
            for n,ox,oy in ((128,16,8),(64,48,146)):
                p,r,g_=small(A['_plate'],n),small(A['_rim'],n),small(A[k],n//2);y0,x0=i//C*(S+60)+oy,i%C*S+ox;t=sheet[y0:y0+n,x0:x0+n,:3].astype(float);c=np.array([(214,136,82),(196,210,222),(255,200,66),(255,98,58)][i%4],float)
                t=t*(1-p[...,None])+c*.3*p[...,None];t=t*(1-r[...,None])+c*r[...,None];q=n//4;s=t[q:q+n//2,q:q+n//2];s[:]=s*(1-g_[...,None])+(c*.4+153)*g_[...,None];sheet[y0:y0+n,x0:x0+n,:3]=t
        png(sys.argv[2],sheet)
    print(len(A),'emblems:',' '.join(A))
