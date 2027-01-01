"""Motions of people who carry nothing: the families, the pilot, and the crew in a quiet moment. Adds Civil_* to the end of
Content/Ward/Mocap.bin; run it again to replace them. The takes are 100STYLE (CC BY 4.0) and CMU, like the rest of that file.
    python -I clips.py ../Infected/mocap.py STYLE_DIR CMU_DIR CMU_DIR_2 Mocap.bin [SHEET.png]"""
import sys, os, struct
MP, ST, CM, C2, BIN = sys.argv[1:6]; SHEET = sys.argv[6] if len(sys.argv) > 6 else '-'
TMP = BIN + '.civil'; RUN = BIN + '.py'
open(RUN, 'w').write(r'''
def take(name, folder, clip, a, b, lo, hi, kind, travel=False):
    g, p = load(f'{folder}/{clip}.bvh', SCMU, (int(a * 120), int(b * 120))); p[..., 2] -= np.percentile(p[:, [16, 19], 2], 3) - .09
    add(name, kind, loop(g, p, lo, hi, travel))
def walk(name, style_, move, lo, hi, kind):
    r = cuts[style_]; a, b = int(r[move + '_START']), int(r[move + '_STOP']); g, p = load(f'{STYLE}/{style_}_{move}.bvh', S100, (a, min(b, a + 3600))); p[..., 2] -= np.percentile(p[:, [16, 19], 2], 3) - .09
    add(name, kind, loop(g, p, lo, hi))
take('Civil_Stand', C2, '77_02', .2, 7.6, 90, 210, 7)
walk('Civil_Walk', 'Neutral', 'FW', 25, 45, 2)
def held(name, hip, dirs, tips):
    # One pose, held: each limb points along a direction, the back, neck and feet tip forward by so many degrees. No free take shows
    # somebody making themselves small, so this is posed from pictures.
    G = np.stack([np.eye(3)] * 20)
    for b, d in dirs.items(): G[b] = between(CANON[b], np.array(d, float))
    for b, deg in tips.items(): G[b] = axis("Y", np.radians(np.array([float(deg)])))[0]
    CL.append((name, 7, quat(np.stack([G, G])), np.array([hip, hip], float), np.ones((2, 2)), 0.))
squat = {14: (.80, -.34, .48), 15: (-.40, .04, -.91), 17: (.84, .30, .42), 18: (-.36, -.04, -.93)}
held("Civil_Cower", (-.16, 0, .40), {**squat, 7: (.72, -.38, -.30), 8: (-.38, .30, .86), 9: (-.70, .45, .40), 11: (.72, .38, -.30), 12: (-.38, -.30, .86), 13: (-.70, -.45, .40)}, {0: 14, 1: 28, 2: 40, 3: 50, 4: 62, 5: 66, 16: 22, 19: 22})
held("Civil_Heels", (-.17, 0, .41), {**squat, 7: (.60, -.20, -.76), 8: (.86, .30, -.10), 9: (.74, .30, -.45), 11: (.60, .20, -.76), 12: (.86, -.30, -.10), 13: (.74, -.30, -.45)}, {0: 10, 1: 20, 2: 27, 3: 32, 4: 16, 5: 2, 16: 20, 19: 14})
take('Civil_Sit', C2, '19_12', 4.0, 9.0, 60, 140, 7)
'''.replace('C2,', repr(C2) + ','))
sys.argv = ['mocap.py', ST, CM, TMP, SHEET, RUN]; exec(compile(open(MP).read(), MP, 'exec'), {'__name__': '__main__', 'sys': sys})
def clips(path):
    b = open(path, 'rb').read(); magic, count = struct.unpack('<ii', b[:8]); p, out = 8, []
    for _ in range(count):
        n = struct.unpack('<i', b[p + 28:p + 32])[0]; e = p + 36 + n * 174; out.append((b[p:p + 24].split(b'\0')[0].decode(), b[p:e])); p = e
    assert p == len(b); return magic, out
magic, old = clips(BIN); _, new = clips(TMP); keep = [c for c in old if not c[0].startswith('Civil_')] + new
if '--write' in sys.argv or os.environ.get('WRITE'): open(BIN, 'wb').write(struct.pack('<ii', magic, len(keep)) + b''.join(c[1] for c in keep)); print('MOCAP', len(old), '->', len(keep))
os.remove(TMP); os.remove(RUN)
