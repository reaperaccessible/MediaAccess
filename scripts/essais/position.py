"""Position shown in the status bar, old vs new: time from BEGINNING to each
displayed second change (status bar refreshed every 250 ms, polled 10 ms)."""
import ctypes, ctypes.wintypes as W, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H

u32 = H.u32
EnumChild = ctypes.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)


def status_hwnd(main):
    found = []
    buf = ctypes.create_unicode_buffer(64)

    def cb(h, l):
        u32.GetClassNameW(h, buf, 64)
        if buf.value.lower() == "msctls_statusbar32":
            found.append(h)
        return True
    u32.EnumChildWindows(main, EnumChild(cb), 0)
    return found[0] if found else None


def text(h):
    buf = ctypes.create_unicode_buffer(256)
    u32.SendMessageW(h, 0x000D, 256, buf)   # WM_GETTEXT
    return buf.value


def measure(which, algo, extra_ini=()):
    out = os.path.join(H.TMP, "rec", "pos")
    os.makedirs(out, exist_ok=True)
    H.backup_state()
    H.base_ini(out)
    H.ini_set("Advanced", "TempoAlgorithm", algo)
    for s, k, v in extra_ini:
        H.ini_set(s, k, v)
    app = H.App(which, [os.path.join(H.AUDIO, "long90.flac")])
    res = []
    try:
        time.sleep(2.0)
        sb = status_hwnd(app.hwnd)
        for rep in range(2):
            app.cmd("BEGINNING")
            t0 = time.perf_counter()
            last = text(sb)
            changes = []
            while time.perf_counter() - t0 < 6.2:
                s = text(sb)
                if s != last:
                    changes.append((time.perf_counter() - t0, s.split(" / ")[0]))
                    last = s
                time.sleep(0.01)
            res.append(changes)
            app.cmd("FWD_30S", 0.0)
            t1 = time.perf_counter()
            last = text(sb)
            while time.perf_counter() - t1 < 1.5:
                s = text(sb)
                if s != last:
                    res.append([("after +30s", round(time.perf_counter() - t1, 3), s.split(" / ")[0])])
                    break
                time.sleep(0.01)
    finally:
        app.quit()
        H.restore_state()
    return res


if __name__ == "__main__":
    for algo in (0, 1, 2):
        for which in ("old", "new"):
            r = measure(which, algo, [("Playback", "Tempo", sys.argv[1])] if len(sys.argv) > 1 else [])
            for ch in r:
                if ch and isinstance(ch[0][0], str):
                    print(f"algo {algo} {which}: {ch[0]}")
                    continue
                # offset of each "m:ss" transition vs its nominal second
                offs = []
                for t, s in ch:
                    try:
                        m, ss = s.split(":")
                        sec = int(m) * 60 + int(ss)
                    except ValueError:
                        continue
                    if 1 <= sec <= 5:
                        offs.append(t - sec)
                if offs:
                    print(f"algo {algo} {which}: lag of displayed seconds mean {sum(offs)/len(offs)*1000:+.0f} ms "
                          f"(n={len(offs)}, min {min(offs)*1000:+.0f}, max {max(offs)*1000:+.0f})")
