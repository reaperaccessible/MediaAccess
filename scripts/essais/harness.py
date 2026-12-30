"""Crossfade phase 1 — drive the dev copy of MediaAccess by window messages
(no keystrokes, no focus taken) and record its output with the R recording.

Usage: py -I harness.py <scenario> <new|old> [outdir]
"""
import ctypes, ctypes.wintypes as W, os, shutil, subprocess, sys, time, glob

PROJ = r"C:\Claude\MediaAccess"
TMP = os.path.join(PROJ, "tmp", "fondu")
AUDIO = os.path.join(TMP, "audio")
STATE_BAK = os.path.join(TMP, "state_backup")
EXE = {"new": os.path.join(PROJ, "MediaAccess.exe"),
       "old": os.path.join(PROJ, "MediaAccess_281.exe")}
INI = os.path.join(PROJ, "MediaAccess.ini")
LOG = None

u32 = ctypes.WinDLL("user32", use_last_error=True)
k32 = ctypes.WinDLL("kernel32", use_last_error=True)
WM_COMMAND = 0x0111
EnumProc = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)

IDM = dict(PLAYPAUSE=201, STOP=202, PREV=203, NEXT=204, PLAY=212, PAUSE=213,
           SEEKBACK=205, SEEKFWD=206, BEGINNING=216, NEAR_END=222, SHUFFLE=215,
           REPEAT_TOGGLE=219, RECORD=820, EXIT=102,
           FWD_5S=1824, BACK_5S=1811, FWD_10S=1825, BACK_10S=1812, FWD_1T=1832, BACK_1T=1819, FWD_30S=1826)


def ini_set(section, key, value):
    k32.WritePrivateProfileStringW(section, key, str(value), INI)


def backup_state():
    os.makedirs(STATE_BAK, exist_ok=True)
    for f in ("MediaAccess.ini", "MediaAccess.db", "MediaAccess.db-wal", "MediaAccess.db-shm"):
        src = os.path.join(PROJ, f)
        dst = os.path.join(STATE_BAK, f)
        if os.path.exists(src) and not os.path.exists(dst):
            shutil.copy2(src, dst)


def restore_state():
    for f in ("MediaAccess.ini", "MediaAccess.db", "MediaAccess.db-wal", "MediaAccess.db-shm"):
        src = os.path.join(STATE_BAK, f)
        dst = os.path.join(PROJ, f)
        if os.path.exists(src):
            shutil.copy2(src, dst)
        elif os.path.exists(dst) and f != "MediaAccess.ini":
            os.remove(dst)


def base_ini(recdir):
    ini_set("Playback", "Volume", 0)          # silent room; R records before the volume
    ini_set("Playback", "RememberState", 0)
    ini_set("Playback", "RememberPosMinutes", 0)
    ini_set("Playback", "CheckForUpdates", 0)
    ini_set("Playback", "Shuffle", 0)
    ini_set("Playback", "RepeatMode", 0)
    ini_set("Playback", "AutoAdvance", 1)
    ini_set("Playback", "Tempo", "0.0")
    ini_set("Playback", "Pitch", "0.0")
    ini_set("Playback", "Rate", "1.00")
    ini_set("Advanced", "TempoAlgorithm", 0)
    ini_set("Advanced", "LegacyVolume", 0)
    ini_set("Effects", "ReverbAlgorithm", 0)
    ini_set("Recording", "Path", recdir)
    ini_set("Recording", "Format", 0)
    ini_set("Recording", "Source", 0)
    ini_set("Recording", "Template", "rec_%H-%M-%S")
    for k in ("Reverb", "Echo", "EQ", "Compressor", "StereoWidth", "CenterCancel",
              "Convolution", "SpatialAudio"):
        ini_set("DSPEffects", k, 0)


def running_copies():
    """Every running MediaAccess*.exe, by image path (v2.82: never hand test
    files to another copy through the single-instance lock)."""
    psapi = ctypes.WinDLL("psapi")
    arr = (W.DWORD * 4096)()
    got = W.DWORD()
    psapi.EnumProcesses(arr, ctypes.sizeof(arr), ctypes.byref(got))
    out = []
    for pid in arr[:got.value // 4]:
        h = k32.OpenProcess(0x1000, False, pid)  # PROCESS_QUERY_LIMITED_INFORMATION
        if not h:
            continue
        buf = ctypes.create_unicode_buffer(1024)
        n = W.DWORD(1024)
        if k32.QueryFullProcessImageNameW(h, 0, buf, ctypes.byref(n)):
            if os.path.basename(buf.value).lower().startswith("mediaaccess"):
                out.append((pid, buf.value))
        k32.CloseHandle(h)
    return out


class App:
    def __init__(self, which, files):
        others = running_copies()
        if others:
            raise RuntimeError("another MediaAccess is running, test refused: %s" % others)
        self.p = subprocess.Popen([EXE[which]] + files, cwd=PROJ)
        self.hwnd = None
        t0 = time.time()
        while time.time() - t0 < 15 and not self.hwnd:
            time.sleep(0.2)
            self.hwnd = self._find()
        if not self.hwnd:
            raise RuntimeError("main window not found")

    def _find(self):
        found = []
        buf = ctypes.create_unicode_buffer(64)

        def cb(h, l):
            pid = W.DWORD()
            u32.GetWindowThreadProcessId(h, ctypes.byref(pid))
            if pid.value == self.p.pid:
                u32.GetClassNameW(h, buf, 64)
                if buf.value == "MediaAccessWindow":
                    found.append(h)
            return True
        u32.EnumWindows(EnumProc(cb), 0)
        return found[0] if found else None

    def cmd(self, name_or_id, wait=0.0):
        i = IDM[name_or_id] if isinstance(name_or_id, str) else name_or_id
        u32.PostMessageW(self.hwnd, WM_COMMAND, i, 0)
        if wait:
            time.sleep(wait)

    def title(self):
        buf = ctypes.create_unicode_buffer(512)
        u32.GetWindowTextW(self.hwnd, buf, 512)
        return buf.value

    def quit(self):
        self.cmd("EXIT")
        try:
            self.p.wait(15)
        except subprocess.TimeoutExpired:
            self.p.kill()


def log(*a):
    msg = " ".join(str(x) for x in a)
    print(msg, flush=True)


def newest_wav(d):
    w = sorted(glob.glob(os.path.join(d, "*.wav")), key=os.path.getmtime)
    return w[-1] if w else None


# ---------------------------------------------------------------- scenarios
def sc_single(app, args):
    """Record one whole file from the start: level, clicks, end."""
    app.cmd("RECORD", 0.0)
    app.cmd("BEGINNING", args.get("len", 21) + 2.0)
    app.cmd("RECORD", 1.0)


def sc_seek(app, args):
    """Record while seeking: forward 5 s, back 10 s, forward 1 track... (single file)."""
    app.cmd("RECORD", 0.0)
    app.cmd("BEGINNING", 2.0)
    app.cmd("FWD_5S", 2.0)
    app.cmd("BACK_10S", 2.0)
    app.cmd("FWD_10S", 2.0)
    app.cmd("PAUSE", 1.0)
    app.cmd("PLAY", 2.0)
    app.cmd("RECORD", 1.0)


def sc_two(app, args):
    """Two files, natural advance, recording (new: continuous; old: dies at the change)."""
    app.cmd("RECORD", 0.0)
    app.cmd("BEGINNING", args.get("len", 37) + 2.0)
    log("title after:", app.title())
    app.cmd("RECORD", 1.0)


def sc_steps(app, args):
    """Generic: args['steps'] = [(command name or id, wait seconds), ...]; 'TITLE' logs the title."""
    for c, w in args["steps"]:
        if c == "TITLE":
            log("  title:", app.title())
            time.sleep(w)
        else:
            app.cmd(c, w)


SCEN = {"single": sc_single, "seek": sc_seek, "two": sc_two, "steps": sc_steps}


def run(scenario, which, outdir, files, args=None, ini=None):
    args = args or {}
    os.makedirs(outdir, exist_ok=True)
    backup_state()
    base_ini(outdir)
    for (s, k, v) in (ini or []):
        ini_set(s, k, v)
    app = App(which, files)
    time.sleep(1.5)
    try:
        SCEN[scenario](app, args)
    finally:
        app.quit()
        restore_state()
    return newest_wav(outdir)


if __name__ == "__main__":
    sc, which = sys.argv[1], sys.argv[2]
    out = sys.argv[3] if len(sys.argv) > 3 else os.path.join(TMP, "rec", f"{sc}_{which}")
    files = sys.argv[4:] or [os.path.join(AUDIO, "chirp44.flac")]
    print(run(sc, which, out, files))
