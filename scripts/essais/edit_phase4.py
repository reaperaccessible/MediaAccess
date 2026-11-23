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


# ---- basscd: track change on a running stream
edit('include/mediaaccess/basscd_loader.h', '''    BOOL        (WINAPI *SetOffset)(DWORD drive, int offset);   // read offset, in samples
};''', '''    BOOL        (WINAPI *SetOffset)(DWORD drive, int offset);   // read offset, in samples
    // Crossfade, phase 4: CD tracks one after another on the same stream.
    DWORD       (WINAPI *StreamGetTrack)(HSTREAM handle);            // LOWORD track, HIWORD drive
    BOOL        (WINAPI *StreamSetTrack)(HSTREAM handle, DWORD track);
};''')
edit('src/basscd_loader.cpp', '''        && Bind(dll, g_api.SetOffset,      "BASS_CD_SetOffset");''', '''        && Bind(dll, g_api.SetOffset,      "BASS_CD_SetOffset")
        && Bind(dll, g_api.StreamGetTrack, "BASS_CD_StreamGetTrack")
        && Bind(dll, g_api.StreamSetTrack, "BASS_CD_StreamSetTrack");''')

# ---- globals / settings
edit('include/mediaaccess/globals.h', 'extern int  g_crossfadeSilenceDb;       // silence threshold, dBFS (-40 to -70, default -50)\n',
     '''extern int  g_crossfadeSilenceDb;       // silence threshold, dBFS (-40 to -70, default -50)
extern bool g_crossfadeAlbumGapless;    // no fade inside a continuous album: joined without a gap (default on)
''')
edit('src/globals.cpp', 'int  g_crossfadeSilenceDb = -50;\n', 'int  g_crossfadeSilenceDb = -50;\nbool g_crossfadeAlbumGapless = true;\n')
edit('src/settings.cpp', '''    if (g_crossfadeSilenceDb > -40 || g_crossfadeSilenceDb < -70) g_crossfadeSilenceDb = -50;
''', '''    if (g_crossfadeSilenceDb > -40 || g_crossfadeSilenceDb < -70) g_crossfadeSilenceDb = -50;
    g_crossfadeAlbumGapless = GetPrivateProfileIntW(L"Crossfade", L"AlbumNoFade", 1, g_configPath.c_str()) != 0;
''')
edit('src/settings.cpp', '''    WritePrivateProfileStringW(L"Crossfade", L"SilenceDb", buf, g_configPath.c_str());
''', '''    WritePrivateProfileStringW(L"Crossfade", L"SilenceDb", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Crossfade", L"AlbumNoFade", g_crossfadeAlbumGapless ? L"1" : L"0", g_configPath.c_str());
''')

# ---- resource / main
edit('resource.h', '#define IDC_XF_SILENCE           1788\n', '#define IDC_XF_SILENCE           1788\n#define IDC_XF_ALBUM             1789\n')
edit('resource.h', '#define WM_CROSSFADE_SILENCE   (WM_USER + 30) // crossfade — a silence measure finished (lParam=heap result)\n',
     '''#define WM_CROSSFADE_SILENCE   (WM_USER + 30) // crossfade — a silence measure finished (lParam=heap result)
#define WM_CROSSFADE_CD_JOIN   (WM_USER + 31) // crossfade — a CD stream went on to the next track (wParam=stream)
''')
edit('src/main.cpp', '''        case WM_CROSSFADE_SILENCE:
            HandleCrossfadeSilence(lParam);
            return 0;
''', '''        case WM_CROSSFADE_SILENCE:
            HandleCrossfadeSilence(lParam);
            return 0;

        case WM_CROSSFADE_CD_JOIN:
            HandleCrossfadeCdJoin(wParam);
            return 0;
''')
edit('include/mediaaccess/player.h', 'void HandleCrossfadeSilence(LPARAM result);   // WM_CROSSFADE_SILENCE\n',
     'void HandleCrossfadeSilence(LPARAM result);   // WM_CROSSFADE_SILENCE\nvoid HandleCrossfadeCdJoin(WPARAM stream);     // WM_CROSSFADE_CD_JOIN\n')

# ---- rc / options / translations
edit('MediaAccess.rc', '''    COMBOBOX        IDC_XF_SILENCE, 130, 116, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''', '''    COMBOBOX        IDC_XF_SILENCE, 130, 116, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
    AUTOCHECKBOX    "No crossfade between the tracks of the same &album", IDC_XF_ALBUM, 17, 136, 290, 10
''')
edit('src/translations_rc.cpp', '''    AddTranslation("fr", "Silence &threshold:", L"Seuil du sile&nce :");
''', '''    AddTranslation("fr", "Silence &threshold:", L"Seuil du sile&nce :");
    AddTranslation("en", "No crossfade between the tracks of the same &album",
                   L"No crossfade between the tracks of the same &album");
    AddTranslation("fr", "No crossfade between the tracks of the same &album",
                   L"Pas de fondu enchaîné entre les pistes d'un même &album");
''')
edit('src/ui_options.cpp', '''                            IDC_XF_SKIP_SILENCE, IDC_LABEL_XF_SILENCE, IDC_XF_SILENCE};''',
     '''                            IDC_XF_SKIP_SILENCE, IDC_LABEL_XF_SILENCE, IDC_XF_SILENCE,
                            IDC_XF_ALBUM};''')
edit('src/ui_options.cpp', '''                SendMessageW(hSil, CB_SETCURSEL, (-40 - g_crossfadeSilenceDb) / 5, 0);
''', '''                SendMessageW(hSil, CB_SETCURSEL, (-40 - g_crossfadeSilenceDb) / 5, 0);
                CheckDlgButton(hwnd, IDC_XF_ALBUM, g_crossfadeAlbumGapless ? BST_CHECKED : BST_UNCHECKED);
''')
edit('src/ui_options.cpp', '''                        if (si >= 0 && si <= 6) g_crossfadeSilenceDb = -40 - 5 * si;
''', '''                        if (si >= 0 && si <= 6) g_crossfadeSilenceDb = -40 - 5 * si;
                        g_crossfadeAlbumGapless = (IsDlgButtonChecked(hwnd, IDC_XF_ALBUM) == BST_CHECKED);
''')

# ---- player.cpp
P = 'src/player.cpp'
edit(P, '#include "mediaaccess/disc_drives.h"  // v2.78 — audio CD tracks (.cda)\n',
     '#include "mediaaccess/disc_drives.h"  // v2.78 — audio CD tracks (.cda)\n#include "mediaaccess/basscd_loader.h" // crossfade phase 4 — CD track joins\n')
edit(P, '''static std::atomic<int>   s_silenceWorkers{0}; // silence measures running (phase 3)
''', '''static std::atomic<int>   s_silenceWorkers{0}; // silence measures running (phase 3)
// Phase 4 — joins without a fade nor a gap, at the very end of the song:
static std::atomic<bool>  s_xfGapArmed{false};  // continuous album: next song unpaused at the end
static std::atomic<DWORD> s_xfGapSong{0};
static std::atomic<bool>  s_xfCdArmed{false};   // CD: same stream goes on to the next track
static std::atomic<DWORD> s_xfCdSong{0};
static std::atomic<int>   s_xfCdTrack{-1};      // zero-based track for BASS_CD_StreamSetTrack
''')
edit(P, '''    // Crossfade: the song that faded out is only let go, never "ended".
    if (channel == s_xfFadingOut.load()) {''', '''    // Crossfade, phase 4: a join with no gap, right at this last sample.
    if (s_xfCdArmed.load() && channel == s_xfCdSong.load() && s_xfCdArmed.exchange(false)) {
        const mediaaccess::basscd::Api* cd = mediaaccess::basscd::Get();
        int track = s_xfCdTrack.load();
        if (cd && track >= 0 && cd->StreamSetTrack(channel, static_cast<DWORD>(track))) {
            PostMessage(g_hwnd, WM_CROSSFADE_CD_JOIN, static_cast<WPARAM>(channel), 0);
            return;
        }
    }
    if (s_xfGapArmed.load() && channel == s_xfGapSong.load() && s_xfGapArmed.exchange(false)) {
        DWORD next = s_xfNext.load();
        if (next) {
            BASS_Mixer_ChannelFlags(next, 0, BASS_MIXER_CHAN_PAUSE);
            s_xfFadingOut.store(channel);
            PostMessage(g_hwnd, WM_CROSSFADE_START, (WPARAM)next, (LPARAM)channel);
            PostMessage(g_hwnd, WM_CROSSFADE_OUT_DONE, static_cast<WPARAM>(channel), 0);
            return;
        }
    }
    // Crossfade: the song that faded out is only let go, never "ended".
    if (channel == s_xfFadingOut.load()) {''')
edit(P, '''static void CrossfadeRemoveSync() {
    s_xfArmed.store(false);''', '''static void CrossfadeRemoveSync() {
    s_xfArmed.store(false);
    s_xfGapArmed.store(false);
    s_xfCdArmed.store(false);''')

# current-song check: CD tracks are allowed for the gapless join only
edit(P, '''// The current song may fade out into another one.
static bool CrossfadeCurrentAllowed() {''', '''// The current song may fade out into another one (or, a CD track, go on to
// the next track with no gap: allowCd).
static bool CrossfadeCurrentAllowed(bool allowCd = false) {''')
edit(P, '''    if (_wcsicmp(g_playlist[g_currentTrack].c_str(), g_currentSourcePath.c_str()) != 0) return false;
    return CrossfadeFileAllowed(g_currentSourcePath);
}''', '''    if (_wcsicmp(g_playlist[g_currentTrack].c_str(), g_currentSourcePath.c_str()) != 0) return false;
    if (allowCd && mediaaccess::IsCdaFile(g_currentSourcePath.c_str())) return true;
    return CrossfadeFileAllowed(g_currentSourcePath);
}

// "E:\\Track07.cda" -> drive letter and zero-based track, or false.
static bool CdaDriveTrack(const std::wstring& path, wchar_t& letter, int& track) {
    if (!mediaaccess::IsCdaFile(path.c_str()) || path.size() < 2 || path[1] != L':') return false;
    size_t slash = path.find_last_of(L"\\\\/");
    std::wstring name = slash == std::wstring::npos ? path : path.substr(slash + 1);
    int number = 0;
    for (wchar_t c : name) {
        if (c == L'.') break;
        if (iswdigit(c)) number = number * 10 + (c - L'0');
    }
    if (number < 1) return false;
    letter = static_cast<wchar_t>(towupper(path[0]));
    track = number - 1;
    return true;
}

// Album and track number from the tags of a song stream ("3/12" -> 3).
static void SongAlbumTrack(HSTREAM s, std::string& album, int& track) {
    album = GetMetadataTag(s, "ALBUM");
    if (album.empty()) {
        const TAG_ID3* id3 = (const TAG_ID3*)BASS_ChannelGetTags(s, BASS_TAG_ID3);
        if (id3) album = GetTrimmedTag(id3->album, 30);
    }
    std::string t = GetMetadataTag(s, "TRACKNUMBER");
    if (t.empty()) t = GetMetadataTag(s, "TRACK");
    track = atoi(t.c_str());
    if (track <= 0) {
        const TAG_ID3* id3 = (const TAG_ID3*)BASS_ChannelGetTags(s, BASS_TAG_ID3);
        if (id3 && id3->comment[28] == '\\0' && id3->comment[29] != 0) track = (unsigned char)id3->comment[29];
    }
}

// Two songs that follow each other in the same album (section 2.4).
static bool SameAlbumConsecutive(HSTREAM a, HSTREAM b) {
    std::string albumA, albumB;
    int trackA = 0, trackB = 0;
    SongAlbumTrack(a, albumA, trackA);
    SongAlbumTrack(b, albumB, trackB);
    return !albumA.empty() && _stricmp(albumA.c_str(), albumB.c_str()) == 0 &&
           trackA > 0 && trackB == trackA + 1;
}''')
edit(P, '''void CrossfadeMaintain() {
    s_xfMaintainPosted = false;
    if (s_xfFadingOut.load() && !s_xfOut) return;   // a fade is starting
    if (!CrossfadeCurrentAllowed()) {''', '''void CrossfadeMaintain() {
    s_xfMaintainPosted = false;
    if (s_xfFadingOut.load() && !s_xfOut) return;   // a fade is starting

    // Phase 4 — a CD track never fades; the next track of the same disc goes
    // on in the same stream, with no gap (BASSCD opens one stream per drive).
    if (s_song && mediaaccess::IsCdaFile(g_currentSourcePath.c_str())) {
        if (s_xfNext.load()) CrossfadeFreeNext();
        wchar_t curDrive = 0, nextDrive = 0;
        int curTrack = -1, nextTrack = -1;
        int idx = CrossfadeCurrentAllowed(true) ? CrossfadeDecideNext() : -1;
        bool join = idx >= 0 && idx != g_currentTrack &&
                    CdaDriveTrack(g_currentSourcePath, curDrive, curTrack) &&
                    CdaDriveTrack(s_xfPath, nextDrive, nextTrack) && curDrive == nextDrive;
        if (!join) {
            if (s_xfCdArmed.exchange(false)) LogF("Crossfade", "CD join dropped");
            return;
        }
        if (s_xfCdArmed.load() && s_xfCdSong.load() == s_song && s_xfCdTrack.load() == nextTrack) return;
        s_xfCdTrack.store(nextTrack);
        s_xfCdSong.store(s_song);
        s_xfCdArmed.store(true);
        LogF("Crossfade", "planned: CD track %d -> %d, no gap", curTrack + 1, nextTrack + 1);
        return;
    }

    if (!CrossfadeCurrentAllowed()) {''')
edit(P, '''    if (startNext != s_xfNextStartSec) {   // the next song is paused: placing it is safe''', '''    // Phase 4 — a continuous album: two tracks that follow each other in the
    // same album, where the music does not stop at the end of the first nor
    // wait at the start of the second, join with no fade and no gap. It
    // needs both measures (a missing one means a normal fade, section 5).
    bool gapless = false;
    if (g_crossfadeAlbumGapless) {
        const SilenceInfo* a = CrossfadeSilenceFor(g_currentSourcePath);
        const SilenceInfo* b = CrossfadeSilenceFor(s_xfPath);
        gapless = a && b && a->ok && b->ok && lenCur - a->musicEnd < 0.5 && b->musicStart < 0.5 &&
                  SameAlbumConsecutive(s_song, s_xfNext.load());
    }
    if (gapless) {
        if (s_xfGapArmed.load() && s_xfGapSong.load() == s_song) return;   // unchanged
        OutputLock lock(g_fxStream);
        CrossfadeRemoveSync();
        if (s_xfNextStartSec != 0.0) {
            BASS_Mixer_ChannelSetPosition(s_xfNext.load(), 0, BASS_POS_BYTE | BASS_POS_MIXER_RESET);
            s_xfNextStartSec = 0.0;
        }
        s_xfGapSong.store(s_song);
        s_xfGapArmed.store(true);
        LogF("Crossfade", "planned: track %d -> %d, same album, no fade and no gap", g_currentTrack, s_xfIndex);
        return;
    }
    if (s_xfGapArmed.load()) { OutputLock lock(g_fxStream); CrossfadeRemoveSync(); }

    if (startNext != s_xfNextStartSec) {   // the next song is paused: placing it is safe''')

# shared "the next song is now the current one" bookkeeping
edit(P, '''    KillTimer(g_hwnd, IDT_SONG_END);
    LogF("Crossfade", "fade from track %d into track %d", g_currentTrack, nextIndex);
    CrossfadeForgetDecision();
    s_xfRejected.clear();

    g_currentTrack = nextIndex;
    g_sourceStream = s_song;
    float bitrate = 0;
    BASS_ChannelGetAttribute(s_song, BASS_ATTRIB_BITRATE, &bitrate);
    g_currentBitrate = static_cast<int>(bitrate);
    g_currentSourcePath = g_playlist[nextIndex];
    BASS_Mixer_ChannelSetSync(s_song, BASS_SYNC_END | BASS_SYNC_MIXTIME, 0,
                              OnSongDecodeEnd, GetTempoProcessor());
    ParseChapters(g_sourceStream);''', '''    LogF("Crossfade", "fade from track %d into track %d", g_currentTrack, nextIndex);
    BASS_Mixer_ChannelSetSync(s_song, BASS_SYNC_END | BASS_SYNC_MIXTIME, 0,
                              OnSongDecodeEnd, GetTempoProcessor());
    CrossfadeTrackIsNow(nextIndex);
}

// The decided next track is now the current one (a fade began, or a join):
// the one place where the title, announcement, history and playlist move.
static void CrossfadeTrackIsNow(int nextIndex) {
    KillTimer(g_hwnd, IDT_SONG_END);
    CrossfadeForgetDecision();
    s_xfRejected.clear();

    g_currentTrack = nextIndex;
    g_sourceStream = s_song;
    float bitrate = 0;
    BASS_ChannelGetAttribute(s_song, BASS_ATTRIB_BITRATE, &bitrate);
    g_currentBitrate = static_cast<int>(bitrate);
    g_currentSourcePath = g_playlist[nextIndex];
    ParseChapters(g_sourceStream);''')
edit(P, '''static void AnnounceCurrentTrackChange();   // below, shared with PlayTrack
''', '''static void AnnounceCurrentTrackChange();   // below, shared with PlayTrack
static void CrossfadeTrackIsNow(int nextIndex);
''')
edit(P, '''// WM_CROSSFADE_OUT_DONE (UI thread): the song that faded out has left the mixer.''', '''// WM_CROSSFADE_CD_JOIN (UI thread): the CD stream went on to the next track.
void HandleCrossfadeCdJoin(WPARAM stream) {
    if (!s_mixerChain || !g_fxStream || static_cast<HSTREAM>(stream) != s_song) return;
    const int nextIndex = s_xfIndex;
    if (nextIndex < 0 || nextIndex >= static_cast<int>(g_playlist.size())) return;
    if (g_rememberPosMinutes > 0 && !g_currentSourcePath.empty()) {
        // the track heard to its end: no position to come back to
        SaveFilePositionDB(g_currentSourcePath, 0.0);
    }
    {
        OutputLock lock(g_fxStream);
        GetTempoProcessor()->SetSongStream(s_song);   // clears the end mark
    }
    LogF("Crossfade", "CD went on from track %d to track %d", g_currentTrack, nextIndex);
    CrossfadeTrackIsNow(nextIndex);
}

// WM_CROSSFADE_OUT_DONE (UI thread): the song that faded out has left the mixer.''')
print('ok')
