"""Named bookmarks (v2.80), window messages only: an old database (no name
column) gets the column and keeps its bookmarks; a CD track says
"Pas de signet ici". Usage: py -I signets_test2.py"""
import os, sqlite3, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import harness as H
from nvda_test import ECOUTE, TEMOIN, tail

DB = os.path.join(H.PROJ, "MediaAccess.db")
SONG = os.path.join(H.PROJ, "Contents Tests", "Test sans tags stereo.wav")


def said(pos):
    return [l.split("|", 1)[1].strip() for l in tail(pos).splitlines() if " speak " in f" {l} " and "|" in l]


def cols():
    con = sqlite3.connect(DB)
    try:
        c = [r[1] for r in con.execute("PRAGMA table_info(bookmarks)")]
        rows = con.execute("SELECT * FROM bookmarks").fetchall()
        return c, rows
    finally:
        con.close()


def main():
    H.backup_state()
    H.base_ini(os.path.join(H.PROJ, "tmp", "signets"))
    try:
        # an old-style database: the bookmarks table as in 2.79, one bookmark
        for f in ("MediaAccess.db", "MediaAccess.db-wal", "MediaAccess.db-shm"):
            p = os.path.join(H.PROJ, f)
            if os.path.exists(p):
                os.remove(p)
        con = sqlite3.connect(DB)
        con.execute("CREATE TABLE bookmarks (id INTEGER PRIMARY KEY AUTOINCREMENT, path TEXT NOT NULL,"
                    " position REAL NOT NULL, created INTEGER NOT NULL)")
        con.execute("INSERT INTO bookmarks (path, position, created) VALUES (?, 12.5, 1)", (SONG,))
        con.commit()
        con.close()
        print("before:", cols(), flush=True)

        app = H.App("new", [SONG])
        time.sleep(2.5)
        pos = os.path.getsize(ECOUTE)
        app.cmd(800, 1.5)                    # M
        print("M on a file:", said(pos), flush=True)
        app.quit()
        print("after:", cols(), flush=True)

        app = H.App("new", [r"E:\Track01.cda"])
        time.sleep(4.0)
        pos = os.path.getsize(ECOUTE)
        app.cmd(800, 1.5)                    # M
        app.cmd(804, 1.5)                    # Shift+M
        print("M and Shift+M on a CD track:", said(pos), flush=True)
        app.quit()
        print("at the end:", cols(), flush=True)
    finally:
        H.restore_state()


if __name__ == "__main__":
    open(TEMOIN, "w").close()
    try:
        main()
    finally:
        os.remove(TEMOIN)
        open(ECOUTE, "w").close()
