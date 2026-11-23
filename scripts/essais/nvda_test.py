"""What NVDA says for the same commands, old build vs new build.
Commands go to the window by WM_COMMAND (MediaAccess speaks through NVDA's
controller whether or not it has the focus); the speech is read from the
SpeechHistoryClaude witness file."""
import os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H

NV = r"C:\Claude\ScreenReaderMonitoring\NVDA"
ECOUTE = os.path.join(NV, "ecoute.txt")
TEMOIN = os.path.join(NV, "ecoute.on")
A = H.AUDIO
FILES = [os.path.join(A, f) for f in ("short5.flac", "short5b.flac", "chirp48.mp3")]

STEPS = [
    (209, 1.2, "elapsed"), (211, 1.2, "total"), (210, 1.2, "remaining"), (214, 1.5, "now playing"),
    ("FWD_10S", 1.2, "seek +10 s (beyond end of 5 s file? no: file 1 is 5 s)"),
    ("NEXT", 1.5, "next track"), ("PREV", 1.5, "previous (restart or previous)"),
    ("PREV", 1.5, "previous again"),
    ("RECORD", 1.5, "record start"), ("RECORD", 1.5, "record stop"),
    ("RECORD", 1.5, "record start again"), (5003, 3.0, "device switch while recording"),
    ("RECORD", 1.5, "record after switch"), ("RECORD", 1.5, "record toggle"),
    ("SHUFFLE", 1.2, "shuffle"), ("SHUFFLE", 1.2, "shuffle back"),
    ("REPEAT_TOGGLE", 1.2, "repeat"), ("REPEAT_TOGGLE", 1.2, "repeat"), ("REPEAT_TOGGLE", 1.2, "repeat"),
    ("BEGINNING", 1.0, "beginning"), (1836, 1.5, "loop start"), (1837, 1.5, "loop end"),
    (1839, 1.5, "clear loop"),
]


def tail(start):
    with open(ECOUTE, "rb") as f:
        f.seek(start)
        return f.read().decode("utf-8", "replace")


def run(which):
    out = os.path.join(H.TMP, "rec", "nvda", which)
    os.makedirs(out, exist_ok=True)
    H.backup_state()
    H.base_ini(out)
    H.ini_set("Speech", "TrackChange", 1)
    log = []
    try:
        app = H.App(which, [FILES[0], FILES[1], FILES[2]])
        time.sleep(2.0)
        for c, w, label in STEPS:
            pos = os.path.getsize(ECOUTE)
            app.cmd(c, w)
            said = [l.split("|", 1)[1].strip() for l in tail(pos).splitlines()
                    if " speak " in f" {l} " and "|" in l]
            log.append((label, said))
        app.quit()
    finally:
        H.restore_state()
    return log


if __name__ == "__main__":
    open(TEMOIN, "w").close()
    try:
        res = {w: run(w) for w in ("old", "new")}
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
    for (label, a), (_, b) in zip(res["old"], res["new"]):
        mark = "  " if a == b else "!!"
        print(f"{mark} {label:32s} old {a}\n{'':35s} new {b}")
