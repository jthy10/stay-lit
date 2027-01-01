"""What is left of a red barrel, its lid, and the pieces that fly when something breaks. Shapes for BlastFX.inl.
    blender -b --factory-startup -P bits.py -- <raw folder with Barrel_01> <output folder> [preview.png]
drum_burst and drum_lid are cut out of the barrel the game already has (Poly Haven, CC0) and keep its paint; the own_bit_ ones are made here,
with their colour in the corners. Pipeline/Break/import.py brings them in."""
import bpy, bmesh, math, os, random, sys
from mathutils import Matrix, Vector, noise
A = sys.argv[sys.argv.index("--") + 1:]; RAW, OUT = A[0], A[1]; SHOW = A[2] if len(A) > 2 else None; os.makedirs(OUT, exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
def save(o, name):
    o.name = o.data.name = name; bpy.ops.object.select_all(action="DESELECT"); o.select_set(True); bpy.context.view_layer.objects.active = o
    bpy.ops.export_scene.gltf(filepath=os.path.join(OUT, name + ".glb"), use_selection=True, export_format="GLB", export_image_format="NONE", export_apply=True, export_vertex_color="ACTIVE", export_all_vertex_colors=False)
    print("BIT", name, "faces", len(o.data.polygons), "size cm %.1f %.1f %.1f" % tuple(v * 100 for v in o.dimensions), flush=True)
def deform(o, f):
    for v in o.data.vertices: v.co = f(v.co.copy())
    o.data.update()
# ---- the drum
bpy.ops.import_scene.gltf(filepath=os.path.join(RAW, "Barrel_01", "Barrel_01.gltf")); o = [k for k in bpy.context.scene.objects if k.type == "MESH"][0]
o.data = o.data.copy(); o.data.transform(o.matrix_world); o.parent = None; o.matrix_world = Matrix.Identity(4); lo = [min(v.co[i] for v in o.data.vertices) for i in range(3)]; hi = [max(v.co[i] for v in o.data.vertices) for i in range(3)]
o.data.transform(Matrix.Translation((-(lo[0] + hi[0]) / 2, -(lo[1] + hi[1]) / 2, -lo[2]))); R, H = (hi[0] - lo[0]) / 2, hi[2] - lo[2]; print("BARREL", R, H, len(o.data.polygons))
bm = bmesh.new(); bm.from_mesh(o.data); bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0002)
top = {f for f in bm.faces if f.calc_center_median().z > H - .05 and all(math.hypot(v.co.x, v.co.y) < R * .965 for v in f.verts)}
other = bm.copy(); keep = {f.index for f in top}; other.faces.ensure_lookup_table()
bmesh.ops.delete(other, geom=[f for f in other.faces if f.index not in keep], context="FACES"); bmesh.ops.delete(bm, geom=list(top), context="FACES")
# the shell, finer, slit down one side
bmesh.ops.subdivide_edges(bm, edges=[e for e in bm.edges if e.calc_length() > .05], cuts=2, use_grid_fill=True)
cut = bmesh.ops.bisect_plane(bm, geom=list(bm.verts) + list(bm.edges) + list(bm.faces), plane_co=(0, 0, 0), plane_no=(0, 1, 0), dist=.0001)
slit = [e for e in cut["geom_cut"] if isinstance(e, bmesh.types.BMEdge) and all(v.co.x > R * .5 and v.co.z > .10 for v in e.verts)]
bmesh.ops.split_edges(bm, edges=slit); bm.faces.ensure_lookup_table(); seam = {}
for f in bm.faces:
    c = f.calc_center_median()
    for v in f.verts:
        if abs(v.co.y) < .0005 and v.co.x > R * .5: seam[v] = 1 if c.y > 0 else -1
random.seed(4)
for v in bm.verts:
    p = v.co; z = p.z / H; turn = math.atan2(p.y, p.x); side = seam.get(v, 1 if turn > 0 else -1); far = abs(turn) / math.pi; r = math.hypot(p.x, p.y)
    if r < R * .55: v.co.z += -.012 * (1 - r / R); continue
    open_ = max(0, 1 - far * 1.55) ** 1.5 * max(0, (z - .10) / .9) ** 1.25; flare = max(0, z - .62) / .38
    turn2 = turn + side * open_ * .78; out = r * (1 + .62 * open_ + .10 * flare * (.6 + .5 * math.sin(turn * 5 + 1))) + .02 * noise.noise(Vector((p.x * 5, p.y * 5, p.z * 4))) + .035 * z * math.sin(turn * 3 + 2) * (1 - far * .4)
    drop = open_ * .16 * z + flare * .035 * (1 + math.sin(turn * 7)) + .03 * open_ * noise.noise(Vector((turn * 6, z * 5, 3))); v.co = Vector((math.cos(turn2) * out, math.sin(turn2) * out, p.z * (1 - .02 * z) - drop))
me = bpy.data.meshes.new("drum_burst"); bm.to_mesh(me); burst = bpy.data.objects.new("drum_burst", me); bpy.context.scene.collection.objects.link(burst)
for m in o.data.materials: me.materials.append(m)
s = burst.modifiers.new("wall", "SOLIDIFY"); s.thickness = .005; s.offset = -1; s.use_rim = True
# the lid, bent like a leaf
me2 = bpy.data.meshes.new("drum_lid"); bmesh.ops.subdivide_edges(other, edges=[e for e in other.edges if e.calc_length() > .06], cuts=2, use_grid_fill=True); other.to_mesh(me2); lid = bpy.data.objects.new("drum_lid", me2); bpy.context.scene.collection.objects.link(lid)
for m in o.data.materials: me2.materials.append(m)
mid = sum(v.co.z for v in me2.vertices) / max(1, len(me2.vertices))
deform(lid, lambda p: Vector((p.x * .97, p.y, p.z - mid + .55 * p.x * p.x - .28 * p.y * p.x + .018 * noise.noise(p * 9))))
s = lid.modifiers.new("wall", "SOLIDIFY"); s.thickness = .006; s.offset = 0; bpy.data.objects.remove(o)
bpy.context.view_layer.update(); save(burst, "drum_burst"); save(lid, "drum_lid")
# ---- small pieces, about a unit of 10 cm across so that they can be scaled
def piece(name, make, tint, slot, wild=.05):
    me = bpy.data.meshes.new(name); b = bmesh.new(); make(b); bmesh.ops.recalc_face_normals(b, faces=b.faces); lay = b.loops.layers.color.new("Color")
    for f in b.faces:
        t = tint(f)
        for l in f.loops: k = 1 + random.uniform(-wild, wild); l[lay] = (*[max(0, min(1, c * k)) for c in t], 1)
    b.to_mesh(me); q = bpy.data.objects.new(name, me); bpy.context.scene.collection.objects.link(q); me.uv_layers.new(name="UV"); me.materials.append(bpy.data.materials.get(slot) or bpy.data.materials.new(slot)); return q
def slab(outline, thick, rough=0, layers=1):
    def make(b):
        rings = []
        for k in range(layers + 1): rings.append([b.verts.new((x * (1 - .10 * k / layers + random.uniform(-rough, rough)), y * (1 - .10 * k / layers + random.uniform(-rough, rough)), thick * (.5 - k / layers))) for x, y in outline])
        b.faces.new(rings[0]); b.faces.new(rings[-1][::-1])
        for a, c in zip(rings, rings[1:]):
            for i in range(len(outline)): j = (i + 1) % len(outline); b.faces.new((a[i], c[i], c[j], a[j]))
    return make
def ragged(n, r, wild, flat=1.0): return [(math.cos(2 * math.pi * i / n) * r * random.uniform(1 - wild, 1 + wild), math.sin(2 * math.pi * i / n) * r * flat * random.uniform(1 - wild, 1 + wild)) for i in range(n)]
random.seed(11); paint, core = (.80, .77, .70), (.62, .58, .50) # one face of a flake still has its paint
save(piece("own_bit_plaster", slab(ragged(9, .05, .32, .8), .016, .004, 2), lambda f: paint if f.normal.z > .9 else core, "Rubber"), "own_bit_plaster")
save(piece("own_bit_metal", slab(ragged(7, .05, .45, .55), .004, .003), lambda f: (.10, .07, .06), "Dark", .2), "own_bit_metal")
save(piece("own_bit_wood", slab([(-.06, -.006), (-.03, -.009), (.02, -.008), (.066, -.001), (.05, .003), (.015, .009), (-.02, .007), (-.052, .008)], .010, .0015), lambda f: (.62, .44, .27), "Rubber", .16), "own_bit_wood")
save(piece("own_bit_glass", slab([(-.045, -.03), (.03, -.045), (.055, .012), (-.012, .05)], .004), lambda f: (.52, .60, .58), "Glass"), "own_bit_glass")
def bowl(b): # a shard of something round
    g = [[b.verts.new((.075 * math.sin(u) * math.cos(w) , .075 * math.sin(w), .075 * math.cos(u) * math.cos(w) - .068 + k)) for w in (-.62, -.2, .25, .5)] for k in (0, -.006) for u in (-.7, -.25, .2, .58)]; n = 4
    for s_ in (0, 1):
        for i in range(3):
            for j in range(3): q = (g[s_ * n + i][j], g[s_ * n + i + 1][j], g[s_ * n + i + 1][j + 1], g[s_ * n + i][j + 1]); b.faces.new(q if s_ else q[::-1])
    ring = [(i, 0) for i in range(4)] + [(3, j) for j in range(1, 4)] + [(i, 3) for i in (2, 1, 0)] + [(0, j) for j in (2, 1)]
    for a, c in zip(ring, ring[1:] + ring[:1]): b.faces.new((g[a[0]][a[1]], g[c[0]][c[1]], g[n + c[0]][c[1]], g[n + a[0]][a[1]]))
save(piece("own_bit_china", bowl, lambda f: (.82, .80, .75), "Rubber", .03), "own_bit_china")
def down(b): # a small curled feather
    n = 7; row = []
    for i in range(n): t = i / (n - 1); w = .014 * math.sin(math.pi * min(1, t * 1.05 + .02)) ** .7 + .001; z = .022 * (t - .5) ** 2 * 4; row.append([b.verts.new((-.05 + .1 * t, s_ * w, z + (.006 if s_ else 0))) for s_ in (-1, 0, 1)])
    for a, c in zip(row, row[1:]):
        for j in range(2): b.faces.new((a[j], c[j], c[j + 1], a[j + 1])); 
def down2(b):
    down(b); g = bmesh.ops.duplicate(b, geom=list(b.faces))["geom"]; bmesh.ops.reverse_faces(b, faces=[f for f in g if isinstance(f, bmesh.types.BMFace)])
    for v in [v for v in g if isinstance(v, bmesh.types.BMVert)]: v.co.z -= .0012
save(piece("own_bit_down", down2, lambda f: (.86, .84, .80), "Rubber", .03), "own_bit_down")
if SHOW:
    x = -1.1
    for q in [k for k in bpy.context.scene.objects if k.type == "MESH"]:
        big = q.name.startswith("drum"); q.scale = (1, 1, 1) if big else (4, 4, 4); q.location = (x, 0, 0 if q.name == "drum_burst" else .3); q.rotation_euler = (0, 0, -1.2) if q.name == "drum_burst" else (.9, 0, .4); x += .75 if big else .42
    S = bpy.context.scene; c = bpy.data.cameras.new("c"); co = bpy.data.objects.new("c", c); S.collection.objects.link(co); co.location = (.25, -3.6, 1.5); co.rotation_euler = (1.22, 0, 0); c.lens = 38; S.camera = co
    l = bpy.data.lights.new("l", "AREA"); l.energy = 160; l.size = 2; lo_ = bpy.data.objects.new("l", l); lo_.location = (-2, -3, 3); lo_.rotation_euler = (.8, 0, -.6); S.collection.objects.link(lo_)
    w = bpy.data.worlds.new("w"); S.world = w; w.use_nodes = True; w.node_tree.nodes["Background"].inputs[0].default_value = (.3, .32, .36, 1)
    S.render.engine = "CYCLES"; S.cycles.samples = 24; S.cycles.device = "CPU"; S.render.resolution_x, S.render.resolution_y = 1500, 640; S.render.filepath = SHOW; bpy.ops.render.render(write_still=True)
