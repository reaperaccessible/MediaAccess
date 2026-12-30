"""v2.82 (Jack): MP3 test files with ID3v2.2 / 2.3 / 2.4 tags, valid and broken,
in tmp\\jack\\, plus tmp\\jack\\attendu.json with the values a correct reader
must give. The audio comes from a real MP3 in "Contents Tests" (copied, the
original is never written). Usage: py -I mk_id3.py"""
import json, os, struct

PROJ = r"C:\Claude\MediaAccess"
SRC = os.path.join(PROJ, "Contents Tests", "LES COWBOYS FRINGANTS - La fin du show.mp3")
OUT = os.path.join(PROJ, "tmp", "jack")


def audio_only():
    d = open(SRC, "rb").read()
    if d[:3] == b"ID3":
        size = (d[6] & 0x7F) << 21 | (d[7] & 0x7F) << 14 | (d[8] & 0x7F) << 7 | (d[9] & 0x7F)
        d = d[10 + size + (10 if d[5] & 0x10 else 0):]
    if len(d) > 128 and d[-128:-125] == b"TAG":
        d = d[:-128]
    return d[:400000]          # about 25 s: enough to play, small files


def syncsafe(n):
    return bytes([(n >> 21) & 0x7F, (n >> 14) & 0x7F, (n >> 7) & 0x7F, n & 0x7F])


def be(n, w):
    return n.to_bytes(w, "big")


def enc_text(s, enc):
    if enc == 0:
        return s.encode("latin-1")
    if enc == 1:
        return b"\xff\xfe" + s.encode("utf-16-le")
    if enc == 2:
        return s.encode("utf-16-be")
    return s.encode("utf-8")


def term(enc):
    return b"\x00\x00" if enc in (1, 2) else b"\x00"


def text_body(s, enc=0):
    return bytes([enc]) + enc_text(s, enc)


def txxx_body(desc, val, enc=0):
    return bytes([enc]) + enc_text(desc, enc) + term(enc) + enc_text(val, enc)


def comm_body(desc, text, enc=0):
    return bytes([enc]) + b"eng" + enc_text(desc, enc) + term(enc) + enc_text(text, enc)


def f22(fid, body):
    return fid.encode() + be(len(body), 3) + body


def f23(fid, body, flags=0):
    return fid.encode() + be(len(body), 4) + be(flags, 2) + body


def f24(fid, body, flags=0):
    return fid.encode() + syncsafe(len(body)) + be(flags, 2) + body


def tag(ver, frames, flags=0, pad=64, size=None):
    body = b"".join(frames) + b"\x00" * pad
    return b"ID3" + bytes([ver, 0, flags]) + syncsafe(len(body) if size is None else size) + body


def unsync(b):
    out = bytearray()
    for i, c in enumerate(b):
        out.append(c)
        if c == 0xFF and (i + 1 == len(b) or b[i + 1] == 0 or b[i + 1] >= 0xE0):
            out.append(0)
    return bytes(out)


def chap(f, ver, eid, start, end, title, enc=0):
    sub = f(("TIT2"), text_body(title, enc))
    return f("CHAP", eid.encode() + b"\x00" + be(start, 4) + be(end, 4) + b"\xff" * 8 + sub)


def main():
    os.makedirs(OUT, exist_ok=True)
    au = audio_only()
    files, want = {}, {}

    def put(name, t, title="", artist="", album="", gain="", comment="", chapters=None, crash_old=False):
        files[name] = t
        want[name] = dict(title=title, artist=artist, album=album, gain=gain, comment=comment,
                          chapters=chapters or [], crash_old=crash_old)

    std = dict(title="Titre Jack", artist="Artiste é", album="Album", gain="-6.50 dB")

    # (a) 2.2, first frame a 40000-byte PIC: middle size byte 0x9C -> the old reader crashes
    pic = b"\x00JPG\x03\x00" + bytes((i * 7) & 0xFF for i in range(40000 - 6))
    put("a_v22_pic_first.mp3", tag(2, [f22("PIC", pic), f22("TT2", text_body("Titre Jack")),
        f22("TP1", text_body("Artiste é")), f22("TAL", text_body("Album")),
        f22("TXX", txxx_body("REPLAYGAIN_TRACK_GAIN", "-6.50 dB"))]), crash_old=True, **std)

    # (b) 2.2, tiny first frame then a big PIC (tag over 64 KiB)
    big = b"\x00JPG\x03\x00" + b"\xff" * 100000
    put("b_v22_pic_after.mp3", tag(2, [f22("TT1", b"\x00"), f22("TT2", text_body("Titre Jack")),
        f22("TP1", text_body("Artiste é")), f22("TAL", text_body("Album")),
        f22("TXX", txxx_body("REPLAYGAIN_TRACK_GAIN", "-6.50 dB")), f22("PIC", big)]), **std)

    # (c) 2.2, small frames only, UTF-16 TXX
    put("c_v22_small.mp3", tag(2, [f22("TT2", text_body("Titre Jack")), f22("TP1", text_body("Artiste é")),
        f22("TP2", text_body("Groupe")), f22("TAL", text_body("Album")), f22("TYE", text_body("1999")),
        f22("TRK", text_body("3/12")), f22("TPA", text_body("1/2")), f22("TCO", text_body("Rock")),
        f22("COM", comm_body("", "Un commentaire")),
        f22("TXX", txxx_body("REPLAYGAIN_TRACK_GAIN", "-6.50 dB", 1))]),
        comment="Un commentaire", **std)

    # (d) 2.2 with the compression flag: ignored
    put("d_v22_compressed.mp3", tag(2, [f22("TT2", text_body("Titre Jack"))], flags=0x40))

    # (e) 2.3, broken frame (size high byte 0x80) before TIT2: the old reader crashes
    bad = b"TXXX" + b"\x80\x00\x00\x10" + b"\x00\x00" + b"\x00" * 16
    put("e_v23_corrupt.mp3", tag(3, [bad, f23("TIT2", text_body("Titre Jack"))]), crash_old=True)

    # (f) 2.3 and 2.4, same content; UTF-16 and Latin-1 TXXX; iTunNORM comment first
    for ver, f in ((3, f23), (4, f24)):
        put(f"f_v2{ver}_full.mp3", tag(ver, [f("TIT2", text_body("Titre Jack")),
            f("TPE1", text_body("Artiste é", 1)), f("TALB", text_body("Album", 3)),
            f("COMM", comm_body("iTunNORM", " 0000044E 00000000")), f("COMM", comm_body("", "Un commentaire")),
            f("TXXX", txxx_body("REPLAYGAIN_TRACK_GAIN", "-6.50 dB", 1)),
            f("TXXX", txxx_body("REPLAYGAIN_ALBUM_GAIN", "-7.00 dB"))]),
            comment="Un commentaire", **std)

    # (g) chapters, 2.3 and 2.4, a Latin-1 accented title
    for ver, f in ((3, f23), (4, f24)):
        put(f"g_v2{ver}_chapters.mp3", tag(ver, [f("TIT2", text_body("Chapitres")),
            chap(f, ver, "ch0", 0, 5000, "Début"), chap(f, ver, "ch1", 5000, 12000, "Deuxième", 1),
            chap(f, ver, "ch2", 12000, 20000, "Fin")]), title="Chapitres",
            chapters=[[0, "Début"], [5000, "Deuxième"], [12000, "Fin"]])

    # (h1) 2.4, unsynchronisation by the header flag only
    # (in 2.4 each frame is unsynchronised on its own, its size counts the stored bytes)
    frames = f24("TIT2", unsync(text_body("Tÿé"))) + f24("TPE1", unsync(text_body("Artiste é")))
    body = frames + b"\x00" * 32
    put("h1_v24_unsync.mp3", b"ID3\x04\x00\x80" + syncsafe(len(body)) + body, title="Tÿé", artist="Artiste é")

    # (h2) 2.4 with plain (iTunes) frame sizes over 127
    longt = "Titre long " + "x" * 200
    raw = lambda fid, b: fid.encode() + be(len(b), 4) + b"\x00\x00" + b
    put("h2_v24_itunes.mp3", tag(4, [raw("TIT2", text_body(longt)), raw("TPE1", text_body("Artiste é"))]),
        title=longt, artist="Artiste é")

    # (h3) 2.3 grouping byte
    put("h3_v23_group.mp3", tag(3, [f23("TIT2", b"\x07" + text_body("Titre Jack"), flags=0x0020)]),
        title="Titre Jack")

    # (h4) tag size larger than the file
    put("h4_size_too_big.mp3", tag(3, [f23("TIT2", text_body("Titre Jack"))], pad=0, size=5000000),
        title="Titre Jack")

    # (h5) truncated last frame
    put("h5_truncated.mp3", tag(3, [f23("TIT2", text_body("Titre Jack")),
        b"TPE1" + be(5000, 4) + b"\x00\x00" + text_body("Art")], pad=0), title="Titre Jack")

    # (h6) extended header with a wrong size: tag ignored
    put("h6_ext_bad.mp3", tag(3, [b"\x00\x00\xff\xff" + b"\x00" * 6, f23("TIT2", text_body("Titre Jack"))],
        flags=0x40))

    for name, t in files.items():
        with open(os.path.join(OUT, name), "wb") as fh:
            fh.write(t + au)
    with open(os.path.join(OUT, "attendu.json"), "w", encoding="utf-8") as fh:
        json.dump(want, fh, ensure_ascii=False, indent=1)
    # Same values for the C++ test, one "file<TAB>key<TAB>value" per line.
    with open(os.path.join(OUT, "attendu.tsv"), "w", encoding="utf-8", newline="\n") as fh:
        for name, w in want.items():
            for k in ("title", "artist", "album", "gain", "comment"):
                fh.write(f"{name}\t{k}\t{w[k]}\n")
            fh.write(f"{name}\tchapters\t{len(w['chapters'])}\n")
            for ms, t in w["chapters"]:
                fh.write(f"{name}\tchap\t{ms}|{t}\n")
    print(len(files), "files in", OUT)


if __name__ == "__main__":
    main()
