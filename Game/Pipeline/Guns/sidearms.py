"""The starting pistols, for viewmodels.py: where each part sits, which bone moves it, and the
marks painted out. Slot 2 is the one everybody starts with; 21, 22 and 23 are Marksman, Snap and
Night watch. All four share one pair of hands and one set of motions."""
import bpy, math
import numpy as np
from mathutils import Matrix
DUTY = '60a8cea2656640f3b4e0968650a2167b'
MAG, SUB, SOC, CAN = 'cabde59f5cf24effaf80536e35d04e95', '7e635c86995b4d27b76bfe3bb45e4bc1', 'e4016383d3cf434484f2db9a4ea600f1', 'e96a019757a6440390edfef888f0867e'
DROPPED = {'base', 'slide', 'slidecatch', 'trigger', 'hammer', 'bullet', 'bullet2', 'clip'}
SIT = {'2': (0, 0, 0), '21': (0, 0, 0), '22': (0, 0, 0), '23': (0, 0, 0)}  # nudges each gun in the hand
def pix(im): return np.array(im.pixels[:], dtype=np.float32).reshape(im.size[1], im.size[0], 4)[::-1].copy()
def put(im, a): im.pixels = a[::-1].ravel().tolist(); im.update()
def maps(m):
    out = {}
    for l in m.node_tree.links:
        im = getattr(l.from_node, 'image', None)
        if im:
            s, b = l.to_socket.name, l.to_node.bl_idname
            k = 'C' if s == 'Base Color' else 'N' if b == 'ShaderNodeNormalMap' else 'R' if b == 'ShaderNodeSeparateColor' or s == 'Roughness' else None
            if k: out.setdefault(k, im)
    return out
def wipe(a, rects):  # each row is carried across from the clean surface on both sides
    for x0, x1, y0, y1 in rects:
        L = a[y0:y1, x0 - 3:x0].mean(1, keepdims=True); R = a[y0:y1, x1:x1 + 3].mean(1, keepdims=True); t = np.linspace(0, 1, x1 - x0)[None, :, None]; a[y0:y1, x0:x1] = L * (1 - t) + R * t
def flat(a, rects, bands=()):
    n = np.array([.5, .5, 1, 1], dtype=np.float32)
    for x0, x1, y0, y1 in rects: a[y0:y1, x0:x1] = n
    Y, X = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    for ax, ay, bx, by, w in bands:
        d = np.array([bx - ax, by - ay], float); L = np.hypot(*d); d /= L; u = (X - ax) * d[0] + (Y - ay) * d[1]; v = abs((Y - ay) * d[0] - (X - ax) * d[1]); a[(u > 0) & (u < L) & (v < w)] = n
def tint(a, gain, add=(0, 0, 0)): a[..., :3] = np.clip(a[..., :3] * np.array(gain) + np.array(add), 0, 1)
def simple(name, C, N, R):
    m = bpy.data.materials.new(name); m.use_nodes = True; T = m.node_tree; b = T.nodes['Principled BSDF']
    def im(i, data):
        n = T.nodes.new('ShaderNodeTexImage'); n.image = i
        if data: i.colorspace_settings.name = 'Non-Color'
        return n
    T.links.new(im(C, False).outputs[0], b.inputs['Base Color']); n = T.nodes.new('ShaderNodeNormalMap'); T.links.new(im(N, True).outputs[0], n.inputs['Color']); T.links.new(n.outputs[0], b.inputs['Normal'])
    s = T.nodes.new('ShaderNodeSeparateColor'); T.links.new(im(R, True).outputs[0], s.inputs[0]); T.links.new(s.outputs[1], b.inputs['Roughness']); T.links.new(s.outputs[2], b.inputs['Metallic']); return m
def new(name, a, data=False):
    i = bpy.data.images.new(name, a.shape[1], a.shape[0]); i.colorspace_settings.name = 'Non-Color' if data else 'sRGB'; put(i, a); i.pack(); return i
def frame(forward, left, at, k, slot):  # rows give our X, Y and Z in the source's axes
    M = Matrix((forward, left, (0, 0, 1))).to_4x4(); return Matrix.Translation(SIT[slot]) @ Matrix.Scale(k, 4) @ M @ Matrix.Translation([-x for x in at])
def fit(slot, load):
    out = []; add = lambda o, G, bone: out.append((o, G @ o.matrix_world, bone))
    if slot == '2':
        gun, _ = load(DUTY); G = frame((0, 1, 0), (-1, 0, 0), (0, .95, 7.95), 1.04, slot); keep = []
        for o in gun:  # the red dot sight and what the closed gun hides stay behind
            if o.type != 'MESH': continue
            if o.data.materials[0].name != 'Material' or o.name.startswith(('Bullet', 'Case', 'Cartridge', 'Magazine Coil', 'Firing', 'Extractor Spring')): bpy.data.objects.remove(o)
            else: keep.append(o)
        S = maps(keep[0].data.materials[0]); gloss = next(l.from_node.image for l in keep[0].data.materials[0].node_tree.links if l.to_socket.name == 'Roughness')
        words = [(290, 392, 650, 678), (906, 920, 256, 296), (780, 797, 726, 772), (250, 290, 890, 908)]
        a, n, r = pix(S['C']), pix(S['N']), pix(gloss); wipe(a, words); wipe(r, words); flat(n, words)
        Y, X = np.mgrid[0:1024, 0:1024]; n[(X - 125) ** 2 + (Y - 573) ** 2 < 23 ** 2] = (.5, .5, 1, 1)
        n[126:162, 80:154] = n[166:202, 80:154]; n[300:380, 408:436] = n[300:380, 376:404]  # stippling over the name on the grip
        l = a[..., :3].mean(-1); white = l > .70; paint = np.clip((l - .16) / .2, 0, 1); rough = 1 - r[..., 3]; ao = pix(S['R'])[..., 0]
        if rough.mean() > .5: rough = 1 - rough
        def finish(name, tone, worn, metal, lo, hi, N):  # painted surfaces take the new tone and keep their wear; bare black parts stay as they are
            c = np.empty_like(a); k = np.clip(l / .5, .55, 1.5) ** worn; g = paint * k; dark = np.clip(l, .05, .2)
            for i in range(3): c[..., i] = np.where(white, .8, tone[i] * g + dark * (1 - paint))
            c[..., 3] = 1; q = np.dstack([ao, np.clip(lo + (rough - rough.mean()) * .9 + (1 - paint) * .02, .22, hi), np.where(white, 0, metal * paint + .75 * (1 - paint)), np.ones_like(l)])
            return simple(name, new(name + 'c', c), N, new(name + 'r', q, True))
        N = new('dutyn', n, True); slide = finish('duty_slide', (.36, .37, .385), 1.2, .85, .44, .7, N); body = finish('duty_frame', (.135, .137, .142), 1.0, 0, .60, .85, N); mag = finish('duty_mag', (.17, .17, .18), 1.0, .5, .42, .7, N)
        for o in keep:
            up = o.name.startswith(('Slide_', 'Slide Cap', 'Front', 'Rear', 'Adjustable', 'Extractor')); mg = o.name.startswith('Magazine') and 'Catch' not in o.name
            o.data.materials[0] = body if o.name.startswith(('Grip', 'Magazine Floor', 'Frame Cap')) else mag if mg else slide; add(o, G, 'clip' if mg else 'slide' if up else 'base')
    elif slot == '21':
        gun, _ = load(MAG); G = frame((0, -1, 0), (1, 0, 0), (0, 5.7, 19.7), .97, slot)
        gun = [o for o in gun if o.type == 'MESH' and 'Bullet' not in o.data.materials[0].name]; mats = {m.name.split('.')[0]: m for o in gun for m in o.data.materials}
        S, B, M = (maps(mats[k]) for k in ('Slide', 'MainBody', 'Magazine'))
        words = [(250, 290, 272, 462), (304, 340, 184, 368), (408, 432, 540, 608), (393, 418, 643, 714)]; a, n = pix(S['C']), pix(S['N']); wipe(a, words); flat(n, words); tint(a, (.80, .80, .82))
        slide = simple('marks_slide', new('a', a), new('b', n, True), S['R'])
        a, n, r = pix(B['C']), pix(B['N']), pix(B['R']); Y, X = np.mgrid[0:1024, 0:1024]; wipe(a, [(127, 148, 212, 312)]); flat(n, [(127, 148, 212, 312)])
        for cy in (420, 686):
            d = (X - 800) ** 2 + (Y - cy) ** 2 < 31 ** 2; a[d, :3] = (.30, .30, .31); n[d] = (.5, .5, 1, 1); r[d] = (1, .6, 0, 1)
        tint(a, (.52, .52, .55)); body = simple('marks_body', new('c', a), new('d', n, True), new('h', r, True)); mag = simple('marks_mag', M['C'], M['N'], M['R'])
        for o in gun:
            k = o.data.materials[0].name.split('.')[0]; o.data.materials[0] = {'Slide': slide, 'MainBody': body, 'Magazine': mag}[k]
            add(o, G, 'clip' if k == 'Magazine' else 'slide' if k == 'Slide' and not o.name.startswith(('Barrel', 'FrontSight')) else 'base')
    elif slot == '22':
        gun, _ = load(SUB); gun = [o for o in gun if o.type == 'MESH']; G = frame((0, 1, 0), (-1, 0, 0), (0, -.35, -3.9), 1, slot); S = maps(gun[0].data.materials[0]); n = pix(S['N'])
        flat(n, [(44, 88, 14, 37), (213, 267, 18, 38), (256, 317, 88, 111), (107, 225, 92, 111), (137, 207, 151, 169), (172, 398, 487, 505), (156, 208, 467, 485), (569, 611, 112, 161), (527, 579, 865, 912), (262, 324, 869, 904), (869, 889, 239, 306)], [(36, 362, 127, 404, 10), (376, 366, 473, 319, 11)])
        r = pix(S['R']); g = r[..., :3].max(-1); one = lambda metal, lo: np.dstack([np.ones_like(g), np.clip(g, lo, 1), np.full_like(g, metal), np.ones_like(g)]); N = new('b', n, True); a = pix(S['C']); f = a.copy(); tint(a, (1.25, 1.25, 1.3), (.03, .03, .032))
        red = f[..., 0] > .6; l = f[..., :3].mean(-1, keepdims=True); f[..., :3] = np.where(red[..., None], f[..., :3], np.clip(l * .9, 0, .2) + np.array([.36, .30, .215]))
        slide = simple('snap_slide', new('a', a), N, new('e', one(.55, .34), True)); body = simple('snap_frame', new('c', f), N, new('f', one(0, .52), True))
        for o in gun:
            n_ = o.name; up = n_.startswith(('xd_slide', 'xd_barrel')); mg = n_.startswith(('xd_mag', 'xd_rounds')); o.data.materials[0] = body if n_.startswith(('xd_frame', 'xd_grip')) else slide; add(o, G, 'clip' if mg else 'slide' if n_.startswith('xd_slide') else 'base')
    else:
        gun, _ = load(SOC); gun = [o for o in gun if o.type == 'MESH']; G = frame((0, -1, 0), (1, 0, 0), (.15, 19.3, -5.3), .93, slot); S = maps(gun[0].data.materials[0])
        words = [(36, 62, 56, 226), (121, 147, 30, 221), (25, 39, 335, 387), (145, 159, 327, 379), (217, 240, 767, 783), (212, 238, 858, 876)]; a, n, r = pix(S['C']), pix(S['N']), pix(S['R']); wipe(a, words); wipe(r, words); flat(n, words + [(373, 398, 392, 463), (467, 491, 394, 457)]); tint(a, (1.1, 1.1, 1.15), (.035, .036, .04))
        m = simple('watch_gun', new('a', a), new('b', n, True), new('e', r, True)); PART = {'001': None}
        for o in gun:
            i = o.name.split('.')[-1] if '.' in o.name else '000'; o.data.materials[0] = m
            if i == '007': continue  # the big light under the barrel
            add(o, G, 'slide' if i == '009' else 'clip' if i == '006' else 'base')
        P = [o.matrix_world @ v.co for o in gun if '.' not in o.name for v in o.data.vertices]; tip = [p for p in P if p.y < min(q.y for q in P) + .3]; cx, cz = (sum((max(p[k] for p in tip), min(p[k] for p in tip))) / 2 for k in (0, 2)); front = min(p.y for p in tip)
        can, _ = load(CAN); c = next(o for o in can if o.type == 'MESH' and o.name.startswith('ATS4_low')); s = .0056; T = maps(c.data.materials[0]); a = pix(T['C']); tint(a, (1, 1, 1.03), (.02, .02, .022)); c.data.materials[0] = simple('watch_can', new('g', a), T['N'], T['R'])
        out.append((c, G @ Matrix.Translation((cx, front + 1.2 - 1594.7 * s, cz)) @ Matrix.Scale(s, 4) @ Matrix.Translation((0, 0, -813.3)) @ c.matrix_world, 'base'))
        for o in can:
            if o is not c: bpy.data.objects.remove(o)
    return out, DROPPED
