"""Compare a MediaAccess recording with its source file.

Usage: py -I analyse.py <source audio> <recording.wav> [more recordings...]
For each recording: where the source appears (lags), gain vs source (dB),
residual after alignment (dB below signal), clicks (2nd-difference peaks),
silent gaps (>= 5 ms under -60 dBFS) inside the music.
"""
import subprocess, sys, numpy as np, soundfile as sf
from scipy.signal import resample_poly, fftconvolve


def decode(path, sr):
    raw = subprocess.run(["ffmpeg", "-v", "error", "-i", path, "-f", "f32le", "-ac", "2",
                          "-ar", str(sr), "-"], capture_output=True, check=True).stdout
    return np.frombuffer(raw, dtype=np.float32).reshape(-1, 2).astype(np.float64)


def load(path, sr):
    x, r = sf.read(path, dtype="float64", always_2d=True)
    if r != sr:
        from math import gcd
        g = gcd(sr, r)
        x = resample_poly(x, sr // g, r // g, axis=0)
    return x


def find_lags(rec, ref, sr, seg_s=1.0, at_s=0.5):
    a = int(at_s * sr)
    seg = ref[a:a + int(seg_s * sr), 0]
    c = fftconvolve(rec[:, 0], seg[::-1], mode="valid")
    e = np.sqrt(fftconvolve(rec[:, 0] ** 2, np.ones(len(seg)), mode="valid").clip(1e-12) * np.sum(seg ** 2))
    nc = c / e
    lags, i = [], 0
    while True:
        j = np.argmax(nc[i:]) + i if i < len(nc) else None
        if j is None or nc[j] < 0.98:
            break
        lags.append((j - a, nc[j]))
        i = j + sr
        if i >= len(nc):
            break
        # next peak strictly after this one
        nc[: j + sr // 2] = -1
        i = 0
    return lags


def compare(rec, ref, lag, sr):
    start = max(lag, 0)
    off = start - lag
    n = min(len(rec) - start, len(ref) - off)
    r = rec[start:start + n]
    s = ref[off:off + n]
    g = np.sum(r * s) / np.sum(s * s)
    res = r - g * s
    snr = 10 * np.log10(np.sum((g * s) ** 2) / max(np.sum(res ** 2), 1e-20))
    return n, 20 * np.log10(g), snr


def clicks(x, sr):
    d2 = np.abs(np.diff(x[:, 0], 2))
    thr = 8 * np.median(d2[d2 > 0]) + 1e-4
    idx = np.where(d2 > max(thr, 0.02))[0]
    return idx / sr


def gaps(x, sr, lo, hi):
    env = np.max(np.abs(x), axis=1)
    quiet = env < 1e-3
    out, i = [], int(lo * sr)
    hi = int(hi * sr)
    while i < hi:
        if quiet[i]:
            j = i
            while j < hi and quiet[j]:
                j += 1
            if j - i >= int(0.005 * sr):
                out.append((i / sr, (j - i) / sr * 1000))
            i = j
        else:
            i += 1
    return out


def main():
    sr = 48000
    ref = decode(sys.argv[1], sr)
    print(f"source {sys.argv[1]}: {len(ref)/sr:.3f} s")
    for p in sys.argv[2:]:
        rec = load(p, sr)
        info = sf.info(p)
        print(f"\n{p}\n  file {info.samplerate} Hz, {info.duration:.3f} s")
        lags = find_lags(rec, ref, sr)
        print("  source found at (s):", ", ".join(f"{l/sr:+.4f} (r={c:.4f})" for l, c in lags))
        for l, c in lags:
            n, gdb, snr = compare(rec, ref, l, sr)
            print(f"  from {l/sr:+.4f}: {n/sr:.3f} s matched, gain {gdb:+.3f} dB, residual -{snr:.1f} dB")
        ck = clicks(rec, sr)
        print(f"  2nd-diff peaks: {len(ck)}", (", ".join(f"{t:.3f}" for t in ck[:12])))
        env = np.max(np.abs(rec), axis=1)
        nz = np.where(env > 1e-3)[0]
        if len(nz):
            print(f"  sound from {nz[0]/sr:.3f} to {nz[-1]/sr:.3f} s; peak {20*np.log10(env.max()):.2f} dBFS")
            g = gaps(rec, sr, nz[0] / sr, nz[-1] / sr)
            print("  gaps inside (start s, ms):", ", ".join(f"{a:.3f}/{b:.0f}" for a, b in g[:12]) or "none")


if __name__ == "__main__":
    main()
