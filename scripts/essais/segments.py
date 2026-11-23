"""Map a recording back onto its source: which source time plays at each
moment. Prints segments (recording start..end -> source start), gaps of
silence, and the level of each segment.  Usage: py segments.py src rec..."""
import sys, numpy as np
from scipy.signal import fftconvolve
sys.path.insert(0, __file__.rsplit("\\", 1)[0])
from analyse import decode, load

SR = 48000
BLK = int(0.05 * SR)


def timeline(rec, ref):
    out = []
    refm = ref[:, 0]
    e_ref = np.sqrt(fftconvolve(refm ** 2, np.ones(BLK), mode="valid").clip(1e-12))
    for b in range(0, len(rec) - BLK, BLK):
        blk = rec[b:b + BLK, 0]
        en = np.sqrt(np.sum(blk ** 2))
        if en < 1e-3:
            out.append((b / SR, None, 0))
            continue
        c = fftconvolve(refm, blk[::-1], mode="valid") / (e_ref * en)
        j = int(np.argmax(c))
        out.append((b / SR, j / SR, c[j]))
    return out


def segments(tl):
    segs, cur = [], None
    for t, s, c in tl:
        if s is None:
            key = ("silence",)
        else:
            key = ("src", round(t - s, 2))
        if cur and cur[0] == key:
            cur[2] = t
            cur[3].append(c)
        else:
            if cur:
                segs.append(cur)
            cur = [key, t, t, [c], s]
    if cur:
        segs.append(cur)
    return segs


def main():
    ref = decode(sys.argv[1], SR)
    for p in sys.argv[2:]:
        rec = load(p, SR)
        print(f"\n{p}  ({len(rec)/SR:.2f} s)")
        for key, a, b, cs, s0 in segments(timeline(rec, ref)):
            if key[0] == "silence":
                print(f"  {a:7.2f}-{b+0.05:7.2f}  silence")
            else:
                print(f"  {a:7.2f}-{b+0.05:7.2f}  source {s0:7.2f}->  (corr min {min(cs):.3f})")


if __name__ == "__main__":
    main()
