"""Close (or check) Lee's installed MediaAccess: py installed.py close|check"""
import ctypes, ctypes.wintypes as W, subprocess, sys, time

u32 = ctypes.WinDLL("user32", use_last_error=True)
EnumProc = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
EXE = r"C:\Program Files\MediaAccess\MediaAccess.exe"


def pids():
    out = subprocess.run(["powershell", "-NoProfile", "-Command",
                          "Get-Process MediaAccess -ErrorAction SilentlyContinue | "
                          "Where-Object { $_.Path -eq '%s' } | ForEach-Object { $_.Id }" % EXE],
                         capture_output=True, text=True).stdout.split()
    return [int(p) for p in out]


def windows(pid):
    found = []
    buf = ctypes.create_unicode_buffer(64)

    def cb(h, l):
        p = W.DWORD()
        u32.GetWindowThreadProcessId(h, ctypes.byref(p))
        if p.value == pid:
            u32.GetClassNameW(h, buf, 64)
            found.append((h, buf.value))
        return True
    u32.EnumWindows(EnumProc(cb), 0)
    return found


if __name__ == "__main__":
    what = sys.argv[1]
    ps = pids()
    print("installed pids:", ps)
    if what == "close":
        for pid in ps:
            for h, c in windows(pid):
                if c == "MediaAccessWindow":
                    print("closing", h)
                    u32.PostMessageW(h, 0x111, 102, 0)
        for _ in range(60):
            if not pids():
                break
            time.sleep(0.25)
        print("still running:", pids())
