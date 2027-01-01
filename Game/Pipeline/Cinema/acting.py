"""Turns takes of people standing, talking, sitting and so on into Content/Ward/Acting.bin, for the cutscenes (numpy only).
    python -I acting.py ../Infected/mocap.py STYLE_DIR CMU_DIR Acting.bin
The format is that of Mocap.bin. Standing takes keep the small wandering of the hips, so the feet stay where they are, and
their end runs over into their beginning. Takes that happen once (a fall, a handshake) start or end where the person stands."""
import sys, struct
import numpy as np
SRC, ST, CM, OUT_ = sys.argv[1:5]; sys.argv = ['x', ST, CM, 'x']; exec(open(SRC).read().split('# kinds: 0 shamble')[0]); CL.clear()
def slerp_in(q, p, N): # the last N frames fade into the first N
    L = len(q); k = np.arange(N); w = (k + 1.) / (N + 1); w = w * w * (3 - 2 * w)
    a = lerpq(q[L - N:], q[:N], w[:, None, None]); b = p[L - N:] * (1 - w[:, None]) + p[:N] * w[:, None]
    return np.concatenate([a, q[N:L - N]]), np.concatenate([b, p[N:L - N]])
FLOOR = {} # how high the ankles are when that person stands, over the whole take, so someone on a stool sits as high as they really did
def take(name, file, a, b, how='hold', face=None):
    if file not in FLOOR: FLOOR[file] = np.percentile(load(f'{CMU}/{file}.bvh', SCMU, (2, None))[1][:, [16, 19], 2], 3 if file != '90_18' else 60)
    g, p = load(f'{CMU}/{file}.bvh', SCMU, (max(2, int(a * 120)), int(b * 120))); p = p.copy();
    p[..., 2] -= FLOOR[file] - .09; q = quat(g); feet = contacts(p); off = p[:, 0].copy()
    f = g[:, 0, :, 0]; f = f.mean(0) if how in ('hold', 'sway') and face is None else f[0 if face != 'end' else -1]
    if how in ('hold', 'sway'): off[:, :2] -= off[:, :2].mean(0)
    else: off[:, :2] -= off[-1 if face == 'end' else 0, :2]
    if how == 'hold': N = min(18, len(q) // 4); q, off = slerp_in(q, off, N); feet = feet[:len(q)] * 0 + 1
    if how == 'sway': q = np.concatenate([q, q[-2:0:-1]]); off = np.concatenate([off, off[-2:0:-1]]); feet = np.ones((len(q), 2))
    q, off = turn(q, off, -np.arctan2(f[1], f[0])); CL.append((name, 7 if how in ('hold', 'sway') else 13, q, off, feet, 0.))
    print(f'{name:14s} {file} {how:5s} {len(q)/30:5.1f}s hips {off[:, 2].min():.2f} to {off[:, 2].max():.2f} wander {np.ptp(off[:, :2], 0).max():.2f}')
# standing
take('Stand', '77_02', .1, 7.7); take('Shift', '139_02', .1, 7.7); take('Weary', '82_08', .4, 6.6); take('Wait', '40_11', 30.4, 37.4); take('Hips', '40_10', 18, 25)
take('Ready', '77_03', 1.6, 7.6); take('LookAbout', '77_04', 0, 7.3); take('Listen', '113_21', 1.8, 9.8); take('Tense', '140_07', .3, 10)
# talking
take('Talk', '18_08', 3.6, 17); take('TalkMore', '19_08', .2, 9); take('Explain', '19_08', 9.2, 17.2); take('Quarrel', '18_11', 9.8, 15.4); take('Argue', '19_10', 1.6, 6.8); take('Shrug', '141_21', .1, 2.2, 'once')
# down
take('Stool', '14_27', 3.9, 8.7); take('StoolLow', '13_04', 3.2, 7.4); take('Sit', '18_12', .3, 10.2); take('SitTalk', '19_12', 4.4, 10); take('Kneel', '23_03', 1.6, 4.3, 'sway'); take('Crouch', '77_08', 4.4, 5.8, 'sway'); take('LeanBar', '22_18', 1.3, 4.4, 'sway')
# doing something
take('Phone', '80_25', 1.9, 7.4); take('CallUp', '79_36', .8, 2.3, 'once'); take('CallDown', '79_36', 2.9, 4.3, 'once', 'end'); take('Drink', '13_09', 0, 9.1, 'once'); take('PickUp', '26_09', 0, 4.6, 'once'); take('Search', '77_05', .1, 4.2, 'sway'); take('Inspect', '77_08', 0, 8.3, 'once'); take('Comfort', '22_05', 1.4, 4.0, 'sway')
take('Cry', '79_72', .9, 7.2); take('Laugh', '79_70', .8, 5.6); take('Wave', '141_16', .1, 2.4, 'once'); take('Signal', '13_27', 1.5, 8.5); take('FaceInHands', '22_03', .1, 6.0)
take('Shake', '141_23', .1, 2.0, 'once', 'end'); take('Rise', '77_18', .9, 5.6, 'once', 'end'); take('Fall', '90_18', .55, 2.6, 'fall'); take('Duck', '77_09', 1.2, 4.6, 'once'); take('Shove', '82_06', .3, 2.4, 'once'); take('Lie', '90_18', 2.2, 3.2, 'sway')
# unarmed walking and running; the length of a stride comes with it, so the feet stay where they land
n = len(CL); style('Neutral', 'FW', 24, 60, 2); style('Neutral', 'FR', 14, 44, 3); CL[n] = ('Walk',) + CL[n][1:]; CL[n + 1] = ('Run',) + CL[n + 1][1:]
with open(OUT_, 'wb') as f:
    f.write(struct.pack('<ii', 0x4d4f4332, len(CL)))
    for name, kind, Q, off, feet, dist in CL:
        f.write(name.encode().ljust(24, b'\0') + struct.pack('<iif', kind, len(Q), dist)); feet = np.asarray(feet).astype(np.uint8)
        for i in range(len(Q)): f.write(off[i].astype('<f4').tobytes() + bytes(feet[i]) + (np.clip(Q[i], -1, 1) * 32767).astype('<i2').tobytes())
print(len(CL), 'takes')
