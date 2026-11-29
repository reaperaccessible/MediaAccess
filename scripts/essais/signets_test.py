"""Named bookmarks (v2.80): drive the dev copy with real keys and window
messages, read what NVDA says (SpeechHistoryClaude witness file), and check
the bookmarks table. Usage: py -I signets_test.py
Stops at once if the dev copy loses the foreground."""
import ctypes, ctypes.wintypes as W, os, sqlite3, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
from nvda_test import ECOUTE, TEMOIN, tail
from keys_test import key, press, bring_front, fg_pid, INP, CTRL, SHIFT

u32 = H.u32
CT = os.path.join(H.PROJ, "Contents Tests")
FILES = [os.path.join(CT, "LES COWBOYS FRINGANTS - La fin du show.mp3"),
         os.path.join(CT, "Test sans tags stereo.wav")]
DB = os.path.join(H.PROJ, "MediaAccess.db")
LB_GETCURSEL, LB_GETTEXT, LB_GETTEXTLEN, LB_GETCOUNT = 0x0188, 0x0189, 0x018A, 0x018B
VK_RETURN, VK_ESCAPE, VK_DOWN, VK_UP, VK_F2, VK_F10, VK_TAB, VK_APPS = 0x0D, 0x1B, 0x28, 0x26, 0x71, 0x79, 0x09, 0x5D
IDM_BOOKMARK_ADD, IDM_BOOKMARK_PREV, IDM_BOOKMARK_NEXT = 800, 802, 803
results = []


def said_since(pos):
    return [l.split("|", 1)[1].strip() for l in tail(pos).splitlines() if " speak " in f" {l} " and "|" in l]


def step(label, fn, wait=1.3):
    pos = os.path.getsize(ECOUTE)
    fn()
    time.sleep(wait)
    s = said_since(pos)
    results.append((label, s))
    print(f"{label:44s} {s}", flush=True)
    return s


def type_text(text):
    for ch in text:
        for up in (False, True):
            i = INP()
            i.type = 1
            i.ki.vk = 0
            i.ki.scan = ord(ch)
            i.ki.flags = 4 | (2 if up else 0)   # KEYEVENTF_UNICODE
            u32.SendInput(1, ctypes.byref(i), ctypes.sizeof(INP))
        time.sleep(0.03)


def tap(vk, mods=()):
    """A key for whatever window of the dev copy is in front (dialogs too)."""
    if fg_pid() != APP.p.pid:
        raise RuntimeError("foreground lost: test stopped")
    for m in mods:
        key(m, False)
    key(vk, False)
    key(vk, True)
    for m in reversed(mods):
        key(m, True)


def list_lines():
    dlg = u32.GetForegroundWindow()
    lb = u32.GetDlgItem(dlg, 811)
    n = u32.SendMessageW(lb, LB_GETCOUNT, 0, 0)
    out = []
    for i in range(max(n, 0)):
        ln = u32.SendMessageW(lb, LB_GETTEXTLEN, i, 0)
        buf = ctypes.create_unicode_buffer(ln + 1)
        u32.SendMessageW(lb, LB_GETTEXT, i, buf)
        out.append(buf.value)
    return out, u32.SendMessageW(lb, LB_GETCURSEL, 0, 0)


def db_rows():
    con = sqlite3.connect(DB)
    try:
        return con.execute("SELECT position, name FROM bookmarks ORDER BY id").fetchall()
    finally:
        con.close()


def main():
    global APP
    out = os.path.join(H.PROJ, "tmp", "signets")
    os.makedirs(out, exist_ok=True)
    H.backup_state()
    for f in ("MediaAccess.db", "MediaAccess.db-wal", "MediaAccess.db-shm"):
        p = os.path.join(H.PROJ, f)
        if os.path.exists(p):
            os.remove(p)                      # a fresh database for the test
    H.base_ini(out)
    H.ini_set("Speech", "TrackChange", 1)
    H.ini_set("Speech", "AnnounceSeekPosition", 1)   # the time is said on a seek: prev/next must stay one voice
    try:
        APP = H.App("new", FILES)
        time.sleep(2.5)
        if not bring_front(APP):
            raise RuntimeError("could not bring the dev copy to the front")
        time.sleep(1.0)
        APP.cmd("BEGINNING", 0.5)
        APP.cmd("FWD_30S", 0.8)
        step("M (WM_COMMAND) at 30 s", lambda: APP.cmd(IDM_BOOKMARK_ADD))
        APP.cmd("FWD_30S", 0.8)
        step("Shift+M opens the name dialog", lambda: tap(ord("M"), (SHIFT,)), 1.5)
        step("type Refrain, Enter", lambda: (type_text("Refrain"), time.sleep(0.4), tap(VK_RETURN)), 1.8)
        APP.cmd("FWD_30S", 0.8)
        step("Shift+M, Escape", lambda: (tap(ord("M"), (SHIFT,)), time.sleep(1.2), tap(VK_ESCAPE)), 1.5)
        step("Shift+M, empty name, Enter", lambda: (tap(ord("M"), (SHIFT,)), time.sleep(1.2), tap(VK_RETURN)), 1.8)
        APP.cmd("BEGINNING", 1.0)
        step("next bookmark (1)", lambda: APP.cmd(IDM_BOOKMARK_NEXT))
        step("next bookmark (2)", lambda: APP.cmd(IDM_BOOKMARK_NEXT))
        step("next bookmark (3)", lambda: APP.cmd(IDM_BOOKMARK_NEXT))
        step("next bookmark (none)", lambda: APP.cmd(IDM_BOOKMARK_NEXT))
        step("previous bookmark", lambda: APP.cmd(IDM_BOOKMARK_PREV))
        print("database:", db_rows(), flush=True)

        step("Ctrl+M opens the manager", lambda: tap(ord("M"), (CTRL,)), 1.8)
        print("lines:", list_lines(), flush=True)
        step("Down", lambda: tap(VK_DOWN))
        step("Down", lambda: tap(VK_DOWN))
        step("F2 (rename)", lambda: tap(VK_F2), 1.5)
        step("select all, type Pont, Enter", lambda: (tap(ord("A"), (CTRL,)), type_text("Pont"), time.sleep(0.4), tap(VK_RETURN)), 1.8)
        print("lines after rename:", list_lines(), flush=True)
        step("F2 on Pont, clear, Enter", lambda: (tap(VK_F2), time.sleep(1.2), tap(0x2E), tap(VK_RETURN)), 1.8)
        print("lines after clearing:", list_lines(), flush=True)
        step("F2, Escape", lambda: (tap(VK_F2), time.sleep(1.2), tap(VK_ESCAPE)), 1.5)
        step("Applications key (menu)", lambda: tap(VK_APPS), 1.5)
        step("Down in the menu", lambda: tap(VK_DOWN))
        step("Escape (close menu)", lambda: tap(VK_ESCAPE))
        step("Shift+Tab (filter)", lambda: tap(VK_TAB, (SHIFT,)))
        step("Down (all bookmarks)", lambda: tap(VK_DOWN), 1.5)
        print("lines, all bookmarks:", list_lines(), flush=True)
        step("Escape (close manager)", lambda: tap(VK_ESCAPE), 1.5)
        step("Shift+F10 (main menu)", lambda: tap(VK_F10, (SHIFT,)), 1.5)
        for i in range(5):
            step(f"Down in the main menu ({i + 1})", lambda: tap(VK_DOWN))
        step("Escape (close main menu)", lambda: tap(VK_ESCAPE))
        print("database at the end:", db_rows(), flush=True)
        APP.quit()
    finally:
        H.restore_state()


if __name__ == "__main__":
    open(TEMOIN, "w").close()
    try:
        main()
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
