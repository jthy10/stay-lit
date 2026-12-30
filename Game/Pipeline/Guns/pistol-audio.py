"""Voices for the Marksman and the Snap, layered from the recordings audio.cjs cuts.
    python pistol-audio.py CUT_FOLDER OUTPUT_FOLDER
CUT_FOLDER holds the WAVs audio.cjs writes (ShotPistol0, ShotShotgun0, TailInPistol0 and so on).
Marksman: the .45 and 9 mm shots slowed down, a 12 gauge's body under them, a low thump, a long room.
Snap: the same shots sped up with the chest taken out, a rifle's edge on the front, grains of crackle, a short room.
Import with STAYLIT_SOUNDS_ONLY=1 and arsenal.py. Night watch has quiet-shot.py; the CZ keeps ShotPistol."""
import sys, os, wave
import numpy as np
SRC, OUT = sys.argv[1:3]; R = 48000; os.makedirs(OUT, exist_ok=True)
def load(name):
    with wave.open(os.path.join(SRC, name + '.wav')) as w:
        assert w.getframerate() == R and w.getsampwidth() == 2, name
        x = np.frombuffer(w.readframes(w.getnframes()), '<i2').reshape(-1, w.getnchannels()) / 32768
    x = np.repeat(x, 2, 1) if x.shape[1] == 1 else x
    return x / abs(x).max()
def speed(x, k):
    p = np.arange(int((len(x) - 1) / k)) * k; return np.stack([np.interp(p, np.arange(len(x)), x[:, c]) for c in range(2)], 1)
def band(x, lo=0, hi=1e9):
    n = len(x); m = n + 4800; f = np.fft.rfftfreq(m, 1 / R)[:, None]; g = 1 / np.sqrt(1 + (f / hi) ** 6)
    if lo: g = g * np.sqrt(1 / (1 + (lo / np.maximum(f, .5)) ** 6))
    return np.fft.irfft(np.fft.rfft(x, m, axis=0) * g, m, axis=0)[:n]
def fall(x, tau, hold=0): return x * np.exp(-np.maximum(0, np.arange(len(x)) / R - hold) / tau)[:, None]
def mix(length, *layers):
    y = np.zeros((int(length * R), 2))
    for x, g in layers: n = min(len(x), len(y)); y[:n] += x[:n] * g
    return y
def save(name, y, peak, out=.05, mono=False, soft=.0004):
    n = len(y); i = np.arange(n) / R; y = y * np.minimum(1, np.minimum((i + 1 / R) / soft, (n / R - i) / out))[:, None]
    if mono: y = y.mean(1, keepdims=True)
    y = y / abs(y).max() * peak
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w: w.setnchannels(y.shape[1]); w.setsampwidth(2); w.setframerate(R); w.writeframes(np.round(y * 32767).astype('<i2').tobytes())
drive = lambda y, k: np.tanh(y / abs(y).max() * k) / np.tanh(k)
for i in range(5):
    g = np.random.default_rng(440 + i); s = 1 + .035 * g.uniform(-1, 1)
    near = load('ShotPistol%d' % i); big = load('ShotShotgun%d' % (i % 2)); t = np.arange(int(.6 * R)) / R
    # ---- Marksman
    low = np.sin(2 * np.pi * (47 * s * t + 1.9 * (1 - np.exp(-t / .022)))) * np.exp(-t / .085) * (1 - np.exp(-t / .0012))
    y = mix(.6, (speed(near, .74 * s), 1), (fall(band(speed(big, .84 / s), 0, 2600), .13, .03), .85), (np.stack([low, low], 1), .8), (band(near, 2200), .55))
    save('ShotMarksman%d' % i, drive(y, 2.3), .98, .2)
    # ---- Snap
    k = 1.17 * s; edge = load('ShotRifle%d' % (i % 3)); dust = np.zeros((int(.15 * R), 2))
    for _ in range(11):
        a = int(R * (.002 + .075 * g.random() ** 1.5)); n = int(R * g.uniform(.002, .006)); c = band(g.standard_normal((n + 200, 2)), g.uniform(1800, 3600), 9500)[100:100 + n]
        dust[a:a + n] += c / abs(c).max() * np.exp(-np.arange(n) / n * 4)[:, None] * g.uniform(.25, .6) * np.exp(-a / R / .05)
    y = mix(.15, (fall(band(speed(near, k), 150), .034, .006), 1), (fall(band(speed(edge, 1.1), 2600), .012), .7), (dust, .8))
    save('ShotSnap%d' % i, drive(y, 1.5), .95, .05)
for i in range(2):
    # Rooms: a bigger charge fills them longer and lower.
    save('TailInMarksman%d' % i, mix(2.5, (speed(load('TailInShotgun%d' % i), .86), 1), (band(speed(load('TailInPistol%d' % i), .78), 0, 1800), .6)), .8, 1.2, soft=.02)
    save('TailOutMarksman%d' % i, mix(2.6, (speed(load('TailOutShotgun%d' % i), .85), 1), (band(speed(load('TailOutRifle%d' % i), .84), 0, 500), .55)), .7, 1.4, soft=.02)
    save('TailInSnap%d' % i, mix(1.1, (fall(band(speed(load('TailInPistol%d' % i), 1.14), 380), .3), 1)), .62, .5, soft=.012)
    save('TailOutSnap%d' % i, mix(.95, (fall(band(speed(load('TailOutPistol%d' % i), 1.16), 420), .24), 1)), .5, .45, soft=.012)
for i in range(3):
    s = (1, .96, 1.04)[i]; far = load('FarPistol%d' % i)
    save('FarMarksman%d' % i, mix(1.7, (speed(load('FarShotgun%d' % (i % 2)), .86 * s), 1), (speed(far, .76 * s), .7)), .9, .9, mono=True)
    save('FarSnap%d' % i, mix(.45 if i else .8, (fall(band(speed(far, 1.18 * s), 420), .14, .02), 1)), .8, .15 if i else .5, mono=True)
