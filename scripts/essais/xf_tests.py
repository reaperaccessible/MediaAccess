"""Crossfade phase 2 — one series, few launches of the dev copy.

py xf_tests.py [launch names...]
Each launch: its own ini, one playlist, WM_COMMAND steps (no focus taken),
R recording, then the recording analysed (xf_analyse), the crossfade lines
of mediaaccess.log, and what NVDA said (Speech History witness)."""
import os, sys, time, subprocess, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H

XF = os.path.join(H.AUDIO, "xf")
REC = os.path.join(H.TMP, "rec", "xf")
NV = r"C:\Claude\ScreenReaderMonitoring\NVDA"
ECOUTE = os.path.join(NV, "ecoute.txt")
TEMOIN = os.path.join(NV, "ecoute.on")
MALOG = os.path.join(os.environ["LOCALAPPDATA"], "MediaAccess", "mediaaccess.log")
H.IDM.update(XFADE=229, FWD_5S=1824)


def f(n):
    return os.path.join(XF, n + ".flac")


XFON = [("Crossfade", "Enabled", 1), ("Crossfade", "Seconds", 6), ("Crossfade", "Shape", 0),
        ("Speech", "TrackChange", 1)]

LAUNCHES = {
    # smooth 6 s: A->B 6 s, B->C 3 s (C is 6 s), C->D 3 s, D last: stops.
    "smooth": dict(files=[f("a440"), f("b660"), f("c880"), f("d550")], freqs=[440, 660, 880, 550],
                   ini=XFON,
                   steps=[("RECORD", 0), ("BEGINNING", 5), ("TITLE", 6), ("TITLE", 33), ("RECORD", 1)]),
    # linear, tempo +50 % (SoundTouch): 6 heard s = 9 file s, capped at half of A (8 s).
    "linear_tempo": dict(files=[f("g770"), f("a440"), f("e330")], freqs=[770, 440, 330],
                         ini=XFON + [("Crossfade", "Shape", 1), ("Playback", "Tempo", "50.0")],
                         steps=[("RECORD", 0), ("BEGINNING", 34), ("RECORD", 1)]),
    # gestures and no-fade cases: seek during a fade, next before a video (no
    # fade), F off then on, repeat one (no fade).
    "gestures": dict(files=[f("a440"), f("b660"), os.path.join(H.AUDIO, "video4.mp4"), f("e330"), f("f990")],
                     freqs=[440, 660, 330, 990],
                     ini=XFON + [("Advanced", "TempoAlgorithm", 1)],
                     steps=[("RECORD", 0), ("BEGINNING", 12), ("FWD_5S", 7.5), ("TITLE", 3), ("RECORD", 1),
                            ("NEXT", 2), ("TITLE", 0.5), ("XFADE", 1.5), ("XFADE", 1.5), ("RECORD", 0),
                            ("REPEAT_TOGGLE", 13), ("TITLE", 0), ("RECORD", 1), ("REPEAT_TOGGLE", 0.5),
                            ("REPEAT_TOGGLE", 0.5), ("STOP", 0.5)]),
    # Signalsmith, effects on (reverb, echo): fade goes through the chain.
    "signalsmith_fx": dict(files=[f("b660"), f("a440")], freqs=[660, 440],
                           ini=XFON + [("Advanced", "TempoAlgorithm", 2),
                                       ("Effects", "ReverbAlgorithm", 1), ("DSPEffects", "Echo", 1)],
                           steps=[("RECORD", 0), ("BEGINNING", 28), ("RECORD", 1)]),
    # gestures during fades: pause/play in A->B, next in B->C, previous, stop;
    # then an A-B loop on a song (fade dropped) and cleared (planned again).
    "gestures2": dict(files=[f("a440"), f("b660"), f("c880"), f("d550"), f("e330")],
                      freqs=[440, 660, 880, 550, 330],
                      ini=XFON,
                      steps=[("RECORD", 0), ("BEGINNING", 12), ("PAUSE", 1), ("PLAY", 12.5), ("TITLE", 0),
                             ("NEXT", 0.5), ("TITLE", 2.5), ("PREV", 2), ("TITLE", 0), (1836, 1), (1837, 1.5),
                             (1839, 1.5), ("STOP", 1), ("RECORD", 1)]),
    # real keys (focus): F twice, Applications menu, Options last tab. Auto-advance off.
    "keys": dict(files=[f("g770"), f("a440")], freqs=[770, 440],
                 ini=XFON + [("Playback", "AutoAdvance", 0)], keys=True, steps=[]),
    # A-B loop on (planned fade dropped), cleared (planned again), then a seek
    # past the planned start (fade at once with what is left). F12 help on F.
    "loopseek": dict(files=[f("g770"), f("a440")], freqs=[770, 440], ini=XFON, keys2=True,
                     steps=[("RECORD", 0), ("BEGINNING", 2), (1836, 2), (1837, 1.5), (1839, 1),
                            ("FWD_10S", 0.3), ("FWD_10S", 0.3), ("FWD_5S", 5), ("RECORD", 1)]),
    # phase 3: silence skipped (1 s lead + 16 s + 4 s tail; 2 s lead + 16 s + 0.5 s;
    # 14 s + 3 s of noise at -60 dB) — then the same with the skip off.
    "silence_on": dict(files=[f("h440s"), f("i660s"), f("j880n")], freqs=[440, 660, 880], ini=XFON,
                       steps=[("RECORD", 0), ("BEGINNING", 38), ("RECORD", 1)]),
    "silence_off": dict(files=[f("h440s"), f("i660s"), f("j880n")], freqs=[440, 660, 880],
                        ini=XFON + [("Crossfade", "SkipSilence", 0)],
                        steps=[("RECORD", 0), ("BEGINNING", 46), ("RECORD", 1)]),
    # phase 4: k1 -> k2 same album, continuous tone cut in two: no fade, no gap;
    # k2 -> k3 same album but k2 ends in 2 s of silence: a normal fade.
    "album": dict(files=[f("k1"), f("k2"), f("k3")], freqs=[500, 700], ini=XFON,
                  steps=[("RECORD", 0), ("BEGINNING", 34), ("RECORD", 1)]),
    "album48": dict(files=[f("k1_48"), f("k2_48"), f("k3_48")], freqs=[500, 700], ini=XFON,
                    steps=[("RECORD", 0), ("BEGINNING", 15), ("RECORD", 1)]),
    # phase 4: CD tracks 1 -> 2 -> 3 in the same stream, no gap (30 s before the end of 1, then of 2).
    "cd": dict(files=[r"E:\Track01.cda", r"E:\Track02.cda", r"E:\Track03.cda"], freqs=[1000], ini=XFON,
               steps=[("TITLE", 3), (222, 2), ("RECORD", 0), ("TITLE", 31), ("TITLE", 0), (222, 2), ("TITLE", 31),
                      ("RECORD", 1)]),
    # phase 5: analysis from the playlist manager (real keys), then the five
    # songs one after the other (crossfade off), each at its gain.
    "gain": dict(files=[f("n1_loud"), f("n2_quiet"), f("n3_rg"), os.path.join(XF, "n5_rg.mp3"), f("n6_clip")],
                 freqs=[1000, 1200, 800, 600, 1500], keys3=True,
                 ini=[("Crossfade", "Enabled", 0), ("Crossfade", "Normalize", 1), ("Speech", "TrackChange", 1)],
                 steps=[("RECORD", 0), ("BEGINNING", 52), ("RECORD", 1)]),
    # phase 6: gestures fade at the output (system capture of the Realtek
    # digital output, volume 30 %): pause, resume, next, previous, stop, play,
    # and a seek during a crossfade (the song going out goes down softly).
    "gestures6": dict(files=[f("a440"), f("b660"), f("c880"), f("d550")], freqs=[440, 660, 880, 550],
                      ini=XFON + [("Playback", "DeviceName", "Realtek Digital Output (Realtek USB Audio)"),
                                  ("Playback", "Volume", 30), ("Playback", "AutoFollowDevice", 0),
                                  ("Recording", "Source", 1), ("Recording", "SystemDevice", 0)],
                      keys4=False,
                      steps=[("RECORD", 0.3), ("BEGINNING", 3), ("PAUSE", 1.5), ("PLAY", 2), ("NEXT", 2.5),
                             ("PREV", 2), ("STOP", 1), ("PLAY", 2), ("FWD_10S", 1), ("FWD_5S", 2), ("RECORD", 1)]),
    # Lee's decision: joins with no gap with the crossfade OFF; then the
    # Options tab visited with real keys (NVDA).
    "album_off": dict(files=[f("k1_48"), f("k2_48"), f("k3_48")], freqs=[500, 700], keys4=False,
                      ini=[("Crossfade", "Enabled", 0), ("Speech", "TrackChange", 1)],
                      steps=[("RECORD", 0), ("BEGINNING", 15), ("RECORD", 1)]),
    "cd_off": dict(files=[r"E:\Track01.cda", r"E:\Track02.cda", r"E:\Track03.cda"], freqs=[1000],
                   ini=[("Crossfade", "Enabled", 0), ("Speech", "TrackChange", 1)],
                   steps=[("TITLE", 3), (222, 2), ("RECORD", 0), ("TITLE", 31), ("TITLE", 0), (222, 2), ("TITLE", 31),
                          ("RECORD", 1)]),
}

CTRL, SHIFT = 0x11, 0x10
KEYS4 = [((CTRL,), 0xBC, "Ctrl+Comma"), ((CTRL, SHIFT), 0x09, "Ctrl+Shift+Tab")] +         [((), 0x09, "Tab")] * 11 + [((), 0x1B, "Escape")]
KEYS3 = [((CTRL,), ord("P"), "Ctrl+P"), ((), 0x09, "Tab"), ((), 0x09, "Tab"), ((CTRL, SHIFT), ord("A"), "Ctrl+Shift+A"),
         ((CTRL,), ord("I"), "Ctrl+I"), ((), 0x28, "Down (wait)"), ((CTRL,), ord("I"), "Ctrl+I"),
         ((), 0x5D, "Applications"), ((), 0x28, "Down"), ((), 0x28, "Down"), ((), 0x1B, "Escape"),
         ((), 0x1B, "Escape (close)")]
KEYS2 = [((), 0x7B, "F12"), ((), ord("F"), "F (help)"), ((), ord("F"), "F (help)"), ((), 0x7B, "F12")]
KEYS = [((), ord("F"), "F"), ((), ord("F"), "F again"), ((), 0x5D, "Applications"),
        ((), 0x28, "Down"), ((), 0x28, "Down"), ((), 0x1B, "Escape"),
        ((CTRL,), 0xBC, "Ctrl+Comma"), ((CTRL, SHIFT), 0x09, "Ctrl+Shift+Tab"),
        ((), 0x09, "Tab"), ((), 0x09, "Tab"), ((), 0x09, "Tab"), ((), 0x09, "Tab"), ((), 0x09, "Tab"),
        ((), 0x1B, "Escape")]


def keys_run(app, keys=None):
    import keys_test as K
    u32 = H.u32
    if not K.bring_front(app):
        raise RuntimeError("the dev copy never came to the front")
    time.sleep(1.0)
    for mods, vk, label in (keys or KEYS):
        sp = os.path.getsize(ECOUTE)
        K.press(app, mods, vk, 1.2)
        said = [l.split("|", 1)[1].strip() for l in read_from(ECOUTE, sp).splitlines()
                if " speak " in f" {l} " and "|" in l]
        H.log(f"  key {label:16s} -> {said}")


def log_size():
    return os.path.getsize(MALOG) if os.path.exists(MALOG) else 0


def read_from(path, pos):
    with open(path, "rb") as fh:
        fh.seek(pos)
        return fh.read().decode("utf-8", "replace")


def run(name):
    L = LAUNCHES[name]
    out = os.path.join(REC, name)
    os.makedirs(out, exist_ok=True)
    for old in glob.glob(os.path.join(out, "*.wav")):
        os.remove(old)
    H.backup_state()
    H.base_ini(out)
    for s, k, v in L["ini"]:
        H.ini_set(s, k, v)
    lp, sp = log_size(), os.path.getsize(ECOUTE)
    H.log(f"===== {name}")
    app = H.App("new", L["files"])
    time.sleep(1.5)
    try:
        if L.get("keys"):
            keys_run(app)
        if L.get("keys2"):
            keys_run(app, KEYS2)
        if L.get("keys3"):
            keys_run(app, KEYS3)
        if L.get("keys4"):
            keys_run(app, KEYS4)
        for c, w in L["steps"]:
            if c == "TITLE":
                H.log("  title:", app.title())
                time.sleep(w)
            else:
                app.cmd(c, w)
    finally:
        app.quit()
        H.restore_state()
    for line in read_from(MALOG, lp).splitlines():
        if "Crossfade" in line:
            H.log("  log:", line.strip())
    said = [l.split("|", 1)[1].strip() for l in read_from(ECOUTE, sp).splitlines()
            if " speak " in f" {l} " and "|" in l]
    H.log("  NVDA:", said)
    for w in sorted(glob.glob(os.path.join(out, "*.wav")), key=os.path.getmtime):
        H.log("  recording", os.path.basename(w))
        r = subprocess.run([sys.executable, os.path.join(os.path.dirname(__file__), "xf_analyse.py"), w]
                           + [str(x) for x in L["freqs"]], capture_output=True, text=True)
        H.log("    " + r.stdout.replace("\n", "\n    ") + r.stderr)


if __name__ == "__main__":
    names = sys.argv[1:] or list(LAUNCHES)
    open(TEMOIN, "w").close()
    try:
        for n in names:
            run(n)
            time.sleep(1.5)
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
