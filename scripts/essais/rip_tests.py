"""CD extraction with the gain written (Lee: "Fais le test toi même").
py rip_tests.py flac|mp3|opus   — one launch of the dev copy per format."""
import os, sys, time, glob, subprocess
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
import keys_test as K

NV = r"C:\Claude\ScreenReaderMonitoring\NVDA"
ECOUTE = os.path.join(NV, "ecoute.txt")
TEMOIN = os.path.join(NV, "ecoute.on")
RIP = os.path.join(H.TMP, "rip")
FORMATS = {"flac": 1, "mp3": 2, "opus": 4}
CTRL, SHIFT = 0x11, 0x10


def said_since(pos):
    with open(ECOUTE, "rb") as f:
        f.seek(pos)
        t = f.read().decode("utf-8", "replace")
    return [l.split("|", 1)[1].strip() for l in t.splitlines() if " speak " in f" {l} " and "|" in l]


def run(fmt, keep, gain, tag):
    root = os.path.join(RIP, tag)
    os.makedirs(root, exist_ok=True)
    H.backup_state()
    H.base_ini(os.path.join(H.TMP, "rec", "rip"))
    H.ini_set("CdRip", "Format", FORMATS[fmt])
    H.ini_set("CdRip", "OutputRoot", root)
    H.ini_set("CdRip", "WriteGain", gain)
    H.ini_set("CdRip", "Mode", 0)
    H.ini_set("CdRip", "VerifyAccurateRip", 1)
    H.ini_set("CdRip", "WriteLog", 1)
    H.ini_set("CdRip", "EjectWhenDone", 0)
    pos = os.path.getsize(ECOUTE)
    app = H.App("new", [])
    log = []
    try:
        time.sleep(2.0)
        if not K.bring_front(app):
            raise RuntimeError("the dev copy never came to the front")
        time.sleep(1.0)

        def press(mods, vk, wait, label):
            p = os.path.getsize(ECOUTE)
            K.press(app, mods, vk, wait)
            log.append((label, said_since(p)))

        press((CTRL, SHIFT), ord("X"), 8.0, "Ctrl+Shift+X")
        for n in range(1, 12):
            if n not in keep:
                press((), 0x20, 0.4, "Space (uncheck %d)" % n)
            if n < 11:
                press((), 0x28, 0.4, "Down")
        press((CTRL,), ord("R"), 10.0, "Ctrl+R")
        press((CTRL,), ord("I"), 2.0, "Ctrl+I")
        t0 = time.time()
        while time.time() - t0 < 900:
            time.sleep(2)
            s = " ".join(said_since(pos))
            if "Extraction terminée" in s or "Extraction arrêtée" in s or "chou" in s:
                break
        log.append(("end after %.0f s" % (time.time() - t0), []))
        time.sleep(3)
        p = os.path.getsize(ECOUTE)
        log.append(("(end speech)", said_since(pos)[-6:]))
        press((), 0x1B, 2.0, "Escape")
    finally:
        app.quit()
        H.restore_state()
    for label, s in log:
        print(f"  {label:20s} {s}")
    files = sorted(glob.glob(os.path.join(root, "**", "*.*"), recursive=True))
    print("  files:", len(files))
    for f in files:
        if f.endswith((".flac", ".mp3", ".opus", ".ogg")):
            out = subprocess.run(["ffprobe", "-v", "error", "-show_entries", "format_tags:stream_tags",
                                  "-of", "default=nw=1", f], capture_output=True, text=True).stdout
            tags = [l for l in out.splitlines() if "REPLAYGAIN" in l.upper() or "R128" in l.upper()]
            print("   ", os.path.relpath(f, root), tags)
        else:
            print("   ", os.path.relpath(f, root))
        if f.endswith(".part"):
            print("    !! part file left")


if __name__ == "__main__":
    fmt, tag, gain = sys.argv[1], sys.argv[2], int(sys.argv[3])
    keep = [int(x) for x in sys.argv[4].split(",")] if len(sys.argv) > 4 else list(range(1, 12))
    open(TEMOIN, "w").close()
    try:
        run(fmt, keep, gain, tag)
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
