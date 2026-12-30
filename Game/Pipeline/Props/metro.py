"""Model the fittings of the subway terminal: original work, built from code with the tools in model.py.
blender -b --factory-startup -P metro.py -- <output folder> [only,these]
Fronts face -Y here, which is +Y in the game. The buffer and the trolley face +X. Slots and vertex
colour are as in model.py: Paint takes a tint per copy, Dark is black plastic or old iron."""
import bpy, math, os, random, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from model import fresh, box, lathe, tube, loft, cut, move, dent, obj, finish, pi, out, only
from mathutils import Matrix, Vector
STEEL=(.40,.41,.40); IRON=(.055,.052,.05); BRASS=(.42,.29,.10); WOOD=(.17,.095,.05); CREAM=(.56,.50,.38); GREEN=(.045,.12,.085); OX=(.20,.03,.025); MUSTARD=(.55,.34,.06)

def words(t,c,size,mat='Fabric',tint=CREAM,deep=.0015,rot=(pi/2,0,0),align='CENTER'):
    """raised letters; upright and facing -Y unless turned"""
    k=bpy.data.curves.new('w','FONT'); k.body=t; k.size=size; k.align_x=align; k.align_y='CENTER'; k.extrude=deep; k.resolution_u=2; k.space_character=1.06
    o=bpy.data.objects.new('w',k); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update()
    me=bpy.data.meshes.new_from_object(o); bpy.data.objects.remove(o,do_unlink=True)
    import bmesh
    bm=bmesh.new(); bm.from_mesh(me); q=obj('words',bm,mat,tint,30)
    move([q],Matrix.Translation(c)@Matrix.Rotation(rot[2],4,'Z')@Matrix.Rotation(rot[1],4,'Y')@Matrix.Rotation(rot[0],4,'X')); return q
def bolts(points,r=.011,axis='Y',tint=STEEL,flip=False):
    s=-1 if flip else 1
    for p in points: lathe([(r,0),(r,s*.006),(r*.55,s*.010),(0,s*.010)],p,axis,6,'Chrome',tint,20)
def louvre(x,y,z,w,h,n,tint=(.03,.03,.03)):
    """a row of pressed slats on a front face"""
    box((x,y+.004,z),(w,.006,h),'Dark',tint,0)
    for k in range(n): box((x,y-.004,z-h/2+(k+.5)*h/n),(w,.016,h/n*.42),'Paint',(.9,.9,.9),.002,(.6,0,0))
def screw_row(x0,x1,y,z,n): bolts([(x0+(x1-x0)*k/(n-1),y,z) for k in range(n)],.007)

def soft(P,k=5):
    """the same path with its corners rounded, for cords, hoses and scrolls"""
    P=[Vector(p) for p in P]; Q=[]
    for i in range(len(P)-1):
        a,b,c,d=P[max(i-1,0)],P[i],P[i+1],P[min(i+2,len(P)-1)]
        for j in range(k): t=j/k; Q.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return Q+[P[-1]]
def turnstile(n):
    """waist-high three-arm turnstile; people pass along Y on the side of its arms (+X)"""
    fresh(); P=(.62,.62,.58)
    # cabinet with a rounded nose at both ends
    prof=lambda z,g: [(sx*(.135+g)*(1 if abs(sy)<.9 else .55),(sy*(.56+g))) for sx,sy in ((-1,-.86),(-1,.86),(-.45,1),(.45,1),(1,.86),(1,-.86),(.45,-1),(-.45,-1))]
    rings=[[(x,y,z) for x,y in prof(z,g)] for z,g in ((.03,.0),(.05,.008),(.84,.008),(.86,.014),(.93,.014),(.955,-.004))]
    loft(rings,'Chrome',STEEL,ring=True,smooth=25)
    box((0,0,.02),(.33,1.20,.04),'Dark',IRON,.008); bolts([(sx*.145,sy*.52,.04) for sx in (-1,1) for sy in (-1,1)],.013,'Z')
    for s in (-1,1):
        box((s*.145,0,.42),(.006,.86,.58),'Paint',P,.003); screw_row_pts=[(s*.149,y,z) for y in (-.40,.40) for z in (.16,.68)]; bolts(screw_row_pts,.008,'X',STEEL,s<0)
        box((s*.149,.24,.60),(.004,.10,.06),'Dark',IRON,.001)
    # hub and arms, leaning so that one lies across the way
    hub=(.15,0,.80); d=Vector((1,0,-.62)).normalized()
    m=Matrix.Translation(hub)@Vector((0,0,1)).rotation_difference(d).to_matrix().to_4x4()
    move([lathe([(.085,-.04),(.085,.01),(.070,.045),(.045,.06),(0,.064)],(0,0,0),'Z',28,'Chrome',(.30,.30,.29))],m)
    e=Vector((0,0,1)).rotation_difference(d); across=Vector((1,0,0)); across=(across-d*across.dot(d)).normalized(); side=d.cross(across)
    for k in range(3):
        a=k*2*pi/3; way=(across*math.cos(a)+side*math.sin(a))*.80+d*.60; way.normalize(); s=Vector(hub)+d*.03; end=s+way*(.53 if k!=1 else .50)
        if k==1: tube([s,s+way*.25,s+way*.40+Vector((0,.05,-.05)),end+Vector((0,.12,-.10))],.019,'Chrome',(.44,.44,.42),12)
        else: tube([s,end],.019,'Chrome',(.44,.44,.42),12)
        if k!=1: lathe([(.0,0),(.021,.002),(.021,.05),(0,.056)],end,'Z',12,'Rubber',(.02,.02,.02))
    # token slot, counter window, arrow plate
    box((0,-.47,.965),(.16,.20,.05),'Paint',P,.012,(.22,0,0)); box((.0,-.50,.995),(.07,.05,.012),'Chrome',BRASS,.004,(.22,0,0)); box((.0,-.505,1.004),(.036,.006,.004),'Dark',(.005,.005,.005),0,(.22,0,0))
    box((-.02,.10,.962),(.10,.16,.016),'Dark',IRON,.004); box((-.02,.10,.972),(.07,.12,.004),'Glass',(.10,.12,.11),.001)
    for y,t in ((-.575,(.05,.22,.08)),(.575,(.34,.03,.02))): lathe([(.034,-.004),(.040,0),(.034,.004),(0,.005)] if y>0 else [(.034,.004),(.040,0),(.034,-.004),(0,-.005)],(0,y,.76),'Y',20,'Lamp',t)
    words('TOKEN',(0,-.366,.972),.034,'Fabric',CREAM,.001,(.10,0,0)); finish(n,True)

def ticket_machine(n):
    fresh(); W,D,H=.90,.66,1.88; y=-D/2
    b=box((0,.02,H/2+.03),(W,D-.04,H-.06),'Paint',(.86,.86,.84),.03,seg=3); box((0,.03,.04),(W-.06,D-.10,.08),'Dark',IRON,.005)
    cut(b,[box((-.13,y,1.32),(.46,.10,.36),'Dark',(.01,.01,.01),.01),box((-.05,y,.44),(.52,.24,.17),'Dark',(.01,.01,.01),.02)])
    box((0,y-.004,1.72),(.84,.02,.20),'Paint',(.20,.035,.03),.006); words('TICKETS',(0,y-.017,1.725),.125)
    box((0,y-.003,1.60),(.86,.016,.025),'Fabric',MUSTARD,.003)
    box((-.13,y+.030,1.32),(.44,.01,.34),'Glass',(.018,.024,.022),.0); [tube(p,.0035,'Fabric',(.26,.27,.26),4) for p in ([(-.13,y+.022,1.33),(-.30,y+.022,1.46)],[(-.13,y+.022,1.33),(.02,y+.022,1.42)],[(-.13,y+.022,1.33),(-.06,y+.022,1.17)],[(-.13,y+.022,1.33),(-.28,y+.022,1.21)])]
    for a in range(4): box((-.13+(-.235,.235,0,0)[a],y-.002,1.32+(0,0,-.185,.185)[a]),(.02 if a<2 else .49,.018,.39 if a<2 else .02),'Chrome',STEEL,.004)
    for r in range(5):
        for c in range(3):
            if (r,c) in ((1,2),(4,0)): box((.23+c*.075,y+.02,1.47-r*.062),(.05,.01,.04),'Dark',(.008,.008,.008),0); continue
            box((.23+c*.075,y-.012,1.47-r*.062),(.056,.03,.044),'Chrome',(.35,.35,.33),.005)
    box((.30,y-.006,1.02),(.20,.02,.12),'Chrome',STEEL,.005); box((.30,y-.018,1.02),(.10,.006,.010),'Dark',(.004,.004,.004),0); box((.30,y-.006,.86),(.20,.02,.10),'Chrome',STEEL,.005); box((.30,y-.018,.865),(.13,.008,.022),'Dark',(.004,.004,.004),0)
    words('COINS',(.30,y-.008,1.10),.032,tint=(.05,.05,.05)); words('NOTES',(.30,y-.008,.935),.032,tint=(.05,.05,.05)); box((-.18,y-.004,.96),(.38,.014,.24),'Fabric',(.42,.38,.27),.002)
    for k in range(5): box((-.20,y-.012,1.04-k*.036),(.30-.05*(k%3),.003,.009),'Fabric',(.07,.065,.06),0)
    # delivery bin with a flap that someone has bent, and the service door round it
    f=box((-.05,y-.012,.475),(.50,.012,.10),'Glass',(.05,.055,.05),.003,(-.35,0,.03)); box((-.05,y+.13,.44),(.50,.01,.16),'Dark',(.012,.012,.012),0)
    for s in (-1,1): box((s*.415,y-.004,.66),(.006,.01,1.10),'Dark',(.02,.02,.02),0)
    box((.36,y-.012,.66),(.035,.025,.10),'Chrome',STEEL,.006); lathe([(.016,0),(.016,-.016),(0,-.018)],(.36,y-.022,.64),'Y',14,'Chrome',BRASS)
    louvre(0,y+.001,.20,.60,.14,6); dent(b,(.42,y,.30),.30,.05,(-.4,1,0)); dent(b,(-.45,-.1,1.0),.26,.03,(1,0,0))
    tube([(.33,.31,1.85),(.33,.31,1.88)],.025,'Dark',IRON,10); finish(n,True)

def subway_bench(n):
    """a slatted oak platform bench with iron arms between the seats"""
    fresh(); r=random.Random(7); L=2.40
    for x in (-1.12,-.375,.375,1.12):
        tube([(x,-.21,0),(x,-.20,.20),(x,-.23,.40),(x,-.20,.43)],.021,'Dark',IRON,8); tube([(x,.20,0),(x,.17,.22),(x,.16,.42),(x,.22,.62),(x,.25,.85)],.021,'Dark',IRON,8); tube([(x,-.22,.405),(x,.17,.40)],.019,'Dark',IRON,8); tube([(x,-.20,.17),(x,.18,.17)],.012,'Dark',IRON,6)
        for y in (-.21,.20): box((x,y,.008),(.09,.07,.016),'Dark',IRON,.004)
        tube([(x,-.22,.42),(x,-.225,.58),(x,-.19,.645),(x,-.05,.655),(x,.10,.645),(x,.215,.60)],.015,'Dark',IRON,8)
    for k in range(5):
        if k==0: # a front slat that has snapped
            for a,b,t in ((-1.2,.18,0),(.46,1.2,.03)): box(((a+b)/2,-.215,.436),(b-a,.075,.030),'Fabric',WOOD,.006,(0,t,0))
            continue
        c=r.uniform(.8,1.15); box((0,-.215+k*.088,.436+(.004 if k in (1,4) else 0)-(.006 if k==2 else 0)),(L,.075,.030),'Fabric',tuple(v*c for v in WOOD),.006,(0,r.uniform(-.002,.002),0))
    for k in range(4): c=r.uniform(.75,1.1); z=.54+k*.088; box((0,.165+(z-.42)*.17,z),(L,.026,.072),'Fabric',tuple(v*c for v in WOOD),.006,(-.17,0,r.uniform(-.002,.002)))
    for x in (-1.12,-.375,.375,1.12): bolts([(x,.143+(.54+k*.088-.42)*.17,.54+k*.088) for k in range(4)],.007,'Y',(.2,.19,.17),True)
    finish(n,True)

def rail_buffer(n):
    """end of the line: a braced buffer stop on its own two rails, facing +X"""
    fresh(); red=(.42,.035,.025)
    for s in (-1,1):
        y=s*.7175; box((-.05,y,.012),(1.62,.13,.024),'Dark',(.10,.05,.03),.004); box((-.05,y,.075),(1.62,.02,.11),'Dark',(.10,.05,.03),.003); box((-.05,y,.142),(1.62,.068,.036),'Chrome',(.26,.23,.20),.010)
        # upright and raking struts, made of channel
        for a,b,w in (((.30,y,.15),(.30,y,1.14),.14),((-.74,y,.16),(.27,y,1.00),.12),((-.30,y,.16),(.27,y,.62),.10)):
            A,B=Vector(a),Vector(b); d=B-A; ang=math.atan2(d.x,d.z); c=(A+B)/2
            for q,sz in ((0,(.016,w*.86,d.length)),(-.05,(.10,.014,d.length)),(.05,(.10,.014,d.length))): o=box((0,q if q else 0,0),sz,'Paint',(.32,.32,.31),.003); move([o],Matrix.Translation(c)@Matrix.Rotation(ang,4,'Y'))
        box((-.76,y,.19),(.16,.16,.07),'Dark',IRON,.008); box((.30,y,.19),(.22,.17,.07),'Dark',IRON,.008); bolts([(.24,y+t*.06,.225) for t in (-1,1)]+[(-.80,y+t*.055,.225) for t in (-1,1)],.014,'Z')
        lathe([(.0,-.02),(.09,-.02),(.09,.06),(.065,.08),(.065,.17),(.175,.185),(.185,.20),(.17,.225),(0,.24)],(.40,y*.92,.93),'X',28,'Paint',(.16,.16,.155));
    bm=box((.36,0,.93),(.10,2.46,.30),'Paint',red,.012)
    for k in range(5): box((.413,-1.0+k*.5,.93),(.004,.16,.29),'Fabric',(.60,.55,.45),.001,(.5,0,0))
    dent(bm,(.41,.35,.95),.5,.05,(-1,0,0)); tube([(.30,-.72,.45),(.30,.72,.45)],.03,'Paint',(.3,.3,.3),10); tube([(-.30,-.72,.22),(-.30,.72,.22)],.026,'Paint',(.3,.3,.3),10)
    box((.36,0,1.17),(.05,.05,.20),'Dark',IRON,.005); lathe([(0,-.05),(.085,-.05),(.09,0),(.09,.03),(.075,.05),(0,.055)],(.37,0,1.33),'X',22,'Dark',IRON); lathe([(.066,.05),(.060,.066),(0,.075)],(.37,0,1.33),'X',22,'Lamp',(.45,.02,.015))
    for x in (-.62,-.05,.55): box((x,0,-.03),(.24,2.5,.10),'Fabric',(.10,.075,.055),.015)
    finish(n,True)

def signal_head(n):
    """three-lamp tunnel signal on its post, with ladder rungs, a trip arm and a number plate"""
    fresh(); tube([(0,.05,0),(0,.05,2.02)],.045,'Paint',(.34,.35,.34),14); lathe([(.15,0),(.15,.02),(.07,.03),(.06,.10),(0,.10)],(0,.05,0),'Z',20,'Dark',IRON); bolts([(math.cos(a)*.115,.05+math.sin(a)*.115,.02) for a in (pi/4,3*pi/4,5*pi/4,7*pi/4)],.014,'Z')
    box((0,.02,1.98),(.30,.17,.98),'Paint',(.10,.10,.10),.03,seg=3); box((0,-.072,1.98),(.27,.012,.94),'Dark',(.02,.02,.02),.004)
    for k,t in enumerate(((.03,.20,.09),(.40,.25,.02),(.42,.02,.015))):
        z=1.69+k*.29; lathe([(.105,.0),(.115,-.02),(.100,-.03),(.090,-.012)],(0,-.074,z),'Y',28,'Dark',(.03,.03,.03)); lathe([(.092,-.004),(.07,-.022),(.035,-.032),(0,-.034)],(0,-.074,z),'Y',24,'Lamp',t)
        a=[pi*(-.08+1.16*j/14) for j in range(15)]; loft([[(math.cos(v)*.113*(1-.06*q),-.085-.20*q*(1 if 0<=v<=pi else .5),z+math.sin(v)*.113) for v in a] for q in (0,.5,1)]+[[(math.cos(v)*.105*(1-.06*q),-.085-.20*q*(1 if 0<=v<=pi else .5),z+math.sin(v)*.105) for v in a] for q in (1,.5,0)],'Dark',(.025,.025,.025),cap=False)
    box((0,-.01,1.36),(.24,.02,.16),'Paint',(.85,.83,.76),.004); words('H 14',(0,-.024,1.36),.085,tint=(.03,.03,.03))
    for k in range(6): tube([(-.17,.09,.35+k*.29),(.17,.09,.35+k*.29)],.010,'Dark',IRON,6)
    for s in (-1,1): tube([(s*.17,.09,.15),(s*.17,.09,1.90)],.012,'Dark',IRON,6)
    box((.10,.08,.62),(.20,.16,.30),'Paint',(.30,.31,.30),.012); tube([(.06,.07,.77),(.05,.09,1.1),(.03,.11,1.5)],.014,'Rubber',(.02,.02,.02),8); finish(n,True)

def payphone_wall(n):
    """a wall telephone between two steel wings, its handset left hanging"""
    fresh(); box((0,.17,.50),(.62,.03,.98),'Paint',(.12,.17,.27),.008)
    for s in (-1,1): w=box((s*.30,-.01,.53),(.022,.36,.88),'Paint',(.12,.17,.27),.010); cut(w,[box((s*.30,-.20,.10),(.1,.24,.34),'Paint',(1,1,1),0,(.7,0,0))])
    box((0,-.01,.975),(.622,.36,.05),'Paint',(.12,.17,.27),.012); box((0,-.194,.985),(.56,.008,.07),'Fabric',(.55,.50,.40),.002); words('TELEPHONE',(0,-.200,.985),.062,tint=(.05,.08,.15))
    b=box((-.03,.085,.55),(.27,.14,.52),'Chrome',(.27,.27,.26),.018,seg=3); y=.012
    for r in range(4):
        for c in range(3): box((-.055+c*.043,y-.006,.60-r*.043),(.031,.016,.030),'Chrome',(.45,.45,.43),.005)
    box((-.012,y-.003,.70),(.19,.008,.07),'Fabric',(.46,.42,.30),.001); box((.07,y-.004,.60),(.045,.012,.09),'Chrome',STEEL,.004); box((.07,y-.012,.62),(.005,.006,.034),'Dark',(.003,.003,.003),0)
    box((.05,y-.002,.37),(.085,.014,.075),'Chrome',STEEL,.006); box((.05,y-.012,.365),(.060,.008,.045),'Dark',(.006,.006,.006),.002)
    box((-.13,y-.012,.71),(.05,.05,.035),'Dark',(.02,.02,.02),.008); tube([(-.13,y-.045,.70),(-.13,y-.05,.735)],.008,'Chrome',STEEL,8)
    # armoured cord down to a handset that swings below the shelf line
    c=[(-.11,.0,.32),(-.12,-.05,.24),(-.10,-.09,.14),(-.04,-.10,.09),(.02,-.09,.12)]; tube(soft(c),.0065,'Chrome',(.30,.30,.28),8)
    h=[tube([(-.10,0,0),(-.05,0,.022),(.05,0,.022),(.10,0,0)],.016,'Rubber',(.018,.018,.018),12)]+[lathe([(0,-.018),(.028,-.018),(.032,-.004),(.022,.014),(0,.016)],(s*.10,0,-.008),'Z',18,'Rubber',(.018,.018,.018)) for s in (-1,1)]
    move(h,Matrix.Translation((.025,-.09,.21))@Matrix.Rotation(1.42,4,'Y')); box((0,.05,.262),(.56,.22,.018),'Chrome',STEEL,.005); finish(n,True)

def token_booth(n):
    """the clerk's booth: panelled oak and iron below, brass grilles and cracked glass above"""
    fresh(); W,D,H=2.40,1.80,2.50; g=(.75,.78,.74); hx,hy=W/2,D/2
    box((0,0,.06),(W,D,.12),'Dark',(.06,.055,.05),.012); box((0,0,.16),(W-.12,D-.12,.03),'Fabric',(.10,.08,.06),.003)
    for sx in (-1,1):
        for sy in (-1,1): box((sx*(hx-.06),sy*(hy-.06),1.24),(.12,.12,2.26),'Paint',g,.014)
    def side(L,m,front=False,door=False):
        Q=[]
        Q+=[box((0,0,.61),(L-.22,.05,.98),'Paint',g,.004)]
        k=int((L-.2)/.42)
        for i in range(k):
            x=-(L-.24)/2+(i+.5)*(L-.24)/k; Q+=[box((x,-.028,.61),((L-.24)/k-.07,.012,.74),'Paint',g,.008),box((x,-.036,.61),((L-.24)/k-.15,.010,.62),'Paint',(.62,.65,.61),.010)]
        Q+=[box((0,-.03,1.10),(L-.20,.10,.05),'Fabric',WOOD,.010),box((0,0,1.98),(L-.2,.07,.10),'Paint',g,.010)]
        k=3 if L>2 else 2
        for i in range(k+1): Q.append(box((-(L-.24)/2+i*(L-.24)/k,0,1.54),(.045,.05,.82),'Paint',g,.006))
        for i in range(k):
            x=-(L-.24)/2+(i+.5)*(L-.24)/k; w=(L-.24)/k-.045
            if front and i==1: # ticket window: brass bars and a scooped tray
                for j in range(9): Q.append(tube([(x-w/2+(j+.5)*w/9,0,1.30),(x-w/2+(j+.5)*w/9,0,1.93)],.007,'Chrome',BRASS,8))
                for z in (1.32,1.62): Q.append(box((x,0,z),(w,.018,.022),'Chrome',BRASS,.003))
                Q+=[box((x,-.10,1.135),(.46,.26,.022),'Chrome',BRASS,.006),lathe([(.12,-.02),(.12,0),(.10,0),(.06,-.014),(0,-.018)],(x,-.12,1.158),'Z',24,'Chrome',(.33,.23,.08))]
            elif front and i==2: # smashed: only teeth left in the frame
                for a,b,c in (((-w/2,1.14),(-w/2,1.52),(-w/2+.17,1.18)),((w/2,1.93),(w/2,1.50),(w/2-.12,1.86)),((-w/2,1.93),(-w/2+.20,1.93),(-w/2+.03,1.74)),((w/2-.24,1.13),(w/2,1.13),(w/2-.02,1.36))):
                    Q.append(loft([[(x+p[0],q,p[1]) for p in (a,b,c)] for q in (-.003,.003)],'Glass',(.10,.13,.12),ring=True))
            else: Q.append(box((x,0,1.54),(w,.008,.80),'Glass',(.09,.115,.105),0))
        if door: Q+=[box((.30,-.045,1.02),(.05,.03,.14),'Chrome',BRASS,.006),lathe([(.0,-.05),(.026,-.045),(.028,-.03),(.012,-.02),(.012,0)],(.30,-.05,1.02),'Y',16,'Chrome',BRASS)]
        move(Q,m)
    side(W,Matrix.Translation((0,-hy+.05,0)),True); side(W,Matrix.Translation((0,hy-.05,0))@Matrix.Rotation(pi,4,'Z'),False,True)
    for s in (-1,1): side(D,Matrix.Translation((s*(hx-.05),0,0))@Matrix.Rotation(s*pi/2,4,'Z'))
    box((0,0,2.10),(W+.10,D+.10,.16),'Paint',g,.02); box((0,0,2.22),(W+.20,D+.20,.08),'Paint',(.62,.65,.61),.03,seg=3); box((0,0,2.32),(W-.1,D-.1,.14),'Paint',g,.04)
    box((0,-hy-.075,2.12),(1.30,.04,.22),'Fabric',OX,.008); words('TOKENS',(0,-hy-.098,2.12),.17,'Fabric',(.62,.50,.24),.004)
    # inside: counter, till drawers, stool, a lamp on its cord
    box((0,-.52,.98),(2.1,.50,.04),'Fabric',WOOD,.008); [box((-.7+k*.7,-.31,.80),(.60,.03,.26),'Fabric',(.13,.075,.04),.006) for k in range(3)]; lathe([(.02,.12),(.02,.62),(.17,.63),(.17,.67),(0,.68)],(.35,.10,0),'Z',20,'Fabric',(.09,.05,.03)); lathe([(.16,.12),(.16,.14),(.02,.16)],(.35,.10,0),'Z',20,'Dark',IRON)
    tube([(.0,-.1,2.02),(.0,-.1,1.86)],.005,'Rubber',(.02,.02,.02),6); lathe([(.02,.12),(.035,.08),(.15,.0),(.145,-.004),(.03,.07)],(0,-.1,1.74),'Z',24,'Paint',(.05,.16,.10)); lathe([(0,-.03),(.03,-.015),(.028,.02),(.015,.05)],(0,-.1,1.77),'Z',14,'Lamp',(.50,.40,.24)); finish(n,True)

def relay_rack(n):
    """interlocking relays in glass-fronted cases, wires everywhere"""
    fresh(); r=random.Random(3)
    for sx in (-1,1):
        for y in (-.20,.20): box((sx*.375,y,1.05),(.04,.04,2.10),'Paint',(.55,.60,.55),.004)
    for z in (.04,.42,.80,1.18,1.56,2.07): box((0,0,z),(.76,.44,.03),'Paint',(.55,.60,.55),.004)
    box((0,.20,1.05),(.72,.012,2.0),'Dark',(.03,.03,.03),0); G=[(.42,.05),(.80,.05),(1.18,.05),(1.56,.05)]
    for z,_ in G:
        for k in range(5):
            x=-.288+k*.144
            if r.random()<.12: tube(soft([(x,-.05,z+.03),(x+.03,-.18,z+.0),(x+.02,-.24,z-.15),(x+.05,-.23,z-.26)]),.005,'Rubber',(.30,.05,.03),6); continue
            box((x,-.06,z+.145),(.118,.26,.235),'Dark',(.035,.033,.03),.008); box((x,-.193,z+.155),(.095,.010,.150),'Glass',(.12,.13,.11),.003); box((x,-.186,z+.155),(.060,.012,.090),'Chrome',(.38,.20,.10),.004)
            box((x,-.195,z+.052),(.070,.006,.024),'Fabric',CREAM,0); bolts([(x-.048,-.192,z+.25),(x+.048,-.192,z+.25)],.006,'Y',BRASS,True)
        for k in range(14): x=-.33+k*.05; tube([(x,-.12,z-.016),(x+r.uniform(-.02,.02),-.17-r.random()*.03,z-.05),(x+r.uniform(-.05,.05),-.15,z-.09)],.004,'Rubber',r.choice([(.30,.04,.03),(.04,.05,.05),(.38,.28,.05),(.05,.12,.20)]),5)
    for k in range(8): box((-.29+k*.083,-.14,.20),(.05,.10,.20),'Dark',(.05,.045,.04),.006); bolts([(-.29+k*.083,-.14,.30)],.011,'Z',BRASS)
    for k in range(6): x=.30+k*.012; tube([(x,-.215,2.04),(x+.01,-.225,1.3),(x-.02,-.23,.5),(x,-.20,.08)],.0055,'Rubber',(.03,.03,.03),6)
    for z in (.7,1.45): box((.33,-.235,z),(.10,.012,.02),'Chrome',STEEL,.002)
    box((-.1,-.226,2.07),(.44,.012,.075),'Fabric',(.50,.46,.34),.002); words('TRACK A - B',(-.1,-.234,2.07),.052,tint=(.04,.04,.04)); finish(n,True)

def pump_set(n):
    """a drainage pump: motor and volute on one bed, flanged pipes, a gate valve and gauge"""
    fresh(); body=(.75,.80,.78); box((0,0,.06),(1.50,.62,.12),'Fabric',(.26,.255,.24),.02); [box((0,s*.20,.15),(1.36,.08,.06),'Dark',IRON,.006) for s in (-1,1)]
    lathe([(0,-.36),(.10,-.36),(.19,-.33),(.20,-.28),(.20,.24),(.17,.28),(.08,.30),(.05,.36),(0,.36)],(-.36,0,.42),'X',32,'Paint',body)
    for k in range(18):
        a=k*2*pi/18; o=box((-.38,0,.205),(.46,.010,.035),'Paint',body,.003); move([o],Matrix.Translation((0,0,.42))@Matrix.Rotation(a,4,'X'))
    lathe([(.0,-.03),(.215,-.03),(.215,.03),(0,.04)],(-.69,0,.42),'X',28,'Dark',IRON); box((-.36,0,.68),(.20,.16,.12),'Paint',body,.012); tube(soft([(-.36,-.08,.68),(-.36,-.20,.66),(-.40,-.28,.40),(-.46,-.30,.13)]),.014,'Rubber',(.02,.02,.02),8); [box((-.36+s*.18,0,.20),(.10,.36,.05),'Paint',body,.006) for s in (-1,1)]
    tube([(-.02,0,.42),(.16,0,.42)],.028,'Chrome',STEEL,14); lathe([(.0,-.04),(.075,-.04),(.075,-.004),(.085,-.004),(.085,.004),(.075,.004),(.075,.04),(0,.04)],(.05,0,.42),'X',20,'Dark',IRON)
    # volute: a spiral that grows into the outlet
    V=[]
    for k in range(25):
        a=k/24*2*pi; r=.075+.055*k/24; c=Vector((.34,math.cos(a+pi)*.155,.42+math.sin(a+pi)*.155)); u=Vector((0,math.cos(a+pi),math.sin(a+pi))); V.append([tuple(c+u*r*math.cos(t)+Vector((1,0,0))*r*1.05*math.sin(t)) for t in [j*2*pi/14 for j in range(14)]])
    loft(V,'Paint',body,ring=True,smooth=50); lathe([(0,-.11),(.15,-.10),(.16,.10),(.10,.12),(.10,.20),(.155,.20),(.155,.235),(0,.235)],(.34,0,.42),'X',28,'Paint',body)
    F=lambda c,ax: (lathe([(0,-.018),(.15,-.018),(.15,.018),(0,.018)],c,ax,26,'Paint',body),bolts([tuple(Vector(c)+(Vector((math.cos(a)*.122,math.sin(a)*.122,.018)) if ax=='Z' else Vector((.018,math.cos(a)*.122,math.sin(a)*.122)))) for a in [k*pi/4 for k in range(8)]],.013,ax))
    tube([(.34,-.22,.42),(.34,-.22,.72)],.085,'Paint',body,20); F((.34,-.22,.60),'Z'); F((.34,-.22,.74),'Z'); lathe([(.09,0),(.13,.04),(.13,.15),(.09,.19)],(.34,-.22,.755),'Z',22,'Paint',(.62,.66,.64)); F((.34,-.22,.96),'Z'); tube([(.34,-.22,.96),(.34,-.22,1.10)],.085,'Paint',body,20)
    tube([(.34,-.33,.85),(.34,-.44,.85)],.016,'Chrome',STEEL,10); w=[(.34+math.cos(a)*.13,-.44,.85+math.sin(a)*.13) for a in [k*2*pi/22 for k in range(22)]]; tube(w,.012,'Paint',(.45,.04,.03),8,True); [tube([(.34,-.44,.85),(.34+math.cos(a)*.13,-.44,.85+math.sin(a)*.13)],.008,'Paint',(.45,.04,.03),6) for a in (0,pi/2,pi,3*pi/2)]
    tube([(.57,0,.42),(.74,0,.42)],.085,'Paint',body,20); F((.62,0,.42),'X'); F((.735,0,.42),'X'); tube([(.34,.12,.55),(.34,.20,.72)],.012,'Chrome',BRASS,8); lathe([(0,.0),(.058,.0),(.062,-.03),(.052,-.034),(.05,-.026),(0,-.026)],(.34,.20,.77),'Y',22,'Chrome',BRASS); lathe([(.05,0),(0,-.001)],(.34,.173,.77),'Y',20,'Fabric',(.55,.52,.42)); tube([(.34,.170,.77),(.31,.170,.80)],.003,'Dark',(.01,.01,.01),4); finish(n,True)

def track_trolley(n):
    """the maintenance crew's motor trolley, the last thing on these rails that still runs. Faces +X, stands on the rail tops"""
    fresh(); r=random.Random(11); y_=(.95,.66,.13)
    for x in (-.95,.95):
        tube([(x,-.80,.20),(x,.80,.20)],.035,'Chrome',(.22,.21,.20),14)
        for s in (-1,1):
            lathe([(0,-.05),(.05,-.05),(.055,-.02),(.15,-.012),(.17,-.045),(.205,-.045),(.20,.035),(.232,.040),(.232,.060),(.17,.055),(.15,.012),(.06,.02),(0,.03)] if s<0 else [(0,.05),(.05,.05),(.055,.02),(.15,.012),(.17,.045),(.205,.045),(.20,-.035),(.232,-.040),(.232,-.060),(.17,-.055),(.15,-.012),(.06,-.02),(0,-.03)],(x,s*.7175,.203),'Y',32,'Chrome',(.24,.20,.17)); box((x,s*.60,.26),(.22,.10,.15),'Dark',IRON,.015)
    for s in (-1,1): box((0,s*.60,.375),(3.00,.10,.12),'Paint',y_,.010)
    for x in (-1.45,-.5,.5,1.45): box((x,0,.375),(.10,1.25,.11),'Paint',y_,.008)
    for k in range(9): c=r.uniform(.7,1.15); box((0,-.80+k*.20,.455),(3.04+r.uniform(-.03,.03),.188,.042),'Fabric',tuple(v*c for v in (.20,.14,.085)),.006)
    # engine under a louvred hood, with its exhaust and fuel can
    box((-.95,0,.76),(.86,.66,.56),'Paint',y_,.04,seg=3); box((-.95,0,1.055),(.90,.70,.03),'Paint',y_,.010)
    for s in (-1,1):
        for k in range(7): box((-1.22+k*.085,s*.335,.78),(.034,.02,.32),'Dark',(.02,.02,.02),.004,(0,0,.5*s))
    tube([(-1.20,.20,1.06),(-1.20,.20,1.34),(-1.27,.20,1.42)],.030,'Chrome',(.24,.14,.09),12); lathe([(.055,0),(.055,.20),(.03,.23)],(-1.20,.20,1.10),'Z',16,'Chrome',(.24,.14,.09)); lathe([(0,0),(.05,.0),(.05,.03),(.03,.045),(0,.045)],(-.80,-.12,1.07),'Z',16,'Chrome',BRASS)
    # driver's end: bench across, brake wheel, levers, lamp
    box((-.28,0,.70),(.40,1.20,.05),'Fabric',(.08,.05,.035),.02,seg=3); [box((-.28,s*.50,.58),(.32,.06,.22),'Paint',y_,.008) for s in (-1,1)]; box((-.485,0,.98),(.05,1.20,.36),'Fabric',(.08,.05,.035),.02,(0,-.12,0),3)
    tube([(.45,.38,.47),(.45,.38,1.18)],.022,'Dark',IRON,10); w=[(.45+math.cos(a)*.19,.38+math.sin(a)*.19,1.18) for a in [k*2*pi/26 for k in range(26)]]; tube(w,.014,'Chrome',(.33,.30,.26),8,True); [tube([(.45,.38,1.16),(.45+math.cos(a)*.19,.38+math.sin(a)*.19,1.18)],.009,'Chrome',(.33,.30,.26),6) for a in (.4,.4+2*pi/3,.4+4*pi/3)]
    for k,x in enumerate((.36,.46)): tube([(x,-.40,.47),(x-.10+.12*k,-.40,1.06)],.013,'Chrome',STEEL,8); lathe([(0,-.03),(.024,-.02),(.024,.02),(0,.03)],(x-.10+.12*k,-.40,1.08),'Z',12,'Rubber',(.30,.02,.015) if k else (.02,.02,.02))
    box((.41,-.40,.52),(.30,.16,.09),'Dark',IRON,.01)
    R=lambda P: tube(P,.021,'Paint',y_,10); R([(1.44,-.82,.47),(1.44,-.82,1.36),(1.44,-.76,1.42),(1.44,.76,1.42),(1.44,.82,1.36),(1.44,.82,.47)]); R([(1.44,-.82,.95),(1.44,.82,.95)]); [R([(1.44,s*.82,.98),(.72,s*.82,.98),(.68,s*.82,.94),(.68,s*.82,.47)]) for s in (-1,1)]
    lathe([(0,-.12),(.07,-.11),(.115,-.03),(.125,.03),(.125,.05),(.112,.05)],(1.50,0,1.20),'X',28,'Dark',IRON); lathe([(.113,.03),(.06,.055),(0,.062)],(1.50,0,1.20),'X',26,'Lamp',(.62,.55,.40)); tube([(1.42,0,.95),(1.42,0,1.12)],.018,'Dark',IRON,8)
    for s in (-1,1): lathe([(.05,0),(.05,.035),(0,.045)],(1.535,s*.62,.375),'X',18,'Lamp',(.45,.02,.015)); lathe([(.05,0),(.05,-.035),(0,-.045)],(-1.535,s*.62,.375),'X',18,'Lamp',(.45,.02,.015))
    box((1.55,0,.375),(.08,1.7,.16),'Paint',(.50,.05,.03),.02); [box((1.593,-.68+k*.34,.375),(.004,.12,.15),'Fabric',(.6,.55,.45),0,(.5,0,0)) for k in range(5)]; box((-1.55,0,.375),(.08,1.7,.16),'Paint',y_,.02); box((-1.66,0,.36),(.18,.10,.07),'Dark',IRON,.012)
    # what they were carrying
    box((1.02,-.42,.60),(.60,.34,.25),'Paint',(.35,.42,.36),.02); box((1.02,-.42,.735),(.62,.36,.03),'Paint',(.35,.42,.36),.008); box((1.02,-.60,.66),(.10,.02,.06),'Chrome',STEEL,.004)
    tube([(.60,.55,.50),(1.36,.66,.50)],.018,'Fabric',WOOD,8); box((1.36,.66,.52),(.10,.26,.05),'Dark',IRON,.01,(0,0,.14)); tube([(math.cos(a)*(.17+.006*(k%3))+1.04,.24+math.sin(a)*(.17+.006*(k%3)),.49+.022*(a/(2*pi))) for k,a in enumerate([j*2*pi/18 for j in range(72)])],.013,'Rubber',(.03,.03,.03),6); words('HARROW TRANSIT 6',(0,-.652,.375),.075,tint=(.03,.03,.03)); finish(n,True)

def sleeper_pile(n):
    """creosoted sleepers dropped by the last delivery"""
    fresh(); r=random.Random(5)
    def beam(x,y,z,yaw,roll=0):
        c=r.uniform(.6,1.15); o=box((0,0,0),(2.50+r.uniform(-.06,.05),.25,.15),'Fabric',tuple(v*c for v in (.105,.078,.055)),.014,(roll,0,0))
        Q=[o]
        for s in (-1,1): Q.append(box((s*.7175,0,.080),(.19,.21,.014),'Dark',(.13,.06,.035),.003)); Q+= [lathe([(.012,0),(.012,.02),(0,.024)],(s*.7175+a*.065,b*.07,.086),'Z',6,'Dark',(.13,.06,.035)) for a,b in ((-1,-1),(1,1))]
        if r.random()<.6: Q.append(box((r.choice((-1,1))*1.246,0,0),(.012,.20,.012),'Dark',(.008,.006,.005),0,(r.uniform(-.8,.8),0,0)))
        move(Q,Matrix.Translation((x,y,z))@Matrix.Rotation(yaw,4,'Z'))
    for k in range(4): beam(r.uniform(-.05,.05),-.42+k*.28,.075,r.uniform(-.03,.03))
    for x in (-.8,.8): box((x,0,.175),(.10,1.02,.05),'Fabric',(.15,.11,.07),.006)
    for k in range(3): beam(r.uniform(-.07,.07),-.29+k*.29,.275,r.uniform(-.05,.05))
    for x in (-.75,.75): box((x,0,.375),(.10,.90,.05),'Fabric',(.15,.11,.07),.006)
    for k in range(2): beam(r.uniform(-.10,.10),-.15+k*.30,.475,r.uniform(-.08,.08))
    beam(.06,.03,.63,.20); finish(n,True)

def vending(n):
    """a snack machine: lit panel dead, glass starred, half its spirals empty"""
    fresh(); r=random.Random(9); W,D,H=.95,.80,1.84; y=-D/2; b=box((0,.01,H/2),(W,D-.02,H),'Paint',(.86,.86,.84),.025,seg=3)
    cut(b,[box((-.10,y,1.08),(.64,1.0,1.18),'Dark',(.01,.01,.01),0),box((-.10,y,.26),(.56,.44,.20),'Dark',(.01,.01,.01),.015)]); box((-.10,.105,1.08),(.64,.01,1.18),'Fabric',(.20,.20,.19),0)
    for s in (-1,1): box((-.10+s*.323,-.14,1.08),(.008,.48,1.18),'Fabric',(.30,.30,.28),0)
    for z in range(6):
        Z=.52+z*.195; box((-.10,-.14,Z),(.63,.46,.012),'Fabric',(.42,.42,.40),.002); box((-.10,-.375,Z+.012),(.63,.008,.036),'Fabric',(.55,.52,.44),.001)
        for c in range(5):
            x=-.355+c*.128; tube([(x+math.cos(j*pi/4)*.040,-.36+j*.0095,Z+.06+math.sin(j*pi/4)*.040) for j in range(44)],.0028,'Chrome',STEEL,4)
            for q in range(r.choice((0,0,1,2,3))): box((x,-.22+q*.10,Z+.075),(.085,.026,.125),'Fabric',r.choice(((.34,.04,.03),(.06,.12,.28),(.50,.34,.05),(.06,.22,.09),(.40,.38,.33))),.008,(r.uniform(-.12,.12),0,r.uniform(-.1,.1)))
    # what is left of the glass, and the frame
    for t in (((-.42,.49),(-.42,1.10),(-.22,.72),(-.30,.49)),((.22,1.67),(.22,.98),(.05,1.30),(.0,1.67)),((-.42,1.67),(-.42,1.36),(-.24,1.58),(-.12,1.67)),((.22,.49),(.22,.80),(.10,.60),(.06,.49))): loft([[(p[0],q,p[1]) for p in t] for q in (y+.018,y+.024)],'Glass',(.10,.12,.12),ring=True)
    for a in range(4): box((-.10+(-.33,.33,0,0)[a],y-.003,1.08+(0,0,-.60,.60)[a]),(.026 if a<2 else .686,.022,1.226 if a<2 else .026),'Chrome',STEEL,.005)
    box((.355,y-.004,1.25),(.19,.018,.62),'Dark',(.025,.025,.025),.006); box((.355,y-.016,1.48),(.13,.006,.05),'Glass',(.02,.05,.035),.002)
    for q in range(12): box((.315+(q%3)*.04,y-.018,1.38-(q//3)*.042),(.030,.012,.030),'Chrome',(.40,.40,.38),.004)
    box((.355,y-.016,1.13),(.10,.010,.06),'Chrome',STEEL,.004); box((.355,y-.023,1.13),(.055,.004,.006),'Dark',(.003,.003,.003),0); box((.355,y-.018,1.02),(.10,.010,.03),'Chrome',STEEL,.003); box((.355,y-.004,.70),(.13,.02,.12),'Chrome',STEEL,.008); box((.355,y-.014,.70),(.09,.01,.075),'Dark',(.006,.006,.006),.003)
    box((0,y-.006,1.765),(.90,.016,.105),'Fabric',(.52,.46,.32),.004); words('NIGHT OWL SNACKS',(0,y-.017,1.765),.076,tint=OX); box((-.10,y+.004,.27),(.54,.012,.17),'Glass',(.03,.035,.035),.003,(-.30,0,0)); louvre(0,y-.001,.09,.70,.09,4); dent(b,(.46,-.2,.6),.35,.035,(-1,0,0)); finish(n,True)

def fire_hose(n):
    """a recessed-look hose cabinet; its door is a model of its own, so the game can swing it"""
    fresh(); red=(.80,.09,.06); y=-.09
    for a in range(4): box(((-.36,.36,0,0)[a],0,(.45,.45,.012,.888)[a]),(.024 if a<2 else .744,.20,.90 if a<2 else .024),'Paint',red,.004)
    box((0,.09,.45),(.72,.012,.88),'Paint',(.62,.07,.05),0)
    lathe([(.06,-.075),(.11,-.075),(.11,-.067),(.06,-.067),(.06,-.075)],(-.02,.01,.50),'Y',30,'Paint',(.55,.06,.04)); lathe([(.275,-.075),(.30,-.075),(.30,-.067),(.275,-.067),(.275,-.075)],(-.02,.01,.50),'Y',40,'Paint',(.55,.06,.04)); [tube([(-.02+math.cos(a)*.10,-.061,.50+math.sin(a)*.10),(-.02+math.cos(a)*.285,-.061,.50+math.sin(a)*.285)],.007,'Paint',(.55,.06,.04),8) for a in (.5,.5+2*pi/3,.5+4*pi/3)]; lathe([(.06,.055),(.30,.055),(.30,.063),(.06,.063)],(-.02,.01,.50),'Y',34,'Paint',(.55,.06,.04)); lathe([(0,-.095),(.05,-.095),(.06,-.08),(.06,.07),(0,.075)],(-.02,.01,.50),'Y',18,'Chrome',BRASS)
    for q in range(3):
        for t in range(3): R=.10+t*.050; tube([(-.02+math.cos(k*2*pi/30)*R,-.042+q*.040,.50+math.sin(k*2*pi/30)*R) for k in range(30)],.022,'Fabric',(.42,.36,.25),7,True)
    tube(soft([(.21,-.05,.50),(.25,-.07,.34),(.20,-.12,.16),(.10,-.16,.06),(.02,-.15,.05)]),.022,'Fabric',(.42,.36,.25),8); lathe([(.024,0),(.030,.03),(.020,.08),(.013,.20),(.018,.21),(0,.21)],(.02,-.15,.05),'X',14,'Chrome',BRASS)
    tube([(.27,.06,.90),(.27,.06,.76),(.27,.0,.74)],.026,'Paint',(.55,.06,.04),12); w=[(.27+math.cos(a)*.055,-.03,.74+math.sin(a)*.055) for a in [k*2*pi/16 for k in range(16)]]; tube(w,.008,'Chrome',BRASS,7,True); tube([(.215,-.03,.74),(.325,-.03,.74)],.006,'Chrome',BRASS,6)
    [lathe([(.010,-.05),(.010,.05)],(-.37,-.105,z),'Z',8,'Chrome',STEEL) for z in (.15,.75)]; finish(n,False,False)

def fire_hose_door(n):
    """the glazed door of that cabinet, shut, with its hinge line at the origin and its foot at the level of the cabinet's"""
    fresh(); red=(.80,.09,.06)
    D=[box((.35,0,.45),(.70,.014,.86),'Paint',red,.004)]; cut(D[0],[box((.35,0,.54),(.50,.1,.48),'Paint',(1,1,1),0)]); D+=[loft([[(.35+p[0],q,.54+p[1]) for p in ((-.25,-.24),(.05,-.24),(-.10,.02),(-.25,.24))] for q in (-.002,.002)],'Glass',(.12,.13,.12),ring=True),words('FIRE',(.35,-.010,.17),.13,tint=(.62,.58,.48)),box((.66,-.014,.45),(.03,.02,.09),'Chrome',STEEL,.004)]; finish(n,False,False)

def tablet(n):
    """the handheld from the pause screen, after the fist: about 33 by 20 cm, lying on its back, screen up"""
    fresh(); r=random.Random(5); shell=(.040,.047,.043); b=box((0,0,.013),(.33,.20,.024),'Paint',shell,.006,seg=3); cut(b,[box((0,.004,.027),(.272,.152,.010),'Dark',(.01,.01,.01),0)])
    box((0,.004,.0215),(.272,.152,.001),'Dark',(.004,.005,.006),0)
    for sx in (-1,1):
        for sy in (-1,1): box((sx*.150,sy*.086,.0135),(.042,.040,.030),'Rubber',(.012,.012,.013),.007,seg=2)
    hit=(-.02,.03)  # the glass: long splinters round the hole the fist made
    for k in range(17):
        a=k*2*pi/17+r.uniform(-.08,.08); a2=(k+1)*2*pi/17-.05; q=r.uniform(.020,.034)
        P=[(hit[0]+math.cos(t)*d,hit[1]+math.sin(t)*d) for t,d in ((a,q),(a,.30),(a2,.30),(a2,q*1.2))]; P=[(max(-.134,min(.134,x)),max(-.070,min(.078,y))) for x,y in P]; z=.0232+r.uniform(0,.0012)
        if r.random()<.82: loft([[(x,y,z+h) for x,y in P] for h in (0,.0012)],'Glass',(.10,.13,.14),ring=True)
    box((.153,.02,.0265),(.010,.05,.004),'Fabric',(.55,.17,.03),.001); bolts([(sx*.158,sy*.045,.0255) for sx in (-1,1) for sy in (-1,1)],.004,'Z'); tube(soft([(-.05,.10,.014),(-.07,.13,.010),(-.03,.155,.004),(.02,.150,.003)]),.0022,'Rubber',(.012,.012,.013),6)
    finish(n,False,False)

def route_map_case(n):
    """a framed diagram of the lines: Harbor, Crosstown and North; the glass is cracked"""
    fresh(); r=random.Random(13); box((0,.02,.75),(1.20,.05,1.50),'Dark',(.05,.05,.048),.010)
    for a in range(4): box(((-.575,.575,0,0)[a],-.015,(.75,.75,.025,1.475)[a]),(.05 if a<2 else 1.20,.06,1.50 if a<2 else .05),'Chrome',(.33,.33,.31),.010)
    box((0,-.008,.70),(1.10,.006,1.25),'Fabric',(.52,.49,.39),0); box((0,-.010,1.385),(1.10,.010,.13),'Fabric',(.04,.09,.065),0); words('HARROW TRANSIT',(0,-.017,1.385),.088,tint=(.58,.54,.44)); y=-.0135
    box((.28,y+.001,.42),(.36,.002,.60),'Fabric',(.26,.33,.34),0,(0,.35,0))
    L=(((.26,.035,.025),[(-.46,.30),(-.20,.30),(-.02,.48),(.20,.48),(.42,.26)]),((.035,.16,.09),[(-.48,.72),(-.10,.72),(.02,.84),(.30,.84),(.46,1.0)]),((.03,.06,.20),[(-.34,1.20),(-.34,.94),(-.10,.72),(-.02,.48),(-.02,.16)]))
    for t,P in L:
        for a,b in zip(P,P[1:]): d=Vector((b[0]-a[0],0,b[1]-a[1])); box(((a[0]+b[0])/2,y,(a[1]+b[1])/2),(d.length+.012,.003,.020),'Fabric',t,0,(0,-math.atan2(d.z,d.x),0))
        for a,b in zip(P,P[1:]):
            for q in (.12,.5,.88): c=(a[0]+(b[0]-a[0])*q,y-.001,a[1]+(b[1]-a[1])*q); lathe([(.013,.001),(.013,-.002),(0,-.0021)],c,'Y',10,'Fabric',(.58,.55,.46)); box((c[0]+.055,y,c[2]+.026),(.055+.02*r.random(),.002,.007),'Fabric',(.10,.10,.09),0)
    lathe([(.030,.001),(.030,-.004),(0,-.0041)],(-.10,y,.72),'Y',18,'Fabric',(.05,.05,.05)); lathe([(.019,-.003),(.019,-.0055),(0,-.0056)],(-.10,y,.72),'Y',18,'Fabric',(.58,.55,.46)); words('YOU ARE HERE',(-.27,y,.655),.034,tint=(.28,.03,.02))
    # a corner of glass is all that holds
    for t in (((-.55,.05),(-.10,.05),(-.32,.34),(-.55,.62)),((.55,1.44),(.12,1.44),(.30,1.12),(.55,.96))): loft([[(p[0],q,p[1]) for p in t] for q in (-.036,-.031)],'Glass',(.14,.16,.15),ring=True)
    finish(n,True)

def station_clock(n):
    """double-faced clock on a drop rod: stopped at 3:47. The bottom of the drum is at the origin"""
    fresh(); c=.31; lathe([(0,-.075),(.27,-.075),(.285,-.105),(.31,-.105),(.315,-.06),(.315,.06),(.31,.105),(.285,.105),(.27,.075),(0,.075)],(0,0,c),'Y',44,'Paint',(.085,.12,.095))
    for s in (-1,1):
        f=[lathe([(.272,-.078),(0,-.079)],(0,0,c),'Y',40,'Fabric',(.60,.56,.44))]
        for k in range(12): a=k*pi/6; L=.05 if k%3==0 else .032; f.append(box((math.sin(a)*(.255-L/2),-.081,c+math.cos(a)*(.255-L/2)),(.016 if k%3==0 else .009,.003,L),'Dark',(.012,.012,.012),0,(0,a,0)))
        for a,L,w in ((2*pi*(3+47/60)/12,.15,.017),(2*pi*47/60,.215,.011)): f.append(box((math.sin(a)*(L/2-.03),-.086,c+math.cos(a)*(L/2-.03)),(w,.004,L+.04),'Dark',(.012,.012,.012),.001,(0,a,0)))
        f.append(lathe([(.016,-.080),(.016,-.092),(0,-.094)],(0,0,c),'Y',14,'Chrome',BRASS))
        f.append(loft([[(p[0],q,c+p[1]) for p in ((-.26,-.05),(-.10,-.24),(-.02,-.09),(-.14,.08),(-.25,.06))] for q in (-.099,-.097)],'Glass',(.14,.16,.15),ring=True)) if s<0 else None
        if s>0: move([q for q in f if q],Matrix.Rotation(pi,4,'Z'))
    tube([(0,0,c+.30),(0,0,1.02)],.017,'Dark',IRON,12); lathe([(.05,0),(.045,.03),(.02,.05)],(0,0,c+.305),'Z',18,'Dark',IRON); lathe([(.02,-.05),(.06,-.02),(.065,0),(0,0)],(0,0,1.05),'Z',18,'Dark',IRON)
    for s in (-1,1): tube(soft([(s*.02,0,.98),(s*.12,0,.90),(s*.15,0,.80),(s*.09,0,.76),(s*.07,0,.82)]),.008,'Dark',IRON,8)
    finish(n,True)

ALL=dict(turnstile=turnstile,ticket_machine=ticket_machine,subway_bench=subway_bench,rail_buffer=rail_buffer,signal_head=signal_head,payphone_wall=payphone_wall,token_booth=token_booth,relay_rack=relay_rack,pump_set=pump_set,track_trolley=track_trolley,sleeper_pile=sleeper_pile,vending=vending,fire_hose=fire_hose,fire_hose_door=fire_hose_door,tablet=tablet,route_map_case=route_map_case,station_clock=station_clock)
if __name__=='__main__':
    for n,f in ALL.items():
        if only and n not in only: continue
        try: f(n)
        except Exception as e:
            import traceback; print('MODEL FAILED',n,repr(e)); traceback.print_exc()
