"""Turns a dressed soldier scene into a game model: closed hands, a light mesh, baked textures and bone names that the
captured motion knows. Run once for each of the four:
    blender -b LOOK.blend -P soldiers.py -- OUT_DIR NAME man|woman [clips]
"clips" also writes the walk and run that come with the model, and two poses, for clips.py to add to Mocap.bin."""
import bpy, bmesh, sys, os, math, json, numpy as np
from mathutils import Vector, Matrix, Quaternion
OUT, NAME, WHO = sys.argv[sys.argv.index('--') + 1:][:3]; CLIPS = 'clips' in sys.argv; male = WHO == 'man'; S = bpy.context.scene
A = next(o for o in S.objects if o.type == 'ARMATURE'); B = next(o for o in S.objects if o.type == 'MESH' and o.name.startswith('char')); me = B.data
CLOTH = [o for o in S.objects if o.name in ('scarf', 'cap')]
for o in list(S.objects):
    if o is not A and o is not B and o not in CLOTH: bpy.data.objects.remove(o)
A.data.pose_position = 'REST'; bpy.context.view_layer.update()
def only(*obs):
    for o in S.objects: o.select_set(o in obs)
    bpy.context.view_layer.objects.active = obs[-1]
only(B); bpy.ops.object.parent_clear(type='CLEAR_KEEP_TRANSFORM'); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
only(A); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
st = lambda x, a, b: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
n = len(me.vertices); P = np.empty(n * 3); me.vertices.foreach_get('co', P); P = P.reshape(-1, 3)
E = np.empty(len(me.edges) * 2, int); me.edges.foreach_get('vertices', E); E = E.reshape(-1, 2)
# The mesh is cut along its texture seams, so join corners in the same place before asking what is connected.
TWIN = np.unique(np.round(P, 5), axis=0, return_index=True, return_inverse=True); TWIN = TWIN[1][TWIN[2].ravel()]; E = np.concatenate([E, np.stack([np.arange(n), TWIN], 1)])
def weight(*names):
    ids = {B.vertex_groups[x].index for x in names}; return np.array([sum(g.weight for g in v.groups if g.group in ids) for v in me.vertices])
def parts(mask, least=60):
    """Connected pieces of the masked vertices, largest first."""
    idx = np.nonzero(mask)[0]; to = -np.ones(n, int); to[idx] = np.arange(len(idx)); e = to[E]; e = e[(e >= 0).all(1)]; lab = np.arange(len(idx))
    while True:
        low = lab.copy(); np.minimum.at(low, e[:, 0], lab[e[:, 1]]); np.minimum.at(low, e[:, 1], lab[e[:, 0]]); low = low[low]
        if (low == lab).all(): break
        lab = low
    u, c = np.unique(lab, return_counts=True); return [idx[lab == q] for q, k in sorted(zip(u, c), key=lambda t: -t[1]) if k >= least]
def rot(v, axis, ang):
    c, s = np.cos(ang)[:, None], np.sin(ang)[:, None]; return v * c + np.cross(axis, v) * s + axis * (v @ axis)[:, None] * (1 - c)
bone = lambda b: np.array(A.data.bones[b].head_local)
KNUCKLE, PALM = {}, {}
# ---- hands: every finger is bent along its own length, so it closes the way a real one does
for side in ('Left', 'Right'):
    W = weight(side + 'Hand'); near = W > .5; Q = P[near]; wr = bone(side + 'Hand'); m = Q.mean(0); vt = np.linalg.svd(Q - m, full_matrices=False)[2]
    a = vt[0] * np.sign(vt[0] @ (m - wr)); nn = vt[2] - a * (vt[2] @ a); nn /= np.linalg.norm(nn); nn *= np.sign(nn @ np.array([-1. if side == 'Left' else 1., 0, 0])); w = np.cross(nn, a); w *= np.sign(-w[1])
    hand = W > .2; s = (P - wr) @ a; cut = None
    for h in np.arange(.06, .19, .003): # the lowest line above which the four fingers have come apart
        got = [q for q in parts(hand & (s > h), 40)]
        if len(got) >= 4 and (cut is None or len(got) > 4) and sum(len(q) for q in got[:4]) > .9 * sum(len(q) for q in got[:5]) - 1: cut = h; keep = got; break
    fingers = sorted(keep, key=lambda q: -s[q].max())[:4]
    def grow(tip, along, others, lo, hi):
        """The part around one tip, followed down as far as it is still on its own."""
        best = None
        for h in np.arange(hi, lo, -.002):
            got = next((q for q in parts(hand & (along > h), 20) if tip in q), None)
            if got is None: continue
            if np.isin(others, got).any(): break
            best = got
        return best
    tips = [q[np.argmax(s[q])] for q in fingers]; fingers = [grow(tip, s, np.array([x for x in tips if x != tip]), .05, cut) for tip in tips]
    fingers.sort(key=lambda q: -(P[q] @ w).mean()) # index first
    info = []
    for q in fingers:
        c = P[q].mean(0); d = np.linalg.svd(P[q] - c, full_matrices=False)[2][0]; d *= np.sign(d @ a); t = (P[q] - c) @ d; tip = c + d * t.max(); base = c + d * (t.min() - .019); info.append((base, d, np.linalg.norm(tip - base)))
    # the thumb is followed the same way, out to its own side
    lean = (P - wr) @ (a * .5 + w * .87); idle = hand.copy(); idle[np.concatenate(fingers)] = False; thumb_tip = np.nonzero(idle)[0][np.argmax(lean[idle])]; tm = grow(thumb_tip, lean, np.array(tips), .02, lean[thumb_tip] - .006)
    c = P[tm].mean(0); d = np.linalg.svd(P[tm] - c, full_matrices=False)[2][0]; d *= np.sign(d @ (a + w)); t = (P[tm] - c) @ d
    thumb = (c + d * (t.min() - .012), d, t.max() - t.min() + .012)
    print('HAND', NAME, side, 'cut %.3f' % cut, 'lengths', [round(i[2], 3) for i in info], 'thumb %.3f' % thumb[2], [round(float(x), 2) for x in thumb[1]])
    KNUCKLE[side], PALM[side] = info[1][0].copy(), nn.copy()
    grip = [(28, 30, 14), (62, 72, 38), (68, 76, 40), (72, 78, 40)] if side == 'Right' else [(48, 52, 30), (52, 56, 32), (54, 58, 32), (56, 60, 34)]
    D = np.array([[np.linalg.norm(np.cross(P - b, d), axis=1), (P - b) @ d] for b, d, L in info]); far = np.exp(-(D[:, 0] / .009) ** 2)
    for f, q in enumerate(fingers): far[:, q] = 0; far[f, q] = 1
    far /= far.sum(0) + 1e-9; move = np.zeros_like(P); touched = hand & (D[:, 1].max(0) > -.012)
    out_thumb = np.zeros(n, bool); out_thumb[tm] = True
    for f, (b, d, L) in enumerate(info):
        t = D[f, 1]; off = P - b - np.outer(t, d); ax = np.cross(d, nn); ax /= np.linalg.norm(ax); bend = [math.radians(x) for x in grip[f]]; at = (0, .46 * L, .73 * L); soft = .010
        ang = lambda x: sum(g * st(x, h - soft, h + soft) for g, h in zip(bend, at))
        xs = np.linspace(-.012, L + .02, 160); th = ang(xs); step = xs[1] - xs[0]; cx = np.cumsum(np.cos(th)) * step; cy = np.cumsum(np.sin(th)) * step; cx += -.012 - cx[0]; cy -= cy[0]
        tc = np.clip(t, -.012, L + .02); a_ = ang(tc); new = b + np.outer(np.interp(tc, xs, cx), d) + np.outer(np.interp(tc, xs, cy), nn) + rot(off, ax, a_)
        # ax x d must turn the finger towards the palm
        if rot(d[None], ax, np.array([.3]))[0] @ nn < 0: new = b + np.outer(np.interp(tc, xs, cx), d) + np.outer(np.interp(tc, xs, cy), nn) + rot(off, -ax, a_)
        move += (new - P) * (far[f] * touched * (t > -.012))[:, None]
    b, d, L = thumb; t = (P - b) @ d; r = np.linalg.norm(P - b - np.outer(t, d), axis=1); k = st(t, -.012, .016) * (1 - st(r, .023, .036)) * hand * (s < cut + .012); k[tm] = np.maximum(k[tm], st(t[tm], -.012, .016))
    for q in fingers: k[q] = 0
    X = P + move; ax1 = a * 1.; g1 = math.radians(46 if side == 'Right' else 30); sg = np.sign(np.cross(ax1, w) @ nn); X = b + rot(X - b, ax1 * sg, k * g1)
    d1 = rot(d[None], ax1 * sg, np.array([g1]))[0]; goal = a * .8 - w * .6; ax2 = np.cross(d1, goal); ax2 /= np.linalg.norm(ax2); j = b + d1 * L * .5; X = b + rot(X - b, ax2, k * math.radians(12)); j = b + rot((j - b)[None], ax2, np.array([math.radians(12)]))[0]
    k2 = k * st(t, L * .5 - .01, L * .5 + .01); X = j + rot(X - j, ax2, k2 * math.radians(30)); P = X
P = P[TWIN]; me.vertices.foreach_set('co', P.ravel()); me.update()
# ---- bones
NEW = {'Hips': 'Bip01 Pelvis', 'Spine02': 'Bip01 Spine', 'Spine01': 'Bip01 Spine1', 'Spine': 'Bip01 Spine2', 'neck': 'Bip01 Neck', 'Head': 'Bip01 Head'}
for s_, q in (('Left', 'L'), ('Right', 'R')):
    for x, y in (('Shoulder', 'Clavicle'), ('Arm', 'UpperArm'), ('ForeArm', 'Forearm'), ('Hand', 'Hand'), ('UpLeg', 'Thigh'), ('Leg', 'Calf'), ('Foot', 'Foot'), ('ToeBase', 'Toe0')): NEW[s_ + x] = f'Bip01 {q} {y}'
SLOT = [NEW[x] for x in ('Hips', 'Spine02', 'Spine01', 'Spine', 'neck', 'Head', 'LeftShoulder', 'LeftArm', 'LeftForeArm', 'LeftHand', 'RightShoulder', 'RightArm', 'RightForeArm', 'RightHand', 'LeftUpLeg', 'LeftLeg', 'LeftFoot', 'RightUpLeg', 'RightLeg', 'RightFoot')]
if CLIPS: # sample before anything is renamed or rescaled
    src = {b.name: b.matrix_local.to_3x3() for b in A.data.bones}; A.data.pose_position = 'POSE'; clips = {}
    for act in bpy.data.actions: print('ACTION', act.name, act.frame_range[:])
    A.animation_data_create()
    for key in ('walk', 'run'):
        act = next((x for x in bpy.data.actions if x.name.endswith(key)), None)
        if not act: raise RuntimeError('no action ' + key)
        A.animation_data.action = act
        if hasattr(A.animation_data, 'action_slot') and act.slots: A.animation_data.action_slot = act.slots[0]
        f0, f1 = act.frame_range; rate = S.render.fps; count = round((f1 - f0) / rate * 30); R, H = [], []
        for i in range(count):
            f = f0 + (f1 - f0) * i / count; S.frame_set(int(f), subframe=f - int(f)); bpy.context.view_layer.update()
            R.append([np.array((A.pose.bones[o].matrix.to_3x3().normalized() @ src[o].normalized().inverted())).tolist() for o in [k for k in NEW if NEW[k] in SLOT]]); H.append([[*A.pose.bones[o].head] for o in ('Hips', 'LeftFoot', 'RightFoot', 'LeftToeBase', 'RightToeBase')])
        clips[key] = dict(turn=R, at=H, order=[SLOT.index(NEW[k]) for k in NEW if NEW[k] in SLOT])
    A.animation_data_clear(); A.data.pose_position = 'REST'
    rest = {SLOT.index(NEW[k]): [*A.data.bones[k].head_local] for k in NEW if NEW[k] in SLOT}
    json.dump(dict(clips=clips, rest=[rest[i] for i in range(20)], knuckle=[KNUCKLE['Left'].tolist(), KNUCKLE['Right'].tolist()], palm=[PALM['Left'].tolist(), PALM['Right'].tolist()]), open(os.path.join(OUT, 'clips.json'), 'w'))
only(A); bpy.ops.object.mode_set(mode='EDIT'); eb = A.data.edit_bones
for x in ('head_end', 'headfront'): eb.remove(eb[x])
for x, y in NEW.items(): eb[x].name = y
root = eb.new('Bip01'); root.head = (0, 0, 0); root.tail = (0, 0, .1); eb['Bip01 Pelvis'].parent = root
for s_, q in (('Left', 'L'), ('Right', 'R')):
    h = eb[f'Bip01 {q} Hand']; x = eb.new(f'Bip01 {q} Finger2'); x.head = KNUCKLE[s_]; x.tail = x.head + Vector((0, 0, -.03)); x.parent = h; x.use_deform = False
    x = eb.new(f'Bip01 {q} Palm'); x.head = h.head + Vector(PALM[s_]) * .06; x.tail = x.head + Vector((0, 0, -.03)); x.parent = h; x.use_deform = False
bpy.ops.object.mode_set(mode='OBJECT')
for g in B.vertex_groups:
    if g.name in NEW: g.name = NEW[g.name]
for x in ('head_end', 'headfront'):
    if x in B.vertex_groups: B.vertex_groups.remove(B.vertex_groups[x])
# ---- light copies
def clone(o, name):
    c = o.copy(); c.data = o.data.copy(); c.name = name; S.collection.objects.link(c); return c
def apply(o):
    only(o)
    for m in list(o.modifiers):
        if m.type == 'ARMATURE': o.modifiers.remove(m)
        else: bpy.ops.object.modifier_apply(modifier=m.name)
for o in [B] + CLOTH:
    for m in list(o.modifiers):
        if m.type == 'ARMATURE': o.modifiers.remove(m)
def lighten(o, tris):
    m = o.modifiers.new('d', 'DECIMATE'); m.ratio = min(1, tris / sum(len(p.vertices) - 2 for p in o.data.polygons)); m.use_collapse_triangulate = True; apply(o)
def unwrap(o, angle, boost=None):
    d = o.data
    while d.uv_layers: d.uv_layers.remove(d.uv_layers[0])
    d.uv_layers.new(name='UVMap'); only(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.smart_project(angle_limit=math.radians(angle), island_margin=.0015); bpy.ops.object.mode_set(mode='OBJECT')
    if boost:
        uv = d.uv_layers[0].data
        for p in d.polygons:
            if boost(p.center):
                for l in p.loop_indices: uv[l].uv *= 1.8
    bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.uv.select_all(action='SELECT'); bpy.ops.uv.pack_islands(rotate=True, margin=.002); bpy.ops.object.mode_set(mode='OBJECT')
if me.has_custom_normals: pass
low = clone(B, 'low'); only(low)
if low.data.has_custom_normals: bpy.ops.mesh.customdata_custom_splitnormals_clear()
bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); bpy.ops.mesh.remove_doubles(threshold=.00002); bpy.ops.object.mode_set(mode='OBJECT')
lighten(low, 27000); hz = P[:, 2].max(); face_low = .855 * hz
unwrap(low, 62, lambda c: c.z > face_low and c.y < -.02 and abs(c.x) < .09)
cl = None
if CLOTH:
    copies = []
    for o in CLOTH:
        c = clone(o, 'c_' + o.name); [c.modifiers.remove(m) for m in list(c.modifiers) if m.type == 'SUBSURF']; apply(c); lighten(c, 3600 if o.name == 'scarf' else 2600); copies.append(c)
    only(*copies)
    if len(copies) > 1: bpy.ops.object.join()
    cl = bpy.context.view_layer.objects.active; cl.name = 'cloth'; unwrap(cl, 66)
for o in (low, cl):
    if o:
        o.data.materials.clear(); only(o); bpy.ops.object.shade_smooth()
# ---- bake
S.render.engine = 'CYCLES'; pr = bpy.context.preferences.addons['cycles'].preferences; pr.compute_device_type = 'OPTIX'; pr.get_devices()
for d in pr.devices: d.use = d.type == 'OPTIX'
S.cycles.device = 'GPU'; S.cycles.use_denoising = False
def emission(mat, what):
    """Shows one input of the material as plain light, so that it can be baked without any shading."""
    nt = mat.node_tree; bs = next(x for x in nt.nodes if x.type == 'BSDF_PRINCIPLED'); out = next(x for x in nt.nodes if x.type == 'OUTPUT_MATERIAL'); em = nt.nodes.new('ShaderNodeEmission'); sock = bs.inputs[what]
    if sock.is_linked: nt.links.new(sock.links[0].from_socket, em.inputs[0])
    else:
        v = sock.default_value; em.inputs[0].default_value = (v, v, v, 1) if isinstance(v, float) else v
    nt.links.new(em.outputs[0], out.inputs['Surface']); return lambda: (nt.links.new(bs.outputs[0], out.inputs['Surface']), nt.nodes.remove(em))
def bake(target, highs, size, kind, what=None, samples=4):
    im = bpy.data.images.new('b', size, size, float_buffer=kind != 'NORMAL'); im.colorspace_settings.name = 'Non-Color'; mt = bpy.data.materials.new('t'); mt.use_nodes = True; nd = mt.node_tree.nodes.new('ShaderNodeTexImage'); nd.image = im; mt.node_tree.nodes.active = nd; target.data.materials.clear(); target.data.materials.append(mt)
    undo = [emission(o.data.materials[0], what) for o in highs] if what else []
    for o in S.objects: o.hide_render = not (o in highs or o is target or (kind == 'AO' and o in [B] + CLOTH))
    only(*highs, target); S.cycles.samples = samples; S.render.bake.use_selected_to_active = True; S.render.bake.cage_extrusion = .006; S.render.bake.max_ray_distance = .016; S.render.bake.margin = 6
    if kind == 'NORMAL': S.render.bake.normal_g = 'NEG_Y' # the engine reads green the other way up
    bpy.ops.object.bake(type=kind)
    for u in undo: u()
    q = np.empty(size * size * 4, np.float32); im.pixels.foreach_get(q); bpy.data.images.remove(im); target.data.materials.clear(); return q.reshape(size, size, 4)
def tga(path, px):
    px = (np.clip(px, 0, 1) * 255 + .5).astype(np.uint8); h, w, c = px.shape; px = px[..., [2, 1, 0] + ([3] if c == 4 else [])]
    import struct; open(path, 'wb').write(struct.pack('<BBBHHBHHHHBB', 0, 0, 2, 0, 0, 0, 0, 0, w, h, c * 8, 8 if c == 4 else 0) + px.tobytes())
srgb = lambda x: np.where(x <= .0031308, x * 12.92, 1.055 * np.maximum(x, 1e-6) ** (1 / 2.4) - .055)
if S.world is None: S.world = bpy.data.worlds.new('w')
S.world.light_settings.distance = .12
for o, highs, size, tag in ((low, [B], 2048, 'body'), (cl, CLOTH, 1024, 'cloth')):
    if not o: continue
    c = bake(o, highs, size, 'EMIT', 'Base Color')[..., :3]; r = bake(o, highs, size, 'EMIT', 'Roughness')[..., :1]; ao = bake(o, highs, size, 'AO', samples=48)[..., :1]; nm = bake(o, highs, size, 'NORMAL')[..., :3]
    tga(os.path.join(OUT, f'T_{NAME}_{tag}_D.tga'), np.concatenate([srgb(c * (.45 + .55 * np.clip(ao, 0, 1))), r], -1)); tga(os.path.join(OUT, f'T_{NAME}_{tag}_N.tga'), nm); print('BAKED', NAME, tag, 'colour %.3f rough %.2f ao %.2f' % (c[c.sum(-1) > 0].mean(), r[r > 0].mean(), ao.mean()))
# ---- weights for the cloth: taken from the body under it, then smoothed; a hat only follows the head
if cl:
    from mathutils.kdtree import KDTree
    tree = KDTree(len(low.data.vertices)); LV = low.data.vertices
    for v in LV: tree.insert(v.co, v.index)
    tree.balance(); names = [g.name for g in low.vertex_groups]; keep = [i for i, x in enumerate(names) if x in ('Bip01 Spine2', 'Bip01 Spine1', 'Bip01 Neck', 'Bip01 Head')]; V = cl.data.vertices; M = np.zeros((len(V), len(names)))
    for v in V:
        for co, i, d in tree.find_n(v.co, 12):
            for g in LV[i].groups:
                if g.group in keep: M[v.index, g.group] += g.weight / (d + .01)
    M += 1e-9 * (np.arange(len(names)) == names.index('Bip01 Neck')); M /= M.sum(1, keepdims=True); e = np.empty(len(cl.data.edges) * 2, int); cl.data.edges.foreach_get('vertices', e); e = e.reshape(-1, 2); deg = np.bincount(e.ravel(), minlength=len(V))[:, None] + 1
    for _ in range(14):
        q = M.copy(); np.add.at(q, e[:, 0], M[e[:, 1]]); np.add.at(q, e[:, 1], M[e[:, 0]]); M = q / deg
    hat = np.array([v.co.z for v in V]) > .925 * hz
    if any(o.name == 'cap' for o in CLOTH): M[hat] = np.arange(len(names)) == names.index('Bip01 Head')
    cl.vertex_groups.clear()
    for i, x in enumerate(names):
        g = cl.vertex_groups.new(name=x)
        for j in np.nonzero(M[:, i] > .01)[0]: g.add([int(j)], float(M[j, i]), 'REPLACE')
for o, tag in ((low, 'body'), (cl, 'cloth')):
    if o: o.data.materials.clear(); o.data.materials.append(bpy.data.materials.new(tag))
only(*([cl] if cl else []), low)
if cl: bpy.ops.object.join()
low.name = 'SK_' + NAME; bpy.ops.object.vertex_group_limit_total(limit=4); bpy.ops.object.vertex_group_normalize_all(lock_active=False)
for a_ in [x.name for x in low.data.attributes if x.name in ('legs', 'boot', 'head', 'vest', 'hands', 'clean', 'hgt', 'rest')]: low.data.attributes.remove(low.data.attributes[a_])
for o in [B] + CLOTH: bpy.data.objects.remove(o)
for o in (low, A): o.data.transform(Matrix.Scale(100, 4))
A.name = 'Skeleton'; low.parent = A; low.modifiers.new('a', 'ARMATURE').object = A; S.unit_settings.system = 'METRIC'; S.unit_settings.scale_length = .01
count = sum(len(p.vertices) - 2 for p in low.data.polygons), len(low.data.vertices)
# Opened again before the export: bones scaled by script are otherwise written at their old size.
low.hide_render = False; bpy.ops.wm.save_as_mainfile(filepath=os.path.join(OUT, NAME + '.blend')); bpy.ops.wm.open_mainfile(filepath=os.path.join(OUT, NAME + '.blend')); S = bpy.context.scene; only(bpy.data.objects['SK_' + NAME], bpy.data.objects['Skeleton'])
bpy.ops.export_scene.fbx(filepath=os.path.join(OUT, 'SK_%s.fbx' % NAME), use_selection=True, apply_unit_scale=True, global_scale=1, axis_forward='-Y', axis_up='Z', mesh_smooth_type='FACE', use_tspace=False, add_leaf_bones=False, path_mode='STRIP', object_types={'ARMATURE', 'MESH'}, bake_anim=False)
print('SOLDIER', NAME, 'triangles', count[0], 'vertices', count[1])
