"""The bare hands and jacket sleeves the player sees in the campaign, on the arm skeletons the weapon sets already have.

    blender -b --factory-startup -P arms.py -- SETS_FOLDER ROCKETBOX_FOLDER OUT_FOLDER [look FOLDER]

SETS_FOLDER holds set0.blend, set2.blend, set3.blend and set5.blend from Pipeline/Guns/viewmodels.py, ROCKETBOX_FOLDER the avatars
Male_Adult_07 (Fields) and Male_Adult_12 (Tompkins). The arms of the avatar are bent into the rest pose of the weapon set joint by
joint and take over its bones, so every reload, shot and draw moves them without being touched. Four skeletons cover all nine guns:
0 pickaxe, 2 all pistols and the Zappp, 3 shotgun, 5 rifle. Writes SK_Arms_<who><set>.fbx; arms_import.py brings them in.
"""
import bpy, sys, os, math
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
argv = sys.argv[sys.argv.index('--') + 1:]; SETS, RB, OUT = argv[:3]; LOOK = argv[4] if len(argv) > 4 else None
WHO = {'Fields': ('Male_Adult_07', 'm013'), 'Tompkins': ('Male_Adult_12', 'm007')}
CUFF, ABOVE, SLIM = 3.0, 6.0, .10  # cm
CHAIN = {'UpperArm': 'arm', 'Forearm': 'elbow', 'Hand': 'wrist'}
for f, n in enumerate(('thumb', 'point', 'middle', 'ring', 'pink')):
    for k, s in enumerate(('', '1', '2')): CHAIN['Finger%d%s' % (f, s)] = '%s%d' % (n, k + 1)
def unit(v): return v.normalized()
def basis(d, ref):
    """X along the bone, Z towards the reference, as far as it can."""
    x = unit(d); y = unit(ref.cross(x)); return Matrix((x, y, x.cross(y))).transposed()
def short(n): return n.rsplit('_', 1)[0]

def avatar(who):
    """Both arms of the avatar as plain data: faces, texture places and which bone holds what."""
    folder, _ = WHO[who]; before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(RB, folder, folder + '.fbx'), use_anim=False, ignore_leaf_bones=False)
    new = [o for o in bpy.data.objects if o not in before]; arm = next(o for o in new if o.type == 'ARMATURE'); body = max((o for o in new if o.type == 'MESH'), key=lambda o: len(o.data.vertices))
    k = 100 * (1 if arm.matrix_world.to_scale().x > .5 else 1); M = Matrix.Scale(k, 4) @ arm.matrix_world
    tall = max((Matrix.Scale(k, 4) @ body.matrix_world @ v.co).z for v in body.data.vertices)
    if tall > 400 or tall < 40: k *= 180 / tall
    M = Matrix.Scale(k, 4) @ arm.matrix_world; B = Matrix.Scale(k, 4) @ body.matrix_world
    joint = {b.name: M @ b.head_local for b in arm.data.bones}; tail = {b.name: M @ b.tail_local for b in arm.data.bones}; up = {b.name: b.parent.name if b.parent else None for b in arm.data.bones}
    me = body.data; names = [g.name for g in body.vertex_groups]; pts = [B @ v.co for v in me.vertices]; w = [{names[g.group]: g.weight for g in v.groups if g.weight > .001} for v in me.vertices]
    mats = [m.name if m else '' for m in me.materials]; uv = me.uv_layers.active.data; faces = []
    for p in me.polygons:
        if 'body' not in mats[p.material_index].lower(): continue
        faces.append(([me.loops[i].vertex_index for i in p.loop_indices], [tuple(uv[i].uv) for i in p.loop_indices]))
    for o in new: bpy.data.objects.remove(o)
    print('AVATAR', who, 'tall %.0f' % tall, 'scale', k, len(pts), len(faces), mats, sorted(n for n in joint if ' L ' in n and ('Finger' in n or 'rm' in n or 'Hand' in n)))
    return joint, tail, up, pts, w, faces

def bend(A, rest, kids):
    """Moves the avatar's arms into the rest pose of a weapon set. Returns points, faces and weights in its names."""
    joint, tail, up, pts, weights, faces = A; full = {short(n): n for n in rest}; at = lambda n: rest[full[n]].translation; T, to = {}, {}
    for s in 'LR':
        b = lambda n: joint['Bip01 %s %s' % (s, n)]; v = lambda n: at('%s_%s' % (s, n))
        def palm(w, i, p): return unit((i - w).cross(p - w))
        n0, n1 = palm(b('Hand'), b('Finger1'), b('Finger4')), palm(v('wrist'), v('point1'), v('pink1'))
        wide = (v('point1') - v('pink1')).length / (b('Finger1') - b('Finger4')).length; print('side', s, 'palm wider by %.3f' % wide, 'forearm %.1f to %.1f' % ((b('Hand') - b('Forearm')).length, (v('wrist') - v('elbow')).length))
        ends = {}
        for k, (a, c) in enumerate(CHAIN.items()):
            name = 'Bip01 %s %s' % (s, a); p, q = b(a), v(c)
            if a == 'Hand': d0, d1 = b('Finger2') - p, v('middle1') - q
            elif a == 'UpperArm': d0, d1 = b('Forearm') - p, v('elbow') - q
            elif a == 'Forearm': d0, d1 = b('Hand') - p, v('wrist') - q
            elif len(a) == 7: d0, d1 = b(a + '1') - p, v(c[:-1] + '2') - q
            elif a[-1] == '1': d0, d1 = b(a[:-1] + '2') - p, v(c[:-1] + '3') - q
            else: # the last joint: on to the tip
                on = unit(p - b(a[:-1] + '1')); mine = sorted((pts[i] for i, w in enumerate(weights) if w.get(name, 0) > .5), key=lambda t: (t - p).dot(on)); far = mine[-max(3, len(mine) // 8):]; d0 = sum(far, Vector()) / len(far) - p
                tip = kids.get(full['%s_%s' % (s, c)]); d1 = (tip or q) - q; ahead = unit(q - v(c[:-1] + '2')); d1 = unit(d1) if 1 < d1.length < 5 else ahead
                print('  tip', name, 'own %.1f' % d0.length, 'theirs', tip and round((tip - q).length, 1), 'turn %.0f' % math.degrees(d1.angle(ahead)))
                if d1.dot(ahead) < .75: d1 = unit(d1 + ahead * 2)
                d1 = d1 * d0.length * wide
            long_ = d1.length / d0.length; thick = wide if 'Finger' in a or a == 'Hand' else (long_ + 1) / 2; ref0, ref1 = n0, n1
            if 'Finger0' in a: # the thumb bends in its own plane
                ref0 = unit((b('Finger01') - b('Finger0')).cross(b('Hand') - b('Finger0'))); ref1 = unit((v('thumb2') - v('thumb1')).cross(v('wrist') - v('thumb1')))
            R = basis(d1, ref1) @ Matrix.Diagonal((long_, thick, thick)) @ basis(d0, ref0).transposed()
            T[name] = Matrix.Translation(q) @ R.to_4x4() @ Matrix.Translation(-p); to[name] = full['%s_%s' % (s, c)]
    def owner(n): # twist bones, nubs and tips go with the joint above them
        while n and n not in T: n = up.get(n)
        return n
    arm = {}
    for i, w in enumerate(weights):
        mine = {}
        for n, g in w.items():
            o = owner(n)
            if o: mine[o] = mine.get(o, 0) + g
        total = sum(w.values()); held = sum(mine.values())
        if held > .5 * total: arm[i] = {n: g / held for n, g in mine.items()}
    # The cuff ends at the wrist, not on the back of the hand, and the sleeve stops a little above the elbow, where nobody looks.
    skin = {i for vs, uv in faces if max(q[1] for q in uv) < .172 for i in vs}; near = {tuple(round(c, 2) for c in pts[i]) for i in skin} # the hands lie along the lower edge of the picture
    cloth = {i for i in arm if tuple(round(c, 2) for c in pts[i]) not in near}; pts = list(pts); gone = set(); print('  hands', len(skin & set(arm)), 'sleeve', len(cloth), 'points of', len(arm))
    for s in 'LR':
        h, e, u = (joint['Bip01 %s %s' % (s, n)] for n in ('Hand', 'Forearm', 'UpperArm')); on, over = unit(h - e), unit(u - e)
        for i in arm:
            if max(arm[i], key=arm[i].get).split()[1] != s: continue
            if i in cloth: t = min(1, max(0, ((pts[i] - h).dot(on) + 13) / 13)); t = t * t * (3 - 2 * t); q = pts[i] - e; axis = e + on * q.dot(on); g = min(1, max(0, q.dot(on) / 7)); pts[i] = axis + (pts[i] - axis) * (1 - SLIM * g * g * (3 - 2 * g) - .03 * t) - on * CUFF * t
            if (pts[i] - e).dot(over) > ABOVE and arm[i].get('Bip01 %s UpperArm' % s, 0) > .6: gone.add(i)
    order, P, W, F, U = {}, [], [], [], []
    for vs, uv in faces:
        if not all(i in arm for i in vs) or all(i in gone for i in vs): continue
        for i in vs:
            if i not in order:
                order[i] = len(P); P.append(sum(((T[n] @ pts[i]) * g for n, g in arm[i].items()), Vector())); out = {}
                for n, g in arm[i].items(): out[to[n]] = out.get(to[n], 0) + g
                W.append(out)
        F.append([order[i] for i in vs]); U.append(uv)
    return P, F, U, W

def bones(rest, side):
    at = lambda s: next(m.translation for n, m in rest.items() if n.startswith(side + s)); e, h, u = at('elbow'), at('wrist'), at('arm'); on = unit(h - e); b = unit(unit(u - e) + on); b = unit(b - on * b.dot(on)); return e, h, on, b, on.cross(b)

def shirt(P, F, U, W, rest):
    """A finger's breadth of the rust-red shirt out of the jacket's cuff. Its cloth lies beside the buttons in the body's picture."""
    low = {}
    for vs, uv in zip(F, U):
        for i, q in zip(vs, uv): low[i] = min(low.get(i, 9), q[1])
    for side in ('L_', 'R_'):
        e, h, on, b, c = bones(rest, side)
        mine = {i for i, w in enumerate(W) if max(w, key=w.get).startswith((side + 'elbow', side + 'wrist', side + 'twist'))}; part = lambda t: BVHTree.FromPolygons(P, [f for f in F if all(i in mine for i in f) and t(max(low.get(i, 9) for i in f))]); cloth, skin = part(lambda q: q >= .172), part(lambda q: q < .172)
        M, base, long_ = 28, len(P), (h - e).length; way = [b * math.cos(2 * math.pi * m / M) + c * math.sin(2 * math.pi * m / M) for m in range(M)]
        def out(tree, x, d): q = tree.ray_cast(e + on * x, d, 9); return q[3] if q[0] else None # how far the cloth or skin is from the middle of the arm
        def end(d): return next((x for x in (long_ + 3 - .1 * n for n in range(90)) if out(cloth, x, d)), long_ - 3)
        ends = [end(d) for d in way]
        for _ in range(3): ends = [(ends[m - 1] + 2 * ends[m] + ends[(m + 1) % M]) / 4 for m in range(M)]
        rows = ((-1.9, -.80), (-.7, -.62), (.05, -.34), (.75, -.24), (1.0, -.34), (.95, -.50), (-1.2, -.56)); have = [i for i in mine if low[i] >= .172]
        for dx, dr in rows:
            R_ = []
            for m in range(M):
                tube = next((q for q in (out(cloth, ends[m] + min(dx, -.25) - .2 * n, way[m]) for n in range(8)) if q), 3.4); s_ = out(skin, ends[m] + dx, way[m]); R_.append(max(tube + dr, s_ + .08 if s_ and dx > 0 else 0))
            if dx > 0: R_ = [(R_[m - 1] + 2 * R_[m] + R_[(m + 1) % M]) / 4 for m in range(M)]
            for m in range(M): p = e + on * (ends[m] + dx) + way[m] * R_[m]; P.append(p); W.append(dict(W[min(have, key=lambda i: (P[i] - p).length)]))
        for k in range(len(rows) - 1):
            for m in range(M):
                n = (m + 1) % M; F.append([base + k * M + m, base + k * M + n, base + (k + 1) * M + n, base + (k + 1) * M + m]); q = lambda kk, mm: (.515 + .0045 * kk, .29 + .15 * mm / M); U.append([q(k, m), q(k, m + 1), q(k + 1, m + 1), q(k + 1, m)])

def creases(o, rest):
    """Cloth gathers above the cuff and in the bend of the elbow. The avatars have smooth tubes there, which shows from so near."""
    me = o.data; uv = me.uv_layers[0].data; box = {}
    for l in me.loops: q = uv[l.index].uv; a = box.setdefault(l.vertex_index, [9, 9]); a[0] = min(a[0], q[1]); a[1] = min(a[1], min(q[0], 1 - q[0]))
    no = [v.normal.copy() for v in me.vertices]; near = lambda x, c, w: math.exp(-((x - c) / w) ** 2)
    for side, seed in (('L_', 0.), ('R_', 2.1)):
        e, h, on, bend_, out = bones(rest, side); long_ = (h - e).length; names = {g.index for g in o.vertex_groups if g.name.startswith((side + 'elbow', side + 'wrist', side + 'arm', side + 'twist'))}
        for v in me.vertices:
            if box[v.index][0] < .172 or box[v.index][1] > .3 or sum(g.weight for g in v.groups if g.group in names) < .5: continue
            d = v.co - e; x = d.dot(on); a = math.atan2(d.dot(out), d.dot(bend_)); inner = .5 + .5 * math.cos(a)
            wave = lambda f, k, p: math.sin(f * x + k * math.sin(a + p) + .7 * math.sin(2 * a + p * 1.7)); ridge = lambda w: 1 - 2 * abs(w) ** .7 # sharp valleys, round backs
            lift = .20 * near(x, long_ - 7.5, 3.4) * ridge(wave(.95, 1.5, seed)) + .28 * near(x, 3., 5.5) * (.3 + .7 * inner) * ridge(wave(.8, 1.9, seed + 1)) + .08 * near(x, 12, 6) * wave(.5, 2.2, seed + 3)
            v.co = v.co + no[v.index] * lift
    me.update()

def dress(who, R, slot, A):
    rest = {b.name: b.matrix_local.copy() for b in R.data.bones if b.name[:2] in ('L_', 'R_') or b.name.startswith('Joint_3')}; kids, last = {}, None # the sets have a flat skeleton: a tip belongs to the joint listed right before it
    for b in R.data.bones:
        if b.name.startswith('Joint_3') and last: kids[last] = b.matrix_local.translation.copy()
        last = b.name
    P, F, U, W = bend(A, rest, kids)
    if who == 'Fields': shirt(P, F, U, W, rest)
    me = bpy.data.meshes.new('Arms'); me.from_pydata(P, [], F); uv = me.uv_layers.new(name='UVMap')
    for p, u in zip(me.polygons, U):
        for i, q in zip(p.loop_indices, u): uv.data[i].uv = q
    o = bpy.data.objects.new('SK_Arms_%s%s' % (who, slot), me); bpy.context.scene.collection.objects.link(o)
    for i, w in enumerate(W):
        for n, g in w.items(): (o.vertex_groups.get(n) or o.vertex_groups.new(name=n)).add([i], g, 'REPLACE')
    m = bpy.data.materials.new(who + '_body'); me.materials.append(m)
    bpy.context.view_layer.objects.active = o; bpy.ops.object.select_all(action='DESELECT'); o.select_set(True)
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.002); bpy.ops.mesh.tris_convert_to_quads(face_threshold=math.radians(50), shape_threshold=math.radians(50), uvs=True); bpy.ops.mesh.normals_make_consistent(inside=False); bpy.ops.object.mode_set(mode='OBJECT')
    s = o.modifiers.new('round', 'SUBSURF'); s.levels = s.render_levels = 2; s.uv_smooth = 'PRESERVE_BOUNDARIES'; bpy.ops.object.modifier_apply(modifier='round') # rounder fingers than a figure across the street needs
    creases(o, rest)
    for p in me.polygons: p.use_smooth = True
    o.parent = R; a = o.modifiers.new('arm', 'ARMATURE'); a.object = R; print('ARMS', who, slot, len(me.vertices), len(me.polygons)); return o

def picture(who, slot, o, folder):
    """The gun as the player holds it, with the new arms instead of the gloves. On the processor, so nobody's game stutters."""
    sc = bpy.context.scene; sc.render.engine = 'CYCLES'; sc.cycles.device = 'CPU'; sc.cycles.samples = 24; sc.cycles.use_denoising = False; sc.render.threads_mode = 'FIXED'; sc.render.threads = 3; sc.render.resolution_x, sc.render.resolution_y = 960, 540; sc.render.resolution_percentage = 100
    m = o.data.materials[0]; m.use_nodes = True; nt = m.node_tree; b = nt.nodes['Principled BSDF']; b.inputs['Roughness'].default_value = .6; folder_, pre = WHO[who]
    for f, s in (('color', 'Base Color'), ('normal', None)):
        im = nt.nodes.new('ShaderNodeTexImage'); tex = os.path.join(os.environ.get('ARMS_TEX', ''), 'T_Arms_%s_%s.tga' % (who, 'D' if s else 'N')); im.image = bpy.data.images.load(tex if os.path.exists(tex) else os.path.join(RB, folder_, '%s_body_%s.tga' % (pre, f)), check_existing=True); im.image.alpha_mode = 'NONE'
        if s: nt.links.new(im.outputs[0], b.inputs[s])
        else: im.image.colorspace_settings.name = 'Non-Color'; n = nt.nodes.new('ShaderNodeNormalMap'); u, w = nt.nodes.new('ShaderNodeSeparateColor'), nt.nodes.new('ShaderNodeCombineColor'); i = nt.nodes.new('ShaderNodeInvert'); nt.links.new(im.outputs[0], u.inputs[0]); nt.links.new(u.outputs[0], w.inputs[0]); nt.links.new(u.outputs[1], i.inputs[1]); nt.links.new(i.outputs[0], w.inputs[1]); nt.links.new(u.outputs[2], w.inputs[2]); nt.links.new(w.outputs[0], n.inputs[1]); nt.links.new(n.outputs[0], b.inputs['Normal'])
    V = bpy.data.objects['View' + slot]; gi = [x.name.split('.')[0] for x in V.data.materials].index('gloves'); clear = bpy.data.materials.new('none'); clear.use_nodes = True; t = clear.node_tree; t.nodes.clear(); a, c = t.nodes.new('ShaderNodeBsdfTransparent'), t.nodes.new('ShaderNodeOutputMaterial'); t.links.new(a.outputs[0], c.inputs[0]); gloves = V.data.materials[gi]
    for x in [x for x in sc.objects if x.type in ('LIGHT', 'CAMERA') or x.name.startswith('SM_')]: x.hide_render = True
    w = sc.world or bpy.data.worlds.new('w'); sc.world = w; w.use_nodes = True; w.node_tree.nodes['Background'].inputs[0].default_value = (.5, .55, .62, 1); w.node_tree.nodes['Background'].inputs[1].default_value = .7
    L = bpy.data.objects.new('key', bpy.data.lights.new('key', 'SUN')); L.data.energy = 3.2; L.data.angle = .1; L.rotation_euler = (math.radians(38), math.radians(-22), 0); sc.collection.objects.link(L)
    hip = {'0': (53, 14.7, -21.2), '2': (36, 4.6, -6.6), '3': (32, 5.6, -8.9), '5': (33, 5.6, -10.2)}[slot]; cam = bpy.data.objects.new('eye', bpy.data.cameras.new('eye')); sc.collection.objects.link(cam); sc.camera = cam; cam.data.angle = math.radians(80); cam.data.clip_start = .1; cam.data.clip_end = 1000
    cam.matrix_world = Matrix.Translation(Vector((-hip[0], hip[1], -hip[2]))) @ Matrix(((0, 0, -1), (-1, 0, 0), (0, 1, 0))).to_4x4() # the game's Y is to the right, here it is to the left
    fps = sc.render.fps / 24; shots = {'0': (0,), '2': (0, 26), '3': (0, 40), '5': (0, 30)}[slot]
    for f in shots:
        sc.frame_set(int(f * fps))
        for tag, mat, hide in (('new', clear, False), ('old', gloves, True)):
            if hide and (f or who != 'Fields'): continue
            V.data.materials[gi] = mat; o.hide_render = hide; sc.render.filepath = os.path.join(folder, '%s%s_%02d_%s.png' % (who, slot, f, tag)); bpy.ops.render.render(write_still=True)
    V.data.materials[gi] = gloves; o.hide_render = False

if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for slot in (os.environ.get('ARMS_SETS') or '0,2,3,5').split(','):
        for who in (os.environ.get('ARMS_WHO') or 'Fields,Tompkins').split(','):
            bpy.ops.wm.open_mainfile(filepath=os.path.join(SETS, 'set%s.blend' % slot)); R = bpy.data.objects['Root']; A = avatar(who); o = dress(who, R, slot, A)
            if LOOK: os.makedirs(LOOK, exist_ok=True); picture(who, slot, o, LOOK)
            R.animation_data_clear(); bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); R.select_set(True); R.data.pose_position = 'REST'
            bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'SK_Arms_%s%s.fbx' % (who, slot)), object_types={'ARMATURE', 'MESH'}, bake_anim=False, use_selection=True, apply_unit_scale=True, global_scale=1, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=False, add_leaf_bones=False, path_mode='STRIP')
    print('ARMS COMPLETE'); sys.stdout.flush(); os._exit(0)
