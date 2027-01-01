"""Writes what stride.py changed in the legs of some clips as a small table for the game, so old and new can be compared
in one build without a new Mocap.bin.
    python -I gait.py OLD.bin NEW.bin ../../Source/StayLit/Gait.inl"""
import sys, struct
def read(path):
    b = open(path, 'rb').read(); p, out = 8, {}
    for _ in range(struct.unpack('<i', b[4:8])[0]):
        n = struct.unpack('<i', b[p + 28:p + 32])[0]; name = b[p:p + 24].split(b'\0')[0].decode(); p += 36
        out[name] = [struct.unpack('<80h', b[p + f * 174 + 14:p + f * 174 + 174]) for f in range(n)]; p += n * 174
    return out
A, B = read(sys.argv[1]), read(sys.argv[2]); BONES = (14, 15, 16, 17, 18, 19)
o = ['// Made by Pipeline/Soldiers/gait.py: thigh, shin and foot, left and right, of the clips whose knees bent the wrong way. Turns times 32767.']
heads = []
for name in B:
    if A[name] == B[name]: continue
    assert all(x[:56] == y[:56] for x, y in zip(A[name], B[name])), name
    v = [str(q) for f in B[name] for s in BONES for q in f[s * 4:s * 4 + 4]]; o.append('static const int16 %s_[]={' % name); o += [','.join(v[i:i + 48]) + ',' for i in range(0, len(v), 48)]; o.append('};'); heads.append('{TEXT("%s"),%s_,%d}' % (name, name, len(B[name])))
o.append('static const struct{const TCHAR* Name;const int16* Turn;int32 Frames;} Gaits[]={%s};' % ','.join(heads))
open(sys.argv[3], 'w', newline='\n').write('\n'.join(o) + '\n'); print(heads)
