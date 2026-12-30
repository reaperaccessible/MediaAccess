// id3v2.cpp — v2.82 (Jack): bounds-checked ID3v2.2 / 2.3 / 2.4 reader.
//
// The pre-2.82 readers in player.cpp assumed 10-byte frame headers (2.3/2.4)
// and built frame sizes as `int` from shifted bytes. On a 2.2 tag (6-byte frame
// headers) a frame of 32-64 KiB (a PIC cover) made that size negative, the
// pointer wrapped past the bound check, and MediaAccess crashed on load. Here
// every size is unsigned, every check compares against the bytes that remain,
// and the 2.2 layout is read as such.
#include "mediaaccess/id3v2.h"

#include <cstring>
#include <vector>

namespace mediaaccess {
namespace id3 {
namespace {

constexpr int kMaxFrames = 4096;

uint32_t Syncsafe(const uint8_t* p) {
    return ((uint32_t)(p[0] & 0x7F) << 21) | ((uint32_t)(p[1] & 0x7F) << 14) |
           ((uint32_t)(p[2] & 0x7F) << 7) | (uint32_t)(p[3] & 0x7F);
}
uint32_t Be32(const uint8_t* p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}
uint32_t Be24(const uint8_t* p) {
    return ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) | (uint32_t)p[2];
}

// "FF 00" -> "FF" (ID3 unsynchronisation undone).
void Resync(const uint8_t* p, size_t n, std::vector<uint8_t>& out) {
    out.clear();
    out.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        out.push_back(p[i]);
        if (p[i] == 0xFF && i + 1 < n && p[i + 1] == 0x00) ++i;
    }
}

bool ValidId(const uint8_t* p, int len) {
    for (int i = 0; i < len; ++i) {
        const uint8_t c = p[i];
        if (!((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return false;
    }
    return true;
}

void MapId22(const uint8_t* p, char out[5]) {
    static const char* const kMap[][2] = {
        {"TT2", "TIT2"}, {"TP1", "TPE1"}, {"TP2", "TPE2"}, {"TAL", "TALB"}, {"TYE", "TYER"},
        {"TRK", "TRCK"}, {"TPA", "TPOS"}, {"TCO", "TCON"}, {"COM", "COMM"}, {"TXX", "TXXX"},
    };
    for (const auto& m : kMap) {
        if (memcmp(p, m[0], 3) == 0) { memcpy(out, m[1], 5); return; }
    }
    out[0] = (char)p[0]; out[1] = (char)p[1]; out[2] = (char)p[2]; out[3] = 0; out[4] = 0;
}

void AppendUtf8(std::string& s, uint32_t cp) {
    if (cp < 0x80) {
        s.push_back((char)cp);
    } else if (cp < 0x800) {
        s.push_back((char)(0xC0 | (cp >> 6)));
        s.push_back((char)(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        s.push_back((char)(0xE0 | (cp >> 12)));
        s.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        s.push_back((char)(0x80 | (cp & 0x3F)));
    } else {
        s.push_back((char)(0xF0 | (cp >> 18)));
        s.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
        s.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
        s.push_back((char)(0x80 | (cp & 0x3F)));
    }
}

// Decodes one string in encoding `enc` (0 Latin-1, 1 UTF-16 + BOM, 2 UTF-16BE,
// 3 UTF-8), stopping at its terminator or at n.
std::string Decode(uint8_t enc, const uint8_t* p, size_t n) {
    std::string s;
    if (enc == 0) {
        for (size_t i = 0; i < n && p[i]; ++i) AppendUtf8(s, p[i]);
    } else if (enc == 3) {
        for (size_t i = 0; i < n && p[i]; ++i) s.push_back((char)p[i]);
    } else if (enc == 1 || enc == 2) {
        bool bigEndian = (enc == 2);
        size_t i = 0;
        if (enc == 1 && n >= 2) {
            if (p[0] == 0xFF && p[1] == 0xFE) { bigEndian = false; i = 2; }
            else if (p[0] == 0xFE && p[1] == 0xFF) { bigEndian = true; i = 2; }
            // no byte-order mark: little-endian, nothing skipped
        }
        for (; i + 1 < n; i += 2) {
            uint32_t u = bigEndian ? ((uint32_t)p[i] << 8 | p[i + 1]) : ((uint32_t)p[i + 1] << 8 | p[i]);
            if (u == 0) break;
            if (u >= 0xD800 && u <= 0xDBFF && i + 3 < n) {
                uint32_t lo = bigEndian ? ((uint32_t)p[i + 2] << 8 | p[i + 3]) : ((uint32_t)p[i + 3] << 8 | p[i + 2]);
                if (lo >= 0xDC00 && lo <= 0xDFFF) {
                    AppendUtf8(s, 0x10000 + ((u - 0xD800) << 10) + (lo - 0xDC00));
                    i += 2;
                    continue;
                }
            }
            if (u >= 0xD800 && u <= 0xDFFF) u = 0xFFFD;
            AppendUtf8(s, u);
        }
    }
    return s;
}

// Offset of the terminator of the string starting at p, and its length
// (1 for encodings 0/3, 2 for 1/2 at an even offset); n if none.
size_t FindTerm(uint8_t enc, const uint8_t* p, size_t n, size_t* termLen) {
    if (enc == 1 || enc == 2) {
        *termLen = 2;
        for (size_t i = 0; i + 1 < n; i += 2)
            if (p[i] == 0 && p[i + 1] == 0) return i;
        return n;
    }
    *termLen = 1;
    for (size_t i = 0; i < n; ++i)
        if (p[i] == 0) return i;
    return n;
}

bool EqualNoCase(const std::string& a, const char* b) {
    size_t i = 0;
    for (; i < a.size() && b[i]; ++i) {
        char x = a[i], y = b[i];
        if (x >= 'a' && x <= 'z') x = (char)(x - 32);
        if (y >= 'a' && y <= 'z') y = (char)(y - 32);
        if (x != y) return false;
    }
    return i == a.size() && b[i] == 0;
}

// Does a frame of `size` bytes, whose data starts at `data`, end on a sane spot?
bool Lands(const uint8_t* data, const uint8_t* end, uint32_t size, size_t hdr, int idLen) {
    const size_t rem = (size_t)(end - data);
    if (size > rem) return false;
    const size_t after = rem - size;
    if (after == 0 || after < hdr) return true;
    const uint8_t* q = data + size;
    return q[0] == 0 || ValidId(q, idLen);
}

bool Walk(int ver, const uint8_t* p, const uint8_t* end, bool tagUnsync24, bool alreadyResynced,
          const std::function<bool(const Frame&)>& fn) {
    const size_t hdr = (ver == 2) ? 6 : 10;
    const int idLen = (ver == 2) ? 3 : 4;
    std::vector<uint8_t> buf;
    for (int count = 0; p < end && (size_t)(end - p) >= hdr && count < kMaxFrames; ++count) {
        if (p[0] == 0) break;                       // padding
        if (!ValidId(p, idLen)) break;              // junk: stop here
        uint32_t size;
        if (ver == 2) {
            size = Be24(p + 3);
        } else if (ver == 3) {
            size = Be32(p + 4);
        } else {
            // 2.4: syncsafe; some iTunes versions wrote plain sizes instead.
            const bool notSyncsafe = ((p[4] | p[5] | p[6] | p[7]) & 0x80) != 0;
            const uint32_t s1 = Syncsafe(p + 4), s2 = Be32(p + 4);
            if (!notSyncsafe && Lands(p + hdr, end, s1, hdr, idLen)) size = s1;
            else if (Lands(p + hdr, end, s2, hdr, idLen)) size = s2;
            else size = notSyncsafe ? s2 : s1;
        }
        const size_t rem = (size_t)(end - p) - hdr;
        if (size > rem) break;                      // truncated frame
        const uint8_t* d = p + hdr;
        size_t n = size;
        const uint16_t flags = (ver == 2) ? 0 : (uint16_t)((p[8] << 8) | p[9]);
        Frame f{};
        if (ver == 2) MapId22(p, f.id);
        else { memcpy(f.id, p, 4); f.id[4] = 0; }
        p = p + hdr + size;                         // next frame

        bool skip = false, unsync = false;
        if (ver == 3) {
            if (flags & 0x00C0) skip = true;        // compressed or encrypted
            else if (flags & 0x0020) {              // grouping byte
                if (n < 1) skip = true; else { ++d; --n; }
            }
        } else if (ver == 4) {
            size_t extra = 0;
            if (flags & 0x0008) skip = true;        // compressed
            if (flags & 0x0040) extra += 1;         // grouping
            if (flags & 0x0004) { extra += 1; skip = true; }   // encrypted
            if (flags & 0x0001) extra += 4;         // data length indicator
            if (extra > n) skip = true; else { d += extra; n -= extra; }
            unsync = !alreadyResynced && ((flags & 0x0002) || tagUnsync24);
        }
        if (skip) continue;
        if (unsync) {
            Resync(d, n, buf);
            f.data = buf.data();
            f.size = buf.size();
            f.resynced = true;
        } else {
            f.data = d;
            f.size = n;
            f.resynced = alreadyResynced;
        }
        if (!fn(f)) return true;
    }
    return true;
}

} // namespace

int Version(const uint8_t* tag, size_t avail) {
    if (!tag || avail < 10) return 0;
    if (tag[0] != 'I' || tag[1] != 'D' || tag[2] != '3') return 0;
    if (tag[3] < 2 || tag[3] > 4 || tag[4] == 0xFF) return 0;
    return tag[3];
}

size_t DeclaredLength(const uint8_t* tag, size_t avail) {
    if (!Version(tag, avail)) return 0;
    return 10 + (size_t)Syncsafe(tag + 6);
}

bool ForEachFrame(const uint8_t* tag, size_t avail, const std::function<bool(const Frame&)>& fn) {
    const int ver = Version(tag, avail);
    if (!ver) return false;
    const uint8_t flags = tag[5];
    if (ver == 2 && (flags & 0x40)) return false;   // 2.2: compressed tag
    size_t len = DeclaredLength(tag, avail);
    if (len > avail) len = avail;                   // never past what is there
    const uint8_t* p = tag + 10;
    const uint8_t* end = tag + len;                 // the footer is never read
    std::vector<uint8_t> whole;
    const bool tagUnsync = (flags & 0x80) != 0;
    if (tagUnsync && ver < 4) {                     // 2.2/2.3: the whole tag
        Resync(p, (size_t)(end - p), whole);
        p = whole.data();
        end = p + whole.size();
    }
    if (flags & 0x40) {                             // extended header
        const size_t rem = (size_t)(end - p);
        if (rem < 4) return false;
        if (ver == 3) {
            const uint32_t e = Be32(p);             // does not count itself
            if (e > rem - 4) return false;
            p += 4 + e;
        } else {
            const uint32_t e = Syncsafe(p);         // counts itself
            if (e < 6 || e > rem) return false;
            p += e;
        }
    }
    return Walk(ver, p, end, ver == 4 && tagUnsync, ver < 4 && tagUnsync, fn);
}

bool ForEachSubFrame(int version, const uint8_t* data, size_t size, bool alreadyResynced,
                     const std::function<bool(const Frame&)>& fn) {
    if (!data || version < 2 || version > 4) return false;
    return Walk(version, data, data + size, false, alreadyResynced, fn);
}

std::string DecodeTextBody(const uint8_t* data, size_t size) {
    if (!data || size < 1) return "";
    return Decode(data[0], data + 1, size - 1);
}

std::string Text(const uint8_t* tag, size_t avail, const char* id4) {
    std::string out;
    ForEachFrame(tag, avail, [&](const Frame& f) {
        if (strcmp(f.id, id4) != 0) return true;
        out = DecodeTextBody(f.data, f.size);
        return false;
    });
    return out;
}

std::string UserText(const uint8_t* tag, size_t avail, const char* desc) {
    std::string out;
    ForEachFrame(tag, avail, [&](const Frame& f) {
        if (strcmp(f.id, "TXXX") != 0 || f.size < 2) return true;
        const uint8_t enc = f.data[0];
        const uint8_t* s = f.data + 1;
        const size_t n = f.size - 1;
        size_t tl = 1;
        const size_t t = FindTerm(enc, s, n, &tl);
        if (!EqualNoCase(Decode(enc, s, t), desc)) return true;
        if (t + tl <= n) out = Decode(enc, s + t + tl, n - t - tl);
        return false;
    });
    return out;
}

std::string Comment(const uint8_t* tag, size_t avail) {
    std::string empty, other;
    bool haveEmpty = false, haveOther = false;
    ForEachFrame(tag, avail, [&](const Frame& f) {
        if (strcmp(f.id, "COMM") != 0 || f.size < 5) return true;
        const uint8_t enc = f.data[0];
        const uint8_t* s = f.data + 4;              // after encoding + language
        const size_t n = f.size - 4;
        size_t tl = 1;
        const size_t t = FindTerm(enc, s, n, &tl);
        const std::string desc = Decode(enc, s, t);
        const std::string text = (t + tl <= n) ? Decode(enc, s + t + tl, n - t - tl) : std::string();
        if (desc.empty()) { empty = text; haveEmpty = true; return false; }
        if (!haveOther && desc.compare(0, 4, "iTun") != 0) { other = text; haveOther = true; }
        return true;
    });
    return haveEmpty ? empty : other;
}

std::vector<ChapterEntry> Chapters(const uint8_t* tag, size_t avail) {
    std::vector<ChapterEntry> out;
    const int ver = Version(tag, avail);
    if (ver < 3) return out;                        // CHAP does not exist in 2.2
    ForEachFrame(tag, avail, [&](const Frame& f) {
        if (strcmp(f.id, "CHAP") != 0) return true;
        size_t e = 0;                               // element id, zero-terminated
        while (e < f.size && f.data[e]) ++e;
        if (e + 17 > f.size) return true;           // id + 0 + 4 times of 4 bytes
        ChapterEntry ch{Be32(f.data + e + 1), std::string()};
        ForEachSubFrame(ver, f.data + e + 17, f.size - e - 17, f.resynced, [&](const Frame& s) {
            if (strcmp(s.id, "TIT2") != 0) return true;
            ch.title = DecodeTextBody(s.data, s.size);
            return false;
        });
        out.push_back(std::move(ch));
        if (out.size() >= 10000) return false;
        return true;
    });
    return out;
}

} // namespace id3
} // namespace mediaaccess
