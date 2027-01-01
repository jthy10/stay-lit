"""Tools for modelling the hotel's furniture from code. Builds on Pipeline/Props/model.py and adds what a furnished
room needs: real texture coordinates in metres with the grain along the wood, cushions, cloth, picture frames, bevels
shaded like bevels, and a finish that checks every model against props.txt.
Units are metres, z up, fronts face -Y (which is +Y in the game). Slots in TILE are scanned or plated surfaces made by
textures.py; the rest are the tinted Own_ materials, for old painted iron and everything outdoors."""
import bpy, bmesh, math, os, random, sys
HERE=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[HERE,HERE+'/../Props']
import model
from model import apply, use, cut, move, dent, lerp, curve
from metro import soft, words as _words
from mathutils import Matrix, Vector, noise
pi=math.pi; out=model.out; only=model.only
# slot: metres one repeat covers (None: the coordinates are the picture's own), and whether the grain runs along u or v
TILE=dict(Walnut=(1.3,'u'),Burl=(1.0,'v'),Oak=(1.2,'v'),Timber=(1.1,'v'),Stave=(1.7,'v'),Linen=(.45,0),Terry=(.35,0),Taupe=(.4,0),Velvet=(.6,0),Burgundy=(.6,0),Runner=(.55,0),Leather=(.7,0),Canvas=(.5,0),
 Marble=(1.2,0),MarbleBlack=(.9,0),Brass=(.6,0),Steel=(.7,'u'),Plated=(.6,0),Gilt=(.6,0),Porcelain=(.9,0),Enamel=(.9,0),Lacquer=(.9,0),Black=(.7,0),Grey=(.8,0),Rubber=(.6,0),Mirror=(1,0),Shade=(.6,0),
 PrintLarge=(None,0),PrintTall=(None,0),PrintWide=(None,0))
OWN=['Paint','Glass','Chrome','Fabric','Dark','Lamp']
model.SLOTS[:]=OWN+list(TILE); SLOTS=model.SLOTS
SIZE={r[0]:tuple(float(x)/100 for x in r[1:4]) for r in (l.strip().split(';') for l in open(HERE+'/props.txt') if l.strip() and l[0]!='#')}
_seed=[0]
def fresh(seed=0): model.fresh(); _seed[0]=seed
def _uvobj(name,bm,mat,tint,smooth): return model.obj(name,bm,mat,tint,smooth)
def project(bm,s=None,off=True):
    """box projection in the part's own space; the first coordinate runs along its longest side"""
    uv=bm.loops.layers.uv.verify(); bm.normal_update()
    if s is None: s=[max(v.co[i] for v in bm.verts)-min(v.co[i] for v in bm.verts) for i in range(3)]
    g=max(range(3),key=lambda i:s[i]); _seed[0]+=1; r=random.Random(_seed[0]*7919); du,dv=(r.random()*3,r.random()*3) if off else (0,0)
    for f in bm.faces:
        n=f.normal; k=max(range(3),key=lambda i:abs(n[i])); ax=[i for i in range(3) if i!=k]; a,b=(g,[i for i in ax if i!=g][0]) if g in ax else ax
        for l in f.loops: l[uv].uv=(l.vert.co[a]+du,l.vert.co[b]+dv)
def turn(c,rot): return Matrix.Translation(c)@Matrix.Rotation(rot[2],4,'Z')@Matrix.Rotation(rot[1],4,'Y')@Matrix.Rotation(rot[0],4,'X')
def box(c,s,mat='Walnut',tint=(1,1,1),bevel=.004,rot=(0,0,0),seg=2):
    bm=bmesh.new(); bmesh.ops.create_cube(bm,size=1); bmesh.ops.scale(bm,vec=s,verts=bm.verts)
    if bevel>0: bmesh.ops.bevel(bm,geom=bm.edges[:],offset=min(bevel,min(s)*.45),segments=seg,affect='EDGES',profile=.6)
    project(bm,s); bmesh.ops.transform(bm,matrix=turn(c,rot),verts=bm.verts); return model.obj('box',bm,mat,tint)
AX={'Z':Matrix.Identity(4),'Y':Matrix.Rotation(-pi/2,4,'X'),'X':Matrix.Rotation(pi/2,4,'Y')}
def lathe(profile,c=(0,0,0),axis='Z',n=28,mat='Brass',tint=(1,1,1),smooth=40,arc=1.):
    """profile: (radius, along); a closed turn unless arc is less than one"""
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); R=[]; L=[0]; full=arc>=1; m=n if full else n+1
    for (a,b),(d,e) in zip(profile,profile[1:]): L.append(L[-1]+math.hypot(d-a,e-b))
    for r,a in profile: R.append([bm.verts.new((r*math.cos(2*pi*arc*i/n),r*math.sin(2*pi*arc*i/n),a)) for i in range(m)] if r>1e-5 else [bm.verts.new((0,0,a))])
    big=max(p[0] for p in profile)*2*pi*arc
    for q,(A,B) in enumerate(zip(R,R[1:])):
        for i in range(n):
            j=(i+1)%m
            if len(A)==1 and len(B)==1: continue
            vs,us=([A[0],B[j],B[i]],[(i+.5,0),(i+1,1),(i,1)]) if len(A)==1 else ([A[i],A[j],B[0]],[(i,0),(i+1,0),(i+.5,1)]) if len(B)==1 else ([A[i],A[j],B[j],B[i]],[(i,0),(i+1,0),(i+1,1),(i,1)])
            f=bm.faces.new(vs)
            for l,(x,y) in zip(f.loops,us): l[uv].uv=(L[q+y],x/n*big)
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-6); E=[e for e in bm.edges if e.is_boundary]
    if E: bmesh.ops.holes_fill(bm,edges=E,sides=0)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); bmesh.ops.transform(bm,matrix=Matrix.Translation(c)@AX[axis],verts=bm.verts); return model.obj('lathe',bm,mat,tint,smooth)
def rod(a,b,r,mat='Brass',tint=(1,1,1),n=12): return tube([a,b],r,mat,tint,n)
def tube(points,r,mat='Plated',tint=(1,1,1),n=10,closed=False,flat=1.,up0=None):
    """a round or, with flat, an oval bar along a path; r may be a function of the way along"""
    P=[Vector(p) for p in points]; bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); R=[]; up=Vector(up0) if up0 else None; L=[0]
    for a,b in zip(P,P[1:]+P[:1]): L.append(L[-1]+(b-a).length)
    for i,p in enumerate(P):
        d=((P[(i+1)%len(P)] if closed or i+1<len(P) else p)-(P[i-1] if closed or i else p)).normalized()
        x=d.orthogonal().normalized() if up is None else (up-d*up.dot(d)).normalized(); up=x; y=d.cross(x); q=r(i/(len(P)-1)) if callable(r) else r
        R.append([bm.verts.new(p+(x*math.cos(2*pi*k/n)*flat+y*math.sin(2*pi*k/n))*q) for k in range(n)])
    q=(r(.5) if callable(r) else r)*2*pi
    for a in range(len(P) if closed else len(P)-1):
        A,B=R[a],R[(a+1)%len(P)]
        for k in range(n):
            f=bm.faces.new((A[k],A[(k+1)%n],B[(k+1)%n],B[k]))
            for l,(x,y) in zip(f.loops,((L[a],k),(L[a],k+1),(L[a+1],k+1),(L[a+1],k))): l[uv].uv=(x,y/n*q)
    if not closed:
        for f in (bm.faces.new(R[0][::-1]),bm.faces.new(R[-1])):
            for l in f.loops: l[uv].uv=(l.vert.co.x,l.vert.co.y+l.vert.co.z)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return model.obj('tube',bm,mat,tint,50)
def loft(S,mat='Enamel',tint=(1,1,1),cap=True,ring=True,smooth=35,swap=False,loop=False):
    """skin over a row of outlines with the same number of points; loop joins the last to the first, for shells such as basins"""
    if loop: S=list(S)+[S[0]]; cap=False
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); S=[[Vector(p) for p in s] for s in S]; R=[[bm.verts.new(p) for p in s] for s in S]; n=len(S[0]); m=n if ring else n-1
    V=[0]
    for A,B in zip(S,S[1:]): V.append(V[-1]+sum((a-b).length for a,b in zip(A,B))/n)
    mid=S[len(S)//2]; U=[0]
    if mat in TILE and TILE[mat][1]: _seed[0]+=1; r=random.Random(_seed[0]*7919); U=[r.random()*3]; o_=r.random()*3; V=[v+o_ for v in V]   # no two boards alike
    for i in range(n): U.append(U[-1]+(mid[(i+1)%n]-mid[i]).length)
    for q,(A,B) in enumerate(zip(R,R[1:])):
        for i in range(m):
            f=bm.faces.new((A[i],A[(i+1)%n],B[(i+1)%n],B[i]))
            for l,(x,y) in zip(f.loops,((U[i],V[q]),(U[i+1],V[q]),(U[i+1],V[q+1]),(U[i],V[q+1]))): l[uv].uv=(y,x) if swap else (x,y)
    if cap and ring:
        for f in (bm.faces.new(R[0][::-1]),bm.faces.new(R[-1])):
            f.normal_update(); k=max(range(3),key=lambda i:abs(f.normal[i])); a,b=[i for i in range(3) if i!=k]
            for l in f.loops: l[uv].uv=(l.vert.co[a],l.vert.co[b])
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-6); bmesh.ops.dissolve_degenerate(bm,dist=1e-5,edges=bm.edges); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return model.obj('loft',bm,mat,tint,smooth)
def rr(w,d,r,k=5,x=0,y=0):
    """outline of a rectangle with round corners, anticlockwise"""
    r=min(r,w/2-1e-4,d/2-1e-4); P=[]
    for cx,cy,a in ((1,1,0),(-1,1,1),(-1,-1,2),(1,-1,3)):
        for i in range(k+1): t=(a+i/k)*pi/2; P.append((x+cx*(w/2-r)+r*math.cos(t),y+cy*(d/2-r)+r*math.sin(t)))
    return P
def pot(levels,mat='Porcelain',tint=(1,1,1),k=6,smooth=40,cap=True,c=(0,0,0),loop=False):
    """a vessel or a case from (z,width,depth,corner radius[,x,y]) from the outside bottom, over the rim, to the inside"""
    return loft([[(p[0]+c[0],p[1]+c[1],l[0]+c[2]) for p in rr(l[1],l[2],l[3],k,*(l[4:6] if len(l)>4 else (0,0)))] for l in levels],mat,tint,cap,True,smooth,False,loop)
def slab(P,z,h,mat='Walnut',tint=(1,1,1),bevel=.004,rot=(0,0,0),c=(0,0,0),seg=2):
    """a board cut to any outline, lying flat, its edges eased"""
    bm=bmesh.new(); f=bm.faces.new([bm.verts.new((p[0],p[1],0)) for p in P]); bm.normal_update()
    if f.normal.z<0: bmesh.ops.reverse_faces(bm,faces=[f])
    e=bmesh.ops.extrude_face_region(bm,geom=[f]); bmesh.ops.translate(bm,vec=(0,0,h),verts=[v for v in e['geom'] if isinstance(v,bmesh.types.BMVert)]); bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
    if bevel>0:
        E=[x for x in bm.edges if len(x.link_faces)==2 and x.calc_face_angle(0)>.8]; bmesh.ops.bevel(bm,geom=E,offset=min(bevel,h*.45),segments=seg,affect='EDGES',profile=.6)
    project(bm); bmesh.ops.transform(bm,matrix=turn(c,rot)@Matrix.Translation((0,0,z)),verts=bm.verts); return model.obj('slab',bm,mat,tint,35)
def sheet(G,mat='Linen',thick=.004,tint=(1,1,1),smooth=70,side=0.,uv0=(0,0)):
    """a cloth from a grid of points G[row][column]; the front is where rows cross columns"""
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); G=[[Vector(p) for p in r] for r in G]; R=[[bm.verts.new(p) for p in r] for r in G]; m,n=len(G),len(G[0])
    U=[0]; V=[0]
    for i in range(n-1): U.append(U[-1]+max((G[q][i+1]-G[q][i]).length for q in (0,m//2,m-1)))
    for i in range(m-1): V.append(V[-1]+max((G[i+1][q]-G[i][q]).length for q in (0,n//2,n-1)))
    for a in range(m-1):
        for b in range(n-1):
            f=bm.faces.new((R[a][b],R[a][b+1],R[a+1][b+1],R[a+1][b]))
            for l,(x,y) in zip(f.loops,((U[b],V[a]),(U[b+1],V[a]),(U[b+1],V[a+1]),(U[b],V[a+1]))): l[uv].uv=(x+uv0[0],y+uv0[1])
    o=model.obj('sheet',bm,mat,tint,smooth); return apply(o,'SOLIDIFY',thickness=thick,offset=side) if thick else o
def cushion(c,s,mat='Velvet',puff=.35,pipe=.005,rot=(0,0,0),tint=(1,1,1),n=20,corner=.16,wrinkle=.004,seed=1,pipemat=None):
    """an upholstered pad: domed top and bottom, soft sides, a corded seam round both edges"""
    w,d,h=s; r=corner*min(w,d); bm=bmesh.new(); bmesh.ops.create_cube(bm,size=2); bmesh.ops.subdivide_edges(bm,edges=bm.edges[:],cuts=n-1,use_grid_fill=True)
    for v in bm.verts:
        x,y,z=v.co; k=max(abs(x),abs(y))
        # round the plan's corners
        px,py=x*w/2,y*d/2; ix,iy=w/2-r,d/2-r
        if abs(px)>ix and abs(py)>iy:
            a,b=(abs(px)-ix)/r,(abs(py)-iy)/r; m=max(a,b); t=m/math.hypot(a,b) if m>1e-6 else 1; px,py=math.copysign(ix+a*t*r,px),math.copysign(iy+b*t*r,py)
        dome=((1-min(1,abs(x))**4)*(1-min(1,abs(y))**4))**.7; e=h*puff*.5; pz=z*(h/2-e+e*dome); out_=(1-z*z)*min(h,.12)*.10*(k**8)
        l=math.hypot(px,py) or 1; q=Vector((px+px/l*out_,py+py/l*out_,pz)); q.z+=wrinkle*dome*noise.noise(Vector((px*5+seed,py*7,z*3)))*1.6; v.co=q
    project(bm,(w,d,h)); M=turn(c,rot); bmesh.ops.transform(bm,matrix=M,verts=bm.verts); o=model.obj('cushion',bm,mat,tint,60); o['soft']=1
    if pipe:
        for s_ in (1,-1): e=h*(1-puff)/2; tube([M@Vector((x,y,s_*e)) for x,y in rr(w+.002,d+.002,r,6)],pipe,pipemat or mat,tint,7,True)
    return o
def frame(w,h,prof,mat='Gilt',c=(0,0,0),tint=(1,1,1)):
    """a mitred frame standing in the XZ plane: prof is (in from the outer edge, forward) from the back outer edge round to the inner edge"""
    S=[]
    for sx,sz in ((-1,-1),(1,-1),(1,1),(-1,1),(-1,-1)): S.append([Vector((c[0]+sx*(w/2-a),c[1]-f,c[2]+sz*(h/2-a))) for a,f in prof])
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); n=len(prof); L=[0]
    for a,b in zip(prof,prof[1:]+prof[:1]): L.append(L[-1]+math.hypot(a[0]-b[0],a[1]-b[1]))
    for A,B in zip(S,S[1:]):
        P=[bm.verts.new(p) for p in A]; Q=[bm.verts.new(p) for p in B]; ax=0 if abs(A[0].x-B[0].x)>1e-6 else 2; g=(B[0]-A[0]).length*0
        for i in range(n):
            j=(i+1)%n; f=bm.faces.new((P[i],Q[i],Q[j],P[j]))
            for l,v in zip(f.loops,(L[i],L[i],L[i+1],L[i+1])): l[uv].uv=(l.vert.co[ax],v)
    bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-5); bmesh.ops.recalc_face_normals(bm,faces=bm.faces); return model.obj('frame',bm,mat,tint,28)
def picture(w,h,c,slot):
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); f=bm.faces.new([bm.verts.new((c[0]+x*w/2,c[1],c[2]+z*h/2)) for x,z in ((-1,-1),(1,-1),(1,1),(-1,1))])
    for l,t in zip(f.loops,((0,0),(1,0),(1,1),(0,1))): l[uv].uv=t
    return model.obj('picture',bm,slot,(1,1,1),30)
def words(t,c,size,mat='Black',tint=(1,1,1),deep=.0008,rot=(pi/2,0,0),align='CENTER'): return _words(t,c,size,mat,tint,deep,rot,align)
def screws(points,r=.004,axis='Y',mat='Plated',flip=False):
    s=-1 if axis=='Y' and not flip or axis!='Y' and flip else 1
    for p in points: lathe([(r,0),(r,s*r*.4),(r*.6,s*r*.7),(0,s*r*.7)],p,axis,8,mat,(1,1,1),20)
def knob(c,r=.014,mat='Brass'): return lathe([(r*.45,.004),(r*.45,-.012),(r*.8,-.016),(r,-.021),(r*.9,-.027),(r*.5,-.030),(0,-.031)],c,'Y',18,mat)
def pull(c,w,mat='Brass',r=.005,out_=.024,axis='X'):
    a=Vector((1,0,0)) if axis=='X' else Vector((0,0,1)); c=Vector(c); return [tube(soft([c-a*w/2+Vector((0,.004,0)),c-a*w/2-Vector((0,out_*.7,0)),c-a*(w/2-.012)-Vector((0,out_,0)),c+a*(w/2-.012)-Vector((0,out_,0)),c+a*w/2-Vector((0,out_*.7,0)),c+a*w/2+Vector((0,.004,0))],3),r,mat,(1,1,1),8)]+[lathe([(r*2,.001),(r*2,-.003),(r*1.2,-.005),(r,-.005)],tuple(c+a*s*w/2),'Y',14,mat) for s in (-1,1)]
def castor(c,r=.05,mat='Grey',w=.03,swivel=0.,fork='Plated'):
    """a swivel castor whose plate is at c and whose wheel stands on the floor"""
    x,y,z=c; d=Vector((math.cos(swivel),math.sin(swivel),0)); o=d*r*.45; R=Matrix.Translation((x+o.x,y+o.y,r))@Matrix.Rotation(swivel,4,'Z')
    q=[lathe([(r*.55,-w*.42),(r*.9,-w*.5),(r,-w*.3),(r,w*.3),(r*.9,w*.5),(r*.55,w*.42),(r*.5,w*.2),(r*.25,w*.2),(r*.2,w*.62),(0,w*.62)],(0,0,0),'Y',20,'Rubber'),lathe([(r*.55,w*.42),(r*.9,w*.5),(r*.5,-w*.2),(r*.2,-w*.62),(0,-w*.62)],(0,0,0),'Y',14,mat)]
    q+=[box((-r*.12*0,s*w*.72,r*.45),(r*.7,.003,r*1.35),fork,(1,1,1),.001,(0,-.35,0)) for s in (-1,1)]; move(q,R)
    box((x,y,r*2.12),(r*1.3,w*2.2,.004),fork,(1,1,1),.001,(0,0,swivel)); lathe([(r*.5,r*2.1),(r*.5,z-.004),(r*.62,z-.003),(r*.62,z)],(x,y,0),'Z',14,fork)
def folds(u,seed=0.,k=9.):
    """uneven gathers in hanging cloth: -1..1"""
    return .62*math.sin(u*k*2*pi+1.7*math.sin(u*k*.37*2*pi+seed)+seed)+.28*math.sin(u*k*2.23*2*pi+seed*2.1)+.35*noise.noise(Vector((u*k*1.3,seed,0)))
def noisy(o,amp,freq,seed=0,along=None):
    for v in o.data.vertices: n=noise.noise_vector(v.co*freq+Vector((seed,seed*2,0)))*amp; v.co+=n if along is None else Vector(along)*n.x
    return o

def finish(name,free=(),rays=12):
    """join, shade, bake where dirt gathers into the vertex alpha, scale the coordinates, check and write the glb.
    free: axes (0,1,2) on which small parts may stand out of the size asked for; there the model stays where it was built"""
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH']; bad=[]
    for o in obs:
        me=o.data; use(o)
        bm=bmesh.new(); bm.from_mesh(me); open_=sum(1 for e in bm.edges if e.is_boundary)
        if not open_ and bm.calc_volume(signed=True)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces); bm.to_mesh(me); bad.append(o.name)
        if open_ and not o.name.startswith('picture'): bad.append('open:%s:%d'%(o.name,open_))
        bm.free(); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(o['smooth']))
        if len(me.polygons)<4000 and 'soft' not in o: apply(o,'WEIGHTED_NORMAL',keep_sharp=True,weight=60)
        t=o['tint']; a=me.color_attributes.new('Color','FLOAT_COLOR','CORNER') if 'Color' not in me.color_attributes else me.color_attributes['Color']
        a.data.foreach_set('color',[x for _ in range(len(me.loops)) for x in (t[0],t[1],t[2],1)]); me.color_attributes.active_color=a
        uv=me.uv_layers[0] if me.uv_layers else None
        if uv is None:
            bm=bmesh.new(); bm.from_mesh(me); project(bm); bm.to_mesh(me); bm.free(); uv=me.uv_layers[0]
        uv.name='UV'
        for p in me.polygons:
            tile,g=TILE.get(SLOTS[p.material_index],(1.5,0))
            if tile is None: continue
            for li in p.loop_indices: x,y=uv.data[li].uv; uv.data[li].uv=(y/tile,x/tile) if g=='v' else (x/tile,y/tile)
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
    if len(obs)>1: bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active; me=o.data
    lo=[min(v.co[i] for v in me.vertices) for i in range(3)]; hi=[max(v.co[i] for v in me.vertices) for i in range(3)]; got=[hi[i]-lo[i] for i in range(3)]; want=SIZE[name]
    k=[want[i]/got[i] for i in range(3)]; at=[-(lo[0]+hi[0])/2,-(lo[1]+hi[1])/2,-lo[2]]
    for i in free: k[i]=1; at[i]=0
    note='' if all(.93<x<1.07 for x in k) else '  SIZE OFF'; me.transform(Matrix.Diagonal((*k,1))@Matrix.Translation(at))
    from mathutils.bvhtree import BVHTree
    bm=bmesh.new(); bm.from_mesh(me); tree=BVHTree.FromBMesh(bm); occ=[]
    D=[Vector((math.cos(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),math.sin(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),(i+.5)/rays)) for i in range(rays)]
    for v in bm.verts: q=v.normal.to_track_quat('Z','Y'); occ.append(sum(1 for d in D if tree.ray_cast(v.co+v.normal*.006,q@d,.4)[0])/rays)
    bm.free(); a=me.color_attributes['Color']
    for l in me.loops: a.data[l.index].color[3]=1-occ[l.vertex_index]
    o.name=me.name=name; use(o); used={p.material_index for p in me.polygons}
    for i in reversed(range(len(me.materials))):
        if i not in used: o.active_material_index=i; bpy.ops.object.material_slot_remove()
    me.calc_loop_triangles(); use(o)
    bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb',use_selection=True,export_format='GLB',export_vertex_color='ACTIVE',export_all_vertex_colors=False,export_image_format='NONE')
    print('MODEL %s tris %d made %s want %s%s %s %s'%(name,len(me.loop_triangles),' '.join('%.0f'%(x*100) for x in got),' '.join('%.0f'%(x*100) for x in want),note,[m.name for m in me.materials],sorted(set(bad))),flush=True)
def run(ALL):
    import time, traceback
    for n,f in ALL.items():
        if only and n not in only: continue
        t=time.time()
        try: f(n); print('  %.0fs'%(time.time()-t))
        except Exception as e: print('MODEL FAILED',n,repr(e)); traceback.print_exc()
