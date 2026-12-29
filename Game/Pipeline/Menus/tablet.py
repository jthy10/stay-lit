# Renders the pause tablet: a rugged handheld with a folding solar panel, screen cut out.
# blender -b --factory-startup -P tablet.py -- <out.png> [scale] [samples]
# One unit is 100 pixels of a 1920x1260 picture; the screen lies in z=0. Keep Glass in step with
# GlassAt and GlassSize in Source/StayLit/UI/LitScreens.cpp.
import bpy,sys,math,random
from mathutils import Vector
A=sys.argv[sys.argv.index('--')+1:];OUT=A[0];SCALE=float(A[1]) if len(A)>1 else 1.5;SPP=int(A[2]) if len(A)>2 else 160
random.seed(7);S=bpy.context.scene
for o in list(bpy.data.objects):bpy.data.objects.remove(o)
X0,X1,Y0,Y1=-7.68,7.68,-4.06,4.58
def mat(name,base,rough,metal=0,wear=None,bump=.02,scale=9,emit=0,coat=0):
    m=bpy.data.materials.new(name);m.use_nodes=True;N=m.node_tree.nodes;L=m.node_tree.links;B=N['Principled BSDF']
    B.inputs['Metallic'].default_value=metal;B.inputs['Coat Weight'].default_value=coat
    if emit:B.inputs['Base Color'].default_value=(0,0,0,1);B.inputs['Emission Color'].default_value=(*base,1);B.inputs['Emission Strength'].default_value=emit;return m
    co=N.new('ShaderNodeTexCoord');n=N.new('ShaderNodeTexNoise');n.inputs['Scale'].default_value=scale*.35;n.inputs['Detail'].default_value=9;n.inputs['Roughness'].default_value=.65;L.new(co.outputs['Object'],n.inputs['Vector'])
    r=N.new('ShaderNodeMapRange');r.inputs['To Min'].default_value=max(.05,rough-.16);r.inputs['To Max'].default_value=min(1,rough+.16);L.new(n.outputs['Fac'],r.inputs['Value']);L.new(r.outputs[0],B.inputs['Roughness'])
    g=N.new('ShaderNodeTexNoise');g.inputs['Scale'].default_value=scale*9;g.inputs['Detail'].default_value=3;L.new(co.outputs['Object'],g.inputs['Vector']);b=N.new('ShaderNodeBump');b.inputs['Strength'].default_value=.35;b.inputs['Distance'].default_value=bump;L.new(g.outputs['Fac'],b.inputs['Height']);L.new(b.outputs[0],B.inputs['Normal'])
    dirt=N.new('ShaderNodeMix');dirt.data_type='RGBA';dirt.inputs[6].default_value=(*[c*.55 for c in base],1);dirt.inputs[7].default_value=(*[c*1.2 for c in base],1);L.new(n.outputs['Fac'],dirt.inputs[0]);col=dirt.outputs[2]
    if wear: # paint rubbed off the edges, broken up by noise
        ge=N.new('ShaderNodeNewGeometry');bv=N.new('ShaderNodeBevel');bv.samples=6;bv.inputs['Radius'].default_value=.10;d=N.new('ShaderNodeVectorMath');d.operation='DOT_PRODUCT';L.new(ge.outputs['Normal'],d.inputs[0]);L.new(bv.outputs[0],d.inputs[1])
        e=N.new('ShaderNodeMapRange');e.inputs['From Min'].default_value=.998;e.inputs['From Max'].default_value=.95;L.new(d.outputs['Value'],e.inputs['Value'])
        w=N.new('ShaderNodeTexNoise');w.inputs['Scale'].default_value=2.2;w.inputs['Detail'].default_value=10;w.inputs['Roughness'].default_value=.75;L.new(co.outputs['Object'],w.inputs['Vector']);wr=N.new('ShaderNodeMapRange');wr.inputs['From Min'].default_value=.51;wr.inputs['From Max'].default_value=.60;L.new(w.outputs['Fac'],wr.inputs['Value'])
        mu=N.new('ShaderNodeMath');mu.operation='MULTIPLY';L.new(e.outputs[0],mu.inputs[0]);L.new(wr.outputs[0],mu.inputs[1]);x=N.new('ShaderNodeMix');x.data_type='RGBA';L.new(mu.outputs[0],x.inputs[0]);L.new(col,x.inputs[6]);x.inputs[7].default_value=(*wear,1);col=x.outputs[2];L.new(mu.outputs[0],B.inputs['Metallic'])
        for turn,cut in ((.6,.72),(-.95,.73),(1.35,.735)): # scratches: stretched noise, only its peaks
            mp=N.new('ShaderNodeMapping');mr=N.new('ShaderNodeMapping');mr.inputs['Rotation'].default_value=(0,0,turn);L.new(co.outputs['Object'],mr.inputs['Vector']);mp.inputs['Scale'].default_value=(.45,22,1);L.new(mr.outputs[0],mp.inputs['Vector']);q=N.new('ShaderNodeTexNoise');q.inputs['Scale'].default_value=1.6;q.inputs['Detail'].default_value=2;L.new(mp.outputs[0],q.inputs['Vector'])
            qr=N.new('ShaderNodeMapRange');qr.inputs['From Min'].default_value=cut;qr.inputs['From Max'].default_value=cut+.03;qr.inputs['To Max'].default_value=.55;L.new(q.outputs['Fac'],qr.inputs['Value']);y=N.new('ShaderNodeMix');y.data_type='RGBA';L.new(qr.outputs[0],y.inputs[0]);L.new(col,y.inputs[6]);y.inputs[7].default_value=(*[c*.45 for c in wear],1);col=y.outputs[2]
    L.new(col,B.inputs['Base Color']);return m
Shell=mat('shell',(.040,.047,.043),.48,0,(.50,.49,.46));Rubber=mat('rubber',(.010,.0105,.011),.72,bump=.03,scale=16);Steel=mat('steel',(.42,.42,.41),.34,1);Dark=mat('dark',(.006,.006,.007),.3,coat=.4)
Panel=mat('panel',(.06,.065,.07),.4,1,(.6,.6,.58));Silver=mat('silver',(.62,.65,.68),.28,1);Cable=mat('cable',(.012,.012,.013),.5);Orange=mat('orange',(.62,.17,.02),.5,0,(.4,.38,.35));Neon=mat('neon',(.0,.62,.36),.4,emit=1.5);Ink=mat('ink',(.012,.012,.012),.55);Tape=mat('tape',(.055,.055,.052),.62,bump=.05,scale=5);Yellow=mat('yellow',(.55,.34,.02),.55,0,(.3,.28,.24));Red=mat('red',(.9,.02,.01),.4,emit=1.5);Amber=mat('amber',(1,.22,.01),.4,emit=2.5);White=mat('white',(.55,.54,.50),.6)
def cell():
    m=bpy.data.materials.new('cell');m.use_nodes=True;N=m.node_tree.nodes;L=m.node_tree.links;B=N['Principled BSDF'];co=N.new('ShaderNodeTexCoord');v=N.new('ShaderNodeTexVoronoi');v.inputs['Scale'].default_value=5;L.new(co.outputs['Object'],v.inputs['Vector']);r=N.new('ShaderNodeValToRGB');r.color_ramp.elements[0].color=(.004,.010,.045,1);r.color_ramp.elements[1].color=(.010,.040,.15,1);L.new(v.outputs['Color'],r.inputs['Fac']);L.new(r.outputs[0],B.inputs['Base Color']);B.inputs['Roughness'].default_value=.24;B.inputs['Metallic'].default_value=.35;B.inputs['Coat Weight'].default_value=1;B.inputs['Coat Roughness'].default_value=.06;return m
Cell=cell()
def put(o,m,bevel=.05,seg=4,parent=None):
    o.data.materials.append(m)
    if bevel:b=o.modifiers.new('b','BEVEL');b.width=bevel;b.segments=seg;b.limit_method='ANGLE';b.harden_normals=True
    for p in o.data.polygons:p.use_smooth=True
    if parent:o.parent=parent
    return o
def box(c,s,m,bevel=.05,rot=(0,0,0),parent=None,seg=4):
    bpy.ops.mesh.primitive_cube_add(size=1,location=c,rotation=rot);o=bpy.context.object;o.scale=s;bpy.ops.object.transform_apply(location=False,rotation=False,scale=True);return put(o,m,bevel,seg,parent)
def cyl(c,r,h,m,rot=(0,0,0),n=40,bevel=.02,parent=None):
    bpy.ops.mesh.primitive_cylinder_add(radius=r,depth=h,location=c,rotation=rot,vertices=n);return put(bpy.context.object,m,bevel,3,parent)
def ring(x0,x1,y0,y1,rad,hx0,hx1,hy0,hy1,hrad,z0,z1,m,bevel): # a rounded plate with a rounded window
    cu=bpy.data.curves.new('r','CURVE');cu.dimensions='2D';cu.fill_mode='BOTH';cu.extrude=(z1-z0)/2;cu.bevel_depth=bevel;cu.bevel_resolution=4
    def loop(a,b,c,d,r):
        P=[]
        for cx,cy,s in ((b-r,d-r,0),(a+r,d-r,90),(a+r,c+r,180),(b-r,c+r,270)):
            for k in range(13):t=math.radians(s+k*7.5);P.append((cx+r*math.cos(t),cy+r*math.sin(t)))
        sp=cu.splines.new('POLY');sp.points.add(len(P)-1);sp.use_cyclic_u=True
        for q,p in zip(sp.points,P):q.co=(*p,0,1)
    loop(x0+bevel,x1-bevel,y0+bevel,y1-bevel,rad);loop(hx0-bevel,hx1+bevel,hy0-bevel,hy1+bevel,hrad)
    o=bpy.data.objects.new('ring',cu);S.collection.objects.link(o);o.location.z=(z0+z1)/2;cu.materials.append(m);return o
def screw(x,y,z,r=.105):
    cyl((x,y,z),r*1.35,.05,Dark);cyl((x,y,z+.03),r,.07,Steel,bevel=.025)
    a=random.random()*3
    for k in range(3):box((x,y,z+.062),(r*1.25,r*.26,.02),Dark,0,(0,0,a+k*math.pi/3))
# --- the case
BX0,BX1,BY0,BY1=-8.62,8.62,-4.86,5.16
ring(BX0,BX1,BY0,BY1,.62,X0-.13,X1+.13,Y0-.13,Y1+.13,.10,-1.0,.17,Shell,.085)
ring(X0-.17,X1+.17,Y0-.17,Y1+.17,.12,X0,X1,Y0,Y1,.02,-.3,.075,Dark,.03) # gasket
ring(BX0+.24,BX1-.24,BY0+.24,BY1-.24,.45,X0-.36,X1+.36,Y0-.27,Y1+.27,.2,.1,.205,Shell,.03)
for sx in (-1,1): # rubber corners and grips
    for y,h in ((BY1-.62,1.75),(BY0+.62,1.75)):
        o=box((sx*8.47,y,-.36),(.62,h,1.36),Rubber,.17,seg=6)
        for k in range(5):box((sx*8.52,y-.5+k*.25,.335),(.40,.085,.05),Rubber,.02)
        box((sx*7.98,(BY1-.1 if y>0 else BY0+.1),-.36),(1.55,.5,1.36),Rubber,.17,seg=6)
        screw(sx*8.0,(BY1-.66 if y>0 else BY0+.72),.21)
    for k in range(17):box((sx*8.60,-2.35+k*.30,-.05),(.15,.17,.62),Rubber,.05)
    box((sx*8.18,.25,.245),(.14,5.1,.035),Dark,.012)
for k in range(3):cyl((8.18,1.1-k*.62,.23),.165,.1,Rubber,bevel=.05);
cyl((8.18,1.1,.29),.05,.02,Amber,bevel=0)
box((8.18,-1.45,.24),(.24,.9,.12),Orange,.06)
for k in range(9):box((-8.18,.95-k*.17,.265),(.2,.055,.03),Dark,.01) # speaker
cyl((-8.18,1.75,.22),.13,.06,Dark,bevel=.03);cyl((-8.18,1.75,.25),.075,.03,Steel,bevel=.01)
for x in (-5.6,-1.9,1.9,5.6):screw(x,4.88,.24,.075)
def words(t,x,y,z,size,m,parent=None,align='CENTER'):
    bpy.ops.object.text_add(location=(x,y,z));o=bpy.context.object;o.data.body=t;o.data.size=size;o.data.align_x=align;o.data.align_y='CENTER';o.data.extrude=.002;o.data.materials.append(m);o.parent=parent;return o
words('FIELD UNIT 07',-3.75,4.87,.268,.17,White);words('RUGGED  /  12 V',3.75,4.87,.268,.13,White)
# --- worn-in details: light pipes, battery lights, label, bar code, tape over a crack
for sx in (-1,1):
    for a,b in ((-2.2,.9),(2.55,.35)):box((sx*7.915,a+b/2+.2,.262),(.05,b,.03),Neon,.01)
for k in range(3):box((-8.36,2.55-k*.17,.265),(.09,.09,.04),[Neon,Amber,Red][k],.015)
box((-8.27,2.95,.245),(.62,.30,.03),Panel,.015);words('SOL-7',-8.27,2.95,.264,.15,White)
box((8.27,2.62,.262),(.62,.62,.02),Yellow,.01)
for k in range(4):
    x=8.27-.31+.62*(k+.1)/4;me=bpy.data.meshes.new('h');me.from_pydata([(x,2.33,.276),(x+.085,2.33,.276),(min(x+.225,8.57),2.91,.276),(min(x+.14,8.57),2.91,.276)],[],[(0,1,2,3)]);o=bpy.data.objects.new('h',me);S.collection.objects.link(o);me.materials.append(Ink)
for k in range(14):box((8.045+k*.034,-2.55,.262),(random.choice((.01,.017,.024)),.24,.006),White,0)
words('J7-0419',8.27,-2.78,.262,.10,White)
for y,h,t in ((-2.92,.66,.02),(-2.52,.60,-.025)):box((-8.31,y,-.02-.012*(y<-2.7)),(1.06,h,.60),Tape,.03,(0,0,t)) # clear of the long slot
for x in (-.55,0,.55):box((x,4.88,.21),(.34,.13,.05),Dark,.04)
cyl((0,4.88,.235),.05,.03,Steel,bevel=.01)
# --- the solar panel, folded out on a hinge and leaning back
E=bpy.data.objects.new('hinge',None);S.collection.objects.link(E);E.location=(0,5.26,-.12);E.rotation_euler=(math.radians(-56),0,0)
def P(*a,**k):return box(*a,parent=E,**k)
W,H=12.9,1.62
P((0,H/2+.12,-.07),(W+.42,H+.30,.15),Panel,bevel=.05);P((0,H/2+.12,.0),(W+.1,H+.02,.06),Dark,bevel=.02)
nx,ny=15,2;cw,ch=W/nx,H/ny
for i in range(nx):
    for j in range(ny):
        x=-W/2+(i+.5)*cw;y=.12+(j+.5)*ch;s=min(cw,ch)
        # clipped corners, like real monocrystalline cells
        a,b,c=cw/2-.022,ch/2-.022,.13;v=[(-a+c,-b),(a-c,-b),(a,-b+c),(a,b-c),(a-c,b),(-a+c,b),(-a,b-c),(-a,-b+c)]
        me=bpy.data.meshes.new('c');me.from_pydata([(x+p,y+q,.042+random.uniform(-.002,.002)) for p,q in v],[],[range(8)]);o=bpy.data.objects.new('c',me);S.collection.objects.link(o);o.parent=E;me.materials.append(Cell)
        for k in (-1,0,1):P((x+k*cw*.27,y,.048),(.016,ch-.05,.006),Silver,bevel=0)
        for k in range(9):P((x,y-b+.03+k*(2*b-.06)/8,.046),(2*a-.03,.0045,.003),Silver,bevel=0)
P((0,H+.31,.0),(W+.30,.055,.09),Neon,bevel=.02)
for sx in (-1,1):
    P((sx*(W/2+.13),H/2+.12,.02),(.045,H-.1,.07),Neon,bevel=.015)
    for y in (.3,H+.0):o=cyl((sx*(W/2+.30),y,.02),.10,.12,Steel,parent=E)
    P((sx*(W/2+.42),H*.5,-.03),(.30,.8,.24),Orange,bevel=.05)
for x in (-4.3,0,4.3): # fold lines
    P((x,H/2+.12,.055),(.06,H+.24,.03),Panel,bevel=.01)
for x in (-5.2,-1.75,1.75,5.2): # knuckles
    cyl((x,5.24,-.02),.17,1.25,Steel,(0,math.pi/2,0));
    for k in (-1,0,1):cyl((x+k*.42,5.24,-.02),.195,.20,Shell,(0,math.pi/2,0))
def cable(pts,r,m):
    cu=bpy.data.curves.new('w','CURVE');cu.dimensions='3D';cu.bevel_depth=r;cu.bevel_resolution=6;sp=cu.splines.new('NURBS');sp.points.add(len(pts)-1);sp.use_endpoint_u=True;sp.order_u=4
    for q,p in zip(sp.points,pts):q.co=(*p,1)
    o=bpy.data.objects.new('w',cu);S.collection.objects.link(o);cu.materials.append(m)
for s in (-1,1):
    for k in range(3):cable([(s*(6.55+k*.13),5.55,.0),(s*(7.0+k*.12),5.85+k*.10,.35),(s*(7.55+k*.1),5.75+k*.08,.4),(s*(7.62+k*.14),5.3,.25),(s*(7.6+k*.14),4.98,.12)],.045,[Cable,Orange,Cable][k])
    box((s*7.74,5.10,.10),(.62,.28,.26),Dark,.05)
cyl((-7.2,5.55,-.4),.085,1.1,Rubber,(math.radians(90),0,0));cyl((-7.2,6.02,-.4),.05,.4,Steel,(math.radians(90),0,0)) # antenna
# --- the screen itself shows nothing: the game draws there
h=bpy.data.materials.new('hole');h.use_nodes=True;h.node_tree.nodes.clear();a=h.node_tree.nodes.new('ShaderNodeHoldout');b=h.node_tree.nodes.new('ShaderNodeOutputMaterial');h.node_tree.links.new(a.outputs[0],b.inputs[0])
bpy.ops.mesh.primitive_plane_add(size=1,location=(0,(Y0+Y1)/2,0));o=bpy.context.object;o.scale=(X1-X0+.02,Y1-Y0+.02,1);o.data.materials.append(h)
# --- light: cold sky from above, a warm fire low on the right, the glow of the screen
def area(at,to,size,power,color,sy=None):
    d=bpy.data.lights.new('a','AREA');d.energy=power;d.color=color;d.size=size
    if sy:d.shape='RECTANGLE';d.size_y=sy
    o=bpy.data.objects.new('a',d);S.collection.objects.link(o);o.location=at;o.rotation_euler=(Vector(to)-Vector(at)).to_track_quat('-Z','Y').to_euler()
area((-5,15,15),(0,2,0),16,4200,(.62,.78,1),5);area((17,-7,10),(6,0,0),6,2000,(1,.52,.24));area((-17,1,9),(-7,0,0),4,1100,(.45,.68,1));area((0,9,24),(0,5,0),22,1500,(.8,.9,1),2)
w=bpy.data.worlds.new('w');S.world=w;w.use_nodes=True;w.node_tree.nodes['Background'].inputs[0].default_value=(.10,.14,.20,1);w.node_tree.nodes['Background'].inputs[1].default_value=.35
c=bpy.data.cameras.new('c');o=bpy.data.objects.new('c',c);S.collection.objects.link(o);o.location=(0,0,46);c.sensor_width=36;c.lens=36*46/19.2;c.clip_end=200;S.camera=o
S.render.engine='CYCLES';S.cycles.device='CPU';S.cycles.samples=SPP;S.cycles.use_denoising=True;S.render.threads_mode='FIXED';S.render.threads=8;S.render.film_transparent=True;S.view_settings.view_transform='AgX';S.view_settings.look='AgX - Medium High Contrast'
S.render.resolution_x=1920;S.render.resolution_y=1260;S.render.resolution_percentage=int(SCALE*100);S.render.image_settings.file_format='PNG';S.render.image_settings.color_mode='RGBA';S.render.filepath=OUT
bpy.ops.render.render(write_still=True)
