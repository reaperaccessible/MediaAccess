import sys, numpy as np, soundfile as sf
from xf_analyse import envelopes, db
x, sr = sf.read(sys.argv[1], dtype="float64", always_2d=True)
fr=[float(f) for f in sys.argv[2].split(',')]
a=float(sys.argv[3]) if len(sys.argv)>3 else 0; b=float(sys.argv[4]) if len(sys.argv)>4 else 1e9; st=float(sys.argv[5]) if len(sys.argv)>5 else 0.5
t, env, noise = envelopes(x[:,0], sr, fr)
for tt in np.arange(a, min(b, t[-1]), st):
    i=np.argmin(np.abs(t-tt))
    print(f"{tt:6.2f}  " + "  ".join(f"{int(f)}:{db(env[f][i]/0.3):6.1f}" for f in fr) + f"  hf:{db(noise[i]/0.3):6.1f}")
