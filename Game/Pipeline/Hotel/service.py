"""Kitchen, laundry, housekeeping, gym and pool. Original work, built from code (see kit.py).
blender -b --factory-startup -P service.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from cloth import *
from rooms import tap, roll
RED=(.42,.03,.02); GREENL=(.05,.5,.10); AMBER=(.7,.32,.03)

def feet(xs,ys,h,r=.022):
    for x in xs:
        for y in ys: lathe([(0,0),(r*1.15,0),(r*1.15,.008),(r*.7,.014),(r*.7,h*.5),(r,h*.5),(r,h),(0,h)],(x,y,0),'Z',14,'Steel')
def dial(x,y,z,r=.027,mark=True):
    lathe([(r*1.25,0),(r*1.25,-.004),(r,-.006),(r*.92,-.032),(r*.8,-.036),(0,-.036)],(x,y,z),'Y',20,'Black'); box((x,y-.036,z+r*.45),(.004,.003,r*.8),'Enamel',bevel=0); box((x,y-.031,z),(r*.42,.016,r*1.7),'Black',bevel=.003)
def lamp(x,y,z,c,r=.006): lathe([(r*1.5,0),(r*1.5,-.002),(r*1.1,-.003),(0,-.003)],(x,y,z),'Y',12,'Plated'); lathe([(r,-.002),(r*.9,-.006),(0,-.008)],(x,y,z),'Y',12,'Lamp',c)
def handle(x0,x1,y,z,r=.012,off=.045):
    rod((x0,y-off,z),(x1,y-off,z),r,'Steel',n=12); [rod((x,y+.002,z),(x,y-off,z),r*.8,'Steel',n=10) for x in (x0+(x1-x0)*.07,x1-(x1-x0)*.07)]
def kerbs(x0,x1,z,y,n=9): [box((x0+(x1-x0)*(k+.5)/n,y,z),((x1-x0)/n*.55,.004,.006),'Black',bevel=.001) for k in range(n)]

def range_(name):
    """six burners over two ovens, with a splash back and shelf"""
    fresh(51); W,D=1.22,.80; y=-D/2-.01; feet((-.54,.54),(-.32,.32),.15,.024)
    box((0,0,.49),(W,D-.02,.68),'Steel',bevel=.004); box((0,0,.855),(W,D,.055),'Steel',bevel=.006)
    for s in (-1,1):
        x=s*.303; box((x,y-.012,.455),(.585,.034,.50),'Steel',bevel=.008,seg=3); box((x,y-.0285,.49),(.40,.004,.22),'Black',bevel=.001); box((x,y-.030,.49),(.36,.004,.18),'Glass',(.02,.02,.022),.001); handle(x-.25,x+.25,y-.026,.665,.013,.048); [box((x+q*.23,y-.006,.195),(.06,.03,.02),'Steel',bevel=.004) for q in (-1,1)]
    box((0,y-.004,.775),(W,.034,.105),'Steel',bevel=.005,rot=(-.12,0,0))
    for k in range(8): dial(-.53+k*.1515,y-.021,.775,.024)
    rod((-W/2+.02,y-.072,.845),(W/2-.02,y-.072,.845),.014,'Steel',n=14); [box((x,y-.035,.850),(.014,.09,.022),'Steel',bevel=.003) for x in (-W/2+.05,0,W/2-.05)]
    # burners and cast grates
    for i in range(3):
        for j in range(2):
            x,yy=-.395+i*.395,-.185+j*.345; box((x,yy,.884),(.375,.325,.006),'Black',bevel=.002); lathe([(0,0),(.055,0),(.060,.008),(.060,.014),(.045,.022),(.045,.027),(.038,.030),(0,.030)],(x,yy,.886),'Z',24,'Black'); lathe([(.058,.0),(.062,.004),(.058,.008),(.054,.004),(.058,.0)],(x,yy,.892),'Z',24,'Brass')
            for q in (-1,1): box((x+q*.178,yy,.914),(.014,.325,.016),'Black',bevel=.003); box((x,yy+q*.155,.914),(.37,.014,.016),'Black',bevel=.003)
            for a in range(8): t=a*pi/4; R=.165 if a%2==0 else .205; box((x+math.cos(t)*(.045+R)/2*1.0,yy+math.sin(t)*(.045+min(R,.152 if a in (2,6) else R))/2,.918),((R if a not in (2,6) else .152)-.045,.011,.018),'Black',bevel=.003,rot=(0,0,t))
            for q in (-1,1): [box((x+q*.178,yy+w*.155,.900),(.016,.016,.024),'Black',bevel=.003) for w in (-1,1)]
    box((0,D/2-.02,1.165),(W,.04,.58),'Steel',bevel=.004); box((0,D/2-.155,1.44),(W,.29,.022),'Steel',bevel=.005); box((0,D/2-.292,1.447),(W,.012,.036),'Steel',bevel=.004)
    for x in (-.585,.585): slab([(0,0),(.24,0),(0,-.17)],0,.004,'Steel',bevel=.001,rot=(pi/2,0,-pi/2),c=(x,D/2-.04,1.43))
    kerbs(-.45,.45,1.385,D/2-.042,18)
    # a stockpot and a pan left on it
    lathe([(0,0),(.150,0),(.158,.008),(.158,.235),(.164,.238),(.164,.244),(.155,.244),(.153,.010),(0,.010)],(-.395,.16,.927),'Z',36,'Steel'); [tube(soft([(-.395+q*.156,.12,1.12),(-.395+q*.20,.13,1.125),(-.395+q*.20,.19,1.125),(-.395+q*.156,.20,1.12)],4),.006,'Steel',n=8) for q in (-1,1)]
    lathe([(0,0),(.115,0),(.140,.042),(.146,.044),(.137,.044),(.112,.005),(0,.005)],(.395,-.185,.927),'Z',36,'Black'); tube([(.395,-.31,.965),(.385,-.40,.985),(.372,-.485,.99)],lambda t:.009+.003*t,'Black',n=8,flat=1.5); finish(name)
def hood(name):
    fresh(52); W,D,H=2.40,1.10,.70; f=.42
    box((0,-D/2+.006,.21),(W,.012,.42),'Steel',bevel=.002); box((0,-D/2+.105,.565),(W,.012,.355),'Steel',bevel=.002,rot=(-.62,0,0)); box((0,.12,H-.008),(W,D-.26,.016),'Steel',bevel=.002); box((0,D/2-.006,H/2),(W,.012,H),'Steel',bevel=.002)
    for s in (-1,1): slab([(-D/2,0),(D/2,0),(D/2,H),(-D/2+.215,H),(-D/2,.42)],0,.012,'Steel',bevel=.001,rot=(pi/2,0,pi/2),c=(s*(W/2-.006)-.006,0,0))
    # gutter, filters in a V, light fittings under the canopy
    tube([(x,y,.018) for x,y in rr(W-.03,D-.03,.03,3)],.018,'Steel',n=8,closed=True)
    for k in range(4):
        x=-.87+k*.58; box((x,.16,.33),(.56,.03,.50),'Grey',bevel=.004,rot=(.72,0,0)); 
        for i in range(11): q=(i-5)*.042; box((x,.16-.0+q*math.sin(-.72)*-1*0+(-.0145)*math.cos(.72)-q*math.sin(.72),.33+q*math.cos(.72)-.0145*math.sin(.72)),(.52,.012,.018),'Steel',bevel=.002,rot=(.72+.5,0,0))
        [box((x+q*.14,-.055+.0,.165),(.06,.015,.012),'Steel',bevel=.003) for q in (-1,1)]
    box((0,.36,.12),(W-.06,.32,.012),'Steel',bevel=.002); box((0,-.05,.125),(W-.05,.05,.03),'Steel',bevel=.004)
    for x in (-.70,.70): box((x,-.32,.36),(.62,.16,.05),'Steel',bevel=.006); box((x,-.32,.327),(.58,.125,.022),'Lamp',(.80,.82,.74),.008)
    box((0,-.30,.40),(W-.03,.40,.010),'Steel',bevel=.002)
    for x in (-1.0,-.35,.35,1.0): lathe([(0,0),(.012,0),(.014,.006),(.012,.05),(.006,.055),(.006,.13),(0,.13)],(x,-.12,.145),'Z',12,'Brass')
    rod((-1.12,-.12,.275),(1.12,-.12,.275),.010,'Steel',n=10)
    screws([(x,-D/2,.38) for x in [-1.14+k*.38 for k in range(7)]],.006,'Y','Plated'); finish(name)
def steeltable(name):
    fresh(53); W,D,H=1.60,.72,.90; pot([(H-.045,W-.012,D-.012,.012),(H-.040,W,D,.015),(H-.006,W,D,.015),(H,W-.012,D-.012,.012)],'Steel',k=4); box((0,0,H-.055),(W-.10,D-.10,.02),'Steel',bevel=.003)
    for x in (-.735,.735):
        for y in (-.30,.30): rod((x,y,.10),(x,y,H-.05),.020,'Steel',n=16); lathe([(0,0),(.022,0),(.024,.006),(.014,.018),(.012,.06),(.021,.065),(.021,.10),(0,.10)],(x,y,0),'Z',16,'Plated'); lathe([(.0205,.22),(.028,.225),(.028,.255),(.0205,.26),(.0205,.22)],(x,y,0),'Z',16,'Steel')
    pot([(.222,W-.10,D-.09,.012),(.226,W-.09,D-.08,.012),(.254,W-.09,D-.08,.012),(.258,W-.10,D-.09,.012)],'Steel',k=3); rod((-.735,.30,.70),(.735,.30,.70),.010,'Steel')
    finish(name)
def sink(name):
    fresh(54); W,D=1.60,.70; T=.88; y=-D/2
    # two bowls let into the top, a drainer on the right, a splash back
    t=box((0,0,T-.02),(W,D,.040),'Steel',bevel=.006); X=((-.52,.44),(-.03,.44))
    cut(t,[box((x,-.03,T),(w,.46,.3),'Steel',bevel=0) for x,w in X]); 
    for x,w in X:
        L=[(T-.004,w-.002,.458,.02),(T-.02,w-.006,.454,.04),(T-.28,w-.03,.43,.05),(T-.31,w-.08,.38,.05),(T-.316,w-.20,.26,.05),(T-.322,w-.20,.26,.05),(T-.316,w-.07,.39,.05),(T-.28,w-.01,.45,.05),(T-.03,w+.012,.472,.04)]
        pot([(a,b,c,d,x,-.03) for a,b,c,d in L],'Steel',k=6,smooth=50,loop=True); lathe([(.045,.0),(.045,.003),(.036,.004),(.032,-.002),(0,-.002)],(x,-.03,T-.317),'Z',24,'Plated'); lathe([(0,0),(.030,0),(.030,-.05),(.022,-.055),(.022,-.14),(0,-.14)],(x,-.03,T-.32),'Z',16,'Grey')
    for k in range(9): box((.29+k*.055,-.03,T+.0015),(.014,.44,.005),'Steel',bevel=.002)
    box((0,D/2-.012,T+.115),(W,.024,.26),'Steel',bevel=.004); box((0,y+.012,T-.05),(W,.018,.075),'Steel',bevel=.004)
    for x in (-.74,.74):
        for yy in (-.29,.29): rod((x,yy,.08),(x,yy,T-.03),.020,'Steel',n=14); lathe([(0,0),(.022,0),(.022,.006),(.013,.016),(.013,.05),(.021,.055),(.021,.085),(0,.085)],(x,yy,0),'Z',14,'Plated')
    box((0,.0,.20),(W-.10,D-.10,.030),'Steel',bevel=.004); [rod((x,-.29,.20),(x,.29,.20),.012,'Steel') for x in (-.74,.74)]
    # wall mixer and the pre-rinse spray on its spring
    x0=-.275; yb=D/2-.024
    for s in (-1,1): lathe([(.030,0),(.030,-.006),(.018,-.010),(.018,-.06),(0,-.06)],(x0+s*.075,yb,T+.09),'Y',18,'Plated'); lathe([(0,0),(.012,0),(.012,.02),(.030,.024),(.030,.036),(0,.038)],(x0+s*.075,yb-.045,T+.105),'Z',5,'Plated')
    rod((x0-.075,yb-.045,T+.09),(x0+.075,yb-.045,T+.09),.016,'Plated',n=14); tube(soft([(x0,yb-.045,T+.09),(x0,yb-.12,T+.13),(x0,yb-.24,T+.125),(x0,yb-.265,T+.085)],4),.011,'Plated',n=10)
    # soap bottle, a scourer, pipework
    tube(soft([(-.52,-.03,T-.45),(-.52,-.03,T-.50),(-.30,.05,T-.52),(-.03,-.03,T-.50),(-.03,-.03,T-.45)],5),.021,'Grey',n=10); tube(soft([(-.28,.05,T-.52),(-.28,.10,.36),(-.28,.29,.33),(-.28,.33,.33)],4),.021,'Grey',n=10); box((.14,.24,T+.012),(.09,.06,.024),'Runner',bevel=.005); finish(name)
def fridge(name):
    fresh(55); W,D,H=1.40,.80,2.05; y=-D/2+.03; feet((-.60,.60),(-.30,.30),.14,.026)
    box((0,.03,1.005),(W,D-.06,1.73),'Steel',bevel=.004); box((0,.03,1.955),(W,D-.06,.185),'Steel',bevel=.004)
    for s in (-1,1):
        x=s*.347; box((x,y-.004,.995),(.682,.012,1.66),'Rubber',bevel=.003); pot([(-.028,.672,1.645,.018),(-.024,.680,1.653,.020),(.020,.680,1.653,.020),(.026,.668,1.641,.018)],'Steel',k=4)
        o=[q for q in bpy.context.scene.objects if q.name.startswith('loft')][-1]; move([o],Matrix.Translation((x,y-.036,.995))@Matrix.Rotation(pi/2,4,'X'))
        rod((x-s*.27,y-.095,.80),(x-s*.27,y-.095,1.25),.013,'Steel',n=14); [box((x-s*.27,y-.075,z),(.022,.05,.03),'Steel',bevel=.004) for z in (.84,1.21)]; [box((s*(W/2-.025),y-.045,z),(.05,.05,.026),'Plated',bevel=.004) for z in (.185,1.805)]; lathe([(.010,0),(.010,-.003),(.004,-.004),(0,-.004)],(x-s*.27,y-.061,1.33),'Y',12,'Brass')
    box((0,y-.022,1.955),(W,.045,.175),'Steel',bevel=.006); box((.0,y-.046,1.96),(.20,.004,.06),'Black',bevel=.001); box((-.03,y-.0485,1.965),(.07,.002,.026),'Lamp',(.45,.05,.02),0); [lamp(.055+k*.02,y-.048,1.965,(GREENL,AMBER)[k]) for k in range(2)]
    for k in range(7): box((.48,y-.046,1.90+k*.017),(.30,.006,.009),'Black',bevel=.002); box((-.48,y-.046,1.90+k*.017),(.30,.006,.009),'Black',bevel=.002)
    finish(name)
def tray(x,y,z,w,d,mat='Steel'): return pot([(z,w-.02,d-.02,.03,x,y),(z+.004,w-.012,d-.012,.03,x,y),(z+.016,w,d,.034,x,y),(z+.018,w-.003,d-.003,.034,x,y),(z+.0065,w-.018,d-.018,.03,x,y)],mat,k=4)
def trolley(name):
    """a rack of trays on castors; some still carry covered plates"""
    fresh(56); W,D,H=.60,.80,1.65; r=random.Random(5)
    for x in (-.27,.27):
        for y in (-.36,.36): box((x,y,.88),(.028,.028,1.50),'Steel',bevel=.004); castor((x*.86,y*.92,.135),.055,'Grey',.028,r.uniform(0,6),'Plated')
        for k in range(11): z=.22+k*.13; box((x*.955,0,z),(.030,.71,.003),'Steel',bevel=.0005); box((x*.995,0,z+.012),(.003,.71,.026),'Steel',bevel=.0005)
    for z in (.145,1.635): box((0,-.36,z),(.56,.028,.028),'Steel',bevel=.004); box((0,.36,z),(.56,.028,.028),'Steel',bevel=.004); [box((x,0,z),(.028,.72,.028),'Steel',bevel=.004) for x in (-.27,.27)]
    box((0,0,1.6485),(.58,.76,.003),'Steel',bevel=.001)
    def cloche(x,y,z,q=.115): lathe([(q,z),(q+.004,z+.002),(q+.002,z+.008),(q*.94,z+.03),(q*.72,z+.062),(q*.35,z+.078),(.014,z+.081),(.010,z+.086),(.014,z+.096),(0,z+.099)],(x,y,0),'Z',30,'Plated'); lathe([(0,z-.004),(q*.7,z-.004),(q*1.12,z+.006),(q*1.12,z+.008),(0,z+.004)],(x,y,0),'Z',30,'Porcelain')
    for k in (0,1,3,4,6,7,9,10):
        z=.2225+k*.13; dy=r.uniform(-.03,.03); tray(0,dy,z,.515,.66,'Steel' if k%3 else 'Grey'); zz=z+.0075
        if k%3==1: cloche(-.09,dy+.16,zz+.004); cloche(.10,dy-.15,zz+.004)
        elif k%3==0: cloche(.0,dy+.10,zz+.004); lathe([(0,0),(.028,0),(.034,.055),(.036,.09),(.034,.09),(.031,.055),(.026,.005),(0,.005)],(-.15,dy-.18,zz),'Z',20,'Glass',(.5,.55,.55)); lathe([(0,0),(.05,0),(.085,.016),(.083,.018),(.05,.004),(0,.004)],(.12,dy-.20,zz),'Z',26,'Porcelain'); sheet([[(-.02+.14*i/6,dy-.27+.10*j/5,zz+.010+.006*noise.noise(Vector((i*.6,j*.7,k)))) for i in range(7)] for j in range(6)],'Linen',.005)['soft']=1
    finish(name)
def drum(name,W,D,H,kind):
    fresh(57 if kind=='washer' else 58); y=-D/2+.06; zc,R=(.88,.36) if kind=='washer' else (1.02,.40)
    box((0,.03,.05),(W-.06,D-.10,.10),'Black',bevel=.006); b=box((0,.03,H/2+.045),(W,D-.06,H-.09),'Enamel' if kind=='washer' else 'Steel',bevel=.018,seg=3)
    cut(b,[lathe([(0,-.45),(R*.80,-.45),(R*.80,.45),(0,.45)],(0,y,zc),'Y',48,'Enamel')])
    # the drum: perforated steel shows as rows of dimples and three lifters
    lathe([(R*.86,.0),(R*.86,.42),(R*.8,.45),(0,.46),(0,.47),(R*.9,.47),(R*.9,.0),(R*.86,.0)],(0,y+.02,zc),'Y',48,'Plated')
    for k in range(3): a=k*2*pi/3+.4; box((math.cos(a)*R*.80,y+.22,zc+math.sin(a)*R*.80),(.09,.36,.07),'Plated',bevel=.02,rot=(0,-a,0),seg=3)
    for ring in range(5):
        for k in range(24): a=k*pi/12+ring*.13; lathe([(.006,0),(.004,-.002),(0,-.002)],(math.cos(a)*R*.855,y+.07+ring*.075,zc+math.sin(a)*R*.855),'Y',6,'Black')
    # door ring, gasket, bowl of glass, hinge and latch
    lathe([(R*.80,.03),(R*.80,-.012),(R*.86,-.03),(R*.88,-.012),(R*.88,.03),(R*.80,.03)],(0,y,zc),'Y',48,'Rubber'); lathe([(R*.70,-.022),(R*.70,-.050),(R*.76,-.060),(R*.98,-.054),(R*1.03,-.040),(R*1.03,-.006),(R*.90,-.006),(R*.86,-.022),(R*.70,-.022)],(0,y,zc),'Y',56,'Plated'); lathe([(R*.71,-.030),(R*.71,-.040),(R*.5,-.052),(0,-.058),(0,-.050),(R*.5,-.044),(R*.71,-.030)],(0,y,zc),'Y',40,'Glass',(.10,.12,.12))
    for s in (-1,1): box((-R*1.06,y-.018,zc+s*.085),(.09,.036,.05),'Plated',bevel=.006); rod((-R*1.13,y-.034,zc-.14),(-R*1.13,y-.034,zc+.14),.012,'Plated',n=12)
    box((R*1.06,y-.036,zc),(.10,.040,.075),'Plated',bevel=.008); tube([(R*1.02,y-.075,zc+.05),(R*1.08,y-.080,zc),(R*1.02,y-.075,zc-.09)],.012,'Black',n=10,flat=1.4)
    zp=H-.17; box((0,y-.006,zp),(W-.05,.024,.20),'Black' if kind=='washer' else 'Grey',bevel=.005); box((W*.20,y-.020,zp+.01),(.22,.004,.11),'Grey',bevel=.001); box((W*.20,y-.0225,zp+.030),(.15,.002,.045),'Lamp',(.03,.13,.05),0); 
    for k in range(5): box((W*.20-.07+k*.035,y-.024,zp-.027),(.022,.006,.014),'Enamel',bevel=.002)
    for k in range(3): dial(-W*.36+k*.115,y-.018,zp,.026); lamp(-W*.36+k*.115,y-.018,zp+.062,(GREENL,AMBER,RED)[k])
    lathe([(.030,0),(.030,-.008),(.024,-.010),(.024,-.022),(.028,-.026),(.024,-.036),(0,-.038)],(W*.40,y-.018,zp),'Y',22,'Paint',(.55,.02,.015))
    box((0,y-.004,.27),(W-.10,.012,.26),'Enamel' if kind=='washer' else 'Steel',bevel=.004); screws([(s*(W/2-.08),y-.010,z) for s in (-1,1) for z in (.17,.37)],.006,'Y','Plated')
    yb=D/2
    if kind=='washer':
        box((-W*.30,y+.10,H-.035-.0),(.30,.22,.012),'Grey',bevel=.004); [tube(soft([(x,yb-.09,.55),(x,yb-.03,.60),(x,yb-.02,.9),(x,yb-.02,H-.1)],4),.016,'Black' if x>0 else 'Rubber',n=10) for x in (-.28,-.20)]; lathe([(.05,0),(.05,.05),(0,.05)],(.25,yb-.04,.25),'Y',20,'Grey')
        for x in (-W/2+.05,W/2-.05): [lathe([(0,0),(.012,0),(.012,.02),(0,.022)],(x,yy,.100),'Z',6,'Plated') for yy in (-D/2+.10,D/2-.05)]
    else:
        lathe([(.10,0),(.10,.055),(.106,.058),(.106,.066),(0,.066)],(0,yb-.066,H-.35),'Y',28,'Plated'); box((0,y-.008,.27),(W-.22,.010,.18),'Grey',bevel=.003); [box((0,y-.014,.20+k*.02),(W-.26,.008,.010),'Black',bevel=.002,rot=(.4,0,0)) for k in range(8)]
    finish(name)
def heap(w,d,z,h,seed,mat='Linen',n=30):
    """crumpled sheets piled in a bin: a mound folded in on itself"""
    G=[]
    for j in range(n+1):
        R=[]
        for i in range(n+1):
            u,v=i/n*2-1,j/n*2-1; e=(1-u**6)*(1-v**6); q=Vector((u*2.2+seed,v*2.2,seed*.7)); f=noise.noise(q); a=abs(noise.noise(q*2.1+Vector((f*1.6,0,3)))); b=abs(noise.noise(q*4.3+Vector((a*2,f,9)))); R.append((u*w/2+.03*noise.noise(q*3),v*d/2+.03*noise.noise(q*3+Vector((5,5,5))),z+h*e*(.55+.5*f+.45*(1-a*2.6)*.6-.22*b)))
        G.append(R)
    o=sheet(G,mat,.006,side=-1); o['soft']=1; return o
def linencart(name):
    fresh(59); W,D,H=1.02,.66,1.12; r=random.Random(3)
    tube([(x,y,.17) for x,y in rr(W-.03,D-.03,.05,4)],.013,'Plated',n=10,closed=True); tube([(x,y,H-.02) for x,y in rr(W-.03,D-.03,.05,4)],.013,'Plated',n=10,closed=True)
    for x in (-W/2+.03,W/2-.03):
        for y in (-D/2+.03,D/2-.03): rod((x,y,.12),(x,y,H-.02),.013,'Plated',n=10); castor((x*.93,y*.90,.14),.055,'Grey',.028,r.uniform(0,6))
    [rod((x,-D/2+.02,.17),(x,D/2-.02,.17),.011,'Plated') for x in (-.25,0,.25)]
    # the canvas bag laced over the top rail
    S=[]; n=26
    for j in range(15):
        v=j/14; z=H-.005-v*(H-.24); w,d=(W-.045)*(1-.05*v),(D-.045)*(1-.07*v); P=rr(w,d,.07,7); S.append([(x*(1+.012*math.sin(v*pi)+.010*noise.noise(Vector((x*4,y*4,z*3)))),y*(1+.03*math.sin(v*pi)+.016*noise.noise(Vector((x*5,y*4,z*3+4)))),z) for x,y in P])
    inner=[[(x*.985,y*.98,z+.004) for x,y,z in s] for s in S[::-1]]; top=[[(x*1.02,y*1.03,z-.05) for x,y,z in S[0]],[(x*1.03,y*1.045,z-.02) for x,y,z in S[0]],[(x*1.015,y*1.022,z+.012) for x,y,z in S[0]]]
    loft([[(x*1.012,y*1.02,z-.052) for x,y,z in S[0]]]+top[0:0]+S[2:]+inner[:-1]+[[(x*.99,y*.985,z+.010) for x,y,z in S[0]]]+top[::-1],'Canvas',smooth=60,loop=True)['soft']=1
    heap(W-.10,D-.10,H-.24,.27,2.3); G=[[(-.30+.34*i/14+.02*noise.noise(Vector((i*.3,j*.3,2))),-D/2-.028-.012*abs(noise.noise(Vector((i*.45,j*.12,1))))+(.0 if j>2 else (.075,.070,.045)[j]),(H+.012-(j-3)*.045 if j>2 else (H-.13,H-.04,H+.012)[j])) for i in range(15)] for j in range(13)]; sheet(G,'Linen',.007)['soft']=1; finish(name)
def bottle(x,y,z,r,h,mat,cap,label=True):
    lathe([(0,0),(r*.94,0),(r,r*.12),(r,h*.62),(r*.92,h*.70),(r*.42,h*.80),(r*.36,h*.84),(0,h*.84)],(x,y,z),'Z',18,mat[0],mat[1]); lathe([(0,h*.83),(r*.46,h*.83),(r*.46,h*.97),(r*.38,h),(0,h)],(x,y,z),'Z',14,cap[0],cap[1])
    if label: lathe([(r*.9,h*.16),(r*1.015,h*.16),(r*1.015,h*.54),(r*.9,h*.54),(r*.9,h*.16)],(x,y,z),'Z',18,'Linen')
def sprayer(x,y,z,c,yaw=0.):
    q=[lathe([(0,0),(.038,0),(.041,.006),(.041,.11),(.030,.15),(.014,.175),(.014,.19),(0,.19)],(0,0,0),'Z',18,'Paint',c),lathe([(.036,.03),(.0418,.03),(.0418,.10),(.036,.10),(.036,.03)],(0,0,0),'Z',18,'Linen'),lathe([(0,.188),(.017,.188),(.017,.208),(0,.208)],(0,0,0),'Z',14,'Black'),box((0,-.012,.225),(.022,.075,.034),'Black',bevel=.006),box((0,-.038,.205),(.012,.010,.045),'Black',bevel=.003,rot=(.35,0,0)),lathe([(.007,0),(.007,-.014),(0,-.014)],(0,-.049,.232),'Y',10,'Black')]; move(q,Matrix.Translation((x,y,z))@Matrix.Rotation(yaw,4,'Z'))
def fold(x,y,z,w,d,h,mat,seed=0):
    """a folded towel or sheet: rounded front fold, layers showing at the side"""
    P=[]; n=10
    for i in range(n+1): a=-pi/2-i*pi/n; P.append((d/2*0-d/2+h/2+h/2*math.cos(a),h/2+h/2*math.sin(a)))
    prof=[(d/2,0)]+P+[(d/2,h)]; k=max(2,int(h/.012)); prof+=[(d/2-.004*(j%2),h-h*j/(2*k)) for j in range(1,2*k)]
    S=[[(x+s,y+a,z+b*(1+.02*math.sin(s*40+seed))) for a,b in prof] for s in (-w/2,-w/2+.004,w/2-.004,w/2)]; o=loft(S,mat,smooth=50); o['soft']=1; return o
def maidcart(name):
    """two shelves of clean linen under a tray of soaps and sprays, a waste sack at one end and a laundry sack at the other"""
    fresh(60); W,D,H=1.38,.60,1.28; r=random.Random(11); w=.86
    for z in (.20,.56,.90): box((0,0,z),(w,.50,.022),'Grey',bevel=.004)
    for s in (-1,1): box((s*(w/2-.010),0,.60),(.020,.52,.86),'Grey',bevel=.006); [box((s*(w/2-.010),q*.265,.60),(.034,.030,.90),'Plated',bevel=.008) for q in (-1,1)]
    box((0,.255,.60),(w-.02,.012,.82),'Grey',bevel=.003); pot([(1.0,w-.02,.52,.03),(1.005,w,.54,.035),(1.085,w,.54,.035),(1.085,w-.02,.52,.03),(1.02,w-.025,.515,.03)],'Grey',k=4); [castor((s*(w/2-.05),q*.20,.190),.085 if s<0 else .062,'Grey',.034,.3*q if s>0 else 0.) for s in (-1,1) for q in (-1,1)]
    [box((x,0,1.055),(.008,.51,.055),'Grey',bevel=.002) for x in (-.12,.17)]
    # stacks of towels and sheets
    for x,z0,ws,ds,mat,n in ((-.27,.212,.27,.38,'Linen',7),(.02,.212,.27,.38,'Linen',5),(.29,.212,.22,.36,'Terry',5),(-.27,.572,.28,.38,'Terry',6),(.02,.572,.26,.34,'Terry',7),(.29,.572,.20,.24,'Terry',4)):
        z=z0
        for k in range(n): h=(.034 if mat=='Linen' else .040)*(1 if ws>.21 else .8)+r.uniform(-.003,.003); fold(x+r.uniform(-.006,.006),r.uniform(-.012,.012)-.03,z,ws+r.uniform(-.006,.006),ds,h,mat,k); z+=h*.985
    # tray: soaps, sprays, rolls of paper
    for k,c in enumerate(((.10,.28,.52),(.55,.30,.05),(.10,.40,.22),(.12,.30,.55))): sprayer(-.36+.085*(k%2)+.02*k,-.15+.10*(k//2)+.12*(k%2),1.022,c,r.uniform(-1,1))
    for k in range(4): bottle(-.18,-.16+k*.085,1.022,.032,.19,(('Enamel',(1,1,1)),('Paint',(.45,.44,.10)),('Enamel',(1,1,1)),('Paint',(.10,.24,.36)))[k],('Black',(1,1,1)))
    for k in range(3):
        for j in range(3): lathe([(.020,0),(.054,0),(.056,.003),(.056,.097),(.054,.10),(.020,.10),(.018,.05),(.020,0)],(-.055+.0+.115*(k%2),-.185+j*.125,1.022+.101*(k//2)),'Z',22,'Terry') if not(k==2 and j==2) else None
    for i in range(4):
        for j in range(6): box((.215+i*.05,-.20+j*.055,1.032+.012*((i+j)%2)),(.040,.044,.018),('Linen','Shade','Taupe')[(i*2+j)%3],bevel=.006,rot=(0,0,r.uniform(-.2,.2)))
    # end frames and sacks
    for s,mat in ((-1,'Black'),(1,'Canvas')):
        x0,x1=s*(w/2),s*(W/2-.012); tube(soft([(x0,-.24,1.04),(x1-s*.05,-.24,1.04),(x1,-.19,1.04),(x1,0,1.04),(x1,.19,1.04),(x1-s*.05,.24,1.04),(x0,.24,1.04)],4),.0105,'Plated',n=10); xm=(x0+x1)/2+s*.0; S=[]; bw=abs(x1-x0)-.03
        for j in range(16):
            v=j/15; z=1.052-v*.80; g=1-.10*v+.10*math.sin(v*pi); e=.55 if j==15 else .85 if j==14 else 1; S.append([(xm+px*g*e*(1+.07*noise.noise(Vector((px*9,py*7,z*5+s*3)))),py*g*e*(1+.05*noise.noise(Vector((py*8,px*9,z*5+s)))),z) for px,py in rr(bw,.44,.08,7)])
        loft([[(a*1.0+(a-xm)*.05,b*1.05,c-.10) for a,b,c in S[0]],[(a+(a-xm)*.07,b*1.06,c-.02) for a,b,c in S[0]],[(a+(a-xm)*.03,b*1.03,c+.006) for a,b,c in S[0]],S[0]]+S[1:],mat,smooth=60)['soft']=1
        if s>0: heap(bw-.02,.40,1.0,.13,7.7,n=20)
    tube(soft([(w/2,-.22,1.10),(w/2+.02,-.22,1.20),(w/2+.02,-.18,1.255),(w/2+.02,0,1.262),(w/2+.02,.18,1.255),(w/2+.02,.22,1.20),(w/2,.22,1.10)],4),.0125,'Plated',n=10); rod((-.41,.235,1.0),(-.41,.235,1.27),.012,'Oak'); finish(name)

def treadmill(name):
    fresh(61); W,D=.86,1.90
    box((0,.01,.135),(.62,1.80,.055),'Black',bevel=.012,seg=3); box((0,.01,.166),(.50,1.78,.012),'Rubber',bevel=.004)
    for s in (-1,1): box((s*.345,.01,.150),(.13,1.86,.060),'Grey',bevel=.012,seg=3); box((s*.345,.01,.1815),(.085,1.68,.004),'Rubber',bevel=.001); [box((s*.345,-.80+k*.05,.184),(.075,.012,.003),'Black',bevel=.0008) for k in range(33)]
    for y in (-.89,.905): rod((-.27,y,.140),(.27,y,.140),.031,'Plated',n=18); [box((s*.33,y,.140),(.12,.09,.08),'Black',bevel=.016,seg=3) for s in (-1,1)]
    # the user faces +Y, so the motor hood and the console are at the back
    pot([(.045,.74,.36,.06,0,.745),(.06,.77,.38,.07,0,.745),(.17,.77,.38,.08,0,.745),(.235,.70,.30,.09,0,.765),(.262,.56,.20,.08,0,.775),(.268,.40,.10,.05,0,.78)],'Black',k=6,smooth=60)
    for s in (-1,1):
        x=s*.375; loft([[(x+a,y+b,z) for a,b in rr(w,d,.02,4)] for y,z,w,d in ((.80,.05,.05,.12),(.80,.16,.05,.12),(.745,.60,.044,.10),(.69,1.02,.044,.095),(.66,1.12,.044,.10))],'Grey',smooth=50); box((x,.80,.022),(.08,.20,.044),'Black',bevel=.01)
        tube(soft([(x,.66,1.10),(x,.58,1.065),(x,.38,1.03),(x,.10,1.015),(x,.02,.99)],5),.020,'Rubber',n=14)
    S=None
    slab(rr(.80,.20,.05,6),0,.055,'Black',bevel=.016,rot=(.62,0,0),c=(0,.66,1.115),seg=3); rod((-.36,.55,1.06),(.36,.55,1.06),.017,'Plated',n=12); box((0,.553,1.075),(.10,.045,.05),'Black',bevel=.012,seg=3); lathe([(.018,0),(.016,-.012),(0,-.014)],(0,.532,1.082),'Y',16,'Paint',(.6,.02,.015))
    M=turn((0,.735,1.275),(-.30,0,0)); q=[box((0,0,0),(.60,.055,.32),'Black',bevel=.024,seg=4),box((0,-.029,.055),(.40,.004,.16),'Glass',(.012,.016,.018),.001),box((0,-.029,-.075),(.46,.004,.07),'Grey',bevel=.001)]+[box((-.19+k*.054,-.0325,-.075),(.036,.005,.022),'Enamel' if k%7 else 'Lamp',(1,1,1) if k%7 else (.05,.45,.10),.002) for k in range(8)]+[lathe([(.040,0),(.044,-.004),(.044,-.03),(.040,-.034),(.036,-.030),(.036,-.006),(0,-.006)],(s*.255,-.026,-.075),'Y',22,'Black') for s in (-1,1)]
    move(q,M); [tube([(s*.375,.66,1.10),(s*.31,.72,1.20)],.022,'Grey',n=10) for s in (-1,1)]; None
    [lathe([(0,0),(.03,0),(.03,.02),(.018,.03),(.018,.06),(0,.06)],(s*.33,-.84,.05),'Z',14,'Rubber') for s in (-1,1)]; [lathe([(0,0),(.034,0),(.034,.055),(0,.055)],(s*.33,-.84,0),'Z',14,'Rubber') for s in (-1,1)]; finish(name)
def bike(name):
    """an upright exercise bike; the rider faces -Y"""
    fresh(62)
    for y,w in ((-.52,.40),(.52,.46)): tube([(-w/2,y,.045),(w/2,y,.045)],.030,'Grey',n=14); [lathe([(0,0),(.034,.004),(.040,.018),(.040,.055),(0,.058)],(s*w/2,y,.045),'X',18,'Rubber') if s>0 else lathe([(0,0),(.034,-.004),(.040,-.018),(.040,-.055),(0,-.058)],(s*w/2,y,.045),'X',18,'Rubber') for s in (-1,1)]
    tube([(0,.52,.06),(0,.20,.14),(0,-.10,.20)],.032,'Grey',n=12,flat=.8); tube([(0,-.52,.05),(0,-.30,.22)],.032,'Grey',n=12)
    # housing over the flywheel
    P=outline([(-.40,.16),(-.42,.34),(-.33,.52),(-.14,.60),(.04,.56),(.16,.44),(.20,.28),(.10,.17),(-.12,.13),(-.30,.12)]); slab(P,-.062,.124,'Black',bevel=.028,seg=4,rot=(pi/2,0,pi/2)); 
    for s in (-1,1): lathe([(.17,0),(.17,s*.006),(.155,s*.010),(.06,s*.012),(.055,s*.020),(0,s*.020)],(s*.062,-.20,.36),'X',36,'Grey'); 
    # cranks, pedals
    for s,a in ((1,.6),(-1,.6+pi)):
        c=Vector((s*.095,.02,.30)); e=c+Vector((0,math.cos(a)*.165,math.sin(a)*.165)); rod((s*.05,.02,.30),c+Vector((s*.012,0,0)),.018,'Plated'); tube([c,e],.011,'Plated',n=8,flat=1.5); rod(e,e+Vector((s*.10,0,0)),.007,'Plated'); box(e+Vector((s*.066,0,0)),(.095,.085,.024),'Rubber',bevel=.006); tube(soft([e+Vector((s*.03,-.03,.008)),e+Vector((s*.035,-.035,.05)),e+Vector((s*.066,-.035,.066)),e+Vector((s*.10,-.035,.05)),e+Vector((s*.105,-.03,.008))],4),.005,'Rubber',n=6,flat=2.)
    # seat post and saddle
    tube([(0,.13,.42),(0,.265,.74)],.027,'Grey',n=14); tube([(0,.24,.68),(0,.315,.86)],.020,'Plated',n=14); lathe([(.0,-.03),(.018,-.03),(.024,-.02),(.024,0),(.010,.004),(.008,.03),(0,.03)][::1],(.05,.235,.665),'X',12,'Black')
    S=[]
    for k in range(13):
        t=k/12; y=.12+.33*t; w=.030+.105*max(0,(t-.18)/.82)**1.25*(1 if t<.93 else .86); h=.050*(1 if 0<k<12 else .5)*(.8+.4*t); z=.895+.014*t*t; S.append([(w*c,y,z+(h*.55 if s_>0 else h*.7)*s_) for c,s_ in [(math.copysign(abs(math.cos(a))**.8,math.cos(a)),math.sin(a)) for a in [i*2*pi/18 for i in range(18)]]])
    loft(S,'Leather',smooth=70)['soft']=1
    # column, bars, console
    tube([(0,-.22,.50),(0,-.315,.86),(0,-.355,1.03)],.030,'Grey',n=14)
    for s in (-1,1): tube(soft([(0,-.35,1.02),(s*.10,-.36,1.03),(s*.215,-.33,1.05),(s*.235,-.20,1.07),(s*.225,-.06,1.09)],5),.014,'Plated',n=10); tube([(s*.2345,-.215,1.068),(s*.225,-.055,1.0905)],.0195,'Rubber',n=12); tube(soft([(s*.215,-.33,1.05),(s*.21,-.42,1.10),(s*.17,-.48,1.18),(s*.10,-.49,1.215)],5),.013,'Rubber',n=10)
    M=turn((0,-.375,1.185),(.42,0,0)); move([box((0,0,0),(.26,.05,.21),'Black',bevel=.018,seg=4),box((0,.027,.03),(.18,.003,.09),'Glass',(.012,.016,.018),.001)]+[box((-.07+k*.035,.028,-.055),(.024,.005,.016),'Enamel',bevel=.002) for k in range(5)],M); tube([(0,-.355,1.02),(0,-.37,1.12)],.024,'Black',n=10)
    [tube(soft([(s*.06,-.40,1.08),(s*.06,-.42,1.0),(s*.055,-.40,.95)],3),.004,'Plated',n=6) for s in ()]; finish(name)
from lobby import outline
def dumbbell(c,yaw,r,L,tint='Rubber'):
    q=[rod((-L/2,0,0),(L/2,0,0),.0145,'Plated',n=12)]
    for s in (-1,1): x=s*(L/2-.02); q.append(lathe([(0,-.042),(r*.86,-.042),(r,-.030),(r,.030),(r*.86,.042),(r*.6,.042),(r*.55,.036),(0,.036)] if s>0 else [(0,.042),(r*.86,.042),(r,.030),(r,-.030),(r*.86,-.042),(r*.6,-.042),(r*.55,-.036),(0,-.036)],(x,0,0),'X',12,tint)); q.append(lathe([(0,s*.034),(r*.45,s*.034),(r*.45,s*.039),(0,s*.039)],(x,0,0),'X',14,'Plated'))
    return move(q,Matrix.Translation(c)@Matrix.Rotation(yaw,4,'Z'))
def weights(name):
    fresh(63); W,D,H=2.04,.62,.96; ran=random.Random(2)
    for s in (-1,1):
        x=s*(W/2-.12); tube([(x,-.29,.035),(x,.29,.035)],.034,'Grey',n=4); tube([(x,.20,.05),(x,.13,.55),(x,.09,.94)],.034,'Grey',n=4); [box((x,q*.27,.012),(.09,.08,.024),'Rubber',bevel=.005) for q in (-1,1)]
    for k,(z,y) in enumerate(((.30,-.10),(.60,-.03),(.89,.03))):
        for q in (-1,1): box((0,y+q*.075,z-.03+q*.026),(W-.03,.045,.045),'Grey',bevel=.004,rot=(.33,0,0))
        for s in (-1,1): box((s*(W/2-.12),y+.03,z-.045),(.05,.26,.04),'Grey',bevel=.004,rot=(.33,0,0))
        r=(.082,.068,.054)[k]; n=(8,9,11)[k]
        for i in range(n):
            if (k,i) in ((2,3),(1,6),(2,8)): continue
            x=-W/2+.115+(W-.23)*i/(n-1); rr_=r-.0015*i; dumbbell((x,y+ran.uniform(-.008,.008),z+.030+rr_*.55),pi/2+ran.uniform(-.06,.06),rr_,.30-.03*k)
    finish(name)
def lounger(name):
    """a teak-coloured frame with a laced cushion, back raised; the head end is at +Y"""
    fresh(64); W,D=.66,1.94; m='Oak'
    for s in (-1,1): box((s*(W/2-.022),-.0,.30),(.044,D-.02,.065),m,bevel=.007); [box((s*(W/2-.026),y,.15),(.052,.060,.30),m,bevel=.006) for y in (-.80,.62)]; None
    for y in (-.945,.945): box((0,y,.30),(W-.01,.036,.065),m,bevel=.006)
    [box((0,-.90+k*.075,.325),(W-.095,.055,.018),m,bevel=.004) for k in range(15)]
    [lathe([(0,-.018),(.085,-.018),(.092,-.010),(.092,.010),(.085,.018),(0,.018)],(s*.245,.80,.093),'X',24,'Rubber') for s in (-1,1)]; rod((-.25,.80,.093),(.25,.80,.093),.010,'Plated'); [box((s*.20,.80,.20),(.03,.05,.24),m,bevel=.004) for s in (-1,1)]
    y0=.235; a=.47; d=Vector((0,math.cos(a),math.sin(a))); nrm=Vector((0,-math.sin(a),math.cos(a))); B=Vector((0,y0,.338))
    for s in (-1,1): c=B+d*.36+Vector((s*(W/2-.085),0,0)); box(c,(.034,.74,.045),m,bevel=.005,rot=(a,0,0)); tube([B+d*.42+Vector((s*(W/2-.12),0,-.01)),Vector((s*(W/2-.12),.80,.33))],.010,'Plated',n=8)
    [box(B+d*(.03+k*.075)+nrm*.024,(W-.13,.055,.016),m,bevel=.004,rot=(a,0,0)) for k in range(10)]
    cushion((0,-.375,.380),(W-.075,1.20,.075),'Canvas',.30,.004,corner=.12,seed=3); cushion(tuple(B+d*.385+nrm*.072),(W-.075,.74,.075),'Canvas',.30,.004,rot=(a,0,0),corner=.12,seed=5); [tube([(-(W-.08)/2,y,.4165),((W-.08)/2,y,.4165)],.0035,'Canvas',n=6) for y in (-.70,-.40,-.10)]
    # a towel left across the foot
    G=[[(-.40+.80*i/22,-.86+.30*j/8+.012*math.sin(i*.5),0) for i in range(23)] for j in range(9)]
    for j in range(9):
        for i in range(23): x,y,_=G[j][i]; e=abs(x)-.325; G[j][i]=((x if e<0 else math.copysign(.325+.012*(1-math.exp(-e*30)),x)),y,.432+.004*noise.noise(Vector((i*.5,j*.6,1))) if e<0 else .432-e*1.35)
    sheet(G,'Terry',.012,side=1)['soft']=1; finish(name)
def icemaker(name):
    """a dispenser over a storage bin, as they stand in hotel corridors"""
    fresh(65); W,D,H=.76,.78,1.90; y=-D/2+.02; feet((-.33,.33),(-.32,.32),.08,.02)
    b=box((0,.02,.60),(W,D-.05,1.04),'Steel',bevel=.006); u=box((0,.02,1.51),(W,D-.05,.77),'Steel',bevel=.006); cut(b,[box((0,y-.02,.90),(.44,.42,.36),'Black',bevel=0)])
    box((0,y+.17,.90),(.44,.01,.36),'Black',bevel=.001); box((0,y+.085,1.055),(.13,.15,.09),'Black',bevel=.02,seg=3); box((0,y+.055,.985),(.10,.012,.09),'Grey',bevel=.004,rot=(-.2,0,0)); [box((-.20+k*.0364,y+.085,.727),(.012,.17,.012),'Plated',bevel=.002) for k in range(12)]; frame(.50,.42,[(0,-.002),(0,.008),(.008,.012),(.022,.010),(.030,.004),(.030,-.002)],'Grey',(0,y+.005,.90))
    r=random.Random(4); [box((r.uniform(-.17,.17),y+r.uniform(.02,.14),.742),(.026,.026,.020),'Glass',(.72,.80,.84),.006,rot=(r.uniform(-.3,.3),r.uniform(-.3,.3),r.uniform(0,3))) for _ in range(14)]
    box((0,y-.002,1.51),(W-.03,.016,.70),'Enamel',bevel=.006); box((0,y-.011,1.62),(.60,.004,.36),'Lamp',(.16,.34,.50),.004); words('ICE',(0,y-.0145,1.655),.24,'Enamel',deep=.0012); [box((0,y-.0135,1.50+k*.013),(.56,.0012,.006),'Enamel',bevel=0) for k in range(3)]
    [box((0,y-.012,1.21+k*.022),(W-.12,.010,.012),'Grey',bevel=.002,rot=(.5,0,0)) for k in range(7)]; box((0,y-.002,.40),(W-.06,.014,.52),'Steel',bevel=.006); screws([(s*.32,y-.009,z) for s in (-1,1) for z in (.18,.62)],.006,'Y','Plated'); box((.28,y-.012,.52),(.05,.008,.016),'Black',bevel=.002)
    [tube(soft([(x,D/2-.02,1.3),(x,D/2+.0,1.25),(x,D/2-.004,.6),(x,D/2-.004,.2)],4),.008,'Plated',n=8) for x in (.20,.26)]; [box((0,.415-.012,1.50+k*.03),(.5,.006,.014),'Black',bevel=.001) for k in range(6)]; finish(name)

ALL=dict(h_range=range_,h_hood=hood,h_steeltable=steeltable,h_sink_steel=sink,h_fridge=fridge,h_trolley_food=trolley,h_washer=lambda n:drum(n,1.12,1.16,1.76,'washer'),h_dryer=lambda n:drum(n,1.00,1.22,2.05,'dryer'),h_linencart=linencart,h_maidcart=maidcart,h_treadmill=treadmill,h_bike=bike,h_weights=weights,h_lounger=lounger,h_ice=icemaker)
if __name__=='__main__': run(ALL)
