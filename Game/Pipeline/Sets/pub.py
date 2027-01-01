"""THE ROCKLEDGE PUB: counter, back bar, bottles, glasses, taps, furniture, television, signs. Original work, built from code.
blender -b --factory-startup -P pub.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from setkit import *
WARM=(.62,.44,.30); DEEP=(.36,.24,.17); GREEN=(.030,.070,.052); GILT=(.95,.70,.36); BRASS=(1,.80,.52); IRON=(1.5,1.5,1.5)
def here(): return [o for o in bpy.context.scene.objects if o.type=='MESH']
def since(n): return here()[n:]
def turned(x,y,z,L,r=.024,mat='Walnut',tint=DEEP): # a turned leg or baluster of length L that starts at z
    P=[(0,0),(.55,0),(.62,.03),(.62,.05),(.45,.08),(.72,.12),(.80,.16),(.60,.22),(.50,.30),(.62,.48),(.88,.66),(1,.76),(.92,.82),(.60,.86),(.60,.88),(.95,.90),(.95,1),(0,1)]
    return lathe([(a*r,b*L) for a,b in P],(x,y,z),'Z',16,mat,tint)
def panel(x,z,w,h,y,mat='Walnut',tint=WARM,deep=.014): # a raised panel looking to -Y in its moulding
    q=[frame(w,h,[(0,0),(0,.010),(.006,.016),(.014,.014),(.020,.006),(.026,0)],mat,(x,y,z),tint)]
    q.append(loft([[(p[0]+x,y-d,p[1]+z) for p in rr(w-.052-2*i,h-.052-2*i,.001,1)] for i,d in ((0,.001),(.022,deep),(.024,deep))],mat,tuple(t*1.12 for t in tint),True,True,20)); return q

# ---- glasses. A pint with the bulge under its rim, seen from 40 cm: a thick foot, the beer a hair inside the wall, foam that has begun to sink.
PINT=[(0,.0008),(.0265,0),(.0290,.0012),(.0296,.004),(.0318,.050),(.0350,.092),(.0398,.106),(.0412,.113),(.0400,.121),(.0398,.128),(.0420,.1482),(.0416,.1496)]; IN=[(.0394,.1496),(.0390,.1480),(.0372,.128),(.0374,.121),(.0386,.113),(.0372,.106),(.0325,.092),(.0294,.050),(.0274,.014),(.0240,.0105),(0,.0098)]
def inner(z,g=.0006):
    P=sorted((b,a) for a,b in IN)
    for (a,p),(b,q) in zip(P,P[1:]):
        if a<=z<=b: return lerp(p,q,(z-a)/max(1e-6,b-a))-g
    return P[-1][1]-g
def pint(level,foam,lace=0,seed=1):
    lathe(PINT+IN,(0,0,0),'Z',40,'Crystal',(.96,.98,.97),60)
    Z=[.0106,.016,.03,.05,.07,.09,.099,.106,.113,.118,.124,.13,.136]; Z=[z for z in Z if z<level]+[level]; lathe([(0,.0104)]+[(inner(z),z) for z in Z]+[(0,level)],(0,0,0),'Z',40,'Drink',(.62,.235,.035),60)
    if foam: o=lathe([(0,level-.0005),(inner(level),level-.0005),(inner(level+foam*.5),level+foam*.5),(inner(level+foam),level+foam-.001),(inner(level+foam)*.86,level+foam+.0012),(inner(level+foam)*.5,level+foam+.0020),(0,level+foam+.0016)],(0,0,0),'Z',40,'Foam',(.86,.79,.63),60); noisy(o,.0006,240,seed,(0,0,1))
    r=random.Random(seed)
    for k in range(lace): # what the foam leaves on the wall, each swallow a ring with gaps
        z=lerp(.142,level+foam+.006,k/max(1,lace-1)); a=r.random()*7
        while r.random()<.90:
            w=.15+r.random()*.75; n=max(3,int(w*9)); n*=2; lo=.0012+.0035*r.random(); K=[math.sin(pi*i/n)**.5*(.45+.55*r.random()) for i in range(n+1)]; R=[[Vector((inner(q,.0004)*math.cos(a+w*i/n),inner(q,.0004)*math.sin(a+w*i/n),q)) for i,q in enumerate(row)] for row in ([z-.0002-lo*k for k in K],[z+.0002+.0012*k for k in K])]
            bm=bmesh.new(); A=[[bm.verts.new(p) for p in row] for row in R]; [bm.faces.new((A[0][i],A[1][i],A[1][i+1],A[0][i+1])) for i in range(n)]; project(bm); model.obj('picture',bm,'Foam',(.80,.74,.60),60)['soft']=1; a+=w+r.random()*.9
def pub_pint(): pint(.128,.0125,2,3)
def pub_pint_half(): pint(.062,.0040,6,7)
def pub_pint_empty(): pint(.0135,.0012,8,11)
def pub_whisky():
    lathe([(0,.0006),(.034,0),(.0365,.002),(.0385,.012),(.0400,.088),(.0394,.0895),(.0378,.0890),(.0362,.020),(.033,.0165),(0,.0160)],(0,0,0),'Z',32,'Crystal',(.97,.98,.98),50); lathe([(0,.0166),(.0325,.0170),(.0357,.022),(.0361,.034),(0,.034)],(0,0,0),'Z',32,'Drink',(.60,.22,.03))
def mat_(name): lathe([(0,0),(.0468,0),(.0474,.0006),(.0474,.0020),(.0468,.0026),(0,.0026)],(0,0,0),'Z',36,'Canvas',(.70,.60,.44)); disc('Pub',name,(0,0,.0028),.0470,36,'Z')
def pub_mat(): mat_('mat0')
def pub_mat_b(): mat_('mat2')
def pub_candle():
    lathe([(0,.001),(.030,0),(.034,.004),(.038,.030),(.036,.060),(.031,.074),(.0295,.074),(.0345,.060),(.0362,.030),(.0325,.007),(0,.006)],(0,0,0),'Z',28,'Crystal',(1.0,.42,.12),50); lathe([(0,.0065),(.022,.0065),(.022,.040),(.017,.043),(.006,.0415),(0,.0415)],(0,0,0),'Z',20,'Porcelain',(1,.86,.62)); rod((0,0,.041),(.0006,0,.050),.0007,'Black',(1,1,1),6); lathe([(0,.046),(.0030,.050),(.0040,.056),(.0026,.066),(.0008,.077),(0,.080)],(0,0,0),'Z',12,'Glow',(1.0,.62,.22),70)

# ---- the counter: front to -Y. x 2.33 and -1.27 carry the taps, the +x end is the one people walk round.
def pub_counter():
    W=7.66; B=DEEP
    box((0,.055,.52),(W-.10,.42,1.00),'Walnut',(.40,.27,.19),.004); box((0,-.160,.055),(W-.06,.03,.11),'Walnut',(.26,.17,.12),.004)
    N=12; w=(W-.12)/N
    for i in range(N): panel(-W/2+.06+(i+.5)*w,.56,w-.11,.74,-.155)
    for i in range(N+1):
        x=-W/2+.06+i*w; box((x,-.168,.52),(.082,.030,.86),'Walnut',B,.005); box((x,-.172,.135),(.096,.042,.09),'Walnut',B,.006); box((x,-.172,.925),(.096,.042,.05),'Walnut',B,.006)
        slab([(0,0),(-.115,0),(-.110,-.018),(-.070,-.034),(-.034,-.074),(-.026,-.112),(0,-.120)],-.026,.052,'Walnut',B,.004,(pi/2,0,pi/2),(x,-.168,1.036))
    for z,d in ((.995,.030),(1.020,.050)): box((0,-.165,z),(W-.04,d,.024),'Walnut',B,.006)
    for s in (-1,1): # the ends
        n=len(here()); panel(0,.56,.34,.74,0); move(since(n),Matrix.Translation((s*(W/2-.05),.055,0))@Matrix.Rotation(s*pi/2,4,'Z'))
    # the top: one thick board with a worn round nose, a steel working side, brass at the ends
    slab(rr(W,.64,.022,5),1.040,.060,'Burl',(.62,.36,.22),.014,(0,0,0),(0,0,0),4); box((0,.215,1.1012),(W-.30,.17,.0022),'Steel',(.62,.62,.60),.0008)
    for s in (-1,1): tube([(s*(W/2-.02),-.29,1.103),(s*(W/2-.02),.29,1.103)],.0045,'Brass',GILT,8)
    # brass rail for the feet on its brackets
    rod((-W/2+.04,-.300,.190),(W/2-.04,-.300,.190),.0225,'Brass',BRASS,20)
    for s in (-1,1): lathe([(.0225,-s*.006),(.029,0),(.030,s*.014),(.020,s*.026),(0,s*.028)],(s*(W/2-.045),-.300,.190),'X',18,'Brass',GILT)
    for i in range(7): x=-W/2+.40+i*(W-.80)/6; tube(soft([(x,-.150,.085),(x,-.235,.080),(x,-.296,.120),(x,-.300,.172)],5),.0105,'Brass',BRASS,10); lathe([(.030,.002),(.030,-.004),(.018,-.009),(0,-.009)],(x,-.174,.085),'Y',16,'Brass',GILT); lathe([(.028,-.014),(.028,.014)],(x,-.300,.190),'X',18,'Brass',GILT)
    # hooks under the edge, towels of the house on the working side
    for x in (-3.0,-1.75,-.62,.60,1.10,1.72,2.9): tube(soft([(x,-.185,.965),(x,-.215,.960),(x,-.222,.935),(x,-.205,.925)],4),.004,'Brass',GILT,8)
    # Woven in stripes towards both ends: strips of one cloth side by side, each in its own yarn. Not white: the lamps hang right above them.
    for X,Y,w_,tint,yarn in ((-.30,.12,.44,(.50,.47,.40),(.07,.17,.12)),(1.55,.14,.40,(.23,.045,.04),(.52,.46,.34))):
        cuts=[0,.07,.10,.13,.21,.24,.27,.73,.76,.79,.87,.90,.93,1]
        for k in range(len(cuts)-1):
            a,b=cuts[k],cuts[k+1]; n=max(2,round((b-a)*22))
            sheet([[(X+(u-.5)*w_+.016*math.sin(v*5+u*3),Y+.02+(v-.5)*.26+.006*math.sin(u*9+X),1.1075+.0075*abs(folds(u+v*.3,X,2.2))) for u in [a+(b-a)*i/n for i in range(n+1)]] for v in [j/14 for j in range(15)]],'Terry',.005,yarn if k%2 else tint)
    for z in (.30,.66): box((0,.245,z),(W-.2,.05,.024),'Walnut',(.4,.28,.2),.003)

# ---- the back bar, back to the wall. Body and bottles are apart: glass cannot be drawn the cheap way wood can.
BAYS=(-2.36,0,2.36)
def pub_backbar():
    W=7.12; C=WARM; B=DEEP
    box((0,-.25,.47),(W-.04,.48,.90),'Walnut',C,.004); box((0,-.24,.035),(W-.10,.42,.07),'Black',(1,1,1),.002); slab(rr(W,.54,.012,4,0,-.27),.920,.038,'Burl',(.58,.34,.21),.010)
    for i in range(10): x=-W/2+.05+(i+.5)*(W-.10)/10; panel(x,.50,.62,.66,-.490); knob((x+(.25 if i%2 else -.25),-.500,.56),.013)
    box((0,-.018,1.90),(W-.04,.034,1.90),'Walnut',(.50,.34,.24),.002)
    for bx in BAYS: # mirror with an arched head, shelves in front of it
        M=2.14; P=[(-M/2,1.00),(M/2,1.00),(M/2,2.30)]+[(M/2*math.cos(a),2.30+.24*math.sin(a)) for a in [pi*k/20 for k in range(1,20)]]+[(-M/2,2.30)]
        bm=bmesh.new(); bm.faces.new([bm.verts.new((bx+x,-.0370,z)) for x,z in P]); project(bm); model.obj('picture',bm,'Mirror',(.80,.80,.76),20)
        for k in range(len(P)): q=P[(k+1)%len(P)]; rod((bx+P[k][0],-.040,P[k][1]),(bx+q[0],-.040,q[1]),.011,'Walnut',B,8)
        for z,d in ((1.30,.22),(1.62,.19),(1.94,.16)):
            box((bx,-.040-d/2,z),(M+.06,d,.022),'Walnut',(.56,.38,.26),.004); rod((bx-M/2,-.040-d+.012,z+.040),(bx+M/2,-.040-d+.012,z+.040),.0032,'Brass',GILT,8)
            for x in (-.98,-.33,.33,.98): rod((bx+x,-.040-d+.012,z+.010),(bx+x,-.040-d+.012,z+.044),.0036,'Brass',GILT,8)
        box((bx,-.10,2.262),(1.9,.05,.020),'Brass',GILT,.004); box((bx,-.10,2.249),(1.84,.034,.006),'Glow',(1.0,.60,.26),.001) # warm light hidden under the head of each bay
    for x in (-3.50,-1.18,1.18,3.50): # columns
        box((x,-.085,1.90),(.115,.13,1.90),'Walnut',C,.006); [box((x+k*.026,-.151,1.86),(.010,.006,1.50),'Walnut',B,.003) for k in (-1,0,1)]; box((x,-.100,1.03),(.15,.17,.14),'Walnut',B,.008); box((x,-.100,2.70),(.15,.17,.10),'Walnut',B,.008)
    slab([(0,2.72),(-.10,2.72),(-.115,2.75),(-.15,2.77),(-.155,2.80),(-.20,2.84),(-.235,2.87),(-.24,2.90),(-.24,2.93),(0,2.93)],-W/2+.01,W-.02,'Walnut',C,.002,(pi/2,0,pi/2))
    for i in range(60): box((-W/2+.10+i*(W-.2)/59,-.165,2.755),(.040,.030,.030),'Walnut',B,.003)
    frame(1.5,.26,[(0,0),(0,.020),(.010,.028),(.022,.020),(.028,0)],'Gilt',(0,-.150,2.62),(.9,.9,.9)); box((0,-.146,2.62),(1.46,.012,.22),'Paint',GREEN,.001); words('THE ROCKLEDGE PUB',(0,-.156,2.62),.150,'Gilt',(1,1,1),.0012)
    # things that are not glass: a clock, a stack of plates, tins, a radio
    N=len(here()); lathe([(.085,0),(.105,-.008),(.108,-.030),(.098,-.040),(.090,-.036),(.090,-.022),(0,-.022)],(0,0,0),'Y',36,'Brass',GILT); lathe([(0,-.0215),(.0885,-.0215),(.0885,-.0235),(0,-.0235)],(0,0,0),'Y',36,'Porcelain',(1,.94,.80)); box((0,-.026,.026),(.005,.0016,.062),'Black',(1,1,1),.0005); box((-.024,-.026,-.008),(.048,.0016,.006),'Black',(1,1,1),.0005,(0,.35,0)); [box((.076*math.cos(k*pi/6),-.0245,.076*math.sin(k*pi/6)),(.012,.001,.003),'Black',(1,1,1),0,(0,-k*pi/6,0)) for k in range(12)]; move(since(N),Matrix.Translation((1.18,-.155,2.36)))
    for k in range(9): lathe([(0,.0),(.050,0),(.092,.010),(.094,.012),(.090,.0125),(.050,.004),(0,.004)],(3.0,-.30,.959+k*.0062),'Z',26,'Porcelain',(1,1,.97))
    for i,(x,t) in enumerate(((-2.95,(.55,.06,.04)),(-2.80,(.10,.22,.34)),(-2.66,(.60,.42,.12)))): h=.02*i; lathe([(0,0),(.055,0),(.057,.004),(.055,.008),(.055,.150-h),(.058,.153-h),(.058,.172-h),(.050,.176-h),(0,.177-h)],(x,-.30,.958),'Z',26,'Enamel',t)
    box((.55,-.32,1.023),(.27,.12,.13),'Lacquer',(.62,.42,.22),.018); box((.49,-.383,1.025),(.12,.006,.09),'Canvas',(.5,.4,.26),.002); lathe([(.022,0),(.022,-.010),(.018,-.013),(0,-.013)],(.63,-.380,1.03),'Y',18,'Brass',GILT); rod((.66,-.27,1.08),(.76,-.24,1.30),.0018,'Plated',(1,1,1),6)
SHAPES=[ # outside of a bottle: radius, height; the label starts at lo and is h high
 dict(p=[(0,.004),(.030,0),(.0365,.004),(.0372,.012),(.0372,.180),(.034,.198),(.020,.222),(.0145,.236),(.0140,.290)],lo=.040,h=.105,top=.298),
 dict(p=[(0,.004),(.038,0),(.0440,.005),(.0450,.014),(.0450,.120),(.041,.146),(.024,.176),(.0155,.196),(.0145,.240)],lo=.028,h=.082,top=.248),
 dict(p=[(0,.004),(.031,0),(.0350,.004),(.0355,.010),(.0355,.205),(.030,.226),(.0170,.240),(.0140,.250),(.0138,.300)],lo=.050,h=.120,top=.308),
 dict(p=[(0,.004),(.034,0),(.0400,.004),(.0408,.012),(.0395,.150),(.034,.176),(.0180,.206),(.0142,.226),(.0140,.268)],lo=.036,h=.095,top=.276)]
GLASS=[(.94,.97,.95),(.10,.26,.09),(.34,.15,.04),(.93,.96,.99),(.12,.20,.10)]; LIQ=[(.62,.24,.04),(.40,.12,.02),(.80,.80,.74),(.66,.30,.05),(.30,.05,.02),(.16,.34,.06)]
#     shape, glass, liquid, cap                  for each of the twelve labels
KIND=[(1,0,0,(.03,.03,.03)),(3,2,1,(.05,.04,.03)),(0,3,2,(.55,.55,.52)),(2,4,1,(.45,.32,.12)),(1,2,1,(.30,.05,.03)),(2,3,2,(.10,.16,.40)),(3,0,3,(.40,.22,.10)),(0,0,0,(.45,.08,.05)),(0,1,5,(.05,.16,.07)),(2,1,3,(.10,.20,.10)),(0,4,4,(.45,.06,.04)),(3,2,4,(.10,.06,.04))]
def bottle(x,y,z,k,fill,turn_,n=18):
    s,g,l,cap=KIND[k]; S=SHAPES[s]; P=S['p']; N=len(here()); top=S['top']; e=P[-1][0]
    lathe(P+[(e+.0022,top-.012),(e+.0022,top-.002),(0,top)],(0,0,0),'Z',n,'Crystal',GLASS[g],60)
    zf=lerp(.03,P[-3][1],fill); q=[(0,.008)]; last=(P[1][0],.008)
    for r,h in P[1:]:
        h=max(h,.008)
        if h<zf: q.append((max(.004,r-.0022),h)); last=(r,h)
        else: q.append((lerp(last[0],r,(zf-last[1])/max(1e-5,h-last[1]))-.0022,zf)); break
    lathe(q+[(0,zf)],(0,0,0),'Z',n,'Drink',LIQ[l],60)
    band('Pub','bottle%d'%k,(0,0,S['lo']),max(a for a,b in P)+.0006,S['h'],.40,12)
    lathe([(0,top-.030),(e+.0030,top-.030),(e+.0034,top-.028),(e+.0034,top+.004),(e+.0014,top+.007),(0,top+.007)],(0,0,0),'Z',14,'Enamel',cap,40)
    move(since(N),Matrix.Translation((x,y,z))@Matrix.Rotation(turn_,4,'Z'))
def bottles(seed):
    """one bay of the back bar: three rows on the shelves, and on the worktop glasses standing on their heads"""
    r=random.Random(seed); last=-1
    for z,y in ((1.311,-.165),(1.631,-.150),(1.951,-.130)):
        x=-1.02
        while x<.96:
            k=r.randrange(12) if last<0 or r.random()<.62 else last; last=k; w=max(a for a,b in SHAPES[KIND[k][0]]['p'])
            if r.random()<.93: bottle(x+w,y+(r.random()-.5)*.03,z,k,.25+r.random()*.75,(r.random()-.5)*.7)
            x+=2*w+.008+r.random()*.014
    for i in range(9):
        for j in range(2): lathe([(0,.1496),(.0290,.1500),(.0318,.100),(.0350,.058),(.0412,.037),(.0398,.022),(.0420,0),(.0405,0),(.0385,.022),(.0398,.037),(.0335,.058),(.0304,.100),(.0280,.136),(0,.137)],(-.98+i*.094+j*.045+(r.random()-.5)*.006,-.20-j*.090,.960),'Z',18,'Crystal',(.96,.98,.97),50)
    for i in range(5): bottle(.30+i*.105+r.random()*.02 if seed%2 else -.02+i*.095,-.14-r.random()*.03,.960,r.randrange(12),.3+r.random()*.6,(r.random()-.5)*.6)
def pub_bottles_a(): bottles(4)
def pub_bottles_b(): bottles(19)
def shield(name,c,w,h): # the printed badge cut to its own outline: square shoulders, round foot
    P=[(1,1),(0,1),(0,.36)]+[(.5-.5*math.cos(a),.36-.36*math.sin(a)) for a in [pi*k/14 for k in range(1,14)]]+[(1,.36)]; bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); f=bm.faces.new([bm.verts.new((c[0]+(u-.5)*w,c[1],c[2]+(v-.5)*h)) for u,v in P])
    for l,(u,v) in zip(f.loops,P): l[uv].uv=cell('Pub',name,u,v)
    model.obj('picture',bm,'Pub',(1,1,1),30)['soft']=1
def pub_taps(): # three pumps on a brass bridge, badges to the guests, spouts and tray to the barman
    slab(rr(.50,.20,.03,6,0,.03),0,.010,'Brass',BRASS,.003); box((0,.085,.013),(.44,.095,.008),'Plated',(.55,.55,.55),.002); [box((-.21+i*.021,.085,.0178),(.010,.080,.002),'Black',(1,1,1),.0005) for i in range(21)]
    for s in (-1,1): lathe([(.034,.010),(.036,.018),(.024,.030),(.0195,.050),(.0195,.150),(.026,.158),(.026,.170),(.0195,.176)],(s*.165,0,0),'Z',26,'Brass',BRASS); lathe([(.029,0),(.034,s*.004),(.034,s*.012),(.022,s*.024),(.008,s*.030),(.010,s*.040),(0,s*.045)],(s*.215,0,.196),'X',22,'Brass',GILT)
    tube([(-.215,0,.196),(.215,0,.196)],.0290,'Brass',BRASS,24)
    for i,x in enumerate((-.145,0,.145)):
        lathe([(.018,-.002),(.018,.030),(.013,.036),(.013,.046)],(x,0,.218),'Z',18,'Plated'); tube(soft([(x,.020,.196),(x,.062,.198),(x,.080,.176),(x,.082,.120)],6),.0085,'Plated',(1,1,1),14); lathe([(.0085,.118),(.0115,.112),(.0110,.098),(.0080,.096),(0,.096)],(x,.082,0),'Z',16,'Plated')
        N=len(here()); lathe([(.0090,.0),(.0110,.004),(.0085,.016),(.0120,.030),(.0175,.070),(.0185,.100),(.0150,.128),(.0095,.138),(.0125,.146),(.0120,.158),(.0060,.166),(0,.167)],(0,0,0),'Z',22,'Porcelain',[(.92,.88,.76),(.04,.04,.04),(.92,.88,.76)][i],50); [lathe([(q,z),(q+.0007,z+.001),(q+.0007,z+.004),(q,z+.005)],(0,0,0),'Z',22,'Gilt') for z,q in ((.066,.0172),(.108,.0180))]; move(since(N),Matrix.Translation((x,0,.262))@Matrix.Rotation((-.05,.03,.0)[i],4,'X'))
        slab([(.044,.1015)]+[(-.044,.1015)]+[(-.044*math.cos(a),.034-.040*math.sin(a)) for a in [pi*k/12 for k in range(13)]],0,.006,'Brass',GILT,.0015,(pi/2,0,0),(x,-.0255,.152)); shield('tap%d'%i,(x,-.0320,.2005),.078,.098)
def pub_till(): # keys to -Y: the set turns it to the barman
    pot([(0,.42,.40,.02),(.10,.42,.40,.02),(.102,.41,.39,.018)],'Enamel',(.30,.28,.24),4); box((0,-.202,.050),(.39,.008,.082),'Enamel',(.36,.34,.29),.003); lathe([(.008,0),(.008,-.004),(0,-.004)],(.14,-.206,.060),'Y',14,'Plated')
    slab([(-.19,.10),(.19,.10),(.19,.27),(.02,.27),(-.19,.17)],-.18,.36,'Enamel',(.34,.32,.27),.006,(pi/2,0,pi/2)); a=math.atan2(.10,.21); card('Pub','keys',(0,-.0855,.2235),.32,.185,(a-pi/2,0,0)); box((0,.09,.355),(.27,.05,.12),'Enamel',(.30,.28,.24),.012); card('Pub','till',(0,.064,.358),.22,.085); rod((0,.09,.26),(0,.09,.31),.022,'Enamel',(.2,.2,.18),14); box((-.12,.06,.279),(.075,.10,.018),'Black',(1,1,1),.004); box((-.12,.03,.315),(.058,.002,.070),'Porcelain',(1,1,.96),.0004,(.35,0,0))
def pub_tent():
    for s in (0,1): card('Pub','tent',(0,.022 if s else -.022,.066),.100,.133,(-.33,0,s*pi),thick=.0008)
def pub_stool():
    for k in range(4): a=pi/4+k*pi/2; n=len(here()); turned(0,0,0,.70,.0235); move(since(n),Matrix.Translation((.150*math.cos(a),.150*math.sin(a),0))@Matrix.Rotation(.06,4,Vector((math.sin(a),-math.cos(a),0))))
    tube([(.140*math.cos(k*2*pi/32),.140*math.sin(k*2*pi/32),.245) for k in range(32)],.0085,'Brass',BRASS,10,True)
    lathe([(0,.672),(.150,.672),(.158,.678),(.160,.700),(.156,.708),(0,.708)],(0,0,0),'Z',36,'Walnut',DEEP); lathe([(0,.700),(.158,.700),(.171,.712),(.177,.728),(.172,.746),(.150,.758),(.080,.766),(0,.768)],(0,0,0),'Z',40,'Leather',(.62,.16,.10),60); noisy(here()[-1],.003,14,3)
    for k in range(26): a=k*2*pi/26; o=lathe([(.0052,0),(.0040,.0022),(0,.0032)],(0,0,0),'Z',8,'Brass',GILT); move([o],Matrix.Translation((.1665*math.cos(a),.1665*math.sin(a),.7075))@Matrix.Rotation(a,4,'Z')@Matrix.Rotation(pi/2,4,'Y'))

# ---- the room
def pub_table():
    lathe([(0,.705),(.330,.705),(.352,.712),(.360,.724),(.356,.736),(.345,.740),(0,.740)],(0,0,0),'Z',56,'Burl',(.60,.36,.22)); lathe([(0,.690),(.13,.694),(.13,.706),(0,.706)],(0,0,0),'Z',24,'Black',IRON); lathe([(0,.69),(.100,.690),(.034,.660),(.026,.600),(.036,.560),(.026,.520),(.024,.300),(.040,.240),(.052,.200),(.040,.150),(.050,.110),(0,.110)],(0,0,0),'Z',22,'Black',IRON)
    for k in range(3): a=k*2*pi/3+.3; c,s=math.cos(a),math.sin(a); tube(soft([(c*.03,s*.03,.190),(c*.12,s*.12,.165),(c*.22,s*.22,.070),(c*.285,s*.285,.022)],6),lambda t:.022-.006*t,'Black',IRON,12); lathe([(0,0),(.026,0),(.030,.006),(.024,.018),(0,.024)],(c*.292,s*.292,0),'Z',16,'Black',IRON)
def pub_table_long():
    slab(rr(1.70,.62,.03,5),.722,.038,'Burl',(.56,.34,.21),.010); box((0,0,.690),(1.50,.46,.060),'Walnut',DEEP,.004)
    for s in (-1,1): turned(s*.62,0,.10,.58,.050); slab([(-.26,0),(.26,0),(.26,.035),(.10,.075),(.06,.100),(-.06,.100),(-.10,.075),(-.26,.035)],-.035,.07,'Walnut',DEEP,.006,(pi/2,0,pi/2),(s*.62,0,0))
    box((0,0,.17),(1.22,.035,.07),'Walnut',DEEP,.005)
def pub_chair(): # the sitter looks to -Y
    slab([(-.20,-.215),(.20,-.215),(.21,-.10),(.175,.195),(-.175,.195),(-.21,-.10)],.435,.030,'Oak',(.42,.24,.14),.010)
    for x in (-.165,.165): turned(x,-.175,0,.436,.019); tube([(x*.92,.175,0),(x*.94,.168,.44),(x*.98,.195,.68),(x*1.02,.232,.90)],lambda t:.0165-.004*abs(t-.45),'Walnut',DEEP,12); rod((x*.99,-.17,.15),(x*.94,.17,.15),.0095,'Walnut',DEEP,10)
    rod((-.16,-.175,.20),(.16,-.175,.20),.0095,'Walnut',DEEP,10)
    for z,h,b in ((.862,.092,.030),(.600,.036,.020)): loft([[(x,.212+(z-.7)*.16+b*(1-(x/.18)**2)+d,z+dz) for d,dz in ((-.009,-h/2),(.009,-h/2),(.009,h/2),(-.009,h/2))] for x in [-.180+.36*i/12 for i in range(13)]],'Walnut',(.44,.29,.20),True,True,40)
    for i in range(5): x=(i-2)*.062; k=1-(x/.18)**2; rod((x,.196+.020*k,.612),(x,.231+.030*k,.822),.0062,'Walnut',DEEP,8)
def pub_bench(): # a settle: high panelled back at +Y, leather seat
    W=1.86; box((0,.235,.62),(W,.040,1.10),'Walnut',WARM,.005); [panel(-W/2+(i+.5)*W/3,.82,W/3-.05,.62,.215) for i in range(3)]; box((0,.215,1.165),(W+.02,.085,.030),'Walnut',DEEP,.008)
    for s in (-1,1): slab([(-.26,0),(.255,0),(.255,1.17),(.17,1.17),(.13,.82),(-.05,.72),(-.24,.70),(-.26,.66)],-.018,.036,'Walnut',DEEP,.006,(pi/2,0,pi/2),(s*(W/2-.018),0,0))
    box((0,-.01,.355),(W-.06,.46,.07),'Walnut',DEEP,.004); box((0,-.205,.18),(W-.06,.025,.34),'Walnut',WARM,.003)
    cushion((0,-.015,.435),(W-.08,.46,.10),'Leather',.35,.005,(0,0,0),(.50,.13,.085),20,.05,.004,5); [cushion(((i-1)*(W-.08)/3,.180,.70),((W-.08)/3-.004,.40,.065),'Leather',.4,.004,(pi/2-.05,0,0),(.50,.13,.085),14,.05,.004,i+2) for i in range(3)]
def pub_fireplace(): # origin at the wall
    for s in (-1,1): box((s*.70,-.14,.56),(.34,.28,1.12),'Marble',(.42,.38,.33),.008); box((s*.70,-.292,.60),(.22,.022,.72),'Marble',(.36,.32,.28),.006); box((s*.70,-.155,.07),(.38,.32,.14),'Marble',(.36,.32,.28),.008)
    box((0,-.14,1.02),(1.10,.28,.20),'Marble',(.42,.38,.33),.008); box((0,-.19,1.155),(1.76,.38,.055),'Walnut',DEEP,.012); box((0,-.17,1.115),(1.66,.32,.030),'Walnut',DEEP,.008); box((0,-.24,.015),(1.76,.48,.03),'MarbleBlack',(.8,.8,.8),.006)
    # the hearth: soot-black stone, a cast grate, logs that glow underneath
    box((0,-.02,.47),(1.10,.04,.94),'Canvas',(.05,.035,.03),.002); [box((s*.515,-.14,.47),(.03,.24,.94),'Canvas',(.06,.04,.035),.002) for s in (-1,1)]
    for i in range(11): rod((-.35+i*.07,-.31,.10),(-.35+i*.07,-.31,.30),.008,'Black',IRON,8)
    for z in (.12,.29): rod((-.42,-.31,z),(.42,-.31,z),.011,'Black',IRON,10)
    for s in (-1,1): lathe([(0,.0),(.025,0),(.022,.04),(.014,.08),(.014,.34),(.026,.36),(.030,.385),(.018,.41),(0,.415)],(s*.43,-.31,.03),'Z',18,'Brass',GILT)
    r=random.Random(2)
    for i in range(6): a=(r.random()-.5)*.7; x=(i-2.5)*.022; L=.52+r.random()*.14; y=-.18+(i%3-1)*.07; z=.17+(i//3)*.085; dx,dy=L/2*math.cos(a),L/2*math.sin(a)*.3; noisy(rod((x-dx,y-dy,z),(x+dx,y+dy,z+.02),.042+r.random()*.012,'Timber',(.16,.10,.07),14),.012,9,i)
    for i in range(26): lathe([(0,-.018),(.016,-.010),(.020,0),(.013,.012),(0,.016)],((r.random()-.5)*.66,-.18+(r.random()-.5)*.17,.115+r.random()*.03),'Z',7,'Glow' if i%2 else 'Black',(1.0,.20,.03) if i%2 else (1,1,1),20)
    for x,h in ((-.62,.17),(.66,.15)): lathe([(0,0),(.045,0),(.045,.008),(.014,.022),(.011,.06),(.016,.075),(.011,.09),(.020,h),(.024,h+.004),(.012,h+.006),(0,h+.006)],(x,-.18,1.1825),'Z',20,'Brass',GILT); lathe([(0,h),(.010,h),(.010,h+.12),(.006,h+.126),(0,h+.124)],(x,-.18,1.1825),'Z',14,'Porcelain',(1,.93,.78))
def coat(x,L,w,mat,tint,seed):
    """cloth hung from one point: narrow at the loop, the shoulders fall away, folds run down and grow; two sleeves and a collar"""
    S=[]; N=44
    for j in range(26):
        v=j/25; z=.385-v*L; b=min(1,(v/.16)**.62) if v>0 else 0; W=lerp(.030,w/2,b)*(1+.10*v); D=lerp(.018,.070,b)*(1+.25*v); row=[]
        for k in range(N): q=2*pi*k/N; row.append((x+W*math.cos(q)+.010*v*noise.noise(Vector((q*2,v*3,seed))),-.095+D*math.sin(q)-(.013*v+.003)*folds(k/N,seed,7)*(1 if math.sin(q)<0 else .3),z+(.012*math.sin(3*q+seed) if j==25 else 0)))
        S.append(row)
    loft(S,mat,tint,True,True,70)
    for s in (-1,1): tube(soft([(x+s*w*.30,-.110,.300),(x+s*w*.47,-.125,.17),(x+s*w*.50,-.135,-.05),(x+s*w*.46,-.150,-.24)],7),lambda t:.046-.010*t+.004*math.sin(t*23+seed),mat,tuple(c*.94 for c in tint),14,False,.72)
    sheet([[(x+(u-.5)*w*.52,-.135-.030*math.sin(pi*u)-.012*v,.335-.105*v-.05*(2*u-1)**2*(1-v)) for u in [i/14 for i in range(15)]] for v in [k/5 for k in range(6)]],mat,.006,tuple(c*1.08 for c in tint)); [lathe([(.011,0),(.011,-.004),(.007,-.005),(0,-.005)],(x+.010,-.172-.012*(k>1),.14-k*.13),'Y',12,'Black',IRON) for k in range(4)]
def pub_coats(): # a rail with pegs; four wet coats and a hat. Origin: wall, middle of the coats
    box((0,-.012,.40),(1.20,.024,.13),'Walnut',DEEP,.006)
    for x in (-.46,-.20,.10,.40,.54): tube(soft([(x,-.020,.385),(x,-.060,.380),(x,-.085,.400),(x,-.086,.430)],5),.0060,'Brass',GILT,10); lathe([(0,-.010),(.009,-.006),(.011,0),(.009,.006),(0,.010)],(x,-.087,.438),'Z',12,'Brass',GILT); tube(soft([(x,-.020,.360),(x,-.045,.345),(x,-.050,.365)],4),.0050,'Brass',GILT,8)
    coat(-.46,1.02,.38,'Taupe',(.26,.24,.20),1); coat(-.20,.86,.36,'Canvas',(.07,.09,.13),5); coat(.10,1.05,.38,'Taupe',(.10,.095,.09),9); coat(.40,.80,.35,'Leather',(.16,.10,.07),13)
    o=lathe([(0,.095),(.045,.098),(.078,.085),(.088,.030),(.092,.012),(.150,.004),(.158,.008),(.150,.0),(.090,0),(0,.004)],(0,0,0),'Z',34,'Taupe',(.16,.13,.10),60); move([o],Matrix.Translation((.54,-.115,.43))@Matrix.Rotation(1.15,4,'X'))
def pub_dartboard(): # in an open cabinet, chalk on the doors
    box((0,-.018,0),(.56,.036,.62),'Walnut',DEEP,.006); lathe([(0,-.036),(.2255,-.036),(.2255,-.072),(.222,-.074),(0,-.074)],(0,0,0),'Y',56,'Rubber',(1.3,1.3,1.3)); disc('Pub','darts',(0,-.0752,0),.2235,64)
    for s in (-1,1): N=len(here()); box((s*.14,0,0),(.27,.018,.62),'Walnut',WARM,.004); card('Pub','chalk',(s*.14,-.0100,.08),.225,.225); move(since(N),Matrix.Translation((s*.283,-.030,0))@Matrix.Rotation(-s*.30,4,'Z'))
    for (x,z,c) in ((.012,.098,(.6,.05,.03)),(-.030,.112,(.6,.05,.03)),(.070,-.022,(.05,.15,.5))): rod((x,-.074,z),(x+.004,-.115,z+.006),.0009,'Plated',(1,1,1),6); rod((x+.004,-.112,z+.006),(x+.008,-.160,z+.014),.0036,'Brass',GILT,10); [box((x+.0095,-.182,z+.019),(.0006 if k else .026,.034,.026 if k else .0006),'Enamel',c,0) for k in (0,1)]
def art(name,w,h,mat='Walnut',tint=DEEP): frame(w,h,[(0,0),(0,.024),(.008,.032),(.026,.030),(.032,.018),(.036,.014),(.036,0)],mat,(0,0,0),tint); card('Pub',name,(0,-.010,0),w-.060,h-.060)
def pub_picture_0(): art('pic0',.54,.42)
def pub_picture_1(): art('pic1',.42,.54,'Gilt',(.7,.7,.7))
def pub_picture_2(): art('pic2',.70,.52)
def pub_picture_3(): art('pic3',.80,.58,'Gilt',(.7,.7,.7))
def pub_board():
    card('Pub','board',(0,-.022,0),.46,.615); box((0,-.011,0),(.46,.020,.615),'Oak',(.4,.25,.15),.002); box((0,-.030,-.312),(.40,.050,.010),'Oak',(.4,.25,.15),.003)
    for x,c in ((-.12,(1,1,1)),(.02,(1,.85,.35)),(.09,(.5,.8,.9))): rod((x,-.038,-.303),(x+.05,-.036,-.303),.0045,'Porcelain',c,8)
def pub_tv(): # a heavy tube set on a bracket. Origin: under its middle, the tube 10 cm in front
    frame(.78,.52,[(0,0),(0,.055),(.006,.063),(.030,.063),(.040,.052),(.040,0)],'Lacquer',(0,-.050,.26),(.045,.045,.048)); box((0,-.080,.028),(.77,.055,.050),'Lacquer',(.045,.045,.048),.008)
    loft([[(p[0],y,p[1]+z) for p in rr(w,h,.02,5)] for y,w,h,z in ((-.060,.774,.514,.26),(.03,.77,.51,.26),(.10,.62,.42,.27),(.22,.42,.32,.28),(.30,.36,.28,.28))],'Black',IRON,True,True,30)
    for i in range(5): lathe([(.007,0),(.007,-.005),(0,-.006)],(.20+i*.028,-.107,.028),'Y',12,'Plated',(.6,.6,.6))
    lathe([(.003,0),(.003,-.003),(0,-.004)],(-.33,-.107,.028),'Y',10,'Glow',(1,.08,.03)); words('CORONET',(-.22,-.1080,.028),.020,'Plated')
    box((0,.10,-.012),(.60,.40,.018),'Black',IRON,.003); [tube([(s*.24,-.05,-.02),(s*.24,.24,-.02),(s*.14,.30,-.16)],.013,'Black',IRON,8) for s in (-1,1)]; tube(soft([(.10,.28,.10),(.12,.31,.02),(.06,.31,-.12),(.09,.31,-.30)],6),.0045,'Rubber',(1,1,1),8)
def pub_tv_screen(): # the glass of the tube, slightly round, with the news on it
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); n=16; P=[[((i/n-.5)*.702,-.1010-.014*(1-((i/n-.5)*2)**2*.6-((j/n-.5)*2)**2*.4),.26+(j/n-.5)*.442) for i in range(n+1)] for j in range(n+1)]; X=[[bm.verts.new(p) for p in row] for row in P]
    for j in range(n):
        for i in range(n):
            f=bm.faces.new((X[j][i],X[j][i+1],X[j+1][i+1],X[j+1][i]))
            for l,(a,b) in zip(f.loops,((i,j),(i+1,j),(i+1,j+1),(i,j+1))): l[uv].uv=cell('Pub','news',a/n,b/n,.005)
    o=model.obj('picture',bm,'Screen',(1,1,1),60); o['soft']=1
def pub_jukebox(): # an arch of light: tubes, the songs behind glass, a grille of brass
    W,D=.90,.62; P=[(W/2,.06)]+[(W/2*math.cos(t),1.07+W/2*math.sin(t)) for t in [pi*k/24 for k in range(25)]]+[(-W/2,.06)]
    loft([[(x*k,y,.06+(z-.06)*(1-(1-k)*.4)) for x,z in P] for y,k in ((D/2,.94),(D/2-.02,1),(-D/2+.09,1),(-D/2+.05,.985))],'Walnut',(.46,.26,.15),True,True,40); box((0,0,.03),(.82,.52,.06),'Black',IRON,.004)
    for t,m,c,r in ((.930,.950,(.55,.23,.045),.020),(.800,.890,(.55,.055,.09),.016)): tube([(x*t,-D/2+.045,.10+(z-.06)*m) for x,z in P],r,'Glow',c,14); tube([(x*(t-.065),-D/2+.048,.10+(z-.06)*(m-.030)) for x,z in P],.0060,'Plated',(1,1,1),10)
    loft([[(x*.70*k,-D/2+y,.12+(z-.06)*.83) for x,z in P] for y,k in ((.06,1),(.030,1),(.026,.985))],'Enamel',(.16,.035,.03),True,True,30)
    box((0,-D/2+.015,.92),(.62,.020,.26),'Black',(1,1,1),.004); card('Pub','songs',(0,-D/2+.0035,.92),.58,.209); frame(.64,.28,[(0,0),(0,.012),(.006,.016),(.014,.010),(.018,0)],'Plated',(0,-D/2+.010,.92)); card('Pub','juke',(0,-D/2+.018,1.18),.46,.115); frame(.48,.135,[(0,0),(0,.010),(.005,.013),(.010,.008),(.012,0)],'Plated',(0,-D/2+.024,1.18))
    for i in range(20): box((-.26+i*.0275,-D/2-.018,.755),(.018,.030,.012),'Porcelain',(1,.95,.82) if i%10 else (.8,.1,.06),.002)
    box((0,-D/2+.02,.735),(.62,.080,.020),'Plated',(1,1,1),.004); box((0,-D/2+.024,.42),(.56,.012,.52),'Canvas',(.42,.26,.10),.001)
    for i in range(9): x=-.24+i*.06; tube([(x,-D/2+.012,.18),(x*.8,-D/2+.004,.42),(x,-D/2+.012,.66)],.0062,'Brass',GILT,8)
def pub_lamp(): # hangs from the origin; enamel shade, brass gallery
    lathe([(0,0),(.055,0),(.055,-.010),(.030,-.030),(.010,-.036),(0,-.036)],(0,0,0),'Z',24,'Brass',GILT); tube([(0,0,-.03),(.002,0,-.38),(0,0,-.70)],.0035,'Rubber',(1,1,1),8)
    lathe([(0,-.695),(.012,-.695),(.022,-.712),(.026,-.760),(.034,-.768),(.034,-.780),(0,-.780)],(0,0,0),'Z',22,'Brass',GILT); P=[(.030,-.772),(.050,-.778),(.085,-.800),(.150,-.862),(.186,-.930),(.190,-.956),(.190,-.962)]; Q=[(.1865,-.962),(.1835,-.931),(.147,-.866),(.083,-.805),(.049,-.784),(.030,-.780)]
    for q,t in ((P,(.025,.085,.055)),(Q,(1.0,.90,.68))): o=lathe(q,(0,0,0),'Z',48,'Enamel',t,60); o.name='picture'
    lathe([(0,-.778),(.013,-.778),(.013,-.810),(.018,-.822),(.030,-.850),(.033,-.872),(.026,-.894),(.012,-.904),(0,-.906)],(0,0,0),'Z',22,'Glow',(1.0,.58,.22),60)
def pub_sconce():
    lathe([(0,0),(.055,0),(.055,-.008),(.040,-.018),(.014,-.024),(0,-.024)],(0,0,-.02),'Y',26,'Brass',GILT); tube(soft([(0,-.020,-.02),(0,-.065,-.055),(0,-.105,-.045),(0,-.108,-.005)],8),.0062,'Brass',GILT,12); lathe([(0,-.012),(.012,-.010),(.034,.004),(.036,.010),(.016,.014),(0,.014)],(0,-.108,0),'Z',22,'Brass',GILT)
    lathe([(.034,.012),(.052,.040),(.060,.075),(.052,.110),(.046,.130),(.056,.150),(.054,.150),(.044,.130),(.050,.110),(.058,.075),(.050,.041),(.032,.014)],(0,-.108,0),'Z',30,'Shade',(1.0,.72,.42),60); lathe([(0,.014),(.012,.018),(.021,.045),(.018,.072),(0,.086)],(0,-.108,0),'Z',18,'Glow',(1.0,.60,.24),60)
# ---- doors, signs, glass
def leaf(w,h,g0,g1):
    """the leaf hangs at x 0 and runs to -X; both of its faces are finished. g0 to g1 is the window in it"""
    t=.045; st=.115
    for a in (st/2,w-st/2): box((-a,0,h/2),(st,t,h),'Paint',GREEN,.003)
    for a,b in ((0,.22),(g0-.13,g0),(g1,h)): box((-w/2,0,(a+b)/2),(w-2*st+.004,t,b-a),'Paint',GREEN,.003)
    box((-w/2,0,(.09+g0)/2),(w-2*st,.018,g0-.35),'Paint',tuple(c*1.15 for c in GREEN),.002)
    for s in (0,1):
        N=len(here()); x=(w/2-st/2)*(1 if s else -1); panel(0,(.09+g0)/2,w-2*st-.01,g0-.36,-.009,'Paint',GREEN,.012); frame(w-2*st+.004,g1-g0+.004,[(0,0),(0,.014),(.005,.018),(.013,.012),(.016,0)],'Paint',(0,-.004,(g0+g1)/2),GREEN)
        slab(rr(.075,.30,.012,4),0,.003,'Brass',GILT,.001,(pi/2,0,0),(x,-t/2,1.03)); tube(soft([(x,-t/2,.93),(x,-t/2-.045,.935),(x,-t/2-.058,1.03),(x,-t/2-.045,1.125),(x,-t/2,1.13)],5),.0095,'Brass',(1,.8,.5),12); box((0,-t/2-.001,.11),(w-.05,.003,.17),'Brass',(.9,.66,.40),.001); screws([(sx*(w/2-.045),-t/2-.003,.11+sz*.07) for sx in (-1,0,1) for sz in (-1,1)],.004,mat='Brass')
        move(since(N),Matrix.Translation((-w/2,0,0))@Matrix.Rotation(s*pi,4,'Z'))
    for z in (.25,h/2,h-.25): rod((.004,-.018,z-.05),(.004,-.018,z+.05),.008,'Brass',GILT,10)
def pub_door(): leaf(.83,2.22,1.02,2.08); pane((-.415,0,1.55),.62,1.07); box((-.415,0,1.42),(.30,.004,.11),'Oak',(.3,.2,.1),.0005); card('Pub','door',(-.415,-.0035,1.42),.30,.11)
def pub_back_door(): leaf(.99,2.08,1.25,1.92); box((-.495,0,1.585),(.78,.006,.68),'Porcelain',(.35,.30,.22),0); words('STAFF',(-.495,-.0235,1.185),.075,'Gilt')
def pub_sign(): # hangs out over the street on an iron bracket; the board shows both ways
    slab(rr(.12,.34,.02,4),0,.014,'Black',IRON,.003,(pi/2,0,0),(0,0,.66)); tube([(0,0,.78),(0,-.96,.78)],.014,'Black',IRON,12); tube(soft([(0,-.01,.55),(0,-.20,.57),(0,-.42,.70),(0,-.60,.77)],7),.009,'Black',IRON,10); tube([(0,-.30+.075*math.cos(t)*(1-t/16),.655+.075*math.sin(t)*(1-t/16)) for t in [k*.4 for k in range(30)]],.006,'Black',IRON,8)
    lathe([(0,.0),(.014,0),(.026,.012),(.022,.03),(.008,.045),(0,.060)],(0,-.965,.78),'Z',14,'Gilt')
    for y in (-.24,-.86): tube([(0,y,.78),(0,y,.665)],.005,'Black',IRON,8)
    N=len(here()); box((0,0,0),(.73,.020,.67),'Paint',(.05,.09,.13),.001)
    for s in (0,1): o=frame(.78,.72,[(0,0),(0,.030),(.008,.036),(.030,.036),(.036,.030),(.036,0)],'Walnut',(0,0,0),DEEP); move([o],Matrix.Rotation(s*pi,4,'Z')); card('Pub','swan',(0,.013 if s else -.013,0),.71,.655,(0,0,s*pi))
    move(since(N),Matrix.Translation((0,-.55,.305))@Matrix.Rotation(pi/2,4,'Z'))
def pub_swan(): # a lamp on a goose neck that lights the name
    lathe([(0,.0),(.045,0),(.045,-.012),(.020,-.022),(0,-.022)],(0,0,.10),'Y',22,'Black',IRON); tube(soft([(0,-.01,.10),(0,-.14,.20),(0,-.34,.26),(0,-.50,.20),(0,-.535,.10)],8),.0085,'Black',IRON,12); N=len(here())
    lathe([(0,.060),(.020,.058),(.030,.030),(.050,.012),(.092,-.040),(.100,-.070),(.0975,-.070),(.090,-.041),(.048,.006),(0,.006)],(0,0,0),'Z',32,'Enamel',(.03,.085,.06),60); lathe([(0,.004),(.014,.002),(.030,-.025),(.026,-.050),(0,-.060)],(0,0,0),'Z',18,'Glow',(1.0,.66,.32),60); move(since(N),Matrix.Translation((0,-.545,.06))@Matrix.Rotation(-.42,4,'X'))
def pub_pane(): # gilt letters on the glass, read from the street
    pane((0,0,.98),3.76,1.94); words('ALES. WHISKEY. SUPPER',(0,-.0016,1.665),.230,'Gilt',(1,1,1),.0006); [box((0,-.0015,z),(2.5,.0008,.006),'Gilt',(1,1,1),0) for z in (1.545,1.785)]
def pub_pane_broken(): # teeth that stay in the frame, longest in the corners
    r=random.Random(8); W,H=3.76,1.94
    def side(a,b,n_,L):
        a,b,n_=Vector(a),Vector(b),Vector(n_); l=(b-a).length; d=(b-a)/l; t=0
        while t<l-.02:
            w=min(l-t,.07+r.random()*.26); e=min(t,l-t-w)/l; k=(.06+r.random()**1.4*.46*(1.75-3.2*e))*L; p,q=a+d*t,a+d*(t+w); m=lerp(p,q,.2+.6*r.random())+n_*k
            bm=bmesh.new(); bm.faces.new([bm.verts.new((v.x,0,v.y)) for v in (p,q,q+n_*(.012+.03*r.random()),m,p+n_*(.012+.03*r.random()))]); project(bm); apply(model.obj('shard',bm,'Clear',(1,1,1),20),'SOLIDIFY',thickness=.006,offset=0); t+=w
    x0,x1,z0,z1=-W/2,W/2,.01,.01+H
    side((x0,z0),(x1,z0),(0,1),1.0); side((x1,z0),(x1,z1),(-1,0),1.0); side((x1,z1),(x0,z1),(0,-1),1.1); side((x0,z1),(x0,z0),(1,0),1.0)
def pub_pane_side(): pane((0,0,.76),2.26,1.48)
run({k:v for k,v in list(globals().items()) if k.startswith('pub_') and callable(v)})
