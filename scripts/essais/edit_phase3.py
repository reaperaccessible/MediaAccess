import os
ROOT = r'C:\Claude\MediaAccess'


def edit(rel, old, new, count=1):
    path = os.path.join(ROOT, rel)
    b = open(path, 'rb').read().decode('utf-8')
    crlf = '\r\n' in b
    o = old.replace('\n', '\r\n') if crlf else old
    n = new.replace('\n', '\r\n') if crlf else new
    assert b.count(o) == count, (rel, b.count(o), old[:70])
    b = b.replace(o, n)
    open(path, 'wb').write(b.encode('utf-8'))


# ---- globals / settings
edit('include/mediaaccess/globals.h', 'extern int  g_crossfadeShape;           // 0 = smooth (equal power), 1 = linear\n',
     '''extern int  g_crossfadeShape;           // 0 = smooth (equal power), 1 = linear
extern bool g_crossfadeSkipSilence;     // fade from where the music really ends (default on)
extern int  g_crossfadeSilenceDb;       // silence threshold, dBFS (-40 to -70, default -50)
''')
edit('src/globals.cpp', 'int  g_crossfadeShape = 0;\n', '''int  g_crossfadeShape = 0;
bool g_crossfadeSkipSilence = true;
int  g_crossfadeSilenceDb = -50;
''')
edit('src/settings.cpp', '''    if (g_crossfadeShape < 0 || g_crossfadeShape > 1) g_crossfadeShape = 0;
''', '''    if (g_crossfadeShape < 0 || g_crossfadeShape > 1) g_crossfadeShape = 0;
    g_crossfadeSkipSilence = GetPrivateProfileIntW(L"Crossfade", L"SkipSilence", 1, g_configPath.c_str()) != 0;
    g_crossfadeSilenceDb = GetPrivateProfileIntW(L"Crossfade", L"SilenceDb", -50, g_configPath.c_str());
    if (g_crossfadeSilenceDb > -40 || g_crossfadeSilenceDb < -70) g_crossfadeSilenceDb = -50;
''')
edit('src/settings.cpp', '''    WritePrivateProfileStringW(L"Crossfade", L"Shape", buf, g_configPath.c_str());
''', '''    WritePrivateProfileStringW(L"Crossfade", L"Shape", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Crossfade", L"SkipSilence", g_crossfadeSkipSilence ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeSilenceDb);
    WritePrivateProfileStringW(L"Crossfade", L"SilenceDb", buf, g_configPath.c_str());
''')

# ---- resource
edit('resource.h', '#define IDC_XF_SHAPE             1785\n', '''#define IDC_XF_SHAPE             1785
#define IDC_XF_SKIP_SILENCE      1786
#define IDC_LABEL_XF_SILENCE     1787
#define IDC_XF_SILENCE           1788
''')
edit('resource.h', '#define WM_CROSSFADE_MAINTAIN  (WM_USER + 29) // crossfade — plan (or re-plan) the next fade\n',
     '''#define WM_CROSSFADE_MAINTAIN  (WM_USER + 29) // crossfade — plan (or re-plan) the next fade
#define WM_CROSSFADE_SILENCE   (WM_USER + 30) // crossfade — a silence measure finished (lParam=heap result)
''')

# ---- main.cpp
edit('src/main.cpp', '''        case WM_CROSSFADE_MAINTAIN:
            CrossfadeMaintain();
            return 0;
''', '''        case WM_CROSSFADE_MAINTAIN:
            CrossfadeMaintain();
            return 0;

        case WM_CROSSFADE_SILENCE:
            HandleCrossfadeSilence(lParam);
            return 0;
''')
edit('include/mediaaccess/player.h', 'void ToggleCrossfade();        // F key: on/off, announced\n',
     '''void ToggleCrossfade();        // F key: on/off, announced
void HandleCrossfadeSilence(LPARAM result);   // WM_CROSSFADE_SILENCE
''')

# ---- rc + translations + options
edit('MediaAccess.rc', '''    COMBOBOX        IDC_XF_SHAPE, 130, 80, 150, 100, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''', '''    COMBOBOX        IDC_XF_SHAPE, 130, 80, 150, 100, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
    AUTOCHECKBOX    "S&kip the silence between songs", IDC_XF_SKIP_SILENCE, 17, 100, 250, 10
    LTEXT           "Silence &threshold:", IDC_LABEL_XF_SILENCE, 17, 118, 110, 10
    COMBOBOX        IDC_XF_SILENCE, 130, 116, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''')
edit('src/translations_rc.cpp', '''    AddTranslation("en", "Linear", L"Linear");
    AddTranslation("fr", "Linear", L"Linéaire");
''', '''    AddTranslation("en", "Linear", L"Linear");
    AddTranslation("fr", "Linear", L"Linéaire");
    AddTranslation("en", "S&kip the silence between songs", L"S&kip the silence between songs");
    AddTranslation("fr", "S&kip the silence between songs", L"Sauter le &silence entre les chansons");
    AddTranslation("en", "Silence &threshold:", L"Silence &threshold:");
    AddTranslation("fr", "Silence &threshold:", L"Seuil du sile&nce :");
''')
edit('src/ui_options.cpp', '''                            IDC_LABEL_XF_SHAPE, IDC_XF_SHAPE};''', '''                            IDC_LABEL_XF_SHAPE, IDC_XF_SHAPE,
                            IDC_XF_SKIP_SILENCE, IDC_LABEL_XF_SILENCE, IDC_XF_SILENCE};''')
edit('src/ui_options.cpp', '''                SendMessageW(hShape, CB_SETCURSEL, g_crossfadeShape, 0);
            }''', '''                SendMessageW(hShape, CB_SETCURSEL, g_crossfadeShape, 0);
                CheckDlgButton(hwnd, IDC_XF_SKIP_SILENCE, g_crossfadeSkipSilence ? BST_CHECKED : BST_UNCHECKED);
                HWND hSil = GetDlgItem(hwnd, IDC_XF_SILENCE);
                SendMessageW(hSil, CB_RESETCONTENT, 0, 0);
                for (int d = -40; d >= -70; d -= 5) {
                    wchar_t buf[32];
                    swprintf(buf, 32, L"%d dB", d);
                    SendMessageW(hSil, CB_ADDSTRING, 0, (LPARAM)buf);
                }
                SendMessageW(hSil, CB_SETCURSEL, (-40 - g_crossfadeSilenceDb) / 5, 0);
            }''')
edit('src/ui_options.cpp', '''                        if (sh == 0 || sh == 1) g_crossfadeShape = sh;
''', '''                        if (sh == 0 || sh == 1) g_crossfadeShape = sh;
                        g_crossfadeSkipSilence = (IsDlgButtonChecked(hwnd, IDC_XF_SKIP_SILENCE) == BST_CHECKED);
                        int si = (int)SendMessageW(GetDlgItem(hwnd, IDC_XF_SILENCE), CB_GETCURSEL, 0, 0);
                        if (si >= 0 && si <= 6) g_crossfadeSilenceDb = -40 - 5 * si;
''')

# ---- player.cpp
P = 'src/player.cpp'
edit(P, '#include <map>\n', '#include <map>\n#include <set>\n#include <thread>\n')
edit(P, '''static std::vector<BASS_MIXER_NODE> s_xfOutNodes, s_xfInNodes;
''', '''static std::vector<BASS_MIXER_NODE> s_xfOutNodes, s_xfInNodes;
static HSYNC   s_xfEndSync = 0;             // where the music of the current song ends
static HSTREAM s_xfEndSyncSong = 0;
static QWORD   s_xfEndByte = 0;
static double  s_xfNextStartSec = 0.0;      // where the next song was placed (its music start)

// =============================================================================
// Crossfade, phase 3 — the silence at the end of a song and at the start of
// the next one does not count (plan, section 2.2). Measured in the background
// on a decode copy of the file: the last 30 s and the first 10 s, peak per
// 10 ms block against the threshold. Kept for the session, per file and
// threshold. Only the current and the next song are ever measured (nothing
// heavy runs by itself: opening a folder of 1000 songs measures none).
// =============================================================================
struct SilenceInfo {
    bool   ok = false;
    int    thrDb = 0;
    double musicStart = 0.0;   // first block above the threshold (seconds)
    double musicEnd = 0.0;     // end of the last block above it
    double length = 0.0;
};
struct SilenceResult { std::wstring path; SilenceInfo info; };
static std::map<std::wstring, SilenceInfo> s_silence;   // UI thread
static std::set<std::wstring> s_silencePending;          // UI thread
static std::atomic<int> s_silenceWorkers{0};

static HSTREAM OpenSongStream(const wchar_t* path);

static SilenceInfo MeasureSilence(const std::wstring& path, int thrDb) {
    SilenceInfo r;
    r.thrDb = thrDb;
    HSTREAM h = OpenSongStream(path.c_str());
    if (!h) return r;
    const float thr = static_cast<float>(pow(10.0, thrDb / 20.0));
    BASS_CHANNELINFO ci = {};
    BASS_ChannelGetInfo(h, &ci);
    const QWORD lenB = BASS_ChannelGetLength(h, BASS_POS_BYTE);
    const DWORD block = static_cast<DWORD>(BASS_ChannelSeconds2Bytes(h, 0.01));
    if (lenB == (QWORD)-1 || !block || !ci.chans) { BASS_StreamFree(h); return r; }
    r.length = BASS_ChannelBytes2Seconds(h, lenB);
    std::vector<float> buf(block / sizeof(float));
    auto loud = [&](DWORD got) {
        for (DWORD i = 0; i < got / sizeof(float); ++i)
            if (fabsf(buf[i]) > thr) return true;
        return false;
    };
    // Start: the first 10 s.
    double start = -1.0;
    for (int i = 0; i < 1000; ++i) {
        DWORD got = BASS_ChannelGetData(h, buf.data(), block | BASS_DATA_FLOAT);
        if (got == (DWORD)-1 || got == 0) break;
        if (loud(got)) { start = (i > 0 ? i - 1 : 0) * 0.01; break; }   // one block early: no attack is cut
    }
    // End: the last 30 s, counted back from the end of the file.
    double tailStart = r.length > 30.0 ? r.length - 30.0 : 0.0;
    QWORD fromB = BASS_ChannelSeconds2Bytes(h, tailStart);
    double end = -1.0;
    if (BASS_ChannelSetPosition(h, fromB, BASS_POS_BYTE)) {
        QWORD readB = 0, lastLoudEnd = 0;
        bool any = false;
        for (;;) {
            DWORD got = BASS_ChannelGetData(h, buf.data(), block | BASS_DATA_FLOAT);
            if (got == (DWORD)-1 || got == 0) break;
            readB += got;
            if (loud(got)) { lastLoudEnd = readB; any = true; }
        }
        if (any && readB) {
            double trailing = BASS_ChannelBytes2Seconds(h, readB - lastLoudEnd);
            end = r.length - trailing + 0.01;   // one block late: no release is cut
            if (end > r.length) end = r.length;
        }
    }
    BASS_StreamFree(h);
    // A file that is silent all along its measured part is not skipped.
    r.musicStart = start > 0.0 ? start : 0.0;
    r.musicEnd = end > 0.0 ? end : r.length;
    r.ok = true;
    return r;
}

static void SilenceWorker(std::wstring path, int thrDb) {
    auto* res = new SilenceResult{ path, MeasureSilence(path, thrDb) };
    if (!g_hwnd || !PostMessage(g_hwnd, WM_CROSSFADE_SILENCE, 0, reinterpret_cast<LPARAM>(res))) delete res;
    s_silenceWorkers.fetch_sub(1);
}

// The measure of a file, or nullptr while it is being made (asked here).
static const SilenceInfo* CrossfadeSilenceFor(const std::wstring& path) {
    if (path.empty()) return nullptr;
    auto it = s_silence.find(path);
    if (it != s_silence.end() && it->second.thrDb == g_crossfadeSilenceDb) return &it->second;
    if (s_silencePending.count(path)) return nullptr;
    s_silencePending.insert(path);
    s_silenceWorkers.fetch_add(1);
    std::thread(SilenceWorker, path, g_crossfadeSilenceDb).detach();
    return nullptr;
}

void HandleCrossfadeSilence(LPARAM lParam) {
    auto* res = reinterpret_cast<SilenceResult*>(lParam);
    if (!res) return;
    s_silencePending.erase(res->path);
    if (res->info.ok) {
        s_silence[res->path] = res->info;
        LogF("Crossfade", "silence measured: music %.2f to %.2f s of %.2f s (%d dB)",
             res->info.musicStart, res->info.musicEnd, res->info.length, res->info.thrDb);
    }
    delete res;
    CrossfadeMaintain();
}

// Mixtime sync at the end of the music of the song going out: the rest is
// silence at zero volume; let it go now rather than at the end of the file.
static void CALLBACK OnCrossfadeMusicEnd(HSYNC, DWORD channel, DWORD, void*) {
    if (channel == s_xfFadingOut.load())
        PostMessage(g_hwnd, WM_CROSSFADE_OUT_DONE, static_cast<WPARAM>(channel), 0);
}
''')
edit(P, '''static void CrossfadeRemoveSync() {
    s_xfArmed.store(false);
    if (s_xfSync && s_xfSyncSong) BASS_Mixer_ChannelRemoveSync(s_xfSyncSong, s_xfSync);
    s_xfSync = 0;
    s_xfSyncSong = 0;
    s_xfStartByte = 0;
    s_xfLenBytes = 0;
}''', '''static void CrossfadeRemoveSync() {
    s_xfArmed.store(false);
    if (s_xfSync && s_xfSyncSong) BASS_Mixer_ChannelRemoveSync(s_xfSyncSong, s_xfSync);
    if (s_xfEndSync && s_xfEndSyncSong) BASS_Mixer_ChannelRemoveSync(s_xfEndSyncSong, s_xfEndSync);
    s_xfSync = 0;
    s_xfSyncSong = 0;
    s_xfStartByte = 0;
    s_xfLenBytes = 0;
    s_xfEndSync = 0;
    s_xfEndSyncSong = 0;
    s_xfEndByte = 0;
}''')
edit(P, '''            LogF("Crossfade", "next song not added to the mixer (error %d)", BASS_ErrorGetCode());
            BASS_StreamFree(h);
            s_xfRejected = s_xfPath;
            return;
        }
        s_xfNext.store(h);
    }''', '''            LogF("Crossfade", "next song not added to the mixer (error %d)", BASS_ErrorGetCode());
            BASS_StreamFree(h);
            s_xfRejected = s_xfPath;
            return;
        }
        s_xfNext.store(h);
        s_xfNextStartSec = 0.0;
    }''')
edit(P, '''    const double lenCur = SongLength(s_song);
    const double lenNext = SongLength(s_xfNext.load());
    double fade = g_crossfadeSeconds * CrossfadeSpeedFactor();
    fade = (std::min)(fade, (std::min)(lenCur, lenNext) / 2.0);
    double start = lenCur - fade;''', '''    const double lenCur = SongLength(s_song);
    const double lenNext = SongLength(s_xfNext.load());
    // Phase 3: the fade ends where the music of this song ends, and the next
    // song comes in where its music starts. Without a measure (not made yet,
    // or failed), the plain ends of the files.
    double endCur = lenCur, startNext = 0.0;
    if (g_crossfadeSkipSilence) {
        const SilenceInfo* a = CrossfadeSilenceFor(g_currentSourcePath);
        const SilenceInfo* b = CrossfadeSilenceFor(s_xfPath);
        if (a && a->ok && a->musicEnd > 0.0 && a->musicEnd < lenCur) endCur = a->musicEnd;
        if (b && b->ok && b->musicStart < lenNext) startNext = b->musicStart;
    }
    if (startNext != s_xfNextStartSec) {   // the next song is paused: placing it is safe
        OutputLock lock(g_fxStream);
        BASS_Mixer_ChannelSetPosition(s_xfNext.load(), BASS_ChannelSeconds2Bytes(s_xfNext.load(), startNext),
                                      BASS_POS_BYTE | BASS_POS_MIXER_RESET);
        s_xfNextStartSec = startNext;
    }
    double fade = g_crossfadeSeconds * CrossfadeSpeedFactor();
    fade = (std::min)(fade, (std::min)(endCur, lenNext - startNext) / 2.0);
    double start = endCur - fade;''')
edit(P, '''        start = decoded + 0.2;
        fade = lenCur - start;
    }''', '''        start = decoded + 0.2;
        fade = endCur - start;
    }''')
edit(P, '''    const QWORD startB = BASS_ChannelSeconds2Bytes(s_song, start);
    const QWORD lenB = BASS_ChannelSeconds2Bytes(s_mixer, fade);
    if (s_xfSync && s_xfSyncSong == s_song && s_xfShape == g_crossfadeShape &&
        startB == s_xfStartByte && lenB == s_xfLenBytes) return;   // unchanged''', '''    const QWORD startB = BASS_ChannelSeconds2Bytes(s_song, start);
    const QWORD lenB = BASS_ChannelSeconds2Bytes(s_mixer, fade);
    const QWORD endB = (endCur < lenCur - 0.05) ? BASS_ChannelSeconds2Bytes(s_song, endCur) : 0;
    if (s_xfSync && s_xfSyncSong == s_song && s_xfShape == g_crossfadeShape &&
        startB == s_xfStartByte && lenB == s_xfLenBytes && endB == s_xfEndByte) return;   // unchanged''')
edit(P, '''    s_xfSyncSong = s_song;
    s_xfStartByte = startB;
    s_xfLenBytes = lenB;
    s_xfArmed.store(true);''', '''    s_xfSyncSong = s_song;
    s_xfStartByte = startB;
    s_xfLenBytes = lenB;
    if (endB) {
        s_xfEndSync = BASS_Mixer_ChannelSetSync(s_song, BASS_SYNC_POS | BASS_SYNC_MIXTIME | BASS_SYNC_ONETIME,
                                                endB, OnCrossfadeMusicEnd, nullptr);
        s_xfEndSyncSong = s_xfEndSync ? s_song : 0;
        s_xfEndByte = endB;
    }
    s_xfArmed.store(true);''')
edit(P, '''        s_xfSync = 0;          // one-time sync, gone
        s_xfSyncSong = 0;
        s_xfStartByte = 0;
        s_xfLenBytes = 0;''', '''        s_xfSync = 0;          // one-time sync, gone
        s_xfSyncSong = 0;
        s_xfStartByte = 0;
        s_xfLenBytes = 0;
        s_xfEndSync = 0;       // belongs to the song going out now
        s_xfEndSyncSong = 0;
        s_xfEndByte = 0;''')
edit(P, '''    LogF("Crossfade", "planned: track %d -> %d at %.2f s, %.2f s of file", g_currentTrack, s_xfIndex, start, fade);''',
     '''    LogF("Crossfade", "planned: track %d -> %d at %.2f s, %.2f s of file, next from %.2f s",
         g_currentTrack, s_xfIndex, start, fade, startNext);''')
edit(P, '''void FreeBass() {
''', '''void FreeBass() {
    // Crossfade silence measures still running hold decode streams: let them
    // finish (a few ms each) before BASS goes.
    for (int i = 0; i < 300 && s_silenceWorkers.load() > 0; ++i) Sleep(10);
''')
print('ok')
