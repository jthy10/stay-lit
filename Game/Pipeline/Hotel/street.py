"""Street, building site and roof. Original work, built from code (see kit.py).
blender -b --factory-startup -P street.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from cloth import *
from plant import P, bolts, flange, pipe, gauge, label, IRON, STEEL, GREYP, RED, YEL
GALV=(.40,.41,.41); GREEN=(.035,.085,.06)

def watertower(name):
    """the wooden tank every old roof in this city has: cedar staves, iron hoops, a cone roof, a steel frame"""
    fresh(81); r=random.Random(9); zt=3.05; R0,R1=1.86,1.80; H=2.75
    F=lambda s,z: s*(1.62-.10*z/zt)
    for sx in (-1,1):
        for sy in (-1,1):
            for q in ((.0,.055,.012,.11),(.055,.0,.11,.012)):   # angle iron legs
                a=Vector((F(sx,0)-sx*q[0]*.9,F(sy,0)-sy*q[1]*.9,.02)); b=Vector((F(sx,zt)-sx*q[0]*.9,F(sy,zt)-sy*q[1]*.9,zt-.16)); loft([[(p.x+x*q[2]/2,p.y+y*q[3]/2,p.z) for x,y in ((-1,-1),(1,-1),(1,1),(-1,1))] for p in (a,b)],'Paint',IRON,smooth=20)
            P((F(sx,0)-sx*.04,F(sy,0)-sy*.04,.02),(.34,.34,.04),IRON,.006); bolts((F(sx,0)-sx*.04,F(sy,0)-sy*.04,.045),'Z',.17,4,.016,a0=pi/4)
    for k in range(4):
        q=[]; f=lambda u,z: (F(u,z),-F(1,z)+.03,z)
        for z0,z1 in ((.12,1.42),(1.42,2.78)): q+=[tube([f(-1,z0),f(1,z1)],.016,'Paint',IRON,8),tube([f(1,z0),(F(-1,z1),-F(1,z1)+.055,z1)],.016,'Paint',IRON,8),lathe([(0,-.02),(.07,-.02),(.07,.02),(0,.02)],(0,-F(1,(z0+z1)/2)+.04,(z0+z1)/2),'Y',12,'Paint',IRON)]
        q+=[box((0,-F(1,1.42)+.03,1.42),(2*F(1,1.42),.05,.10),'Paint',IRON,.004)]; move(q,Matrix.Rotation(k*pi/2,4,'Z'))
    for s in (-1,1): 
        P((0,s*1.50,zt-.09),(3.5,.14,.018),IRON,.003); P((0,s*1.50,zt-.24),(3.5,.14,.018),IRON,.003); P((0,s*1.50,zt-.165),(3.5,.016,.15),IRON,.002)
        P((s*1.50,0,zt-.24),(.12,3.1,.13),IRON,.003)
    for k in range(9): y=-1.52+k*.38; w=2*math.sqrt(max(.2,1.95**2-y*y)); box((k*.0+(k-4)*.38,0,zt-.01),(.10,2*math.sqrt(1.92**2-((k-4)*.38)**2),.15),'Timber',bevel=.006)
    lathe([(0,zt+.065),(1.80,zt+.065),(1.80,zt+.11),(0,zt+.11)],(0,0,0),'Z',48,'Stave')
    # staves, each a hair in or out
    n=62
    for k in range(n):
        a=k*2*pi/n; w=pi/n*.985; d=r.uniform(-.006,.008); zb=zt+.05+r.uniform(-.02,.01); ztop=zt+H+r.uniform(-.008,.008); S=[]
        for z,R in ((zb,R0),(ztop,R1)): S.append([((R+d+o)*math.cos(a+t),(R+d+o)*math.sin(a+t),z) for o,t in ((-.055,-w),(0,-w),(.006,0),(0,w),(-.055,w))])
        loft(S,'Stave',smooth=20)
    for k,z in enumerate((.12,.30,.50,.74,1.02,1.34,1.70,2.10,2.52)): R=R0+(R1-R0)*z/H+.018; tube([(R*math.cos(a),R*math.sin(a),zt+z+.008*math.sin(a*2+k)) for a in [i*2*pi/72 for i in range(72)]],.012,'Paint',IRON,8,True); a=k*.7+.4; box((R*1.010*math.cos(a),R*1.010*math.sin(a),zt+z),(.05,.10,.06),'Paint',IRON,.006,(0,0,a))
    # roof: boards in twelve facets, felted joints, hatch and finial
    m=12; za=zt+H-.03; zp=6.68; Re=2.08
    for k in range(m):
        a,b=k*2*pi/m,(k+1)*2*pi/m; e=[Vector((Re*math.cos(t),Re*math.sin(t),za)) for t in (a,b)]; top=Vector((0,0,zp)); S=[]
        for u in (0,.18,.36,.54,.72,.90): l=e[0].lerp(top,u); q=e[1].lerp(top,u); S+= [[l,q,q-Vector((0,0,.03)),l-Vector((0,0,.03))]]
        for i in range(5): l0,q0,l1,q1=e[0].lerp(top,i*.19),e[1].lerp(top,i*.19),e[0].lerp(top,min(1,(i+1)*.19+.012)),e[1].lerp(top,min(1,(i+1)*.19+.012)); up=Vector((0,0,.028)); loft([[l0+up*1.2,q0+up*1.2,q0,l0],[l1+up*.3,q1+up*.3,q1-up*.7,l1-up*.7]],'Stave',smooth=20)
        tube([e[0]+Vector((0,0,.035)),e[0].lerp(top,.965)+Vector((0,0,.03))],.022,'Paint',(.10,.10,.10),6)
    lathe([(0,za-.02),(1.84,za-.02),(1.84,za+.02),(0,za+.02)],(0,0,0),'Z',36,'Stave'); lathe([(0,zp-.16),(.20,zp-.13),(.16,zp-.05),(.05,zp+.02),(.05,zp+.06),(.08,zp+.09),(.04,zp+.12),(0,zp+.13)],(0,0,0),'Z',20,'Paint',GALV)
    # riser pipe in its box, overflow, ladder
    P((0,0,1.5),(.34,.34,3.0),(.17,.15,.13),.01); pipe([(.55,0,.0),(.55,0,3.1)],.05,GALV); pipe([(-1.2,-1.45,zt+2.35),(-1.35,-1.62,zt+2.35),(-1.36,-1.64,zt+2.1),(-1.38,-1.60,.6)],.035,GALV,5)
    y=-2.02
    for s in (-1,1): tube(soft([(s*.20,-1.70,.05),(s*.20,-1.93,2.6),(s*.20,y,3.2),(s*.20,y+.03,5.6),(s*.20,y+.03,5.98),(s*.20,-1.45,6.15)],4),.018,'Paint',IRON,8)
    for k in range(19): z=.35+k*.30; yy=-1.70-.23*min(1,z/2.6)-.09*max(0,min(1,(z-2.6)/.6)); rod((-.20,yy,z),(.20,yy,z),.011,'Paint',IRON,8)
    [rod((s*.20,y+.02,z),(s*.20,-1.80,z),.010,'Paint',IRON,8) for s in (-1,1) for z in (3.4,4.5,5.5)]; finish(name)
def satdish(name):
    fresh(82); w=(.60,.60,.57)
    for y in (-.45,.45): P((0,y,.03),(1.30,.06,.06),GALV,.004)
    for x in (-.55,.55): P((x,0,.075),(.06,1.20,.04),GALV,.004); [box((x,q*.34,.145),(.40,.20,.10),'Fabric',(.30,.29,.27),.010) for q in (-1,1)]
    P((0,0,.075),(.24,.24,.02),GALV,.003); rod((0,0,.07),(0,0,.98),.045,'Chrome',GALV,18); [tube([(sx*.50,sy*.42,.09),(sx*.03,sy*.03,.68)],.015,'Chrome',GALV,8) for sx in (-1,1) for sy in (-1,1)]; lathe([(.045,-.03),(.06,-.03),(.06,.03),(.045,.03),(.045,-.03)],(0,0,.68),'Z',18,'Chrome',GALV); bolts((0,0,.09),'Z',.095,4,.010,a0=pi/4)
    # the reflector: offset paraboloid with a rolled rim and ribs behind
    tilt=.62; M=Matrix.Translation((0,-.10,1.19))@Matrix.Rotation(-tilt,4,'X')@Matrix.Rotation(pi/2,4,'X'); a_,b_=.75,.80; f=lambda u: .20*u*u; q=[]
    prof=[(0,0)]+[(u,f(u)) for u in (.15,.3,.45,.6,.75,.9,.985)]+[(1.0,f(1)-.004),(1.012,f(1)+.010),(1.0,f(1)+.018),(.985,f(.985)+.014)]+[(u,f(u)+.008) for u in (.9,.75,.6,.45,.3,.15)]+[(0,.008)]
    d=lathe(prof,(0,0,0),'Z',56,'Paint',w,40); d.data.transform(Matrix.Diagonal((a_,b_,1,1))); q.append(d)
    q+=[tube([(x*a_*.2,y*b_*.2,-.05),(x*a_*.6,y*b_*.6,.05),(x*a_*.93,y*b_*.93,.155)],.016,'Paint',GALV,6) for x,y in [(math.cos(t),math.sin(t)) for t in (pi/4,3*pi/4,5*pi/4,7*pi/4)]]+[lathe([(0,-.09),(.17,-.09),(.18,-.05),(.18,-.01),(0,0)],(0,0,0),'Z',26,'Paint',GALV)]
    # feed arm from the lower rim (local -y is down) to the horn
    foc=Vector((0,-.44,.64)); q+=[tube(soft([(0,-b_*.98,.12),(0,-b_*1.02,.30),foc+Vector((0,-.10,.0))],5),.018,'Paint',GALV,8,flat=1.4),tube([(-a_*.86,-b_*.40,.175),foc+Vector((-.03,-.04,.0))],.007,'Chrome',GALV,6),tube([(a_*.86,-b_*.40,.175),foc+Vector((.03,-.04,.0))],.007,'Chrome',GALV,6)]
    h=[lathe([(0,-.16),(.045,-.16),(.055,-.14),(.055,-.04),(.03,-.02),(.03,.02),(.052,.05),(.052,.085),(.046,.09),(0,.092)],(0,0,0),'Z',22,'Paint',w),box((0,-.07,-.08),(.06,.07,.10),'Paint',GREYP,.01)]; move(h,Matrix.Translation(foc)@Matrix.Rotation(pi-.45,4,'X')); q+=h; move(q,M)
    P((0,.075,1.02),(.16,.13,.18),GALV,.006); [P((s*.095,.03,1.06),(.012,.24,.26),GALV,.003,(-.3,0,0)) for s in (-1,1)]; bolts((.105,.02,1.10),'X',.06,3,.010); pipe([(0,.08,.95),(.07,.09,.8),(.055,.06,.4),(.20,.30,.06),(.50,.60,.02)],.007,(.02,.02,.02),5,'Rubber',6); finish(name)
def roofvent(name):
    """a wind-driven turbine ventilator on its kerb"""
    fresh(83); pot([(0,.90,.90,.01),(.012,.92,.92,.012),(.02,.80,.80,.012),(.34,.74,.74,.012),(.345,.78,.78,.012),(.39,.78,.78,.012),(.40,.76,.76,.012)],'Paint',GALV,k=2,smooth=25); lathe([(0,.39),(.35,.39),(.30,.44),(.29,.50),(.29,.60),(0,.60)],(0,0,0),'Z',40,'Chrome',GALV,30)
    lathe([(0,.60),(.325,.60),(.33,.606),(.33,.624),(.325,.63),(0,.63)],(0,0,0),'Z',40,'Chrome',GALV,30); lathe([(0,.63),(.20,.63),(.20,1.14),(0,1.14)],(0,0,0),'Z',24,'Dark',(.02,.02,.02)); n=30
    for k in range(n):
        a=k*2*pi/n; S=[]
        for i in range(11):
            t=i/10; z=.63+.52*t; R=.31+.115*math.sin(pi*min(1,t*1.02))**.7*(1-.12*t); L=[(R-.10*q,a+q*.25) for q in (0,.33,.66,1)]; S.append([(rr_*math.cos(b),rr_*math.sin(b),z) for rr_,b in L]+[((rr_-.004)*math.cos(b+.012),(rr_-.004)*math.sin(b+.012),z) for rr_,b in L[::-1]])
        loft(S,'Chrome',GALV,smooth=40)
    lathe([(0,1.13),(.30,1.13),(.315,1.14),(.31,1.155),(.22,1.195),(.10,1.22),(.03,1.228),(.03,1.245),(0,1.25)],(0,0,0),'Z',40,'Chrome',GALV,40); screws([(s*.30,-.392,.37) for s in (-1,0,1)],.008,'Y','Plated'); finish(name)
def newsbox(name):
    fresh(84); B=(.03,.10,.26); y=-.21
    P((0,.0,.025),(.44,.38,.05),IRON,.008); rod((0,.02,.04),(0,.02,.40),.045,'Paint',B,18); P((0,.02,.40),(.30,.26,.03),B,.006)
    pot([(.405,.46,.40,.03),(.415,.48,.42,.035),(1.0,.48,.42,.035),(1.045,.47,.41,.04)],'Paint',B,k=4); pot([(1.04,.49,.43,.04),(1.05,.50,.44,.045),(1.085,.50,.44,.045),(1.11,.46,.40,.05),(1.12,.36,.30,.05)],'Paint',B,k=5,smooth=50)
    # window door with papers behind it
    P((0,y-.005,.86),(.43,.022,.33),B,.006); box((0,y-.0165,.875),(.35,.004,.235),'Dark',(.01,.01,.01),0); box((-.0,y-.0195,.865),(.29,.003,.205),'Fabric',(.55,.54,.49),.0005); [box((0,y-.0213,.935-k*.0),(.26,.001,.026),'Dark',(.03,.03,.03),0) for k in (0,)]; box((-.065,y-.0213,.865),(.13,.001,.075),'Dark',(.16,.16,.16),0); [box((.075,y-.0213,.895-k*.012),(.115,.001,.005),'Dark',(.12,.12,.12),0) for k in range(6)]; [box((-.0,y-.0213,.812-k*.010),(.26,.001,.0045),'Dark',(.14,.14,.14),0) for k in range(4)]; box((0,y-.0245,.875),(.352,.003,.237),'Glass',(.05,.06,.06),.001); frame(.375,.26,[(0,0),(0,.010),(.012,.008),(.012,0)],'Plated',(0,y-.0165,.875))
    tube(soft([(-.12,y-.012,.725),(-.12,y-.045,.725),(.12,y-.045,.725),(.12,y-.012,.725)],3),.009,'Plated',n=8); P((0,y-.004,.56),(.40,.014,.22),(.62,.60,.54),.004); words('NEWS',(0,y-.012,.575),.125,'Paint',B,.001); box((0,y-.012,.485),(.34,.001,.010),'Paint',B,0)
    P((.155,y-.010,1.045),(.12,.06,.085),(.30,.30,.29),.008); box((.155,y-.042,1.062),(.030,.004,.004),'Dark',(.005,.005,.005),0); lathe([(.012,0),(.012,-.008),(0,-.010)],(.155,y-.040,1.03),'Y',14,'Plated'); [rod((s*.218,y-.012,.71),(s*.218,y-.012,.735),.008,'Plated',n=8) for s in (-1,1)]
    for s in (-1,1): label((s*.2415,0,.80),.26,.26,(.62,.60,.54),'X',s)
    finish(name)
def head(M,lit=1,n=3,back=True):
    """a signal head of n lenses facing -Y, its bottom at the origin"""
    q=[]; h=.30
    for k in range(n):
        z=h*(k+.5); q+=[box((0,0,z),(.31,.19,h-.006),'Paint',(.05,.055,.05),.014,seg=3)]; col=((.03,.35,.12),(.55,.28,.02),(.50,.02,.015))[k if n==3 else (0,2)[k]]; on=(k==lit)
        q+=[lathe([(0,-.030),(.05,-.028),(.085,-.018),(.104,0),(0,0)],(0,-.095,z),'Y',28,'Lamp' if on else 'Glass',col if on else tuple(c*.25 for c in col)),lathe([(.104,0),(.112,0),(.112,-.012),(.104,-.012),(.104,0)],(0,-.095,z),'Y',28,'Rubber')]
        # visor: a tube cut away below
        S=[]
        for i in range(17): a=-.35+(pi+.7)*i/16; dy=.17*(.35+.65*max(0,math.sin((i/16)*pi))**.6); S.append([(r*math.cos(a),y,z+r*math.sin(a)) for r,y in ((.115,-.093),(.115,-.095-dy),(.111,-.095-dy),(.111,-.093))])
        q.append(loft(S,'Paint',(.05,.055,.05),smooth=40)); q+=[box((-.158,0,z+s*.10),(.012,.05,.02),'Chrome',STEEL,.002) for s in (-1,1)]
    move(q,M); return q
def polebase(R,x,y,t=GREEN,h=.55):
    for z0,w in ((0,1.0),): lathe([(0,0),(R*2.5,0),(R*2.5,.03),(R*2.1,.05),(R*2.0,h*.55),(R*1.75,h*.62),(R*1.6,h*.85),(R*1.25,h*.92),(R*1.15,h),(R,h+.01),(0,h+.01)],(x,y,0),'Z',12,'Paint',t,25)
    bolts((x,y,.035),'Z',R*2.25,4,.016,h=.02,a0=pi/4); P((x,y-R*2.03,h*.30),(.12,.012,.17),t,.004)
def trafficlight(name):
    """a signal on its post: one head on a short arm over the road, one at eye height with the walk sign and the button"""
    fresh(85); Y=.17; t=(.09,.10,.095); polebase(.075,0,Y,t); lathe([(0,.5),(.068,.5),(.055,5.12),(.062,5.13),(.062,5.16),(.03,5.19),(0,5.20)],(0,Y,0),'Z',20,'Paint',t,40)
    tube(soft([(0,Y,4.70),(0,Y-.12,4.86),(0,Y-.26,4.90),(0,Y-.33,4.90)],4),.032,'Paint',t,12); tube([(0,Y,4.45),(0,Y-.30,4.86)],.016,'Paint',t,8); head(Matrix.Translation((0,-.13,3.98)),2); tube([(0,-.09,4.88),(0,-.09,4.92)],.05,'Paint',t,12); P((0,-.11,4.90),(.10,.14,.05),t,.01)
    head(Matrix.Translation((0,-.13,2.62)),2); [tube([(0,Y,z),(0,-.06,z)],.022,'Paint',t,10) for z in (2.70,3.44)]; 
    P((0,-.02,2.36),(.36,.18,.34),(.05,.055,.05),.014); box((0,-.112,2.36),(.29,.006,.27),'Glass',(.01,.012,.012),.002); 
    # the raised hand on the walk sign
    [box((-.045+k*.026,-.116,2.40+(.012 if k in (1,2) else 0)),(.018,.002,.10),'Lamp',(.55,.16,.02),.0) for k in range(4)]; box((-.006,-.116,2.315),(.098,.002,.08),'Lamp',(.55,.16,.02),0); box((.060,-.116,2.335),(.018,.002,.07),'Lamp',(.55,.16,.02),0,(0,-.6,0)); tube([(0,Y,2.36),(0,.05,2.36)],.022,'Paint',t,10)
    P((0,Y-.10,1.12),(.11,.06,.20),YEL,.010); lathe([(.032,0),(.032,-.010),(.024,-.012),(.024,-.020),(0,-.022)],(0,Y-.13,1.08),'Y',20,'Chrome',STEEL); P((0,Y-.105,1.36),(.13,.010,.20),(.60,.59,.54),.002); [box((0,Y-.111,1.41-k*.05),(.08,.001,.016),'Dark',(.03,.03,.03),0) for k in range(3)]; lathe([(.058,-.03),(.074,-.03),(.074,.03),(.058,.03),(.058,-.03)],(0,Y,2.36),'Z',18,'Chrome',STEEL); finish(name)
def citylight(name):
    """an eight metre street light; the arm reaches forward over the road"""
    fresh(86); Y=1.00; t=(.10,.105,.10); polebase(.095,0,Y,t,.70); lathe([(0,.65),(.088,.65),(.058,7.35),(0,7.36)],(0,Y,0),'Z',22,'Paint',t,40)
    pts=[(0,Y,7.25),(0,Y-.03,7.62),(0,Y-.22,7.98),(0,Y-.60,8.10),(0,Y-1.05,8.10),(0,Y-1.45,8.06)]; tube(soft(pts,6),lambda u:.052-.016*u,'Paint',t,14); tube([(0,Y-.02,7.05),(0,Y-.68,8.06)],.014,'Paint',t,8); lathe([(.060,-.05),(.074,-.05),(.074,.05),(.060,.05),(.060,-.05)],(0,Y,7.05),'Z',18,'Chrome',STEEL)
    S=[]
    for k in range(13): u=k/12; y=Y-1.40-.70*u; w=.20*max(.18,math.sin(pi*(.12+.80*u))**.6); h=.085*max(.3,math.sin(pi*(.10+.80*u))**.7); S.append([(w*math.cos(a),y,8.065+(h*math.sin(a) if math.sin(a)>0 else .035*math.sin(a))-.02*u) for a in [i*2*pi/22 for i in range(22)]])
    loft(S,'Paint',GREYP,smooth=50); L=[]
    for k in range(9): u=k/8; y=Y-1.56-.45*u; w=.155*max(.10,math.sin(pi*(.06+.88*u))**.5); L.append([(w*math.cos(a),y,8.030-max(0,-math.sin(a))*.075*max(.1,math.sin(pi*(.06+.88*u)))+(0 if math.sin(a)<0 else .005)) for a in [i*2*pi/20 for i in range(20)]])
    loft(L,'Lamp',(.95,.72,.40),smooth=60); lathe([(0,0),(.035,0),(.035,.05),(.025,.075),(0,.08)],(0,Y-1.75,8.12),'Z',16,'Paint',(.05,.05,.05)); label((0,Y-.092,2.2),.09,.14); P((0,Y-.075,3.0),(.10,.03,.12),GREYP,.006); finish(name)
def foodcart(name):
    """a hot dog cart: steel box, warming lids, griddle, awning umbrella on a pole; the vendor stands at the back"""
    fresh(87); W,D=1.20,.66; T=.92; r=random.Random(6)
    box((0,0,.60),(W,D,.60),'Steel',bevel=.008); box((0,0,T-.01),(W+.06,D+.06,.035),'Steel',bevel=.008); box((0,-D/2-.004,.60),(W-.08,.010,.46),'Paint',(.42,.035,.025),.004); box((0,-D/2-.0105,.60),(W-.16,.004,.30),'Paint',(.70,.55,.12),.002); words('HOT DOGS',(0,-D/2-.013,.655),.135,'Paint',(.42,.03,.02),.0012); words('PRETZELS  SODA',(0,-D/2-.013,.535),.068,'Paint',(.05,.05,.05),.0012)
    for x,y,R in ((-.44,-.36,.21),(-.44,.36,.21)): 
        s=1 if y>0 else -1; lathe([(R*.80,-.022),(R,-.018),(R+.006,0),(R,.018),(R*.80,.022),(R*.80,-.022)],(x,y,R+.004),'Y',32,'Rubber'); lathe([(R*.72,-.012),(R*.82,-.014),(R*.82,.014),(R*.72,.012),(R*.72,-.012)],(x,y,R+.004),'Y',32,'Chrome',STEEL); [rod((x,y,R+.004),(x+R*.76*math.cos(a),y,R+.004+R*.76*math.sin(a)),.004,'Chrome',STEEL,6) for a in [k*pi/7 for k in range(14)]]; lathe([(0,-.03),(.028,-.03),(.028,.03),(0,.03)],(x,y,R+.004),'Y',16,'Chrome',STEEL)
    rod((-.44,-.36,.214),(-.44,.36,.214),.012,'Dark',IRON); [P((-.44,s*.29,.27),(.06,.03,.14),IRON,.004) for s in (-1,1)]; [rod((.46,s*.24,.0),(.46,s*.24,.31),.018,'Steel',n=12) for s in (-1,1)]; [lathe([(0,0),(.03,0),(.03,.012),(.019,.02),(0,.02)],(.46,s*.24,0),'Z',14,'Rubber') for s in (-1,1)]
    # lids, griddle, bottles, napkins, bun drawer
    for x in (-.40,-.12): box((x,.0,T+.03),(.25,.46,.05),'Steel',bevel=.006); c=lathe([(0,-.12),(.20,-.12),(.205,-.115),(.205,.115),(.20,.12),(0,.12)],(0,0,0),'X',32,'Steel',arc=.5); c.data.transform(Matrix.Translation((x,0,T+.055))@Matrix.Diagonal((1,1.0,.42,1))@Matrix.Rotation(pi/2,4,'X')); 
    for x in (-.40,-.12): rod((x-.06,-.10,T+.155),(x+.06,-.10,T+.155),.008,'Black',n=8); [rod((x+q*.05,-.10,T+.12),(x+q*.05,-.10,T+.155),.005,'Black',n=6) for q in (-1,1)]
    box((.22,.02,T+.022),(.34,.50,.030),'Black',bevel=.006); [tube([(.08,-.16+k*.05,T+.050),(.15,-.158+k*.05,T+.052),(.22,-.16+k*.05,T+.050)],.0125,'Paint',(.28,.09,.045),10) for k in range(5)]
    for k,c in enumerate(((.62,.44,.03),(.45,.02,.015),(.62,.44,.03))): lathe([(0,0),(.028,0),(.030,.01),(.030,.12),(.020,.145),(.012,.15),(.004,.195),(0,.196)],(.46,-.20+k*.075,T+.008),'Z',18,'Paint',c)
    box((.50,.12,T+.055),(.11,.15,.10),'Plated',bevel=.006); box((.50,.12,T+.108),(.075,.115,.012),'Linen',bevel=.003); box((.31,D/2+.006,.72),(.44,.018,.20),'Steel',bevel=.004); rod((.17,D/2+.035,.77),(.45,D/2+.035,.77),.008,'Steel',n=8); box((-.28,D/2+.006,.60),(.50,.018,.44),'Steel',bevel=.004); rod((-.10,D/2+.03,.50),(-.10,D/2+.03,.70),.008,'Steel',n=8)
    tube(soft([(W/2,-.27,.80),(W/2+.10,-.27,.83),(W/2+.12,-.22,.84),(W/2+.12,.22,.84),(W/2+.10,.27,.83),(W/2,.27,.80)],4),.015,'Steel',n=12); None
    # umbrella
    px,py=0.02,.10; rod((px,py,T-.0),(px,py,2.17),.017,'Plated',n=12); lathe([(0,0),(.035,0),(.035,.02),(.022,.03),(.022,.10),(0,.10)],(px,py,T+.005),'Z',16,'Plated'); n=8; R=.735; zt=2.15; zs=1.86
    for k in range(n):
        a0,a1=k*2*pi/n,(k+1)*2*pi/n; G=[]
        for i in range(9):
            u=i/8; row=[]
            for j in range(7):
                v=j/6; a=a0+(a1-a0)*v; rim=R*(math.cos(pi/n)/math.cos((v-.5)*2*pi/n)); q=rim*u; sag=.030*math.sin(pi*v)*u; row.append((px+q*math.cos(a),py+q*math.sin(a),zt-(zt-zs)*u**1.35-sag))
            G.append(row)
        for dz in (.03,.09,.135): G.append([(p[0]+.012*math.cos(a0+(a1-a0)*j/6),p[1]+.012*math.sin(a0+(a1-a0)*j/6),p[2]-dz-(.018*abs(math.sin(j/6*pi*2)) if dz>.1 else 0)) for j,p in enumerate(G[8])])
        G=[[p for p in g] for g in G]; o=sheet(G,'Canvas' if k%2 else 'Burgundy',.003,side=0); o['soft']=1
        tube([(px+.02*math.cos(a0),py+.02*math.sin(a0),zt-.02),(px+R*.55*math.cos(a0),py+R*.55*math.sin(a0),zt-(zt-zs)*.55**1.35-.012),(px+R*math.cos(a0),py+R*math.sin(a0),zs-.010)],.0045,'Plated',n=6); tube([(px+.02*math.cos(a0),py+.02*math.sin(a0),1.80),(px+R*.55*math.cos(a0),py+R*.55*math.sin(a0),zt-(zt-zs)*.55**1.35-.016)],.004,'Plated',n=6)
    lathe([(0,1.78),(.028,1.78),(.028,1.83),(0,1.83)],(px,py,0),'Z',14,'Black'); lathe([(0,0),(.03,0),(.022,.02),(.012,.045),(0,.05)],(px,py,zt-.004),'Z',14,'Plated'); finish(name,(1,))
def coupler(p,axis='Z'): lathe([(.0225,-.022),(.034,-.022),(.036,0),(.034,.022),(.0225,.022),(.0225,-.022)],p,axis,10,'Chrome',(.34,.34,.32))
def scaffold(name):
    """one bay of frame scaffold; people walk through it along X under the planks"""
    fresh(88); g=(.40,.41,.40); r=random.Random(4); X=.955; Y=.46
    for sx in (-1,1):
        x=sx*X
        for sy in (-1,1): rod((x,sy*Y,.02),(x,sy*Y,1.97),.021,'Chrome',g,14); P((x,sy*Y,.006),(.12,.10,.012),IRON,.002); rod((x,sy*Y,.012),(x,sy*Y,.14),.027,'Chrome',(.36,.36,.34),12); coupler((x,sy*Y,1.30)); coupler((x,sy*Y,.42)); rod((x,sy*Y,1.96),(x,sy*Y,2.0),.015,'Chrome',g,10)
        rod((x,-Y,1.905),(x,Y,1.905),.021,'Chrome',g,14); tube(soft([(x,-Y,1.42),(x,-Y+.02,1.70),(x,-Y+.14,1.86),(x,-Y+.24,1.90)],4),.016,'Chrome',g,10); tube(soft([(x,Y,1.42),(x,Y-.02,1.70),(x,Y-.14,1.86),(x,Y-.24,1.90)],4),.016,'Chrome',g,10); [rod((x,s*Y,z),(x,s*(Y-.115 if z<1.6 else Y-.08),z),.010,'Chrome',g,8) for s in (-1,1) for z in ()]
    # crossed braces and a guard rail on both long sides
    for sy in (-1,1):
        y=sy*(Y+.030); tube([(-X,y,.42),(X,y,1.30)],.0125,'Chrome',g,10); tube([(X,y+sy*.012,.42),(-X,y+sy*.012,1.30)],.0125,'Chrome',g,10); lathe([(0,-.012),(.018,-.012),(.018,.024),(0,.024)],(0,y,.86),'Y',10,'Chrome',(.34,.34,.32)); [rod((sx*X,sy*Y,z),(sx*X,y+sy*.02,z),.008,'Chrome',g,8) for sx in (-1,1) for z in (.42,1.30)]
    for k in range(4): y=-.345+k*.23; box((r.uniform(-.008,.008),y,1.949),(1.98,.222,.045),'Timber',bevel=.004,rot=(0,0,r.uniform(-.004,.004))); [box((s*.93,y,1.949),(.035,.225,.047),'Chrome',(.40,.40,.38),.001) for s in (-1,1)]
    finish(name)
def drywall(name):
    """twenty-six boards on bearers, the top ones knocked askew, one with a broken corner"""
    fresh(89); r=random.Random(12); T=.0127
    for x in (-.95,-.32,.32,.95): box((x,0,.035),(.09,1.20,.07),'Timber',bevel=.004)
    z=.0705
    for k in range(26):
        dx,dy,a=(r.uniform(-.006,.006),r.uniform(-.005,.005),0) if k<23 else (r.uniform(-.02,.02),r.uniform(-.015,.015),r.uniform(-.012,.012)); w,d=2.42,1.195
        if k==25: slab([(-w/2,-d/2),(w/2-.20,-d/2),(w/2-.17,-d/2+.05),(w/2-.09,-d/2+.075),(w/2-.07,-d/2+.15),(w/2,-d/2+.20),(w/2,d/2),(-w/2,d/2)],0,T-.0006,'Fabric',(.46,.455,.43),.0012,rot=(0,0,a),c=(dx,dy,z),seg=1)
        else: box((dx,dy,z+T/2),(w,d,T-.0006),'Fabric',(.44,.435,.41) if k%2 else (.40,.385,.35),.0014,rot=(0,0,a),seg=1)
        for s in (-1,1): box((dx+s*(w/2+.0008),dy,z+T/2),(.0024,d-.02,T-.003),'Fabric',(.60,.60,.58),0,rot=(0,0,a)) if k%2==0 and k<23 else None
        z+=T
    # binding tape on the long edges, a bucket ring of dust, a utility knife
    None; box((.55,.10,z+.005),(.15,.028,.012),'Paint',YEL,.004,rot=(0,0,.5)); tube([(.62,.139,z+.005),(.645,.153,z+.005)],.004,'Plated',n=6,flat=.4); finish(name)
def worklight(name):
    """two halogen floods on a tripod"""
    fresh(90); 
    for k in range(3): a=k*2*pi/3+pi/6; d=Vector((math.cos(a),math.sin(a),0)); tube([d*.045+Vector((0,0,.72)),d*.325+Vector((0,0,.03))],.012,'Paint',YEL,10); tube([d*.03+Vector((0,0,.34)),d*.19+Vector((0,0,.385))],.007,'Chrome',STEEL,8); lathe([(0,-.03),(.016,-.03),(.018,-.01),(.016,.03),(0,.03)],tuple(d*.330+Vector((0,0,.032))),'Z',12,'Rubber'); box(d*.045+Vector((0,0,.72)),(.05,.03,.05),'Black',bevel=.006,rot=(0,0,a))
    rod((0,0,.28),(0,0,.86),.019,'Paint',YEL,14); rod((0,0,.84),(0,0,1.36),.014,'Chrome',STEEL,12); lathe([(0,.68),(.045,.68),(.05,.69),(.05,.75),(.045,.76),(0,.76)],(0,0,0),'Z',18,'Black'); lathe([(0,.84),(.026,.84),(.026,.89),(0,.89)],(0,0,0),'Z',14,'Black'); [lathe([(0,0),(.007,0),(.007,s*.03),(.016,s*.032),(.016,s*.05),(0,s*.052)],(s*.02,0,.865),'X',8,'Black') for s in (1,)]
    rod((-.24,0,1.36),(.24,0,1.36),.013,'Chrome',STEEL,12); lathe([(0,-.03),(.024,-.03),(.024,.03),(0,.03)],(0,0,1.36),'Z',14,'Black')
    for s in (-1,1):
        q=[box((0,.0,.0),(.235,.075,.170),'Paint',YEL,.014,seg=3),box((0,-.044,0),(.245,.018,.180),'Black',bevel=.006),box((0,-.0535,0),(.20,.004,.135),'Lamp',(1.,.88,.66),.001),rod((-.085,-.060,0),(.085,-.060,0),.005,'Lamp',(1.,.95,.82),8)]+[tube(soft([(x,-.056,-.075),(x,-.082,-.06),(x,-.082,.06),(x,-.056,.075)],3),.0022,'Plated',n=6) for x in (-.075,-.025,.025,.075)]+[tube([(-.115,-.072,z),(.115,-.072,z)],.0022,'Plated',n=6) for z in (-.03,.03)]+[box((-.08+k*.04,.048,0),(.006,.03,.13),'Paint',YEL,.002) for k in range(5)]+[box((0,.03,.105),(.06,.05,.05),'Black',bevel=.008)]
        b=[tube(soft([(.128,0,.0),(.132,0,-.10),(.10,0,-.135),(-.10,0,-.135),(-.132,0,-.10),(-.128,0,0)],3),.007,'Black',n=8,flat=1.8)]; M=Matrix.Translation((s*.165,0,1.515))@Matrix.Rotation(s*.20,4,'Z'); move(q,M@Matrix.Rotation(.16 if s<0 else -.05,4,'X')); move(b,M)
        tube(soft([(s*.165,.05,1.62),(s*.17,.10,1.55),(s*.12,.07,1.40),(s*.03,.02,1.20),(.018*s,.018,.95),(.02*s,.02,.45)],5),.005,'Rubber',n=6)
    tube(soft([(0,.02,.46),(.02,.05,.20),(.06,.10,.02),(.16,.16,.007),(.22,.04,.007),(.12,-.06,.007),(.02,.02,.007),(.10,.17,.007),(.24,.12,.007),(.27,.02,.007)],6),.006,'Rubber',n=6); finish(name)
ALL=dict(h_watertower=watertower,h_satdish=satdish,h_roofvent=roofvent,h_newsbox=newsbox,h_trafficlight=trafficlight,h_citylight=citylight,h_foodcart=foodcart,h_scaffold=scaffold,h_drywall=drywall,h_worklight=worklight)
if __name__=='__main__': run(ALL)
