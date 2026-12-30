// v2.82 (Jack) — test of src/id3v2.cpp, built by build_id3_test.bat.
//   id3_test.exe <dir>          checks every file of attendu.tsv, then fuzzes
//   id3_test.exe --old <file>   runs the pre-2.82 reader (id3_old.cpp) on one file
// Every tag is copied so that it ends exactly where a no-access guard page
// begins (another guard page sits before it): any read past the bytes a reader
// may use faults at once and the program dies. (AddressSanitizer is not
// installed in the Build Tools; the guard pages do the same job for reads.)
// Exit code 0 = pass.
#include <windows.h>
#include "mediaaccess/id3v2.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

std::string OldTitle(const unsigned char* tag);           // id3_old.cpp
std::string OldGain(const unsigned char* tag);

namespace id3 = mediaaccess::id3;

static std::vector<uint8_t> ReadFile(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

// What BASS_TAG_ID3V2_BINARY gives: the tag, at most what the file holds.
static std::vector<uint8_t> TagOf(const std::vector<uint8_t>& file) {
    size_t n = id3::DeclaredLength(file.data(), file.size());
    if (n == 0) n = file.size() < 10 ? file.size() : 10;
    if (n > file.size()) n = file.size();
    return std::vector<uint8_t>(file.begin(), file.begin() + n);
}

static void ReadAll(const uint8_t* t, size_t n, std::map<std::string, std::string>& got) {
    got["title"] = id3::Text(t, n, "TIT2");
    got["artist"] = id3::Text(t, n, "TPE1");
    got["album"] = id3::Text(t, n, "TALB");
    got["gain"] = id3::UserText(t, n, "REPLAYGAIN_TRACK_GAIN");
    got["comment"] = id3::Comment(t, n);
    auto ch = id3::Chapters(t, n);
    got["chapters"] = std::to_string(ch.size());
    std::string all;
    for (auto& c : ch) all += std::to_string(c.startMs) + "|" + c.title + "\n";
    got["chap"] = all;
}

// [guard page][data pages, tag at their very end][guard page]
class Guarded {
public:
    explicit Guarded(const std::vector<uint8_t>& v) {
        const size_t page = 4096;
        dataPages_ = (v.size() + page - 1) / page;
        if (dataPages_ == 0) dataPages_ = 1;
        total_ = (dataPages_ + 2) * page;
        base_ = (uint8_t*)VirtualAlloc(nullptr, total_, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
        DWORD old;
        VirtualProtect(base_, page, PAGE_NOACCESS, &old);
        VirtualProtect(base_ + (dataPages_ + 1) * page, page, PAGE_NOACCESS, &old);
        ptr_ = base_ + (dataPages_ + 1) * page - v.size();
        if (!v.empty()) memcpy(ptr_, v.data(), v.size());
    }
    ~Guarded() { VirtualFree(base_, 0, MEM_RELEASE); }
    const uint8_t* data() const { return ptr_; }
private:
    uint8_t* base_ = nullptr;
    uint8_t* ptr_ = nullptr;
    size_t dataPages_ = 0, total_ = 0;
};

static void ReadExact(const std::vector<uint8_t>& tag, std::map<std::string, std::string>& got) {
    Guarded g(tag);
    ReadAll(g.data(), tag.size(), got);
}

int main(int argc, char** argv) {
    if (argc == 3 && strcmp(argv[1], "--old") == 0) {
        std::vector<uint8_t> tag = TagOf(ReadFile(argv[2]));
        Guarded buf(tag);
        std::string t = OldTitle(buf.data());
        std::string g = OldGain(buf.data());
        printf("old reader: title=[%s] gain=[%s]\n", t.c_str(), g.c_str());
        return 0;
    }
    if (argc != 2) { fprintf(stderr, "usage: id3_test <dir> | --old <file>\n"); return 2; }
    const std::string dir = argv[1];

    // 1. expected values
    std::map<std::string, std::map<std::string, std::string>> want;
    {
        std::ifstream f(dir + "\\attendu.tsv", std::ios::binary);
        std::string line;
        while (std::getline(f, line)) {
            size_t a = line.find('\t'), b = line.find('\t', a + 1);
            if (a == std::string::npos || b == std::string::npos) continue;
            std::string file = line.substr(0, a), key = line.substr(a + 1, b - a - 1), val = line.substr(b + 1);
            if (key == "chap") want[file]["chap"] += val + "\n";
            else want[file][key] = val;
        }
    }
    int fails = 0;
    std::vector<std::vector<uint8_t>> seeds;
    for (auto& w : want) {
        std::vector<uint8_t> tag = TagOf(ReadFile(dir + "\\" + w.first));
        seeds.push_back(tag);
        std::map<std::string, std::string> got;
        ReadExact(tag, got);
        for (const char* k : {"title", "artist", "album", "gain", "comment", "chapters", "chap"}) {
            const std::string exp = w.second.count(k) ? w.second[k] : "";
            if (got[k] != exp) {
                ++fails;
                printf("FAIL %s %s: got [%s] want [%s]\n", w.first.c_str(), k, got[k].c_str(), exp.c_str());
            }
        }
    }
    printf("%zu files checked, %d differences\n", want.size(), fails);

    // 2. seeded mutations: sizes, flags, extended header, truncation
    std::mt19937 rng(282);
    const int kRuns = 20000;
    for (int i = 0; i < kRuns; ++i) {
        std::vector<uint8_t> t = seeds[rng() % seeds.size()];
        if (t.size() < 10) continue;
        int edits = 1 + rng() % 4;
        for (int e = 0; e < edits; ++e) {
            switch (rng() % 6) {
            case 0: t[3] = (uint8_t)(2 + rng() % 3); break;                      // version
            case 1: t[5] = (uint8_t)rng(); break;                                // tag flags
            case 2: { size_t p = 6 + rng() % 4; t[p] = (uint8_t)rng(); } break;  // tag size
            case 3: if (t.size() > 10) { size_t p = 10 + rng() % std::min<size_t>(t.size() - 10, 64);
                        t[p] = (uint8_t)(rng() % 2 ? 0xFF : rng()); } break;       // frame headers
            case 4: if (t.size() > 10) { size_t p = 10 + rng() % (t.size() - 10); t[p] = (uint8_t)rng(); } break;
            case 5: t.resize(rng() % (t.size() + 1)); break;                     // truncation
            }
            if (t.size() < 10) break;
        }
        std::map<std::string, std::string> got;
        ReadExact(t, got);
    }
    printf("%d mutated tags read without fault\n", kRuns);
    return fails ? 1 : 0;
}
