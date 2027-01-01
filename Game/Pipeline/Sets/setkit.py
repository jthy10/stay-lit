"""Tools for the models of the story sets. Everything of Pipeline/Hotel/kit.py, plus printed paper, clear glass and a finish of its own.
Units are metres, z up. A model is built as one looks at it: front to -Y, right is +X. In the game the front faces -Y too, and right is -X,
so what is built at (x,y,z) metres stands at (-100x,100y,100z) of the place that StorySets*.inl gives it. Nothing is moved or centred.
Slots beside the hotel's: Booth, Pub, Tale (printed sheets, coordinates are the sheet's own), Clear (windows), Crystal (bottles and glasses), Drink, Glow (lit), Screen."""
import bpy, bmesh, json, math, os, random, sys, traceback
SETS=os.path.dirname(os.path.abspath(__file__)); sys.path[:0]=[SETS,SETS+"/../Hotel",SETS+"/../Props"]
import kit, model
from kit import *
from mathutils import Matrix, Vector, noise
pi=math.pi; out=model.out; only=model.only
for s in ('Booth','Pub','Tale'): TILE[s]=(None,0)
for s in ('Clear','Crystal','Drink','Glow','Foam'): TILE[s]=(.6,0)
TILE['Screen']=TILE['Blur']=(None,0)
model.SLOTS[:]=kit.OWN+list(TILE); SLOTS=model.SLOTS
SHEET={}
for s,f in (('Booth','print_booth'),('Pub','print_pub'),('Tale','print_tale')):
    p=f'{SETS}/{f}.json'; SHEET[s]=json.load(open(p)) if os.path.exists(p) else {}
def V(*a): return Vector(a)
def cell(slot,name,u,v,inset=.0): # a point of a printed thing, u to the right and v up, both 0..1
    x,y,w,h=SHEET[slot][name]; i=inset; return ((x+w*(i+u*(1-2*i)))/2048,1-(y+h*(i+(1-v)*(1-2*i)))/2048)
def card(slot,name,c,w,h=None,rot=(0,0,0),curl=0.,seed=0,n=1,thick=0.,inset=.004,tint=(1,1,1)):
    """a printed thing standing in the XZ plane, its middle at c, facing -Y; curl lifts the lower corners like pinned paper"""
    x,y,W,H=SHEET[slot][name]; h=h or w*H/W; n=n if not curl else 10; bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); G=[]; r=random.Random(seed)
    a,b=.6+r.random()*.8,.6+r.random()*.8
    for j in range(n+1):
        row=[]
        for i in range(n+1):
            u,v=i/n,j/n; lift=curl*((1-v)**2.4*(.35+a*u**3+b*(1-u)**3)+.10*math.sin(u*5+seed)*(1-v)); row.append((bm.verts.new(((u-.5)*w,-lift,(v-.5)*h)),cell(slot,name,u,v,inset)))
        G.append(row)
    for j in range(n):
        for i in range(n):
            q=(G[j][i],G[j][i+1],G[j+1][i+1],G[j+1][i]); f=bm.faces.new([k[0] for k in q])
            for l,k in zip(f.loops,q): l[uv].uv=k[1]
    bmesh.ops.transform(bm,matrix=turn(c,rot),verts=bm.verts); o=model.obj('picture',bm,slot,tint,60); o['soft']=1
    return apply(o,'SOLIDIFY',thickness=thick,offset=-1) if thick else o
def words(t,c,size,mat='Black',tint=(1,1,1),deep=.0008,rot=(pi/2,0,0)):
    """raised letters in the font of the game's signs, their middle at c, facing -Y"""
    k=bpy.data.curves.new('w','FONT'); k.font=bpy.data.fonts.load(SETS+'/../../Content/Ward/UI/BarlowCondensed-ExtraBold.ttf',check_existing=True); k.body=t; k.size=size; k.align_x=k.align_y='CENTER'; k.extrude=deep; k.resolution_u=3; k.space_character=1.06
    o=bpy.data.objects.new('w',k); bpy.context.scene.collection.objects.link(o); bpy.context.view_layer.update(); me=bpy.data.meshes.new_from_object(o); bpy.data.objects.remove(o,do_unlink=True)
    bm=bmesh.new(); bm.from_mesh(me); q=model.obj('picture',bm,mat,tint,30); q.data.transform(turn(c,rot)); return q
def disc(slot,name,c,r,n=48,axis='Y',tint=(1,1,1),rot=(0,0,0)):
    """a round printed face; axis Y looks to -Y, Z looks up"""
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); m=bm.verts.new((0,0,0)); P=[bm.verts.new((r*math.cos(2*pi*i/n),0,r*math.sin(2*pi*i/n))) for i in range(n)]
    for i in range(n):
        f=bm.faces.new((m,P[i],P[(i+1)%n]))
        for l,(u,v) in zip(f.loops,((.5,.5),*[(.5+.5*math.cos(2*pi*k/n),.5+.5*math.sin(2*pi*k/n)) for k in (i,i+1)])): l[uv].uv=cell(slot,name,u,v)
    M=turn(c,rot)@(Matrix.Rotation(-pi/2,4,'X') if axis=='Z' else Matrix.Identity(4)); bmesh.ops.transform(bm,matrix=M,verts=bm.verts); return model.obj('picture',bm,slot,tint,30)
def band(slot,name,c,r,h,arc=.6,n=16,tint=(1,1,1),turn_=0.):
    """a label round a bottle or a can: middle of the label towards -Y"""
    bm=bmesh.new(); uv=bm.loops.layers.uv.verify(); A=[-pi/2+turn_+(i/n-.5)*2*pi*arc for i in range(n+1)]; R=[[bm.verts.new((c[0]+r*math.cos(a),c[1]+r*math.sin(a),c[2]+z)) for a in A] for z in (0,h)]
    for i in range(n):
        f=bm.faces.new((R[0][i],R[0][i+1],R[1][i+1],R[1][i]))
        for l,(u,v) in zip(f.loops,((i/n,0),((i+1)/n,0),((i+1)/n,1),(i/n,1))): l[uv].uv=cell(slot,name,u,v)
    o=model.obj('picture',bm,slot,tint,60); o['soft']=1; return o
def pane(c,w,h,mat='Clear',tint=(1,1,1),axis='Y'):
    """one flat sheet of glass, no thickness: cheap, and there is no second face to sort"""
    bm=bmesh.new(); P=[(-w/2,0,-h/2),(w/2,0,-h/2),(w/2,0,h/2),(-w/2,0,h/2)] if axis=='Y' else [(0,-w/2,-h/2),(0,w/2,-h/2),(0,w/2,h/2),(0,-w/2,h/2)]
    bm.faces.new([bm.verts.new(p) for p in P]); project(bm); bmesh.ops.transform(bm,matrix=Matrix.Translation(c),verts=bm.verts); return model.obj('picture',bm,mat,tint,30)
def coil(a,b,r,wire,turns,sag=0.,mat='Rubber',tint=(1,1,1),n=6,per=10,lead=.012,ease=None,mid=None):
    """a coiled cord hanging from a to b; mid pulls the curve towards a point"""
    a,b=Vector(a),Vector(b); m=Vector(mid) if mid else (a+b)/2-Vector((0,0,sag)); N=turns*per; P=[]; C=lambda t: a*(1-t)**2+m*2*t*(1-t)+b*t*t; up=Vector((0,1,0))
    for i in range(N+1):
        t=i/N; d=(C(min(1,t+.004))-C(max(0,t-.004))).normalized(); x=(up-d*up.dot(d)).normalized(); y=d.cross(x); q=2*pi*i/per; k=min(1,t/lead,(1-t)/lead) if lead else 1; P.append(C(t)+(x*math.cos(q)+y*math.sin(q))*r*k)
    return tube(P,wire,mat,tint,n)
def done(name,rays=12):
    """join, bake where dirt gathers, turn to the game's front, write the glb and one line for table.py"""
    obs=[o for o in bpy.context.scene.objects if o.type=='MESH']; bad=[]
    for o in obs:
        me=o.data; use(o); bm=bmesh.new(); bm.from_mesh(me); open_=sum(1 for e in bm.edges if e.is_boundary)
        if not open_ and bm.calc_volume(signed=True)<0: bmesh.ops.reverse_faces(bm,faces=bm.faces); bm.to_mesh(me)
        if open_ and not o.name.startswith('picture'): bad.append('open:%s:%d'%(o.name,open_))
        bm.free(); bpy.ops.object.shade_smooth_by_angle(angle=math.radians(o['smooth']))
        if len(me.polygons)<4000 and 'soft' not in o: apply(o,'WEIGHTED_NORMAL',keep_sharp=True,weight=60)
        t=o['tint']; a=me.color_attributes.new('Color','FLOAT_COLOR','CORNER') if 'Color' not in me.color_attributes else me.color_attributes['Color']
        a.data.foreach_set('color',[x for _ in range(len(me.loops)) for x in (t[0],t[1],t[2],1)]); me.color_attributes.active_color=a
        if not me.uv_layers: bm=bmesh.new(); bm.from_mesh(me); project(bm); bm.to_mesh(me); bm.free()
        uv=me.uv_layers[0]; uv.name='UV'
        for p in me.polygons:
            tile,g=TILE.get(SLOTS[p.material_index],(1.5,0))
            if tile is None: continue
            for li in p.loop_indices: x,y=uv.data[li].uv; uv.data[li].uv=(y/tile,x/tile) if g=='v' else (x/tile,y/tile)
    bpy.ops.object.select_all(action='DESELECT')
    for o in obs: o.select_set(True)
    bpy.context.view_layer.objects.active=obs[0]
    if len(obs)>1: bpy.ops.object.join()
    o=bpy.context.view_layer.objects.active; me=o.data
    from mathutils.bvhtree import BVHTree
    bm=bmesh.new(); bm.from_mesh(me); tree=BVHTree.FromBMesh(bm); D=[Vector((math.cos(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),math.sin(i*2.399)*math.sqrt(1-((i+.5)/rays)**2),(i+.5)/rays)) for i in range(rays)]; occ=[]
    for v in bm.verts: q=v.normal.to_track_quat('Z','Y'); occ.append(sum(1 for d in D if tree.ray_cast(v.co+v.normal*.004,q@d,.3)[0])/rays)
    bm.free(); a=me.color_attributes['Color']
    for l in me.loops: a.data[l.index].color[3]=1-occ[l.vertex_index]
    o.name=me.name=name; use(o); used={p.material_index for p in me.polygons}
    for i in reversed(range(len(me.materials))):
        if i not in used: o.active_material_index=i; bpy.ops.object.material_slot_remove()
    lo=[min(v.co[i] for v in me.vertices) for i in range(3)]; hi=[max(v.co[i] for v in me.vertices) for i in range(3)]; me.transform(Matrix.Rotation(pi,4,'Z')); me.calc_loop_triangles(); use(o)
    bpy.ops.export_scene.gltf(filepath=f'{out}/{name}.glb',use_selection=True,export_format='GLB',export_vertex_color='ACTIVE',export_all_vertex_colors=False,export_image_format='NONE')
    open(f'{out}/{name}.txt','w').write('%s;%.1f;%.1f;%.1f\n'%(name,*[(hi[i]-lo[i])*100 for i in range(3)]))
    print('MODEL %s tris %d size %s from %s %s %s'%(name,len(me.loop_triangles),' '.join('%.1f'%((hi[i]-lo[i])*100) for i in range(3)),' '.join('%.1f'%(x*100) for x in lo),[m.name for m in me.materials],sorted(set(bad))),flush=True)
def run(ALL):
    for n,f in ALL.items():
        if only and n not in only: continue
        try: fresh(len(n)*31); f(); done(n)
        except Exception as e: print('MODEL FAILED',n,repr(e)); traceback.print_exc()
