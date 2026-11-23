"""Real keystrokes (SendInput) to the dev copy, NVDA speech read from the
witness file. Stops at once if the foreground window is not the dev copy."""
import ctypes, ctypes.wintypes as W, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
from nvda_test import ECOUTE, TEMOIN, FILES, tail

u32 = H.u32


class KI(ctypes.Structure):
    _fields_ = [("vk", W.WORD), ("scan", W.WORD), ("flags", W.DWORD), ("time", W.DWORD), ("extra", ctypes.c_size_t)]


class INP(ctypes.Structure):
    class U(ctypes.Union):
        _fields_ = [("ki", KI), ("pad", ctypes.c_byte * 32)]
    _anonymous_ = ("u",)
    _fields_ = [("type", W.DWORD), ("u", U)]


EXT = {0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x2D, 0x2E}


def key(vk, up):
    i = INP()
    i.type = 1
    i.ki.vk = vk
    i.ki.scan = u32.MapVirtualKeyW(vk, 0)
    i.ki.flags = (2 if up else 0) | (1 if vk in EXT else 0)
    if u32.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP)) != 1:
        raise RuntimeError("SendInput failed")


def bring_front(app):
    """Foreground for the dev copy: Windows refuses SetForegroundWindow to a
    process that did not get the last input; an Alt press first lifts that."""
    for _ in range(10):
        if fg_pid() == app.p.pid:
            return True
        key(0x12, False)
        key(0x12, True)
        u32.ShowWindow(app.hwnd, 9)
        u32.SetForegroundWindow(app.hwnd)
        time.sleep(0.5)
    return fg_pid() == app.p.pid


def fg_pid():
    pid = W.DWORD()
    u32.GetWindowThreadProcessId(u32.GetForegroundWindow(), ctypes.byref(pid))
    return pid.value


def press(app, mods, vk, wait):
    if fg_pid() != app.p.pid:
        raise RuntimeError("foreground lost: test stopped")
    for m in mods:
        key(m, False)
    key(vk, False)
    key(vk, True)
    for m in reversed(mods):
        key(m, True)
    time.sleep(wait)


CTRL, SHIFT = 0x11, 0x10
KEYS = [((), 0x24, "Home (beginning)"), ((), 0x24, "Home again"), ((), 0x27, "Right (seek)"),
        ((CTRL, SHIFT), ord("E"), "Ctrl+Shift+E (elapsed)"), ((), ord("B"), "B (next)"),
        ((), ord("Z"), "Z (previous)"), ((CTRL, SHIFT), ord("T"), "Ctrl+Shift+T (total)")]


def run(which):
    out = os.path.join(H.TMP, "rec", "keys", which)
    os.makedirs(out, exist_ok=True)
    H.backup_state()
    H.base_ini(out)
    H.ini_set("Speech", "TrackChange", 1)
    res = []
    try:
        app = H.App(which, [os.path.join(H.AUDIO, "chirp48.mp3"), os.path.join(H.AUDIO, "chirp44.flac")])
        time.sleep(2.0)
        u32.SetForegroundWindow(app.hwnd)
        time.sleep(1.0)
        for mods, vk, label in KEYS:
            pos = os.path.getsize(ECOUTE)
            press(app, mods, vk, 1.3)
            said = [l.split("|", 1)[1].strip() for l in tail(pos).splitlines() if " speak " in f" {l} " and "|" in l]
            res.append((label, said))
        app.quit()
    finally:
        H.restore_state()
    return res


if __name__ == "__main__":
    open(TEMOIN, "w").close()
    try:
        r = {w: run(w) for w in ("old", "new")}
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
    for (label, a), (_, b) in zip(r["old"], r["new"]):
        print(f"{'  ' if a == b else '!!'} {label:26s} old {a}\n{'':29s} new {b}")
