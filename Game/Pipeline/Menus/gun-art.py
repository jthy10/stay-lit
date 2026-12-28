"""Side views of the game's own weapon meshes for the crate and loadout cards.

    python gun-art.py <Content/Ward> <output folder>

Needs numpy only; Blender's bundled Python works. Reads the same .bin files as Read() in Ward.cpp.
"""
import struct, sys, zlib
import numpy as np

def read(path):
    data = open(path, 'rb').read(); at = 0; out = []; joints = {}
    def ints(n):
        nonlocal at
        v = struct.unpack_from('<%di' % n, data, at); at += 4 * n; return v
    while at < len(data):
        op = ints(1)[0]
        if op == 1:
            layer, bone = ints(2); tint = np.frombuffer(data, 'u1', 3, at) / 255.; at += 4
            count = ints(1)[0]; v = np.frombuffer(data, '<f4', count * 8, at).reshape(-1, 8); at += count * 32
            n = ints(1)[0]; i = np.frombuffer(data, '<i4', n, at).reshape(-1, 3); at += n * 4
            out.append((layer, tint, v, i))
        elif op == 2: at += 32
        elif op == 3: at += 24
        elif op == 4: at += 20; n = ints(1)[0]; at += n
        elif op == 5: ints(1); at += 12
        else: break
    return out

def png(path, img):
    h, w = img.shape[:2]; raw = b''.join(b'\0' + img[y].tobytes() for y in range(h))
    chunk = lambda t, d: struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d))
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))

def draw(parts, across, up, depth, width, height, pad=.04, ss=2, skip=()):
    W, H = width * ss, height * ss
    pts = np.concatenate([p[2][:, :3] for p in parts if p[0] not in skip and len(p[3])])
    a, u = pts @ across, pts @ up
    k = min(W * (1 - 2 * pad) / np.ptp(a), H * (1 - 2 * pad) / np.ptp(u)); ca, cu = (a.max() + a.min()) / 2, (u.max() + u.min()) / 2
    z = np.full((H, W), -1e9); rgb = np.zeros((H, W, 3)); cover = np.zeros((H, W))
    key, rim = np.array([-.25, .55, .8]), np.array([.9, .1, -.15]); key /= np.linalg.norm(key); rim /= np.linalg.norm(rim)
    for layer, tint, v, idx in parts:
        if layer in skip: continue
        X = (v[:, :3] @ across - ca) * k + W / 2; Y = H / 2 - (v[:, :3] @ up - cu) * k; D = v[:, :3] @ depth
        N = np.stack([v[:, 3:6] @ across, v[:, 3:6] @ depth, v[:, 3:6] @ up], 1)
        base = .34 + .4 * tint
        for t in idx:
            x, y = X[t], Y[t]; x0, x1 = max(int(x.min()), 0), min(int(x.max()) + 2, W); y0, y1 = max(int(y.min()), 0), min(int(y.max()) + 2, H)
            if x1 <= x0 or y1 <= y0: continue
            den = (y[1] - y[2]) * (x[0] - x[2]) + (x[2] - x[1]) * (y[0] - y[2])
            if abs(den) < 1e-9: continue
            gx, gy = np.meshgrid(np.arange(x0, x1) + .5, np.arange(y0, y1) + .5)
            p = ((y[1] - y[2]) * (gx - x[2]) + (x[2] - x[1]) * (gy - y[2])) / den; q = ((y[2] - y[0]) * (gx - x[2]) + (x[0] - x[2]) * (gy - y[2])) / den; r = 1 - p - q
            d = p * D[t[0]] + q * D[t[1]] + r * D[t[2]]; old = z[y0:y1, x0:x1]; hit = (p >= -.01) & (q >= -.01) & (r >= -.01) & (d > old)
            if not hit.any(): continue
            n = p[..., None] * N[t[0]] + q[..., None] * N[t[1]] + r[..., None] * N[t[2]]; n /= np.linalg.norm(n, axis=2, keepdims=True) + 1e-9
            light = .30 + .85 * np.clip(n @ key, 0, 1) + .5 * np.clip(n @ rim, 0, 1) ** 2 + .5 * np.clip(n @ key, 0, 1) ** 18
            old[hit] = d[hit]; rgb[y0:y1, x0:x1][hit] = (light[..., None] * base)[hit]; cover[y0:y1, x0:x1][hit] = 1
    # A dark crease wherever the depth jumps, so shapes read at card size.
    solid = np.where(cover > 0, z, np.nan); jump = np.zeros_like(cover)
    for ax in (0, 1): jump = np.maximum(jump, np.nan_to_num(np.abs(np.diff(solid, axis=ax, prepend=np.nan)), nan=0) > .9)
    rgb *= (1 - .45 * jump)[..., None]
    box = lambda m: m.reshape(height, ss, width, ss, *m.shape[2:]).mean((1, 3))
    c = box(cover); col = box(rgb) / np.maximum(c, 1e-6)[..., None]; col = np.clip(col, 0, 1) ** (1 / 1.5)
    return (np.dstack([col, c]) * 255).round().astype('u1')

if __name__ == '__main__':
    ward, out = sys.argv[1:3]; A, U, D = np.eye(3)[0], np.eye(3)[2], np.eye(3)[1]
    for slot in map(int, sys.argv[3].split(',')) if len(sys.argv) > 3 else (0, 2, 3, 4, 5):
        png('%s/gun%d.png' % (out, slot), draw(read('%s/Carry%d.bin' % (ward, slot)), A, U, D, 640, 260))
