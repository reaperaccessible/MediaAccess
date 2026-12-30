"""v2.82 (Jack): open each tmp\\jack\\*.mp3 with the dev copy ("new") or the
2.81 copy ("old"): did it crash, and what does the window title say.
Usage: py -I id3_app_test.py old|new"""
import json, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H

JACK = os.path.join(H.PROJ, "tmp", "jack")


def main(which):
    want = json.load(open(os.path.join(JACK, "attendu.json"), encoding="utf-8"))
    H.backup_state()
    H.base_ini(os.path.join(JACK, "rec"))
    res = {}
    try:
        for name in sorted(want):
            try:
                app = H.App(which, [os.path.join(JACK, name)])
            except RuntimeError as e:
                if "main window" not in str(e):
                    raise
                res[name] = (False, "")
                print(f"CRASH {name:24s} (before the window)")
                for _ in range(20):          # let the dead process leave
                    if not H.running_copies():
                        break
                    time.sleep(0.5)
                continue
            time.sleep(3.0)
            alive = app.p.poll() is None
            title = app.title() if alive else ""
            if alive:
                app.quit()
            res[name] = (alive, title)
            print(f"{'ok   ' if alive else 'CRASH'} {name:24s} {title}")
            time.sleep(0.5)
    finally:
        H.restore_state()
    return res


if __name__ == "__main__":
    main(sys.argv[1])
