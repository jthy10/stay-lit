"""Mends the legs of the feeding clip in Mocap.bin: a deep squat whose left knee went up behind the back and whose thighs were
twisted over. Hips, ankles, chest and arms stay as recorded; the knees point ahead and outwards, as far apart as the squat is deep.
    python -I squat.py IN.bin OUT.bin"""
import sys, struct
import numpy as np
b = bytearray(open(sys.argv[1], 'rb').read()); unit = lambda v: v / np.linalg.norm(v)
def mat(q):
    x, y, z, w = q / np.linalg.norm(q); return np.array([[1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)], [2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)], [2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)]])
def quat(m):
    q = np.array([0, 0, 0, np.sqrt(max(1e-12, 1 + np.trace(m))) / 2])
    if q[3] > .1: q[:3] = np.array([m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1]]) / (4 * q[3])
    else:
        i = int(np.argmax(np.diag(m))); j, k = (i + 1) % 3, (i + 2) % 3; r = np.sqrt(max(1e-12, 1 + m[i, i] - m[j, j] - m[k, k])); q[i] = r / 2; q[j] = (m[j, i] + m[i, j]) / (2 * r); q[k] = (m[k, i] + m[i, k]) / (2 * r); q[3] = (m[k, j] - m[j, k]) / (2 * r)
    return q / np.linalg.norm(q)
step = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((x - a) / (b - a), 0, 1))
p = 8
for _ in range(struct.unpack('<i', b[4:8])[0]):
    n = struct.unpack('<i', b[p + 28:p + 32])[0]; name = bytes(b[p:p + 24]).split(b'\0')[0]; p += 36
    if name == b'Feed':
        last = {}
        for f in range(n):
            o = p + f * 174 + 14; Q = np.frombuffer(bytes(b[o:o + 160]), '<i2').reshape(20, 4) / 32767.; face = mat(Q[3]) @ np.array([1., 0, 0]); face[2] = 0; face = unit(face); right = np.array([-face[1], face[0], 0]); out = []
            for s, T in ((-1, 14), (1, 17)):
                t, c = (-mat(Q[T + k])[:, 2] for k in (0, 1)); way = (t + c) / 2; span = np.linalg.norm(way); way = way / span # thigh and shin are as good as equally long
                wide = .35 + .55 * step(.75, .36, span); pole = face + right * s * wide + np.array([0, 0, .12]); pole = unit(pole - way * (pole @ way)); high = np.sqrt(max(0, .25 - span * span / 4)); knee = way * span / 2 + pole * high
                a, d = unit(knee), unit(way * span - knee); y = unit(np.cross(a, d))
                for k, z in ((0, -a), (1, -d)): out.append((T + k, np.stack([np.cross(y, z), y, z], 1)))
                # the foot stands on its ball: out with the knee, the heel up as far as the ankle is off the ground
                hip = struct.unpack("<f", bytes(b[p + f * 174 + 8:p + f * 174 + 12]))[0]; tip = np.arcsin(np.clip((hip + way[2] * span - .23) / .17, 0, .7)); ahead = unit(face + right * s * wide * .6); toe = ahead * np.cos(tip) - np.array([0, 0, np.sin(tip)]); y = np.cross([0, 0, 1.], ahead); out.append((T + 2, np.stack([toe, y, np.cross(toe, y)], 1)))
            for bone, m in out:
                q = quat(m)
                if bone in last and q @ last[bone] < 0: q = -q
                last[bone] = q; b[o + bone * 8:o + bone * 8 + 8] = np.round(np.clip(q, -1, 1) * 32767).astype('<i2').tobytes()
        print('Feed', n, 'frames')
    p += n * 174
open(sys.argv[2], 'wb').write(b)
