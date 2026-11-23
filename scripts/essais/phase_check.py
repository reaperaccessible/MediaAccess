"""Phase of a sine before/after a join: py phase_check.py rec.wav t0 t1 freq
A shift after the join, in samples, tells how many samples were dropped or added."""
import sys, numpy as np, soundfile as sf
x, sr = sf.read(sys.argv[1], dtype="float64", always_2d=True)
a, b, f = float(sys.argv[2]), float(sys.argv[3]), float(sys.argv[4])
w = int(0.005 * sr)
ref = None
for k in range(int(a * sr), int(b * sr) - w, w):
    y = x[k:k + w, 0]
    tt = (np.arange(w) + k) / sr
    M = np.stack([np.sin(2 * np.pi * f * tt), np.cos(2 * np.pi * f * tt)], 1)
    c, *_ = np.linalg.lstsq(M, y, rcond=None)
    amp = np.hypot(*c)
    ph = np.arctan2(c[1], c[0])
    res = 20 * np.log10(np.sqrt(np.mean((y - M @ c) ** 2)) / 0.3 + 1e-12)
    if ref is None:
        ref = ph
    shift = ((ph - ref + np.pi) % (2 * np.pi) - np.pi) / (2 * np.pi * f) * sr
    print(f"{k / sr:8.4f}  amp {amp:.3f}  shift {shift:+7.1f} samples  residual {res:6.1f} dB")
