"""Makes the ray gun's sounds from scratch: four shots, the overheat burn and the new cell.
    python raygun-audio.py OUTPUT_FOLDER
"""
import sys, os, wave
import numpy as np
OUT = sys.argv[1]; SR = 48000; os.makedirs(OUT, exist_ok=True)
def t(n): return np.arange(int(SR * n)) / SR
def noise(n, seed, low, high):
    x = np.fft.rfft(np.random.default_rng(seed).standard_normal(n)); f = np.fft.rfftfreq(n, 1 / SR)
    x *= np.exp(-(low / np.maximum(f, 1)) ** 4) * np.exp(-(f / high) ** 2); y = np.fft.irfft(x, n); return y / np.abs(y).max()
def save(name, y, peak=.89):
    y = np.tanh(y * 1.25); y = y / np.abs(y).max() * peak; k = int(SR * .004); y[-k:] *= np.linspace(1, 0, k)
    with wave.open(os.path.join(OUT, name + '.wav'), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((y * 32767).astype('<i2').tobytes())
def sweep(x, f): return np.sin(2 * np.pi * np.cumsum(f) / SR)
for i in range(4):  # a falling chirp with a hard front, a low thump under it and a short ringing tail
    x = t(.42); j = 1 + (i - 1.5) * .045; f = (260 + 2350 * np.exp(-x * 21)) * j
    body = sweep(x, f) * .7 + sweep(x, f * 1.503 + 7) * .32 + np.sign(sweep(x, f * .5)) * .16
    ring = np.sin(2 * np.pi * 913 * j * x) * np.sin(2 * np.pi * 31 * x) * np.exp(-x * 11) * .16
    thump = sweep(x, 58 + 120 * np.exp(-x * 34)) * np.exp(-x * 17) * .95
    save('RayShot%d' % i, body * np.exp(-x * 14) * np.minimum(1, x * 900) + ring + thump + noise(len(x), 40 + i, 1800, 9000) * np.exp(-x * 70) * .75)
x = t(2.5)  # a crack, the hiss of steam dying away, coils winding down and cooling metal ticking
wind = sweep(x, 90 + 620 * np.exp(-x * 1.7)) * np.exp(-x * 1.5) * .26
steam = noise(len(x), 7, 1500, 8200) * np.minimum(1, x * 28) * (np.exp(-x * 1.25)) * (.75 + .25 * noise(len(x), 8, 3, 14)) * .8
crack = noise(len(x), 9, 300, 7000) * np.exp(-x * 38) * 1.3 + sweep(x, 70 + 90 * np.exp(-x * 20)) * np.exp(-x * 11) * .9
tick = np.zeros(len(x)); r = np.random.default_rng(3)
for k in range(15):
    a = int(SR * (.35 + 2 * r.random() ** .8)); n = min(1400, len(x) - a); q = np.arange(n) / SR; tick[a:a + n] += np.sin(2 * np.pi * r.uniform(2600, 5200) * q) * np.exp(-q * 240) * r.uniform(.12, .34)
save('RayBurn', wind + steam + crack + tick)
x = t(.55); lock = noise(len(x), 21, 500, 6500) * (np.exp(-x * 75) + np.where(x > .085, np.exp(-(x - .085) * 95), 0) * .9)
save('RayCell', lock + sweep(x, 220 + 900 * np.minimum(1, x * 3.2)) * np.minimum(1, x * 9) * np.exp(-np.maximum(0, x - .22) * 13) * .34, .8)
