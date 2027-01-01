"""The sounds of an explosion, cut and layered from recordings (sources.txt). Nothing here is synthesised: only cut, filtered, mixed and levelled.
    python sounds.py <folder with the recordings as <id>.wav, mono 48 kHz> <output folder>
BlastNear 0-2 close by, out of doors. BlastIn 0-1 in a room. BlastFar 0-2 from a few streets away. BlastRain 0-1 what comes down again. BlastLid 0-1 the lid landing."""
import sys, os, wave
import numpy as np
IN, OUT = sys.argv[1], sys.argv[2]; SR = 48000; os.makedirs(OUT, exist_ok=True)
def load(i): w = wave.open(os.path.join(IN, "%s.wav" % i)); return np.frombuffer(w.readframes(w.getnframes()), "<i2").astype(np.float64) / 32768
def onset(x, share=.25): return max(0, int(np.argmax(np.abs(x) > share * np.abs(x).max())) - int(.002 * SR))
def cut(i, a=None, b=None, at=None):
    """From a to b seconds, or b seconds from the first loud moment after a."""
    x = load(i); s = int((a or 0) * SR); x = x[s:]
    if at is None: x = x[onset(x[:int(6 * SR)]):]
    return x[:int(b * SR)] if b else x
def band(x, lo=0, hi=0, soft=.5):
    """A gentle filter in the frequency domain."""
    n = len(x); f = np.fft.rfftfreq(n + SR // 2, 1 / SR); g = np.ones(len(f))
    if lo: g *= 1 / np.sqrt(1 + (lo / np.maximum(f, 1)) ** (4 * soft * 2))
    if hi: g *= 1 / np.sqrt(1 + (f / hi) ** (4 * soft * 2))
    return np.fft.irfft(np.fft.rfft(x, n + SR // 2) * g)[:n]
def pitch(x, k): n = int(len(x) / k); return np.interp(np.arange(n) * k, np.arange(len(x)), x)
def end(x, secs): n = min(len(x), int(secs * SR)); x = x.copy(); x[-n:] *= np.cos(np.linspace(0, np.pi / 2, n)) ** 2; return x
def norm(x, v=1.): return x * v / (np.abs(x).max() + 1e-9)
def press(x, hard=2.2): return np.tanh(x * hard) / np.tanh(hard) # what a microphone and an ear do with it
def crack(x):
    """5 dB more above 2 kHz in the first moment: close by it is a blow, not a thump. Rounded off at the height it had, so the body stays as loud."""
    t = np.arange(len(x)) / SR; top = np.abs(x).max(); y = (x + .78 * band(x, 2000, 0) * np.clip((.045 - t) / .015, 0, 1)) / top; a = np.abs(y)
    return top * np.where(a > .7, np.sign(y) * (.7 + .3 * np.tanh((a - .7) / .3)), y)
def mix(n, *parts):
    y = np.zeros(int(n * SR))
    for x, vol, at in parts: s = int(at * SR); m = min(len(x), len(y) - s); y[s:s + m] += x[:m] * vol
    return y
def save(name, x, peak, fade=.5, dies=0):
    if dies: t = np.arange(len(x)) / SR; x = x * np.exp(-np.maximum(0, t - .30) / dies) # the old recordings were turned up in their tails
    x = end(norm(x, peak), fade); x[:48] *= np.linspace(0, 1, 48); w = wave.open(os.path.join(OUT, name + ".wav"), "wb"); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((np.clip(x, -1, 1) * 32767).astype("<i2").tobytes()); w.close()
    e = np.array([np.sqrt(np.mean(x[int(t * SR):int((t + .1) * SR)] ** 2) + 1e-12) for t in np.arange(0, len(x) / SR - .1, .25)]); print(name, "%.1f s" % (len(x) / SR), "level by quarter seconds", " ".join("%.0f" % (20 * np.log10(v)) for v in e[:14]))
fire = norm(cut("251759", 0, 2.9)); old1, old2 = norm(cut("674910", 0, 8)), norm(cut("674910", 11.6, 7)); body = norm(cut("132929", 0, 3)); berlin = norm(cut("840508", 0, 6)); howl = norm(cut("840512", 20, 3.4)); hall = norm(cut("438522", 3, 9)); woods = norm(cut("734094", 0, 6)); far = norm(cut("324277", 0, 8))
# near: the film shoot's ball of fuel is the blow itself; an older one gives weight below, a real street its echo
save("BlastNear0", crack(press(mix(5.2, (fire, 1, 0), (band(old1, 0, 180), .75, 0), (band(berlin, 60, 5000), .40, .06), (band(woods, 200, 3000), .18, .35)))), .97, 1.6, 1.15)
save("BlastNear1", crack(press(mix(5.2, (pitch(fire, .90), 1, 0), (band(old2, 0, 200), .75, .005), (band(howl, 60, 6000), .36, .03), (band(berlin, 80, 1500), .28, .30)))), .97, 1.6, 1.15)
save("BlastNear2", crack(press(mix(5.2, (pitch(fire, 1.07), .9, 0), (band(body, 0, 260), .8, 0), (band(old1, 100, 2500), .35, .02), (band(woods, 150, 2500), .22, .28)))), .97, 1.6, 1.15)
# in a room: no open echo, but walls that throw it back at once and a boom that stands in the corridors
save("BlastIn0", crack(press(mix(4.6, (fire, 1, 0), (band(pitch(fire, .97), 0, 2600), .55, .019), (band(pitch(fire, 1.04), 0, 1700), .42, .043), (band(hall, 30, 1400), .60, .03), (band(old2, 0, 160), .7, 0)), 2.8)), .97, 1.8, .85)
save("BlastIn1", crack(press(mix(4.6, (pitch(fire, .93), 1, 0), (band(pitch(fire, 1.02), 0, 2400), .55, .023), (band(fire, 0, 1500), .42, .051), (band(hall[int(.2 * SR):], 30, 1200), .60, .04), (band(body, 0, 200), .7, 0)), 2.8)), .97, 1.8, .85)
# far: the high notes are gone and it rolls between the houses
save("BlastFar0", press(mix(6.5, (band(berlin, 28, 700), 1, 0), (band(far, 0, 300), .45, .05), (band(woods, 60, 900), .45, .18)), 1.5), .9, 2.5, 1.9)
save("BlastFar1", press(mix(6.5, (band(pitch(woods, .85), 28, 800), 1, 0), (band(old1, 25, 260), .8, 0), (band(pitch(berlin, .92), 40, 500), .5, .22)), 1.5), .9, 2.5, 1.9)
save("BlastFar2", press(mix(6.5, (band(pitch(fire, .8), 25, 420), 1, 0), (band(far, 0, 260), .55, .03), (band(howl, 30, 600), .5, .15), (band(woods, 60, 700), .4, .4)), 1.5), .9, 2.5, 1.9)
# what comes down: grit first, larger pieces after it
stones = load("734669"); rub1, rub2 = norm(cut("703247", 0, 4.5)), norm(cut("703248", 0, 3.7)); rub3 = norm(load("132929")[int(2.9 * SR):int(6.2 * SR)]); up = lambda x, s: x * np.minimum(1, np.arange(len(x)) / (s * SR))
save("BlastRain0", mix(4, (up(band(rub1, 180, 0), .5), .7, 0), (up(band(rub3, 250, 0), .3), .6, .5), (norm(band(stones[int(1.3 * SR):int(3.9 * SR)], 200, 0)), .30, .9)), .6, 1.4)
save("BlastRain1", mix(4, (up(band(rub2, 180, 0), .5), .7, .1), (up(band(rub3[int(.4 * SR):], 250, 0), .3), .6, .3), (norm(band(stones[int(4.1 * SR):int(6.5 * SR)], 200, 0)), .30, 1.1)), .6, 1.4)
save("BlastLid0", norm(cut("167917", 0, 2.2)), .8, .9)
sheet = load("587442"); save("BlastLid1", mix(1.7, (norm(cut("587442", 2.7, 1.6)), 1, 0), (band(norm(cut("167917", 0, 1.6)), 300, 0), .35, 0)), .8, .7)
