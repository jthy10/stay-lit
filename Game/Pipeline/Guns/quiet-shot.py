"""The silenced pistol: a soft low thump, a short puff of gas and the slide's own clack. python quiet-shot.py OUTPUT_FOLDER"""
import numpy as np, wave, sys, os
R = 48000; os.makedirs(sys.argv[1], exist_ok=True)
def band(x, lo, hi):
    F = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / R); return np.fft.irfft(F / (1 + (f / hi) ** 4) * (f ** 2 / (f ** 2 + lo ** 2)), len(x))
for k in range(4):
    g = np.random.default_rng(70 + k); n = int(.42 * R); t = np.arange(n) / R; on = 1 - np.exp(-t / .0006); s = 1 + .05 * g.standard_normal()
    x = .75 * np.sin(2 * np.pi * (72 * s * t + 1.5 * (1 - np.exp(-t / .013)))) * np.exp(-t / .032) * on
    x += 1.15 * band(g.standard_normal(n), 260, 2300 * s) * np.exp(-t / .017) * on + .22 * band(g.standard_normal(n), 700, 3800) * np.exp(-t / .075) * on
    for at, v in ((.034, .30), (.071 + .003 * k / 3, .24)):
        u = np.maximum(t - at, 0); m = (t >= at) * np.exp(-u / .006)
        x += v * m * (.6 * band(g.standard_normal(n), 1800, 7500) + sum(.25 * np.sin(2 * np.pi * f * s * u) for f in (2150, 3470, 5230)))
    x = np.tanh(1.4 * x); x *= .82 / abs(x).max(); x *= np.minimum(1, (n - np.arange(n)) / (.05 * R))
    w = wave.open(os.path.join(sys.argv[1], 'ShotQuiet%d.wav' % k), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x * 32767).astype('<i2').tobytes()); w.close()
