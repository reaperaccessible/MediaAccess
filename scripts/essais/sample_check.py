import sys, numpy as np, soundfile as sf
x, sr = sf.read(sys.argv[1], dtype="float64", always_2d=True)
x = x[:, 0]
f = 500.0
a = int(11.90 * sr)
w = int(0.05 * sr)
tt = (np.arange(w) + a) / sr
M = np.stack([np.sin(2 * np.pi * f * tt), np.cos(2 * np.pi * f * tt)], 1)
c, *_ = np.linalg.lstsq(M, x[a:a + w], rcond=None)
n = np.arange(a, a + int(0.2 * sr))
pred = c[0] * np.sin(2 * np.pi * f * n / sr) + c[1] * np.cos(2 * np.pi * f * n / sr)
dev = np.abs(x[n] - pred)
k = np.argmax(dev > 2e-3)
j = n[k]
print("first deviation at sample", j, f"({j / sr:.5f} s)")
for i in range(j - 3, j + 20):
    print(i, f"{x[i]:+.5f}", f"ideal {pred[i - a]:+.5f}")
# find how many ideal samples were skipped: match x[j:j+200] against shifted ideal
best = None
for s in range(-100, 101):
    p = c[0] * np.sin(2 * np.pi * f * (np.arange(j, j + 200) + s) / sr) + c[1] * np.cos(2 * np.pi * f * (np.arange(j, j + 200) + s) / sr)
    e = np.max(np.abs(x[j:j + 200] - p))
    if best is None or e < best[0]:
        best = (e, s)
print("after the jump, the signal matches the ideal shifted by", best[1], "samples (max error %.5f)" % best[0])
