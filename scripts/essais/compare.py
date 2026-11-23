"""Compare an old-build and a new-build recording of the same scenario."""
import sys, numpy as np, soundfile as sf
from scipy.signal import fftconvolve
import os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from analyse import load

SR = 48000


def rms_db(x):
    return 20 * np.log10(np.sqrt(np.mean(x ** 2)) + 1e-12)


def first_sound(x):
    env = np.max(np.abs(x), axis=1)
    nz = np.where(env > 1e-3)[0]
    return (nz[0] if len(nz) else 0), (nz[-1] if len(nz) else 0)


def compare(old_p, new_p, label=""):
    a = load(old_p, SR)
    b = load(new_p, SR)
    if a.shape[1] != b.shape[1]:
        print(f"{label:28s} old {a.shape[1]}ch {rms_db(a[first_sound(a)[0]:first_sound(a)[1]]):6.2f}dB per-ch {[round(rms_db(a[:,i]),1) for i in range(a.shape[1])]} | new {b.shape[1]}ch {rms_db(b[first_sound(b)[0]:first_sound(b)[1]]):6.2f}dB per-ch {[round(rms_db(b[:,i]),1) for i in range(b.shape[1])]}")
        return
    ia, ea = first_sound(a)
    ib, eb = first_sound(b)
    a2 = a[ia:ea + 1]
    b2 = b[ib:eb + 1]
    n = min(len(a2), len(b2), 4 * SR)
    # fine alignment over the first seconds (mono mix)
    am = a2[:n].mean(1)
    bm = b2[:n].mean(1)
    seg = bm[: min(len(bm), 2 * SR)]
    c = fftconvolve(am, seg[::-1], mode="full")
    lag = int(np.argmax(c)) - (len(seg) - 1)
    if lag >= 0:
        a3, b3 = a2[lag:], b2
    else:
        a3, b3 = a2, b2[-lag:]
    m = min(len(a3), len(b3))
    a3, b3 = a3[:m], b3[:m]
    g = np.sum(a3 * b3) / max(np.sum(a3 * a3), 1e-20)
    res = b3 - g * a3
    snr = 10 * np.log10(np.sum((g * a3) ** 2) / max(np.sum(res ** 2), 1e-20))
    print(f"{label:28s} old {sf.info(old_p).samplerate}Hz {sf.info(old_p).channels}ch sound {(ea-ia)/SR:7.3f}s {rms_db(a2):6.2f}dB | "
          f"new {sf.info(new_p).samplerate}Hz {sf.info(new_p).channels}ch sound {(eb-ib)/SR:7.3f}s {rms_db(b2):6.2f}dB | "
          f"gain {20*np.log10(abs(g)+1e-12):+.3f}dB resid -{snr:.1f}dB lag {lag/SR*1000:+.1f}ms")


if __name__ == "__main__":
    compare(sys.argv[1], sys.argv[2], sys.argv[3] if len(sys.argv) > 3 else "")
