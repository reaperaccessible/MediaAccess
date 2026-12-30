// v2.82 (Jack) — the pre-2.82 ID3 readers of src/player.cpp (GetID3v2Frame,
// ParseID3v2TextFrame reduced to Latin-1/UTF-8, ID3v2Txxx), copied as they
// were, so id3_test.exe --old can show the test catches their fault.
#include <cstring>
#include <string>
#include <algorithm>

static std::string ParseText(const unsigned char* data, size_t size) {
    if (!data || size < 1) return "";
    return std::string((const char*)data + 1, size - 1);
}

static std::string GetID3v2Frame(const unsigned char* tag, const char* frameId) {
    if (!tag || !frameId) return "";
    if (tag[0] != 'I' || tag[1] != 'D' || tag[2] != '3') return "";
    unsigned char version = tag[3];
    unsigned char flags = tag[5];
    size_t tagSize = ((tag[6] & 0x7F) << 21) | ((tag[7] & 0x7F) << 14) |
                     ((tag[8] & 0x7F) << 7) | (tag[9] & 0x7F);
    const unsigned char* pos = tag + 10;
    const unsigned char* end = tag + 10 + tagSize;
    if (flags & 0x40) {
        size_t extSize = (pos[0] << 24) | (pos[1] << 16) | (pos[2] << 8) | pos[3];
        pos += 4 + extSize;
    }
    while (pos < end - 10) {
        char id[5] = {(char)pos[0], (char)pos[1], (char)pos[2], (char)pos[3], 0};
        if (id[0] == 0) break;
        size_t frameSize;
        if (version >= 4) {
            frameSize = ((pos[4] & 0x7F) << 21) | ((pos[5] & 0x7F) << 14) |
                        ((pos[6] & 0x7F) << 7) | (pos[7] & 0x7F);
        } else {
            frameSize = (pos[4] << 24) | (pos[5] << 16) | (pos[6] << 8) | pos[7];
        }
        pos += 10;
        if (frameSize == 0 || pos + frameSize > end) break;
        if (strcmp(id, frameId) == 0) return ParseText(pos, frameSize);
        pos += frameSize;
    }
    return "";
}

static std::string ID3v2Txxx(const unsigned char* tag, const char* desc) {
    if (!tag || tag[0] != 'I' || tag[1] != 'D' || tag[2] != '3') return "";
    const unsigned char version = tag[3];
    size_t size = ((tag[6] & 0x7F) << 21) | ((tag[7] & 0x7F) << 14) | ((tag[8] & 0x7F) << 7) | (tag[9] & 0x7F);
    const unsigned char* p = tag + 10;
    const unsigned char* end = tag + 10 + size;
    if (tag[5] & 0x40) p += 4 + ((p[0] << 24) | (p[1] << 16) | (p[2] << 8) | p[3]);
    while (p + 10 < end && p[0]) {
        size_t fs = version >= 4
            ? (((p[4] & 0x7F) << 21) | ((p[5] & 0x7F) << 14) | ((p[6] & 0x7F) << 7) | (p[7] & 0x7F))
            : ((size_t)(p[4] << 24) | (p[5] << 16) | (p[6] << 8) | p[7]);
        const unsigned char* d = p + 10;
        if (fs == 0 || d + fs > end) break;
        if (memcmp(p, "TXXX", 4) == 0 && fs > 2) {
            std::string text((const char*)d + 1, fs - 1);
            size_t z = text.find('\0');
            if (z != std::string::npos && _stricmp(text.substr(0, z).c_str(), desc) == 0) {
                std::string v = text.substr(z + 1);
                v.erase(std::find(v.begin(), v.end(), '\0'), v.end());
                return v;
            }
        }
        p = d + fs;
    }
    return "";
}

std::string OldTitle(const unsigned char* tag) { return GetID3v2Frame(tag, "TIT2"); }
std::string OldGain(const unsigned char* tag) { return ID3v2Txxx(tag, "REPLAYGAIN_TRACK_GAIN"); }
