import numpy as np, soundfile as sf, os
os.makedirs(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf", exist_ok=True); os.chdir(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf")
sr = 44100
rng = np.random.default_rng(1)


def song(name, f, lead, dur, tail, tail_db=None, amp=0.3):
    t = np.arange(int(sr * dur)) / sr
    x = amp * np.sin(2 * np.pi * f * t)
    e = int(0.005 * sr)
    x[:e] *= np.linspace(0, 1, e)
    x[-e:] *= np.linspace(1, 0, e)
    a = np.zeros(int(sr * lead))
    if tail_db is None:
        z = np.zeros(int(sr * tail))
    else:
        z = rng.uniform(-1, 1, int(sr * tail)) * 10 ** (tail_db / 20)
    y = np.concatenate([a, x, z])
    sf.write(name, np.stack([y, y], 1).astype(np.float32), sr, subtype='PCM_24')


song('h440s.flac', 440, 1.0, 16, 4.0)
song('i660s.flac', 660, 2.0, 16, 0.5)
song('j880n.flac', 880, 0.0, 14, 3.0, tail_db=-60)
print('ok')
