import numpy as np, soundfile as sf, os, subprocess
D = r"C:\Claude\MediaAccess\tmp\fondu\audio\xf"
os.makedirs(D, exist_ok=True); os.chdir(D)
import sys
sr = int(sys.argv[1]) if len(sys.argv) > 1 else 44100
SUF = "" if sr == 44100 else "_48"
n = int(sr * 12)
t = np.arange(2 * n) / sr
x = 0.3 * np.sin(2 * np.pi * 500 * t)          # one continuous tone, cut in two files
x[:220] *= np.linspace(0, 1, 220)
k1, k2 = x[:n], x[n:].copy()
k2[-220:] *= np.linspace(1, 0, 220)
k2 = np.concatenate([k2, np.zeros(2 * sr)])     # the music stops: 2 s of silence
t3 = np.arange(n) / sr
k3 = 0.3 * np.sin(2 * np.pi * 700 * t3)
k3[:220] *= np.linspace(0, 1, 220)
k3[-220:] *= np.linspace(1, 0, 220)
for name, y, track in (("k1", k1, 1), ("k2", k2, 2), ("k3", k3, 3)):
    sf.write(name + SUF + "_raw.flac", np.stack([y, y], 1).astype(np.float32), sr, subtype="PCM_24")
    subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", name + SUF + "_raw.flac", "-metadata", "album=Album continu",
                    "-metadata", "title=Piste %d" % track, "-metadata", "track=%d" % track, "-c", "copy",
                    name + SUF + ".flac"], check=True)
    os.remove(name + SUF + "_raw.flac")
print("ok")
