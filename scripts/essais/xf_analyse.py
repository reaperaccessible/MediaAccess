"""Crossfade analysis of a MediaAccess recording made of pure tones.

Usage: py xf_analyse.py <recording.wav> f1 f2 ... [--ref 0.3]
For each tone: when it is heard (above -30 dB of its full level), its level
at full, and each overlap between consecutive tones: duration, level of the
two tones in its middle, the total level (min/max over the overlap, relative
to a single tone at full level), and clicks (broadband bursts 6-16 kHz).
"""
import sys, numpy as np, soundfile as sf


def envelopes(x, sr, freqs, hop=0.01, win=0.05):
    n = int(win * sr)
    h = int(hop * sr)
    w = np.hanning(n)
    frames = (len(x) - n) // h
    spec = np.empty((frames, n // 2 + 1))
    for i in range(frames):
        spec[i] = np.abs(np.fft.rfft(x[i * h:i * h + n] * w))
    bins = np.fft.rfftfreq(n, 1 / sr)
    norm = np.sum(w) / 2
    env = {}
    for f in freqs:
        k = np.argmin(np.abs(bins - f))
        env[f] = np.sqrt(np.sum(spec[:, k - 2:k + 3] ** 2, axis=1)) / norm
    hf = (bins > 6000) & (bins < 16000)
    noise = np.sqrt(np.sum(spec[:, hf] ** 2, axis=1)) / norm
    t = (np.arange(frames) * h + n / 2) / sr
    return t, env, noise


def db(a):
    return 20 * np.log10(np.maximum(a, 1e-9))


def main():
    args = sys.argv[1:]
    ref = 0.3
    if "--ref" in args:
        i = args.index("--ref")
        ref = float(args[i + 1])
        del args[i:i + 2]
    path, freqs = args[0], [float(f) for f in args[1:]]
    x, sr = sf.read(path, dtype="float64", always_2d=True)
    x = x[:, 0]
    t, env, noise = envelopes(x, sr, freqs)
    full = {}
    spans = {}
    for f in freqs:
        e = env[f]
        on = np.where(db(e / ref) > -30)[0]
        if not len(on):
            print(f"{f:6.0f} Hz: never heard")
            continue
        spans[f] = (t[on[0]], t[on[-1]])
        full[f] = np.median(e[on])
        print(f"{f:6.0f} Hz: heard {t[on[0]]:7.2f} -> {t[on[-1]]:7.2f} s, full level {db(full[f] / ref):+.2f} dB")
    print(f"recording {len(x)/sr:.2f} s")
    hf = db(noise / ref)
    for a, b in zip(freqs, freqs[1:]):
        if a not in spans or b not in spans:
            continue
        s, e = spans[b][0], spans[a][1]
        if e <= s:
            print(f"{a:.0f} -> {b:.0f}: no overlap, gap {s - e:.2f} s")
            continue
        m = (t >= s) & (t <= e)
        tot = np.sqrt(env[a][m] ** 2 + env[b][m] ** 2) / ref
        mid = np.argmin(np.abs(t - (s + e) / 2))
        print(f"{a:.0f} -> {b:.0f}: overlap {e - s:.2f} s ({s:.2f}-{e:.2f}); middle {db(env[a][mid]/ref):+.1f} / {db(env[b][mid]/ref):+.1f} dB;"
              f" total {db(tot.min()):+.2f}..{db(tot.max()):+.2f} dB")
    loud = np.where(hf > -70)[0]
    if len(loud):
        groups = np.split(loud, np.where(np.diff(loud) > 3)[0] + 1)
        print("broadband bursts (> -70 dB, 6-16 kHz) at:", ", ".join(f"{t[g[0]]:.2f}s ({hf[g].max():+.0f} dB)" for g in groups[:20]))
    else:
        print("no broadband burst (no click)")


if __name__ == "__main__":
    main()
