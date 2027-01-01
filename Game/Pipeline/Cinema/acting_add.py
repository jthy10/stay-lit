"""Adds the takes of acting.py that Content/Ward/Acting.bin does not hold yet, without needing the recordings of the others (numpy only).
    python -I acting_add.py acting.py ../Infected/mocap.py CMU_DIR Acting.bin"""
import sys, struct
ACT, SRC, CM, BIN = sys.argv[1:5]; text = open(ACT).read(); b = open(BIN, 'rb').read(); magic, count = struct.unpack('<ii', b[:8]); have = []; at = 8
for _ in range(count): name = b[at:at + 24].split(b'\0')[0].decode(); frames = struct.unpack('<i', b[at + 28:at + 32])[0]; have.append(name); at += 36 + frames * 174
assert magic == 0x4d4f4332 and at == len(b), 'not read to the end'
head = '\n'.join(l for l in open(SRC).read().split('# kinds: 0 shamble')[0].split('\n') if 'Frame_Cuts' not in l)
front = text.split('# standing')[0].replace("exec(open(SRC).read().split('# kinds: 0 shamble')[0])", 'exec(head)'); args = ['x', SRC, '.', CM, 'x']; sys.argv = args; exec(front)
old = take
def take(name, *a, **k):
    if name not in have: old(name, *a, **k)
for line in text.split('# standing')[1].split('\n'):
    if line.startswith('take('): exec(line)
if not CL: print('nothing new, it holds', have); sys.exit()
out = bytearray(b); out[4:8] = struct.pack('<i', count + len(CL))
for name, kind, Q, off, feet, dist in CL:
    out += name.encode().ljust(24, b'\0') + struct.pack('<iif', kind, len(Q), dist); feet = np.asarray(feet).astype(np.uint8)
    for i in range(len(Q)): out += off[i].astype('<f4').tobytes() + bytes(feet[i]) + (np.clip(Q[i], -1, 1) * 32767).astype('<i2').tobytes()
open(BIN, 'wb').write(out); print('now', count + len(CL), 'takes')
