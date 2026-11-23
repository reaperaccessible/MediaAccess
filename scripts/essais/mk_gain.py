import numpy as np, soundfile as sf, os, subprocess, re
os.makedirs(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf", exist_ok=True); os.chdir(r"C:\Claude\MediaAccess\tmp\fondu\audio\xf")
sr = 44100


def tone(f, amp, dur=10.0):
    t = np.arange(int(sr * dur)) / sr
    x = amp * np.sin(2 * np.pi * f * t)
    e = int(0.005 * sr)
    x[:e] *= np.linspace(0, 1, e)
    x[-e:] *= np.linspace(1, 0, e)
    return np.stack([x, x], 1).astype(np.float32)


def tag(src, dst, meta, codec=("-c", "copy")):
    args = ["ffmpeg", "-v", "error", "-y", "-i", src]
    for k, v in meta.items():
        args += ["-metadata", f"{k}={v}"]
    subprocess.run(args + list(codec) + [dst], check=True)


sf.write("n1_loud.flac", tone(1000, 0.5), sr, subtype="PCM_24")
sf.write("n2_quiet.flac", tone(1200, 0.05), sr, subtype="PCM_24")
sf.write("tmp_n3.flac", tone(800, 0.3), sr, subtype="PCM_24")
tag("tmp_n3.flac", "n3_rg.flac", {"REPLAYGAIN_TRACK_GAIN": "-3.00 dB", "REPLAYGAIN_TRACK_PEAK": "0.300000"})
sf.write("tmp_n5.wav", tone(600, 0.3), sr, subtype="PCM_16")
tag("tmp_n5.wav", "n5_rg.mp3", {"REPLAYGAIN_TRACK_GAIN": "-6.00 dB"}, ("-c:a", "libmp3lame", "-b:a", "192k", "-id3v2_version", "3"))
sf.write("tmp_n6.flac", tone(1500, 0.9), sr, subtype="PCM_24")
tag("tmp_n6.flac", "n6_clip.flac", {"REPLAYGAIN_TRACK_GAIN": "+6.00 dB", "REPLAYGAIN_TRACK_PEAK": "0.900000"})
for f in os.listdir("."):
    if f.startswith("tmp_"):
        os.remove(f)
for f in ("n1_loud.flac", "n2_quiet.flac"):
    r = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", f, "-af", "ebur128", "-f", "null", "-"],
                       capture_output=True, text=True).stderr
    m = re.findall(r"I:\s+(-?[\d.]+) LUFS", r)
    print(f, "ffmpeg ebur128 integrated:", m[-1] if m else "?")
