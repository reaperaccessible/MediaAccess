"""Is the CD join seamless? Reads the last 4 s of track A and the first 4 s of
track B straight from the disc (BASSCD, decode), joins them, resamples to the
recording rate, finds them in the recording and prints the residual around
the join.   py cd_join.py rec.wav A B   (track numbers, 1-based)"""
import ctypes, sys, os, numpy as np, soundfile as sf
from scipy.signal import resample_poly, fftconvolve

LIB = r"C:\Claude\MediaAccess\lib"
os.add_dll_directory(LIB)
bass = ctypes.WinDLL(os.path.join(LIB, "bass.dll"))
cd = ctypes.WinDLL(os.path.join(LIB, "basscd.dll"))
bass.BASS_Init(0, 44100, 0, None, None)
DECODE, FLOAT = 0x200000, 0x100


class CDINFO(ctypes.Structure):
    _fields_ = [("vendor", ctypes.c_char_p), ("product", ctypes.c_char_p), ("rev", ctypes.c_char_p),
                ("letter", ctypes.c_int), ("rwflags", ctypes.c_uint), ("canopen", ctypes.c_int),
                ("canlock", ctypes.c_int), ("maxspeed", ctypes.c_uint), ("cache", ctypes.c_uint),
                ("cdtext", ctypes.c_int)]


drive = None
for i in range(26):
    ci = CDINFO()
    if not cd.BASS_CD_GetInfo(i, ctypes.byref(ci)):
        break
    if ci.letter == ord("E") - ord("A"):
        drive = i
assert drive is not None, "drive E not found"
bass.BASS_ChannelGetLength.restype = ctypes.c_uint64
bass.BASS_ChannelSetPosition.argtypes = [ctypes.c_uint, ctypes.c_uint64, ctypes.c_uint]


def read(track, from_end, secs):
    h = cd.BASS_CD_StreamCreate(drive, track - 1, DECODE | FLOAT)
    assert h, bass.BASS_ErrorGetCode()
    n = int(secs * 44100) * 8
    if from_end:
        ln = bass.BASS_ChannelGetLength(h, 0)
        bass.BASS_ChannelSetPosition(h, ln - n, 0)
    buf = (ctypes.c_float * (n // 4))()
    import time
    got, idle = 0, 0
    while got < n and idle < 500:
        r = bass.BASS_ChannelGetData(h, ctypes.byref(buf, got), (n - got) | 0x40000000)
        if r == 0xFFFFFFFF:
            break
        if r == 0:          # BASSCD still reading the disc
            idle += 1
            time.sleep(0.01)
            continue
        idle = 0
        got += r
    bass.BASS_StreamFree(h)
    return np.frombuffer(buf, dtype=np.float32)[:got // 4].reshape(-1, 2).astype(np.float64)


rec, sr = sf.read(sys.argv[1], dtype="float64", always_2d=True)
A, B = int(sys.argv[2]), int(sys.argv[3])
ref = np.concatenate([read(A, True, 4.0), read(B, False, 4.0)])
ref = resample_poly(ref, 160, 147, axis=0) if sr == 48000 else ref
seg = ref[int(2.0 * sr):int(3.5 * sr), 0]          # a part of track A, before the join
c = fftconvolve(rec[:, 0], seg[::-1], mode="valid")
lag = int(np.argmax(c)) - int(2.0 * sr)
print(f"reference found at {lag / sr:.4f} s in the recording")
n = min(len(ref), len(rec) - lag)
r, s = rec[lag:lag + n, 0], ref[:n, 0]
g = np.sum(r * s) / np.sum(s * s)
w = int(0.02 * sr)
for k in range(int(3.8 * sr), int(4.4 * sr), w):
    res = r[k:k + w] - g * s[k:k + w]
    sig = np.sqrt(np.mean((g * s[k:k + w]) ** 2)) + 1e-12
    print(f"{(k - 4 * sr) / sr * 1000:+7.0f} ms from the join: residual {20 * np.log10(np.sqrt(np.mean(res ** 2)) / sig + 1e-12):6.1f} dB")
