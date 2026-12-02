"""v2.81 (Spring): an old keymap with the bookmark on the comma is fixed at
startup. Uses a throw-away keymap "TestSpring" in the user keymaps folder;
the other keymaps there must not change. Usage: py -I virgule_test.py"""
import hashlib, os, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H

KDIR = os.path.join(os.environ["APPDATA"], "MediaAccess", "KeyMaps")
TEST = os.path.join(KDIR, "TestSpring.MediaAccessKeyMap")
SHIPPED = os.path.join(H.PROJ, "KeyMaps", "FR-FR.MediaAccessKeyMap")


def hashes():
    return {f: hashlib.sha256(open(os.path.join(KDIR, f), "rb").read()).hexdigest()
            for f in os.listdir(KDIR) if f != os.path.basename(TEST)}


def lines(path, *ids):
    out = {}
    for l in open(path, encoding="utf-8"):
        k = l.split("=", 1)[0].strip()
        if k in ids:
            out[k] = l.strip()
    return out


def main():
    before = hashes()
    src = open(SHIPPED, encoding="utf-8").read().splitlines()
    old = []
    for l in src:
        k = l.split("=", 1)[0].strip()
        if k == "NAME":
            l = "NAME=TestSpring"
        elif k == "BOOKMARK_ADD":
            l = "BOOKMARK_ADD = OEMComma"         # the pre-1.75 FR-FR default
        elif k in ("SEEK_UNIT_DECREASE", "BOOKMARK_ADD_NAMED"):
            continue                              # lost in the 1.75 dedup / not there yet
        old.append(l)
    with open(TEST, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("\n".join(old) + "\n")
    print("before:", lines(TEST, "BOOKMARK_ADD", "SEEK_UNIT_DECREASE", "BOOKMARK_ADD_NAMED"))
    H.backup_state()
    H.base_ini(os.path.join(H.PROJ, "tmp", "virgule"))
    H.ini_set("Actions", "CurrentKeyMap", "TestSpring")
    try:
        app = H.App("new", [])
        time.sleep(3.0)
        app.quit()
        print("after: ", lines(TEST, "BOOKMARK_ADD", "SEEK_UNIT_DECREASE", "BOOKMARK_ADD_NAMED"))
    finally:
        H.restore_state()
        os.remove(TEST)
    print("other keymaps unchanged:", hashes() == before)


if __name__ == "__main__":
    main()
