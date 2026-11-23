import sys
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from segments import timeline, SR
from analyse import decode, load
ref = decode(sys.argv[1], SR)
for p in sys.argv[2:]:
    tl = [(t, s) for t, s, c in timeline(load(p, SR), ref) if s is not None and c > 0.95]
    print(p)
    prev = None
    for t, s in tl:
        if prev and abs((s - prev[1]) - (t - prev[0])) > 0.3:
            print(f"   at rec {t:6.2f}: source {prev[1]:6.2f} -> {s:6.2f}")
        prev = (t, s)
    print(f"   last: rec {tl[-1][0]:.2f} source {tl[-1][1]:.2f}")
