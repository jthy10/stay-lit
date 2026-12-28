"""Model the vehicles and large set pieces no CC0 library had: original work, built from code.
blender -b --factory-startup -P model.py -- <output folder> [only,these]
Slots: Paint (tinted per copy, rusts by itself), Glass, Rubber, Chrome, Fabric, Dark, Lamp.
Vertex colour is the tint; its alpha is how sheltered the spot is, which drives dirt and rust.
Vehicles face +X. All stand on zero with their origin at the centre of the footprint unless noted."""
import bpy, bmesh, math, os, sys
from mathutils import Matrix, Vector, noise
args=sys.argv[sys.argv.index('--')+1:]; out=args[0]; only=args[1].split(',') if len(args)>1 else None
SLOTS=['Paint','Glass','Rubber','Chrome','Fabric','Dark','Lamp']
pi=math.pi

def fresh():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for s in SLOTS: bpy.data.materials.new(s)
def obj(name,bm,mat='Paint',tint=(1,1,1),smooth=35):
    me=bpy.data.meshes.new(name); bm.normal_update(); bm.to_mesh(me); bm.free()
    o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o)
    for s in SLOTS: me.materials.append(bpy.data.materials[s])
    if mat is not None:
        for p in me.polygons: p.material_index=SLOTS.index(mat)
    o['tint']=tint; o['smooth']=smooth; return o
def use(o):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
def apply(o,kind,**kw):
    use(o); m=o.modifiers.new('m',kind)
    for k,v in kw.items(): setattr(m,k,v)
    bpy.ops.object.modifier_apply(modifier='m'); return o
def box(c,s,mat='Paint',tint=(1,1,1),bevel=.012,rot=(0,0,0),seg=2):
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1); bmesh.ops.scale(bm,vec=s,verts=bm.verts)
    if bevel>0: bmesh.ops.bevel(bm,geom=bm.edges[:],offset=min(bevel,min(s)*.45),segments=seg,affect='EDGES',profile=.6)
    bmesh.ops.transform(bm,matrix=Matrix.Translation(c)@Matrix.Rotation(rot[2],4,'Z')@Matrix.Rotation(rot[1],4,'Y')@Matrix.Rotation(rot[0],4,'X'),verts=bm.verts)
    return obj('box',bm,mat,tint)
def lathe(profile,c,axis='Y',n=28,mat='Paint',tint=(1,1,1),smooth=40):
    """profile: list of (radius, along)"""
    bm=bmesh.new(); rings=[]
    for r,a in profile: rings.append([bm.verts.new((r*math.cos(2*pi*i/n),r*math.sin(2*pi*i/n),a)) for i in range(n)] if r>1e-5 else [bm.verts.new((0,0,a))])
    for A,B in zip(rings,rings[1:]):
        for i in range(n):
            j=(i+1)%n
            if len(A)==1 and len(B)==1: continue
            if len(A)==1: bm.faces.new((A[0],B[j],B[i]))
            elif len(B)==1: bm.faces.new((A[i],A[j],B[0]))
            else: bm.faces.new((A[i],A[j],B[j],B[i]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    R={'Z':Matrix.Identity(4),'Y':Matrix.Rotation(-pi/2,4,'X'),'X':Matrix.Rotation(pi/2,4,'Y')}[axis]
    bmesh.ops.transform(bm,matrix=Matrix.Translation(c)@R,verts=bm.verts); return obj('lathe',bm,mat,tint,smooth)
def tube(points,r,mat='Paint',tint=(1,1,1),n=10,closed=False):
    P=[Vector(p) for p in points]; bm=bmesh.new(); rings=[]; up=None
    for i,p in enumerate(P):
        d=((P[(i+1)%len(P)] if closed or i+1<len(P) else p)-(P[i-1] if closed or i else p)).normalized()
        x=d.orthogonal().normalized() if up is None else (up-d*up.dot(d)).normalized(); up=x; y=d.cross(x)
        rings.append([bm.verts.new(p+(x*math.cos(2*pi*k/n)+y*math.sin(2*pi*k/n))*(r if not callable(r) else r(i/(len(P)-1)))) for k in range(n)])
    for a in range(len(P) if closed else len(P)-1):
        A,B=rings[a],rings[(a+1)%len(P)]
        for k in range(n): bm.faces.new((A[k],A[(k+1)%n],B[(k+1)%n],B[k]))
    if not closed: bm.faces.new(rings[0][::-1]); bm.faces.new(rings[-1])
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return obj('tube',bm,mat,tint,50)
def loft(sections,mat='Paint',tint=(1,1,1),cap=True,ring=False,smooth=35):
    bm=bmesh.new(); R=[[bm.verts.new(p) for p in s] for s in sections]
    for A,B in zip(R,R[1:]):
        n=len(A)
        for i in range(n if ring else n-1):
            j=(i+1)%n
            try: bm.faces.new((A[i],A[j],B[j],B[i]))
            except ValueError: pass
    if cap and ring: bm.faces.new(R[0][::-1]); bm.faces.new(R[-1])
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=.0004); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return obj('loft',bm,mat,tint,smooth)
def cut(o,cutters,keep=False):
    for c in cutters:
        use(o); m=o.modifiers.new('b','BOOLEAN'); m.operation='DIFFERENCE'; m.object=c; m.solver='EXACT'
        bpy.ops.object.modifier_apply(modifier='b')
        if not keep: bpy.data.objects.remove(c,do_unlink=True)
    return o
def move(obs,m):
    for o in obs: o.data.transform(m)
    return obs
def dent(o,at,r,deep,way):
    way=Vector(way).normalized(); at=Vector(at)
    for v in o.data.vertices:
        k=max(0,1-(v.co-at).length/r); v.co+=way*deep*k*k*(3-2*k)
def finish(name,centre=False,base=True,shade=True,rays=14):
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH']
    for o in obs:
        me=o.data; use(o); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(o['smooth']))
        t=o['tint']; a=me.color_attributes.new('Color','FLOAT_COLOR','CORNER')
        for i in range(len(me.loops)): a.data[i].color=(t[0],t[1],t[2],1)
        me.color_attributes.active_color=a
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]; bpy.ops.object.join(); o=bpy.context.view_layer.objects.active; me=o.data
    lo=[min(v.co[i] for v in me.vertices) for i in range(3)]; hi=[max(v.co[i] for v in me.vertices) for i in range(3)]
    me.transform(Matrix.Translation((-(lo[0]+hi[0])/2 if centre else 0,-(lo[1]+hi[1])/2 if centre else 0,-lo[2] if base else 0)))
    # Sheltered spots: a few short rays from every vertex.
    from mathutils.bvhtree import BVHTree
    bm=bmesh.new(); bm.from_mesh(me); tree=BVHTree.FromBMesh(bm); bm.verts.ensure_lookup_table(); occ=[]
    dirs=[Vector((math.cos(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),math.sin(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),(i+.5)/rays)) for i in range(rays)]
    for v in bm.verts:
        q=v.normal.to_track_quat('Z','Y'); occ.append(sum(1 for d in dirs if tree.ray_cast(v.co+v.normal*.006,q@d,.45)[0])/rays if shade else 0)
    bm.free(); a=me.color_attributes['Color']
    for l in me.loops: c=a.data[l.index].color; a.data[l.index].color=(c[0],c[1],c[2],1-occ[l.vertex_index])
    # Box projection, one unit a metre and a half.
    uv=me.uv_layers.new(name='UV') if not me.uv_layers else me.uv_layers[0]
    for p in me.polygons:
        n=p.normal; k=max(range(3),key=lambda i:abs(n[i])); u,w=[(1,2),(0,2),(0,1)][k]
        for li in p.loop_indices: c=me.vertices[me.loops[li].vertex_index].co; uv.data[li].uv=(c[u]/1.5,c[w]/1.5)
    o.name=me.name=name; used={p.material_index for p in me.polygons}
    for i in reversed(range(len(me.materials))):
        if i not in used: use(o); o.active_material_index=i; bpy.ops.object.material_slot_remove()
    lo=[min(v.co[i] for v in me.vertices) for i in range(3)]; hi=[max(v.co[i] for v in me.vertices) for i in range(3)]; me.calc_loop_triangles()
    use(o); bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb',use_selection=True,export_format='GLB',export_vertex_color='ACTIVE',export_all_vertex_colors=False)
    line='%s;own;%.1f;%.1f;%.1f'%(name,*[(hi[i]-lo[i])*100 for i in range(3)]); open(f'{out}/own_{name}.txt','w').write(line+'\n')
    print('MODEL',line,len(me.loop_triangles),'min %.2f %.2f %.2f'%tuple(lo),[m.name for m in me.materials],flush=True)

def wheel(c,r=.31,w=.2,side=1,flat=0,cap=True,rim=.6):
    """tyre with a rounded shoulder and tread grooves, pressed steel wheel; side is where the outside faces along Y"""
    h=w/2; prof=[(r*rim,-h*.86),(r*.72,-h),(r*.90,-h*.98),(r*.975,-h*.78),(r,-h*.55)]
    for g in (-.32,0,.32): prof+=[(r,h*(g-.09)),(r*.968,h*(g-.07)),(r*.968,h*(g+.07)),(r,h*(g+.09))]
    prof+=[(r,h*.55),(r*.975,h*.78),(r*.90,h*.98),(r*.72,h),(r*rim,h*.86)]
    t=lathe(prof,(0,0,0),'Y',36,'Rubber',(.05,.05,.052),30)
    if flat:
        for v in t.data.vertices:
            if v.co.z<-r*(1-flat): v.co.y*=1+1.6*((-v.co.z/r)-(1-flat)); v.co.z=-r*(1-flat)
    d=lathe([(r*rim*1.02,h*.80),(r*rim,h*.86),(r*rim*.93,h*.62),(r*rim*.86,h*.2),(r*rim*.62,h*.34),(r*rim*.45,h*.55),(r*rim*.22,h*.50),(r*rim*.2,h*.62),(0,h*.64)],(0,0,0),'Y',32,'Chrome',(.42,.42,.41),40)
    b=lathe([(r*rim*1.0,-h*.84),(r*rim*.9,-h*.1),(0,-h*.1)],(0,0,0),'Y',20,'Dark',(.03,.03,.03))
    n=[lathe([(r*.05,h*.52),(r*.05,h*.62),(0,h*.63)],(math.cos(a)*r*rim*.33,0,math.sin(a)*r*rim*.33),'Y',8,'Chrome',(.3,.3,.3)) for a in [k*2*pi/5 for k in range(5)]]
    q=[t,d,b]+n
    if side<0: move(q,Matrix.Rotation(pi,4,'Z'))
    return move(q,Matrix.Translation((c[0],c[1],c[2]-r*flat)))

def body_section(x,half,belt,sill,top,crown,n=7,tuck=.9):
    """half a car body cross-section from the sill up over the shoulder to the centre line"""
    P=[(x,half*tuck,sill),(x,half*.985,sill+(belt-sill)*.22),(x,half,sill+(belt-sill)*.5),(x,half*.988,sill+(belt-sill)*.82),(x,half*.955,belt)]
    for k in range(1,n+1):
        u=k/n; P.append((x,half*.955*(1-u)**1.0,belt+(top-belt)*math.sin(u*pi/2)**.8+crown*(1-(1-u)**2)))
    return P
def both(P): return P+[(p[0],-p[1],p[2]) for p in P[-2::-1]]
def lerp(a,b,t): return a+(b-a)*t
def curve(keys,x):
    for (a,p),(b,q) in zip(keys,keys[1:]):
        if x<=b: t=max(0,(x-a)/(b-a)); t=t*t*(3-2*t); return lerp(p,q,t)
    return keys[-1][1]

def car(name,kind='sedan',wreck=False):
    """4.6 m of anonymous early-eighties car"""
    fresh(); L=4.6; wr=.33; ax=(-1.33,1.38)
    half=[(-2.3,.70),(-2.1,.82),(-1.2,.88),(.6,.885),(1.7,.86),(2.15,.80),(2.3,.70)]
    if kind=='pickup': deck=[(-2.3,.93),(-.55,.95),(-.45,.97),(.72,.97),(.9,.965),(2.1,.86),(2.3,.76)]
    else: deck=[(-2.3,.83),(-2.15,.93),(-1.35,.97),(-1.2,.97),(.72,.965),(.9,.955),(2.05,.85),(2.3,.74)]
    belt=[(-2.3,.76),(-2.0,.86),(.7,.90),(1.9,.80),(2.3,.68)]; sill=[(-2.3,.36),(-1.9,.27),(-.8,.22),(.9,.22),(1.9,.27),(2.3,.34)]
    xs=[-2.3,-2.26,-2.18,-2.05]+[lerp(-1.9,2.0,i/26) for i in range(27)]+[2.12,2.22,2.28,2.3]
    shell=loft([both(body_section(x,curve(half,x),curve(belt,x),curve(sill,x),curve(deck,x),.02)) for x in xs],cap=False)
    use(shell); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.region_to_loop(); bpy.ops.mesh.edge_face_add(); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.normals_make_consistent(); bpy.ops.object.mode_set(mode='OBJECT')
    bm=bmesh.new(); bm.from_mesh(shell.data); bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bm.to_mesh(shell.data); bm.free()
    cutters=[]
    for a in ax:
        for s in (-1,1): cutters.append(lathe([(0,-.20),(wr+.075,-.20),(wr+.075,.20),(0,.20)],(a,s*.80,wr+.01),'Y',36))
    seams=[(-.42,.0),(.74,.0)] if kind!='sedan' else [(-.98,0),(-.12,0),(.80,0)]
    for x,_ in seams:
        for s in (-1,1): cutters.append(box((x,s*.90,.60),(.011,.12,.62),bevel=0))
    cutters.append(box((1.02 if kind!='pickup' else 1.02,0,1.0),(.012,1.56,.14),bevel=0))
    for s in (-1,1): cutters.append(box((1.68,s*.755,.94),(1.32,.010,.3),bevel=0,rot=(0,.10,0)))
    if kind=='sedan': cutters.append(box((-1.50,0,1.0),(.012,1.5,.14),bevel=0))
    if kind=='pickup': cutters.append(box((-1.42,0,.98),(1.62,1.42,.80),bevel=0))
    cut(shell,cutters)
    # Cabin: one loft for glass and roof, split by height.
    if kind=='sedan': front=(.86,.30); rear=(-1.62,-.98); roof=1.40
    elif kind=='wagon': front=(.86,.30); rear=(-2.16,-1.86); roof=1.43
    else: front=(.86,.34); rear=(-.60,-.44); roof=1.50
    base=.955; N=9; H=10; secs=[]
    wb,wt=.80,.60
    def ringat(t):
        x0=lerp(rear[0],rear[1],t**.9); x1=lerp(front[0],front[1],t**.9); w=lerp(wb,wt,t**1.15); z=lerp(base-.03,roof,t); c=.13
        pts=[]
        for (sx,sy) in ((1,1),(-1,1),(-1,-1),(1,-1)):
            cx=x1 if sx>0 else x0; q={(1,1):0,(-1,1):1,(-1,-1):2,(1,-1):3}[(sx,sy)]
            for k in range(6): a=pi/2*(q+k/5); pts.append((cx-sx*c+c*math.cos(a),sy*(w-c)+c*math.sin(a)+0*x0,z))
        return pts
    secs=[ringat(i/H) for i in range(H+1)]; top=[(lerp(p[0],(front[1]+rear[1])/2,.10),p[1]*.88,roof+.035) for p in secs[-1]]; top2=[(lerp(p[0],(front[1]+rear[1])/2,.5),p[1]*.45,roof+.055) for p in secs[-1]]
    glass=loft([[(p[0]*.995+.0,p[1]*.985,p[2]) for p in s] for s in secs[:-1]],'Glass',(.05,.06,.065),cap=False,ring=True)
    roofo=loft([secs[-2],secs[-1],top,top2],cap=False,ring=True); bm=bmesh.new(); bm.from_mesh(roofo.data); bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary and e.verts[0].co.z>roof+.05 and e.verts[1].co.z>roof+.05]); bm.to_mesh(roofo.data); bm.free(); apply(roofo,'SOLIDIFY',thickness=.03,offset=-1)
    # Pillars follow the glass from belt to roof.
    n=len(secs[0]); near=lambda fx,sy:[min(range(n),key=lambda i:(secs[k][i][0]-(rear[0]+(front[0]-rear[0])*0+0*fx))**2) for k in (0,)]
    def pillar(sx,sy,w):
        q={(1,1):0,(-1,1):1,(-1,-1):2,(1,-1):3}[(sx,sy)]; i=q*6+2
        tube([Vector(secs[k][i]).lerp(Vector(secs[k][i+1]),.5) for k in range(0,H+1,2)],w,n=8)
    for sx in (1,-1):
        for sy in (1,-1): pillar(sx,sy,.034)
    mids=[-.06] if kind!='wagon' else [-.06,-1.02]
    if kind=='pickup': mids=[]
    for x in mids:
        for s in (-1,1):
            pts=[(x-.05*t,s*(lerp(wb,wt,t**1.15)+.002),lerp(base-.03,roof,t)) for t in (0,.25,.5,.75,1)]; tube(pts,.032,n=8)
    for s in (-1,1): tube([(lerp(rear[0],front[0],t),s*(wb+.012),base-.012+.0*t) for t in (0,.25,.5,.75,1)],.014,'Chrome',(.5,.5,.49),8)
    if kind=='pickup':
        for s in (-1,1): tube([(-2.24,s*.735,.955),(-.62,s*.735,.975)],.026,n=8)
        box((-1.42,0,.60),(1.62,1.42,.03),bevel=.004)
        for i in range(7): box((-1.42,-.6+i*.2,.622),(1.58,.05,.018),bevel=.006)
    # Seats and wheel, seen through the glass.
    for s in (-1,1): box((-.10,s*.38,.62),(.5,.5,.18),'Fabric',(.16,.13,.1),.05); box((-.36,s*.38,.90),(.14,.5,.56),'Fabric',(.16,.13,.1),.05,(0,-.22,0))
    if kind!='pickup': box((-.95,0,.62),(.5,1.2,.18),'Fabric',(.16,.13,.1),.05); box((-1.2,0,.86),(.14,1.2,.46),'Fabric',(.16,.13,.1),.05,(0,-.25,0))
    box((.66,0,.86),(.3,1.4,.2),'Dark',(.04,.04,.04),.05); tube([(.42+.05*math.sin(a),.38+.19*math.cos(a),.93+.18*math.sin(a)) for a in [k*2*pi/20 for k in range(20)]],.013,'Dark',(.03,.03,.03),8,True)
    # Face, tail and brightwork.
    for e in (-1,1):
        x=e*2.30
        box((x+e*.04,0,.47),(.10,1.66,.13),'Chrome',(.46,.46,.45),.03); box((x+e*.085,0,.47),(.03,1.60,.045),'Rubber',(.05,.05,.05),.01)
        for s in (-1,1): box((x-e*.07,s*.80,.47),(.30,.09,.13),'Chrome',(.46,.46,.45),.03)
    box((2.285,0,.655),(.05,1.42,.17),'Dark',(.03,.03,.03),.01)
    for i in range(6): box((2.312,0,.595+i*.024),(.012,.86,.008),'Chrome',(.5,.5,.5),.003)
    for s in (-1,1):
        for k in (0,1): lathe([(.082,0),(.082,.03),(.074,.035),(.05,.028),(0,.022)],(2.296,s*(.50+k*.17),.655),'X',22,'Lamp' if not wreck else 'Glass',(.62,.62,.58))
        box((2.30,s*.735,.655),(.05,.07,.13),'Lamp',(.7,.32,.05),.01)
        box((-2.292,s*.58,.68),(.05,.36,.15),'Lamp',(.42,.02,.015),.012); box((-2.297,s*.36,.68),(.05,.07,.13),'Lamp',(.6,.58,.5),.01)
        box((.70,s*.955,1.0),(.09,.17,.11),'Paint',(1,1,1),.03); box((.655,s*.955,1.0),(.008,.14,.085),'Glass',(.3,.33,.35),.003)
        for x in ([-.86,.02] if kind=='sedan' else [-.30]): box((x+.06,s*.893,.80),(.15,.024,.024),'Chrome',(.5,.5,.5),.008)
        box((0,s*.888,.52),(2.0,.02,.05),'Rubber',(.06,.06,.06),.008)
        tube([(.92,s*.34,.985),(.70,s*.05+s*.3,1.10)],.007,'Dark',(.03,.03,.03),6)
    box((-2.31,0,.66),(.03,.44,.12),'Chrome',(.62,.6,.5),.005); box((2.37,0,.47),(.02,.44,.11),'Chrome',(.62,.6,.5),.005)
    box((0,0,.25),(3.9,1.3,.12),'Dark',(.02,.02,.02),.02); tube([(-2.36,.45,.24),(-1.2,.45,.22)],.028,'Chrome',(.25,.2,.17),10)
    for i,a in enumerate(ax):
        for s in (-1,1): wheel((a,s*.78,wr),wr,.21,s,.18 if wreck and (i+s)%3 else .03)
    if wreck:
        hood=loft([[(1.02+1.2*u,y,0*u+.03*math.cos(y*1.6)+.05*math.sin(u*5+y*3)*u) for y in [(-.74+1.48*k/10) for k in range(11)]] for u in [i/10 for i in range(11)]],smooth=60); apply(hood,'SOLIDIFY',thickness=.018)
        move([hood],Matrix.Translation((1.02,0,.98))@Matrix.Rotation(-1.0,4,'Y')@Matrix.Translation((-1.02,0,0)))
        box((1.62,0,.72),(.62,.5,.36),'Dark',(.06,.055,.05),.05); lathe([(0,0),(.17,0),(.17,.09),(0,.1)],(1.62,0,.90),'Z',20,'Chrome',(.28,.2,.15)); tube([(1.3,.3,.8),(1.5,.45,.86),(1.9,.4,.8),(2.1,.2,.7)],.024,'Rubber',(.04,.04,.04),8)
        dent(shell,(2.1,.7,.7),.8,.20,(-1,-.5,0)); dent(shell,(-.5,-.9,.6),.7,.10,(0,1,0))
    finish(name,base=True)

def container(name,open_=False):
    """twenty-foot container, 6.06 x 2.44 x 2.59"""
    fresh(); L,W,H=6.06,2.44,2.59; t=(1,1,1)
    def corr(n,length,z0,z1,depth):   # corrugated sheet profile along X, facing -Y
        P=[]; p=length/n
        for i in range(n):
            x=-length/2+i*p
            for u,d in ((0,0),(.18,0),(.32,1),(.68,1),(.82,0)): P.append((x+u*p,d*depth))
        P.append((length/2,0)); return P
    for s in (-1,1):
        pr=corr(21,L-.3,0,0,.036); o=loft([[(x,s*(W/2-.012-d),z) for x,d in pr] for z in (.15,1.3,H-.12)],tint=t,smooth=20); apply(o,'SOLIDIFY',thickness=.004)
    pr=corr(8,W-.3,0,0,.036); o=loft([[(L/2-.02-d,x,z) for x,d in pr] for z in (.15,H-.12)],smooth=20); apply(o,'SOLIDIFY',thickness=.004)
    pr=corr(26,L-.2,0,0,.02); o=loft([[(x,y,H-.03-d) for x,d in pr] for y in (-W/2+.05,0,W/2-.05)],smooth=20); apply(o,'SOLIDIFY',thickness=.004)
    for a in (-1,1):
        for b in (-1,1):
            box((a*(L/2-.08),b*(W/2-.08),H/2),(.16,.16,H-.1),bevel=.012)
            for z in (.06,H-.06): c=box((a*(L/2-.085),b*(W/2-.075),z),(.18,.165,.12),bevel=.01); cut(c,[box((a*(L/2-.085),b*(W/2),z),(.08,.2,.05),bevel=.0),box((a*(L/2),b*(W/2-.075),z),(.2,.06,.05),bevel=0)])
    for z,h in ((.09,.15),(H-.07,.12)):
        for b in (-1,1): box((0,b*(W/2-.05),z),(L-.3,.09,h))
        for a in (-1,1): box((a*(L/2-.06),0,z),(.11,W-.3,h))
    box((0,0,.13),(L-.2,W-.16,.035),'Fabric',(.20,.13,.075),.002)
    for i in range(9): box((-L/2+.4+i*.65,0,.06),(.05,W-.2,.09),bevel=.004)
    def door(s):
        P=[]
        q=[box((0,s*(W/4-.02),H/2),(.035,W/2-.10,H-.30),bevel=.008)]
        for k in range(4): q.append(box((-.026,s*(W/4-.02),.50+k*.53),(.022,W/2-.24,.30),bevel=.012))
        for y in (.32,.86):
            q.append(tube([(-.055,s*y,.10),(-.055,s*y,H-.10)],.017,'Chrome',(.34,.32,.3),8))
            for z in (.22,.8,1.5,H-.24): q.append(box((-.05,s*y,z),(.05,.09,.05),'Chrome',(.34,.32,.3),.006))
            q.append(box((-.08,s*(y-.12),1.02+(.1 if y>.5 else 0)),(.018,.42,.035),'Chrome',(.34,.32,.3),.006))
        for z in (.35,.95,1.6,2.2): q.append(tube([(0,s*(W/2-.075),z-.07),(0,s*(W/2-.075),z+.07)],.022,n=8))
        q.append(box((0,s*.015,H/2),(.02,.025,H-.30),'Rubber',(.04,.04,.04),.004)); return q
    for s in (-1,1):
        q=door(s)
        if open_: hinge=(0,s*(W/2-.075),0); move(q,Matrix.Translation(hinge)@Matrix.Rotation(s*(1.95 if s>0 else 2.35),4,'Z')@Matrix.Translation((0,-hinge[1],0)))
        move(q,Matrix.Translation((-L/2+.03,0,0)))
    finish(name)

def coach(name,L=9.4,kind='bus'):
    """hollow shell; the kit supplies floor, roof and wall colliders at the same dimensions: 236 wide, floor 46, roof 292"""
    fresh(); W=2.36; F=.46; H=2.94; dr=L/2-2.5; r=.45; white=(1,1,1)
    def ringx(x,inset=0):
        w=W/2-inset; c=.17; P=[(x,w,F-.24),(x,w,1.0),(x,w,1.46),(x,w*.985,2.36)]
        for k in range(6): a=pi/2*k/5; P.append((x,w*.985-c+c*math.cos(a),H-c+c*math.sin(a)))
        return P+[(p[0],-p[1],p[2]) for p in P[::-1]]
    xs=[-L/2,-L/2+.03]+[-L/2+.03+(L-.06)*i/30 for i in range(1,30)]+[L/2-.03,L/2]
    shell=loft([ringx(x,.03 if i in (0,len(xs)-1) else 0) for i,x in enumerate(xs)],cap=False); apply(shell,'SOLIDIFY',thickness=.045,offset=-1)
    C=[]; panes=[]
    step=1.04; n=int((L-.7)/step); x0=-(n-1)*step/2-.1
    for i in range(n):
        x=x0+i*step
        for s in (-1,1):
            if s>0 and abs(x-dr)<1.0: continue
            C.append(box((x,s*W/2,1.92),(step-.12,.4,.84),bevel=.07,seg=3)); panes.append((x,s))
    C.append(box((dr,W/2,1.38),(1.72,.5,1.86),bevel=.05))
    for a in (-L*.32,L*.34):
        for s in (-1,1): C.append(lathe([(0,-.25),(r+.09,-.25),(r+.09,.25),(0,.25)],(a,s*(W/2-.05),r-.01),'Y',32))
    cut(shell,C)
    import random; rnd=random.Random(5)
    for x,s in panes:
        tube([(x-(step-.12)/2+.04,s*(W/2-.004),1.52),(x+(step-.12)/2-.04,s*(W/2-.004),1.52)],.012,'Rubber',(.05,.05,.05),6)
        if rnd.random()<.62: box((x,s*(W/2-.03),1.92),(step-.12,.008,.84),'Glass',(.06,.075,.08),0)
        else:
            bm=bmesh.new()
            for k in range(9):
                u=rnd.uniform(-.46,.46); d=rnd.uniform(.06,.24); b=rnd.uniform(.04,.13); lowr=k%3; z=1.5 if lowr else 2.34; tip=z+d if lowr else z-d
                v=[bm.verts.new((x+u*(step-.1)+q,s*(W/2-.03),zz)) for q,zz in ((-b,z),(b,z),(rnd.uniform(-.05,.05),tip))]; bm.faces.new(v)
            obj('shard',bm,'Glass',(.06,.075,.08))
    # nose with windscreen, tail open
    nose=loft([[(L/2+dx,y,z) for y in [(-1+2*k/12)*W/2*.985*(1-.06*max(0,dx/.4)) for k in range(13)]] for dx,z in ((.02,.24),(.30,.30),(.34,.62),(.30,1.12),(.20,1.40),(.06,1.48),(.02,1.50))],smooth=40); apply(nose,'SOLIDIFY',thickness=.03,offset=-1)
    fr=loft([[(L/2+.0,y,z) for y in [(-1+2*k/12)*W/2*.96 for k in range(13)]] for z in (1.46,2.92)]); cut(apply(fr,'SOLIDIFY',thickness=.05,offset=0),[box((L/2,s*.56,2.08),(.3,1.02,1.0),bevel=.08) for s in (-1,1)])
    box((L/2,.56,2.08),(.01,1.02,1.0),'Glass',(.06,.075,.08),0)
    box((L/2,-.56,1.72),(.01,1.02,.26),'Glass',(.06,.075,.08),0,(.12,0,0))
    box((L/2+.36,0,.42),(.12,W*.98,.2),'Chrome',(.36,.35,.33),.03)
    box((L/2+.345,0,.80),(.03,1.0,.34),'Dark',(.03,.03,.03),.02)
    for i in range(7): box((L/2+.362,0,.66+i*.047),(.012,.98,.014),'Chrome',(.4,.4,.4),.004)
    for s in (-1,1):
        lathe([(.125,0),(.125,.03),(.11,.045),(.07,.03),(0,.022)],(L/2+.31,s*.86,.80),'X',24,'Lamp',(.6,.6,.55)); box((L/2+.30,s*.86,1.04),(.05,.2,.08),'Lamp',(.7,.3,.04),.015)
        box((-L/2+.02,s*(W/2-.13),1.6),(.06,.26,2.5),bevel=.03); box((-L/2-.02,s*(W/2-.13),.95),(.05,.13,.3),'Lamp',(.4,.02,.015),.015)
        tube([(L/2+.1,s*(W/2-.05),1.75),(L/2+.32,s*(W/2+.12),1.8),(L/2+.3,s*(W/2+.14),1.72)],.014,'Dark',(.04,.04,.04),6); box((L/2+.3,s*(W/2+.15),1.55),(.05,.17,.34),'Dark',(.04,.04,.04),.02)
        for z in (1.22,1.38,.72): box((0,s*(W/2+.006),z),(L-.1,.022,.035),'Rubber' if z==1.22 else 'Paint',(.05,.05,.05) if z==1.22 else white,.008)
        for a in (-L*.32,L*.34): wheel((a,s*(W/2-.17),r),r,.28,s,.05)
    box((-L/2+.02,0,2.72),(.06,W-.3,.4),bevel=.03); box((0,0,.40),(L-.1,W-.12,.10),'Dark',(.05,.045,.04),.01); box((0,0,.455),(L-.1,W-.12,.012),'Rubber',(.07,.065,.06),.003)
    for i in range(int(L/.42)): box((-L/2+.3+i*.42,0,2.885),(.04,W-.24,.04),bevel=.006)
    for s in (-1,1): tube([(-L/2+.3,s*.42,2.42),(L/2-1.7,s*.42,2.42)],.015,'Chrome',(.45,.45,.43),8)
    if kind=='bus':
        k=0
        for i in range(int((L-3.2)/.86)):
            x=-L/2+.75+i*.86
            for s in (-1,1):
                k+=1
                if k%7==3: continue
                lean=-.12-.25*(k%5==0); box((x,s*.76,F+.36),(.44,.78,.12),'Fabric',(.20,.12,.08),.04); box((x-.22,s*.76,F+.72),(.10,.78,.66),'Fabric',(.20,.12,.08),.05,(0,lean,0))
                for y in (.45,1.02): box((x,s*y,F+.16),(.04,.04,.32),'Chrome',(.3,.3,.3),.006)
                tube([(x-.3,s*.44,F+.98),(x-.31,s*.6,F+1.08),(x-.31,s*.92,F+1.08),(x-.3,s*1.08,F+.98)],.014,'Chrome',(.42,.42,.4),8)
    else:
        for s in (-1,1): box((-.6,s*.98,F+.95),(L-2.6,.28,1.5),bevel=.02,tint=(.9,.92,.9));
        box((-1.0,.35,F+.62),(1.9,.56,.10),'Fabric',(.5,.5,.46),.04); tube([(-1.9,.1,F+.5),(-.1,.1,F+.5)],.016,'Chrome',(.5,.5,.5),8); tube([(-1.9,.6,F+.5),(-.1,.6,F+.5)],.016,'Chrome',(.5,.5,.5),8)
        for s in (-1,1): box((L/2-1.2,s*.5,H+.06),(.24,.5,.14),'Lamp',(.05,.12,.5) if s>0 else (.5,.03,.02),.04)
    box((L/2-1.0,.60,F+.40),(.5,.52,.14),'Fabric',(.05,.05,.05),.05); box((L/2-1.25,.60,F+.80),(.12,.52,.7),'Fabric',(.05,.05,.05),.05)
    box((L/2-.28,.2,F+.62),(.4,1.7,.44),'Dark',(.05,.05,.05),.06); tube([(L/2-.56+.12*math.sin(a),.60+.23*math.cos(a),F+.92+.17*math.sin(a)) for a in [q*2*pi/22 for q in range(22)]],.015,'Dark',(.03,.03,.03),8,True)
    finish(name)

def snowcat(name):
    fresh(); t=(1,1,1)
    for s in (-1,1):
        P=[(-1.75,.35),(-1.5,.12),(1.45,.12),(1.85,.45),(1.7,.80),(-1.5,.80),(-1.85,.6)]; loop=[]
        Q=[Vector((x,s*.92,z)) for x,z in P]; n=len(Q)
        for i in range(n):
            a,b=Q[i],Q[(i+1)%n]; m=max(2,int((b-a).length/.13))
            for k in range(m): loop.append(a.lerp(b,k/m))
        for i,p in enumerate(loop):
            d=(loop[(i+1)%len(loop)]-loop[i-1]).normalized(); box(p,(.145,.72,.035),'Rubber',(.05,.05,.05),.008,(0,-math.atan2(d.z,d.x),0)); nrm=Vector((d.z,0,-d.x)); box(p+nrm*(.035 if nrm.dot(p-Vector((0,p.y,.45)))>0 else -.035),(.03,.72,.06),'Chrome',(.3,.27,.24),.006,(0,-math.atan2(d.z,d.x),0))
        for x in (-1.2,-.6,0,.6,1.15): wheel((x,s*.92,.42),.28,.16,s,0)
        wheel((-1.5,s*.92,.5),.24,.16,s,0); wheel((1.52,s*.92,.52),.24,.16,s,0)
        box((-.05,s*.92,.95),(3.5,.80,.05),bevel=.02); box((1.78,s*.92,.86),(.22,.80,.05),bevel=.02,rot=(0,.7,0))
    box((0,0,.62),(3.5,1.05,.5),'Dark',(.06,.055,.05),.04)
    cab=loft([[(x,s*w,z) for x,w,z in ((1.55,.80,.98),(1.62,.86,1.40),(1.25,.80,2.12),(1.05,.74,2.24),(-.10,.76,2.26),(-.22,.80,2.12),(-.25,.86,1.4),(-.25,.86,.98))] for s in (-1,-.96,.96,1)],ring=True,smooth=30); apply(cab,'BEVEL',width=.03,segments=2,limit_method='ANGLE')
    cut(cab,[box((1.44,0,1.76),(.7,1.4,.52),bevel=.05,rot=(0,-.48,0))]+[box((x,s*.86,1.74),(w,.4,.54),bevel=.05) for s in (-1,1) for x,w in ((.98,.42),(.30,.72))]+[box((-.3,0,1.74),(.4,1.1,.5),bevel=.05)])
    inner=loft([[(x,s*w,z) for x,w,z in ((1.50,.76,1.0),(1.56,.81,1.40),(1.21,.76,2.09),(1.03,.70,2.19),(-.08,.72,2.21),(-.17,.76,2.09),(-.20,.81,1.4),(-.20,.81,1.0))] for s in (-1,1)],'Glass',(.05,.06,.065),ring=True)
    box((-1.05,0,1.02),(1.7,1.9,.08),bevel=.02);
    for s in (-1,1): box((-1.05,s*.93,1.30),(1.7,.05,.5),bevel=.015); tube([(.2,s*.62,2.34),(1.0,s*.62,2.34)],.02,'Dark',(.04,.04,.04),8); lathe([(.09,0),(.09,.08),(.07,.10),(0,.09)],(1.1,s*.45,2.38),'X',18,'Lamp',(.65,.65,.6)); lathe([(.10,0),(.10,.05),(.08,.07),(0,.06)],(1.60,s*.58,1.18),'X',18,'Lamp',(.6,.6,.55))
    box((-1.88,0,1.30),(.05,1.9,.5),bevel=.015); box((-.7,.45,1.25),(.7,.6,.42),'Dark',(.08,.07,.06),.04); tube([(-.42,-.7,1.05),(-.42,-.7,2.6),(-.5,-.7,2.7)],.05,'Chrome',(.25,.18,.14),12)
    blade=loft([[(2.35+.22*(1-((k-4)/4)**2)*-1+.05*abs(y)/1.6,y,.10+k*.115) for k in range(9)] for y in (-1.65,-1.2,-.6,0,.6,1.2,1.65)],smooth=40); apply(blade,'SOLIDIFY',thickness=.035)
    for i in range(9): box((2.32,-1.5+i*.375,.12),(.05,.33,.10),'Chrome',(.3,.27,.24),.01)
    for s in (-1,1): tube([(1.4,s*.45,.5),(2.2,s*.62,.42)],.06,'Dark',(.08,.07,.06),10); tube([(1.45,s*.2,.95),(2.18,s*.35,.72)],.035,'Chrome',(.5,.5,.5),10)
    finish(name)

def helicopter(name):
    """a medium rescue machine lying on its belly: 9 m of cabin and boom; the kit buries it in snow"""
    fresh(); t=(1,1,1)
    keys=[(-7.6,.16,.20,1.62),(-6.0,.22,.26,1.56),(-4.0,.36,.42,1.50),(-2.9,.62,.72,1.36),(-2.2,.92,.98,1.22),(-1.2,1.06,1.12,1.14),(.4,1.08,1.14,1.12),(1.5,1.04,1.08,1.08),(2.2,.92,.94,.99),(2.8,.70,.70,.86),(3.2,.42,.42,.74),(3.38,.10,.12,.68)]
    def at(x):
        for A,B in zip(keys,keys[1:]):
            if x<=B[0]: k=(x-A[0])/(B[0]-A[0]); k=k*k*(3-2*k) if A[0]>-3 else k; return [lerp(a,b,k) for a,b in zip(A[1:],B[1:])]
        return keys[-1][1:]
    def ring(x,g=0):
        w,h,z=at(x); P=[]
        for k in range(40):
            a=2*pi*k/40; c,s=math.cos(a),math.sin(a); e=.72; P.append((x,(w+g)*math.copysign(abs(c)**e,c),z+(h+g)*math.copysign(abs(s)**e,s)))
        return P
    xs=[lerp(-7.6,-2.9,i/12) for i in range(12)]+[lerp(-2.9,3.38,(i/40)) for i in range(41)]
    hull=loft([ring(x) for x in xs],ring=True,smooth=40);
    glassy=loft([ring(x,-.02) for x in xs if x>-2.5],'Glass',(.05,.06,.065),ring=True)
    C=[box((-.35,-1.1,1.22),(1.9,.9,1.46),bevel=.09,seg=3)]                       # open sliding door
    C+=[box((-.55,1.15,1.52),(.62,.5,.62),bevel=.10,seg=3),box((.35,1.15,1.52),(.62,.5,.62),bevel=.10,seg=3)]
    for s in (-1,1): C+=[box((1.42,s*1.1,1.42),(.80,.6,.86),bevel=.09,seg=3),box((2.42,s*.44,1.50),(1.0,.74,.62),bevel=.09,seg=3,rot=(0,.52,0)),box((2.72,s*.42,.62),(.7,.42,.30),bevel=.06,seg=3)]
    apply(hull,'SOLIDIFY',thickness=.03,offset=-1); cut(hull,C)
    cut(glassy,[box((-.35,-1.1,1.22),(1.9,1.4,1.46),bevel=.0)])
    box((-.6,0,.30),(3.2,1.7,.06),'Dark',(.10,.10,.10),.01)
    for x in (-1.5,.72): box((x,0,1.15),(.06,1.9,1.7),'Paint',(.5,.52,.5),.02) if x<0 else None
    for y in (-.42,.42): box((1.35,y,.62),(.5,.5,.14),'Fabric',(.10,.10,.10),.04); box((1.08,y,1.0),(.12,.5,.72),'Fabric',(.10,.10,.10),.05,(0,-.14,0))
    box((-1.2,.45,.62),(.5,1.0,.1),'Fabric',(.35,.12,.05),.03); box((-1.4,.45,.95),(.08,1.0,.6),'Fabric',(.35,.12,.05),.03); box((2.1,0,.92),(.4,1.3,.4),'Dark',(.04,.04,.04),.06)
    door=box((-1.85,-1.12,1.20),(1.7,.05,1.4),bevel=.05); cut(door,[box((-1.85,-1.12,1.52),(.62,.3,.6),bevel=.1,seg=3)])
    tube([(-2.8,-1.10,.52),(.62,-1.12,.52)],.02,'Chrome',(.4,.4,.4),8); tube([(-2.8,-1.05,1.94),(.62,-1.08,1.94)],.02,'Chrome',(.4,.4,.4),8)
    cowl=loft([[(x,w*math.cos(a),2.12+h*math.sin(a)) for a in [pi*k/14 for k in range(15)]] for x,w,h in ((-2.9,.12,.06),(-2.5,.42,.32),(-1.6,.62,.52),(-.2,.66,.56),(.7,.60,.48),(1.1,.30,.20),(1.2,.05,.04))],smooth=40)
    for s in (-1,1): lathe([(.17,0),(.19,.12),(.15,.13),(.13,-.2),(0,-.2)],(1.0,s*.32,2.38),'X',22,'Dark',(.06,.06,.06)); lathe([(.14,0),(.17,.35),(.14,.36),(.12,.0)],(-1.9,s*.42,2.42),'X',18,'Chrome',(.16,.12,.10))
    lathe([(.20,0),(.17,.16),(.10,.2),(.09,.46),(.24,.48),(.26,.56),(.16,.62),(.10,.72),(0,.74)],(-.55,0,2.62),'Z',24,'Chrome',(.3,.3,.3))
    for k,(yaw,bend) in enumerate(((.42,.10),(2.0,.20),(3.62,.13),(5.15,.22))):
        B=[]; Lb=5.4 if k!=1 else 3.1
        for i in range(15):
            u=i/14; r=.3+u*Lb; z=3.18-bend*u*u*2.4; c=.135; B.append([(r,c*q[0],z+q[1]+q[0]*.05) for q in ((-1,0),(-.5,.022),(.4,.028),(1,.006),(.4,-.012),(-.5,-.014))])
        b=loft(B,'Dark',(.10,.10,.10),ring=True); g=[b,box((.42,0,3.18),(.5,.16,.07),'Chrome',(.3,.3,.3),.015)]; move(g,Matrix.Translation((-.55,0,0))@Matrix.Rotation(yaw,4,'Z'))
    fin=loft([[(x+lean,y,z) for x,y in ((-.45,0),(-.2,.05),(.25,.04),(.45,0),(.25,-.04),(-.2,-.05))] for z,lean in ((1.5,-7.35),(2.2,-7.62),(3.0,-7.95))],ring=True); stab=loft([[(-6.4+x,y,1.66) if 0 else (-6.4+x,y,1.62+t) for x,t in ((-.28,0),(-.1,.03),(.2,.02),(.3,0),(.2,-.02),(-.1,-.03))] for y in (-1.35,0,1.35)],ring=True)
    for s in (-1,1): loft([[(-6.45+x,s*1.35+y,z) for x,y in ((-.25,0),(0,.025),(.25,0),(0,-.025))] for z in (1.35,2.05)],ring=True)
    lathe([(0,0),(.09,0),(.09,.12),(0,.14)],(-7.62,.12,2.35),'Y',14,'Chrome',(.3,.3,.3))
    for k in range(4): q=box((0,0,.42),(.10,.016,.80),'Dark',(.1,.1,.1),.006); move([q],Matrix.Translation((-7.62,.24,2.35))@Matrix.Rotation(k*pi/2+.4,4,'Y'))
    for s in (-1,1): box((-1.2,s*1.14,.38),(1.5,.42,.34),bevel=.12,seg=4); tube([(1.3,s*.95,.34),(1.5,s*1.14,.06),(1.9,s*1.16,.02)],.035,'Chrome',(.35,.33,.3),8)
    tube([(2.9,0,.35),(3.05,0,.05)],.03,'Chrome',(.35,.33,.3),8); lathe([(.12,0),(.12,.06),(.09,.09),(0,.08)],(2.9,0,.42),'X',18,'Lamp',(.6,.6,.55)); tube([(.2,-1.05,2.16),(.2,-1.45,2.18)],.045,'Dark',(.08,.08,.08),10); lathe([(.0,-.14),(.11,-.14),(.11,.14),(0,.14)],(.2,-1.48,2.1),'X',16,'Dark',(.08,.08,.08))
    dent(hull,(3.0,.3,.7),1.1,.28,(-1,-.2,.3)); dent(hull,(-4.6,-.3,1.7),.9,.16,(0,.3,-1)); dent(glassy,(3.0,.3,.7),1.1,.30,(-1,-.2,.3))
    finish(name,base=True)

def skidder(name):
    """a small forwarder/loader for the timber yard and the quarry"""
    fresh()
    for x in (-1.25,1.25):
        for s in (-1,1): wheel((x,s*.92,.68),.68,.46,s,.03,rim=.5)
    box((-1.2,0,.98),(1.9,1.1,.5),'Dark',(.09,.08,.06),.05); box((1.15,0,1.02),(1.7,.95,.55),'Dark',(.09,.08,.06),.05); lathe([(.2,-.5),(.2,.5)],(0,0,.95),'Z',18,'Dark',(.08,.08,.08))
    hood=box((-1.35,0,1.52),(1.7,1.12,.72),bevel=.09,seg=3); cut(hood,[box((-1.35+i*.13,s*.57,1.55),(.055,.08,.4),bevel=0) for i in range(-3,4) for s in (-1,1)])
    for i in range(6): box((-2.21,0,1.28+i*.09),(.03,.86,.03),'Dark',(.03,.03,.03),.006)
    tube([(-1.8,.38,1.85),(-1.8,.38,2.75),(-1.9,.38,2.85)],.055,'Chrome',(.22,.16,.12),12)
    for sx in (-.42,.62):
        for s in (-1,1): tube([(sx,s*.62,1.2),(sx+(.08 if sx<0 else -.12),s*.58,2.72)],.045,n=8)
    box((.05,0,2.76),(1.5,1.44,.08),bevel=.04); box((.1,0,1.3),(1.05,1.2,.12),bevel=.02); box((-.12,0,1.62),(.5,.5,.12),'Fabric',(.05,.05,.05),.04); box((-.36,0,1.95),(.12,.5,.6),'Fabric',(.05,.05,.05),.05)
    box((.54,0,1.6),(.12,.7,.6),'Dark',(.05,.05,.05),.03); tube([(.44+.05*math.sin(a),.19*math.cos(a),1.95+.17*math.sin(a)) for a in [k*2*pi/18 for k in range(18)]],.014,'Dark',(.03,.03,.03),8,True)
    for s in (-1,1): tube([(.9,s*.42,1.35),(1.9,s*.42,1.75),(2.65,s*.42,.75)],.085,n=8); tube([(1.1,s*.42,1.0),(1.95,s*.42,1.5)],.05,'Chrome',(.45,.45,.45),10); box((.62,s*.5,2.60),(.1,.18,.12),'Lamp',(.6,.6,.55),.02)
    pr=((0,.62),(-.1,.35),(-.05,.08),(.15,-.05),(.75,-.08)); b=loft([[(2.75+x,y,.32+z) for x,z in pr] for y in (-1.12,-.5,0,.5,1.12)],smooth=40); apply(b,'SOLIDIFY',thickness=.04)
    for s in (-1,1): loft([[(2.72,s*1.12,.95),(2.62,s*1.12,.66),(2.68,s*1.12,.36),(2.9,s*1.12,.25),(3.5,s*1.12,.23)],[(2.72,s*1.08,.95),(2.62,s*1.08,.66),(2.68,s*1.08,.36),(2.9,s*1.08,.25),(3.5,s*1.08,.23)]],ring=True)
    for i in range(8): box((3.55,-1.0+i*.286,.245),(.22,.09,.05),'Chrome',(.35,.32,.3),.012)
    finish(name)

def dish(name):
    """the reflector alone: a paraboloid of pressed panels, 22 m across the rim, facing +Z, origin at the bottom of the bowl"""
    fresh(); R,D=11.0,3.6; z=lambda r:D*(r/R)**2; import random; rnd=random.Random(3)
    rings=[.9,3.2,5.6,8.2,11.0]; counts=[12,12,24,24]
    for k,(a,b) in enumerate(zip(rings,rings[1:])):
        n=counts[k]
        for i in range(n):
            if (k,i) in ((3,4),(3,5),(2,5),(3,17),(1,9)): continue
            t0,t1=2*pi*(i+.006)/n,2*pi*(i+.994)/n; m=6; S=[]; tilt=rnd.uniform(-.02,.02)+(.10 if (k,i) in ((3,6),(3,16),(2,4)) else 0)
            for u in range(m+1):
                r=lerp(a+.012,b-.012,u/m); S.append([(r*math.cos(t),r*math.sin(t),z(r)+tilt*(u/m)*b*.25) for t in [lerp(t0,t1,v/m) for v in range(m+1)]])
            o=loft(S,tint=(1,1,1) if rnd.random()<.8 else (.86,.87,.86),smooth=30); apply(o,'SOLIDIFY',thickness=.05,offset=-1)
    for i in range(24):
        t=2*pi*i/24; r0=1.0 if i%2==0 else 5.6; P=[(r*math.cos(t),r*math.sin(t),z(r)-.09) for r in [lerp(r0,R,k/7) for k in range(8)]]; tube(P,.05,'Paint',(.72,.5,.38),6)
        Q=[(r*math.cos(t),r*math.sin(t),z(r)-.09-.95*(1-(r-r0)/(R-r0))-.12) for r in [lerp(r0,R-.2,k/7) for k in range(8)]]; tube(Q,.055,'Paint',(.72,.5,.38),6)
        for k in range(7): tube([P[k],Q[k+1]] if k%2 else [Q[k],P[k+1]],.028,'Paint',(.7,.48,.36),5)
    for r,dz in ((3.2,.12),(5.6,.12),(8.2,.12),(11.0,.02),(5.6,1.0)): tube([(r*math.cos(t),r*math.sin(t),z(r)-dz) for t in [2*pi*k/72 for k in range(72)]],.06,'Paint',(.72,.5,.38),6,True)
    lathe([(0,.0),(.95,.05),(1.0,.12),(1.0,-.7),(.0,-.75)],(0,0,0),'Z',28,'Paint',(.7,.7,.68))
    finish(name,base=False)

def feed(name):
    """receiver horn that hangs over the dish: origin at the mouth, pointing down"""
    fresh(); lathe([(.0,.3),(.42,.05),(.62,0),(.64,.05),(.46,.45),(.44,1.3),(.56,1.35),(.56,1.75),(.40,1.85),(.34,2.3),(0,2.35)],(0,0,0),'Z',28)
    for k in range(6): a=k*pi/3; box((.55*math.cos(a),.55*math.sin(a),1.0),(.10,.05,.7),'Chrome',(.35,.33,.3),.01,(0,0,a))
    for q in (0,2.1,4.2): tube([(.42*math.cos(q),.42*math.sin(q),1.9),(.8*math.cos(q),.8*math.sin(q),2.1),(.9*math.cos(q+.3),.9*math.sin(q+.3),2.6)],.03,'Rubber',(.04,.04,.04),8)
    finish(name,base=False)

def rocket(name):
    """an old sounding rocket, 1.3 m across and 9.5 m tall"""
    fresh(); r=.66
    lathe([(0,0),(.40,0),(.30,.35),(.44,.36),(r,.50),(r,.9),(r*1.02,.92),(r*1.02,1.02),(r,1.04),(r,3.6),(r*1.02,3.62),(r*1.02,3.72),(r,3.74),(r,6.1),(r*1.03,6.12),(r*1.03,6.26),(r*.98,6.28),(r*.96,6.9),(r*.86,7.7),(r*.66,8.5),(r*.36,9.15),(r*.12,9.45),(.03,9.5),(.02,9.9),(0,9.9)],(0,0,0),'Z',48,smooth=25)
    lathe([(.42,.02),(.50,-.42),(.46,-.42),(.36,.0)],(0,0,.0),'Z',32,'Chrome',(.16,.12,.10))
    for k in range(4):
        a=k*pi/2+pi/4; f=loft([[(x,y,zz) for x,y in ((r-.05,-th),(r-.05,th),(r+w,th*.3),(r+w,-th*.3))] for zz,w,th in ((-.15,.62,.02),(.25,.66,.035),(1.2,.42,.035),(1.9,.03,.02))],ring=True,tint=(.75,.30,.16)); move([f],Matrix.Rotation(a,4,'Z'))
        c=box((r+.03,0,3.4),(.07,.13,5.0),bevel=.02); move([c],Matrix.Rotation(a+pi/4,4,'Z'))
    for z_,h in ((2.2,.42),(5.0,.42)): o=lathe([(r+.004,z_),(r+.004,z_+h)],(0,0,0),'Z',48,'Paint',(.75,.30,.16))
    for k in range(8): a=k*pi/4; p=box((r+.004,0,5.7),(.02,.26,.34),bevel=.01); move([p],Matrix.Rotation(a+.2,4,'Z'))
    finish(name)

def radome(name):
    """geodesic shell: radius 7.4 m, standing on a 5.2 m high drum wall; some panels gone. Origin on the drum's top ring."""
    fresh(); import random; rnd=random.Random(9); R=7.6; base=-.0
    bm=bmesh.new(); bmesh.ops.create_icosphere(bm,subdivisions=3,radius=R)
    cutz=1.4; bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],plane_co=(0,0,cutz),plane_no=(0,0,-1),clear_outer=True); bm.faces.ensure_lookup_table(); faces=[[v.co.copy() for v in f.verts] for f in bm.faces]; edges=[(e.verts[0].co.copy(),e.verts[1].co.copy()) for e in bm.edges]; bm.free()
    P=bmesh.new(); hole=Vector((.55,-.45,.70)).normalized()
    for f in faces:
        c=sum(f,Vector())/len(f); d=c.normalized()
        if d.angle(hole)<.42+rnd.uniform(-.07,.10) or rnd.random()<.035: continue
        n=c.normalized(); q=[c+(v-c)*.965 for v in f]; top=[P.verts.new(v*1.0) for v in q]; mid=P.verts.new(c*1.022 if c.length<R*.999 else c*1.012); bot=[P.verts.new(v*.988) for v in q]; m=len(q)
        for i in range(m): P.faces.new((top[i],top[(i+1)%m],mid)); P.faces.new((top[(i+1)%m],top[i],bot[i],bot[(i+1)%m]))
        P.faces.new(bot[::-1])
    bmesh.ops.recalc_face_normals(P,faces=P.faces); obj('panels',P,'Paint',(1,1,1),20)
    for a,b in edges: tube([a*.992,b*.992],.045,'Paint',(.55,.42,.34),6)
    rr=math.sqrt(R*R-cutz*cutz); tube([(rr*math.cos(t),rr*math.sin(t),cutz) for t in [2*pi*k/64 for k in range(64)]],.13,'Paint',(.6,.45,.36),8,True)
    o=[x for x in bpy.context.scene.objects]; move(o,Matrix.Translation((0,0,-cutz))); finish(name,base=False)

def sawbench(name):
    fresh(); wood=(.30,.20,.12)
    box((0,0,.86),(3.6,1.1,.07),'Fabric',wood,.012); box((0,0,.74),(3.5,1.0,.16),bevel=.02)
    for x in (-1.6,-.55,.55,1.6):
        for s in (-1,1): box((x,s*.44,.36),(.10,.10,.72),bevel=.012)
    for x in (-1.6,1.6): box((x,0,.18),(.08,.86,.08),bevel=.01)
    n=44; bm=bmesh.new(); ring=[]
    for side in (-.003,.003):
        V=[]
        for i in range(n):
            a=2*pi*i/n; V.append(bm.verts.new((.52*math.cos(a),side,.52*math.sin(a)))); a+=2*pi/n*.35; V.append(bm.verts.new((.57*math.cos(a),side,.57*math.sin(a))))
        ring.append(V)
    bm.faces.new(ring[0]); bm.faces.new(ring[1][::-1])
    for i in range(2*n): bm.faces.new((ring[0][i],ring[0][(i+1)%(2*n)],ring[1][(i+1)%(2*n)],ring[1][i]))
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bl=obj('blade',bm,'Chrome',(.40,.33,.28),20); move([bl],Matrix.Translation((.1,0,.92)))
    lathe([(.11,-.05),(.11,.05),(0,.06)],(.1,0,.92),'Y',18,'Chrome',(.3,.28,.26)); g=[box((.1,.0,1.52),(1.1,.09,.10),bevel=.03),box((-.4,.34,1.22),(.07,.07,.7),bevel=.01)]
    lathe([(.0,-.05),(.30,-.05),(.32,-.02),(.32,.02),(.30,.05),(0,.05)],(.1,.72,.55),'Y',26,'Paint'); box((1.0,.78,.38),(.8,.5,.55),'Dark',(.10,.10,.08),.05); lathe([(.12,-.06),(.12,.06)],(1.0,.62,.55),'Y',16,'Chrome',(.3,.3,.3))
    for z in (.87,.23): tube([(.1,.70,z if z<.5 else .87),(1.0,.62,z*.55+.2)],.018,'Rubber',(.04,.04,.04),6)
    lathe([(.05,-.5),(.05,.5)],(-1.2,0,.92),'Y',14,'Chrome',(.35,.33,.3)); lathe([(.05,-.5),(.05,.5)],(1.35,0,.92),'Y',14,'Chrome',(.35,.33,.3)); box((-.7,-.30,1.0),(1.7,.06,.16),bevel=.01)
    finish(name)

def minecart(name):
    fresh(); b=loft([[(sx*(.72+.12*k),sy*(.36+.08*k),.38+.72*k) for sx,sy in ((1,1),(-1,1),(-1,-1),(1,-1))] for k in (0,.5,1)],ring=True,cap=False,smooth=10); bm=bmesh.new(); bm.from_mesh(b.data); bmesh.ops.holes_fill(bm,edges=[e for e in bm.edges if e.is_boundary and max(v.co.z for v in e.verts)<.5]); bm.to_mesh(b.data); bm.free(); apply(b,'SOLIDIFY',thickness=.03)
    for k in (.05,.5,.97):
        w,d,z=.72+.12*k,.36+.08*k,.38+.72*k
        for s in (-1,1): box((0,s*(d+.02),z),(2*w+.06,.04,.07),bevel=.008); box((s*(w+.02),0,z),(.04,2*d+.06,.07),bevel=.008)
    box((0,0,.32),(1.6,.5,.12),'Dark',(.09,.075,.06),.015)
    for x in (-.45,.45):
        lathe([(.03,-.42),(.03,.42)],(x,0,.17),'Y',12,'Chrome',(.25,.2,.17))
        for s in (-1,1): lathe([(0,-.03),(.19,-.03),(.19,-.015),(.165,-.01),(.16,.04),(.10,.045),(.08,.02),(0,.03)][::1 if s>0 else 1],(x,s*.34,.17),'Y',24,'Chrome',(.28,.2,.16))
    for s in (-1,1): lathe([(.05,0),(.05,.14),(.09,.15),(.09,.18),(0,.19)],(s*.8 if s>0 else -.99,0,.34),'X',14,'Dark',(.09,.075,.06))
    finish(name)

def winder(name):
    """headframe sheave: 2.6 m spoked wheel in bearings, axle along Y, origin at the hub"""
    fresh(); r=1.25; prof=[(r*.93,-.07),(r,-.09),(r*1.0,-.06),(r*.95,-.02),(r*.95,.02),(r,.06),(r,.09),(r*.93,.07)]; P=[(R_*math.cos(0),a) for R_,a in prof]; lathe(prof+[prof[0]],(0,0,0),'Y',56)
    for k in range(10):
        a=k*2*pi/10
        for s in (-1,1): tube([(.14*math.cos(a+.15*s),s*.11,.14*math.sin(a+.15*s)),(r*.94*math.cos(a),0,r*.94*math.sin(a))],.026,n=7)
    lathe([(0,-.2),(.16,-.2),(.18,-.12),(.18,.12),(.16,.2),(0,.2)],(0,0,0),'Y',22); lathe([(.06,-.55),(.06,.55)],(0,0,0),'Y',14,'Chrome',(.35,.33,.3))
    for s in (-1,1): box((0,s*.44,-.05),(.4,.2,.28),'Dark',(.10,.08,.06),.03)
    finish(name,base=False)

def bell(name):
    """a cast church bell, 1.1 m across the mouth, origin at the crown"""
    fresh(); lathe([(0,0),(.22,-.02),(.30,-.10),(.33,-.30),(.37,-.60),(.45,-.82),(.56,-.95),(.57,-1.0),(.52,-1.0),(.42,-.82),(.34,-.6),(.28,-.2),(0,-.12)],(0,0,0),'Z',40,'Chrome',(.34,.23,.10),30)
    for z,r in ((-.18,.325),(-.80,.447),(-.86,.485)): tube([(r*math.cos(t),r*math.sin(t),z) for t in [2*pi*k/40 for k in range(40)]],.010,'Chrome',(.34,.23,.10),6,True)
    tube([(0,0,-.1),(0.05,0,-.85)],.022,'Chrome',(.2,.15,.1),8); lathe([(0,-.1),(.08,-.06),(.09,0),(.07,.07),(0,.1)],(.055,0,-.92),'Z',16,'Chrome',(.2,.15,.1)); box((0,0,.10),(.18,1.3,.22),'Fabric',(.18,.12,.08),.02); lathe([(.05,-.8),(.05,.8)],(0,0,.10),'Y',12,'Chrome',(.2,.17,.14))
    finish(name,base=False)

def hospital(name,kind):
    fresh(); w=(.62,.63,.60)
    if kind=='bed':
        for s in (-1,1): tube([(-1.0,s*.42,.50),(1.0,s*.42,.50)],.022,'Paint',w,8); tube([(-.45,s*.46,.55),(-.45,s*.46,.84),(.45,s*.46,.84),(.45,s*.46,.55)],.013,'Chrome',(.5,.5,.48),8); tube([(-.15,s*.46,.55),(-.15,s*.46,.84)],.01,'Chrome',(.5,.5,.48),6)
        for x,h in ((-1.02,1.06),(1.02,.86)): tube([(x,-.44,.12),(x,-.44,h-.1),(x,-.36,h),(x,.36,h),(x,.44,h-.1),(x,.44,.12)],.022,'Paint',w,10); [tube([(x,y,.5),(x,y,h-.02)],.010,'Paint',w,6) for y in (-.25,-.08,.08,.25)]
        for x in (-1.02,1.02):
            for s in (-1,1): lathe([(0,-.02),(.055,-.02),(.06,0),(.055,.02),(0,.02)],(x,s*.44,.06),'Y',16,'Rubber',(.05,.05,.05))
        m=loft([[(x,y,.54+.10*(1-(abs(y)/.44)**6)+.012*noise.noise(Vector((x*3,y*3,1)))+(.30*max(0,(-x-.35)) if x<-.35 else 0)) for y in [(-.44+.88*k/12) for k in range(13)]] for x in [(-.98+1.96*k/24) for k in range(25)]],'Fabric',(.42,.40,.34),smooth=60); apply(m,'SOLIDIFY',thickness=.09)
        b=loft([[(x,y,.67+.035*noise.noise(Vector((x*4,y*4,5)))-(max(0,abs(y)-.44)*2.2)) for y in [(-.56+1.12*k/20) for k in range(21)]] for x in [(-.1+1.0*k/18) for k in range(19)]],'Fabric',(.26,.32,.30),smooth=60); apply(b,'SOLIDIFY',thickness=.012); box((-.78,0,.86),(.34,.56,.12),'Fabric',(.46,.44,.38),.055,(0,.28,0),4)
        tube([(-.9,.52,.1),(-.9,.52,1.9)],.012,'Chrome',(.5,.5,.48),8); tube([(-.9,.42,1.86),(-.9,.52,1.9),(-.9,.62,1.86)],.008,'Chrome',(.5,.5,.48),6); box((-.9,.62,1.70),(.02,.12,.22),'Glass',(.3,.1,.08),.01)
    else:
        for s in (-1,1): tube([(-.95,s*.30,.80),(.95,s*.30,.80)],.02,'Chrome',(.5,.5,.48),8)
        for x in (-.7,.7):
            for s in (-1,1): tube([(x,s*.30,.80),(-x*.6,s*.30,.16)],.016,'Chrome',(.5,.5,.48),8); lathe([(0,-.02),(.08,-.02),(.085,0),(.08,.02),(0,.02)],(x*.9,s*.30,.085),'Y',18,'Rubber',(.05,.05,.05)); tube([(x*.9,s*.30,.085),(x*.6,s*.30,.18)],.014,'Chrome',(.5,.5,.48),6)
        for s in (-1,1): tube([(-.6,s*.18,.18),(.6,s*.18,.18)],.012,'Chrome',(.5,.5,.48),6)
        box((0,0,.86),(1.9,.58,.09),'Fabric',(.10,.13,.12),.04,(0,0,0),3); box((-.72,0,.96),(.34,.46,.11),'Fabric',(.44,.42,.36),.05,(0,0,0),4)
        for y in (.0,): [box((x,0,.90),(.07,.62,.03),'Dark',(.10,.07,.04),.01) for x in (-.2,.45)]
    finish(name)

def console(name):
    """listening-room desk: sloped panel of dials and keys, 2.2 m wide, facing -Y"""
    fresh(); g=(.40,.46,.41)
    o=loft([[(x,y,z) for y,z in ((-.42,0),(-.42,.70),(-.36,.76),(.02,.84),(.18,1.36),(.42,1.40),(.42,0))] for x in (-1.1,1.1)],ring=True,tint=g,smooth=15); apply(o,'BEVEL',width=.015,segments=2,limit_method='ANGLE')
    def on(u,v,q): return Vector((u,.02+.16*v-.02,.84+.52*v))
    import random; rnd=random.Random(2)
    for i in range(5):
        x=-.88+i*.44; box((x,.085,1.10),(.40,.03,.44),'Dark',(.10,.11,.10),.012,(-.30,0,0))
        if i%2==0:
            lathe([(.13,0),(.13,.03),(.115,.035),(.11,.012),(0,.02)],(0,0,0),'Y',26,'Chrome',(.35,.36,.34)); q=[bpy.context.scene.objects[-1]]; s=lathe([(.108,.0),(.07,.012),(0,.018)],(0,0,0),'Y',22,'Lamp',(.05,.42,.16)); move(q+[s],Matrix.Translation((x,.066,1.16))@Matrix.Rotation(-.30,4,'X')@Matrix.Rotation(pi,4,'Z'))
        else:
            for a in range(3):
                for b in range(3): k=lathe([(.024,0),(.022,.03),(0,.032)],(0,0,0),'Y',12,'Dark' if (a+b)%2 else 'Chrome',(.2,.2,.2)); move([k],Matrix.Translation((x-.12+a*.12,.04+b*.035,1.0+b*.115))@Matrix.Rotation(-.30,4,'X')@Matrix.Rotation(pi,4,'Z'))
        for k in range(8): box((x-.17+k*.048,.065-.0,.925),(.018,.02,.018),'Lamp',rnd.choice(((.5,.05,.03),(.05,.4,.12),(.5,.32,.05),(.1,.1,.1))),.003,(-.3,0,0))
    for r in range(3): [box((-.95+c*.062,-.30+r*.075,.785+r*.017),(.045,.05,.022),'Fabric',(.42,.40,.34),.006,(.18,0,0)) for c in range(31)]
    for s in (-1,1): box((s*.55,-.425,.40),(.96,.012,.56),'Paint',tuple(c*.85 for c in g),.004); tube([(s*.55-.1,-.45,.62),(s*.55+.1,-.45,.62)],.010,'Chrome',(.4,.4,.4),6)
    finish(name)

def rackunit(name):
    """a tall steel equipment rack full of tape drives and panels, 60 x 70 x 200, facing -Y"""
    fresh(); g=(.34,.40,.37); import random; rnd=random.Random(4)
    for a in (-1,1):
        for b in (-1,1): box((a*.28,b*.33,1.0),(.04,.04,2.0),'Paint',g,.006)
    box((0,.02,1.0),(.54,.62,1.94),'Dark',(.05,.055,.05),.008); box((0,0,2.0),(.62,.72,.05),'Paint',g,.012); box((0,0,.05),(.62,.72,.10),'Paint',g,.012)
    for s in (-1,1):
        box((s*.295,0,1.02),(.012,.64,1.86),'Paint',g,.004)
        for k in range(10): box((s*.303,0,1.5+k*.035),(.008,.44,.012),'Dark',(.04,.04,.04),.002)
    z=.14
    for h,t in ((.18,'vent'),(.20,'keys'),(.62,'tape'),(.14,'lamps'),(.26,'dials'),(.12,'vent'),(.28,'patch')):
        box((0,-.325,z+h/2),(.53,.03,h-.012),'Paint',tuple(c*rnd.uniform(.8,1.1) for c in g),.006)
        for sx in (-1,1): tube([(sx*.235,-.345,z+h*.3),(sx*.235,-.375,z+h*.3),(sx*.235,-.375,z+h*.7),(sx*.235,-.345,z+h*.7)],.006,'Chrome',(.45,.45,.43),6)
        if t=='vent': [box((0,-.342,z+.03+k*.022),(.38,.006,.010),'Dark',(.03,.03,.03),.001) for k in range(int((h-.05)/.022))]
        if t=='keys' or t=='lamps': [box((-.17+c*.042,-.344,z+.05+r*.05),(.022,.014,.022),'Lamp' if t=='lamps' or rnd.random()<.2 else 'Fabric',rnd.choice(((.5,.05,.03),(.05,.4,.12),(.5,.32,.05),(.12,.12,.12),(.12,.12,.12))),.003) for c in range(9) for r in range(int((h-.05)/.05))]
        if t=='tape': [lathe([(0,0),(.02,.02),(.03,.012),(.03,.004),(.10,.004),(.105,.012),(.115,.012),(.115,0)],(sx*.12 if sx else 0,-.34,z+h*.62),'Y',26,'Chrome',(.3,.3,.29)) for sx in (-1,1)]+[box((0,-.343,z+.12),(.36,.012,.10),'Dark',(.04,.04,.04),.004)]
        if t=='dials': [lathe([(.055,-.012),(.055,0),(.0,0)],(-.13+c*.13,-.34,z+h*.5),'Y',20,'Lamp',(.34,.33,.24)) for c in range(3)]
        if t=='patch': [lathe([(.010,-.006),(.006,-.006),(.006,0)],(-.18+c*.04,-.341,z+.05+r*.05),'Y',8,'Dark',(.02,.02,.02)) for c in range(10) for r in range(4)]; [tube([(-.18+a*.04,-.345,z+.05+p*.05),(-.18+(a+b)*.02,-.43,z-.06+rnd.uniform(-.08,.03)),(-.18+b*.04,-.345,z+.05+q_*.05)],.006,'Rubber',rnd.choice(((.3,.03,.02),(.03,.03,.03),(.3,.24,.04))),6) for a,p,b,q_ in ((0,1,5,2),(3,3,8,0),(2,0,9,3),(6,2,7,1))]
        z+=h
    finish(name)

def locker(name):
    fresh();
    for k in range(4):
        x=-.57+k*.38; b=box((x,0,.95),(.37,.48,1.86),bevel=.012); cut(b,[box((x,-.26,.96),(.325,.1,1.74),bevel=.0)])
        q=[box((0,-.225,.96),(.32,.018,1.73),bevel=.006)]+[box((0,-.238,1.60+j*.04),(.18,.012,.012),'Dark',(.02,.02,.02),.002) for j in range(4)]+[box((.11,-.245,.98),(.02,.03,.12),'Chrome',(.4,.4,.38),.005),box((0,-.238,1.44),(.09,.006,.045),'Chrome',(.5,.48,.4),.002)]
        a={1:1.25,3:.35}.get(k,0)
        if a: move(q,Matrix.Translation((-.16,-.22,0))@Matrix.Rotation(-a,4,'Z')@Matrix.Translation((.16,.22,0)))
        move(q,Matrix.Translation((x,0,0)))
        box((x,.0,1.62),(.33,.42,.015),'Paint',(.7,.7,.7),.003)
    box((0,0,1.90),(1.54,.52,.03),bevel=.008); box((0,.02,.03),(1.50,.44,.06),'Dark',(.05,.05,.05),.006); finish(name)

def filing(name):
    fresh()
    for k in range(2):
        x=-.31+k*.62; box((x,.0,.68),(.60,.54,1.34),bevel=.012)
        for d in range(4):
            o=.24 if (k,d) in ((0,3),(1,1)) else .0; box((x,-.275-o,.19+d*.325),(.55,.02,.30),bevel=.008); box((x,-.292-o,.24+d*.325),(.11,.012,.05),'Chrome',(.5,.48,.4),.003); tube([(x-.07,-.285-o,.15+d*.325),(x-.07,-.315-o,.15+d*.325),(x+.07,-.315-o,.15+d*.325),(x+.07,-.285-o,.15+d*.325)],.007,'Chrome',(.4,.4,.38),6)
            if o:
                for s in (-1,1): box((x+s*.25,-.27-o/2,.17+d*.325),(.01,o+.02,.22),bevel=.002)
                for j in range(7): box((x,-.29-o+.035+j*.03,.20+d*.325+(j%3)*.008),(.44,.004,.24),'Fabric',(.42,.36,.22),.0)
    finish(name)

def machine(name):
    """a big belt-driven diesel generator on a plinth: 1.9 x 1.0 x 1.5"""
    fresh(); box((0,0,.07),(1.9,.95,.14),'Fabric',(.30,.30,.28),.02); box((-.25,0,.26),(1.2,.5,.26),'Dark',(.10,.09,.08),.03); box((-.25,0,.62),(1.05,.46,.5),bevel=.05,seg=3)
    for k in range(4): x=-.64+k*.26; box((x,0,.95),(.22,.40,.20),bevel=.03,seg=3); lathe([(.05,0),(.05,.05),(0,.055)],(x,0,1.05),'Z',14,'Chrome',(.35,.34,.32)); tube([(x,.22,.95),(x,.32,.98),(x,.34,1.05)],.030,'Chrome',(.24,.17,.13),8); tube([(x,-.20,1.0),(x,-.30,.96),(x,-.31,.6)],.008,'Chrome',(.4,.36,.3),6)
    tube([(-.72,.34,1.05),(.22,.34,1.05),(.3,.34,1.15),(.3,.34,1.9)],.045,'Chrome',(.24,.17,.13),12); lathe([(.09,0),(.16,.04),(.16,.30),(.10,.34)],(-.25,-.0,1.12),'Z',22,'Paint')
    lathe([(0,-.05),(.40,-.05),(.43,-.03),(.43,.03),(.40,.05),(.36,.02),(.12,.02),(.10,.07),(0,.07)],(-.90,0,.56),'X',36,'Dark',(.12,.11,.10)); lathe([(0,-.42),(.10,-.42),(.27,-.38),(.31,-.3),(.31,.3),(.27,.38),(.10,.42),(0,.42)],(.58,0,.56),'X',32)
    for k in range(14): a=k*2*pi/14; o=box((.58,0,.33),(.5,.022,.05),bevel=.006); move([o],Matrix.Translation((.58,0,.56))@Matrix.Rotation(a,4,'X')@Matrix.Translation((-.58,0,0)))
    box((.62,-.30,1.05),(.5,.16,.5),bevel=.02); [lathe([(.055,-.01),(.055,0),(0,0)],(.48+c*.14,-.385,1.14),'Y',18,'Lamp',(.34,.33,.24)) for c in range(3)]; [box((.48+c*.09,-.385,.94),(.035,.02,.05),'Lamp',((.5,.05,.03),(.05,.4,.12),(.12,.12,.12),(.12,.12,.12))[c],.004) for c in range(4)]
    box((.62,-.24,.80),(.06,.06,.2),'Dark',(.08,.08,.08),.005); lathe([(0,-.28),(.13,-.27),(.14,-.24),(.14,.24),(.13,.27),(0,.28)],(-.25,-.34,1.35),'X',22); tube([(-.2,-.34,1.22),(-.2,-.28,1.0),(-.3,-.24,.7)],.012,'Rubber',(.04,.04,.04),6); finish(name)

def tomb(name,kind):
    fresh(); s=(.42,.42,.39)
    if kind=='cross': box((0,0,.12),(.5,.32,.24),'Fabric',s,.02); c=[box((0,0,.72),(.14,.11,1.0),'Fabric',s,.015),box((0,0,.90),(.56,.11,.14),'Fabric',s,.015)]
    elif kind=='slab':
        P=[(-.32,0),(-.32,.70)]+[(.32*math.cos(a),.70+.20*math.sin(a)) for a in [pi-pi*k/12 for k in range(1,12)]]+[(.32,.70),(.32,0)]
        o=loft([[(x,y,z+.1) for x,z in P] for y in (-.06,.06)],'Fabric',s,ring=True,smooth=30); apply(o,'BEVEL',width=.012,segments=2,limit_method='ANGLE'); box((0,0,.06),(.82,.30,.14),'Fabric',s,.02); [box((0,-.062,.70-k*.09),(.36-.06*(k%2),.008,.022),'Fabric',(.2,.2,.19),.002) for k in range(4)]
    else: box((0,0,.1),(.9,.9,.2),'Fabric',s,.02); box((0,0,.5),(.62,.62,.62),'Fabric',s,.02); box((0,0,.84),(.72,.72,.08),'Fabric',s,.015); lathe([(.24,0),(.16,1.1),(0,1.3)],(0,0,.86),'Z',4,'Fabric',s,10)
    finish(name)

ALL={'car_sedan':lambda n:car(n,'sedan'),'car_wreck':lambda n:car(n,'sedan',True),'car_wagon':lambda n:car(n,'wagon'),'car_pickup':lambda n:car(n,'pickup'),
 'container':lambda n:container(n),'container_open':lambda n:container(n,True),'bus':lambda n:coach(n,9.4,'bus'),'ambulance':lambda n:coach(n,5.6,'amb'),'snowcat':snowcat,'helicopter':helicopter,'loader':skidder,
 'dish':dish,'feed':feed,'rocket':rocket,'radome':radome,'sawbench':sawbench,'minecart':minecart,'sheave':winder,'bell':bell,'bed_ward':lambda n:hospital(n,'bed'),'gurney':lambda n:hospital(n,'gurney'),
 'console':console,'rack_tape':rackunit,'lockers':locker,'filing':filing,'generator':machine,'grave_cross':lambda n:tomb(n,'cross'),'grave_slab':lambda n:tomb(n,'slab'),'grave_spire':lambda n:tomb(n,'spire')}
if __name__=='__main__':
    for n,f in ALL.items():
        if only and n not in only: continue
        try: f(n)
        except Exception as e:
            import traceback; print('MODEL FAILED',n,repr(e)); traceback.print_exc()
