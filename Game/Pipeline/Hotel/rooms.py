"""The guest room: bed, case furniture, lamps, bathroom, doors. Original work, built from code (see kit.py).
blender -b --factory-startup -P rooms.py -- <output folder> [only,these]"""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from kit import *
from cloth import *
CREAM=(.62,.55,.42); MILK=(.80,.76,.68)

def headboard():
    """fluted upholstery in a walnut frame, stepped at the shoulders"""
    y=.995; W,H=1.68,1.20
    box((0,y+.055,H/2),(W-.02,.03,H-.03),'Walnut',bevel=.004)
    for s in (-1,1): box((s*(W/2-.025),y+.035,H/2-.03),(.05,.075,H-.06),'Walnut',bevel=.008); box((s*(W/2-.056),y+.012,H/2-.03),(.010,.018,H-.10),'Brass',bevel=.002)
    box((0,y+.035,H-.025),(W,.08,.05),'Walnut',bevel=.010,seg=3); box((0,y+.012,H-.056),(W-.11,.018,.010),'Brass',bevel=.002)
    n=13; w=(W-.125)/n
    for k in range(n):
        x=-(W-.125)/2+(k+.5)*w; P=[]
        for i in range(9): t=i/8*pi; P.append((x-w/2*math.cos(t)*.985,-.050*math.sin(t)**.75))
        S=[]
        for z,q in ((.20,.5),(.22,.95),(.5,1),(.8,1),(H-.10,1),(H-.075,.92),(H-.064,.5)): S.append([(a+(noise.noise(Vector((k*3.1,z*4,0)))*.002),y+.030+b*q,z) for a,b in P]+[(x+w/2*.985,y+.045,z),(x-w/2*.985,y+.045,z)])
        loft(S,'Taupe',smooth=50)['soft']=1
BW,BL,BY=1.42,1.92,.01   # the mattress; the cover hangs out to the full width
def bedbase():
    box((0,BY,.20),(BW,BL,.21),'Taupe',bevel=.018,seg=3); box((0,BY,.312),(BW+.005,BL+.005,.012),'Taupe',bevel=.004)
    for x in (-BW/2+.08,BW/2-.08):
        for y in (-.89,.88): lathe([(.034,.10),(.022,0),(0,0)][::-1],(x,y,0),'Z',16,'Walnut')
        lathe([(.030,.094),(.034,.10),(0,.10)],(x,-.89,0),'Z',16,'Brass')
def mattress(wrinkle=0.,n=10):
    o=cushion((0,BY,.44),(BW-.015,BL-.02,.245),'Linen',.10,.0045,n=n,corner=.07,wrinkle=0.,seed=3)
    if wrinkle:
        for v in o.data.vertices:
            if v.co.z>.5: k=noise.noise(Vector((v.co.x*2.1+v.co.y*3.4,v.co.y*1.3,2)))+.5*noise.noise(Vector((v.co.x*6+v.co.y*9,v.co.y*4,5))); v.co.z+=wrinkle*(1-abs(k)*2.2)
    return o
def lean(x,y,z,tilt,yaw=0.,roll=0.): return Matrix.Translation((x,y,z))@Matrix.Rotation(yaw,4,'Z')@Matrix.Rotation(tilt,4,'X')@Matrix.Rotation(roll,4,'Y')
def bed(name):
    fresh(1); headboard(); bedbase(); mattress()
    # the duvet drops over the mattress and is then smoothed by a maid's hand
    nx,ny=54,42; w,d=2.06,1.86; a=solid((0,BY,.435),(BW+.005,BL,.27),.045); b=solid((0,BY,.18),(BW+.04,BL+.03,.32),.02)
    o=gridobj(w,d,nx,ny,(0,-.27,.60)); r=random.Random(4)
    for v in o.data.vertices: v.co.z+=r.uniform(0,.002)
    settle(o,70,.45,3.,26,1.6,6,0,gap=.005); G=smooth(rows(o,nx,ny),2)
    for q in (a,b,o): bpy.data.objects.remove(q,do_unlink=True)
    cell=(w/nx,d/ny); quilt(G,cell,'Linen',.042,puff=.010,cells=(5,4),wrinkle=.003)
    lay(G,cell,0,nx,ny-9,ny-1,.047,'Linen',.012,wrinkle=.002,seed=5)      # the sheet turned down over it
    lay(G,cell,0,nx,8,20,.043,'Runner',.010,wrinkle=.0015,seed=9)
    for x,s in ((-.355,1),(.355,2)):
        pillow(lean(x,.865,.80,1.22,.02*s-.03),.72,.48,6,seed=s); pillow(lean(x*.95,.66,.715,.86,-.05*s+.07),.70,.46,6,seed=s+7)
    finish(name)
def slept(name):
    fresh(2); headboard(); bedbase(); mattress(.007,22)
    nx,ny=54,50; w,d=1.98,1.90; a=solid((0,BY,.435),(BW+.01,BL+.01,.275),.045); b=solid((0,BY,.18),(BW+.04,BL+.03,.32),.02)
    o=gridobj(w,d,nx,ny,(0,-.14,.60)); r=random.Random(8); me=o.data
    for v in me.vertices: v.co.z+=r.uniform(0,.004)
    # someone threw the near corner of the cover back towards the foot and got up in a hurry
    vg=o.vertex_groups.new(name='hand'); held=[j*(nx+1)+i for j in range(ny+1) for i in range(nx+1) if j>=ny-3 and i>nx*.42]; vg.add(held,1,'REPLACE')
    o.shape_key_add(name='Basis'); over=o.shape_key_add(name='over'); up=o.shape_key_add(name='up')
    for i in held:
        c=me.vertices[i].co; u=(c.x+.1)/1.1; t=Vector((c.x-.28-.15*u,-.12-.42*u+.10*math.sin(u*9),.70+.03*math.sin(u*7))); over.data[i].co=t; up.data[i].co=c+Vector((0,0,.62))
    for k,A in ((over,((8,0),(44,1))),(up,((1,0),(14,.55),(26,1),(44,.10),(52,0)))):
        for f,x in A: k.value=x; k.keyframe_insert('value',frame=f)
    settle(o,86,.40,.55,20,1.4,7,.012,'hand',gap=.006); G=smooth(rows(o,nx,ny),1)
    for q in (a,b,o): bpy.data.objects.remove(q,do_unlink=True)
    quilt(G,(w/nx,d/ny),'Linen',.034,puff=.006,cells=(5,5),wrinkle=.006)
    pillow(lean(-.40,.80,.76,1.05,.10),.72,.48,6,seed=3); pillow(lean(.34,.63,.665,.16,-.34),.72,.48,5,seed=4,dentat=(.03,.02,.075)); pillow(lean(.50,.88,.86,1.18,-.12,.10),.70,.46,6,seed=5); pillow(lean(-.52,.52,.655,.10,.62),.70,.46,5,seed=6,dentat=(-.05,0,.05))
    finish(name)

def leg(x,y,h,r=.018,mat='Walnut'): lathe([(0,0),(r*.62,0),(r*.66,.004),(r,h*.9),(r,h)],(x,y,0),'Z',14,mat); lathe([(0,-.0004),(r*.68,-.0004),(r*.72,.030),(r*.74,.031)][::1]+[(0,.031)],(x,y,0.0004),'Z',14,'Brass')
def drawer(x,z,w,h,y,mat='Burl',handle='pull'):
    box((x,y,z),(w-.006,.020,h-.006),mat,bevel=.003)
    if handle=='pull': pull((x,y-.010,z+h*.12),min(.16,w*.4))
    elif handle: knob((x,y-.010,z))
def nightstand(name):
    fresh(3); W,D,H=.50,.42,.58
    slab(rr(W,D,.035,5),H-.028,.028,'Walnut',bevel=.006,seg=3); slab(rr(W-.012,D-.012,.030,5),H-.036,.008,'Brass',bevel=.001)
    for s in (-1,1): box((s*(W/2-.022),.0,.31),(.022,D-.03,.47),'Walnut')
    box((0,D/2-.022,.31),(W-.05,.012,.47),'Walnut'); box((0,.0,.09),(W-.03,D-.03,.022),'Walnut'); box((0,.004,.36),(W-.05,D-.04,.018),'Walnut')
    drawer(0,.455,W-.066,.165,-D/2+.024); box((0,.01,.455),(W-.08,D-.06,.15),'Oak')
    for x in (-.20,.20):
        for y in (-.155,.155): leg(x,y,.08)
    # a book and the hotel's folder left on the shelf
    box((-.07,-.02,.114),(.15,.21,.026),'Burgundy',bevel=.003,rot=(0,0,.2)); box((-.068,-.021,.114),(.146,.212,.020),'Linen',bevel=.001,rot=(0,0,.2)); box((.10,.02,.107),(.17,.23,.010),'Leather',bevel=.002,rot=(0,0,-.1)); finish(name)
def shade(z0,z1,r0,r1,c=(0,0),ribs=0,mat='Lamp',tint=CREAM,n=36,trim='Brass'):
    """a lined shade, open above and below, on a wire spider"""
    t=.0025; lathe([(r0,z0),(r1,z1),(r1-t,z1),(r0-t,z0),(r0,z0)],(c[0],c[1],0),'Z',n,mat,tint,50)
    for r,z in ((r0,z0),(r1,z1)): lathe([(r+.0012,z-.004),(r+.0024,z),(r+.0012,z+.004),(r-t-.001,z+.004),(r-t-.001,z-.004),(r+.0012,z-.004)],(c[0],c[1],0),'Z',n,trim)
    for k in range(3): a=k*2*pi/3; tube([(c[0],c[1],z1-.03),(c[0]+(r1-t)*math.cos(a),c[1]+(r1-t)*math.sin(a),z1-.004)],.0016,trim,n=6)
    lathe([(.0,z1-.034),(.010,z1-.034),(.010,z1-.022),(.004,z1-.018),(.004,z1-.006),(.008,z1+.002),(.006,z1+.012),(0,z1+.015)],(c[0],c[1],0),'Z',14,trim)
def bulb(c,r=.028): lathe([(0,-r*1.0),(r*.55,-r*.85),(r,0),(r*.85,r*.6),(r*.5,r*1.25),(r*.45,r*1.6),(0,r*1.6)][::1],c,'Z',16,'Lamp',(1.,.86,.62)); lathe([(0,r*1.55),(r*.5,r*1.55),(r*.5,r*2.5),(r*.62,r*2.5),(r*.62,r*3.6),(0,r*3.6)],c,'Z',14,'Brass')
def lamp_bed(name):
    fresh(4); lathe([(0,0),(.082,0),(.084,.004),(.084,.012),(.070,.016),(.070,.028),(.056,.032),(.056,.044),(.020,.050),(0,.050)],n=36,mat='Brass')
    lathe([(0,.05),(.022,.05),(.034,.075),(.045,.115),(.042,.165),(.026,.215),(.014,.245),(0,.246)],n=32,mat='MarbleBlack'); lathe([(0,.243),(.018,.243),(.020,.250),(.012,.262),(.007,.27),(.007,.53),(0,.53)],n=20,mat='Brass')
    lathe([(0,.345),(.016,.345),(.018,.35),(.018,.392),(.012,.40),(0,.40)],n=18,mat='Black'); lathe([(0,.40),(.012,.40),(.030,.428),(.032,.445),(.024,.468),(.010,.480),(0,.481)],n=18,mat='Lamp',tint=(1.,.86,.62)); tube([(.017,0,.37),(.032,0,.366)],.003,'Brass',n=8); shade(.32,.545,.160,.115)
    tube(soft([(0,.07,.010),(.01,.12,.006),(.05,.150,.0045),(.10,.135,.0045)],5),.003,'Black',n=7); finish(name)
def dresser(name):
    fresh(5); W,D,H=1.30,.48,.80
    slab(rr(W,D,.05,6),H-.03,.03,'Walnut',bevel=.008,seg=3); slab(rr(W-.014,D-.014,.044,6),H-.038,.008,'Brass',bevel=.001)
    box((0,.008,.43),(W-.03,D-.03,.665),'Walnut',bevel=.02,seg=3); y=-D/2+.024
    for i in range(3):
        for s in (-1,1): drawer(s*.307,.655-i*.205,.605,.200,y-.006)
    box((0,y-.004,.45),(.008,.014,.61),'Brass',bevel=.002)
    for s in (-1,1): box((s*(W/2-.028),y+.001,.45),(.014,.020,.62),'Walnut',bevel=.004)
    box((0,.0,.075),(W-.10,D-.08,.05),'Black')
    for x in (-.57,.57):
        for y_ in (-.185,.185): leg(x,y_,.10,.022)
    finish(name)
def desk(name):
    fresh(6); W,D,H=1.20,.58,.76
    slab(rr(W,D,.045,6),H-.030,.030,'Walnut',bevel=.007,seg=3); slab(rr(W-.014,D-.014,.04,6),H-.037,.007,'Brass',bevel=.001); slab(rr(.62,.40,.012,3,-.12,-.03),H-.0005,.0022,'Leather',bevel=.0008)
    box((.40,.012,.42),(.36,D-.05,.60),'Walnut'); y=-D/2+.026
    for i,h in enumerate((.17,.17,.24)): drawer(.40,(.63,.46,.255)[i],.345,h,y)
    box((-.19,.03,.665),(.80,D-.08,.115),'Walnut'); drawer(-.19,.665,.78,.105,y+.012,'Burl','pull'); box((-.19,D/2-.03,.52),(.80,.016,.25),'Walnut')
    for y_ in (-.225,.225): leg(-.545,y_,.61,.024); leg(.255,y_,.13,.02); leg(.545,y_,.13,.02)
    tube([(-.545,-.225,.16),(-.545,.225,.16)],.008,'Brass')
    lathe([(0,0),(.028,0),(.028,.003),(.016,.004),(.016,-.0)],(.46,.20,H+.0005),'Z',16,'Black'); finish(name)
def deskchair(name):
    fresh(7)
    for k in range(5):
        a=k*2*pi/5+pi/2; d=Vector((math.cos(a),math.sin(a),0)); tube([d*.03+Vector((0,0,.125)),d*.14+Vector((0,0,.118)),d*.268+Vector((0,0,.082))],lambda t: .024-.008*t,'Plated',n=12,flat=1.); castor((d.x*.262,d.y*.262,.080),.026,'Black',.020,a+1.3,'Black')
    lathe([(0,.085),(.040,.085),(.044,.10),(.044,.15),(.032,.16),(.030,.165),(.030,.28),(.018,.283),(.018,.40),(0,.40)],n=24,mat='Black'); box((0,.01,.402),(.22,.26,.03),'Black',bevel=.008); tube([(.10,.02,.40),(.24,.03,.395)],.006,'Plated'); box((.255,.03,.394),(.05,.022,.010),'Black',bevel=.004)
    slab(rr(.47,.45,.09,6),.415,.018,'Walnut',bevel=.005); cushion((0,-.01,.482),(.485,.475,.105),'Taupe',.32,.004,corner=.20,seed=2)
    # back: a curved padded shield
    S=[]; n=16
    for j in range(15):
        z=.545+.375*(.5-.5*math.cos(pi*j/14))**.9; k=(z-.545)/.375; e=max(0,1-min(1,abs(2*k-1))**7)**.5; hw=.225*(1-.10*k)*(.80+.20*e); R=[]
        for i in range(n+1): u=2*i/n-1; R.append((hw*u,.175+.055*k+.05*(1-u*u)-.004-.040*(1-u**6)*e,z))
        for i in range(n,-1,-1): u=2*i/n-1; R.append((hw*u,.175+.055*k+.05*(1-u*u)+.004+.018*e,z))
        S.append(R)
    loft(S,'Taupe',smooth=60)['soft']=1; tube([(0,.03,.40),(0,.16,.41),(0,.225,.47),(0,.268,.62),(0,.285,.72)],.016,'Plated',flat=1.6)
    for s in (-1,1): tube(soft([(s*.19,.0,.425),(s*.258,.0,.43),(s*.272,-.0,.50),(s*.272,.02,.625),(s*.268,.10,.655),(s*.225,.225,.665)],4),.011,'Plated',n=10); slab(rr(.05,.24,.024,5),0,.024,'Walnut',bevel=.008,c=(s*.272,-.025,.632),seg=3)
    finish(name)
def hanger(x,y,z,yaw,r):
    q=[tube(soft([(0,0,.0),(0,0,.030),(.018,0,.052),(.006,0,.074),(-.016,0,.062)],4),.0018,'Plated',n=6),tube(soft([(-.205,0,-.085),(-.17,0,-.062),(-.06,0,-.012),(0,0,.004),(.06,0,-.012),(.17,0,-.062),(.205,0,-.085)],3),.0075,'Oak',n=8,flat=1.4),tube([(-.185,0,-.076),(.185,0,-.076)],.0045,'Oak',n=8)]
    move(q,Matrix.Translation((x,y,z-.068))@Matrix.Rotation(yaw,4,'Z'))
def wardrobe(name):
    """two leaves on a track; both are pushed to the left"""
    fresh(8); W,D,H=1.12,.60,2.10; t=.022; y=-D/2
    for s in (-1,1): box((s*(W/2-t/2),0,H/2),(t,D,H-.004),'Walnut')
    box((0,D/2-.008,H/2),(W-.02,.012,H-.06),'Walnut'); box((0,0,H-.03),(W-.03,D-.01,.05),'Walnut'); box((0,.01,.06),(W-.03,D-.03,.022),'Walnut'); box((0,-.0,.025),(W-.04,D-.06,.05),'Black')
    for yy in (y+.032,y+.066): box((0,yy,H-.062),(W-.05,.008,.014),'Plated',bevel=.001); box((0,yy,.074),(W-.05,.006,.008),'Plated',bevel=.001)
    for k,(x,yy) in enumerate(((-.262,y+.066),(-.215,y+.032))):
        box((x,yy,1.065),(.545,.020,1.96),'Walnut'); box((x,yy-.0085,1.065),(.44,.006,1.80),'Burl',bevel=.002); frame(.452,1.812,[(0,0),(0,.008),(.006,.010),(.012,.008),(.012,0)],'Brass',(x,yy-.0095,1.065)); lathe([(.026,0),(.026,-.003),(.022,-.004),(.018,.004),(0,.005)],(x+.245,yy-.010,1.0),'Y',22,'Brass')
    # open half: shelf with the safe, rail, hangers, a laundry bag, an iron on its hook
    box((.0,.04,1.76),(W-.05,D-.12,.020),'Walnut'); box((.05,.04,1.05),(.018,D-.12,1.40),'Walnut'); rod((.055,.02,1.67),(W/2-t,.02,1.67),.012,'Brass',n=14); [lathe([(.024,0),(.024,-s*.006),(.014,-s*.008),(.014,-s*.02),(0,-s*.02)],(x,.02,1.67),'X',14,'Brass') for x,s in ((.058,-1),(W/2-t,1))]
    r=random.Random(3)
    for k,x in enumerate((.13,.165,.205,.30,.34,.42,.475)): hanger(x,.02,1.682,pi/2+r.uniform(-.18,.18),r)
    box((.30,.06,.46),(.48,D-.18,.020),'Walnut'); box((.30,.07,.60),(.38,.33,.25),'Grey',bevel=.006); fy=-.10
    box((.30,fy,.60),(.352,.014,.222),'Black',bevel=.004); box((.375,fy-.010,.63),(.10,.008,.115),'Grey',bevel=.003)
    for i in range(4):
        for j in range(3): box((.350+j*.025,fy-.016,.670-i*.025),(.018,.006,.018),'Enamel',bevel=.002)
    box((.375,fy-.0155,.697-.002),(.07,.002,.012),'Lamp',(.02,.10,.03),0); lathe([(.022,0),(.022,-.012),(.018,-.018),(0,-.018)],(.22,fy-.006,.60),'Y',20,'Plated'); box((.22,fy-.024,.60),(.052,.012,.012),'Plated',bevel=.004)
    for z in (.52,.68): rod((.126,fy-.002,z-.02),(.126,fy-.002,z+.02),.005,'Plated',n=8)
    G=[[(.18+.26*i/14,-.05-.03*math.sin(i*.9)*(1-j/10*.6)-.05*math.sin(j/10*pi),1.44-.42*j/10) for i in range(15)] for j in range(11)]; tube(soft([(.20,-.05,1.44),(.28,.02,1.60),(.31,.02,1.685),(.34,.02,1.60),(.42,-.05,1.44)],4),.003,'Linen',n=6); sheet(G,'Linen',.03,side=0)
    [box((.28+k*.004,.02,1.79+k*.018),(.40-.02*k,.34,.017),'Taupe',bevel=.007,seg=3) for k in range(3)]; finish(name)
def minibar(name):
    fresh(9); W,D,H=.48,.50,.60; y=-D/2
    box((0,.022,.31),(W,D-.055,.565),'Black',bevel=.008,seg=3); box((0,y+.030,.325),(W-.004,.010,.53),'Rubber',bevel=.003); d=box((0,y+.015,.325),(W,.028,.535),'Walnut',bevel=.006); frame(W-.01,.525,[(0,0),(0,.005),(.012,.007),(.014,.004),(.014,0)],'Brass',(0,y+.0025,.325))
    box((.205,y+.004,.40),(.016,.012,.20),'Brass',bevel=.004); lathe([(.010,0),(.010,-.003),(0,-.003)],(.17,y+.001,.545),'Y',14,'Brass'); box((-.12,y+.0005,.545),(.10,.002,.030),'Brass',bevel=.001)
    for z in (.065,.585): box((-W/2+.03,y+.02,z),(.05,.034,.008),'Plated',bevel=.002)
    box((0,y+.05,.032),(W-.03,.02,.034),'Black'); [box((-.18+k*.03,y+.038,.033),(.018,.006,.022),'Grey',bevel=.001) for k in range(13)]
    [lathe([(0,0),(.018,0),(.020,.004),(.018,.028),(0,.028)],(x,z,0),'Z',12,'Rubber') for x in (-.2,.2) for z in (-.17,.2)]
    # condenser at the back
    for k in range(9): rod((-.19,D/2-.009,.12+k*.05),(.19,D/2-.009,.12+k*.05),.0025,'Black',n=6)
    [rod((x,D/2-.012,.10),(x,D/2-.012,.54),.0025,'Black',n=6) for x in (-.15,-.05,.05,.15)]; lathe([(0,0),(.07,0),(.075,.02),(.06,.07),(0,.09)],(0,D/2-.085,.0),'Z',18,'Black'); finish(name)
def phone(name):
    fresh(10); C=(.36,.33,.26)
    W=.20; S=[]
    for x,q in ((-.108,.80),(-.104,1),(.104,1),(.108,.80)):
        c=.5*(1-q); S.append([(x,y*q,.004+z*q+c*.02) for y,z in ((-.100,0),(-.100,.018),(-.094,.026),(.052,.066),(.094,.070),(.100,.062),(.100,0))])
    b=loft(S,'Enamel',smooth=30); 
    tilt=.272; at=lambda x,v,up=0: Vector((x,-.094+v*math.cos(tilt)-up*math.sin(tilt),.0305+v*math.sin(tilt)+up*math.cos(tilt)))
    for i in range(4):
        for j in range(3): box(at(.030+j*.026,.082-i*.019,.003),(.019,.013,.007),'Grey',bevel=.0025,rot=(tilt,0,0))
    for i in range(3): box(at(.056+(i-1)*.026,.105,.002),(.021,.008,.005),'Black',bevel=.002,rot=(tilt,0,0))
    box(at(.056,.127,.001),(.075,.014,.003),'Black',bevel=.001,rot=(tilt,0,0)); box(at(.056,.010-.002,.001),(.076,.008,.003),'Linen',bevel=.0006,rot=(tilt,0,0)); box(at(.094,.127,.002),(.010,.012,.005),'Lamp',(.5,.03,.02),.002,rot=(tilt,0,0))
    # cradle and handset
    for v in (.028,.132): box(at(-.058,v,.003),(.062,.030,.012),'Enamel',bevel=.004,rot=(tilt,0,0))
    H=[]; 
    for k in range(17):
        t=k/16*2-1; up=.030+.016*(1-t*t); v=.082+.080*t; e=abs(t)**6; w=.020+.009*e; h=.011+.004*e; o=at(-.058,v,up-.010*e); n_=Vector((0,-math.sin(tilt),math.cos(tilt))); H.append([o+Vector((w*math.cos(a),0,0))+n_*h*math.sin(a) for a in [i*2*pi/14 for i in range(14)]])
    loft(H,'Enamel',smooth=50); m=Matrix.Rotation(tilt,4,'X')
    for v in (.010,.154): p=at(-.058,v,.018); move([lathe([(0,-.010),(.019,-.010),(.026,-.004),(.028,.006),(.024,.013),(0,.013)],(0,0,0),'Z',20,'Enamel')],Matrix.Translation(p)@m)
    C_=[]; N=150
    for k in range(N+1): t=k/N; a=t*2*pi*21; base=Vector((-.078-.026*math.sin(t*pi)*1.0,-.078+.10*t,.012+.0*t)); C_.append(base+Vector((.0055*math.cos(a),0,.0055*math.sin(a))))
    tube(C_,.0014,'Enamel',n=5); [box((x,y,.002),(.02,.012,.004),'Rubber',bevel=.001) for x in (-.085,.085) for y in (-.08,.08)]; finish(name)

def egg(w,d,z,y=0.,back=.62,n=36,p=2.25):
    """a toilet's outline: round in front, squarer behind"""
    P=[]
    for i in range(n):
        a=i*2*pi/n; c,s=math.cos(a),math.sin(a); q=p if s<0 else 3.4; x=w/2*math.copysign(abs(c)**(2/q),c); yy=(d*back if s<0 else d*(1-back))*math.copysign(abs(s)**(2/q),s); P.append((x,y+yy,z))
    return P
def toilet(name):
    fresh(11); y0=-.02
    # pan: foot, waist, bowl, rim, and down inside to the water
    L=[(.215,.47,0,.06),(.225,.48,.012,.06),(.205,.45,.05,.055),(.190,.43,.14,.045),(.215,.46,.22,.02),(.290,.50,.30,-.01),(.352,.535,.355,-.03),(.366,.545,.385,-.03),(.362,.540,.398,-.03),(.345,.52,.402,-.03),(.275,.40,.400,-.045),(.262,.385,.380,-.045),(.235,.34,.30,-.04),(.15,.22,.215,-.02),(.10,.15,.20,-.01)]
    loft([egg(w,d,z,y,.60) for w,d,z,y in L],'Porcelain',smooth=60)['soft']=1; loft([egg(.225,.32,.265,-.04,.6),egg(.226,.322,.2652,-.04,.6),egg(.10,.10,.2655,-.04,.6)],'Glass',(.30,.38,.38))
    # seat ring and lid, closed, with a shadow gap between
    loft([egg(w,d,z,-.03,.60) for w,d,z in ((.355,.505,.405),(.372,.522,.409),(.372,.522,.420),(.362,.512,.424))],'Enamel',smooth=40); loft([egg(w,d,z,-.03,.60) for w,d,z in ((.360,.510,.427),(.374,.525,.431),(.372,.523,.442),(.340,.49,.449),(.2,.3,.452))],'Enamel',smooth=50)
    for s in (-1,1): lathe([(0,-.02),(.012,-.02),(.012,.02),(0,.02)],(s*.085,.185,.428),'X',14,'Plated')
    # cistern
    pot([(.36,.33,.15,.035,0,.25),(.375,.345,.165,.035,0,.248),(.72,.365,.172,.035,0,.246),(.728,.360,.168,.033,0,.246)],'Porcelain'); pot([(.728,.375,.182,.036,0,.244),(.733,.38,.186,.038,0,.244),(.752,.38,.186,.038,0,.244),(.765,.362,.17,.034,0,.244),(.768,.36,.14,.03,0,.244)],'Porcelain')
    lathe([(.030,.764),(.030,.774),(.026,.777),(.0245,.774),(0,.774)],(0,.244,0),'Z',24,'Plated'); box((0,.244,.7745),(.0015,.048,.002),'Black',bevel=0)
    pot([(.33,.24,.20,.05,0,.20),(.37,.26,.20,.05,0,.21)],'Porcelain')
    # stop valve and hose, floor bolts, silicone line
    tube(soft([(-.155,.30,.38),(-.175,.30,.30),(-.18,.305,.20),(-.165,.315,.165)],5),.006,'Plated',n=8); lathe([(0,0),(.011,0),(.011,-.03),(.016,-.032),(.016,-.045),(0,-.046)],(-.165,.332,.16),'Y',14,'Plated'); lathe([(.020,0),(.020,-.004),(0,-.004)],(-.165,.337,.16),'Y',16,'Plated')
    for s in (-1,1): lathe([(.010,0),(.012,.004),(.010,.012),(0,.014)],(s*.108,.12,.018),'Z',12,'Enamel')
    finish(name)
def tap(x,y,z,h=.10,reach=.105,mat='Plated'):
    """a mixer: body, spout, lever"""
    lathe([(0,0),(.027,0),(.027,.004),(.022,.008),(.021,.05),(.0235,.054),(.0235,.066),(.020,.072),(0,.074)],(x,y,z),'Z',24,mat); tube(soft([(x,y,z+.036),(x,y-.04,z+h*.62),(x,y-reach*.75,z+h*.66),(x,y-reach,z+h*.55)],5),lambda t:.0135-.003*t,mat,n=12); lathe([(0,0),(.0105,0),(.0105,-.012),(.009,-.014),(0,-.012)],(x,y-reach*.985,z+h*.60),'Z',14,mat)
    tube([(x,y,z+.072),(x,y+.012,z+.085),(x,y+.055,z+h)],lambda t:.008-.003*t,mat,n=10,flat=1.5); lathe([(.0035,0),(.0035,-.001),(0,-.001)],(x,y-.0232,z+.06),'Y',10,'Lamp',(.45,.05,.04))
def vanity(name):
    fresh(12); W,D=.92,.52; T=.775; y=-D/2
    t=slab(rr(W,D,.012,3),T-.032,.032,'Marble',bevel=.004); c=lathe([(0,-.2),(1,-.2),(1,.2),(0,.2)],(0,0,0),'Z',40,'Marble'); c.data.transform(Matrix.Translation((0,-.02,T))@Matrix.Diagonal((.215,.165,1,1))); cut(t,[c])
    # undermounted basin
    E=lambda w,d,z: [(w*math.cos(i*2*pi/40),-.02+d*math.sin(i*2*pi/40),z) for i in range(40)]
    loft([E(.232,.182,T-.040),E(.232,.182,T-.030),E(.216,.166,T-.030),E(.211,.161,T-.045),E(.19,.142,T-.10),E(.14,.10,T-.138),E(.06,.045,T-.150),E(.024,.024,T-.153),E(.024,.024,T-.17),E(.07,.06,T-.17),E(.15,.11,T-.155),E(.205,.155,T-.105)],'Porcelain',smooth=60,loop=True)['soft']=1
    lathe([(.0235,-.004),(.0235,.002),(.019,.003),(.017,-.001),(0,-.001)],(0,-.02,T-.150),'Z',20,'Plated'); lathe([(.010,0),(.010,.003),(.006,.003),(.006,-.002),(0,-.002)],(0,.128,T-.062),'Y',14,'Plated')
    box((0,D/2-.010,T+.0525),(W,.020,.105),'Marble',bevel=.003); tap(0,.185,T-.001,.105)
    # cabinet with two doors and an open shelf below
    for sx in (-1,1): box((sx*(W/2-.031),.012,.595),(.022,D-.05,.30),'Walnut')
    box((0,D/2-.024,.595),(W-.07,.018,.30),'Walnut'); box((0,.012,.455),(W-.07,D-.06,.018),'Walnut'); box((0,y+.047,.735),(W-.07,.018,.02),'Walnut')
    for s in (-1,1): box((s*.219,y+.030,.60),(.432,.020,.275),'Burl',bevel=.003); knob((s*.045,y+.021,.63),.012); box((s*(W/2-.045),.0,.225),(.05,.44,.45),'Walnut',bevel=.005)
    box((0,.0,.14),(W-.10,D-.08,.022),'Walnut'); box((0,.01,.012),(W-.06,D-.09,.024),'Black'); 
    for s in (-1,1): box((s*(W/2-.045),y+.038,.225),(.012,.004,.40),'Brass',bevel=.001)
    # towels rolled on the shelf, soap, a glass
    for k in range(4): x=-.27+k*.135; P=[(.0,.0)]; roll(x,.0,.151+.055,.055,.34,'Terry')
    box((.27,.02,T+.004),(.105,.075,.008),'Porcelain',bevel=.003); box((.27,.02,T+.017),(.07,.045,.020),'Linen',bevel=.008,seg=3); lathe([(0,0),(.030,0),(.034,.095),(.032,.095),(.0285,.006),(0,.006)],(-.30,.04,T+.0005),'Z',24,'Glass',(.55,.60,.60))
    for k,h in enumerate((.085,.085,.07)): lathe([(0,0),(.013,0),(.014,.003),(.014,h*.7),(.007,h*.76),(.007,h*.80),(.0095,h*.80),(.0095,h),(0,h)],(.36+.035*(k%2),.10-.035*k,T+.0005),'Z',16,'Shade')
    finish(name)
def roll(x,y,z,r,L,mat='Terry',axis='Y'):
    """a rolled towel, its end showing the turns"""
    n=64; turns=3.2; P=[]; Q=[]
    for i in range(n+1): t=i/n; a=t*turns*2*pi; q=r*(.16+.84*t); P.append((q*math.cos(a),q*math.sin(a))); q-=r*.20; Q.append((max(.001,q)*math.cos(a),max(.001,q)*math.sin(a)))
    ring=P+Q[::-1]; M=(lambda u,v,l:(x+u,y+l,z+v)) if axis=='Y' else (lambda u,v,l:(x+l,y+u,z+v)); S=[[M(u*k,v*k,l) for u,v in ring] for l,k in ((-L/2,.94),(-L/2+.008,1),(L/2-.008,1),(L/2,.94))]; o=loft(S,mat,smooth=60); o['soft']=1; return o
def mirror(name):
    fresh(13); W,H=.80,.95; box((0,.008,H/2),(W-.02,.020,H-.02),'Black',bevel=.002); frame(W,H,[(0,-.018),(0,.016),(.004,.021),(.012,.021),(.016,.017),(.030,.017),(.032,.012),(.032,-.006)],'Brass',(0,0,H/2))
    # bevelled edge of the glass, then the glass
    frame(W-.06,H-.06,[(0,-.004),(0,.0060),(.022,.0092),(.024,-.004)],'Mirror',(0,0,H/2)); box((0,-.0045,H/2),(W-.10,.0094,H-.10),'Mirror',bevel=0)
    for z in (0.012,H-.012): box((0,-.021,z),(.10,.008,.020),'Brass',bevel=.003); [box((s*.030,-.0255,z),(.024,.004,.010),'Brass',bevel=.0015) for s in (-1,0,1)]
    finish(name)
def mirror_tall(name):
    fresh(14); W,H=.60,1.70; box((0,.012,H/2),(W-.02,.018,H-.02),'Walnut',bevel=.002); frame(W,H,[(0,-.022),(0,.018),(.006,.024),(.030,.020),(.040,.014),(.046,.014),(.046,-.006)],'Walnut',(0,0,H/2)); frame(W-.076,H-.076,[(0,.0),(0,.0165),(.005,.0185),(.010,.0165),(.010,0)],'Brass',(0,0,H/2))
    frame(W-.09,H-.09,[(0,-.004),(0,.004),(.018,.0072),(.020,-.004)],'Mirror',(0,0,H/2)); box((0,-.0015,H/2),(W-.124,.0110,H-.124),'Mirror',bevel=0)
    for s in (-1,1): box((s*.2,.0225,H-.10),(.05,.003,.03),'Plated',bevel=.001)
    finish(name)
def tub(name):
    """a steel bath behind a tiled apron, with mixer, overflow and a grab bar"""
    fresh(15); W,D,H=1.72,.76,.60; L=[(H-.045,W-.012,D-.012,.02),(H-.040,W,D,.022),(H-.008,W,D,.024),(H,W-.014,D-.014,.022),(H-.001,W-.13,D-.13,.13),(H-.014,W-.155,D-.155,.14),(.42,W-.21,D-.19,.15),(.24,W-.32,D-.23,.15),(.175,W-.40,D-.29,.13),(.165,W-.55,D-.40,.09),(.163,W-1.2,D-.6,.05),(.150,W-1.2,D-.6,.05),(.150,W-.53,D-.38,.09),(.24,W-.29,D-.20,.15),(.42,W-.18,D-.16,.15),(H-.045,W-.12,D-.12,.13)]
    pot(L,'Porcelain',k=10,smooth=60,loop=True)['soft']=1
    box((0,-D/2+.030,.28),(W-.03,.030,.555),'Enamel',bevel=.004); [box((x,-D/2+.017,.285),(.40,.008,.46),'Enamel',bevel=.004) for x in (-.62,-.207,.207,.62)]; box((0,-D/2+.022,.018),(W-.03,.022,.036),'Black',bevel=.003)
    for s in (-1,1): box((s*(W/2-.03),.01,.28),(.026,D-.05,.55),'Enamel',bevel=.003)
    box((0,D/2-.03,.28),(W-.05,.02,.55),'Enamel',bevel=.003)
    x=W/2-.115; lathe([(.036,0),(.036,-.005),(.028,-.007),(.022,-.004),(0,-.004)],(x-.022,0,.47),'X',24,'Plated'); lathe([(.034,0),(.034,.004),(.028,.005),(.024,.001),(0,.001)],(W/2-.36,0,.1665),'Z',22,'Plated')
    # mixer on the rim at the tap end
    for s in (-1,1): lathe([(0,0),(.022,0),(.020,.006),(.015,.01),(.015,.028),(0,.03)],(W/2-.052,s*.075,H-.004),'Z',18,'Plated'); lathe([(0,0),(.016,0),(.024,.004),(.024,.018),(.020,.022),(0,.022)],(W/2-.052,s*.075,H+.024),'Z',8,'Plated')
    tube(soft([(W/2-.052,0,H-.004),(W/2-.052,0,H+.022),(W/2-.09,0,H+.030),(W/2-.17,0,H+.018)],4),lambda t:.017-.003*t,'Plated',n=12,flat=1.2); rod((W/2-.052,-.075,H+.014),(W/2-.052,.075,H+.014),.011,'Plated')
    tube(soft([(-.25,D/2-.115,.445),(-.25,D/2-.150,.448),(-.22,D/2-.158,.45),(.0,D/2-.158,.45),(.03,D/2-.150,.448),(.03,D/2-.115,.445)],3),.011,'Plated',n=10)
    # the bath mat over the side
    G=[[(-.52+.48*i/16+.004*math.sin(v*9),yy-.004*math.sin(i*1.1+v*3)*(1 if q else .3),z) for i in range(17)] for v,(yy,z,q) in enumerate(((-.265,.47,1),(-.268,.53,0),(-.285,.585,0),(-.305,H+.006,0),(-.345,H+.008,0),(-.374,H+.004,0),(-.392,.585,0),(-.394,.53,1),(-.396,.45,1),(-.394,.37,1)))]
    sheet(G,'Terry',.008,side=1)['soft']=1; finish(name,(1,2))
def shower_curtain(name):
    """rail, rings and a curtain drawn to one end; stands in front of the bath, base on the floor"""
    fresh(16); W,H=1.72,2.06; rod((-W/2,0,H-.03),(W/2,0,H-.03),.0125,'Plated',n=16); [lathe([(.032,0),(.032,-s*.005),(.018,-s*.012),(.0135,-s*.03),(0,-s*.03)],(s*W/2,0,H-.03),'X',20,'Plated') for s in (-1,1)]
    n=170; m=24; x0,x1=-.80,-.06; G=[]; cnt=11
    for j in range(m+1):
        v=j/m; z=H-.075-v*(H-.255); R=[]
        for i in range(n+1):
            u=i/n; f=math.sin(u*cnt*2*pi+1.7*noise.noise(Vector((u*5,.3+v*.7,1)))*(.5+v)+.5*math.sin(u*13)*v); amp=(.030+.040*noise.noise(Vector((u*7,v*.9,7))))*(.50+.50*v); R.append((x0+(x1-x0)*(u+.010*math.sin(u*cnt*4*pi))+.02*v*noise.noise(Vector((u*3,v*2,3))),f*amp+.012*noise.noise(Vector((u*9,v*3,2))),z+.004*f))
        G.append(R)
    sheet(G,'Linen',.0022)['soft']=1
    for k in range(cnt+1):
        x=x0+(x1-x0)*(k+.25)/cnt if k<cnt else x1-.01; tube([(x,.021*math.cos(a),H-.043+.030*math.sin(a)) for a in [i*2*pi/14 for i in range(14)]],.0018,'Plated',n=6,closed=True)
    finish(name,(1,2))
def towels(name):
    fresh(17); W=.62
    for s in (-1,1): lathe([(.026,.065),(.026,.060),(.016,.054),(.012,.046),(.012,-.03),(0,-.034)],(s*(W/2-.026),0,.455),'Y',20,'Plated')
    rod((-W/2+.01,-.02,.455),(W/2-.01,-.02,.455),.009,'Plated',n=14)
    def hung(x,w,drop,back,mat,seed,out_=.016):
        pr=[(out_+.012,.455-back+back*k/7) for k in range(8)]+[(-.02+(out_+.026)*math.cos(a)*1.,.458+(out_+.004)*math.sin(a)) for a in [pi*(k+.5)/8 for k in range(8)]]+[(-.02-out_-.020,.455-drop*k/12) for k in range(13)]
        pr=[(-.02+out_+.016 if i<8 else p[0],p[1]) for i,p in enumerate(pr)]; G=[]
        for j,(y,z) in enumerate(pr):
            f=min(1,abs(z-.455)/.12); G.append([(x+w*(i/22-.5)*(1-.02*f),y-(.0045*math.sin(i*.55+seed)+.004*noise.noise(Vector((i*.4,z*8,seed))))*f*(1 if j>7 else .4),z+(.003*math.sin(i*.7+seed) if j in (0,len(pr)-1) else 0)) for i in range(23)])
        o=sheet(G,mat,.013,side=0); o['soft']=1
        # woven band near the hem
        B=[r for r in G if r[0][1]<-.03 and -.02<r[11][2]-(.455-drop+.075)<.035]
        if len(B)>1: sheet([[Vector(p)-Vector((0,.0085,0)) for p in r] for r in B],'Linen',.002,side=0)['soft']=1
    hung(-.135,.255,.43,.36,'Terry',1.); hung(.145,.26,.41,.38,'Terry',3.3); hung(.145,.16,.25,.22,'Terry',5.1,.031); finish(name)

MOULD=[(0,-.018),(0,.010),(.003,.015),(.008,.018),(.013,.017),(.016,.012),(.022,.010),(.032,.009),(.040,.011),(.045,.016),(.049,.018),(.053,.016),(.055,.010),(.060,.008),(.062,.004),(.062,-.008)]
def painting(name,slot,w,h,scale=1.,mat='Gilt',mount=0.):
    fresh(18); P=[(a*scale,b) for a,b in MOULD]; e=P[-1][0]; frame(w,h,P,mat,(0,0,h/2)); a=e-.006
    if mount: frame(w-2*a,h-2*a,[(0,-.008),(0,-.001),(mount,-.001),(mount+.002,-.004),(mount+.002,-.008)],'Linen',(0,0,h/2)); a+=mount
    picture(w-2*a,h-2*a,(0,.0035,h/2),slot); box((0,.012,h/2),(w-.02,.010,h-.02),'Canvas',bevel=.001)
    for s in (-1,1): box((s*w*.36,.0185,h-.10*h),(.03,.003,.02),'Brass',bevel=.001)
    tube([(-w*.36,.0195,h*.9),(0,.0195,h*.9+.03),(w*.36,.0195,h*.9)],.0012,'Plated',n=5); 
    if scale>1: box((0,-.0125,e*.52),(.11,.004,.018),'Brass',bevel=.001)
    finish(name)
def sconce(name):
    """three slips of frosted glass, the middle one tallest, standing in a stepped bronze cup"""
    fresh(19); P=[(-.045,0),(.045,0),(.060,.025),(.060,.27),(.045,.285),(.045,.315),(.022,.325),(.022,.34),(-.022,.34),(-.022,.325),(-.045,.315),(-.045,.285),(-.060,.27),(-.060,.025)]
    slab(P,0,.012,'Brass',bevel=.003,rot=(pi/2,0,0),c=(0,.08,0)); y=.012
    def slip(x,w,d,z0,z1):
        R=lambda g,z: [(x+(w/2-g)*c,y+.050-(d-g)*s_,z) for c,s_ in [(math.cos(a)*(1 if abs(math.cos(a))<.98 else 1),math.sin(a)**.62 if math.sin(a)>0 else 0) for a in [i*pi/18 for i in range(19)]]]
        loft([R(.004,z0),R(0,z0+.004),R(0,z1-.006),R(.002,z1-.001),R(.006,z1)],'Lamp',CREAM,smooth=38)
        for z in (z0+.004,z1-.010): loft([R(-.0025,z-.003),R(-.0025,z+.003)],'Brass',smooth=38)
    slip(0,.066,.112,.060,.300); [slip(s*.056,.048,.084,.060,.225) for s in (-1,1)]
    for w,d,z,h in ((.172,.122,.044,.018),(.140,.108,.028,.018),(.100,.088,.012,.018),(.050,.060,.0,.014)):
        R=lambda g,z: [((w/2-g)*math.cos(a),y+.052-(d-g)*max(0,math.sin(a))**.7,z) for a in [i*pi/22 for i in range(23)]]; loft([R(.003,z),R(0,z+.003),R(0,z+h-.003),R(.003,z+h)],'Brass',smooth=38)
    box((0,.064,.31),(.05,.010,.012),'Brass',bevel=.003); lathe([(0,0),(.009,0),(.007,-.008),(0,-.010)],(0,.012,.0),'Z',14,'Brass'); finish(name)
def lever(x,z,s,y):
    """handle on its plate; s is which face"""
    box((x,s*(y+.003),z+.02),(.052,.006,.235),'Brass',bevel=.002); lathe([(.021,0),(.021,-s*-.006),(.0115,s*.010),(.0095,s*.040)][::1]+[(0,s*.040)],(x,s*(y+.005),z),'Y',20,'Brass'); tube(soft([(x,s*(y+.045),z),(x-.02,s*(y+.050),z),(x-.075,s*(y+.050),z+.001),(x-.115,s*(y+.043),z-.003)],4),lambda t:.0095-.002*t,'Brass',n=12,flat=1.3)
    for q in (-.09,.13): screws([(x,s*(y+.006),z+q)],.0045,'Y','Brass',s>0)
def door(name):
    """hinges at -X; the outside, with the card lock and the number plate, faces -Y; both handles stand 5 cm off the leaf"""
    fresh(20); W,H,T=.92,2.06,.044; box((0,0,H/2),(W,T,H),'Walnut',bevel=.003); y=T/2
    for s in (-1,1):
        for z,h in ((1.555,.86),(.62,.80)):
            frame(.70,h,[(0,-.001),(0,.004),(.008,.008),(.018,.007),(.026,.002),(.028,-.001)],'Walnut',(0,-y,z)) if s<0 else move([frame(.70,h,[(0,-.001),(0,.004),(.008,.008),(.018,.007),(.026,.002),(.028,-.001)],'Walnut',(0,-y,0))],Matrix.Translation((0,0,z))@Matrix.Rotation(pi,4,'Z'))
            box((0,s*(y+.0005),z),(.640,.003,h-.06),'Burl',bevel=.001); 
            if z>1: [box((x,s*(y+.003),z),(.004,.003,h-.10),'Brass',bevel=.0008) for x in (-.27,.27)]
        lever(W/2-.062,1.0,s,y); box((0,s*(y+.0015),.105),(W-.05,.003,.17),'Brass',bevel=.0008); screws([(x,s*(y+.003),z) for x in (-.41,-.14,.14,.41) for z in (.035,.175)],.004,'Y','Brass',s>0)
    # outside: card reader over the plate, peephole, number plate; inside: latch, deadbolt, fire notice in its frame
    box((W/2-.062,-y-.011,1.215),(.056,.022,.13),'Black',bevel=.006,seg=3); box((W/2-.062,-y-.0225,1.255),(.040,.002,.006),'Rubber',bevel=0); box((W/2-.050,-y-.0225,1.185),(.006,.002,.006),'Lamp',(.05,.6,.08),0)
    lathe([(.012,0),(.012,-.003),(.008,-.005),(.0065,-.002),(0,-.002)],(0,-y,1.55),'Y',18,'Brass'); lathe([(.0064,0),(.004,-.003),(0,-.004)],(0,-y,1.55),'Y',14,'Glass',(.02,.02,.02)); lathe([(.013,0),(.013,.004),(.008,.006),(0,.006)],(0,y,1.55),'Y',18,'Brass'); box((0,-y-.003,1.72),(.17,.006,.075),'Brass',bevel=.002)
    box((W/2-.062,y+.006,1.215),(.05,.012,.085),'Brass',bevel=.003); tube([(W/2-.062,y+.012,1.215),(W/2-.062,y+.026,1.215)],.009,'Brass'); box((W/2-.062,y+.028,1.215),(.012,.010,.045),'Brass',bevel=.003); box((W/2-.05,y+.008,1.42),(.075,.016,.03),'Brass',bevel=.003); tube([(W/2-.085,y+.02,1.42),(W/2-.03,y+.02,1.42)],.005,'Brass')
    frame(.20,.28,[(0,0),(0,.007),(.010,.007),(.010,0)],'Brass',(0,0,0)); f=bpy.context.scene.objects[-1]; bpy.data.objects.remove(f,do_unlink=True)
    for z in (.22,1.03,1.84): rod((-W/2-.004,-y-.004,z-.05),(-W/2-.004,-y-.004,z+.05),.0065,'Brass',n=12); box((-W/2+.018,-y-.001,z),(.04,.003,.098),'Brass',bevel=.0006); [lathe([(0,0),(.006,0),(.006,.004),(.003,.009),(0,.009)] if s>0 else [(0,0),(.006,0),(.006,-.004),(.003,-.009),(0,-.009)],(-W/2-.004,-y-.004,z+s*.05),'Z',10,'Brass') for s in (-1,1)]
    finish(name,(0,1))
def firedoor(name):
    """hinges at -X; the push bar is on the +Y face (the corridor side), the pull handle on -Y"""
    fresh(21); W,H,T=.88,2.06,.05; y=T/2; C=(.33,.31,.26)
    b=box((0,0,H/2),(W,T,H),'Enamel',bevel=.003); cut(b,[box((.09,0,1.50),(.30,.2,.70),'Enamel',bevel=0)])
    for s in (-1,1):
        f=frame(.352,.752,[(0,-.001),(0,.006),(.006,.010),(.022,.008),(.028,.001),(.028,-.012)],'Enamel',(0,-y,0)); move([f],Matrix.Translation((.09,0,1.50))@Matrix.Rotation(0 if s<0 else pi,4,'Z')); screws([(.09+a*.163,s*(y+.008),1.50+c) for a in (-1,1) for c in (-.33,-.11,.11,.33)],.004,'Y','Plated',s>0)
        box((0,s*(y+.0008),.14),(W-.06,.0024,.24),'Steel',bevel=.0006); screws([(x,s*(y+.0018),z) for x in (-.39,0,.39) for z in (.04,.24)],.004,'Y','Plated',s>0)
    box((.09,0,1.50),(.31,.007,.71),'Glass',(.14,.17,.15),0)
    # Georgian wire: a square mesh inside the pane
    for k in range(1,20): z=1.15+.70*k/20; box((.09,0,z),(.30,.0011,.0011),'Plated',bevel=0) 
    for k in range(1,9): box((-.06+.30*k/9,0,1.50),(.0011,.0011,.70),'Plated',bevel=0)
    # crash bar on the +Y side
    for s in (-1,1): box((s*.375,y+.020,1.0),(.075,.040,.13),'Grey',bevel=.008,seg=3); screws([(s*.375,y+.040,1.0+q) for q in (-.05,.05)],.004,'Y','Plated',True); box((s*.375,y+.058,1.0),(.022,.05,.034),'Grey',bevel=.005)
    tube([(-.385,y+.082,1.0),(.385,y+.082,1.0)],.0165,'Plated',n=16); 
    # pull side
    box((.36,-y-.002,1.03),(.075,.004,.30),'Steel',bevel=.001); tube(soft([(.36,-y,.93),(.36,-y-.045,.935),(.36,-y-.052,.96),(.36,-y-.052,1.10),(.36,-y-.045,1.125),(.36,-y,1.13)],3),.0095,'Plated',n=12); lathe([(.014,0),(.014,-.006),(.011,-.008),(0,-.008)],(.36,-y-.003,1.21),'Y',18,'Brass')
    # closer and its arm, hinges, sign plate
    box((-.24,y+.022,H-.075),(.25,.044,.055),'Grey',bevel=.008,seg=3); tube([(-.30,y+.05,H-.04),(-.10,y+.10,H-.03),(-.36,y+.05,H-.012)],.006,'Grey',n=8); lathe([(0,0),(.012,0),(.012,.012),(0,.012)],(-.30,y+.045,H-.05),'Z',12,'Plated')
    for z in (.25,1.03,1.81): rod((-W/2-.003,-y-.004,z-.055),(-W/2-.003,-y-.004,z+.055),.007,'Plated',n=12)
    box((-.27,y+.0012,1.55),(.20,.002,.20),'Paint',(.02,.16,.08),.0004); box((-.27,-y-.0012,1.55),(.20,.002,.20),'Paint',(.05,.10,.22),.0004)
    words('EXIT',(-.27,y+.0024,1.575),.075,'Enamel',rot=(pi/2,0,pi)); words('PUSH BAR TO OPEN',(-.27,y+.0024,1.505),.018,'Enamel',rot=(pi/2,0,pi)); words('FIRE DOOR',(-.27,-y-.0024,1.585),.030,'Enamel'); words('KEEP SHUT',(-.27,-y-.0024,1.530),.030,'Enamel'); finish(name,(0,1))

ALL=dict(h_bed=bed,h_bed_slept=slept,h_nightstand=nightstand,h_lamp_bed=lamp_bed,h_dresser=dresser,h_desk=desk,h_deskchair=deskchair,h_wardrobe=wardrobe,h_minibar=minibar,h_phone=phone,h_toilet=toilet,h_vanity=vanity,h_mirror=mirror,h_mirror_tall=mirror_tall,h_tub=tub,h_shower_curtain=shower_curtain,h_towels=towels,
 h_picture_d=lambda n:painting(n,'PrintTall',.56,.74,.9,'Walnut',.045),h_picture_large=lambda n:painting(n,'PrintLarge',1.50,1.0,1.5),h_sconce=sconce,h_door=door,h_firedoor=firedoor)
if __name__=='__main__': run(ALL)
