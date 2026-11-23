"""Crossfade phase 1 — A/B series: each case on the 2.78 build (old) and the
new build, same commands, recordings compared.  py tests.py [case ...]"""
import os, sys, time, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
from compare import compare

A = H.AUDIO
REC = os.path.join(H.TMP, "rec")
C48 = os.path.join(A, "chirp48.mp3")
PLAY8 = [("RECORD", 0), ("BEGINNING", 8), ("RECORD", 1)]
LOOP = [("RECORD", 0), ("BEGINNING", 2), (1836, 1.5), (1837, 7), ("RECORD", 1)]


def eff(name, extra=()):
    return [("DSPEffects", name, 1)] + list(extra)


CASES = {
    "st_tempo":   ([C48], PLAY8, [("Playback", "Tempo", "30.0"), ("Playback", "Pitch", "2.0")]),
    "sp_tempo":   ([C48], PLAY8, [("Playback", "Tempo", "30.0"), ("Playback", "Pitch", "2.0"), ("Advanced", "TempoAlgorithm", 1)]),
    "ss_tempo":   ([C48], PLAY8, [("Playback", "Tempo", "30.0"), ("Playback", "Pitch", "2.0"), ("Advanced", "TempoAlgorithm", 2)]),
    "rate125":    ([C48], PLAY8, [("Playback", "Rate", "1.25")]),
    "reverb1":    ([C48], PLAY8, [("Effects", "ReverbAlgorithm", 1)]),
    "reverb2":    ([C48], PLAY8, [("Effects", "ReverbAlgorithm", 2)]),
    "reverb3":    ([C48], PLAY8, [("Effects", "ReverbAlgorithm", 3)]),
    "echo":       ([C48], PLAY8, eff("Echo")),
    "eq":         ([C48], PLAY8, eff("EQ", [("DSPParams", "EQBass", "6.00"), ("DSPParams", "EQTreble", "-6.00")])),
    "compressor": ([C48], PLAY8, eff("Compressor")),
    "width":      ([C48], PLAY8, eff("StereoWidth", [("DSPParams", "StereoWidth", "160.00")])),
    "center":     ([C48], PLAY8, eff("CenterCancel", [("DSPParams", "CenterCancel", "80.00")])),
    "convolution": ([C48], PLAY8, eff("Convolution", [("DSPEffects", "ConvolutionIR", os.path.join(A, "ir.wav"))])),
    "spatial":    ([C48], PLAY8, eff("SpatialAudio")),
    "surround51": ([os.path.join(A, "surround51.flac")], PLAY8, []),
    "mono":       ([os.path.join(A, "mono44.wav")], PLAY8, []),
    "midi":       ([os.path.join(A, "scale.mid")], [("RECORD", 0), ("BEGINNING", 6), ("RECORD", 1)], []),
    "cda":        ([r"E:\Track01.cda"], [("BEGINNING", 3), ("RECORD", 0), ("FWD_10S", 5), ("RECORD", 1)], []),
    "cda_sp":     ([r"E:\Track01.cda"], [("BEGINNING", 3), ("RECORD", 0), ("FWD_10S", 5), ("RECORD", 1)], [("Advanced", "TempoAlgorithm", 1)]),
    "video_mix":  ([r"C:\Claude\MediaAccess\tmp\fondu\audio\short5.flac", r"C:\Claude\MediaAccess\tmp\fondu\audio\video4.mp4", r"C:\Claude\MediaAccess\tmp\fondu\audio\short5b.flac"],
                   [("TITLE", 0), ("NEXT", 2), ("TITLE", 0), ("NEXT", 1), ("RECORD", 0), ("TITLE", 3), ("RECORD", 1)], []),
    "rec_device": ([C48], [("RECORD", 0), ("BEGINNING", 3), (5003, 3), ("TITLE", 1), ("RECORD", 1), ("RECORD", 1)], []),
    "legacy":     ([C48], PLAY8, [("Advanced", "LegacyVolume", 1)]),
    "url_mix":    ([os.path.join(A, "urlmix.m3u")],
                   [("TITLE", 2), ("RECORD", 2), ("RECORD", 0.5), ("NEXT", 1.5), ("TITLE", 0), ("RECORD", 2), ("RECORD", 0.5), ("NEXT", 1.5), ("TITLE", 0), ("RECORD", 2), ("RECORD", 0.5)], []),
    "loop_st":    ([C48], LOOP, []),
    "loop_sp":    ([C48], LOOP, [("Advanced", "TempoAlgorithm", 1)]),
    "loop_ss":    ([C48], LOOP, [("Advanced", "TempoAlgorithm", 2)]),
    "chapters":   ([os.path.join(A, "chap.mp3")], [("RECORD", 0), ("BEGINNING", 2), (1835, 2), (1835, 2), (1822, 2), ("RECORD", 1)], []),
    "prev":       ([C48], [("RECORD", 0), ("BEGINNING", 5), ("PREV", 2), ("RECORD", 1)], []),
    "device":     ([C48], [("BEGINNING", 3), (5003, 3), ("RECORD", 0), ("TITLE", 3), ("RECORD", 1)], []),
    "stop_play":  ([C48], [("RECORD", 0), ("BEGINNING", 3), ("STOP", 1), ("PLAY", 3), ("RECORD", 1)], []),
}


def run_case(name):
    files, steps, ini = CASES[name]
    out = {}
    for which in ("old", "new"):
        d = os.path.join(REC, name, which)
        for f in os.listdir(d) if os.path.isdir(d) else []:
            os.remove(os.path.join(d, f))
        H.log(f"[{name}] {which}")
        out[which] = H.run("steps", which, d, files, {"steps": steps}, ini)
        time.sleep(1.0)
    if out["old"] and out["new"]:
        compare(out["old"], out["new"], name)
    else:
        H.log(f"[{name}] missing recording: {out}")
    return out


if __name__ == "__main__":
    names = sys.argv[1:] or list(CASES)
    res = {n: run_case(n) for n in names}
    with open(os.path.join(REC, "last_run.json"), "w") as f:
        json.dump(res, f, indent=1)
