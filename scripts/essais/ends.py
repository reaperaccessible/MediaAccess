"""Remembered position across a restart, and track-end behaviours."""
import os, sys, time, glob
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
from position import status_hwnd, text

A = H.AUDIO
C48 = os.path.join(A, "short5.flac")
C44 = os.path.join(A, "short5b.flac")
L90 = os.path.join(A, "long90.flac")


def remember(which):
    out = os.path.join(H.TMP, "rec", "remember", which)
    os.makedirs(out, exist_ok=True)
    for f in glob.glob(os.path.join(out, "*")):
        os.remove(f)
    H.backup_state()
    H.base_ini(out)
    H.ini_set("Playback", "RememberPosMinutes", 1)
    try:
        app = H.App(which, [L90])
        time.sleep(1.5)
        app.cmd("BEGINNING", 0.5)
        app.cmd("FWD_30S", 3.0)
        app.quit()
        time.sleep(1.0)
        app = H.App(which, [L90])
        time.sleep(0.3)
        app.cmd("RECORD", 2.5)
        app.cmd("RECORD", 0.5)
        app.quit()
    finally:
        H.restore_state()
    return H.newest_wav(out)


def track_end(which, label, files, ini, wait):
    out = os.path.join(H.TMP, "rec", "ends", label, which)
    os.makedirs(out, exist_ok=True)
    H.backup_state()
    H.base_ini(out)
    for s, k, v in ini:
        H.ini_set(s, k, v)
    states = []
    try:
        app = H.App(which, files)
        time.sleep(1.0)
        sb = status_hwnd(app.hwnd)
        app.cmd("NEAR_END", 0.0)      # jump close to the end of the track
        t0 = time.perf_counter()
        last = None
        while time.perf_counter() - t0 < wait:
            s = (app.title(), text(sb))
            if s != last:
                states.append((round(time.perf_counter() - t0, 2),) + s)
                last = s
            time.sleep(0.02)
        app.quit()
    finally:
        H.restore_state()
    return states


if __name__ == "__main__":
    what = sys.argv[1]
    if what == "remember":
        for w in ("old", "new"):
            print(w, remember(w))
    else:
        cases = {
            "endlist": ([C48], [], 9),
            "noadvance": ([C48, C44], [("Playback", "AutoAdvance", 0)], 9),
            "advance": ([C48, C44], [], 9),
            "repeat1": ([C48], [("Playback", "RepeatMode", 1)], 9),
        }
        files, ini, wait = cases[what]
        for w in ("old", "new"):
            print(f"== {what} {w}")
            for st in track_end(w, what, files, ini, wait):
                print("  ", st)
