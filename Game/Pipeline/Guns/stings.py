"""Makes three small sounds from scratch: Pocket and Wreck for the tablet, Hinge for the sheet doors.
    python stings.py OUTPUT_FOLDER
The reward sound is Stings/RewardRiff.wav; cuts.mjs next to this file cuts the short one out of it.
Import with STAYLIT_SOUNDS_ONLY=1 and arsenal.py.
"""
import sys, os, wave
import numpy as np
OUT = sys.argv[1]; SR = 48000; os.makedirs(OUT, exist_ok=True)
def T(n): return np.arange(int(SR * n)) / SR
def noise(n, seed, low, high):
    x = np.fft.rfft(np.random.default_rng(seed).standard_normal(n)); f = np.fft.rfftfreq(n, 1 / SR)
    x *= np.exp(-(low / np.maximum(f, 1)) ** 4) * np.exp(-(f / high) ** 2); y = np.fft.irfft(x, n); return y / np.abs(y).max()
def sweep(f): return np.sin(2 * np.pi * np.cumsum(f) / SR)
def low(x, cut):  # a gentle low pass whose corner may move
    y = np.empty_like(x); a = 1 - np.exp(-2 * np.pi * np.broadcast_to(cut, x.shape) / SR); s = 0.
    for i in range(len(x)): s += a[i] * (x[i] - s); y[i] = s
    return y
def put(mix, y, at, gain=1.):
    a = int(at * SR); n = min(len(y), len(mix) - a)
    if n > 0: mix[a:a + n] += y[:n] * gain
def hz(note): return 440 * 2 ** ((note - 69) / 12)
def steel(f, n, ring=5.):  # a struck plate: partials that do not line up
    x = T(n); y = np.zeros(len(x))
    for r, g, d in ((1, 1, 1), (2.76, .6, 1.6), (5.4, .36, 2.6), (8.93, .2, 4), (1.503, .3, 1.2)): y += g * np.sin(2 * np.pi * f * r * x) * np.exp(-x * ring * d)
    return y * np.minimum(1, x * 2000)
def save(name, y, peak=.9):
    y = np.tanh(y / np.abs(y).max() * 1.7); y = y / np.abs(y).max() * peak; k = int(SR * .12); y[-k:] *= np.linspace(1, 0, k) ** 2
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype('<i2').tobytes())
# ---- the tablet: a hand into a pocket, and the wreck of it coming down
x = T(.5); cloth = noise(len(x), 31, 500, 5200) * (np.exp(-((x - .10) / .055) ** 2) + .8 * np.exp(-((x - .29) / .07) ** 2)) * (.6 + .4 * noise(len(x), 32, 14, 60)); save('Pocket', cloth, .55)
x = T(.8); y = np.zeros(len(x))
for at, g, f in ((0, 1, 310), (.13, .55, 420), (.22, .3, 520), (.29, .16, 610)): put(y, steel(f, .3, 26) * .7 + noise(int(SR * .3), int(f), 200, 5200) * np.exp(-T(.3) * 60), at, g)
rng = np.random.default_rng(4)
for k in range(16): put(y, steel(rng.uniform(2600, 6800), .12, 45), .02 + .5 * rng.random() ** 1.5, rng.uniform(.05, .2))
save('Wreck', y, .85)
# ---- a sheet door swinging on dry hinges
x = T(.9); f = 520 + 160 * np.sin(2 * np.pi * 1.7 * x) + 60 * noise(len(x), 41, 3, 18); y = low(np.sign(sweep(f)) * (noise(len(x), 42, 20, 90) > .05), 2600) * np.exp(-((x - .3) / .24) ** 2)
save('Hinge', y, .4)
