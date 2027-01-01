"""Segal's helicopter: a light utility machine for six, one engine, skids, a sliding door on the right. Original work, no real make.
blender -b --factory-startup -P heli.py -- <output folder> [only,these]
Built in the machine's own terms: a ahead, r right, z up, metres, the ground between the skids is zero. at() turns that into the space of setkit."""
import os, sys
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from setkit import *
from mathutils.bvhtree import BVHTree
RED=(.40,.030,.018); CREAM=(.66,.61,.49); GOLD=(.80,.66,.30); GREY=(.16,.17,.17); IRON=(1.5,1.5,1.5); HIDE=(.72,.46,.29)
FLOOR=.775; ROOF=2.150; STRIPE=1.075
def at(a,r,z): return (-r,-a,z)
def bx(a0,a1,r0,r1,z0,z1,mat='Paint',tint=GREY,bevel=.004): return box(at((a0+a1)/2,(r0+r1)/2,(z0+z1)/2),(abs(r1-r0),abs(a1-a0),abs(z1-z0)),mat,tint,bevel)
def bar(P,r,mat='Black',tint=IRON,n=10,**k): return tube([at(*p) for p in P],r,mat,tint,n,**k)
def here(): return [o for o in bpy.context.scene.objects if o.type=='MESH']
def group(make,m): # what make() builds, moved together
    old=set(o.name for o in here()); make(); move([o for o in here() if o.name not in old],m)
def drop(*O):
    for o in O: bpy.data.objects.remove(o,do_unlink=True)
def both(o,kind,other): # boolean with one other solid, which is used up
    use(o); m=o.modifiers.new('i','BOOLEAN'); m.operation=kind; m.solver='EXACT'; m.object=other; bpy.ops.object.modifier_apply(modifier='i'); drop(other); return o
#        ahead half width bottom top squareness
HULL=[(2.78,.05,1.02,1.12,2),(2.72,.24,.88,1.25,2.1),(2.58,.46,.76,1.43,2.2),(2.34,.68,.66,1.66,2.4),(2.02,.86,.60,1.92,2.6),(1.62,.99,.56,2.13,2.9),(1.20,1.07,.54,2.24,3.3),(.90,1.095,.54,2.27,3.6),(.24,1.10,.54,2.28,3.6),(-.42,1.10,.55,2.28,3.6),(-.95,1.07,.58,2.27,3.3),(-1.35,.96,.68,2.26,3.0),(-1.75,.76,.90,2.25,2.7),(-2.15,.54,1.22,2.25,2.4),(-2.55,.38,1.52,2.24,2.2),(-2.95,.31,1.68,2.25,2.1)]
def ring(w,z0,z1,p,n=44,grow=0.): # a rounded square, thinner at the top so the sides lean in
    P=[]
    for i in range(n):
        q=2*pi*i/n; c,s=math.cos(q),math.sin(q); x=math.copysign(abs(c)**(2/p),c); y=math.copysign(abs(s)**(2/p),s); P.append((x*(w+grow)*(1-.13*max(0,y)**2),(z0+z1)/2+y*((z1-z0)/2+grow)))
    return P
def hull(grow=0.,mat='Paint',tint=CREAM): return loft([[at(a+(grow if i==0 else 0),r,z) for r,z in ring(w,z0,z1,p,44,grow if w>.1 else grow*.5)] for i,(a,w,z0,z1,p) in enumerate(HULL)],mat,tint,True,True,38)
def shell(out_,in_,mat='Paint',tint=CREAM): return both(hull(out_,mat,tint),'DIFFERENCE',hull(in_,mat,tint))
def prism(P,r0,r1,g=0.,round_=.045): # an outline in (ahead, up) run through from r0 to r1; g makes it bigger
    ca,cz=sum(p[0] for p in P)/len(P),sum(p[1] for p in P)/len(P); Q=[(a+math.copysign(g,a-ca),z+math.copysign(g,z-cz)) for a,z in P]; n=len(Q); bm=bmesh.new(); A=[bm.verts.new(at(a,r0,z)) for a,z in Q]; C=[bm.verts.new(at(a,r1,z)) for a,z in Q]
    bm.faces.new(A); bm.faces.new(C[::-1]); [bm.faces.new((A[i],C[i],C[(i+1)%n],A[(i+1)%n])) for i in range(n)]
    E=[e for e in bm.edges if abs(e.verts[0].co.x-e.verts[1].co.x)>.1]
    if round_: bmesh.ops.bevel(bm,geom=E,offset=round_,segments=4,affect='EDGES',profile=.5)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); project(bm); return model.obj('cutter',bm,'Dark',(1,1,1),30)
def holes(g=0.): # what is not metal: windscreens, cockpit windows, cabin windows, the panes at the feet
    B=[]
    for s in (-1,1):
        B+=[prism([(1.66,1.54),(1.88,1.22),(2.66,1.22),(2.66,2.4),(1.66,2.4)],s*.035,s*.80,g),prism([(1.02,1.24),(1.74,1.24),(1.62,1.50),(1.46,2.00),(1.02,2.04)],s*.70,s*1.4,g),prism([(-1.10,1.36),(-.56,1.32),(-.56,2.02),(-.98,2.00)],s*.68,s*1.4,g),prism([(2.06,.76),(2.42,.86),(2.42,1.03),(2.04,1.00)],s*.16,s*.95,g,.03)]
    B.append(prism([(-.32,1.28),(.80,1.28),(.80,2.00),(-.32,2.00)],-1.4,-.68,g)); return B
def doorway(g=0.): return prism([(-.41-g,.78-g),(.89+g,.78-g),(.89+g,2.06+g),(-.41-g,2.06+g)],.60,1.4,0,.05)
def split(o,tints): # one skin painted below and above a line, a thin stripe between
    for (lo,hi),t in zip(((None,STRIPE),(STRIPE,STRIPE+.045),(STRIPE+.045,None)),tints):
        q=o.copy(); q.data=o.data.copy(); bpy.context.scene.collection.objects.link(q); bm=bmesh.new(); bm.from_mesh(q.data)
        for h,k in ((lo,-1),(hi,1)):
            if h is not None: bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,h),plane_no=(0,0,k),clear_outer=True)
        bm.to_mesh(q.data); bm.free(); q['tint']=t
    drop(o)
def decal(skin,name,a,z,h,side,slot='Tale'): # print laid on the skin; side 1 is the right. It reads towards the nose on the right side, towards the tail on the left
    x,y,W,H=SHEET[slot][name]; w=h*W/H; T=BVHTree.FromObject(skin,bpy.context.evaluated_depsgraph_get()); n,m=40,8; bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); G=[]
    for j in range(m+1):
        row=[]
        for i in range(n+1):
            u,v=i/n,j/m; f=at(a+side*(u-.5)*w,side*2,z+(v-.5)*h); p=T.ray_cast(Vector(f),Vector((side,0,0)))[0]
            if p is None: raise RuntimeError('decal %s misses the skin at %.2f %.2f'%(name,-f[1],f[2]))
            row.append((bm.verts.new(p+Vector((-side*.0025,0,0))),cell(slot,name,u,v)))
        G.append(row)
    for j in range(m):
        for i in range(n):
            q=(G[j][i],G[j][i+1],G[j+1][i+1],G[j+1][i]); f=bm.faces.new([k[0] for k in q])
            for l,k in zip(f.loops,q): l[uv].uv=k[1]
    bm.normal_update()
    if sum(f.normal.x for f in bm.faces)*side>0: raise RuntimeError('decal %s is mirrored'%name)
    o=model.obj('picture',bm,slot,(1,1,1),60); o['soft']=1; return o
BOOM=[(-2.80,.305,1.965),(-3.4,.262,2.00),(-4.4,.215,2.06),(-5.4,.175,2.13),(-6.4,.142,2.20),(-7.25,.118,2.27)]
def heli_body():
    o=shell(0,-.045); cut(o,holes()+[doorway()]); boom=loft([[at(a,r_*math.cos(q),z+r_*1.08*math.sin(q)) for q in [2*pi*k/30 for k in range(30)]] for a,r_,z in BOOM],'Paint',CREAM,True,True,40)
    for s in (-1,1): decal(boom,'heliside',-4.05,2.045,.27,s); decal(boom,'helireg',-5.75,2.155,.17,s)
    split(o,(RED,GOLD,CREAM))
    # engine house on the roof: intakes, louvres, exhausts, and the mast in its fairing
    loft([[at(a,r,z) for r,z in ring(w,z0,z1,p,32)] for a,w,z0,z1,p in ((.80,.10,2.20,2.31,2.4),(.64,.30,2.19,2.46,2.6),(.30,.40,2.19,2.70,2.8),(-.30,.44,2.18,2.78,3),(-.90,.44,2.16,2.76,3),(-1.60,.38,2.12,2.66,2.8),(-2.20,.28,2.10,2.50,2.5),(-2.62,.17,2.12,2.36,2.2))],'Paint',RED,True,True,38)
    for s in (-1,1):
        [bx(-.55-i*.055,-.525-i*.055,s*.425,s*.446,2.36,2.60,'Black',(1,1,1),.001) for i in range(9)]
        bar([(-1.30,s*.30,2.55),(-1.52,s*.42,2.62),(-1.74,s*.52,2.68)],.085,'Steel',(.42,.34,.28),18); bar([(-1.735,s*.518,2.679),(-1.744,s*.5215,2.6815)],.076,'Black',(.12,.12,.12),18); bx(.26,.48,s*.30,s*.375,2.38,2.55,'Black',(1,1,1),.01)
    bar([(0,0,2.70),(0,0,3.16)],.055,'Plated',(.7,.7,.7),20); lathe([(.20,2.72),(.17,2.80),(.085,2.86),(.070,2.89),(0,2.89)],(0,0,0),'Z',30,'Paint',RED); lathe([(.060,3.00),(.15,3.005),(.15,3.035),(.060,3.04)],(0,0,0),'Z',28,'Plated',(.6,.6,.6)); [bar([(.13*math.cos(q),.13*math.sin(q),2.82),(.14*math.cos(q),.14*math.sin(q),3.01)],.011,'Plated',(.8,.8,.8),8) for q in (0,2.1,4.2)]
    # skids, their legs, steps
    for s in (-1,1):
        bar(soft([(2.14,s*1.12,.32),(1.98,s*1.12,.10),(1.70,s*1.12,.046),(-1.72,s*1.12,.046)],7),.044,'Paint',GREY,16); bar([(1.2,s*1.12,.006),(-1.4,s*1.12,.006)],.014,'Black',IRON,6)
        for a in (.98,-.86): bar(soft([(a,s*1.12,.05),(a,s*1.06,.20),(a,s*.72,.50),(a,s*.30,.60)],7),.036,'Paint',GREY,14); lathe([(.052,-.03),(.058,0),(.052,.03)],at(a,s*1.115,.055),'Y',16,'Paint',GREY)
        a0,a1=(1.50,.30) if s<0 else (1.62,1.02); bar([(a0,s*1.10,.40),(a1,s*1.10,.40)],.017,'Plated',(.6,.6,.6),10); [bar([(a,s*1.10,.40),(a,s*.90,.62)],.013,'Plated',(.6,.6,.6),8) for a in (a0-.04,a1+.04)]
    # tail: stabiliser with end plates, fins, the gear box of the tail rotor on the left, its guard
    slab([(-r,-a) for a,r in ((-5.02,-.98),(-5.02,.98),(-5.34,.98),(-5.34,-.98))],2.095,.035,'Paint',RED,.014); up=(pi/2,0,-pi/2) # with this turn an outline is (ahead, up)
    for s in (-1,1): slab([(-4.94,1.90),(-5.34,1.90),(-5.46,2.44),(-5.20,2.44)],-.012,.024,'Paint',CREAM,.008,up,at(0,s*.985,0))
    slab([(-6.72,2.24),(-7.24,2.24),(-7.66,3.12),(-7.36,3.12)],-.032,.064,'Paint',RED,.024,up); slab([(-6.86,2.24),(-7.24,2.24),(-7.42,1.62),(-7.20,1.62)],-.026,.052,'Paint',RED,.020,up); bar(soft([(-7.10,0,1.76),(-7.40,0,1.54),(-7.62,0,1.52)],5),.014,'Plated',(.6,.6,.6),8)
    bar([(-7.42,0,2.62),(-7.42,-.27,2.62)],.045,'Plated',(.6,.6,.6),16); lathe([(0,-.10),(.075,-.08),(.090,0),(.075,.08),(0,.10)],at(-7.42,-.02,2.62),'X',20,'Paint',RED)
    # lamps: searchlight, left red, right green, white tail, beacon; wire cutter, aerials, wipers, the tube that feels the air
    lathe([(0,-.05),(.06,-.045),(.085,-.01),(.085,.02),(0,.10)],at(1.96,0,.55),'Z',24,'Black',IRON); lathe([(0,-.056),(.072,-.054),(.076,-.044),(0,-.044)],at(1.96,0,.55),'Z',24,'Glow',(.75,.85,1))
    for s in (-1,1): bar([(.98,s*1.05,1.13),(.98,s*1.12,1.13)],.030,'Black',IRON,12); lathe([(0,-.030),(.020,-.022),(.026,0),(.020,.022),(0,.030)],at(.98,s*1.13,1.13),'X',14,'Glow',(1,.05,.03) if s<0 else (.08,1,.25))
    lathe([(.04,3.10),(.045,3.12),(.040,3.17),(.022,3.20),(0,3.205)],at(-7.50,0,0),'Z',18,'Glow',(1,.08,.04)); lathe([(0,-.03),(.02,-.02),(.02,.02),(0,.03)],at(-7.47,0,2.62),'Y',12,'Glow',(1,1,1))
    [bar([(2.36,s*.10,1.655),(1.98,s*.40,1.86)],.0065,'Rubber',(1,1,1),6) for s in (-1,1)]
    bar([(-.30,0,.58),(-.34,0,.34)],.006,'Plated',(.8,.8,.8),6); bar([(-2.9,0,2.25),(-3.25,0,2.66)],.006,'Plated',(.8,.8,.8),6); bar([(2.62,.10,.90),(2.92,.10,.86)],.009,'Plated',(.8,.8,.8),8); bar([(1.50,0,2.13),(1.78,0,2.40)],.012,'Black',IRON,8)
    bar([(-1.74,.86,1.50),(-1.30,1.02,1.50),(-.90,1.095,1.50),(-.44,1.115,1.50)],.011,'Plated',(.6,.6,.6),8) # the rail the door slides on
def heli_glass(): # the skin's own shape, a hair inside, wherever there is a hole in the metal
    big=None
    for c in holes(.03): big=c if big is None else both(big,'UNION',c)
    both(shell(-.016,-.020,'Clear',(.80,.90,.86)),'INTERSECT',big)
def heli_side_door():
    o=both(shell(.004,-.040),'INTERSECT',doorway(-.008)); W=[(-.27,1.26),(.75,1.26),(.75,1.94),(-.27,1.94)]; cut(o,[prism(W,.6,1.4,0,.06)]); s=hull(.005); decal(s,'helidoor',.24,.93,.11,1); drop(s); split(o,(RED,GOLD,CREAM))
    both(shell(-.014,-.018,'Clear',(.80,.90,.86)),'INTERSECT',prism(W,.6,1.4,.03,.05))
    bar(soft([(.80,1.10,1.12),(.80,1.145,1.13),(.80,1.145,1.21),(.80,1.10,1.22)],4),.0095,'Plated',(.8,.8,.8),10); bx(-.36,.84,1.02,1.055,.86,1.16,'Leather',HIDE,.01); bar(soft([(-.30,1.03,1.10),(-.30,.98,1.11),(-.12,.98,1.11),(-.12,1.03,1.10)],4),.009,'Black',IRON,8)
def seat(a,r,yaw,w=.46,belt=True): # a frame with leather pads; yaw 0 looks ahead, 90 to the right
    def make():
        cushion((0,0,.39),(w,.44,.10),'Leather',.35,.004,(.06,0,0),HIDE,16,.06,.004,3); cushion((0,.235,.73),(w,.62,.09),'Leather',.35,.004,(pi/2-.14,0,0),HIDE,16,.07,.004,5); [tube([(s*(w/2-.04),-.18,0),(s*(w/2-.04),-.16,.34),(s*(w/2-.04),.22,.35),(s*(w/2-.04),.32,1.0)],.012,'Plated',(.5,.5,.5),8) for s in (-1,1)]; box((0,.02,.17),(w-.10,.34,.02),'Canvas',(.12,.13,.10),.003)
        if belt: [sheet([[(s*(.09+.03*v)+(u-.5)*.045,.235-.085*v-(.05 if v>.9 else 0),1.02-.56*v) for u in (0,.5,1)] for v in [i/10 for i in range(11)]],'Canvas',.003,(.10,.105,.085)) for s in (-1,1)]; box((0,.09,.47),(.06,.05,.018),'Plated',(.7,.7,.7),.003)
    group(make,Matrix.Translation(at(a,r,FLOOR))@Matrix.Rotation(-math.radians(yaw),4,'Z'))
def heli_cabin():
    F_,back=FLOOR,lambda a,r,z:Matrix.Translation(at(a,r,z))@Matrix.Rotation(pi,4,'Z') # what a man in a seat looks at: its front turned towards the tail
    inside=lambda o:both(o,'INTERSECT',hull(-.0465)) # floor, ceiling and rear wall end where the skin is
    inside(bx(-1.04,2.30,-1.2,1.2,F_-.03,F_,'Black',IRON,0)); inside(bx(-1.05,-1.01,-1.2,1.2,F_-.02,2.30,'Leather',(.85,.78,.66),0)); inside(bx(-1.02,1.62,-1.2,1.2,ROOF,ROOF+.012,'Leather',(1.0,.93,.80),0)); cut(shell(-.0455,-.0485,'Leather',(1.0,.93,.80)),holes()+[doorway()])
    [bx(-.95+i*.09,-.935+i*.09,-.86,.86,F_-.001,F_+.004,'Rubber',(1.2,1.2,1.2),.001) for i in range(22)]
    [bx(-1.012,-1.005,-.74,.74,.95+i*.17,.955+i*.17,'Leather',(.4,.36,.3),.001) for i in range(7)]
    # two behind look ahead, two in the middle look out of the door; the pilot sits on the right, the left seat stays free
    seat(-.62,.30,0); seat(-.62,-.34,0); seat(-.10,.36,90,.50,False); seat(.58,.36,90,.50,False); seat(1.36,.40,0); seat(1.36,-.40,0)
    group(lambda:(card('Tale','dials',(0,-.051,0),.74,.347),box((0,0,0),(.80,.10,.40),'Black',(1.7,1.7,1.7),.012)),back(2.02,.12,1.20)); bx(1.92,2.20,-.32,.56,1.405,1.43,'Leather',(.12,.12,.11),.008); bx(1.62,2.10,-.10,.12,F_,1.02,'Black',(1.7,1.7,1.7),.012)
    bx(1.14,1.48,-.20,.20,ROOF-.13,ROOF-.045,'Black',(1.7,1.7,1.7),.006); group(lambda:card('Tale','switches',(0,-.001,0),.34,.08),back(1.14,0,ROOF-.087)); [bar([(1.20+.06*j,-.15+i*.043,ROOF-.13),(1.20+.06*j,-.15+i*.043,ROOF-.15)],.0035,'Plated',(1,1,1),8) for i in range(8) for j in range(3)]
    [bar([(1.75,-.065+i*.03,1.02),(1.75,-.065+i*.03,1.036)],.010,'Black',IRON,12) for i in range(6)]
    bar(soft([(1.84,.40,F_),(1.80,.40,1.00),(1.70,.40,1.18),(1.72,.40,1.28)],6),.013,'Black',IRON,12); lathe([(0,-.05),(.017,-.045),(.021,0),(.018,.05),(0,.055)],at(1.725,.40,1.31),'Z',14,'Rubber',(1.4,1.4,1.4)); bar([(1.20,.13,F_+.05),(1.48,.13,1.02)],.015,'Black',IRON,12); lathe([(0,-.06),(.021,-.05),(.021,.05),(0,.055)],at(1.50,.13,1.035),'Y',14,'Rubber',(1.4,1.4,1.4)); [slab(rr(.09,.13,.01,3),0,.012,'Plated',(.5,.5,.5),.002,(pi/2-.5,0,0),at(2.10,.40+s*.10,F_+.13)) for s in (-1,1)]
    # lamp in the ceiling, first aid, fire bottle, a strap at the door, the pilot's cap on the hood
    lathe([(.07,ROOF),(.07,ROOF-.012),(.055,ROOF-.022),(0,ROOF-.024)],at(.10,.10,0),'Z',24,'Glow',(1,.72,.42)); bx(-1.005,-.955,-.79,-.53,1.70,1.90,'Enamel',(.72,.72,.66),.012); bx(-.956,-.952,-.71,-.61,1.785,1.815,'Enamel',(.6,.03,.02),0); bx(-.956,-.952,-.675,-.645,1.75,1.85,'Enamel',(.6,.03,.02),0); lathe([(0,0),(.045,0),(.048,.01),(.048,.27),(.030,.31),(.014,.32),(.014,.36),(0,.36)],at(.98,-.84,F_),'Z',20,'Enamel',(.55,.03,.02)); bar(soft([(.86,.64,ROOF),(.84,.67,1.98),(.76,.67,1.96),(.72,.64,ROOF)],5),.011,'Canvas',(.12,.13,.10),8)
    lathe([(0,.075),(.05,.072),(.082,.050),(.090,.010),(.088,0),(0,0)],at(2.06,-.14,1.431),'Z',26,'Canvas',(.08,.11,.16),50); slab([(-.07,0),(.07,0),(.055,.055),(0,.075),(-.055,.055)],0,.004,'Canvas',(.07,.10,.15),.001,(0,0,0),at(1.99,-.14,1.436))
def blade(L,chord,r0,twist=.12,t=.12): # leading edge towards +x, along +y, its end hanging a little
    S=[]
    for i in range(12):
        u=i/11; c=chord*(1 if u<.97 else .72); a=twist*(1-u)-.01; ca,sa=math.cos(a),math.sin(a); P=[]
        for k in range(18): q=2*pi*k/18; x=c*.5*math.cos(q); z=c*.5*t*math.sin(q)*(1+.75*math.cos(q))**.8; P.append((x*ca-z*sa,lerp(r0,L,u),x*sa+z*ca-.10*u*u*(L/5.4)))
        S.append(P)
    return loft(S,'Black',(1.8,1.8,1.8),True,True,50)
def heli_rotor(): # its middle on the mast; two blades
    lathe([(0,-.09),(.075,-.09),(.082,-.05),(.082,.03),(.060,.055),(.030,.065),(0,.066)],(0,0,0),'Z',26,'Plated',(.6,.6,.6)); box((0,0,-.015),(.15,.62,.085),'Plated',(.5,.5,.5),.016)
    for s in (0,1): group(lambda:(box((0,.42,-.015),(.11,.30,.060),'Plated',(.6,.6,.6),.012),lathe([(0,-.055),(.020,-.055),(.020,.055),(0,.055)],(0,.47,-.015),'Z',12,'Plated'),blade(5.40,.33,.52),tube([(.10,.30,-.02),(.16,.12,-.10),(.13,.02,-.20)],.012,'Plated',(.7,.7,.7),8)),Matrix.Rotation(s*pi,4,'Z'))
def heli_tail_rotor(): # turns in the plane of the fin
    lathe([(0,-.05),(.045,-.045),(.050,.03),(.02,.045),(0,.045)],(0,0,0),'X',18,'Plated',(.6,.6,.6))
    for s in (0,1): group(lambda:(blade(.84,.15,.03,.2),[box((0,y,-.010*(y/.8)**2),(.154,.045,.020),'Paint',RED if i%2 else CREAM,.001) for i,y in enumerate((.68,.725,.77))]),Matrix.Rotation(s*pi,4,'X')@Matrix.Rotation(pi/2,4,'Y'))
def heli_blur():
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); n=48; c=bm.verts.new((0,0,0)); P=[bm.verts.new((5.4*math.cos(2*pi*i/n),5.4*math.sin(2*pi*i/n),.06)) for i in range(n)]
    for i in range(n):
        f=bm.faces.new((c,P[i],P[(i+1)%n]))
        for l,v in zip(f.loops,((.5,.5),*[(.5+.5*math.cos(2*pi*k/n),.5+.5*math.sin(2*pi*k/n)) for k in (i,i+1)])): l[uv].uv=v
    o=model.obj('picture',bm,'Blur',(1,1,1),60); o['soft']=1
run({n:globals()[n] for n in 'heli_body heli_glass heli_side_door heli_cabin heli_rotor heli_tail_rotor heli_blur'.split()})
