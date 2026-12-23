"""Synthesise the district soundscapes (original, no samples). Run with any Python that has numpy."""
import os, wave
import numpy as np
R = 32000
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "Sounds")
rng = np.random.default_rng(1953)
def t(s): return np.arange(int(R * s)) / R
def noise(s, low, high, slope=0.0):
    """Noise shaped in the frequency domain, so long beds loop without a seam."""
    n = int(R * s); f = np.fft.rfftfreq(n, 1 / R); mag = np.exp(-(np.maximum(0, low - f) / (low * .35 + 1)) ** 2 - (np.maximum(0, f - high) / (high * .35 + 1)) ** 2) * np.maximum(f, 20) ** slope
    x = np.fft.irfft(mag * np.exp(2j * np.pi * rng.random(len(f))), n); return x / np.abs(x).max()
def slow(s, rate, seed):
    """Smooth random control signal, also seamless."""
    n = max(3, int(s * rate)); g = np.random.default_rng(seed).random(n); u = np.arange(int(R * s)) / (R * s) * n; i = u.astype(int) % n; f = u % 1; f = f * f * (3 - 2 * f); return g[i] * (1 - f) + g[(i + 1) % n] * f
def room(x, decay, wet=.4):
    m = int(R * decay * 2.2); k = rng.standard_normal(m) * np.exp(-np.arange(m) / (R * decay * .36)); k = np.convolve(k, np.ones(5) / 5, "same"); n = len(x) + m
    y = np.fft.irfft(np.fft.rfft(x, n) * np.fft.rfft(k, n), n); y /= np.abs(y).max() + 1e-9; z = np.zeros(n); z[:len(x)] = x; return z * (1 - wet) + y * wet * np.abs(x).max()
def save(name, x, level=.8, fade=True):
    x = x / (np.abs(x).max() + 1e-9) * level
    if fade: k = int(R * .01); x[:k] *= np.linspace(0, 1, k); x[-k * 8:] *= np.linspace(1, 0, k * 8)
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(R); w.writeframes((x * 32767).astype("<i2").tobytes())
def modes(s, parts):
    y = 0; T = t(s)
    for f, a, d in parts: y = y + a * np.sin(2 * np.pi * f * T + rng.random() * 6) * np.exp(-T / d)
    return y
for i, f in enumerate((940, 1180, 760, 1420)):
    T = t(.16); drop = np.sin(2 * np.pi * np.cumsum(f * (1 + 1.1 * T / .16)) / R) * np.exp(-T / .028); drop[:90] += rng.standard_normal(90) * .25
    save("Drip%d" % i, room(drop, 1.1, .45), .7)
for i in range(3): # a long steel member taking load
    s = 2.6 + .5 * i; T = t(s); f = 74 + 23 * i; g = f * (1 + .22 * slow(s, 3, 20 + i) + .05 * np.sin(2 * np.pi * 3.1 * T)); ph = 2 * np.pi * np.cumsum(g) / R
    x = sum(np.sin(ph * k) / k ** .8 * slow(s, 7, 40 + i * 9 + k) for k in range(1, 15)) * slow(s, 26, 60 + i) ** 2; save("Creak%d" % i, room(x * np.sin(np.pi * T / s) ** .7, 1.5, .5), .75)
for i in range(3): # timber
    x = np.zeros(int(R * 1.1))
    for k in range(7 + 3 * i): a = int(rng.random() ** 1.6 * R * .8); m = int(R * .05); x[a:a + m] += noise(.05, 300, 3200)[:m] * np.exp(-np.arange(m) / (R * .007)) * rng.uniform(.3, 1)
    save("Wood%d" % i, room(x, .5, .3), .8)
T = t(4); hum = sum(np.sin(2 * np.pi * 120 * k * T) / k ** 1.1 for k in range(1, 16)); save("Buzz", hum * (.55 + .45 * (slow(4, 14, 9) > .32)) + noise(4, 2500, 8000) * .5, .5, False)
save("Rain", noise(9, 500, 9000, -.25) + noise(9, 90, 420) * .35 * slow(9, 1.2, 2), .6, False)
save("Wind", noise(14, 60, 520, -.4) * (.25 + slow(14, .8, 3)) + noise(14, 700, 1500) * slow(14, .7, 4) ** 3 * .5, .75, False)
g = 330 + 210 * slow(14, .9, 5); g = np.round(g * 1); T = t(14); ph = 2 * np.pi * np.cumsum(g) / R
save("Blizzard", noise(14, 180, 3400, -.35) * (.35 + slow(14, 1.1, 6)) + noise(14, 60, 260) * .6 + np.sin(ph) * slow(14, 1.4, 7) ** 4 * np.sin(np.pi * T / 14) * .5, .75, False)
crack = np.zeros(int(R * 9))
for k in range(210): a = rng.integers(0, len(crack) - 700); m = rng.integers(60, 600); crack[a:a + m] += rng.standard_normal(m) * np.exp(-np.arange(m) / (m * .17)) * rng.random() ** 3
save("Embers", crack * .9 + noise(9, 70, 700, -.4) * .16 * (.4 + slow(9, 2, 8)), .7, False)
T = t(12); save("Below", noise(12, 28, 130, -.3) * (.5 + .5 * slow(12, .6, 11)) + sum(np.sin(2 * np.pi * np.round(f * 12) / 12 * T) * a * slow(12, .5, 12 + i) for i, (f, a) in enumerate(((41, .5), (61.7, .3), (87, .16)))), .75, False)
for i in range(2):
    s = 6 + i; T = t(s); x = noise(s, 24, 210 - 60 * i, -.6) * np.exp(-T / (1.9 + i)) * (1 - np.exp(-T / (.03 + .25 * i))) * (.5 + slow(s, 7, 30 + i)); save("Thunder%d" % i, x, .9)
save("Bell", room(modes(7, ((131, 1, 3.4), (262, .6, 2.6), (311, .7, 2.2), (393, .4, 1.6), (524, .45, 1.2), (786, .25, .7), (1061, .16, .4), (1390, .1, .2))), 1.6, .25), .8)
for i in range(2): # a set left on, still reading numbers to nobody
    s = 4.5; T = t(s); x = noise(s, 700, 4200) * (.25 + .5 * slow(s, 12, 70 + i))
    for k in range(9): a = int((.25 + k * .43) * R); m = int(.24 * R); u = np.arange(m) / R; x[a:a + m] += np.sin(2 * np.pi * rng.choice((620, 740, 880, 990)) * u + 2.2 * np.sin(2 * np.pi * 97 * u)) * np.sin(np.pi * u / .24) * .55
    save("Radio%d" % i, x, .55)
for i in range(2):
    T = t(2.2); x = np.sin(2 * np.pi * (1050 - 270 * i) * T) * np.exp(-T / .35); save("Ping%d" % i, room(x, 2.2, .6), .55)
s = 5; T = t(s); f = 380 + 260 * np.clip(np.sin(2 * np.pi * T / 5), -.6, 1); save("Siren", room(np.sin(2 * np.pi * np.cumsum(f) / R) * np.sin(np.pi * T / s) + .3 * np.sin(4 * np.pi * np.cumsum(f) / R), 2.6, .72), .6)
for i in range(2): x = noise(.34, 900, 5200, -.2) * np.sin(np.pi * t(.34) / .34) ** 1.4 * (.35 + slow(.34, 60, 90 + i)); save("StepSnow%d" % i, x, .7)
T = t(5); w = 176 * (1 + .04 * slow(5, 9, 14)); save("Flies", (np.sign(np.sin(2 * np.pi * np.cumsum(w) / R)) * slow(5, 5, 15) + np.sign(np.sin(2 * np.pi * np.cumsum(w * 1.21) / R)) * slow(5, 4, 16)) * .5, .3, False)
print(len(os.listdir(OUT)), "sounds")
