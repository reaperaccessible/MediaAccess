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
edit('include/mediaaccess/globals.h', 'extern int  g_crossfadePreampDb;        // added to the gain, -6 to +6 dB (default 0)\n',
     '''extern int  g_crossfadePreampDb;        // added to the gain, -6 to +6 dB (default 0)
extern int  g_crossfadeGestureMs;       // short fade on pause, stop, next, previous, resume: 0-2000 ms (default 500)
''')
edit('src/globals.cpp', 'int  g_crossfadePreampDb = 0;\n', 'int  g_crossfadePreampDb = 0;\nint  g_crossfadeGestureMs = 500;\n')
edit('src/settings.cpp', '''    if (g_crossfadePreampDb < -6 || g_crossfadePreampDb > 6) g_crossfadePreampDb = 0;
''', '''    if (g_crossfadePreampDb < -6 || g_crossfadePreampDb > 6) g_crossfadePreampDb = 0;
    g_crossfadeGestureMs = GetPrivateProfileIntW(L"Crossfade", L"GestureMs", 500, g_configPath.c_str());
    if (g_crossfadeGestureMs < 0 || g_crossfadeGestureMs > 2000) g_crossfadeGestureMs = 500;
''')
edit('src/settings.cpp', '''    WritePrivateProfileStringW(L"Crossfade", L"PreampDb", buf, g_configPath.c_str());
''', '''    WritePrivateProfileStringW(L"Crossfade", L"PreampDb", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeGestureMs);
    WritePrivateProfileStringW(L"Crossfade", L"GestureMs", buf, g_configPath.c_str());
''')

# ---- resource
edit('resource.h', '#define IDC_XF_PREAMP            1793\n', '''#define IDC_XF_PREAMP            1793
#define IDC_LABEL_XF_GESTURE     1794
#define IDC_XF_GESTURE           1795
''')
edit('resource.h', '#define IDT_SONG_END        413   // crossfade phase 1 — short poll from a song\'s decode end until it is heard (410-412 taken)\n',
     '''#define IDT_SONG_END        413   // crossfade phase 1 — short poll from a song's decode end until it is heard (410-412 taken)
#define IDT_GESTURE_FADE    414   // crossfade phase 6 — the short fade of a gesture is over: do the gesture
#define IDT_XF_SOFTFREE     415   // crossfade phase 6 — let go of a song faded out by a gesture
''')

# ---- options
edit('MediaAccess.rc', '''    COMBOBOX        IDC_XF_PREAMP, 130, 172, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''', '''    COMBOBOX        IDC_XF_PREAMP, 130, 172, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
    LTEXT           "&Gesture crossfade (pause, stop, next or previous track):", IDC_LABEL_XF_GESTURE, 17, 194, 290, 10
    COMBOBOX        IDC_XF_GESTURE, 130, 206, 150, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''')
edit('src/translations_rc.cpp', '''    AddTranslation("en", "Album gain", L"Album gain");
    AddTranslation("fr", "Album gain", L"Gain de l'album");
''', '''    AddTranslation("en", "Album gain", L"Album gain");
    AddTranslation("fr", "Album gain", L"Gain de l'album");
    AddTranslation("en", "&Gesture crossfade (pause, stop, next or previous track):",
                   L"&Gesture crossfade (pause, stop, next or previous track):");
    AddTranslation("fr", "&Gesture crossfade (pause, stop, next or previous track):",
                   L"Fondu enchaîné des &gestes (pause, arrêt, piste suivante ou précédente) :");
    AddTranslation("en", "None (sharp cut)", L"None (sharp cut)");
    AddTranslation("fr", "None (sharp cut)", L"Aucun (coupure sèche)");
''')
edit('src/ui_options.cpp', '''                            IDC_LABEL_XF_PREAMP, IDC_XF_PREAMP};''', '''                            IDC_LABEL_XF_PREAMP, IDC_XF_PREAMP,
                            IDC_LABEL_XF_GESTURE, IDC_XF_GESTURE};''')
edit('src/ui_options.cpp', '''                SendMessageW(hPre, CB_SETCURSEL, g_crossfadePreampDb + 6, 0);
''', '''                SendMessageW(hPre, CB_SETCURSEL, g_crossfadePreampDb + 6, 0);
                static const int kGestureMs[] = { 0, 250, 500, 750, 1000, 1500, 2000 };
                HWND hGes = GetDlgItem(hwnd, IDC_XF_GESTURE);
                SendMessageW(hGes, CB_RESETCONTENT, 0, 0);
                int gsel = 2;
                for (int i = 0; i < 7; ++i) {
                    std::wstring label;
                    if (kGestureMs[i] == 0) {
                        label = T("None (sharp cut)");
                    } else {
                        wchar_t buf[32];
                        swprintf(buf, 32, L"%.2f", kGestureMs[i] / 1000.0);
                        label = buf;
                        while (label.back() == L'0') label.pop_back();
                        if (label.back() == L'.') label.pop_back();
                        if (g_language == "fr") std::replace(label.begin(), label.end(), L'.', L',');
                        label += L" s";
                    }
                    SendMessageW(hGes, CB_ADDSTRING, 0, (LPARAM)label.c_str());
                    if (kGestureMs[i] == g_crossfadeGestureMs) gsel = i;
                }
                SendMessageW(hGes, CB_SETCURSEL, gsel, 0);
''')
edit('src/ui_options.cpp', '''                        if (pa >= 0 && pa <= 12) g_crossfadePreampDb = pa - 6;
''', '''                        if (pa >= 0 && pa <= 12) g_crossfadePreampDb = pa - 6;
                        static const int kGestureMsOk[] = { 0, 250, 500, 750, 1000, 1500, 2000 };
                        int gs = (int)SendMessageW(GetDlgItem(hwnd, IDC_XF_GESTURE), CB_GETCURSEL, 0, 0);
                        if (gs >= 0 && gs < 7) g_crossfadeGestureMs = kGestureMsOk[gs];
''')

# ---- player.h
edit('include/mediaaccess/player.h', 'void CrossfadeGainRefresh();   // volume settings or analysis changed: the songs in the mixer again\n',
     '''void CrossfadeGainRefresh();   // volume settings or analysis changed: the songs in the mixer again
// Phase 6 — the short fade of the user's gestures (WM_COMMAND level only).
bool GestureFadeBegin(UINT command);   // true: deferred until the fade is heard out
bool GestureResume();                  // play from pause with a short rise; true if done
void HandleGestureFadeTimer();         // IDT_GESTURE_FADE
void HandleCrossfadeSoftFree();        // IDT_XF_SOFTFREE
''')

# ---- main.cpp: user commands
M = 'src/main.cpp'
edit(M, '''                case IDM_PLAY_PLAYPAUSE:
                    // When a DAISY book is loaded, route transport to the
                    // book player instead of the audio file engine.
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPlayPause(); break; }
                    PlayPause();
                    break;
                case IDM_PLAY_PLAY:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPlay(); break; }
                    Play();
                    break;
                case IDM_PLAY_PAUSE:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPause(); break; }
                    Pause();
                    break;
                case IDM_PLAY_STOP:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyStop(); break; }
                    Stop();
                    break;
                case IDM_PLAY_PREV:
                    PrevTrack();
                    break;''', '''                case IDM_PLAY_PLAYPAUSE:
                    // When a DAISY book is loaded, route transport to the
                    // book player instead of the audio file engine.
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPlayPause(); break; }
                    // Crossfade phase 6: a short fade, local files only.
                    if (GestureFadeBegin(IDM_PLAY_PLAYPAUSE) || GestureResume()) break;
                    PlayPause();
                    break;
                case IDM_PLAY_PLAY:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPlay(); break; }
                    if (GestureResume()) break;
                    Play();
                    break;
                case IDM_PLAY_PAUSE:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyPause(); break; }
                    if (GestureFadeBegin(IDM_PLAY_PAUSE)) break;
                    Pause();
                    break;
                case IDM_PLAY_STOP:
                    if (mediaaccess::DaisyIsActive()) { mediaaccess::DaisyStop(); break; }
                    if (GestureFadeBegin(IDM_PLAY_STOP)) break;
                    Stop();
                    break;
                case IDM_PLAY_PREV:
                    if (GestureFadeBegin(IDM_PLAY_PREV)) break;
                    PrevTrack();
                    break;''')
edit(M, '''                    if (YouTubeAutoplayNext()) break;
                    // lParam==1 means don't auto-play (e.g., when auto-advance is disabled)
                    NextTrack(lParam == 0);
                    break;''', '''                    if (YouTubeAutoplayNext()) break;
                    // lParam==1 means don't auto-play (e.g., when auto-advance is
                    // disabled); 2 is the end of a track (autoplay, no gesture fade).
                    if (lParam == 0 && GestureFadeBegin(IDM_PLAY_NEXT)) break;
                    NextTrack(lParam != 1);
                    break;''')
edit(M, '''            if (wParam == IDT_SONG_END) {   // crossfade phase 1 — local song heard to its end?
                PollSongEnd();
                return 0;
            }''', '''            if (wParam == IDT_SONG_END) {   // crossfade phase 1 — local song heard to its end?
                PollSongEnd();
                return 0;
            }
            if (wParam == IDT_GESTURE_FADE) {   // crossfade phase 6
                HandleGestureFadeTimer();
                return 0;
            }
            if (wParam == IDT_XF_SOFTFREE) {    // crossfade phase 6
                HandleCrossfadeSoftFree();
                return 0;
            }''')
edit(M, '''            KillTimer(hwnd, IDT_SONG_END);        // crossfade phase 1
''', '''            KillTimer(hwnd, IDT_SONG_END);        // crossfade phase 1
            KillTimer(hwnd, IDT_GESTURE_FADE);    // crossfade phase 6
            KillTimer(hwnd, IDT_XF_SOFTFREE);
''')

# ---- player.cpp
P = 'src/player.cpp'
edit(P, '''    if (g_autoAdvance || g_repeatMode != 0) {
        PostMessage(g_hwnd, WM_COMMAND, IDM_PLAY_NEXT, 0);''', '''    if (g_autoAdvance || g_repeatMode != 0) {
        PostMessage(g_hwnd, WM_COMMAND, IDM_PLAY_NEXT, 2);   // 2: end of track, no gesture fade''')
# soft finish of a fade in progress
edit(P, '''// A gesture during a fade ends it: the song going out is let go at once and
// the current song plays on at full level.
static void CrossfadeFinishNow() {
    DWORD out = s_xfOut ? s_xfOut : s_xfFadingOut.load();
    if (!out) return;
    OutputLock lock(s_mixerChain ? g_fxStream : 0);''', '''// Phase 6 — a gesture during a fade: the song going out goes down to silence
// and the current song up to full level, in the gesture's short time (the
// song going out is let go once that is over). False: no gesture fade.
static HSTREAM s_xfSoftOut = 0;
static bool CrossfadeFinishSoft() {
    DWORD out = s_xfOut ? s_xfOut : s_xfFadingOut.load();
    if (!out || !s_mixerChain || !g_crossfadeEnabled || g_crossfadeGestureMs <= 0) return false;
    OutputLock lock(g_fxStream);
    const QWORD lenB = BASS_ChannelSeconds2Bytes(s_mixer, g_crossfadeGestureMs / 1000.0);
    float vOut = 1.0f, vIn = 1.0f;
    if (BASS_Mixer_ChannelGetEnvelopePos(out, BASS_MIXER_ENV_VOL, &vOut) == (QWORD)-1) vOut = 1.0f;
    if (s_song && BASS_Mixer_ChannelGetEnvelopePos(s_song, BASS_MIXER_ENV_VOL, &vIn) == (QWORD)-1) vIn = 1.0f;
    BASS_MIXER_NODE downN[2] = { { 0, vOut }, { lenB, 0.0f } };
    BASS_MIXER_NODE upN[2] = { { 0, vIn }, { lenB, 1.0f } };
    BASS_Mixer_ChannelSetEnvelope(out, BASS_MIXER_ENV_VOL, downN, 2);
    if (s_song) BASS_Mixer_ChannelSetEnvelope(s_song, BASS_MIXER_ENV_VOL, upN, 2);
    s_xfSoftOut = out;
    if (g_hwnd) SetTimer(g_hwnd, IDT_XF_SOFTFREE, g_crossfadeGestureMs + 150, nullptr);
    return true;
}

void HandleCrossfadeSoftFree() {
    KillTimer(g_hwnd, IDT_XF_SOFTFREE);
    DWORD out = s_xfSoftOut;
    s_xfSoftOut = 0;
    if (!out || (out != s_xfOut && out != s_xfFadingOut.load())) return;
    OutputLock lock(s_mixerChain ? g_fxStream : 0);
    BASS_StreamFree(out);
    s_xfOut = 0;
    s_xfFadingOut.store(0);
    if (s_song) BASS_Mixer_ChannelSetEnvelope(s_song, BASS_MIXER_ENV_VOL, nullptr, 0);
}

// A gesture during a fade ends it: the song going out is let go at once and
// the current song plays on at full level.
static void CrossfadeFinishNow() {
    DWORD out = s_xfOut ? s_xfOut : s_xfFadingOut.load();
    if (!out) return;
    s_xfSoftOut = 0;
    OutputLock lock(s_mixerChain ? g_fxStream : 0);''')
edit(P, '''        HandleCrossfadeStart((WPARAM)s_xfNext.load(), (LPARAM)s_xfFadingOut.load());
    }
    CrossfadeFinishNow();
    PostCrossfadeMaintain();   // the fade start moves with the position
}''', '''        HandleCrossfadeStart((WPARAM)s_xfNext.load(), (LPARAM)s_xfFadingOut.load());
    }
    if (!CrossfadeFinishSoft()) CrossfadeFinishNow();
    PostCrossfadeMaintain();   // the fade start moves with the position
}''')
# a leftover song faded out by a gesture must not block the next switch
edit(P, '''    if (static_cast<DWORD>(nextSong) != s_xfNext.load() ||
        static_cast<HSTREAM>(outSong) != s_song || s_xfOut) return;''', '''    if (s_xfOut && s_xfOut == s_xfSoftOut) {   // still going down after a gesture: let it go now
        OutputLock lock(g_fxStream);
        BASS_StreamFree(s_xfOut);
        s_xfOut = 0;
        s_xfSoftOut = 0;
    }
    if (static_cast<DWORD>(nextSong) != s_xfNext.load() ||
        static_cast<HSTREAM>(outSong) != s_song || s_xfOut) return;''')
edit(P, '''// F key and the menu: crossfade on or off.''', '''// =============================================================================
// Crossfade, phase 6 — the short fade of the user's gestures (plan, 2.5):
// pause, stop, next, previous and resume fade over g_crossfadeGestureMs
// instead of cutting, for local files on the song-mixer chain, crossfade on.
//
// The fade is a slide of BASS_ATTRIB_VOL on the output stream: it acts on
// what is being heard, at once. A gain in the DSP chain (what the plan first
// said) would only be heard after the playback buffer, 500 ms by default: a
// pause would then come later than today. BASS_ATTRIB_VOL is otherwise only
// used by the "legacy volume" mode (and the subtitle ducking in that mode):
// with legacy volume on, gestures cut as before. The recording (R) takes the
// sound before that attribute: it is not faded.
// =============================================================================
static UINT    s_gesturePending = 0;   // the command waiting for its fade to end
static HSTREAM s_gestureStream = 0;

static bool GestureFadeAllowed() {
    return g_crossfadeEnabled && g_crossfadeGestureMs > 0 && !g_legacyVolume &&
           s_mixerChain && g_fxStream && g_activeEngine == PlaybackEngine::BASS &&
           !g_isLiveStream && !mediaaccess::DaisyIsActive();
}

static void RunGesture(UINT cmd) {
    switch (cmd) {
        case IDM_PLAY_PLAYPAUSE: PlayPause(); break;
        case IDM_PLAY_PAUSE:     Pause(); break;
        case IDM_PLAY_STOP:      Stop(); break;
        case IDM_PLAY_NEXT:      NextTrack(true); break;
        case IDM_PLAY_PREV:      PrevTrack(); break;
    }
}

// After a track change: the new song rises (same stream, or a new chain).
static void GestureRise() {
    if (!g_fxStream || !s_mixerChain || g_legacyVolume) return;
    BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, 0.0f);
    BASS_ChannelSlideAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f, g_crossfadeGestureMs);
}

bool GestureFadeBegin(UINT command) {
    if (s_gesturePending) {
        // A second gesture while the first one fades: Play/Pause again means
        // "never mind" (back up); anything else does the first one now.
        UINT first = s_gesturePending;
        s_gesturePending = 0;
        KillTimer(g_hwnd, IDT_GESTURE_FADE);
        if (first == IDM_PLAY_PLAYPAUSE && command == IDM_PLAY_PLAYPAUSE && g_fxStream == s_gestureStream) {
            BASS_ChannelSlideAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f, g_crossfadeGestureMs);
            return true;
        }
        if (g_fxStream == s_gestureStream) {
            RunGesture(first);
            if (first == IDM_PLAY_NEXT || first == IDM_PLAY_PREV) GestureRise();
            else if (g_fxStream) BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f);
        }
        return false;   // the new gesture is done at once
    }
    if (!GestureFadeAllowed()) return false;
    if (BASS_ChannelIsActive(g_fxStream) != BASS_ACTIVE_PLAYING) return false;   // nothing heard: nothing to fade
    // A pause or play/pause of something that is playing; stop, next, previous.
    if (!CrossfadeFinishSoft()) CrossfadeFinishNow();   // a fade in progress ends first
    BASS_ChannelSlideAttribute(g_fxStream, BASS_ATTRIB_VOL, 0.0f, g_crossfadeGestureMs);
    s_gesturePending = command;
    s_gestureStream = g_fxStream;
    SetTimer(g_hwnd, IDT_GESTURE_FADE, g_crossfadeGestureMs, nullptr);
    return true;
}

void HandleGestureFadeTimer() {
    KillTimer(g_hwnd, IDT_GESTURE_FADE);
    UINT cmd = s_gesturePending;
    s_gesturePending = 0;
    if (!cmd) return;
    if (g_fxStream != s_gestureStream) {   // the chain changed meanwhile: nothing to do
        if (g_fxStream) BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f);
        return;
    }
    RunGesture(cmd);
    if (cmd == IDM_PLAY_NEXT || cmd == IDM_PLAY_PREV) {
        GestureRise();
    } else if (g_fxStream) {
        BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f);   // paused or stopped: silent anyway
    }
}

bool GestureResume() {
    if (!GestureFadeAllowed()) return false;
    if (BASS_ChannelIsActive(g_fxStream) != BASS_ACTIVE_PAUSED) return false;
    BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, 0.0f);
    BASS_ChannelPlay(g_fxStream, FALSE);
    BASS_ChannelSlideAttribute(g_fxStream, BASS_ATTRIB_VOL, 1.0f, g_crossfadeGestureMs);
    UpdateWindowTitle();
    UpdateStatusBar();
    return true;
}

// F key and the menu: crossfade on or off.''')
print('ok')
