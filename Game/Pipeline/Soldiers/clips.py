"""Adds the soldiers' own motions to Content/Ward/Mocap.bin: a healthy walk and run from the model's own actions, a
ready stance and the pose of someone who is down. The infected keep their clips, so new ones only go at the end.
    python -I clips.py clips.json Mocap.bin
Run it again to replace the four."""
import sys, json, struct
import numpy as np
SRC, BIN = sys.argv[1:3]; ANKLE = .178 # height of the ankle joint in these boots, in leg lengths
NEW = ('Soldier_Walk', 'Soldier_Run', 'Soldier_Ready', 'Soldier_Down')
J = json.load(open(SRC)); M = np.array([[0, -1, 0], [-1, 0, 0], [0, 0, 1.]]) # the model looks along -Y; clips look along X with Y to the right
L, R, D = np.array([0, -1., 0]), np.array([0, 1., 0]), np.array([0, 0, -1.])
unit = lambda v: np.asarray(v, float) / np.linalg.norm(v)
def between(a, b):
    a, b = unit(a), unit(b); v = np.cross(a, b); c = a @ b
    if c < -.9999: return np.diag([-1., 1, -1])
    k = np.array([[0, -v[2], v[1]], [v[2], 0, -v[0]], [-v[1], v[0], 0]]); return np.eye(3) + k + k @ k / (1 + c)
def quat(m):
    q = np.empty(m.shape[:-2] + (4,)); q[..., 3] = np.sqrt(np.maximum(1e-12, 1 + m[..., 0, 0] + m[..., 1, 1] + m[..., 2, 2])) / 2
    for i, (a, b) in enumerate(((1, 2), (2, 0), (0, 1))):
        s = [-1, -1, -1]; s[i] = 1; q[..., i] = np.copysign(np.sqrt(np.maximum(0, 1 + s[0] * m[..., 0, 0] + s[1] * m[..., 1, 1] + s[2] * m[..., 2, 2])) / 2, m[..., b, a] - m[..., a, b])
    return q / np.linalg.norm(q, axis=-1, keepdims=True)
rest = np.array(J['rest']) @ M.T; knuckle = np.array(J['knuckle']) @ M.T; palm = np.array(J['palm']) @ M.T; leg = np.linalg.norm(rest[15] - rest[14]) + np.linalg.norm(rest[16] - rest[15])
align = [np.eye(3)] * 20 # turns a bone's own direction at rest into the one every clip expects, as FRig::For does
for s, (arm, th, out) in enumerate(((7, 14, L), (11, 17, R))):
    align[arm] = between(rest[arm + 1] - rest[arm], out); align[arm + 1] = between(rest[arm + 2] - rest[arm + 1], out)
    x = unit(knuckle[s] - rest[arm + 2]); p = unit(palm[s] - x * (palm[s] @ x)); a = np.stack([x, p, np.cross(x, p)], 1); b = np.stack([out, D, np.cross(out, D)], 1); align[arm + 2] = b @ a.T
    align[th] = between(rest[th + 1] - rest[th], D); align[th + 1] = between(rest[th + 2] - rest[th + 1], D)
def motion(key, name, kind):
    c = J['clips'][key]; T = np.array(c['turn']); n = len(T); G = np.zeros((n, 20, 3, 3))
    for k, slot in enumerate(c['order']): G[:, slot] = M @ T[:, k] @ M.T @ align[slot].T
    at = np.array(c['at']) @ M.T; hip = at[:, 0].copy(); foot = at[:, 1:3]; toe = at[:, 3:5]
    low = np.minimum(foot[..., 2] - foot[..., 2].min(0), toe[..., 2] - toe[..., 2].min(0)); v = (np.roll(foot, -1, 0) - np.roll(foot, 1, 0)) * 15; drift = (hip[-1] - hip[0])[0]
    feet = (low < .035) & (v[..., 0] < 0); speed = -np.median(v[..., 0][feet]); dist = speed * n / 30 / leg
    off = hip / leg; off[:, :2] -= off[:, :2].mean(0); off[:, 2] += ANKLE - np.percentile(foot[..., 2], 3) / leg
    print('%s frames %d speed %.0f cm/s stride %.2f hip %.2f drift %.3f feet down %s' % (name, n, speed * 100, dist, off[:, 2].mean(), drift, feet.mean(0).round(2))); assert abs(drift) < .1
    return name, kind, quat(G), off, feet, dist
def pose(name, hip, dirs, turns):
    G = np.stack([np.eye(3)] * 20); BASE = {7: L, 8: L, 9: L, 11: R, 12: R, 13: R, 14: D, 15: D, 17: D, 18: D}
    for s, d in dirs.items(): G[s] = between(BASE[s], d)
    for s, (axis, deg) in turns.items():
        a = np.radians(deg); c, q = np.cos(a), np.sin(a); G[s] = np.array([[c, 0, q], [0, 1, 0], [-q, 0, c]]) if axis == 'y' else np.array([[c, -q, 0], [q, c, 0], [0, 0, 1]])
    Q = quat(np.stack([G, G])); return name, 7, Q, np.array([hip, hip], float), np.ones((2, 2), bool), 0.
arms = {7: (.05, -.22, -1), 8: (.30, -.05, -1), 9: (.30, -.05, -1), 11: (.05, .22, -1), 12: (.30, .05, -1), 13: (.30, .05, -1)}
ready = pose('Soldier_Ready', (0, 0, 1.275), {**arms, 14: (.30, -.13, -1), 15: (.02, -.06, -1), 17: (-.02, .16, -1), 18: (-.34, .06, -1)}, {16: ('z', -6), 19: ('z', 30), 0: ('z', 14)})
down = pose('Soldier_Down', (0, 0, .71), {14: (.24, -.20, -1), 15: (-1, -.02, -.03), 17: (.10, .24, -1), 18: (-1, .06, -.03), 7: (.40, -.30, -.9), 8: (.55, .80, -.12), 9: (.55, .80, -.12), 11: (.52, .22, -.85), 12: (.18, .02, -1), 13: (.6, 0, -.8)},
    {1: ('y', 20), 2: ('y', 30), 3: ('y', 38), 4: ('y', 44), 5: ('y', 46), 6: ('y', 38), 10: ('y', 38), 16: ('y', 82), 19: ('y', 82)})
b = open(BIN, 'rb').read(); magic, count = struct.unpack('<ii', b[:8]); p, keep = 8, []
for _ in range(count):
    n = struct.unpack('<i', b[p + 28:p + 32])[0]; e = p + 36 + n * 174
    if b[p:p + 24].split(b'\0')[0].decode() not in NEW: keep.append(b[p:e])
    p = e
for name, kind, Q, off, feet, dist in (motion('walk', NEW[0], 2), motion('run', NEW[1], 3), ready, down):
    o = name.encode().ljust(24, b'\0') + struct.pack('<iif', kind, len(Q), dist)
    for i in range(len(Q)): o += off[i].astype('<f4').tobytes() + bytes(feet[i].astype(np.uint8)) + (np.clip(Q[i], -1, 1) * 32767).astype('<i2').tobytes()
    keep.append(o)
open(BIN, 'wb').write(struct.pack('<ii', magic, len(keep)) + b''.join(keep)); print('MOCAP', count, '->', len(keep))
