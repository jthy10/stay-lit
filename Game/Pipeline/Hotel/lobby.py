"""Lobby, bar, ballroom and restaurant. Original work, built from code (see kit.py).
blender -b --factory-startup -P lobby.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from cloth import *
from rooms import shade, bulb, leg
CREAM=(.62,.55,.42)

def lounge(name):
    """a tub chair of the thirties: one fluted shell round a loose cushion"""
    fresh(31); R=.415; N=150; fl=17
    def way(t):
        a=math.radians(-48+276*t); c,s=math.cos(a),math.sin(a); k=(abs(c)**2.7+abs(s)**2.7)**(-1/2.7); return Vector((R*k*c,R*k*s+.0,0))
    S=[]
    for i in range(N+1):
        t=i/N; p=way(t); q=way(min(1,t+.004))-way(max(0,t-.004)); q.normalize(); n=Vector((-q.y,q.x,0))   # inwards
        up=.5-.5*math.cos(min(1,max(0,(t-.10)/.30))*pi) if t<.5 else .5-.5*math.cos(min(1,max(0,(.90-t)/.30))*pi); top=.585+.195*up
        e=min(1,min(t,1-t)/.035); e=math.sqrt(1-(1-e)**2)*.94+.06; f=abs(math.sin(t*fl*pi))**.55; T=.125; m=T/2; sec=[]
        P=[(0,.10),(0,.30),(0,top-.055),(.006,top-.025),(.022,top-.007),(.048,top)]+[(.075+.010*f,top-.004+.004*f),(.100+.018*f,top-.022+.006*f),(.112+.022*f,top-.055),(.108+.024*f,top-.16),(.104+.022*f,.42),(.100+.02*f,.30),(.10,.10)]
        for a,z in P: sec.append(p+n*(m+(a-m)*e)+Vector((0,0,z if z<.2 else .2+(z-.2)*(.94+.06*e))))
        S.append(sec)
    loft(S,'Velvet',smooth=60,swap=True)['soft']=1
    # cord along the outside of the top edge
    tube([s[2]+Vector((0,0,.002)) for s in S[2:-2]],.0045,'Velvet',n=7); 
    P=[way(i/60)*.995 for i in range(61)]; base=[(p.x,p.y) for p in P]; slab(base,.055,.05,'Walnut',bevel=.006); slab([(x*1.004,y*1.004) for x,y in base],.105,.012,'Brass',bevel=.003); slab([(x*.93,y*.93) for x,y in base],0,.056,'Black',bevel=.003)
    slab([(x*.80,y*.86-.03) for x,y in base],.117,.17,'Velvet',bevel=.01); cushion((0,-.075,.365),(.585,.635,.150),'Velvet',.34,.0045,corner=.22,seed=4); box((0,-.345,.215),(.56,.03,.17),'Velvet',bevel=.012,seg=3)
    finish(name)
def cafe_table(name):
    fresh(32); H=.75; lathe([(0,H-.026),(.345,H-.026),(.352,H-.022),(.355,H-.012),(.353,H-.003),(.346,H),(0,H)],n=64,mat='MarbleBlack'); lathe([(.352,H-.024),(.360,H-.024),(.361,H-.012),(.360,H-.004),(.353,H-.004),(.352,H-.024)],n=64,mat='Brass'); lathe([(0,H-.044),(.11,H-.044),(.24,H-.034),(.24,H-.026),(0,H-.026)],n=36,mat='Black')
    lathe([(0,.0),(.205,.0),(.212,.006),(.212,.020),(.198,.026),(.198,.036),(.150,.042),(.150,.052),(.085,.060),(.052,.075),(.040,.105),(.034,.14),(.034,.60),(.040,.63),(.060,.66),(.095,.70),(.11,.707),(0,.707)],n=44,mat='Black')
    for z,r in ((.031,.1995),(.047,.1515),(.142,.0355),(.60,.0355)): lathe([(r-.004,z-.004),(r+.001,z-.004),(r+.003,z),(r+.001,z+.004),(r-.004,z+.004),(r-.004,z-.004)],n=44,mat='Brass')
    for k in range(12): a=k*pi/6; tube([(.0345*math.cos(a),.0345*math.sin(a),.16),(.0345*math.cos(a),.0345*math.sin(a),.585)],.0042,'Black',n=6)
    finish(name)
def banquet_table(name):
    """a round table for ten under a cloth that reaches the floor; the folds come from the cloth solver"""
    fresh(33); R=.665; H=.750; L=1.425; ns,nr=108,30
    bm=bmesh.new(); bmesh.ops.create_cone(bm,cap_ends=True,segments=72,radius1=R,radius2=R,depth=.05); bmesh.ops.bevel(bm,geom=[e for e in bm.edges if e.calc_face_angle(0)>1],offset=.012,segments=3,affect='EDGES'); bmesh.ops.transform(bm,matrix=Matrix.Translation((0,0,H-.027)),verts=bm.verts); t=collide(plainobj('t',bm)); f=solid((0,0,-.05),(4,4,.1),0)
    bm=bmesh.new(); r=random.Random(5); c=bm.verts.new((0,0,H+.012)); V=[]
    for j in range(1,nr+1): q=L*j/nr; V.append([bm.verts.new((q*math.cos(2*pi*i/ns),q*math.sin(2*pi*i/ns),H+.012+r.uniform(0,.002)+.03*max(0,q-R)*math.sin(i*2*pi/ns*13+math.sin(i*.31)))) for i in range(ns)])
    for i in range(ns): bm.faces.new((c,V[0][i],V[0][(i+1)%ns]))
    for A,B in zip(V,V[1:]):
        for i in range(ns): bm.faces.new((A[i],B[i],B[(i+1)%ns],A[(i+1)%ns]))
    rest=[(v.co.x,v.co.y) for v in bm.verts]; o=plainobj('cloth',bm); g=o.vertex_groups.new(name='top'); g.add([i for i,p in enumerate(rest) if math.hypot(*p)<R*.93],1,'REPLACE')
    for v,p in zip(o.data.vertices,rest):
        if math.hypot(*p)<R*.93: v.co.z=H+.004
    settle(o,110,.25,.10,16,2.2,7,.008,'top',gap=.004)
    bm=bmesh.new(); bm.from_mesh(o.data); uv=bm.loops.layers.uv.verify(); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    for F in bm.faces:
        for l in F.loops: l[uv].uv=rest[l.vert.index]
    for q in (o,t,f): bpy.data.objects.remove(q,do_unlink=True)
    q=model.obj('linen',bm,'Linen',(1,1,1),75); q['soft']=1; apply(q,'SMOOTH',iterations=2,factor=.4); apply(q,'SOLIDIFY',thickness=.004,offset=-1)
    lathe([(0,H-.03),(R-.02,H-.03),(R-.01,H-.02),(R-.01,H-.006),(0,H-.006)],n=48,mat='Oak'); [tube([(x*.52,y*.52,.0),(x*.46,y*.46,H-.03)],.014,'Grey',n=8) for x,y in ((1,0),(-1,0),(0,1),(0,-1))]; finish(name)
def banquet_chair(name):
    fresh(34); W=.42; t=.0125
    for s in (-1,1):
        x=s*W/2; tube(soft([(x,-.235,.002),(x,-.215,.22),(x,-.205,.425)],4),t,'Gilt',n=10); tube(soft([(x,.265,.002),(x,.215,.24),(x,.195,.44),(x,.215,.66),(x*.97,.245,.84),(x*.80,.258,.915)],5),t,'Gilt',n=10); rod((x,-.205,.415),(x,.197,.415),t,'Gilt',n=10); rod((x,-.225,.20),(x,.225,.20),.008,'Gilt',n=8)
        for y in (-.235,.265): lathe([(0,0),(.016,0),(.017,.004),(.015,.03),(.0125,.032),(0,.032)],(x,y,0),'Z',12,'Black')
    tube(soft([(-W/2*.80,.258,.915),(-W/2*.42,.262,.936),(0,.263,.944),(W/2*.42,.262,.936),(W/2*.80,.258,.915)],5),t,'Gilt',n=10); rod((-W/2,-.205,.415),(W/2,-.205,.415),t,'Gilt'); rod((-W/2,.197,.415),(W/2,.197,.415),t,'Gilt'); rod((-W/2,-.222,.20),(W/2,-.222,.20),.008,'Gilt'); rod((-W/2,.205,.525),(W/2,.205,.525),.009,'Gilt')
    slab(rr(W+.01,.445,.06,5,0,-.005),.424,.012,'Black',bevel=.003); cushion((0,-.010,.472),(.445,.455,.078),'Burgundy',.40,.0045,corner=.17,seed=6)
    # padded back with a crown top
    S=[]; n=14
    for j in range(13):
        k=j/12; v=.5-.5*math.cos(pi*k); z=.56+.345*v; e=max(0,1-min(1,abs(2*v-1))**7)**.5; hw=(.188-.018*v)*(.86+.14*e); y=.214+.040*v**1.2; A=[]
        for i in range(n+1): u=2*i/n-1; A.append((hw*u,y-.006-.026*(1-u**6)*e,z+.016*(1-u*u)*v))
        for i in range(n,-1,-1): u=2*i/n-1; A.append((hw*u,y+.006+.010*(1-u**6)*e,z+.016*(1-u*u)*v))
        S.append(A)
    loft(S,'Burgundy',smooth=60)['soft']=1
    for s in (-1,1):
        for z,yy in ((.64,.2195),(.80,.2405)): rod((s*.18,yy,z),(s*.205,yy,z),.006,'Gilt',n=8)
    finish(name)
def outline(P,k=6): return [(p.x,p.y) for p in soft([(x,y,0) for x,y in P],k)]
def piano(name):
    """a grand of about six feet, lid down, keys bare; the player sits on the -Y side"""
    fresh(35); L='Lacquer'; y0=-.60
    C=outline([(.745,-.10),(.735,.02),(.66,.13),(.50,.22),(.34,.34),(.22,.52),(.12,.74),(-.02,.90),(-.20,.970),(-.42,.975),(-.62,.93),(-.72,.83),(-.745,.70)],5)
    body=[(.745,y0)]+C+[(-.745,y0)]; n=len(body)
    slab(body,.665,.285,L,bevel=.006)                              # rim
    slab([(x*.985,y*.985+.0) for x,y in body],.625,.042,L,bevel=.004)   # sounding frame underneath
    for x in (-.45,-.15,.15,.42): box((x,.10,.612),(.07,1.05 if x<.2 else .7,.05),L,bevel=.004)
    big=[(x*1.014,(y*1.012 if y>y0+.01 else y-.0)) for x,y in body]; rear=[(x,max(y,-.23)) for x,y in big]; rear=[p for i,p in enumerate(rear) if i==0 or p!=rear[i-1]]
    slab(rear,.953,.020,L,bevel=.007,seg=3); box((0,-.418,.963),(1.51,.366,.020),L,bevel=.007,seg=3); box((0,-.418,.984),(1.51,.366,.019),L,bevel=.007,seg=3) # front flap folded back once would lie here
    rod((-.74,-.232,.976),(.74,-.232,.976),.0045,'Brass',n=8); [box((-.757,y,.956),(.012,.09,.030),'Brass',bevel=.002) for y in (.0,.55)]
    # arms, key bed, slip, blocks and fall board
    for s in (-1,1):
        S=[[(s*(.745-.070*a),y,z) for a,z in ((0,.665),(0,h),(1,h),(1,.665))] for y,h in ((y0+.01,.950),(-.70,.945),(-.745,.915),(-.775,.865),(-.80,.825),(-.855,.808),(-.925,.800),(-.940,.785))]; o=loft(S,L,smooth=40); apply(o,'BEVEL',width=.004,segments=2,limit_method='ANGLE',angle_limit=.9)
        box((s*.640,-.825,.742),(.068,.19,.050),L,bevel=.006)
    box((0,-.775,.690),(1.36,.35,.050),L,bevel=.005); box((0,-.935,.727),(1.35,.022,.050),L,bevel=.005); box((0,-.645,.86),(1.35,.02,.185),L,bevel=.004,rot=(.10,0,0)); box((0,-.672,.762),(1.21,.012,.010),'Burgundy',bevel=.002); words('MERIDIAN',(0,-.6585,.845),.030,'Brass',deep=.0006,rot=(pi/2+.10,0,0))
    kw=1.206/52; xs=[-.603+kw*(i+.5) for i in range(52)]
    for i,x in enumerate(xs): box((x,-.848,.745),(kw-.0011,.150,.018),'Porcelain',bevel=.0014)
    box((0,-.722,.744),(1.206,.104,.0175),'Porcelain',bevel=0)
    for i in range(51):
        if (i%7) in (0,2,3,5,6): box((xs[i]+kw/2,-.722,.7585),(.0115,.096,.013),'Black',bevel=.002)
    # music desk folded down shows as its rail; legs, castors, lyre
    for x,y in ((-.60,-.55),(.60,-.55),(-.36,.66)):
        pot([(.085,.060,.060,.006,x,y),(.10,.075,.075,.008,x,y),(.16,.082,.082,.008,x,y),(.18,.070,.070,.006,x,y),(.55,.108,.108,.008,x,y),(.565,.135,.135,.01,x,y),(.63,.140,.140,.01,x,y)],L,k=2,smooth=30); castor((x,y,.088),.030,'Brass',.022,.7*x+1,'Brass')
    for s in (-1,1): tube(soft([(s*.05,-.36,.62),(s*.085,-.37,.48),(s*.05,-.385,.34),(s*.07,-.39,.20),(s*.085,-.395,.13)],4),.013,L,n=10,flat=1.); rod((s*.018,-.37,.62),(s*.018,-.392,.13),.006,'Brass',n=8); rod((s*.05,-.36,.16),(s*.10,.02,.60),.006,'Brass',n=8)
    box((0,-.40,.118),(.25,.12,.050),L,bevel=.008,seg=3); [tube(soft([(x,-.43,.105),(x,-.48,.098),(x,-.545,.070),(x,-.565,.066)],3),lambda t:.007+.006*max(0,t-.5),'Brass',n=10,flat=1.7) for x in (-.07,0,.07)]
    finish(name)
def floorlamp(name):
    fresh(36); lathe([(0,0),(.135,0),(.140,.006),(.140,.022),(.132,.028),(0,.028)],n=44,mat='MarbleBlack'); lathe([(0,.026),(.105,.026),(.105,.036),(.080,.040),(.080,.050),(.045,.056),(.024,.075),(.013,.11),(.013,.52),(.022,.526),(.024,.536),(.022,.546),(.012,.552),(.012,1.18),(.020,1.19),(.020,1.215),(.008,1.225),(.008,1.55),(0,1.55)],n=28,mat='Brass')
    for a in (0,2*pi/3,4*pi/3): d=Vector((math.cos(a),math.sin(a),0)); tube(soft([Vector((0,0,1.205)),d*.05+Vector((0,0,1.20)),d*.085+Vector((0,0,1.225)),d*.088+Vector((0,0,1.26))],4),.0055,'Brass',n=8); bulb((d.x*.088,d.y*.088,1.375),.030)
    shade(1.29,1.575,.220,.165,ribs=0,n=48); tube([(.05,.0,1.24),(.05,0,1.15)],.001,'Brass',n=5); lathe([(0,-.012),(.005,-.008),(.006,0),(.003,.008),(0,.009)],(.05,0,1.145),'Z',10,'Brass')
    tube(soft([(0,.135,.012),(.02,.17,.006),(.08,.195,.0045),(.14,.17,.0045)],5),.0032,'Black',n=6); finish(name)
def luggage_cart(name):
    fresh(37); W,D=1.10,.60; zb=.235
    slab(rr(W-.02,D-.02,.09,7),zb-.035,.030,'Walnut',bevel=.005); slab(rr(W-.07,D-.07,.07,7),zb-.006,.012,'Burgundy',bevel=.004); tube([(x,y,zb-.020) for x,y in rr(W-.018,D-.018,.09,7)],.0185,'Rubber',n=12,closed=True); tube([(x,y,zb+.006) for x,y in rr(W-.055,D-.055,.075,7)],.009,'Brass',n=10,closed=True)
    r=.0165
    for sx in (-1,1):
        for sy in (-1,1):
            x,y=sx*(W/2-.075),sy*(D/2-.065); tube(soft([(x,y,zb),(x,y,.70),(x,y,1.28),(x*.955,y*.94,1.46),(x*.80,y*.72,1.615),(x*.50,y*.36,1.725),(x*.17,y*.08,1.768)],6),r,'Brass',n=14); lathe([(.034,zb-.002),(.034,zb+.010),(.024,zb+.018),(.021,zb+.05),(.0165,zb+.055),(0,zb+.055)],(x,y,0),'Z',20,'Brass'); lathe([(.0166,-.012),(.021,-.008),(.021,.008),(.0166,.012),(0,.012)],(x,y,1.28),'Z',18,'Brass')
            castor((sx*(W/2-.14),sy*(D/2-.12),zb-.034),.088,'Brass',.036,(.4 if sx>0 else .15)+sy*.3,'Brass')
    tube([(-.30,0,1.772),(.30,0,1.772)],.0165,'Brass',n=14); [lathe([(0,-.020),(.022,-.012),(.026,0),(.022,.012),(0,.020)],(s*.302,0,1.772),'X',16,'Brass') for s in (-1,1)]
    lathe([(0,1.775),(.022,1.782),(.014,1.792),(.012,1.800),(.024,1.810),(.030,1.826),(.024,1.842),(.010,1.850),(0,1.852)],n=22,mat='Brass')
    # hanging rail and the low side rails
    rod((-.395,0,1.60),(.395,0,1.60),.012,'Brass',n=12); [rod((s*.395,-.17,1.60),(s*.395,.17,1.60),.010,'Brass',n=10) for s in (-1,1)]
    for sy in (-1,1): y=sy*(D/2-.065); rod((-(W/2-.075),y,.62),(W/2-.075,y,.62),.010,'Brass',n=10) if sy>0 else None
    for sx in (-1,1): x=sx*(W/2-.075); rod((x,-(D/2-.065),.62),(x,D/2-.065,.62),.010,'Brass',n=10)
    finish(name)
def umbrellas(name):
    fresh(38); R=.150; H=.50
    lathe([(0,.0),(R+.012,.0),(R+.015,.006),(R+.015,.024),(R,.030),(R,H-.02),(R+.008,H-.014),(R+.008,H-.002),(R+.002,H),(R-.006,H-.002),(R-.006,.034),(0,.034)],n=48,mat='Brass')
    for z in (.10,.14,.36,.40): lathe([(R-.002,z-.005),(R+.003,z-.005),(R+.005,z),(R+.003,z+.005),(R-.002,z+.005),(R-.002,z-.005)],n=48,mat='Black')
    for k in range(16): a=k*pi/8; box((R*math.cos(a)*1.008,R*math.sin(a)*1.008,.25),(.005,.012,.19),'Black',bevel=.0015,rot=(0,0,a))
    def brolly(x,y,lx,ly,mat,seed,crook='Walnut'):
        a=Vector((x,y,.045)); d=(Vector((lx,ly,.62))-a).normalized(); M=Matrix.Translation(a)@Vector((0,0,1)).rotation_difference(d).to_matrix().to_4x4(); r=random.Random(seed); S=[]; n=48
        for z,q in ((.055,.006),(.07,.011),(.16,.019),(.30,.027),(.42,.030),(.45,.031),(.50,.021),(.515,.012),(.52,.007)):
            S.append([(lambda w:(w*math.cos(t),w*math.sin(t),z))(q*(1+.26*math.sin(8*(t+z*2.4))+.06*math.sin(3*t+seed))) for t in [i*2*pi/n for i in range(n)]])
        q=[loft(S,mat,smooth=50),rod((0,0,0),(0,0,.06),.0032,'Plated',n=8),rod((0,0,.51),(0,0,.565),.0048,'Plated',n=8),lathe([(.0225,.375),(.0325,.375),(.0335,.385),(.0325,.395),(.0225,.395),(.0225,.375)],(0,0,0),'Z',20,mat),tube(soft([(0,0,.555),(0,0,.625),(0,.008,.655),(0,.030,.672),(0,.056,.660),(0,.064,.632)],5),.0085,crook,n=10)]; q[0]['soft']=1
        move(q,M@Matrix.Rotation(seed*1.9,4,'Z'))
    brolly(-.05,.02,-.085,.05,'Black',1); brolly(.05,.04,.095,.06,'Burgundy',2); brolly(.02,-.06,.03,-.105,'Black',3,'Oak'); finish(name)
ALL=dict(h_lounge=lounge,h_cafe_table=cafe_table,h_banquet_table=banquet_table,h_banquet_chair=banquet_chair,h_piano=piano,h_floorlamp=floorlamp,h_luggage_cart=luggage_cart,h_umbrellas=umbrellas)
if __name__=='__main__': run(ALL)
