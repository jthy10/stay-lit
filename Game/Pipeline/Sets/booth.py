"""The dispatch booth of Harrow Street: telephone, desk with the diagram of the lines, locker, lever, board and map. Original work, built from code.
blender -b --factory-startup -P booth.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from setkit import *
GREEN=(.055,.105,.085); PALE=(.40,.43,.36); IRON=(.035,.037,.036); BONE=(.52,.47,.35); RED=(.30,.022,.014)

# ---- the telephone. Seen from 45 cm in the player's own eyes, so this one has every part a real one has.
# Origin: the wall at desk height; the case stands from z 0 to 34 cm. The receiver hangs on the right, the keys are on the left.
def phone_body():
    # a cast case: back plate, a deep body with soft shoulders, a sunk panel for the keys
    slab(rr(.246,.345,.016,6),0,.012,'Enamel',(.42,.50,.44),.004,(pi/2,0,0),(0,0,.17))
    S=[]
    for y,w,h,r in ((.010,.232,.330,.018),(.050,.232,.330,.020),(.066,.226,.324,.024),(.074,.214,.312,.026),(.077,.200,.298,.024)): S.append([(p[0],-y,p[1]+.17) for p in rr(w,h,r,7)])
    b=loft(S,'Enamel',(.36,.45,.385),True,True,40)
    k=box((-.040,-.075,.150),(.112,.026,.150),'Dark',(1,1,1),.004); cut(b,[k]); k=box((.072,-.079,.235),(.074,.020,.070),'Dark',(1,1,1),.006); cut(b,[k])
    slab(rr(.110,.148,.006,4),0,.003,'Black',(1.6,1.6,1.6),.001,(pi/2,0,0),(-.040,-.0625,.150))
    # twelve keys, each a dished cap in a chrome surround
    for i in range(12):
        x,z=-.040+(i%3-1)*.0335,.206-(i//3)*.0355
        slab(rr(.0290,.0290,.005,4),0,.0050,'Plated',(.75,.75,.75),.0010,(pi/2,0,0),(x,-.0650,z)); slab(rr(.0252,.0252,.004,4),0,.0105,'Enamel',(1.05,.98,.80),.0022,(pi/2,0,0),(x,-.0665,z),3)
        card('Booth','key%d'%i,(x,-.07755,z),.0180,.0180,inset=.10)
    # card in a steel window over the keys, plate under them
    frame(.112,.062,[(0,0),(0,.005),(.001,.0062),(.0045,.0062),(.006,.0045),(.006,0)],'Plated',(-.040,-.0765,.276)); card('Booth','phonecard',(-.040,-.0782,.276),.101,.0505); pane((-.040,-.0800,.276),.101,.051)
    card('Booth','phoneplate',(-.040,-.0776,.045),.108,.0225); screws([(-.0905,-.0772,.045),(.0105,-.0772,.045)],.0028)
    # cradle: a forked hook on a lever that comes out of a slot, with a rubber lip, and a lower rest
    box((.082,-.079,.262),(.018,.004,.050),'Black',(1,1,1),.001)
    for sx in (-1,1):
        tube(soft([(.082+sx*.004,-.070,.268),(.082+sx*.006,-.098,.266),(.082+sx*.020,-.112,.264),(.082+sx*.0245,-.132,.270),(.082+sx*.0245,-.141,.286)],6),.0044,'Plated',(1,1,1),12); lathe([(0,-.0062),(.0052,-.0045),(.0066,0),(.0052,.0045),(0,.0062)],(.082+sx*.0245,-.142,.289),'Z',14,'Rubber')
    lathe([(.009,-.070),(.009,.004),(.007,.007),(0,.008)],(.082,-.078,.268),'Y',18,'Plated')
    pot([(.050,.046,.034,.008,.082,-.094),(.056,.050,.038,.010,.082,-.095),(.066,.050,.038,.010,.082,-.095),(.066,.040,.028,.008,.082,-.095),(.059,.036,.024,.008,.082,-.095)],'Black',(1,1,1),5)
    # bell louvres, seams, screws, the brass lock of the case
    for i in range(7): box((.081,-.0785,.105+i*.0085),(.040,.004,.0042),'Black',(.6,.6,.6),.001)
    screws([(sx*.103,-.0755,.17+sz*.152) for sx in (-1,1) for sz in (-1,1)],.0048)
    lathe([(.0085,0),(.0085,-.005),(.0070,-.0065),(.0070,-.0050),(0,-.0050)],(.103,-.0745,.170),'Y',22,'Brass'); box((.103,-.0800,.170),(.0014,.002,.008),'Black',(1,1,1),0)
    # the end of the conduit (the wall draws the pipe itself), gland for the cord under the case
    lathe([(.013,.330),(.013,.352),(.0105,.356),(.0105,.366),(.0098,.367)],(-.080,-.016,0),'Z',16,'Plated')
    lathe([(.0095,.012),(.0095,0),(.0080,-.004),(.0080,-.013),(.0050,-.017),(.0042,-.024),(0,-.024)],(.040,-.040,0),'Z',16,'Rubber')
def handset(mat='Black',tint=(1,1,1)):
    """the receiver standing upright, its inner side to +Y, middle at 0; ear at the top"""
    S=[]
    for t in [i/22 for i in range(23)]:
        a=(t-.5)*2; z=a*.076; bow=.020*(1-a*a); w=lerp(.0150,.0186,abs(a)**2); d=lerp(.0118,.0150,abs(a)**2)
        S.append([(w*math.copysign(abs(math.cos(q))**.72,math.cos(q)),-bow-.010+d*math.copysign(abs(math.sin(q))**.80,math.sin(q)),z) for q in [2*pi*k/26 for k in range(26)]])
    loft(S,mat,tint,True,True,60)
    for s,(R,L) in ((1,(.0300,.030)),(-1,(.0290,.033))):
        c=(0,0,s*.0855); M=Matrix.Translation(c)@Matrix.Rotation(s*.20,4,'X')
        q=[lathe([(0,-.019),(.012,-.0185),(.0225,-.0150),(R*.94,-.0075),(R,0),(R,.0085),(R*.985,.0105),(R*.94,.0110),(R*.94,.0122),(R*.99,.0128),(R*.985,.0185),(R*.90,.0225),(R*.74,.0205),(R*.55,.0188),(0,.0182)],(0,0,0),'Y',44,mat,tint,42)]
        holes=[(0,0)]+[(R*.24*math.cos(k*pi/3),R*.24*math.sin(k*pi/3)) for k in range(6)]+[(R*.47*math.cos(k*pi/6+.2),R*.47*math.sin(k*pi/6+.2)) for k in range(12)]
        q+=[lathe([(.0021,.0150),(.0021,.0186+.0042*(math.hypot(x,z)/R)**2),(0,.0186+.0042*(math.hypot(x,z)/R)**2)],(x,0,z),'Y',12,'Dark',(.004,.004,.004)) for x,z in holes]
        q+=[box((R*.985*math.cos(k*pi/14),.0155,R*.985*math.sin(k*pi/14)),(.0010,.0052,.0014),mat,tint,.0003,(0,-k*pi/14,0)) for k in range(28)]
        move(q,M)
    lathe([(.0052,.004),(.0052,-.008),(.0040,-.011),(.0032,-.022),(0,-.022)],(0,-.004,-.1115),'Z',14,'Rubber'); box((0,-.0402,0),(.020,.0012,.050),'Black',(2,2,2),.0004)
def phone_receiver():
    handset(); obs=[o for o in bpy.context.scene.objects if o.type=='MESH']; move(obs,Matrix.Translation((.082,-.128,.1785)))
CORD=dict(r=.0062,wire=.0019,mat='Rubber',tint=(1.4,1.4,1.4))
def phone_cord(): # at rest: out of the gland, down in a bow and up to the end of the receiver
    coil((.040,-.040,-.022),(.082,-.132,.045),CORD['r'],CORD['wire'],52,0,CORD['mat'],CORD['tint'],6,10,.03,None,(.075,-.120,-.52))

# ---- on the wall beside it
def booth_map():
    box((0,-.008,0),(1.10,.014,1.06),'Oak',(.7,.7,.7),.002); card('Booth','map',(0,-.0158,0),1.08,1.04)
    for z in (-.535,.535): rod((-.565,-.018,z),(.565,-.018,z),.0125,'Walnut',(1,1,1),16); [lathe([(.0125,0),(.018,.004),(.019,.014),(.012,.022),(0,.024)],(s*.565,-.018,z),'X' ,16,'Brass') for s in (1,)]; lathe([(.0125,0),(.018,-.004),(.019,-.014),(.012,-.022),(0,-.024)],(-.565,-.018,z),'X',16,'Brass')
    tube([(-.30,-.012,.545),(0,-.006,.66),(.30,-.012,.545)],.0016,'Plated',(1,1,1),6); lathe([(.004,.004),(.004,-.016),(.009,-.018),(.008,-.022),(0,-.023)],(0,0,.662),'Y',12,'Brass')
    for o in bpy.context.scene.objects: o.data.transform(Matrix.Translation((0,0,.53)))
def booth_board():
    frame(.90,.94,[(0,0),(0,.020),(.004,.026),(.022,.028),(.030,.020),(.030,.006),(.030,0)],'Oak',(0,0,.47)); box((0,-.006,.47),(.86,.010,.90),'Canvas',(.62,.40,.22),.001)
    P=[('pinewood',.02,.52,.225,-2,.030),('service',-.265,.69,.215,1.5,.016),('roster',-.265,.345,.205,-1,.020),('rail',.29,.71,.20,1,.008),('tea',.285,.36,.195,2.2,.018),('lost',.03,.195,.175,-3,.022)]
    for i,(n,x,z,w,a,k) in enumerate(P):
        h=w*4/3; c=(-x if False else x,-.0125-i*.0006,z); card('Booth',n,c,w,h,(0,math.radians(a),0),k,i+3); 
        for px in ((0,) if i%2 else (-w*.42,w*.42)): lathe([(.0013,0),(.0013,-.010),(.0046,-.0105),(.0058,-.0125),(.0050,-.016),(.0026,-.0175),(0,-.0178)],(c[0]+px*math.cos(math.radians(a)),c[1]+.004,z+h*.5-.012-px*math.sin(math.radians(a))),'Y',12,'Enamel',[(.75,.05,.03),(.1,.25,.6),(.9,.75,.2)][i%3])
def booth_clock():
    lathe([(.150,0),(.168,-.006),(.172,-.030),(.166,-.044),(.156,-.050),(.150,-.046),(.148,-.032),(0,-.032)],(0,0,.17),'Y',56,'Enamel',(.10,.12,.12)); disc('Booth','clock',(0,-.0335,.17),.147)
    for a,l,w in ((-2*pi*(11+52/60)/12+pi/2,.078,.0085),(-2*pi*52/60+pi/2,.118,.0055)): box((math.cos(a)*l*.42,-.037,.17+math.sin(a)*l*.42),(l*1.2,.0014,w),'Black',(1,1,1),.0005,(0,-a,0))
    lathe([(.007,-.036),(.007,-.041),(0,-.042)],(0,0,.17),'Y',14,'Brass'); disc_=pane((0,-.047,.17),.20,.20)
    bpy.data.objects.remove(disc_,do_unlink=True)
# ---- the switch of the line: a knife switch in an open iron box, its arm apart. Origin of the arm: the hinge.
def booth_lever_box():
    pot([(0,.30,.012,.006,0,-.006),(.56,.30,.012,.006,0,-.006)],'Paint',(.16,.19,.17),4)
    frame(.30,.40,[(0,0),(0,.095),(.006,.100),(.012,.100),(.014,.094),(.014,0)],'Paint',(0,-.006,.20),(.19,.22,.20)); box((0,-.012,.20),(.272,.010,.372),'MarbleBlack',(.8,.8,.8),.002)
    for x in (-.05,.05):
        for z in (.10,.32):
            box((x,-.024,z),(.034,.014,.044),'Porcelain',(.9,.9,.86),.004); [box((x+s*.0045,-.050,z),(.003,.046,.028),'Brass',(1.0,.72,.5),.0008) for s in (-1,1)]; screws([(x-.010,-.031,z-.014),(x+.010,-.031,z+.014)],.0035,mat='Brass')
        rod((x,-.022,.340),(x,-.022,.392),.0055,'Rubber',(1.5,.6,.5),10); rod((x,-.022,.078),(x,-.022,.02),.0055,'Rubber',(1.5,.6,.5),10)
    card('Booth','lever',(0,-.0135,.485),.215,.1126); screws([(sx*.12,-.013,.485) for sx in (-1,1)],.005); card('Booth','on',(.095,-.0185,.215),.052,.0229,(0,pi/2,0)); card('Booth','off',(-.095,-.0185,.215),.052,.0229,(0,pi/2,0))
    for x in (-.10,.10): rod((x,-.020,.555),(x,-.020,1.30),.013,'Paint',(.20,.23,.21),14); lathe([(.018,.548),(.018,.572),(.014,.578),(.0132,.580)],(x,-.020,0),'Z',14,'Plated')
def booth_lever(): # hinged at the upper clips; hanging straight down it is closed, the wall swings it out
    for x in (-.05,.05): box((x,-.020,.110),(.0052,.020,.235),'Brass',(1.0,.72,.5),.0008,(.0,0,0)); lathe([(.007,-.009),(.007,.009)],(x,0,0),'X',12,'Plated')
    box((0,-.026,.205),(.128,.018,.022),'Black',(1.6,1.0,.7),.003); rod((0,-.026,.205),(0,-.078,.235),.0065,'Brass',(1,.8,.6),12)
    lathe([(.008,0),(.0125,.006),(.0155,.030),(.0165,.055),(.0140,.085),(.0110,.092),(0,.094)],(0,0,0),'Z',20,'Enamel',(.62,.05,.03)); o=bpy.context.scene.objects[-1]
    move([o],Matrix.Translation((0,-.074,.232))@Matrix.Rotation(1.05,4,'X')); move([o for o in bpy.context.scene.objects if o.type=='MESH'],Matrix.Rotation(pi,4,'Y'))
# ---- the desk: a steel console, its slope carries the diagram of the lines. Origin: middle of its back, on the floor; it stands with its back to the glass.
def booth_desk():
    W=4.70; P=[(-.02,0),(-.62,0),(-.62,.06),(-.66,.10),(-.66,.70),(-.74,.735),(-.74,.775),(-.36,.785),(-.13,1.045),(-.02,1.045)]
    side=lambda x,t: slab([(p[0],p[1]) for p in P],-t/2,t,'Paint',(.13,.17,.155),.003,(pi/2,0,pi/2),(x,0,0))
    for x in (-W/2,-W/6,W/6,W/2): side(x,.022)
    box((0,-.55,.755),(W+.02,.40,.032),'Leather',(1.0,1.6,1.2),.006); rod((-W/2,-.752,.754),(W/2,-.752,.754),.014,'Plated',(.8,.8,.8),12)
    box((0,-.035,.52),(W,.012,1.02),'Paint',(.15,.19,.17),.001); box((0,-.075,1.045),(W+.04,.15,.022),'Paint',(.12,.155,.14),.005); box((0,-.635,.05),(W-.03,.02,.10),'Rubber',(1,1,1),.002)
    a=math.atan2(.26,.23); M=lambda x,s,o=0: (x,-.36+.23*s-math.sin(a)*o,.785+.26*s+math.cos(a)*o)
    L=math.hypot(.23,.26); box(M(0,.5),(W,L,.010),'Paint',(.12,.155,.14),.001,(a,0,0))
    # the diagram, 1.75 m wide, in a frame, with a lamp in every hole; three sections of it are lit
    w,h=1.86,.312; c=M(0,.5,.008); x0,y0,cw,ch=SHEET['Booth']['diagram']; card('Booth','diagram',c,w,h,(a-pi/2,0,0)); q=frame(w+.03,h+.03,[(0,0),(0,.010),(.003,.013),(.012,.013),(.0155,.006),(.0155,0)],'Plated',(0,0,0)); move([q],Matrix.Translation(c)@Matrix.Rotation(a-pi/2,4,'X'))
    for r_,y in enumerate((62,112,162,212)):
        for i in range(5):
            for k in range(4):
                u=(244+i*288+k*62)/cw-.5; v=.5-y/ch; p=Vector(c)+Vector((u*w,v*h*math.cos(a),v*h*math.sin(a))); n=Vector((0,-math.sin(a),math.cos(a)))
                on=(r_==3 and i==1) or (r_==3 and i==2 and k<2) or (r_,i,k) in ((0,2,1),(1,3,0),(2,2,2),(0,0,3),(1,0,1),(2,4,0))
                t=(1.0,.10,.04) if (r_+i+k)%5==0 and on and r_<3 else (1.0,.62,.20)
                o=lathe([(.0066,0),(.0066,.003),(.0050,.0062),(.0026,.0078),(0,.0082)],(0,0,0),'Z',12,'Glow' if on else 'Enamel',t if on else (.20,.10,.05)); move([o],Matrix.Translation(p)@Matrix.Rotation(a,4,'X'))
    # left: switches under their plates; right: loudspeaker keys, a meter, a slot for papers
    for g,(x,n) in enumerate(((-1.95,'desk1'),(-1.45,'desk2'),(1.45,'desk3'),(1.95,'desk4'))):
        card('Booth',n,M(x,.88,.008),.17,.0413,(a-pi/2,0,0))
        for i in range(6):
            for j in range(2):
                p=M(x+(i-2.5)*.058,.60-j*.32,.006); o=lathe([(.011,0),(.011,.004),(.0075,.006),(.0075,.010),(0,.010)],(0,0,0),'Z',14,'Plated'); s=rod((0,0,.008),(0,(.016 if (i*3+j+g)%3 else -.016),.030),.0035,'Plated',(1,1,1),10); d=lathe([(0,-.004),(.0046,0),(.0052,.006),(.0036,.012),(0,.013)],(0,(.016 if (i*3+j+g)%3 else -.016),.028),'Z',12,'Enamel',[(.6,.04,.03),(.85,.82,.72),(.03,.03,.03)][(g+j)%3]); move([o,s,d],Matrix.Translation(p)@Matrix.Rotation(a,4,'X'))
                if j==0: o=lathe([(.0052,0),(.0052,.003),(.003,.006),(0,.0065)],(0,0,0),'Z',10,'Glow' if (i+g)%3==0 else 'Enamel',(.25,1,.35) if (i+g)%3==0 and i%2 else (1,.5,.12) if (i+g)%3==0 else (.12,.14,.10)); move([o],Matrix.Translation(M(x+(i-2.5)*.058,.75,.006))@Matrix.Rotation(a,4,'X'))
    # doors and drawers underneath
    for i in range(3):
        x=(i-1)*W/3
        for k in range(2): box((x+(k-.5)*W/6*.97,-.663,.385),(W/6*.94,.012,.56),'Paint',(.15,.19,.17),.003); pull((x+(k-.5)*W/6*.97,-.668,.60),.12,'Plated')
    for x,z in ((-2.1,.40),(.35,.3)): pass
# ---- small things of the man who stayed
def booth_chair():
    for i in range(5):
        a=i*2*pi/5+.3; tube(soft([(0,0,.095),(.10*math.cos(a),.10*math.sin(a),.090),(.25*math.cos(a),.25*math.sin(a),.062)],4),lambda t:.017-.006*t,'Paint',(.10,.11,.11),12); castor((.25*math.cos(a),.25*math.sin(a),.062),.024,'Grey',.018,a+1)
    lathe([(.026,.08),(.026,.24),(.018,.245),(.018,.42),(.030,.425),(.030,.445)],(0,0,0),'Z',20,'Plated'); box((0,0,.445),(.22,.22,.012),'Paint',(.08,.08,.08),.003)
    cushion((0,-.01,.485),(.46,.44,.075),'Leather',.42,.004,(0,0,0),(1.4,1.0,.8),18,.22,.006,3); cushion((0,.225,.80),(.42,.30,.065),'Leather',.45,.004,(1.42,0,0),(1.4,1.0,.8),18,.24,.006,5)
    tube(soft([(0,.08,.445),(0,.24,.445),(0,.275,.50),(0,.268,.70),(0,.262,.84)],6),.012,'Paint',(.10,.11,.11),12,False,2.2)
def booth_mic():
    lathe([(.062,0),(.064,.004),(.060,.016),(.050,.022),(0,.024)],(0,0,0),'Z',36,'Enamel',(.10,.12,.12)); tube(soft([(0,.02,.02),(0,.022,.12),(0,.016,.24),(0,-.02,.315)],8),.0062,'Plated',(1,1,1),12)
    q=[lathe([(0,-.036),(.020,-.033),(.029,-.020),(.030,.004),(.028,.022),(.018,.031),(0,.033)],(0,0,0),'Y',28,'Plated',(.75,.75,.75))]+[lathe([(.0305,z),(.0312,z+.001),(.0305,z+.002)],(0,0,0),'Y',28,'Black') for z in (-.016,-.010,-.004,.002,.008)]
    move(q,Matrix.Translation((0,-.040,.330))@Matrix.Rotation(.25,4,'X')); box((0,-.042,.026),(.030,.018,.008),'Enamel',(.62,.05,.03),.003); tube(soft([(0,.055,.010),(.02,.12,.004),(.10,.17,.004),(.13,.26,.004)],6),.003,'Rubber',(1,1,1),8)
def booth_mug(tint=(.80,.78,.70)):
    lathe([(0,.004),(.034,.003),(.0375,.001),(.039,.006),(.0405,.030),(.0405,.090),(.0398,.0925),(.0382,.0915),(.0375,.088),(.0370,.030),(.034,.010),(0,.009)],(0,0,0),'Z',36,'Porcelain',tint); lathe([(.0368,.062),(0,.062)],(0,0,0),'Z',28,'Lacquer',(6,2.6,1.0))
    tube(soft([(.0385,0,.076),(.060,0,.078),(.070,0,.056),(.060,0,.030),(.0385,0,.026)],7),.0052,'Porcelain',tint,12,False,1.4)
def booth_log():
    box((0,0,.004),(.45,.31,.007),'Leather',(1,1,1),.002); 
    for s in (-1,1): box((s*.108,0,.014),(.212,.290,.014),'Porcelain',(.86,.80,.66),.002)
    card('Booth','log',(0,0,.0222),.43,.2977,(-pi/2,0,0)); rod((.06,-.05,.0265),(.19,.035,.0265),.0038,'Enamel',(.05,.10,.30),10); lathe([(.0038,0),(.0008,.014),(0,.0145)],(0,0,0),'X',10,'Brass'); o=bpy.context.scene.objects[-1]; move([o],Matrix.Translation((.19,.035,.0265))@Matrix.Rotation(math.atan2(.085,.13),4,'Z'))
def booth_lamp(): # over the room: an enamel shade on a rod, the lamp itself in it
    lathe([(.030,0),(.052,-.004),(.055,-.020),(.020,-.030)],(0,0,0),'Z',24,'Enamel',(.10,.12,.12)); rod((0,0,-.02),(0,0,-.20),.009,'Plated',(1,1,1),12)
    lathe([(.030,-.175),(.040,-.180),(.046,-.215),(.080,-.240),(.180,-.285),(.200,-.312),(.201,-.318),(.197,-.317),(.176,-.291),(.078,-.246),(.040,-.225),(0,-.222)],(0,0,0),'Z',44,'Enamel',(.10,.20,.15)); lathe([(0,-.222),(.016,-.226),(.018,-.245),(.034,-.275),(.036,-.292),(.026,-.312),(0,-.320)],(0,0,0),'Z',24,'Glow',(1,.80,.50))
# ---- glass with wire in it, door
def wired(w,h,step=.05):
    pane((0,0,h/2),w,h); n=0
    for i in range(1,int(w/step)): x=-w/2+i*step; pane((x,.001,h/2),.0011,h,'Dark',(.10,.10,.09)); n+=1
    for i in range(1,int(h/step)): pane((0,.001,i*step),w,.0011,'Dark',(.10,.10,.09))
def booth_glass(): wired(5.26,1.32)
def booth_glass_side(): wired(1.36,1.32)
def booth_door(): # hinge at x 0, the leaf runs to +X (to -X in the game)
    W=1.42; G=(.085,.155,.125); [box((x,0,1.10),(.13,.045,2.20),'Paint',G,.004) for x in (.065,W-.065)]; [box((W/2,0,z),(W-.26,.045,h),'Paint',G,.004) for z,h in ((2.13,.14),(.97,.15),(.14,.28))]; box((W/2,0,.585),(W-.26,.026,.62),'Paint',G,.002)
    for f in (-1,1): frame(W-.26,1.02,[(0,0),(0,.026),(.010,.026),(.022,.016),(.022,0)],'Paint',(W/2,0,1.555),G) if f<0 else None
    o=pane((W/2,0,1.555),W-.26,1.02); [pane((W/2-(W-.26)/2+i*.05,.001,1.555),.0011,1.02,'Dark',(.1,.1,.09)) for i in range(1,23)]; [pane((W/2,.001,1.045+i*.05),W-.26,.0011,'Dark',(.1,.1,.09)) for i in range(1,20)]
    card('Booth','door',(W/2,-.0135,1.42) ,.56,.2653); box((W/2,-.0085,1.42),(.575,.007,.28),'Plated',(.6,.6,.6),.001)
    for s in (-1,1):
        box((W-.065,s*.0245,1.04),(.052,.005,.21),'Brass',(1,.8,.6),.002); lathe([(.011,0),(.011,s*.022),(.024,s*.030),(.030,s*.044),(.027,s*.058),(.014,s*.064),(0,s*.065)],(W-.065,s*.024,1.055),'Y',28,'Brass',(1,.8,.6)); box((W-.065,s*.0275,.975),(.003,.001,.013),'Black',(1,1,1),0); lathe([(.0045,0),(.0045,s*.0008),(0,s*.0008)],(W-.065,s*.0272,.982),'Y',12,'Black')
    box((W/2,-.0235,.10),(W-.05,.003,.18),'Plated',(.7,.7,.7),.001); [lathe([(.010,z),(.010,z+.11)],(0,-.024,0),'Z',12,'Plated') for z in (.20,1.05,1.90)]
# ---- the locker of the transit police. Origin of the body: middle of the front at the floor is y -.24; back at +.24
def locker_body():
    C=(.075,.115,.17); W,D,H=.76,.48,1.92; t=.012
    box((0,D/2-t/2,H/2),(W,t,H),'Paint',C,.001); [box((s*(W/2-t/2),0,H/2),(t,D,H),'Paint',C,.002) for s in (-1,1)]; [box((0,0,z),(W,D,t),'Paint',C,.002) for z in (t/2+.05,H-t/2)]; box((0,-.01,.028),(W-.03,D-.04,.055),'Rubber',(1,1,1),.001)
    for s in (-1,1): box((s*(W/2-.018),-D/2+.010,H/2+.02),(.034,.020,H-.06),'Paint',C,.002)
    box((0,-D/2+.010,H-.030),(W-.03,.020,.05),'Paint',C,.002); box((0,-D/2+.010,.078),(W-.03,.020,.04),'Paint',C,.002)
    # inside: rack with felt, a shelf with shells and a helmet box, a coat hook, a first aid tin
    box((0,.20,.26),(W-.04,.05,.05),'Walnut',(1,1,1),.004); box((0,.205,1.10),(W-.04,.045,.055),'Walnut',(1,1,1),.004); box((0,.06,1.52),(W-.03,.34,.010),'Paint',C,.001)
    for i in range(5): box((-.24+i*.105+.01*(i%2),.06,1.565),(.085,.12,.075),'Enamel',[(.55,.05,.03),(.55,.05,.03),(.10,.22,.12)][i%3],.002,(0,0,.06*(i%3-1)))
    for i in range(3): box((-.20+i*.105,.07,1.64),(.085,.12,.072),'Enamel',(.55,.05,.03),.002,(0,0,.10*(i-1)))
    box((.24,.05,1.60),(.17,.22,.14),'Enamel',(.85,.85,.80),.010); box((.24,-.062,1.60),(.070,.002,.022),'Enamel',(.6,.03,.02),0); box((.24,-.062,1.60),(.022,.002,.070),'Enamel',(.6,.03,.02),0)
    card('Booth','badge',(-.0,.2385-.012,1.36),.17,.1983); lathe([(0,-.10),(.022,-.098),(.024,-.07),(.017,-.05),(.017,.08),(.020,.085),(.020,.10),(0,.10)],(.28,.0,.16),'Z',18,'Black')
def locker_door(): # hinge at x 0 on the left, the leaf runs to +X (-X in the game)... its front to -Y
    C=(.085,.13,.19); W,H=.70,1.78; box((-W/2,0,H/2),(W,.018,H),'Paint',C,.003); box((-W/2,.010,H/2),(W-.06,.020,H-.06),'Paint',(.07,.10,.15),.002)
    for g in (.14,1.60):
        for i in range(5): box((-W/2,-.0105,g+i*.022-.04),(.30,.004,.007),'Black',(.5,.5,.5),.001)
    card('Booth','badge',(-W/2,-.0098,1.29),.20,.2333); card('Booth','locker',(-W/2,-.0098,1.06),.40,.12)
    slab(rr(.050,.150,.008,4),0,.004,'Plated',(.8,.8,.8),.001,(pi/2,0,0),(-W+.075,-.009,.96)); tube(soft([(-W+.075,-.012,1.00),(-W+.075,-.040,1.00),(-W+.075,-.046,.985),(-W+.075,-.046,.925),(-W+.075,-.040,.910),(-W+.075,-.012,.910)],5),.0065,'Plated',(1,1,1),12)
    [lathe([(.009,z),(.009,z+.09)],(0,-.006,0),'Z',12,'Plated') for z in (.16,.85,1.54)]
    card('Booth','calendar',(-W/2,.0208,1.20),.22,.2883,(0,0,pi)); 
run({k:v for k,v in list(globals().items()) if callable(v) and k in ('phone_body','phone_receiver','phone_cord','booth_map','booth_board','booth_clock','booth_lever_box','booth_lever','booth_desk','booth_chair','booth_mic','booth_mug','booth_log','booth_lamp','booth_glass','booth_glass_side','booth_door','locker_body','locker_door')})
