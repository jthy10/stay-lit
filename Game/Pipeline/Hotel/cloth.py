"""Real cloth for beds and tables: Blender's cloth solver run for a few dozen frames, then thickness and a finish."""
from kit import *
def solid(c,s,r=.03,name='solid',seg=3):
    """something for cloth to lie on; removed again by drape"""
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1); bmesh.ops.scale(bm,vec=s,verts=bm.verts)
    if r: bmesh.ops.bevel(bm,geom=bm.edges[:],offset=r,segments=seg,affect='EDGES',profile=.5)
    bmesh.ops.transform(bm,matrix=Matrix.Translation(c),verts=bm.verts); return collide(plainobj(name,bm))
def plainobj(name,bm):
    me=bpy.data.meshes.new(name); bm.normal_update(); bm.to_mesh(me); bm.free(); o=bpy.data.objects.new(name,me); bpy.context.scene.collection.objects.link(o); return o
def collide(o,thick=.004,grip=12.):
    m=o.modifiers.new('c','COLLISION'); s=o.collision; s.thickness_outer=thick; s.thickness_inner=.05; s.cloth_friction=grip; return o
def settle(o,frames=60,mass=.35,bend=.6,stretch=18.,air=1.2,quality=6,own=0,pins=None,pressure=0.,shrink=0.,gravity=1.,colliders=True,gap=.004,keep=1.):
    """run the solver on o and freeze the result"""
    sc=bpy.context.scene; sc.frame_start=1; sc.frame_end=frames; sc.gravity=(0,0,-9.81*gravity); use(o); m=o.modifiers.new('cloth','CLOTH'); s=m.settings
    s.quality=quality; s.mass=mass; s.air_damping=air; s.bending_stiffness=bend; s.tension_stiffness=s.compression_stiffness=stretch; s.shear_stiffness=stretch*.4; s.tension_damping=s.compression_damping=8; s.bending_damping=.8; s.shrink_min=shrink
    if pins: s.vertex_group_mass=pins; s.pin_stiffness=keep
    if pressure: s.use_pressure=True; s.uniform_pressure_force=pressure
    c=m.collision_settings; c.use_collision=colliders; c.distance_min=gap; c.collision_quality=4; c.friction=10; c.use_self_collision=bool(own); c.self_distance_min=own or .01; c.self_friction=8
    m.point_cache.frame_start=1; m.point_cache.frame_end=frames
    for f in range(1,frames+1): sc.frame_set(f)
    dg=bpy.context.evaluated_depsgraph_get(); co=[v.co.copy() for v in o.evaluated_get(dg).data.vertices]; o.modifiers.remove(m)
    if o.data.shape_keys: o.shape_key_clear()
    for v,c in zip(o.data.vertices,co): v.co=c
    sc.frame_set(1); return co
def gridobj(w,d,nx,ny,c=(0,0,0),shape=None):
    bm=bmesh.new(); V=[[bm.verts.new((c[0]+w*(i/nx-.5),c[1]+d*(j/ny-.5),c[2])) for i in range(nx+1)] for j in range(ny+1)]
    for j in range(ny):
        for i in range(nx): bm.faces.new((V[j][i],V[j][i+1],V[j+1][i+1],V[j+1][i]))
    return plainobj('cloth',bm)
def rows(o,nx,ny): co=[v.co.copy() for v in o.data.vertices]; return [co[j*(nx+1):(j+1)*(nx+1)] for j in range(ny+1)]
def normals(G):
    m,n=len(G),len(G[0]); return [[((G[j][min(i+1,n-1)]-G[j][max(i-1,0)]).cross(G[min(j+1,m-1)][i]-G[max(j-1,0)][i])).normalized() for i in range(n)] for j in range(m)]
def smooth(G,k=1):
    m,n=len(G),len(G[0])
    for _ in range(k): G=[[G[j][i]*.5+(G[max(j-1,0)][i]+G[min(j+1,m-1)][i]+G[j][max(i-1,0)]+G[j][min(i+1,n-1)])*.125 for i in range(n)] for j in range(m)]
    return G
def finer(G,k=2):
    """Catmull-Rom between the solved points, both ways"""
    def line(P):
        Q=[]
        for i in range(len(P)-1):
            a,b,c,d=P[max(i-1,0)],P[i],P[i+1],P[min(i+2,len(P)-1)]
            for j in range(k): t=j/k; Q.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
        return Q+[P[-1]]
    A=[line(r) for r in G]; return [list(r) for r in zip(*[line(list(c)) for c in zip(*A)])]
def quilt(G,cell,mat='Linen',thick=.03,edge=.004,puff=0.,cells=(5,5),tint=(1,1,1),wrinkle=0.,seed=0):
    """a filled cover from a solved grid: full in the middle, thin at the hem; cell is the grid's spacing"""
    N=normals(G); m,n=len(G),len(G[0]); top=[]; bot=[]
    for j in range(m):
        a=[]; b=[]
        for i in range(n):
            e=min(i,n-1-i)*cell[0]; f=min(j,m-1-j)*cell[1]; q=min(1,min(e,f)/.07); q=math.sqrt(max(0,1-(1-q)**2)); u,v=i/(n-1)*cells[0],j/(m-1)*cells[1]
            t=edge+(thick-edge)*q; t+=puff*(abs(math.sin(u*pi)*math.sin(v*pi))**.45-.6)*q; t+=wrinkle*q*(noise.noise(Vector((i*cell[0]*7+seed,j*cell[1]*4,seed)))+.6*noise.noise(Vector((i*cell[0]*17,j*cell[1]*11+seed,seed))))
            a.append(G[j][i]+N[j][i]*t); b.append(G[j][i])
        top.append(a); bot.append(b)
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); T=[[bm.verts.new(p) for p in r] for r in top]; B=[[bm.verts.new(p) for p in r] for r in bot]
    def face(q,t):
        f=bm.faces.new(q)
        for l,(i,j) in zip(f.loops,t): l[uv].uv=(i*cell[0],j*cell[1])
    for j in range(m-1):
        for i in range(n-1): t=((i,j),(i+1,j),(i+1,j+1),(i,j+1)); face([T[y][x] for x,y in t],t); t=t[::-1]; face([B[y][x] for x,y in t],t)
    ring=[(i,0) for i in range(n)]+[(n-1,j) for j in range(1,m)]+[(i,m-1) for i in range(n-2,-1,-1)]+[(0,j) for j in range(m-2,0,-1)]
    for a,b in zip(ring,ring[1:]+ring[:1]): face([B[a[1]][a[0]],B[b[1]][b[0]],T[b[1]][b[0]],T[a[1]][a[0]]],(a,b,b,a))
    o=model.obj('quilt',bm,mat,tint,75); o['soft']=1; return o
def lay(G,cell,i0,i1,j0,j1,up,mat,thick=.004,**kw):
    """a strip of other cloth lying on part of a solved grid"""
    N=normals(G); P=[[G[j][i]+N[j][i]*up for i in range(i0,i1+1)] for j in range(j0,j1+1)]; o=quilt(P,cell,mat,thick,.002,**kw); return o
def pillow(M,w=.68,d=.44,puff=5.,mat='Linen',seed=1,dentat=None,n=20):
    """two sheets sewn together and blown up, which is what gives a pillow its seams and creases"""
    k=int(n*d/w); bm=bmesh.new(); bmesh.ops.create_grid(bm,x_segments=n,y_segments=k,size=1)
    bmesh.ops.scale(bm,vec=(w/2,d/2,1),verts=bm.verts); r=random.Random(seed)
    g=bmesh.ops.extrude_face_region(bm,geom=bm.faces[:]); bmesh.ops.translate(bm,vec=(0,0,.012),verts=[v for v in g['geom'] if isinstance(v,bmesh.types.BMVert)]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    for v in bm.verts: v.co+=Vector((r.uniform(-1,1),r.uniform(-1,1),r.uniform(-1,1)))*.0012
    project(bm,(w,d,.01)); o=plainobj('pillow',bm); settle(o,28,.3,.25,22,2,7,0,None,puff,0.,0.,False)
    me=o.data
    if dentat:
        for v in me.vertices:
            q=math.hypot((v.co.x-dentat[0])/.17,(v.co.y-dentat[1])/.15)
            if q<1 and v.co.z>0: v.co.z-=dentat[2]*(1-q*q)**2
    bm=bmesh.new(); bm.from_mesh(me); bmesh.ops.transform(bm,matrix=M,verts=bm.verts); bpy.data.objects.remove(o,do_unlink=True); p=model.obj('pillow',bm,mat,(1,1,1),70); p['soft']=1; return p
