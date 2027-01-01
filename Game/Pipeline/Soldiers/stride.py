"""Cuts the survivors' walk, run and sprint out of real motion capture and fits them to how people really move at the
speeds of this game. Replaces Soldier_* clips in Content/Ward/Mocap.bin; the infected keep theirs.
    python -I stride.py ../Infected/mocap.py STYLE_DIR CMU_DIR ACCAD_DIR clips.json Mocap.bin
Each clip is one full stride (left foot down to left foot down) in 48 even steps, so the game can play it by distance.
Targets: Weyand-type fits of 40 runners, steps/s = .31 v + 1.58 and contact = .78 v^-.89 (PMC7595692), swing knee and
hip angles at 2.5-4.5 m/s (PMC5426356), trunk lean 8 to 15 degrees (arXiv 1909.03687)."""
import sys, json, struct
import numpy as np
MP, ST, CM, AC, CJ, BIN = sys.argv[1:7]; sys.argv = ['mocap.py', ST, CM, 'x']
exec(open(MP).read().split('# kinds: 0 shamble')[0].replace('step=max(1,round(fps/30))', 'step=max(1,round(fps/120))'))
SACC = ['root', 'lowerback', 'upperback', 'thorax', 'neck', 'head', 'lshoulderjoint', 'lhumerus', 'lradius', 'lhand', 'rshoulderjoint', 'rhumerus', 'rradius', 'rhand', 'lfemur', 'ltibia', 'lfoot', 'rfemur', 'rtibia', 'rfoot']
ANKLE, N, LEG = .178, 48, 88. # height of the ankle joint in these boots, steps in a stride, a survivor's leg in cm
Z = json.load(open(CJ)); REST = np.array(Z['rest']) @ np.array([[0, -1, 0], [-1, 0, 0], [0, 0, 1.]]).T
SIZE = np.linalg.norm(REST[15] - REST[14]) + np.linalg.norm(REST[16] - REST[15]); REST = REST / SIZE
TH, CA = np.linalg.norm(REST[15] - REST[14]), np.linalg.norm(REST[16] - REST[15]); SIDE = ((14, 15, 16), (17, 18, 19))
def rot(q, v):
    v = np.broadcast_to(np.asarray(v, float), q.shape[:-1] + (3,)); u, w = q[..., :3], q[..., 3:]; t = 2 * np.cross(u, v); return v + w * t + np.cross(u, t)
def mul(a, b):
    return np.concatenate([a[..., 3:] * b[..., :3] + b[..., 3:] * a[..., :3] + np.cross(a[..., :3], b[..., :3]), a[..., 3:] * b[..., 3:] - (a[..., :3] * b[..., :3]).sum(-1, keepdims=True)], -1)
def arc(a, b): # the shortest turn from a to b
    a = a / np.linalg.norm(a, axis=-1, keepdims=True); b = b / np.linalg.norm(b, axis=-1, keepdims=True); q = np.concatenate([np.cross(a, b), 1 + (a * b).sum(-1, keepdims=True)], -1); return q / np.linalg.norm(q, axis=-1, keepdims=True)
def spin(axis, deg):
    a = np.radians(np.asarray(deg, float))[..., None] / 2; return np.concatenate([np.sin(a) * np.asarray(axis, float), np.cos(a)], -1)
def legs(Q, off): # hip, knee, ankle, toe of both legs on a survivor's own bones
    out = []
    for t, k, f in SIDE:
        h = off + rot(Q[:, 0], REST[t] - REST[0]); n = h + rot(Q[:, t], (0, 0, -TH)); a = n + rot(Q[:, k], (0, 0, -CA)); out.append((h, n, a, a + rot(Q[:, f], (.17, 0, -.12))))
    return out
def reach(Q, off, s, goal, soft=.985, front=.02): # moves an ankle to goal and keeps the plane the knee bends in. front: how firmly the knee points ahead; too little and a nearly straight leg bends backwards
    t, k, f = SIDE[s]; h, n, a, _ = legs(Q, off)[s]; way = goal - h; d = np.linalg.norm(way, axis=1, keepdims=True); way = way / d; d = np.clip(d, .25, (TH + CA) * soft)
    bend = n - h; bend = bend - way * (bend * way).sum(1, keepdims=True) + np.array([front, 0, 0]); bend = bend - way * (bend * way).sum(1, keepdims=True); bend /= np.linalg.norm(bend, axis=1, keepdims=True)
    x = (TH * TH - CA * CA + d * d) / (2 * d); knee = h + way * x + bend * np.sqrt(np.maximum(0, TH * TH - x * x)); foot = h + way * d
    Q[:, t] = mul(arc(n - h, knee - h), Q[:, t]); Q[:, k] = mul(arc(a - n, foot - knee), Q[:, k])
def wave(x, m): # evens a loop out to its first m harmonics
    F = np.fft.rfft(x, axis=0); F[m + 1:] = 0; return np.fft.irfft(F, len(x), axis=0)
def even(Q): return Q / np.linalg.norm(Q, axis=-1, keepdims=True)
def mirror(Q, off):
    swap = [0, 1, 2, 3, 4, 5, 10, 11, 12, 13, 6, 7, 8, 9, 17, 18, 19, 14, 15, 16]; return Q[:, swap] * np.array([-1, 1, -1, 1.]), off * np.array([1, -1, 1.])
def cut(path, names, lo, hi, a=0, b=None, best='fast', fps=120, back=False):
    """One stride, taken where the pose comes back to itself, closed, straightened, resampled and averaged with its mirror image.
    back: someone walking backwards, turned around in time, so it reads as forwards; the game plays it the other way."""
    g, p = load(path, names, (a, b)); q = quat(g); q = q * np.where((q * np.roll(q, 1, 0)).sum(-1, keepdims=True) < 0, 1, 1)
    if back: q, p = q[::-1].copy(), p[::-1].copy()
    for i in range(1, len(q)): q[i] = np.where((q[i] * q[i - 1]).sum(-1, keepdims=True) < 0, -q[i], q[i])
    w = np.ones(20); w[[14, 15, 17, 18]] = 4; w[[0, 16, 19]] = 2; top = (9e9,)
    pace = np.linalg.norm(p[-1 if len(p) < 200 else len(p) // 2, 0, :2] - p[0, 0, :2])
    for lag in range(int(lo * fps), int(hi * fps) + 1):
        for s in range(4, len(q) - lag - 4, 2):
            e = s + lag; c = ((1 - np.abs((q[s] * q[e]).sum(-1))) * w).sum() * 6; v = np.linalg.norm(p[e, 0, :2] - p[s, 0, :2]) / lag * fps # legs a second
            c -= v * .22 if best == 'fast' else 0
            if v > .4 and c < top[0]: top = (c, s, e, v)
    c, s, e, v = top; n = e - s; Q, P = q[s:e + 1].copy(), p[s:e + 1, 0].copy(); d = P[-1, :2] - P[0, :2]; dist = np.linalg.norm(d); f = np.linspace(0, 1, n + 1)[:, None]
    P[:, :2] -= P[0, :2] + d * f; P[:, 2] -= (P[-1, 2] - P[0, 2]) * f[:, 0]
    gap = Q[0] * np.sign((Q[0] * Q[-1]).sum(-1, keepdims=True)) - Q[-1]; Q = even(Q + gap[None] * f[:, None]) # what is left over is spread along the whole stride
    x = np.linspace(0, n, N, endpoint=False); i = x.astype(int); t = (x - i)[:, None]; Q = even(Q[i] * (1 - t[:, None]) + Q[i + 1] * t[:, None]); P = P[i] * (1 - t) + P[i + 1] * t
    Q, P = turn(Q, P, -np.arctan2(d[1], d[0])); P[:, :2] -= P[:, :2].mean(0)
    A = legs(Q, P); lag = int(np.argmin([np.linalg.norm(np.roll(A[1][2][:, [0, 2]] - P[:, [0, 2]], k, 0) - (A[0][2][:, [0, 2]] - P[:, [0, 2]])) for k in range(N)])) # half a stride later the other leg does the same
    MQ, MP_ = mirror(Q, P); MQ, MP_ = np.roll(MQ, N // 2, 0), np.roll(MP_, N // 2, 0); MQ = MQ * np.sign((MQ * Q).sum(-1, keepdims=True)); Q, P = even(Q + MQ), (P + MP_) / 2
    print('%-22s %.2f s from %.2f, %.0f cm/s, stride %.2f legs, seam %.3f, other leg at %.2f' % (path.split('/')[-1], n / fps, s / fps, v * LEG, dist, top[0], lag / N)); return Q, P, dist, n / fps
def fit(name, kind, data, speed, steps, contact, bob, lean, knee=None, wide=None, hold=0, twist=1., roll=1., high=None, ahead=1., front=.02):
    """Same person, same rhythm of the limbs, but the stride, the time on the ground and the bob of the hips that this speed asks for."""
    Q, P, dist, _ = data; Q, P = Q.copy(), P.copy(); m = even(Q[:, 0].mean(0)); d = mul(Q[:, 0], np.broadcast_to(m * [-1, -1, -1, 1], (N, 4))) * [roll, 1, twist, 1]; Q[:, 0] = even(mul(d, np.broadcast_to(m, (N, 4)))); want = speed / (steps / 2) / LEG; duty = contact * steps / 2; A = legs(Q, P); F = [a[2] - P * [1, 1, 0] for a in A]
    lift = P[:, 2] - P[:, 2].mean(); amp = np.ptp(lift); P[:, 2] = P[:, 2].mean() + wave(lift[:, None], 4)[:, 0] * min(1.6, bob / LEG / amp)
    # lean of the chest, and the head stays level
    up = rot(Q[:, 3], (0, 0, 1)); now = np.degrees(np.arctan2(up[:, 0], up[:, 2])).mean()
    for b, share in ((1, .5), (2, .8), (3, 1.), (4, .6), (5, .2)): Q[:, b] = mul(spin((0, 1, 0), np.full(N, (lean - now) * share)), Q[:, b])
    floor = min(f[:, 2].min() for f in F); goal = []
    for s in (0, 1):
        f = F[s].copy(); x = f[:, 0] - f[:, 0].mean(); low = f[:, 2] - floor; mid = int(np.argmin(np.where(np.abs(x) < np.ptp(x) * .3, low, 9))) # middle of the time on the ground
        # The foot goes back at exactly the speed of the ground while it is down, then swings through in a smooth curve.
        ph = ((np.arange(N) - mid) / N + .5) % 1 - .5; half = duty / 2; run = want * duty; at = np.empty(N); on = np.abs(ph) <= half; at[on] = -ph[on] * want
        sw = ((ph - half) % 1) / (1 - duty); u = np.clip(sw, 0, 1); m = -want * (1 - duty); h0, h1 = 2 * u**3 - 3 * u**2 + 1, -2 * u**3 + 3 * u**2; at[~on] = (h0 * -run / 2 + (u**3 - 2 * u**2 + u) * m * .55 + h1 * run / 2 + (u**3 - u**2) * m * .55)[~on]
        nat = x * want / dist * ahead; blend = np.where(on, 1, np.clip(np.abs(u * 2 - 1), 0, 1) ** 2); f[:, 0] = at * (.55 + .45 * blend) + (nat - nat[mid]) * (.45 - .45 * blend) + hold
        rise = low * (1 if knee is None else knee); press = np.clip((np.abs(ph) - half * .55) / (half * .6), 0, 1); f[:, 2] = np.where(np.abs(ph) < half * 1.15, rise * press**1.5, rise); f[:, 2] = np.maximum(wave(f[:, 2:3], 7)[:, 0], 0)
        f[:, 1] = (f[:, 1] - f[:, 1].mean()) * .6 + (-1, 1)[s] * (np.abs(f[:, 1].mean()) if wide is None else wide / LEG / 2); goal.append((wave(f[:, :1], 9)[:, 0], f[:, 1], f[:, 2], ph, half))
    # as high as the hips can go with both feet still in reach
    need = 9.
    for s in (0, 1):
        x, y, z, ph, half = goal[s]; o = rot(Q[:, 0], REST[SIDE[s][0]] - REST[0]); flat = np.hypot(x - P[:, 0] - o[:, 0], y - P[:, 1] - o[:, 1]); on = np.abs(ph) <= half * .9; top = np.sqrt(np.maximum(.05, (.975 * (TH + CA))**2 - flat**2)) + ANKLE + z - o[:, 2] - (P[:, 2] - P[:, 2].mean()); need = min(need, top[on].min())
    if high: need = min(need, high)
    P[:, 2] += need - P[:, 2].mean(); feet = np.zeros((N, 2), bool)
    for s in (0, 1):
        x, y, z, ph, half = goal[s]; reach(Q, P, s, np.stack([x, y, z + ANKLE], 1), front=front); f = SIDE[s][2]; feet[:, s] = np.abs(ph) <= half
        # the sole lies flat in the middle of the step, comes down heel or midfoot first and leaves from the toes
        toe = rot(Q[:, f], (1, 0, 0)); pitch = np.degrees(np.arcsin(np.clip(toe[:, 2], -1, 1))); flat = np.clip(1 - np.abs(ph + half * .12) / (half * .95), 0, 1) ** .6; Q[:, f] = mul(spin((0, 1, 0), pitch * flat), Q[:, f]) # spin about Y tips the toe down
    for b in range(20): Q[:, b] = even(wave(Q[:, b], 10))
    K = [np.degrees(np.arccos(np.clip((rot(Q[:, t], (0, 0, -1)) * rot(Q[:, k], (0, 0, -1))).sum(-1), -1, 1))) for t, k, _ in SIDE]; T = [np.degrees(np.arctan2(rot(Q[:, t], (0, 0, -1))[:, 0], -rot(Q[:, t], (0, 0, -1))[:, 2])) for t, _, _ in SIDE]
    print('  %-15s at %.0f: %.2f steps/s, stride %.2f legs, down %.2f, knee %.0f..%.0f, thigh %.0f..%.0f, hips %.2f bob %.1f cm' % (name, speed, steps, want, duty, K[0].min(), K[0].max(), T[0].min(), T[0].max(), P[:, 2].mean(), np.ptp(P[:, 2]) * LEG)); return name, kind, Q, P, feet, want
def pose(bones, off): # one held pose. Each bone points along a direction, then may turn about an axis
    Q = np.zeros((1, 20, 4)); Q[..., 3] = 1
    for b, turns in bones.items():
        q = np.array([[0, 0, 0, 1.]])
        for t in turns: q = mul(arc(np.array([[0, 0, -1.]]), np.array([t], float)), q) if len(t) == 3 else mul(spin(t[0], [t[1]]), q)
        Q[:, b] = q
    return Q, np.array([off], float)
def folded(Q, s, flex): # turns thigh and shin about themselves until the knee is a hinge between them, and the foot follows the shin
    t, k, f = SIDE[s]; a, b = rot(Q[:, t], (0, 0, -1)), rot(Q[:, k], (0, 0, -1)); y = np.cross(a, b); y /= np.linalg.norm(y, axis=1, keepdims=True)
    for bone, z in ((t, -a), (k, -b)): Q[:, bone] = quat(np.stack([np.cross(y, z), y, z], -1))
    Q[:, f] = mul(Q[:, k], spin((0, 1, 0), np.full(len(Q), flex)))
def slide():
    """Into second base: down on the left hip, the left leg folded under, the right leg straight out ahead with the toes up, the back
    laid back and curled so the eyes and the gun stay level. Two frames: skimming, and braced as it slows. No capture of this is free
    to use, so it is posed from pictures of ball players and football slide tackles."""
    X, Y, Z_ = (1, 0, 0), (0, 1, 0), (0, 0, 1); out = []
    for lean, lead, off in ((-32, (.97, .10, -.04), (0, 0, .29)), (-22, (.96, .12, .06), (0, 0, .33))):
        q, p = pose({0: [(Y, lean - 6), (X, -18), (Z_, 12)], 1: [(Y, lean), (X, -13), (Z_, 9)], 2: [(Y, lean * .8), (X, -8), (Z_, 5)], 3: [(Y, lean * .5), (X, -4)], 4: [(Y, 0)], 5: [(Y, 6)],
            14: [(.80, -.48, -.28)], 15: [(-.06, 1, .02)], 17: [lead], 18: [(lead[0], lead[1] * .5, -.27 - lead[2])], 16: [(Y, 60), (X, -70)], 19: [(Y, -58), (Z_, 6)]}, off); out.append((q, p))
    Q, P = np.concatenate([q for q, _ in out]), np.concatenate([p for _, p in out]); folded(Q, 0, 38); A = legs(Q, P)
    print('  Soldier_Slide   hips %.2f, lead ankle %s, folded knee %s ankle %s' % (P[0, 2], A[1][2][0].round(2), A[0][1][0].round(2), A[0][2][0].round(2))); return 'Soldier_Slide', 8, Q, P, np.zeros((2, 2), bool), 0.
def save(clips):
    b = open(BIN, 'rb').read(); magic, count = struct.unpack('<ii', b[:8]); p, keep, new = 8, [], {c[0] for c in clips}
    for _ in range(count):
        n = struct.unpack('<i', b[p + 28:p + 32])[0]; e = p + 36 + n * 174
        if b[p:p + 24].split(b'\0')[0].decode() not in new: keep.append(b[p:e])
        p = e
    for name, kind, Q, off, feet, dist in clips:
        o = name.encode().ljust(24, b'\0') + struct.pack('<iif', kind, len(Q), dist)
        for i in range(len(Q)): o += off[i].astype('<f4').tobytes() + bytes(feet[i].astype(np.uint8)) + (np.clip(Q[i], -1, 1) * 32767).astype('<i2').tobytes()
        keep.append(o)
    open(BIN, 'wb').write(struct.pack('<ii', magic, len(keep)) + b''.join(keep)); print('MOCAP', count, '->', len(keep))
def style(name, move): r = cuts[name]; return int(r[move + '_START']), int(r[move + '_STOP'])
if __name__ == '__main__':
    raw = {'jog': cut(CM + '/127_06.bvh', SCMU, .55, .85, 2), 'sprint': cut(AC + '/ericrun.bvh', SACC, .42, .70, 40, 215),
        'aim': cut(ST + '/Neutral_FR.bvh', S100, .6, 1.1, *style('Neutral', 'FR'), fps=60), 'back': cut(ST + '/Neutral_BR.bvh', S100, .5, 1.1, *style('Neutral', 'BR'), fps=60, back=True),
        'crouch': cut(ST + '/Crouched_FW.bvh', S100, .7, 1.5, *style('Crouched', 'FW'), fps=60), 'creep': cut(ST + '/Crouched_BW.bvh', S100, .7, 1.6, *style('Crouched', 'BW'), fps=60, back=True)}
    clips = [fit('Soldier_Run', 3, raw['jog'], 430, 2.92, .215, 6.4, 10, hold=-.10, twist=.8, ahead=.8), fit('Soldier_Sprint', 4, raw['sprint'], 700, 3.75, .138, 4.8, 15, knee=.92, hold=-.20, twist=.6, roll=.6, ahead=.7),
        fit('Soldier_Walk', 2, raw['aim'], 250, 2.7, .39, 3.2, 8, hold=-.06, twist=.8, front=.3), fit('Soldier_Back', 3, raw['back'], 380, 3.2, .23, 4.0, 5, hold=-.06, twist=.8, front=.3),
        fit('Soldier_Crouch', 2, raw['crouch'], 205, 2.8, .41, 2.2, 24, wide=17, hold=.02, high=.93, front=.6), fit('Soldier_Creep', 2, raw['creep'], 205, 3.0, .38, 2.2, 20, wide=17, hold=.02, high=.93, front=.6)]
    save(clips + [slide()])
