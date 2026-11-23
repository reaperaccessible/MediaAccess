"""Look at a join in a recording: py join_check.py rec.wav t0 t1 [freq]
Prints silent runs (>= 1 ms under -60 dBFS), the largest sample jumps, and, with
freq, the residual against a fitted continuous sine in 20 ms windows."""
import sys, numpy as np, soundfile as sf
x, sr = sf.read(sys.argv[1], dtype="float64", always_2d=True)
a, b = float(sys.argv[2]), float(sys.argv[3])
seg = x[int(a * sr):int(b * sr), 0]
quiet = np.abs(seg) < 1e-3
runs, i = [], 0
while i < len(seg):
    if quiet[i]:
        j = i
        while j < len(seg) and quiet[j]:
            j += 1
        if j - i >= sr // 1000:
            runs.append((a + i / sr, (j - i) / sr * 1000))
        i = j
    else:
        i += 1
print("silent runs (s, ms):", ", ".join(f"{s:.4f}/{d:.1f}" for s, d in runs[:20]) or "none")
d = np.abs(np.diff(seg))
top = np.argsort(d)[-5:][::-1]
print("largest sample jumps:", ", ".join(f"{a + k / sr:.4f}s {d[k]:.4f}" for k in top), f"(median {np.median(d):.4f})")
if len(sys.argv) > 4:
    f = float(sys.argv[4])
    w = int(0.02 * sr)
    worst = []
    for k in range(0, len(seg) - w, w):
        y = seg[k:k + w]
        tt = np.arange(w) / sr
        M = np.stack([np.sin(2 * np.pi * f * tt), np.cos(2 * np.pi * f * tt)], 1)
        c, *_ = np.linalg.lstsq(M, y, rcond=None)
        r = y - M @ c
        worst.append((20 * np.log10(np.sqrt(np.mean(r ** 2)) / 0.3 + 1e-12), a + k / sr))
    worst.sort(reverse=True)
    print("worst residual vs sine (dB, s):", ", ".join(f"{v:.1f}@{t:.3f}" for v, t in worst[:6]))
