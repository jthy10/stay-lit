"""Pictures for the first-person arms, made from the bodies' own (Pipeline/Cast): seen from 40 cm the hands were too smooth and too orange
for the face they belong to, and the cloth too flat. Colours follow the face, pores and folds are deeper. Alpha stays the roughness.
blender -b --factory-startup -P arms_tex.py -- <folder with T_<who>_body_D/_N and _skin_D.tga> <out>"""
import os, sys
import numpy as np
SRC, OUT = sys.argv[sys.argv.index('--') + 1:][:2]; os.makedirs(OUT, exist_ok=True)
def load(n):
    d = np.fromfile(os.path.join(SRC, n), np.uint8); w, h, c = int(d[12]) | int(d[13]) << 8, int(d[14]) | int(d[15]) << 8, d[16] // 8; assert d[2] == 2, n
    p = d[18 + d[0]:18 + d[0] + w * h * int(c)].reshape(h, w, c); return (p if d[17] & 32 else p[::-1]).astype(np.float32) / 255 # blue green red, first line on top
def save(n, p):
    h, w, c = p.shape; head = np.zeros(18, np.uint8); head[2] = 2; head[12:18] = w & 255, w >> 8, h & 255, h >> 8, c * 8, 32 | (8 if c == 4 else 0)
    with open(os.path.join(OUT, n), 'wb') as f: f.write(head.tobytes()); f.write((np.clip(p, 0, 1) * 255 + .5).astype(np.uint8).tobytes())
def blur(p, r): # a box, twice
    for _ in range(2):
        for ax in (0, 1):
            q = np.concatenate([np.repeat(np.take(p, [0], ax), r + 1, ax), p, np.repeat(np.take(p, [-1], ax), r, ax)], ax).cumsum(ax, dtype=np.float64); n = p.shape[ax]
            p = ((np.take(q, range(2 * r + 1, 2 * r + 1 + n), ax) - np.take(q, range(0, n), ax)) / (2 * r + 1)).astype(np.float32)
    return p
for who, tone, deep in (('Fields', .86, 1.9), ('Tompkins', 1.0, 1.35)):
    D, N, S = load('T_%s_body_D.tga' % who), load('T_%s_body_N.tga' % who), load('T_%s_skin_D.tga' % who); h, w = D.shape[:2]; y, x = np.mgrid[0:h, 0:w] / float(h)
    side = np.minimum(x, 1 - x); hand = (y > .832) & (side < .25); sleeve = (y > .43) & (y < .828) & (side < .285)
    face = np.median(S[int(.40 * h):int(.47 * h), int(.27 * w):int(.35 * w), :3].reshape(-1, 3), 0); c = D[..., :3]; low = blur(c, 26) + 1e-3; fine = c.mean(2, keepdims=True) / low.mean(2, keepdims=True) # light and dark only: colour pushed as far turns the nails blue
    if who == 'Fields': mean = np.median(c[hand], 0); skin = face * tone * (low / mean) ** .55 * fine ** deep
    else: skin = low * fine ** deep # the light palms and dark backs are right as they are
    soft = blur(c, 9) + 1e-3; out = D.copy(); out[..., :3] = np.where(hand[..., None], skin, np.where(sleeve[..., None], soft * (c / soft) ** 1.5, c)); save('T_Arms_%s_D.tga' % who, out)
    n = N[..., :3] * 2 - 1; k = np.where(hand, 1.7, np.where(sleeve, 1.7, 1.))[..., None]; n[..., 1:] *= k; n /= np.linalg.norm(n, axis=2, keepdims=True) + 1e-6; m = N.copy(); m[..., :3] = n * .5 + .5; save('T_Arms_%s_N.tga' % who, m)
    print('ARMS PICTURE', who, 'face', np.round(face[::-1] * 255), 'hand before', np.round(np.median(c[hand], 0)[::-1] * 255), 'after', np.round(np.median(out[hand][:, :3], 0)[::-1] * 255)); sys.stdout.flush()
