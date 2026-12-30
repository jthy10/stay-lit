"""Builds the first-person sets (arms + gun + every animation) and the guns other people carry.

    blender -b --factory-startup -P viewmodels.py -- SOURCE_FOLDER OUTPUT_FOLDER [slots] [probe]

SOURCE_FOLDER holds the .glb files named in SETS (all CC BY 4.0, see CREDITS.txt). Everything is brought
into one space: X along the barrel, Y left, Z up, centimetres, with the trigger at the origin, and
sampled at 60 frames a second. arsenal.py imports the result into Unreal.
"""
import bpy, sys, os, math, json
sys.path.insert(0, os.path.join(os.environ.get('STAYLIT_GUNS') or os.path.dirname(os.path.abspath(__file__))))
from mathutils import Matrix, Vector, Quaternion
argv = sys.argv[sys.argv.index('--') + 1:]; SRC, OUT = argv[:2]
ONLY = argv[2].split(',') if len(argv) > 2 else None; PROBE = 'probe' in argv
FOREARM = 26.0  # elbow to wrist; the arms are the same model in every set, so this gives one scale
SETS = {
    '5': dict(rig='62977bb4c53047a185b9f3a0cdf56b87', trigger='trigger'),
    '3': dict(rig='226237e0f49c4f69a9fc5a78df6a236c', trigger='trigger', gun='7c8a8f89d3464573bea6bf06082677a1'),
    '2': dict(rig='b7c78c533ced40cd986c44594b778ed6', trigger='trigger'),
    '4': dict(rig='b7c78c533ced40cd986c44594b778ed6', trigger='trigger', gun='66918bdb17634334a024eed11f3bd5fd'),
    '21': dict(rig='b7c78c533ced40cd986c44594b778ed6', trigger='trigger'),  # the other starting pistols, see sidearms.py
    '22': dict(rig='b7c78c533ced40cd986c44594b778ed6', trigger='trigger'),
    '23': dict(rig='b7c78c533ced40cd986c44594b778ed6', trigger='trigger'),
    '0': dict(rig='f3140db917cc43389c14b5b2536c1dc8', trigger='knife'),
}
TURN = Matrix.Rotation(math.radians(90), 4, 'Z')  # the sources point along -Y

def load(name):
    before = set(bpy.data.objects); acts = set(bpy.data.actions)
    bpy.ops.import_scene.gltf(filepath=os.path.join(SRC, name + '.glb'))
    new = [o for o in bpy.data.objects if o not in before]
    for o in [o for o in new if 'Icosphere' in o.name]: bpy.data.objects.remove(o); new.remove(o)
    return new, next((a for a in bpy.data.actions if a not in acts), None)
def box(o, m=None):
    m = m or o.matrix_world; P = [m @ v.co for v in o.data.vertices]
    return Vector([min(p[k] for p in P) for k in range(3)]), Vector([max(p[k] for p in P) for k in range(3)])
def show(o, m): lo, hi = box(o, m); return ' '.join('%.1f' % x for x in (*lo, *hi))

if PROBE:
    for slot, S in SETS.items():
        if ONLY and slot not in ONLY: continue
        bpy.ops.wm.read_factory_settings(use_empty=True); new, act = load(S['rig']); bpy.context.scene.frame_set(0)
        arm = next(o for o in new if o.type == 'ARMATURE'); B = {b.name.rsplit('_', 1)[0]: b for b in arm.pose.bones}
        at = lambda n: arm.matrix_world @ B[n].matrix.translation
        k = FOREARM / (at('R_elbow') - at('R_wrist')).length; tr = next(o for o in new if o.type == 'MESH' and o.name.startswith(S['trigger'])); lo, hi = box(tr); o0 = (lo + hi) / 2
        T = Matrix.Scale(k, 4) @ TURN @ Matrix.Translation(-o0); print('PROBE', slot, 'scale %.3f' % k)
        for o in new:
            if o.type == 'MESH' and not o.name.startswith('Object_'): print('  part', o.name, show(o, T @ o.matrix_world))
        for n in ('L_wrist', 'L_middle1', 'L_middle3', 'L_thumb3', 'R_wrist', 'R_middle1', 'R_middle3', 'R_point3', 'R_elbow', 'L_elbow', 'R_arm', 'L_arm'): print('  bone', n, ['%.1f' % x for x in T @ at(n)])
        if 'gun' in S:
            gun, _ = load(S['gun'])
            for o in gun:
                if o.type == 'MESH': print('  gun', o.name, show(o, Matrix()), )
    sys.exit()

RATE = 60
def tidy(n): return n.split('_Lowpoly')[0].rsplit('_', 1)[0] if '_Lowpoly' not in n else n.split('_Lowpoly')[0]
def fresh_materials(objs):
    out = []
    for o in objs:
        for m in o.data.materials:
            if m and m not in out: out.append(m)
    return out

def trig(o, T): lo, hi = box(o, T @ o.matrix_world); return (lo + hi) / 2

def place(slot, new, T):
    """Swaps the gun of a set. Returns [(object, matrix into the common space, bone it follows)] and the bones whose own mesh is dropped."""
    S = SETS[slot]
    if slot == '3':
        gun, _ = load(S['gun']); k = .177
        # native: barrel along +X. The blade of the trigger sits at 104, 0, 5; ours is the origin.
        G = Matrix.Scale(k, 4) @ Matrix.Translation((-SHOT[0], 0, -SHOT[1]))
        pump = ('onderbarrel',)
        return [(o, G, 'pump' if o.name.startswith(pump) else 'base') for o in gun if o.type == 'MESH'], {'base', 'pump', 'lid', 'trigger'}
    if slot == '4':
        gun, _ = load(S['gun']); k = 23.
        G = Matrix.Rotation(math.radians(RAY[2]), 4, 'Y') @ Matrix.Scale(k, 4) @ Matrix.Rotation(math.pi, 4, 'Z') @ Matrix.Translation((-RAY[0], 0, -RAY[1]))
        out = []
        for o in gun:
            if o.type != 'MESH' or o.name.split('.')[-1] in ('006', '008', '011'): continue # the wrist cord and the rear aerial would end up in your face
            if o.name.endswith('.010'):  # a lower top fin, so you can aim over it
                o['fin'] = 1
            if len(o.data.polygons) > 7000:
                m = o.modifiers.new('d', 'DECIMATE'); m.ratio = .42; bpy.context.view_layer.objects.active = o; bpy.ops.object.modifier_apply(modifier=m.name)
            m = o.matrix_world
            if 'fin' in o: m = Matrix.Translation((0, 0, .40)) @ Matrix.Diagonal((1, 1, .5, 1)) @ Matrix.Translation((0, 0, -.40)) @ m
            out.append((o, G @ m, 'base'))
        return out, {'base', 'slide', 'slidecatch', 'clip', 'bullet', 'bullet2', 'trigger', 'hammer'}
    if slot == '2':
        gun, _ = load('cz'); out = []
        for o in gun:
            if o.type != 'MESH': continue
            # the scan lies on its side in its own units; the same mapping weapon.py uses
            G = Matrix(((-90, 0, 0, 5.6 + CZ[0]), (0, -90, 0, .09), (0, 0, 90, .65 + CZ[1]), (0, 0, 0, 1)))
            out.append((o, G @ o.matrix_world, 'slide' if 'material1' in o.name else 'base'))
        return out, {'base', 'slide', 'slidecatch', 'trigger', 'hammer', 'bullet', 'bullet2'}
    if slot in ('21', '22', '23'): import sidearms; return sidearms.fit(slot, load)
    if slot == '0':  # the game builds the pickaxe itself and hangs it on the knife bone; this stand-in is for stills only
        kn = next(o for o in new if o.name.startswith('knife_')); P = [T @ kn.matrix_world @ v.co for v in kn.data.vertices]; hand = arm_at('R_middle1') * .5 + arm_at('R_middle3') * .5
        a = max(P, key=lambda p: (p - hand).length); b = max(P, key=lambda p: (p - a).length); up = (a - b).normalized()
        print('KNIFE tip', a, 'butt', b, 'hand', hand)
        if not STAND: return [], {'knife'}
        bpy.ops.mesh.primitive_cylinder_add(radius=2.1, depth=67, location=(0, 0, 3.5)); h = bpy.context.object; h.data.materials.append(bpy.data.materials.new('wood'))
        vs, fs = [], []
        for j in range(37):
            u = j / 18 - 1; E = abs(u); hi = 3.6 * (1 - E ** 1.6 * (.94 if u < 0 else .8)); wd = 3 * (1 - .92 * E ** 1.8) if u < 0 else 3 * (1 - .45 * E) + 2.2 * E ** 4
            for y, z in ((-wd, -hi), (wd, -hi), (wd, hi), (-wd, hi)): vs.append((u * 31, y, 34.5 - 7.5 * u * u + z))
            if j: fs += [(4 * j - 4 + q, 4 * j - 4 + (q + 1) % 4, 4 * j + (q + 1) % 4, 4 * j + q) for q in range(4)]
        d = bpy.data.meshes.new('head'); d.from_pydata(vs, [], fs); e = bpy.data.objects.new('head', d); bpy.context.collection.objects.link(e); d.uv_layers.new(); d.materials.append(bpy.data.materials.new('steel'))
        return [(o, pick(hand, up), 'knife') for o in (h, e)], {'knife'}
    return [], {'bullet'} if slot == '5' else set()
SHOT = (105., 9.); RAY = (.015, .08, 0.); CZ = (-7.1, 0.)
STAND = False
FIT = {'2clip': Matrix.Translation((-6.9, 0, -2.1)) @ Matrix.Rotation(math.radians(9), 4, 'Y') @ Matrix.Translation((4.7, 0, 3.2))}  # the borrowed magazine, turned to the angle of this grip
PICK = (.68, 180., -17.)  # size, turn about the handle, where on the handle the hand closes
def pick(hand, up):
    global HELD
    HELD = pick_at(hand, up); return HELD
def pick_at(hand, up):
    x = Vector((1, 0, 0)); x = (x - up * x.dot(up)).normalized(); y = up.cross(x)
    return Matrix.Translation(hand) @ Matrix((x, y, up)).transposed().to_4x4() @ Matrix.Rotation(math.radians(PICK[1]), 4, 'Z') @ Matrix.Scale(PICK[0], 4) @ Matrix.Translation((0, 0, -PICK[2]))
LEFT = {'0': Vector((-40, 0, -70))}  # moves the left arm out of sight for the pickaxe
# A magazine change on a loaded gun leaves the slide and the bolt alone: (parts, first frame, last frame).
STILL = {'2': (('slide', 'slidecatch', 'hammer'), 11, 62), '5': (('bolt', 'boltcatch'), 7, 54)}
STILL.update({k: STILL['2'] for k in ('21', '22', '23')})

DOT = 10.42  # height of the red dot over the bore; the game aims along it (ArmSet in Arsenal.inl)
def reflex(paint, glow):
    """A small open red dot sight: an arched hood that sweeps down into a flat body, and nothing in the window but the dot."""
    vs, fs = [], []
    def skin(rings):
        for a, b in zip(rings, rings[1:]): m = len(a); fs.extend((a[i], a[(i + 1) % m], b[(i + 1) % m], b[i]) for i in range(m))
    def block(x0, x1, w0, w1, z0, z1, e=.12):  # a machined block, narrower on top, with its edges broken
        rows = [(z0, w0, 0), (z1 - e, w0 + (w1 - w0) * .8, 0), (z1, w1 - 2 * e, e)]; rings = []
        for z, w, i in rows: first = len(vs); vs.extend([(x0 + i, -w / 2, z), (x1 - i, -w / 2, z), (x1 - i, w / 2, z), (x0 + i, w / 2, z)]); rings.append(range(first, first + 4))
        skin(rings); fs.append(tuple(rings[-1]))
        fs.append(tuple(reversed(rings[0])))
    W, t, low, top, brow = 3.0, .15, DOT - 1.42, DOT + 1.28, DOT + .84
    # The hood: up one side, over the arch and down the other. Its rear edge sweeps back toward the foot, which also flares.
    side = [(h, W / 2, low + (brow - low) * h) for h in (-.08, 0, .08, .17, .28, .42, .6, .8, 1)]; arch = [(1, W / 2 * math.cos(math.pi * k / 14), brow + (top - brow) * math.sin(math.pi * k / 14) ** .9) for k in range(1, 14)]
    line = side + arch + [(h, -y, z) for h, y, z in reversed(side)]; rings = []
    for h, y, z in line:
        g = max(0, 1 - max(0, h)); flare = .34 * g ** 3; back = 1.15 - 2.1 * g ** 2.4; up = t if h == 1 and abs(y) < W / 2 - .01 else t * .6 if h == 1 else 0; out = (t + flare) * (y / (W / 2)); first = len(vs)
        vs.extend([(back, y + out * .82, z + up * .82), (back + .05, y, z), (1.95, y, z), (2.0, y + out, z + up), (back + .12, y + out, z + up)]); rings.append(range(first, first + 5))
    skin(rings)
    block(-2.9, 2.35, 3.5, 3.2, 8.35, low, .14)                    # the body, flat and low behind the glass
    block(-3.3, -2.5, 2.7, 2.3, 8.35, low - .22)                   # its sloping tail
    def disc(x, y, z0, z1, rx, ry, n=22):                          # the round cover over the battery
        rows = []
        for z, k in ((z0, 1), (z1 - .07, 1), (z1, .93)): first = len(vs); vs.extend((x + rx * k * math.cos(2 * math.pi * i / n), y + ry * k * math.sin(2 * math.pi * i / n), z) for i in range(n)); rows.append(range(first, first + n))
        skin(rows); fs.append(tuple(rows[-1]))
    disc(-.75, 0, low - .02, low + .2, 1.25, 1.32); block(-2.35, -1.75, .7, .42, low - .02, low + .17, .06); block(1.05, 1.6, .86, .74, low - .02, low + .42, .06)  # latch behind it, emitter in front
    for x in (-2.0, 1.55):
        block(x - .5, x + .5, 3.9, 3.7, 8.15, 8.72)                # clamps on the rail
        for sy in (-1, 1):                                         # and their ribbed knobs
            rows = []
            for y, r in ((1.8, .3), (1.98, .3), (2.0, .43), (2.36, .43), (2.42, .36)): first = len(vs); vs.extend((x + r * (1 if i % 2 else .9) * math.cos(i * math.pi / 9), sy * y, 8.45 + r * (1 if i % 2 else .9) * math.sin(i * math.pi / 9)) for i in range(18)); rows.append(range(first, first + 18))
            skin(rows); fs.append(tuple(rows[-1]))
    body = bpy.data.meshes.new('reflex'); body.from_pydata(vs, [], fs); uv = body.uv_layers.new(name='UVMap')
    for l in body.loops:  # one plain patch of the rifle's own painted metal
        x, y, z = body.vertices[l.vertex_index].co; uv.data[l.index].uv = (.2109 + .004 * (y + x), .3984 + .004 * (z - DOT + x))
    import bmesh
    b = bmesh.new(); b.from_mesh(body); bmesh.ops.recalc_face_normals(b, faces=b.faces); b.to_mesh(body); b.free()
    for p in body.polygons: p.use_smooth = True
    body.set_sharp_from_angle(angle=math.radians(38)); body.materials.append(paint)
    r = .105 * 26 / 20; dot = bpy.data.meshes.new('dot'); dot.from_pydata([(1.5, r, DOT - r), (1.5, -r, DOT - r), (1.5, -r, DOT + r), (1.5, r, DOT + r)], [], [(0, 1, 2, 3)]); uv = dot.uv_layers.new(name='UVMap')
    for i, (a, c) in enumerate(((1, -1), (-1, -1), (-1, 1), (1, 1))): uv.data[i].uv = (.5 + a * 26 / 512, .4961 + c * 26 / 512)  # only the middle of the old reticle
    dot.materials.append(glow); return body, dot

def build(slot):
    S = SETS[slot]; bpy.ops.wm.read_factory_settings(use_empty=True); new, act = load(S['rig']); sc = bpy.context.scene; sc.frame_set(0)
    arm = next(o for o in new if o.type == 'ARMATURE'); short = lambda n: n.rsplit('_', 1)[0]
    at = lambda n: arm.matrix_world @ next(b for b in arm.pose.bones if short(b.name) == n).matrix.translation
    k = FOREARM / (at('R_elbow') - at('R_wrist')).length; tr = next(o for o in new if o.type == 'MESH' and o.name.startswith(S['trigger'])); lo, hi = box(tr)
    T = Matrix.Scale(k, 4) @ TURN @ Matrix.Translation(-(lo + hi) / 2)
    def rigid(m):
        q = m.to_quaternion(); r = q.to_matrix().to_4x4(); r.translation = m.translation; return r
    hands = next(o for o in new if o.type == 'MESH' and o.name.startswith('Object_')); nodes = {o.parent.name.split('.')[0]: o.parent for o in new if o.type == 'MESH' and o is not hands}
    global arm_at; arm_at = lambda n: T @ at(n)
    extra, dropped = place(slot, new, T); sc.frame_set(0); bpy.context.view_layer.update()
    if slot != '5':  # every set wears the carbine's gloves and dark sleeves
        other, _ = load(SETS['5']['rig']); glove = next(o for o in other if o.type == 'MESH' and o.name.startswith('Object_')).data.materials[0]
        glove.name = 'gloves'; hands.data.materials[0] = glove
        for o in other: bpy.data.objects.remove(o)
        sc.frame_set(0)
    else: hands.data.materials[0].name = 'gloves'
    # --- meshes, all in the common space at frame 0 for the gun and in the bind pose for the arms
    parts = []
    H = T @ arm.matrix_world; me = hands.data
    names = [g.name for g in hands.vertex_groups]; Hm = T @ hands.matrix_world
    parts.append((me, Hm, [{names[g.group]: g.weight for g in v.groups} for v in me.vertices], 'arms'))
    for o in new:
        if o.type == 'MESH' and o is not hands and o.parent.name.split('.')[0] not in dropped:
            n = o.parent.name.split('.')[0]; parts.append((o.data, FIT.get(slot + n, Matrix()) @ T @ o.matrix_world, n, None))
    for o, m, bone in extra: parts.append((o.data, m, bone, None))
    bones = {b.name: rigid(H @ b.matrix_local) for b in arm.data.bones}
    used = {p[2] for p in parts if isinstance(p[2], str)} | ({'knife'} if slot == '0' else set())
    rest = {n: rigid(T @ nodes[n].matrix_world) for n in used if n in nodes}; bones.update(rest)
    # --- animation
    lo, hi = act.frame_range; fps = sc.render.fps; count = int(round((hi - lo) / fps * RATE)); poses = []
    push = Matrix.Translation(LEFT.get(slot, Vector()))
    for i in range(count + 1):
        f = min(hi, lo + i * fps / RATE); sc.frame_set(int(f), subframe=f - int(f)); row = {}
        for b in arm.pose.bones:
            m = rigid(H @ b.matrix); row[b.name] = push @ m if b.name.startswith('L_') or b.name.startswith('Joint_3') and any(p.name.startswith('L_') for p in b.parent_recursive) else m
        if slot == '0':  # a straight arm, so the open end of the sleeve stays behind you through a swing
            full = {b.name.rsplit('_', 1)[0]: b.name for b in arm.pose.bones}; W, E, A_ = (row[full[k]].translation.copy() for k in ('R_wrist', 'R_elbow', 'R_arm'))
            turn = (A_ - E).rotation_difference(E - W).to_matrix().to_4x4(); row[full['R_arm']] = Matrix.Translation(E) @ turn @ Matrix.Translation(-E) @ row[full['R_arm']]
        for n in rest: row[n] = rigid(T @ nodes[n].matrix_world)
        if slot in STILL and STILL[slot][1] <= f <= STILL[slot][2]:
            for n in STILL[slot][0]:
                if n in row and n in rest: row[n] = row['base'] @ poses[0]['base'].inverted() @ poses[0][n]
        poses.append(row)
    # --- a clean scene: one mesh, one flat skeleton
    keep = [];
    for i, (me, m, w, tag) in enumerate(parts):
        c = me.copy(); c.transform(m)
        if m.determinant() < 0: c.flip_normals()
        keep.append((c, w))
    if slot == '5':  # the stock gets its own bone, so the game can take it out of the way of the sight
        for i, (c, w) in enumerate(keep):
            if w == 'base':
                near = [[] for _ in c.vertices]; kind = [None] * len(c.vertices)
                for e in c.edges: near[e.vertices[0]].append(e.vertices[1]); near[e.vertices[1]].append(e.vertices[0])
                spot = {}
                for v in c.vertices: spot.setdefault(tuple(round(x, 2) for x in v.co), []).append(v.index)
                for v in range(len(kind)):
                    if kind[v]: continue
                    todo, isle = [v], []; kind[v] = 'base'
                    while todo:
                        a = todo.pop(); isle.append(a)
                        for b in near[a] + spot[tuple(round(x, 2) for x in c.vertices[a].co)]:
                            if not kind[b]: kind[b] = 'base'; todo.append(b)
                    X = [c.vertices[a].co.x for a in isle]
                    if len(isle) > 40: print('ISLE', len(isle), '%.1f %.1f' % (min(X), max(X)))
                    if min(X) < -15.5 and max(X) < -4:
                        for a in isle: kind[a] = 'stock'
                keep[i] = (c, [{x: 1.} for x in kind])
        bones['stock'] = bones['base'].copy()
        for row in poses: row['stock'] = row['base']
    if slot == '5':  # the source's big tube sight makes way for the small open one, on the same bones
        old = {w: c for c, w in keep if isinstance(w, str)}
        body, dot = reflex(old['scope'].materials[0], old['lens'].materials[0])
        keep = [(body, w) if isinstance(w, str) and w == 'scope' else (dot, w) if isinstance(w, str) and w == 'lens' else (c, w) for c, w in keep]
    for c, w in keep:
        if not isinstance(w, dict) and (isinstance(w, str) or w is keep[-1][1]): print('EXTENT', w if isinstance(w, str) else 'arms', ' '.join('%.1f' % f(v.co[k] for v in c.vertices) for f in (min, max) for k in range(3)))
    for o in list(bpy.data.objects): bpy.data.objects.remove(o)
    for a in list(bpy.data.actions): bpy.data.actions.remove(a)
    sc.unit_settings.system = 'METRIC'; sc.unit_settings.scale_length = .01; sc.render.fps = RATE; sc.frame_start = 0; sc.frame_end = count
    A = bpy.data.armatures.new('Root'); R = bpy.data.objects.new('Root', A); sc.collection.objects.link(R); bpy.context.view_layer.objects.active = R; bpy.ops.object.mode_set(mode='EDIT')
    root = A.edit_bones.new('Rig'); root.head = (0, 0, 0); root.tail = (0, 4, 0)
    for n, m in bones.items():
        e = A.edit_bones.new(n); e.head = (0, 0, 0); e.tail = (0, 2, 0); e.matrix = m; e.parent = root
    bpy.ops.object.mode_set(mode='OBJECT'); objs = []
    for i, (c, w) in enumerate(keep):
        o = bpy.data.objects.new('p%d' % i, c); sc.collection.objects.link(o); o.vertex_groups.clear()
        if isinstance(w, str): o.vertex_groups.new(name=w).add(range(len(c.vertices)), 1, 'REPLACE')
        else:
            G = {n: o.vertex_groups.new(name=n) for n in (names if w is keep[0][1] else ('base', 'stock'))}
            for vi, row in enumerate(w):
                for n, x in row.items():
                    if x > .001: G[n].add([vi], x, 'REPLACE')
        for l in list(c.uv_layers)[1:]: c.uv_layers.remove(l)
        c.uv_layers[0].name = 'UVMap'; objs.append(o)
    # What other people see is the gun alone, without arms or the loose shell.
    solo = []
    for c, w in keep:
        if w is not keep[0][1] and w not in ('slug', 'bullet', 'bullet2'):
            o = bpy.data.objects.new('c', c.copy()); sc.collection.objects.link(o); o.data.uv_layers[0].name = 'UVMap'; solo.append(o)
    if solo:
        bpy.ops.object.select_all(action='DESELECT')
        for o in solo: o.select_set(True)
        bpy.context.view_layer.objects.active = solo[0]; bpy.ops.object.join(); solo[0].name = 'SM_Carry' + slot; solo[0].hide_render = True
    bpy.ops.object.select_all(action='DESELECT')
    for o in objs: o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]; bpy.ops.object.join(); mesh = objs[0]; mesh.name = 'View' + slot; mesh.parent = R; mod = mesh.modifiers.new('A', 'ARMATURE'); mod.object = R
    act = bpy.data.actions.new('Set'); R.animation_data_create().action = act
    for pb in R.pose.bones: pb.rotation_mode = 'QUATERNION'
    slotted = act.slots.new('OBJECT', 'Set') if hasattr(act, 'slots') else None
    if slotted: R.animation_data.action_slot = slotted
    for n in bones:
        inv = A.bones[n].matrix_local.inverted(); L = []; Q = []
        for row in poses:
            b = inv @ row[n]; q = b.to_quaternion()
            if Q and Q[-1].dot(q) < 0: q.negate()
            Q.append(q); L.append(b.translation)
        for path, rows, size in (('location', L, 3), ('rotation_quaternion', Q, 4)):
            for i in range(size):
                c = act.fcurves.new('pose.bones["%s"].%s' % (n, path), index=i); c.keyframe_points.add(len(rows))
                c.keyframe_points.foreach_set('co', [x for f, r in enumerate(rows) for x in (f, r[i])]); c.keyframe_points.foreach_set('interpolation', [1] * len(rows)); c.update()
    # Smooth sources keep their own normals; weld nothing.
    return mesh, R, count

MARKS = {'lambert4': (330, 351, 748, 800)}  # x0, x1, y0, y1 from the top left
def pictures(slot, folder):
    """Saves each material's maps and reports which file is which."""
    os.makedirs(folder, exist_ok=True); info = {}
    for m in bpy.data.objects['View' + slot].data.materials:
        maps = {}
        for l in m.node_tree.links:
            im = getattr(l.from_node, 'image', None)
            if not im: continue
            to = l.to_node; s = l.to_socket.name
            kind = 'C' if s == 'Base Color' or to.bl_idname == 'ShaderNodeMix' and s == 'A' else 'E' if s.startswith('Emission') else 'N' if to.bl_idname == 'ShaderNodeNormalMap' else 'R' if to.bl_idname == 'ShaderNodeSeparateColor' else None
            if kind and kind not in maps: maps[kind] = im
        info[m.name] = {}
        for kind, im in maps.items():
            if im.size[0] > 2048: im.scale(2048, 2048)
            if m.name in MARKS:  # paint the neighbouring surface over the maker's name
                import numpy as np
                x0, x1, y0, y1 = MARKS[m.name]; a = np.array(im.pixels[:], dtype=np.float32).reshape(im.size[1], im.size[0], 4); r0, r1 = im.size[1] - y1, im.size[1] - y0
                a[r0:r1, x0:x1] = a[r0:r1, x1 + 1:x1 + 1 + x1 - x0]; im.pixels = a.ravel().tolist()
            if m.name == 'gloves' and slot != '5': info[m.name][kind] = ['T_5_gloves_' + kind, im.size[0]]; continue
            f = 'T_%s_%s_%s' % (slot, ''.join(c for c in m.name if c.isalnum()), kind); s = im.size[:]
            im.filepath_raw = os.path.join(folder, f + '.png'); im.file_format = 'PNG'; im.save(); info[m.name][kind] = [f, s[0]]
    return info

def export(slot):
    mesh, R, count = build(slot); os.makedirs(OUT, exist_ok=True); info = pictures(slot, os.path.join(OUT, 'tex'))
    common = dict(use_selection=True, apply_unit_scale=True, global_scale=1, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=False, add_leaf_bones=False, path_mode='STRIP')
    bpy.ops.object.select_all(action='DESELECT'); mesh.select_set(True); R.select_set(True)
    bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'SK_View%s.fbx' % slot), object_types={'ARMATURE', 'MESH'}, bake_anim=True, bake_anim_use_all_bones=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False, bake_anim_force_startend_keying=True, bake_anim_step=1, bake_anim_simplify_factor=0, **common)
    solo = bpy.data.objects.get('SM_Carry' + slot)
    if solo:
        solo.hide_render = False; bpy.ops.object.select_all(action='DESELECT'); solo.select_set(True)
        bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'SM_Carry%s.fbx' % slot), object_types={'MESH'}, bake_anim=False, **common)
    json.dump(dict(materials=info, frames=count, order=[m.name for m in mesh.data.materials]), open(os.path.join(OUT, 'set%s.json' % slot), 'w'), indent=1)
    b = R.data.bones; print('EXPORTED', slot, count, {n: ['%.1f' % x for x in b[n].matrix_local.translation] for n in ('base', 'slide', 'clip', 'pump', 'knife') if n in b})
if __name__ == '__main__' and not PROBE:
    for slot in SETS:
        if not ONLY or slot in ONLY: export(slot)
    sys.stdout.flush(); os._exit(0)
