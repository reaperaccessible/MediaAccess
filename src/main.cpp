// =============================================================================
// main.cpp — wWinMain entry point, single-instance plumbing, and WndProc.
//
// Responsibilities, in order:
//   1) wWinMain: DLL search hardening, single-instance gate (mutex + WM_COPYDATA
//      relay using dwData sentinels 1/2/3/4 — see WM_COPYDATA below for the
//      schema), translations + keymap startup, message loop with conditional
//      accelerator translation.
//   2) WndProc: dispatch for every message the main window handles —
//      WM_CREATE init chain, WM_KEYDOWN keymap lookup, WM_COMMAND giant menu
//      switch, WM_DESTROY ordered shutdown (audio MUST die first), plus all
//      the niche handlers documented inline at each case.
//   3) Help-menu helpers (manual/readme/contact/donate/etc.) extracted here so
//      WM_COMMAND stays readable.
//
// Anything heavier (player, settings, video, accessibility, ...) lives in its
// own translation unit — this file is the wiring, not the logic.
// =============================================================================

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <objbase.h>   // CoInitializeEx for TTS

#include "globals.h"
#include "player.h"
#include "settings.h"
#include "translations.h"
#include "hotkeys.h"
#include "tray.h"
#include "accessibility.h"
#include "ui.h"
#include "effects.h"
#include "database.h"
#include "youtube.h"
#include "ui_cd_rip.h"
#include "cd_ripper.h"
#include "download_manager.h"
#include "updater.h"
#include "resource.h"
#include "mediaaccess/window_accessible.h"
#include "mediaaccess/loudness.h"   // crossfade phase 5 — volume analysis
#include "video_engine.h"
#include "mediaaccess/version.h"   // APP_VERSION, BUILD_COMMIT, GITHUB_REPO (Help -> About)
#include "mediaaccess/logger.h"
#include "mediaaccess/keyboard_help.h"
#include "mediaaccess/actions.h"
#include "mediaaccess/keymap.h"
#include "mediaaccess/actions_window.h"
#include "mediaaccess/daisy_book.h"
#include "mediaaccess/daisy_player.h"
#include "mediaaccess/sleep_timer.h"
#include "mediaaccess/books_dialog.h"
#include "mediaaccess/tts_player.h"
#include "mediaaccess/book_text_window.h"
#include "mediaaccess/cli_switches.h"   // v1.63
#include "mediaaccess/audio_slots.h"    // v1.63
#include "mediaaccess/wasapi_loopback.h" // v1.94 — system-audio capture state
#include "mediaaccess/audio_device_watcher.h" // v2.32 — auto-follow default output device
#include "mediaaccess/cue_sheet.h"      // v2.34 — .cue sheet support
#include "mediaaccess/subtitle_scheduler.h" // read subtitles aloud (prefetched Edge voice)
#include "mediaaccess/book_tts_edge.h"       // v2.48 — read books aloud (Edge neural voice)
#include "mediaaccess/edge_tts_client.h"    // EdgeListVoices (startup prewarm)
#include "utils.h"                           // WideToUtf8
#include "mediaaccess/ytdlp_updater.h"      // v2.72 — nightly yt-dlp updater, deferred exit
#include <utility>  // for std::pair
#include <thread>   // background subtitle-cue extraction + voice prewarm
#include <atomic>

// Ducking hook for the subtitle scheduler: smoothly fade the mpv video volume
// down while a subtitle line is spoken (level<1) and back up after (level==1),
// instead of a hard jump. Uses the app's current g_volume so a user volume
// change is respected. The ramp runs on IDT_SUBTITLE_FADE (see WM_TIMER).
static double s_duckCurrent = 1.0;   // multiplier currently applied to g_volume
static double s_duckTarget  = 1.0;   // multiplier we are fading toward

static void SubtitleDuck(double level) {
    s_duckTarget = level;
    if (g_hwnd) SetTimer(g_hwnd, IDT_SUBTITLE_FADE, 20, nullptr);  // ~20 ms ramp ticks
}

// Cancel any fade and restore full video volume immediately (used when the
// reader stops, so nothing lingers ducked).
static void SubtitleVolumeRestoreNow() {
    s_duckCurrent = s_duckTarget = 1.0;
    if (g_hwnd) KillTimer(g_hwnd, IDT_SUBTITLE_FADE);
    MPVSetDuck(1.0f);   // v2.44 — clear the duck multiplier and re-apply full volume
    // v2.52 — also restore the BASS (audio-mode) music sink.
    g_subtitleBassDuck.store(1.0f, std::memory_order_relaxed);
    if (g_legacyVolume && g_fxStream) {
        float base = g_muted ? 0.0f : (g_volume * g_volume);
        BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, base);
    }
}

// Current state of the Edge subtitle reader (the prefetch scheduler). Tracks
// what it was started for so we can restart on track change / stop on media
// change. App (UI) thread only.
static bool         s_subEdgeActive = false;
static std::wstring s_subEdgeMedia;
static int          s_subEdgeFf = -2;
static double       s_subLastPos = 0.0;     // for seek detection (position discontinuity)
static bool         s_subLastPaused = false;
// True when the Edge reader could not produce cues for the current media (no
// text track / network down). While set, the live screen-reader subtitle path
// is re-enabled so the user still hears text subtitles.
static bool         s_subEdgeFailed = false;

// v2.52 — YouTube auto-caption session. When s_subSourceIsYtCaption is true the
// subtitle reader is driven by a fetched .vtt (s_ytCaptionVtt) and the session
// is anchored on the videoId (s_ytCaptionVideoId), NOT a playlist media path —
// YouTube never populates g_playlist, and this survives the hybrid mpv->BASS
// swap. Works in BOTH video and audio mode.
static std::wstring s_ytCaptionVtt;
static std::wstring s_ytCaptionVideoId;
static bool         s_subSourceIsYtCaption = false;
static bool         s_ytCaptionLiveOnly = false;  // v2.52 — method the active YT caption session uses (live screen reader vs Edge)

// Per-cue fallback: a single line whose Edge synthesis gave up is read by the
// screen reader instead of being silent. Wired into the scheduler.
static void SubtitleFallbackSpeak(const std::wstring& text) {
    if (!text.empty()) SpeakW(text, true);
}

// v2.52 — live-only cue emit (audio-mode screen-reader caption, no Edge voice).
static void SubtitleCueSpeak(const std::wstring& text) {
    if (!text.empty()) SpeakW(text, true);
}

static std::wstring CurrentMediaPath() {
    return (g_currentTrack >= 0 && g_currentTrack < (int)g_playlist.size())
           ? g_playlist[g_currentTrack] : std::wstring();
}

// Result of a background cue-extraction, handed back to the UI thread via
// WM_SUBTITLE_READY. `gen` lets the UI ignore a result that a newer request
// (track change / option change / stop) has already superseded.
struct SubPrepResult {
    int                                gen;
    std::wstring                       media;
    int                                ff;
    std::string                        voice;
    std::string                        rate;
    double                             duck;
    std::vector<mediaaccess::SubCue>   cues;
    bool                               isYt = false;     // v2.52 — YouTube caption session
    std::wstring                       ytVideoId;        // v2.52
};
static std::atomic<int> s_subPrepGen{0};

// Reconcile the Edge subtitle reader with the current settings/playback. Starts,
// stops, or restarts the prefetch scheduler as needed. Called from the master
// "Speak subtitles" toggle, the method/voice options, the active subtitle track
// change, and on video load (WM_SUBTITLE_AUTOSTART). Non-static so
// ui_options.cpp can call it after applying options.
//
// The slow part (ffmpeg extraction + parse) runs on a WORKER thread so the UI
// never freezes; the worker posts WM_SUBTITLE_READY back and the scheduler is
// started on the UI thread there.
void RefreshSubtitleEdge() {
    // v2.52 — two sources: (1) a fetched YouTube auto-caption .vtt (either engine,
    // either reader method), or (2) the existing embedded/sidecar subtitles read
    // via the Edge voice in MPV video mode.
    // v2.52 — a fetched caption exists for the current video. NOT gated on the
    // active-session flag: after the user unchecks "Speak subtitles" we stop the
    // reader (clearing s_subSourceIsYtCaption), but the .vtt is still valid, so
    // re-checking must be able to restart reading without reloading the video.
    bool ytCap = !s_ytCaptionVtt.empty() && GetCurrentYtVideoId() == s_ytCaptionVideoId;
    bool wantVideoEdge = g_speakSubtitles && g_subtitleUseEdgeVoice &&
                         g_activeEngine == PlaybackEngine::MPV && IsMPVInitialized() && !ytCap;
    bool wantYt = g_ytCaptionsSpeak && ytCap;  // v2.73 — YouTube: its own "read aloud" box
    bool want = wantVideoEdge || wantYt;
    std::wstring media = CurrentMediaPath();
    long ff = wantVideoEdge ? MPVGetActiveSubtitleFfIndex() : -1;

    bool need = want && ( wantYt
        ? (!s_subEdgeActive || !s_subSourceIsYtCaption || s_ytCaptionVideoId != GetCurrentYtVideoId() ||
           s_ytCaptionLiveOnly != (!g_subtitleUseEdgeVoice))  // v2.52 — method (Edge vs screen reader) changed

        : (!media.empty() && (!s_subEdgeActive || s_subSourceIsYtCaption ||
                              media != s_subEdgeMedia || (int)ff != s_subEdgeFf)) );

    if (need) {
        mediaaccess::SubStop();
        s_subEdgeActive = false; s_subEdgeMedia.clear(); s_subEdgeFf = -2;
        s_subEdgeFailed = false; s_subSourceIsYtCaption = false;
        SubtitleVolumeRestoreNow();
        int gen = ++s_subPrepGen;                 // invalidate any older in-flight prep
        std::string voice = g_subtitleEdgeVoice.empty()
            ? std::string("fr-FR-DeniseNeural")
            : WideToUtf8(g_subtitleEdgeVoice);
        char rateBuf[16]; sprintf_s(rateBuf, "%+d%%", g_subtitleEdgeRate);
        std::string rate = rateBuf;
        double duck = g_subtitleDuckLevel;
        if (wantYt) {
            std::wstring vtt = s_ytCaptionVtt, vid = s_ytCaptionVideoId;
            std::thread([gen, vtt, vid, voice, rate, duck]() {
                auto cues = mediaaccess::SubLoadCuesFromFile(vtt, /*isAutoCaption=*/true);
                auto* r = new SubPrepResult{ gen, vid, -1, voice, rate, duck, std::move(cues), true, vid };
                if (!g_isShuttingDown && g_hwnd) PostMessageW(g_hwnd, WM_SUBTITLE_READY, 0, (LPARAM)r);
                else delete r;
            }).detach();
        } else {
            int ffi = (int)ff; std::wstring m = media;
            std::thread([gen, m, ffi, voice, rate, duck]() {
                auto cues = mediaaccess::SubExtractCues(m, ffi);
                auto* r = new SubPrepResult{ gen, m, ffi, voice, rate, duck, std::move(cues), false, std::wstring() };
                // v2.44 — gate on the real shutdown flag, not g_hwnd (never cleared).
                if (!g_isShuttingDown && g_hwnd) PostMessageW(g_hwnd, WM_SUBTITLE_READY, 0, (LPARAM)r);
                else delete r;
            }).detach();
        }
    } else if (!want && (s_subEdgeActive || s_subEdgeFailed)) {
        ++s_subPrepGen;                           // discard any in-flight prep
        mediaaccess::SubStop();
        SubtitleVolumeRestoreNow();
        s_subEdgeActive = false; s_subEdgeMedia.clear(); s_subEdgeFf = -2;
        s_subEdgeFailed = false; s_subSourceIsYtCaption = false;
    }
}

// Custom message posted from daisy_player.cpp BASS sync (worker thread).
#define WM_DAISY_NEXT_CLIP_LOCAL (WM_USER + 50)
extern "C" void DaisyOnClipEnded(int endedClipIndex);
extern "C" void DaisyOnTtsEndOfStream(unsigned long endedStream);
extern "C" void DaisyOnBookEdgeEnd(int gen, int segIdx);  // v2.48

#pragma comment(lib, "bass.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "shlwapi.lib")

// Forward declarations
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
void ParseCommandLine();
static void ForceForegroundWindow(HWND hwnd);  // defined near wWinMain (v2.33)

// v2.40 (Feature #5, Seb) — Global hotkeys whose action OPENS a window/modal
// dialog owned by g_hwnd. When fired from the background or the tray, we bring
// g_hwnd to the foreground FIRST so the (modal) dialog activates and the screen
// reader lands on it. Transport/volume/seek/mute/record/announce/toggle Global
// actions are deliberately ABSENT — they must NOT steal focus (that is the whole
// point of a global hotkey). Allow-list (not a range): a new Global action is
// excluded by default until explicitly opted in here. Keep in sync with the
// window-opening ActionCategory::Global rows in actions.cpp.
static bool IsWindowOpeningGlobalCommand(int cmd) {
    switch (cmd) {
        case IDM_SHOW_TRACK_LIST:   // GLOBAL_CUE_TRACK_LIST
        case IDM_BOOKMARK_LIST:     // GLOBAL_BOOKMARK_LIST
        case IDM_BOOKMARK_ADD_NAMED: // GLOBAL_BOOKMARK_ADD_NAMED (v2.80) — opens the name dialog
        case IDM_FILE_YOUTUBE:      // GLOBAL_YOUTUBE
        case IDM_PLAY_JUMPTOTIME:   // GLOBAL_JUMP_TO_TIME
        case IDM_SLEEP_TIMER_OPEN:  // GLOBAL_SLEEP_TIMER_OPEN
            return true;
        default:
            return false;
    }
}

// v2.45 — keep the Playback > Repeat radio submenu in sync with g_repeatMode
// (0=off, 1=track, 2=all). MF_BYCOMMAND walks the whole menu tree, so it finds
// the items inside the Playback sub-popup. Called at startup, on every menu
// open (so the E-cycle is reflected), and right after a direct selection.
// Applications key / Shift+F10 in the main window (house rule: every shortcut
// is also in this menu, with its key, in the words of its announcement). The
// toggles are check items; repeat shows the current mode, as E announces it.
static std::wstring MainMenuKeyHint(const char* actionId) {
    const std::vector<mediaaccess::Shortcut>* keys =
        mediaaccess::GetActiveKeyMap().GetShortcuts(actionId);
    if (!keys || keys->empty()) return std::wstring();
    return L"\t" + Utf8ToWide(mediaaccess::ShortcutToDisplay(keys->front()));
}

static void ShowMainContextMenu(HWND hwnd, LPARAM lParam) {
    POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    if (lParam == (LPARAM)-1) {   // from the keyboard
        RECT rc = {};
        GetClientRect(hwnd, &rc);
        pt.x = rc.left + 10;
        pt.y = rc.top + 10;
        ClientToScreen(hwnd, &pt);
    }
    const char* repeatNames[] = { "Repeat off", "Repeat track", "Repeat all" };
    int rm = (g_repeatMode >= 0 && g_repeatMode <= 2) ? g_repeatMode : 0;
    std::wstring xf = std::wstring(T("Crossfade")) + MainMenuKeyHint("PLAYER_CROSSFADE_TOGGLE");
    std::wstring sh = std::wstring(T("Shuffle")) + MainMenuKeyHint("PLAYER_SHUFFLE");
    std::wstring rp = std::wstring(T(repeatNames[rm])) + MainMenuKeyHint("PLAYER_REPEAT_TOGGLE");
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING | (g_crossfadeEnabled ? MF_CHECKED : 0),
                IDM_PLAY_CROSSFADE_TOGGLE, xf.c_str());
    AppendMenuW(menu, MF_STRING | (g_shuffle ? MF_CHECKED : 0), IDM_PLAY_SHUFFLE, sh.c_str());
    AppendMenuW(menu, MF_STRING, IDM_PLAY_REPEAT_TOGGLE, rp.c_str());
    // v2.80 — bookmarks (not while a book is open: books have their own)
    if (!mediaaccess::DaisyIsActive()) {
        std::wstring bmAdd   = std::wstring(T("Add bookmark")) + MainMenuKeyHint("BOOKMARK_ADD");
        std::wstring bmNamed = std::wstring(T("Add named bookmark")) + MainMenuKeyHint("BOOKMARK_ADD_NAMED");
        std::wstring bmList  = std::wstring(T("Bookmarks")) + MainMenuKeyHint("BOOKMARK_LIST");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_ADD, bmAdd.c_str());
        AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_ADD_NAMED, bmNamed.c_str());
        AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_LIST, bmList.c_str());
    }
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
    if (cmd) SendMessageW(hwnd, WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
}

static void UpdateRepeatMenuRadio(HWND hwnd) {
    HMENU hMenu = GetMenu(hwnd);
    if (!hMenu) return;
    CheckMenuRadioItem(hMenu, IDM_PLAY_REPEAT_OFF, IDM_PLAY_REPEAT_ALL,
                       IDM_PLAY_REPEAT_OFF + g_repeatMode, MF_BYCOMMAND);
}

// Declarations from ui.cpp
int ExpandFileToFolder(const std::wstring& filePath, std::vector<std::wstring>& outFiles);
bool ShouldExpandToFolder(const std::wstring& filePath);
void AddFilesFromFolder(const std::wstring& folder, std::vector<std::wstring>& files,
                        bool includeVideo = false);

// -----------------------------------------------------------------------------
// Named magic numbers
// -----------------------------------------------------------------------------
// Initial window size on first launch (before settings restore). Picked to be
// tall enough for the menu bar + a one-line status bar.
static constexpr int  DEFAULT_WINDOW_WIDTH  = 500;
static constexpr int  DEFAULT_WINDOW_HEIGHT = 150;
// Auto-hide cursor timer used during fullscreen video playback.
static constexpr UINT IDT_FULLSCREEN_CURSOR_HIDE = 410;
static constexpr UINT FULLSCREEN_CURSOR_HIDE_MS  = 3000;
// Sleep-timer quick-pick presets (resource.h defines IDM_SLEEP_PRESET_BASE = 7300;
// each menu slot is BASE + index into kSleepPresetMinutes).
static constexpr int kSleepPresetMinutes[] = { 15, 30, 45, 60, 90, 120 };

// -----------------------------------------------------------------------------
// Help-menu command helpers — moved out of the WM_COMMAND switch so each long
// path-building / Shell-execute block stays readable. Each helper is a direct
// extraction with no behavior change.
// -----------------------------------------------------------------------------
static void OpenHelpManual(HWND hwnd) {
    // Open the bilingual HTML manual in the user's default browser.
    // We pick the file matching the current app language; user can
    // switch languages from the link inside the manual.
    wchar_t manualPath[MAX_PATH];
    GetModuleFileNameW(nullptr, manualPath, MAX_PATH);
    wchar_t* slash = wcsrchr(manualPath, L'\\');
    if (!slash) return;
    *(slash + 1) = L'\0';
    const char* lang = GetCurrentLanguage();
    const wchar_t* file = (lang && strcmp(lang, "fr") == 0)
        ? L"docs\\manual_fr.html"
        : L"docs\\manual_en.html";
    wcscat_s(manualPath, MAX_PATH, file);
    HINSTANCE r = ShellExecuteW(hwnd, L"open", manualPath, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd,
            T("Could not open the manual. Make sure the docs folder is present alongside MediaAccess.exe."),
            T("Manual"), MB_OK | MB_ICONWARNING);
    }
}

static void OpenHelpReadme(HWND hwnd) {
    wchar_t readmePath[MAX_PATH];
    GetModuleFileNameW(nullptr, readmePath, MAX_PATH);
    wchar_t* slash = wcsrchr(readmePath, L'\\');
    if (!slash) return;
    *(slash + 1) = L'\0';
    wcscat_s(readmePath, MAX_PATH, L"docs\\readme.txt");
    HINSTANCE r = ShellExecuteW(hwnd, L"open", readmePath, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd,
            T("Could not open readme.txt. Make sure the docs folder is present alongside MediaAccess.exe."),
            T("Readme"), MB_OK | MB_ICONWARNING);
    }
}

// v2.46 — open the bundled bilingual changelog in the default web browser, in
// the user's language (changelog_fr.html / changelog_en.html), mirroring
// OpenHelpManual. Default key F2.
static void OpenHelpChangelog(HWND hwnd) {
    wchar_t clogPath[MAX_PATH];
    GetModuleFileNameW(nullptr, clogPath, MAX_PATH);
    wchar_t* slash = wcsrchr(clogPath, L'\\');
    if (!slash) return;
    *(slash + 1) = L'\0';
    const char* lang = GetCurrentLanguage();
    const wchar_t* file = (lang && strcmp(lang, "fr") == 0)
        ? L"docs\\changelog_fr.html"
        : L"docs\\changelog_en.html";
    wcscat_s(clogPath, MAX_PATH, file);
    HINSTANCE r = ShellExecuteW(hwnd, L"open", clogPath, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd,
            T("Could not open the changelog. Make sure the docs folder is present alongside MediaAccess.exe."),
            T("Changelog"), MB_OK | MB_ICONWARNING);
    }
}

static void OpenHelpContact(HWND hwnd) {
    // mailto: link — Windows opens the default mail client pre-filled with
    // our address + a subject line that helps us triage.
    const wchar_t* url =
        L"mailto:reaperaccessible@gmail.com"
        L"?subject=MediaAccess%20request";
    HINSTANCE r = ShellExecuteW(hwnd, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd,
            T("Could not open your email client. Please write to "
              "reaperaccessible@gmail.com manually."),
            T("Contact us"), MB_OK | MB_ICONINFORMATION);
    }
}

static void OpenHelpDonate(HWND hwnd) {
    // PayPal donation page for reaperaccessible. Opens in the user's default browser.
    const wchar_t* url =
        L"https://www.paypal.com/donate/"
        L"?business=6RZ8Y2Q39B9LN"
        L"&no_recurring=0"
        L"&item_name=Thanks+to+your+donation%2C+REAPERACCESSIBLE"
        L"+provides+training%2C+tutorials%2C+and+tools+to+make"
        L"+REAPER+accessible+to+blind+users."
        L"&currency_code=USD";
    HINSTANCE r = ShellExecuteW(hwnd, L"open", url, nullptr, nullptr, SW_SHOWNORMAL);
    if ((INT_PTR)r <= 32) {
        MessageBoxW(hwnd,
            T("Could not open the donation page in your browser."),
            T("Make a donation"), MB_OK | MB_ICONWARNING);
    }
}

// v2.29 — Help -> About. Accessible MessageBox (NVDA/JAWS read it as a standard
// dialog) showing the app name, running version, publisher and project page so a
// user can tell which version they have.
static void ShowAboutDialog(HWND hwnd) {
    std::wstring msg = L"MediaAccess";
    msg += L"\n\n";
    msg += T("Version: ");
    msg += L"" APP_VERSION;                  // narrow literal -> wide via L"" adjacency
    if (strlen(BUILD_COMMIT) > 0) {          // "" in non-git builds
        std::string sha(BUILD_COMMIT);
        if (sha.size() > 7) sha = sha.substr(0, 7);
        msg += L" (";
        msg += std::wstring(sha.begin(), sha.end());   // ASCII SHA, safe widen
        msg += L")";
    }
    msg += L"\n";
    msg += T("Publisher: ");
    msg += L"ReaperAccessible";
    msg += L"\n";
    msg += T("Project page: ");
    msg += L"https://github.com/" GITHUB_REPO;          // -> reaperaccessible/MediaAccess
    MessageBoxW(hwnd, msg.c_str(), T("About MediaAccess"), MB_OK | MB_ICONINFORMATION);
}

static void HelpSetAsDefault(HWND hwnd) {
    // Microsoft removed the programmatic "set as default" APIs in Windows 8+
    // to prevent app hijacking. Every media player (VLC, foobar2000, …) has
    // the same limitation. The best we can do is take the user straight to
    // the right Settings page and tell them exactly which buttons to click.
    MessageBoxW(hwnd,
        T("Windows does not allow any application to set itself as the default "
          "automatically — this is a security restriction Microsoft added in "
          "Windows 8.\n\n"
          "When you click OK, Windows will open the Default apps page on the "
          "MediaAccess entry. From there, click each file type (.mp3, .mp4, "
          ".mkv, .flac, .mid, etc.) and choose MediaAccess to make it the "
          "default. On Windows 11 you can also use the \"Set default\" button "
          "near the top of the MediaAccess page to assign all supported types "
          "at once."),
        T("Set as default media player"),
        MB_OK | MB_ICONINFORMATION);
    ShellExecuteW(hwnd, L"open",
                  L"ms-settings:defaultapps?registeredAppMachine=MediaAccess",
                  nullptr, nullptr, SW_SHOWNORMAL);
}

static void HelpClearYouTubeCache(HWND hwnd) {
    unsigned long long bytes = GetYouTubeCacheSize();
    double mb = bytes / (1024.0 * 1024.0);
    wchar_t prompt[256];
    swprintf(prompt, 256, L"%s\n\n%.1f MB", T("Clear all cached YouTube audio?"), mb);
    if (MessageBoxW(hwnd, prompt, T("Clear YouTube cache"),
                    MB_YESNO | MB_ICONQUESTION) != IDYES) return;
    int n = ClearYouTubeCache();
    wchar_t done[128];
    swprintf(done, 128, T("Removed %d cached files."), n);
    MessageBoxW(hwnd, done, T("Clear YouTube cache"), MB_OK | MB_ICONINFORMATION);
}

// Detect a single .cue file on the clipboard (v2.36). A lone .cue — copied from
// Explorer (CF_HDROP) or as a text path ("Copy as path", possibly quoted) — must
// open via OpenCueSheet, exactly like File>Open, rather than being mishandled as
// raw audio. Returns false (leaving the normal media-paste path untouched) for an
// empty clipboard, a non-.cue item, or a multi-item selection.
static bool GetLoneCuePathFromClipboard(std::wstring& outCue) {
    bool found = false;
    if (!OpenClipboard(nullptr)) return false;

    // CF_HDROP first: a single file copied from Explorer.
    HANDLE hData = GetClipboardData(CF_HDROP);
    if (hData) {
        HDROP hDrop = static_cast<HDROP>(hData);
        UINT count = DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);
        if (count == 1) {
            UINT pathLen = DragQueryFileW(hDrop, 0, nullptr, 0);
            if (pathLen > 0 && pathLen < 32768) {
                std::wstring path(pathLen + 1, L'\0');
                if (DragQueryFileW(hDrop, 0, &path[0], pathLen + 1)) {
                    path.resize(wcslen(path.c_str()));
                    DWORD attrs = GetFileAttributesW(path.c_str());
                    if (attrs != INVALID_FILE_ATTRIBUTES &&
                        !(attrs & FILE_ATTRIBUTE_DIRECTORY) && IsCueFile(path)) {
                        outCue = path;
                        found = true;
                    }
                }
            }
        }
    }

    // CF_UNICODETEXT fallback: a path copied as text. Only treat it as a lone
    // cue when the clipboard holds exactly ONE non-empty line.
    if (!found) {
        HANDLE hText = GetClipboardData(CF_UNICODETEXT);
        if (hText) {
            const wchar_t* text = static_cast<const wchar_t*>(GlobalLock(hText));
            if (text) {
                std::wstring clip = text;
                GlobalUnlock(hText);

                std::wstring line;
                int nonEmpty = 0;
                size_t start = 0;
                while (start < clip.length()) {
                    size_t end = clip.find_first_of(L"\r\n", start);
                    if (end == std::wstring::npos) end = clip.length();
                    std::wstring l = clip.substr(start, end - start);
                    while (!l.empty() && (l[0] == L' ' || l[0] == L'\t')) l.erase(0, 1);
                    while (!l.empty() && (l.back() == L' ' || l.back() == L'\t')) l.pop_back();
                    if (!l.empty()) { nonEmpty++; line = l; }
                    start = end + 1;
                    while (start < clip.length() && (clip[start] == L'\r' || clip[start] == L'\n')) start++;
                }

                if (nonEmpty == 1) {
                    // Strip a surrounding pair of double quotes ("Copy as path").
                    if (line.size() >= 2 && line.front() == L'"' && line.back() == L'"') {
                        line = line.substr(1, line.size() - 2);
                    }
                    bool isUrl = line.find(L"http://") == 0 || line.find(L"https://") == 0 ||
                                 line.find(L"mms://") == 0 || line.find(L"rtsp://") == 0;
                    if (!isUrl) {
                        DWORD attrs = GetFileAttributesW(line.c_str());
                        if (attrs != INVALID_FILE_ATTRIBUTES &&
                            !(attrs & FILE_ATTRIBUTE_DIRECTORY) && IsCueFile(line)) {
                            outCue = line;
                            found = true;
                        }
                    }
                }
            }
        }
    }

    CloseClipboard();
    return found;
}

static void PasteMediaFromClipboard() {
    extern std::vector<std::wstring> GetFilesFromClipboard();
    // Ctrl+V on the main window: paste media files/URLs from the clipboard.
    // Replaces the current playlist (matching the "Open file" semantics —
    // paste behaves like a fresh open).
    // A lone .cue is opened via OpenCueSheet (like File>Open) before the normal
    // media-paste path runs, so it never gets mishandled as raw audio (v2.36).
    std::wstring cuePath;
    if (GetLoneCuePathFromClipboard(cuePath)) {
        OpenCueSheet(cuePath);
        return;
    }
    std::vector<std::wstring> files;
    try {
        files = GetFilesFromClipboard();
    } catch (...) {}
    if (files.empty()) {
        Speak(Ts("No media in clipboard"));
        return;
    }
    // v2.69 (Nicolas) — a pasted .m3u/.m3u8/.pls becomes the tracks it names, so
    // it replaces the playlist and plays exactly like pasted files do.
    files = ExpandPastedPlaylists(files);
    if (files.empty()) {
        Speak(Ts("No media in clipboard"));
        return;
    }
    g_playlist.clear();
    g_currentTrack = -1;
    for (const auto& f : files) g_playlist.push_back(f);
    NotifyPlaylistContentChanged();   // v2.69 — an open manager must not show the old list
    PlayTrack(StartIndexForNewList(-1), true, mediaaccess::shuffle::Intent::NewList);   // v2.83: a whole list
    if (files.size() == 1) {
        Speak(Ts("Pasted 1 item"));
    } else {
        Speak(std::to_string(files.size()) + " " + Ts("items pasted"));
    }
}

static void OpenSubtitleFile(HWND hwnd) {
    if (g_activeEngine != PlaybackEngine::MPV) return;
    wchar_t fname[MAX_PATH] = L"";
    OPENFILENAMEW ofn = { sizeof(ofn) };
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Subtitle Files\0*.srt;*.ass;*.ssa;*.sub;*.vtt\0All Files\0*.*\0";
    ofn.lpstrFile = fname;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) MPVLoadExternalSubtitle(fname);
}

// Dispatch dynamic-range command IDs (audio devices, recent files, effect
// presets). Returns true if the cmdId was handled.
static bool DispatchDynamicRangeCommand(WORD cmdId) {
    if (cmdId >= IDM_AUDIO_DEVICE_BASE && cmdId < IDM_AUDIO_DEVICE_BASE + 100) {
        SelectAudioDevice(cmdId - IDM_AUDIO_DEVICE_BASE);
        return true;
    }
    if (cmdId >= IDM_FILE_RECENT_BASE && cmdId < IDM_FILE_RECENT_BASE + MAX_RECENT_FILES) {
        size_t idx = cmdId - IDM_FILE_RECENT_BASE;
        if (idx < g_recentFiles.size()) {
            g_playlist.clear();
            g_playlist.push_back(g_recentFiles[idx]);
            g_currentTrack = -1;
            PlayTrack(StartIndexForNewList(-1), true, mediaaccess::shuffle::Intent::NewList);   // v2.83: one entry, the cycle starts anew
        }
        return true;
    }
    if (cmdId >= IDM_PRESET_BASE && cmdId < IDM_PRESET_BASE + 100) {
        auto names = GetEffectPresetNames();
        size_t idx = cmdId - IDM_PRESET_BASE;
        if (idx < names.size() && LoadEffectPreset(names[idx])) {
            std::wstring msg = std::wstring(T("Loaded preset ")) + names[idx];
            SpeakW(msg);
        }
        return true;
    }
    if (cmdId >= IDM_PRESET_DELETE_BASE && cmdId < IDM_PRESET_DELETE_BASE + 100) {
        auto names = GetEffectPresetNames();
        size_t idx = cmdId - IDM_PRESET_DELETE_BASE;
        if (idx < names.size()) {
            std::wstring n = names[idx];
            if (DeleteEffectPreset(n)) {
                std::wstring msg = std::wstring(T("Deleted preset ")) + n;
                SpeakW(msg);
            }
        }
        return true;
    }
    if (cmdId == IDM_PRESET_SAVE_NEW) {
        ShowSaveEffectPresetDialog();
        return true;
    }
    return false;
}

// Parse command line arguments
void ParseCommandLine() {
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);

    if (argv) {
        for (int i = 1; i < argc; i++) {
            DWORD attrs = GetFileAttributesW(argv[i]);
            if (attrs != INVALID_FILE_ATTRIBUTES) {
                g_cliHadPathArg = true;   // v2.65 - pour annoncer un dossier sans media
                std::wstring path = argv[i];
                if (attrs & FILE_ATTRIBUTE_DIRECTORY) {
                    // v1.93 — Jack reported that passing a folder path on the
                    // command line silently failed: the raw folder string got
                    // pushed into g_playlist as if it were a file, then BASS
                    // refused to open it. Mirror the Ctrl+V code path in ui.cpp
                    // and recursively enumerate the folder's media files.
                    // v2.64 — includeVideo: a folder given from OUTSIDE (Explorer
                    // "Play with MediaAccess", command line, drop) loads video too.
                    AddFilesFromFolder(path, g_playlist, /*includeVideo=*/true);
                } else if (IsCueFile(path)) {
                    // v2.34 — stash the cue; WM_CREATE opens it via OpenCueSheet
                    // (which keeps SetExternalChapters + the load atomic) INSTEAD
                    // of the generic PlayTrack path.
                    g_pendingCuePath = path;
                } else if (IsPlaylistFile(path)) {
                    // Parse playlist and add its contents
                    auto entries = ParsePlaylist(path);
                    g_playlist.insert(g_playlist.end(), entries.begin(), entries.end());
                } else if (IsOpenableMediaPath(path)) {
                    g_playlist.push_back(path);
                }
                // v2.51 — silently skip unsupported files (e.g. .jpg) so one
                // unsupported file in an Explorer multi-selection no longer
                // leaves MediaAccess with a dead first track (or not opening).
            }
        }
        LocalFree(argv);
    }
}

// v2.72 — deferred exit while a yt-dlp update is downloading or installing
// (Lee: the update must always finish). Every exit path goes through
// RequestAppExit: the window, the tray icon and the global hotkeys disappear at
// once, playback is paused, and the window is destroyed (settings saved in
// WM_DESTROY as usual) when WM_YTDLP_UPDATE_DONE arrives, or after 2 minutes.
// A mere API check is not worth waiting for: it is aborted and the app exits.
static bool g_exitDeferred = false;
static bool g_exitDeferredHadTray = false;

static void RequestAppExit(HWND hwnd) {
    if (g_exitDeferred) return;
    // v2.78 — an audio CD extraction is running: ask, then stop it cleanly
    // (the track being written is removed, never left truncated).
    if (mediaaccess::IsRipping()) {
        if (MessageBoxW(hwnd, T("An audio CD extraction is running. Stop it and quit?"),
                        APP_NAME, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) != IDYES) return;
        mediaaccess::CancelRipAndWait();
    }
    // A YouTube wait loop is on the stack: never destroy under it. End the
    // wait; the gate drops its action and posts WM_CLOSE again once unwound.
    if (YtdlpWaitShown()) { YtdlpEndWaitForExit(); return; }
    if (!YtdlpInstallRunning() || YtdlpAbortRequested()) {
        if (YtdlpUpdateBusy()) YtdlpAbortAndWait(0);   // only a check (or already aborting)
        DestroyWindow(hwnd);
        return;
    }
    g_exitDeferred = true;
    Log("YTDLP", std::string("exit deferred until the update ends"));
    if (g_activeEngine == PlaybackEngine::MPV) {
        if (MPVIsPlaying() && !MPVIsPaused()) MPVPause();
    } else if (g_fxStream && BASS_ChannelIsActive(g_fxStream) == BASS_ACTIVE_PLAYING) {
        BASS_ChannelPause(g_fxStream);
    }
    HWND yt = GetYouTubeDialog();
    if (yt && IsWindowVisible(yt)) ShowWindow(yt, SW_HIDE);
    g_exitDeferredHadTray = g_trayIconVisible;
    RemoveTrayIcon();
    UnregisterGlobalHotkeys();
    ShowWindow(hwnd, SW_HIDE);
    SetTimer(hwnd, IDT_YTDLP_EXIT_CAP, 120000, nullptr);
}

// A relaunch (or "Open with") during a deferred exit: the user wants the app.
static void CancelDeferredExit(HWND hwnd) {
    if (!g_exitDeferred) return;
    g_exitDeferred = false;
    KillTimer(hwnd, IDT_YTDLP_EXIT_CAP);
    Log("YTDLP", std::string("deferred exit cancelled by a relaunch"));
    RegisterGlobalHotkeys();
    if (g_exitDeferredHadTray) CreateTrayIcon(hwnd);
    ShowWindow(hwnd, SW_SHOW);
    ForceForegroundWindow(hwnd);
}

// Window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_GETOBJECT: {
            // v2.83 — the title changes at every track, and NVDA/JAWS read the
            // new title of the focused window on their own. With "Announce
            // track changes" on, MediaAccess says the track itself: give screen
            // readers a fixed name so only one voice speaks. With it off (the
            // default), the title read by the screen reader is the only voice:
            // keep it.
            if (!g_speechTrackChange) break;
            const LRESULT r = FixedNameAccessible(hwnd, wParam, lParam, APP_NAME);
            if (r) return r;
            break;
        }
        case WM_CREATE: {
            g_hwnd = hwnd;
            // v2.72 — start the yt-dlp check FIRST, before anything below can
            // play a YouTube item from the command line: from here on every
            // YouTube action waits for the check (and for any update it finds).
            LaunchYtdlpUpdateCheck();
            HINSTANCE hInstance = reinterpret_cast<HINSTANCE>(GetWindowLongPtrW(hwnd, GWLP_HINSTANCE));

            INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_BAR_CLASSES};
            InitCommonControlsEx(&icc);

            CreateStatusBar(hwnd, hInstance);

            // Create video child window (hidden by default, shown when video plays)
            g_videoHwnd = CreateWindowExW(0, L"STATIC", nullptr,
                WS_CHILD | WS_CLIPSIBLINGS | SS_BLACKRECT,
                0, 0, 100, 100, hwnd, nullptr, hInstance, nullptr);

            if (!InitBass(hwnd)) {
                return -1;
            }

            // v2.32 — start watching for default-output-device changes so we can
            // auto-reroute playback (GitHub issue #7). Default-ON; opt out via
            // Options → Playback. Safe even if it fails to start.
            StartAudioDeviceWatch(hwnd);
            // v2.33 — seed the default-endpoint baseline so startup is silent and
            // only a REAL later change triggers a reroute/announcement.
            SeedAudioRerouteBaseline();

            InitDatabase();
            // v2.11 — shrink an existing history DB to the configured cap (the
            // old hard cap was 100; the new max is 50). g_historyLimit was set
            // by LoadSettings() before the window was created.
            PruneSongHistoryToLimit();
            InitEffects();
            LoadDSPSettings();
            InitSpeech(hwnd);
            RegisterGlobalHotkeys();

            // Set initial menu check states
            CheckMenuItem(GetMenu(hwnd), IDM_PLAY_SHUFFLE, g_shuffle ? MF_CHECKED : MF_UNCHECKED);
            CheckMenuItem(GetMenu(hwnd), IDM_PLAY_CROSSFADE_TOGGLE,
                          g_crossfadeEnabled ? MF_CHECKED : MF_UNCHECKED);
            UpdateRepeatMenuRadio(hwnd);   // v2.45 — seed the Repeat radio

            // Localize main menu based on active language.
            LocalizeMenu(GetMenu(hwnd));
            DrawMenuBar(hwnd);

            SetTimer(hwnd, IDT_UPDATE_TITLE, UPDATE_INTERVAL, nullptr);
            SetTimer(hwnd, IDT_SCHEDULER, 60000, nullptr);  // Check schedules every minute
            // Pre-warm the Edge voice catalog on a background thread so opening
            // Options (which fills the subtitle-voice combo) never blocks the UI
            // on the network. EdgeListVoices caches the result for the session.
            std::thread([]() { mediaaccess::EdgeListVoices(); }).detach();
            g_startupTime = GetTickCount();
            // v1.85 — explicit flag for the batch-open coalescing window.
            // Sèb reported that opening a .ts video from Explorer did nothing
            // when the early-elapsed check + non-empty playlist condition was
            // hit (file got pushed into g_playlist with no PlayTrack call).
            // Using a deterministic flag instead of GetTickCount() arithmetic
            // removes the wrap risk and makes the window unambiguous.
            g_startupBatchOpen = true;
            SetTimer(hwnd, IDT_STARTUP_OVER, BATCH_DELAY, nullptr);

            if (!g_pendingCuePath.empty()) {
                // v2.34 — a .cue was passed on the command line. Open it via the
                // synchronous orchestrator (SetExternalChapters + load atomic);
                // skip the generic playlist/folder-expand path.
                std::wstring cue = g_pendingCuePath;
                g_pendingCuePath.clear();
                OpenCueSheet(cue);
            } else if (!g_playlist.empty()) {
                int startIndex = -1;   // v2.83: a whole list (folder, files, playlist)
                if (g_playlist.size() == 1 && ShouldExpandToFolder(g_playlist[0])) {
                    std::wstring singleFile = g_playlist[0];
                    startIndex = ExpandFileToFolder(singleFile, g_playlist);   // a precise file
                }
                PlayTrack(StartIndexForNewList(startIndex), true, mediaaccess::shuffle::Intent::NewList);
            } else if (g_cliHadPathArg) {
                // v2.65 — a path was given but nothing playable came out of it
                // (typically a folder of unsupported formats). Say so, instead of
                // opening silently as if nothing had happened.
                Speak(Ts("No playable file in this folder"));
            }

            UpdateStatusBar();

            // Check for updates on startup (runs in background thread)
            CheckForUpdatesOnStartup();

            // v2.72 — the yt-dlp check started at the top of WM_CREATE;
            // hourly ticks recheck once 12 h have passed.
            SetTimer(hwnd, IDT_YTDLP_RECHECK, 60 * 60 * 1000, nullptr);

            // v2.61 (Phase 3b) — check YouTube channel subscriptions for new
            // uploads (background thread; silent when there are none/no subs).
            YouTubeCheckSubscriptionsAsync(true);

            // v1.63 — drain any CLI switches that came in with our own
            // command line (the launcher stashed them in g_pendingCliCommands).
            // Posted so it runs after WM_CREATE returns and the message pump
            // gets to deliver — gives PlayTrack a chance to settle first.
            if (!g_pendingCliCommands.empty()) {
                PostMessageW(hwnd, WM_APP_CLI, 0, 0);
            }

            return 0;
        }

        case WM_SIZE:
            // Forward to the status bar so its built-in autosize layout runs,
            // then resize the video child to fill what's left above it.
            // When minimized AND the user opted in to tray-on-minimize, hide
            // the window now (returns 0 to suppress default behavior).
            if (g_statusBar) {
                SendMessageW(g_statusBar, WM_SIZE, 0, 0);
            }
            if (wParam != SIZE_MINIMIZED && g_videoHwnd) {
                RECT rc;
                GetClientRect(hwnd, &rc);
                int sbH = 0;
                if (g_statusBar && IsWindowVisible(g_statusBar)) {
                    RECT sbRect;
                    GetWindowRect(g_statusBar, &sbRect);
                    sbH = sbRect.bottom - sbRect.top;
                }
                MoveWindow(g_videoHwnd, 0, 0, rc.right, rc.bottom - sbH, TRUE);
            }
            if (wParam == SIZE_MINIMIZED && g_minimizeToTray) {
                HideToTray(hwnd);
                return 0;
            }
            return 0;

        case WM_SYSKEYDOWN:
            // v1.80 — Windows routes any Alt+key combination through
            // WM_SYSKEYDOWN instead of WM_KEYDOWN. Without this case,
            // user-assigned Alt+ shortcuts (e.g. the v1.79 defaults
            // Alt+Left = SEEK_BACK_1M, Alt+Right = SEEK_FWD_1M) never
            // reached the dispatcher and silently did nothing. Falling
            // through to the WM_KEYDOWN body covers them. Bare Alt with
            // no other key still falls through to DefWindowProc below so
            // the menu bar activation behavior is preserved.
            [[fallthrough]];
        case WM_KEYDOWN:
            // -----------------------------------------------------------
            // Keyboard help ("describe key" mode)
            //
            // When g_keyboardHelpMode is on, every keypress in the main
            // window is announced instead of executed. The key bound to the
            // "Keyboard help" action is excluded so the user can always
            // toggle the mode off — even after remapping it away from the
            // F12 default (F12 still works as a safety net). See issue #11.
            // -----------------------------------------------------------
            if (g_keyboardHelpMode && !IsKeyboardHelpToggleKey(wParam)) {
                std::string desc = DescribeKey(wParam, lParam);
                if (!desc.empty()) Speak(desc);
                return 0;
            }
            if (wParam == VK_F11 && g_isVideoPlaying) {
                PostMessageW(hwnd, WM_COMMAND, IDM_VIDEO_FULLSCREEN, 0);
                return 0;
            }
            if (wParam == VK_ESCAPE && g_isFullscreen) {
                PostMessageW(hwnd, WM_COMMAND, IDM_VIDEO_FULLSCREEN, 0);
                return 0;
            }
            // -----------------------------------------------------------
            // Keymap dispatcher (REAPER-style)
            //
            // Build a Shortcut struct from the current VK + modifier state
            // and look it up in the active keymap. The keymap maps to an
            // action's IDM command, which we post via WM_COMMAND.
            //
            // Users customize bindings via Tools → Actions (F4). Regional
            // defaults live in <install>\KeyMaps\USA|FR-CA|FR-FR.MediaAccessKeyMap
            // and are auto-detected at first launch.
            //
            // Pure modifier presses (Ctrl/Shift/Alt/Win alone) are skipped
            // so they don't generate spurious lookups.
            // -----------------------------------------------------------
            switch ((UINT)wParam) {
                case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL:
                case VK_SHIFT:   case VK_LSHIFT:   case VK_RSHIFT:
                case VK_MENU:    case VK_LMENU:    case VK_RMENU:
                case VK_LWIN:    case VK_RWIN:
                case VK_CAPITAL: case VK_NUMLOCK:  case VK_SCROLL:
                    break;  // fall through to default break below
                default: {
                    mediaaccess::Shortcut sc;
                    sc.vk    = (UINT)wParam;
                    sc.ctrl  = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
                    sc.shift = (GetKeyState(VK_SHIFT)   & 0x8000) != 0;
                    sc.alt   = (GetKeyState(VK_MENU)    & 0x8000) != 0;
                    sc.win   = ((GetKeyState(VK_LWIN) & 0x8000) != 0) ||
                               ((GetKeyState(VK_RWIN) & 0x8000) != 0);  // v1.66
                    // When a DAISY book is loaded, Books-category bindings
                    // take precedence over Main-category bindings so the
                    // navigation keys (Shift+arrows, G, Shift+L, Shift+B)
                    // do the right thing for book reading.
                    int cmd = 0;
                    if (mediaaccess::DaisyIsActive()) {
                        cmd = mediaaccess::GetActiveKeyMap()
                                .FindCommandFor(sc, mediaaccess::ActionCategory::Books);
                    }
                    if (cmd == 0) {
                        cmd = mediaaccess::GetActiveKeyMap()
                                .FindCommandFor(sc, mediaaccess::ActionCategory::Main);
                    }
                    if (cmd != 0) {
                        PostMessageW(hwnd, WM_COMMAND, cmd, 0);
                        return 0;
                    }
                    break;
                }
            }
            break;

        case WM_LBUTTONDBLCLK:
            if (g_isVideoPlaying) {
                PostMessageW(hwnd, WM_COMMAND, IDM_VIDEO_FULLSCREEN, 0);
                return 0;
            }
            break;

        case WM_MOUSEMOVE:
            if (g_isFullscreen) {
                while (ShowCursor(TRUE) < 0) {}
                SetTimer(hwnd, IDT_FULLSCREEN_CURSOR_HIDE, FULLSCREEN_CURSOR_HIDE_MS, nullptr);
            }
            break;

        case WM_RBUTTONUP:
            if (g_isVideoPlaying) {
                HMENU hMenu = CreatePopupMenu();
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_FULLSCREEN,  T("Fullscreen\tF11"));
                AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_SUB_CYCLE,   T("Cycle Subtitles"));
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_SUB_LOAD,    T("Load Subtitle File..."));
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_AUDIO_CYCLE, T("Cycle Audio Track"));
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_ASPECT,      T("Cycle Aspect Ratio"));
                AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
                AppendMenuW(hMenu, MF_STRING, IDM_VIDEO_SCREENSHOT,  T("Take Screenshot"));
                POINT pt;
                GetCursorPos(&pt);
                TrackPopupMenu(hMenu, TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, nullptr);
                DestroyMenu(hMenu);
                return 0;
            }
            break;

        case WM_TIMER:
            // Multiplexed timer handler — wParam is the timer ID:
            //   IDT_UPDATE_TITLE         — periodic status-bar refresh.
            //   IDT_BATCH_FILES          — coalesce a burst of WM_COPYDATA file
            //                              drops into one PlayTrack() call so
            //                              "Open with…" of 30 files doesn't
            //                              start/stop the engine 30 times.
            //   IDT_SCHEDULER            — once-per-minute scheduled-event check.
            //   IDT_SCHED_DURATION       — scheduled fade/stop fire.
            //   IDT_FULLSCREEN_CURSOR_HIDE — auto-hide cursor during fullscreen
            //                              video after FULLSCREEN_CURSOR_HIDE_MS
            //                              of mouse inactivity.
            //   IDT_SLEEP_TIMER          — sleep-timer 1s tick.
            if (wParam == IDT_SONG_END) {   // crossfade phase 1 — local song heard to its end?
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
            }
            if (wParam == IDT_UPDATE_TITLE) {
                // Crossfade: keep the planned fade in line with the playlist,
                // shuffle, repeat, tempo and the position (cheap if unchanged).
                CrossfadeMaintain();
                // v1.94 — if a system capture self-stopped because its device was
                // lost, announce it once (NVDA) on the UI thread.
                if (mediaaccess::ConsumeSystemCaptureLost()) {
                    g_recordPaused = false;  // v2.24 — clear paused state if a paused capture was lost
                    Speak(Ts("Recording stopped, device lost"));
                }
                // v2.50 — A-B loop last-ditch safety net. The seamless wrap lives
                // in the tempo processor (source timebase); this 250 ms poll only
                // catches an edge where the in-pipeline wrap didn't fire. Not the
                // primary mechanism for any algorithm.
                if (g_loopEnabled && g_loopStart >= 0 && g_loopEnd > g_loopStart &&
                    g_activeEngine == PlaybackEngine::BASS &&
                    GetCurrentPosition() >= g_loopEnd) {
                    SeekToPosition(g_loopStart, false);  // silent: never talk over the loop
                }
                UpdateStatusBar();
                // Drive the subtitle prefetch scheduler on the UI thread (BASS
                // playback must stay on one thread). 250 ms granularity is fine
                // given the lookahead absorbs synthesis latency. Bail out if the
                // media changed under us (stale cues would play over a new file).
                if (s_subEdgeActive) {
                    // v2.52 — engine-neutral driver. A YouTube caption session is
                    // anchored on the videoId (survives the hybrid mpv->BASS swap);
                    // a normal session on the media path. Position/pause/speed come
                    // from whichever engine is active.
                    bool yt = s_subSourceIsYtCaption;
                    bool stale = yt ? (s_ytCaptionVideoId != GetCurrentYtVideoId())
                                    : (CurrentMediaPath() != s_subEdgeMedia);
                    if (stale) {
                        mediaaccess::SubStop(); SubtitleVolumeRestoreNow();
                        s_subEdgeActive = false; s_subEdgeMedia.clear(); s_subEdgeFf = -2;
                        s_subSourceIsYtCaption = false;
                    } else {
                        bool bass = (g_activeEngine == PlaybackEngine::BASS);
                        double pos    = bass ? GetCurrentPosition()        : MPVGetPosition();
                        bool   paused = bass ? IsCurrentlyPaused()         : MPVIsPaused();
                        double speed  = bass ? GetEffectivePlaybackSpeed() : MPVGetSpeed();
                        if (paused != s_subLastPaused) {
                            mediaaccess::SubOnPause(paused);
                            s_subLastPaused = paused;
                        }
                        // A position jump that isn't normal forward playback means
                        // a seek. The forward threshold scales with playback speed
                        // so fast playback isn't mistaken for a seek.
                        double dt = pos - s_subLastPos;
                        if (dt < -0.4 || dt > 0.5 + 0.3 * speed) mediaaccess::SubOnSeek(pos);
                        s_subLastPos = pos;
                        if (!paused) {
                            mediaaccess::SubSetSpeed(speed);   // widen lookahead at fast speeds
                            mediaaccess::SubOnTimePos(pos);
                        }
                    }
                }
            } else if (wParam == IDT_BATCH_FILES) {
                KillTimer(hwnd, IDT_BATCH_FILES);
                g_batchFilesPending = false;   // v2.64 — releases a deferred enqueue batch
                if (g_pendingFiles.empty()) {
                    // v2.65 — the Explorer command / drop yielded nothing playable
                    // (e.g. a folder of unsupported formats). Say so rather than
                    // silently doing nothing, which reads as a broken app.
                    Speak(Ts("No playable file in this folder"));
                }
                if (!g_pendingFiles.empty()) {
                    int startIndex = -1;   // v2.83: a whole list (folder, files, playlist)
                    if (g_pendingFiles.size() == 1 && ShouldExpandToFolder(g_pendingFiles[0])) {
                        startIndex = ExpandFileToFolder(g_pendingFiles[0], g_playlist);   // a precise file
                        g_pendingFiles.clear();
                    } else {
                        g_playlist = std::move(g_pendingFiles);
                        g_pendingFiles.clear();
                    }
                    PlayTrack(StartIndexForNewList(startIndex), true, mediaaccess::shuffle::Intent::NewList);
                    NotifyPlaylistContentChanged();   // v2.69 — the list was replaced
                    // v2.69 (Nicolas) — with the playlist window open it is the
                    // one the user is working in (radio cart wall). Pulling the
                    // main window forward would steal the focus mid-show, so
                    // raise the playlist instead.
                    // v2.77 — an open modal (update offer, message box) must
                    // take the foreground, not the window it disables: Lee
                    // opened files from Explorer while the update offer was
                    // up and the disabled main window took the keyboard, so
                    // nothing, not even Alt+F4, worked any more.
                    if (g_bringToFront && g_playlistDlg) {
                        SetForegroundWindow(ActiveWindowFor(g_playlistDlg));
                    } else if (g_bringToFront) {
                        if (!IsWindowVisible(hwnd)) {
                            RestoreFromTray(hwnd);
                        } else {
                            if (IsIconic(hwnd)) {
                                ShowWindow(hwnd, SW_RESTORE);
                            }
                            SetForegroundWindow(ActiveWindowFor(hwnd));
                        }
                    }
                }
            } else if (wParam == IDT_BATCH_ENQUEUE) {
                // v2.64 — Explorer "Add to MediaAccess queue" burst settled.
                // APPENDS to the playlist; never replaces it, never steals focus
                // (the user is still in Explorer), never restarts playback.
                KillTimer(hwnd, IDT_BATCH_ENQUEUE);
                static int s_enqueueDeferrals = 0;
                if (g_batchFilesPending && s_enqueueDeferrals < 20) {
                    // A play-batch is armed and would wipe us with its
                    // `g_playlist = std::move(g_pendingFiles)`. Let it land first,
                    // then append on top. Bounded so we can never livelock.
                    ++s_enqueueDeferrals;
                    SetTimer(hwnd, IDT_BATCH_ENQUEUE, BATCH_DELAY, nullptr);
                } else {
                    s_enqueueDeferrals = 0;
                    if (!g_pendingEnqueue.empty()) {
                        const int added = static_cast<int>(g_pendingEnqueue.size());
                        const size_t firstAdded = g_playlist.size();
                        g_playlist.insert(g_playlist.end(),
                                          std::make_move_iterator(g_pendingEnqueue.begin()),
                                          std::make_move_iterator(g_pendingEnqueue.end()));
                        g_pendingEnqueue.clear();
                        // Non-interrupting: the user is in Explorer and the screen
                        // reader may be mid-sentence. Speech reaches NVDA/JAWS
                        // regardless of which window has focus.
                        std::wstring msg = std::to_wstring(added) + L" " +
                                           T(added == 1 ? "track added to the queue"
                                                        : "tracks added to the queue");
                        SpeakW(msg.c_str(), /*interrupt=*/false);
                        // If something is playing OR paused we append silently —
                        // that IS the feature. Only when the player is completely
                        // idle (typically a cold start straight from Explorer, where
                        // LoadPlaybackState has restored an old playlist but nothing
                        // is playing) do we start, at the FIRST ITEM WE JUST ADDED,
                        // so the user hears what they queued and not last session's
                        // first track.
                        // v2.83 — with shuffle on, a new cycle that starts with
                        // one of the added tracks, drawn at random, then the
                        // other added ones, then the rest of the list.
                        if (!IsCurrentlyPlaying() && !IsCurrentlyPaused()) {
                            if (g_shuffle && g_playlist.size() > 1)
                                PlayTrack(mediaaccess::shuffle::NewListFromGroup(g_playlist, static_cast<int>(firstAdded), added),
                                          true, mediaaccess::shuffle::Intent::NewList);
                            else
                                PlayTrack(static_cast<int>(firstAdded));
                        }
                    }
                }
            } else if (wParam == IDT_SCHEDULER) {
                CheckScheduledEvents();
            } else if (wParam == IDT_SCHED_DURATION) {
                KillTimer(hwnd, IDT_SCHED_DURATION);
                HandleScheduledDurationEnd();
            } else if (wParam == IDT_FULLSCREEN_CURSOR_HIDE) {
                KillTimer(hwnd, IDT_FULLSCREEN_CURSOR_HIDE);
                if (g_isFullscreen) {
                    POINT pt;
                    GetCursorPos(&pt);
                    RECT rc;
                    GetWindowRect(hwnd, &rc);
                    if (PtInRect(&rc, pt)) while (ShowCursor(FALSE) >= 0) {}
                }
            } else if (wParam == IDT_SLEEP_TIMER) {
                mediaaccess::SleepOnTick();
            } else if (wParam == IDT_STARTUP_OVER) {
                // v1.85 — end of the startup batch-open coalescing window.
                KillTimer(hwnd, IDT_STARTUP_OVER);
                g_startupBatchOpen = false;
            } else if (wParam == IDT_YTDLP_RECHECK) {
                // v2.72 — hourly tick: recheck yt-dlp once 12 h have passed.
                YtdlpMaybeRecheck(false);
                return 0;
            } else if (wParam == IDT_YTDLP_EXIT_CAP) {
                // v2.72 — a deferred exit never waits more than 2 minutes.
                KillTimer(hwnd, IDT_YTDLP_EXIT_CAP);
                Log("YTDLP", std::string("deferred exit: 2-minute cap reached"));
                YtdlpAbortAndWait(5000);
                if (YtdlpWaitShown()) {   // never destroy under a wait loop
                    g_exitDeferred = false;
                    YtdlpEndWaitForExit();
                    return 0;
                }
                DestroyWindow(hwnd);
                return 0;
            } else if (wParam == IDT_DEVICE_REROUTE) {
                // v2.32 — the audio-device-change notification burst has
                // settled; perform the actual reroute now.
                KillTimer(hwnd, IDT_DEVICE_REROUTE);
                HandleAudioDeviceChange();
                return 0;
            } else if (wParam == IDT_SUBTITLE_FADE) {
                // Smoothly ramp the mpv video volume toward the duck target
                // (~0.10 per 20 ms tick => a 0.7 swing fades in ~140 ms).
                const double step = 0.10;
                if (s_duckCurrent < s_duckTarget)
                    s_duckCurrent = (s_duckCurrent + step > s_duckTarget) ? s_duckTarget : s_duckCurrent + step;
                else
                    s_duckCurrent = (s_duckCurrent - step < s_duckTarget) ? s_duckTarget : s_duckCurrent - step;
                // v2.52 — write the ramp to the ACTIVE engine's sink: MPV video
                // volume in video mode, the BASS music sink in audio mode.
                if (g_activeEngine == PlaybackEngine::BASS) {
                    g_subtitleBassDuck.store((float)s_duckCurrent, std::memory_order_relaxed);
                    if (g_legacyVolume && g_fxStream) {
                        float base = g_muted ? 0.0f : (g_volume * g_volume);
                        BASS_ChannelSetAttribute(g_fxStream, BASS_ATTRIB_VOL, base * (float)s_duckCurrent);
                    }
                } else {
                    MPVSetDuck((float)s_duckCurrent);   // v2.44 — single-owner video volume
                }
                if (s_duckCurrent == s_duckTarget) KillTimer(hwnd, IDT_SUBTITLE_FADE);
                return 0;
            }
            return 0;

        case WM_SPEAK:
            DoSpeak();
            return 0;

        case WM_SPEAK_SUBTITLE: {
            // v1.81 — a subtitle line just appeared in the video. The
            // wchar_t* was malloc'd by MPVEventThread (video_engine.cpp)
            // and we own it now. Speak with interrupt=true so the latest
            // line cancels any in-flight one (subtitles flow fast; chaining
            // would lag behind the picture). Gated by g_speakSubtitles.
            wchar_t* text = reinterpret_cast<wchar_t*>(lParam);
            if (text) {
                // Live screen-reader path: when speaking subtitles AND either the
                // method is the screen reader, OR the Edge reader failed for this
                // media (no text cues / network down) so we fall back to live.
                // v2.52 — NOT for a YouTube caption session: our own scheduler
                // already reads it (Edge clip or cue-crossing emit), and the .vtt
                // is also loaded into mpv for the picture/seek — without this guard
                // mpv's sub-text would speak each line a SECOND time (double-read).
                // v2.73 — decide by the SOURCE playing, not by that flag: during a
                // YouTube video only our scheduler reads (it follows "Read YouTube
                // subtitles aloud"); lines merely shown on the picture are never
                // spoken, and a local video is never silenced by a flag left over
                // from the previous YouTube video.
                bool speakLine = GetCurrentYtVideoId().empty() && g_speakSubtitles &&
                                 (!g_subtitleUseEdgeVoice || s_subEdgeFailed);
                if (speakLine) SpeakW(text, true);
                // v2.73 — diagnostic, once per media: a subtitle line is on the
                // picture (sub-text follows the displayed track), and whether this
                // live path read it.
                {
                    static std::wstring s_subLogKey;
                    std::wstring key = GetCurrentYtVideoId().empty() ? CurrentMediaPath()
                                                                     : GetCurrentYtVideoId();
                    if (key != s_subLogKey) {
                        s_subLogKey = key;
                        Log("SUBS", std::wstring(L"first subtitle line on the picture; read by the live path: ") +
                                    (speakLine ? L"yes" : L"no"));
                    }
                }
                free(text);
            }
            return 0;
        }

        case WM_MPV_AUDIO_FAIL:
            // v2.82 — mpv could not open the chosen output: "auto" for this file.
            MPVAudioDeviceFallback();
            return 0;

        case WM_SUBTITLE_AUTOSTART:
            // mpv finished loading a file (tracks known) — (re)start the Edge
            // subtitle reader for it if that method is enabled. The heavy work
            // is dispatched to a worker inside RefreshSubtitleEdge, so this
            // does not block the UI.
            RefreshSubtitleEdge();
            return 0;

        case WM_SUBTITLE_READY: {
            // A background cue extraction finished; start the scheduler on the
            // UI thread if this result is still the current request and wanted.
            SubPrepResult* r = reinterpret_cast<SubPrepResult*>(lParam);
            if (r) {
                // v2.52 — a result is current if it is the latest request and its
                // source still matches: a YouTube caption result matches by videoId
                // (either engine), a normal result by media path + Edge method.
                // v2.73 — YouTube results follow the YouTube "read aloud" box;
                // local media still follow "Speak subtitles".
                bool current = (r->gen == s_subPrepGen.load()) &&
                    ( (!r->isYt && g_speakSubtitles && g_subtitleUseEdgeVoice && r->media == CurrentMediaPath()) ||
                      ( r->isYt && g_ytCaptionsSpeak && r->ytVideoId == GetCurrentYtVideoId()) );
                if (current && !r->cues.empty()) {
                    // YouTube captions with the screen-reader (non-Edge) method run
                    // live-only (no synthesis worker); everything else uses Edge.
                    bool liveOnly = (r->isYt && !g_subtitleUseEdgeVoice);
                    mediaaccess::SubSetDuckCallback(SubtitleDuck);
                    mediaaccess::SubSetFallbackCallback(SubtitleFallbackSpeak);
                    mediaaccess::SubSetCueSpeakCallback(liveOnly ? SubtitleCueSpeak : nullptr);
                    mediaaccess::SubSetVoiceVolume(g_subtitleVoiceVolume);  // v2.52
                    mediaaccess::SubStart(r->cues, r->voice, 2.5, r->duck, r->rate, liveOnly);
                    s_subEdgeActive = true; s_subEdgeFailed = false;
                    s_subSourceIsYtCaption = r->isYt;
                    s_ytCaptionLiveOnly = liveOnly;  // v2.52 — remember the method so a setting change restarts
                    if (r->isYt) { s_ytCaptionVideoId = r->ytVideoId; }
                    else         { s_subEdgeMedia = r->media; s_subEdgeFf = r->ff; }
                    bool bass = (g_activeEngine == PlaybackEngine::BASS);
                    s_subLastPos = bass ? GetCurrentPosition() : MPVGetPosition();
                    s_subLastPaused = bass ? IsCurrentlyPaused() : MPVIsPaused();
                } else if (r->gen == s_subPrepGen.load() && !r->isYt) {
                    // No usable text cues for this media. Mark failed so the live
                    // screen-reader path takes over for text tracks; for image
                    // tracks (no text anywhere) tell the user once why it's silent.
                    SubtitleVolumeRestoreNow();
                    s_subEdgeActive = false; s_subEdgeFailed = true;
                    s_subEdgeMedia = r->media;
                    std::wstring codec = MPVGetActiveSubtitleCodec();
                    bool image = codec.find(L"pgs") != std::wstring::npos ||
                                 codec.find(L"dvb") != std::wstring::npos ||
                                 codec.find(L"dvd") != std::wstring::npos ||
                                 codec.find(L"vob") != std::wstring::npos;
                    if (image) Speak(Ts("Image-based subtitles cannot be read aloud"));  // v2.44 — localized
                }
                delete r;
            }
            return 0;
        }

        case WM_YT_CAPTION_READY: {
            // v2.52 — a background YouTube auto-caption fetch finished. lParam is a
            // heap YtCaptionReady* (vtt path on success, else a failure reason key).
            YtCaptionReady* r = reinterpret_cast<YtCaptionReady*>(lParam);
            if (!r) return 0;
            if ((int)wParam != GetYtCaptionGen()) { delete r; return 0; }  // stale
            if (r->vtt.empty()) {
                // Accurate reason: a transient 429/network error says "try again";
                // only a clean run with no captions says "no captions".
                Speak(Ts(r->failKey ? r->failKey : "No captions available for this video"));
                delete r;
                return 0;
            }
            s_ytCaptionVtt = r->vtt;
            s_ytCaptionVideoId = GetCurrentYtVideoId();
            s_subSourceIsYtCaption = true;
            delete r;
            // v2.52 — a NEW caption file arrived (e.g. the user changed the caption
            // language). Stop any active reader so RefreshSubtitleEdge reloads the
            // new file instead of keeping the old language (its gate only checks the
            // videoId, which is unchanged for a language switch on the same video).
            if (s_subEdgeActive) { mediaaccess::SubStop(); SubtitleVolumeRestoreNow(); s_subEdgeActive = false; }
            // In video mode, also hand the file to mpv so the picture shows subs
            // and the "1 subtitle" seek unit works — v2.73: only when "Show
            // YouTube subtitles on the picture" is checked.
            if (g_ytCaptionsShow && g_activeEngine == PlaybackEngine::MPV && IsMPVInitialized())
                MPVLoadExternalSubtitle(s_ytCaptionVtt.c_str());
            RefreshSubtitleEdge();   // starts the reader (Edge or live screen reader)
            return 0;
        }

        case WM_SONG_DECODE_END:   // crossfade phase 1
            HandleSongDecodeEnd(wParam);
            return 0;

        case WM_CROSSFADE_START:
            HandleCrossfadeStart(wParam, lParam);
            return 0;

        case WM_CROSSFADE_OUT_DONE:
            HandleCrossfadeOutDone(wParam);
            return 0;

        case WM_CROSSFADE_MAINTAIN:
            CrossfadeMaintain();
            return 0;

        case WM_CROSSFADE_SILENCE:
            HandleCrossfadeSilence(lParam);
            return 0;

        case WM_CROSSFADE_CD_JOIN:
            HandleCrossfadeCdJoin(wParam);
            return 0;

        case WM_LOUDNESS_RESULT:
            mediaaccess::HandleLoudnessResult(lParam);
            return 0;

        case WM_META_CHANGED:
            AnnounceStreamMetadata();
            UpdateWindowTitle();
            return 0;

        case WM_ACTIVATEAPP:
            // v1.59 — when MediaAccess gains app-level focus (Alt+Tab from
            // another app, taskbar click, tray restore), speak the current
            // track / station / book title via SpeakTagTitle so the screen
            // reader user immediately knows what's playing without having
            // to press a shortcut. Gated by Options > Playback > "Announce
            // track when MediaAccess gets focus" (default ON).
            //
            // wParam is TRUE on activation, FALSE on deactivation. We only
            // act on activation.
            if (wParam && g_announceTrackOnFocus) {
                // Only announce when something is actually loaded.
                // SpeakTagTitle returns silently if nothing to say.
                bool somethingPlaying =
                    (g_currentTrack >= 0 &&
                     g_currentTrack < (int)g_playlist.size()) ||
                    g_activeEngine == PlaybackEngine::MPV ||
                    mediaaccess::DaisyIsActive();
                if (somethingPlaying) {
                    SpeakTagTitle();
                }
            }
            return 0;

        case WM_YT_HYBRID_READY: {
            // YouTube hybrid background download finished — swap mpv -> BASS.
            std::wstring* idPtr = reinterpret_cast<std::wstring*>(lParam);
            if (idPtr) {
                YouTubeOnHybridDownloadReady(*idPtr);
                delete idPtr;
            }
            return 0;
        }

        // v1.98 — async YouTube subsystem. Workers post these to the main
        // window; the handlers (in youtube.cpp) own + free the heap payload and
        // are robust if the modeless YouTube dialog has since been closed.
        case WM_YT_LOAD_MORE_DONE:
            YouTubeOnLoadMoreDone(lParam);
            return 0;

        case WM_YT_FORMATS_READY:
            YouTubeOnFormatsReady(lParam);
            return 0;

        case WM_YT_DESC_READY:
            YouTubeOnDescReady(lParam);
            return 0;

        case WM_YT_DOWNLOAD_DONE:
            YouTubeOnDownloadDone(lParam);
            return 0;

        case WM_YT_SEARCH_DONE:   // v1.99 — background first-page search / playlist load
            YouTubeOnSearchDone(lParam);
            return 0;

        case WM_YT_BATCH_PROGRESS:  // v2.12 — "Download all" per-item progress
            YouTubeOnBatchProgress(wParam, lParam);
            return 0;

        case WM_YT_BATCH_DONE:      // v2.12 — "Download all" finished
            YouTubeOnBatchDone(lParam);
            return 0;

        case WM_YT_SUBS_CHECK_DONE:  // v2.61 (Phase 3b) — subscription new-video check
            YouTubeOnSubsCheckDone(lParam);
            return 0;

        case WM_PLAYLIST_DURATIONS:   // v2.76 — relay to an open playlist manager
            if (g_playlistDlg) PostMessageW(g_playlistDlg, WM_PLAYLIST_DURATIONS, 0, 0);
            return 0;

        case WM_PLAYLIST_TOTAL_DONE:  // v2.64 — playlist total-duration computed
            OnPlaylistTotalDone(lParam);
            return 0;

        case WM_USER + 200: {
            // Update check result
            auto* data = reinterpret_cast<std::pair<UpdateInfo, bool>*>(lParam);
            if (data) {
                HandleUpdateCheckResult(hwnd, &data->first, data->second);
                delete data;
            }
            return 0;
        }

        case WM_USER + 201:
            // Apply downloaded update
            ApplyUpdate();
            return 0;

        case WM_DAISY_NEXT_CLIP_LOCAL:
            // BASS worker thread told us a clip finished — advance on the
            // main thread where we can safely free streams.
            DaisyOnClipEnded((int)wParam);
            return 0;

        case mediaaccess::WM_TTS_END_OF_STREAM:
            // SAPI told us a paragraph stream ended — wParam carries the ended
            // stream number (v2.35) so the handler can ignore stale/purged streams.
            DaisyOnTtsEndOfStream((unsigned long)wParam);
            return 0;

        case WM_BOOKEDGE_READY:
            // v2.48 — Edge synth finished for the current book paragraph; create
            // and play its BASS clip on the UI thread (wParam=gen, lParam=segIdx).
            mediaaccess::BookEdgeOnReadyToPlay((int)wParam, (int)(intptr_t)lParam);
            return 0;

        case WM_BOOKEDGE_END:
            // v2.48 — an Edge book paragraph clip finished; advance to the next.
            DaisyOnBookEdgeEnd((int)wParam, (int)(intptr_t)lParam);
            return 0;

        case WM_HOTKEY: {
            // System-wide hotkey fired (RegisterHotKey from hotkeys.cpp).
            // IDs 0x7F00..0x7F03 are reserved for the always-on media keys
            // (Play/Pause / Stop / Prev / Next); everything else matches a
            // user-defined entry in g_hotkeys produced by
            // SyncGlobalHotkeysFromKeymap() out of the keymap's Global category.
            int hotkeyId = static_cast<int>(wParam);

            switch (hotkeyId) {
                case 0x7F00: // HOTKEY_ID_MEDIA_PLAYPAUSE
                    PostMessage(hwnd, WM_COMMAND, IDM_PLAY_PLAYPAUSE, 0);
                    return 0;
                case 0x7F01: // HOTKEY_ID_MEDIA_STOP
                    PostMessage(hwnd, WM_COMMAND, IDM_PLAY_STOP, 0);
                    return 0;
                case 0x7F02: // HOTKEY_ID_MEDIA_PREV
                    PostMessage(hwnd, WM_COMMAND, IDM_PLAY_PREV, 0);
                    return 0;
                case 0x7F03: // HOTKEY_ID_MEDIA_NEXT
                    PostMessage(hwnd, WM_COMMAND, IDM_PLAY_NEXT, 0);
                    return 0;
            }

            // Handle user-defined hotkeys. Prefer commandId (set by the
            // keymap-driven global sync); fall back to the legacy actionIdx
            // path for hotkeys that came in from the old [Hotkeys] INI.
            for (const auto& hk : g_hotkeys) {
                if (hk.id == hotkeyId) {
                    int cmd = (hk.commandId != 0)
                                ? hk.commandId
                                : g_hotkeyActions[hk.actionIdx].commandId;
                    // v2.40 — for actions that open a (modal) window, raise the
                    // owner to the foreground now, before the queued WM_COMMAND
                    // opens the dialog, so it activates and NVDA follows.
                    if (IsWindowOpeningGlobalCommand(cmd))
                        ForceForegroundWindow(hwnd);
                    PostMessage(hwnd, WM_COMMAND, cmd, 0);
                    break;
                }
            }
            return 0;
        }

        case WM_TRAYICON:
            // Notification icon callback. lParam is the mouse event the shell
            // forwarded; we only care about double-click (restore) and right-up
            // (context menu).
            if (lParam == WM_LBUTTONDBLCLK) {
                RestoreFromTray(hwnd);
            } else if (lParam == WM_RBUTTONUP) {
                ShowTrayMenu(hwnd);
            }
            return 0;

        case WM_COPYDATA: {
            // Cross-process inbox from a second launch of MediaAccess.exe.
            // The launcher in wWinMain encodes intent via cds->dwData:
            //   1 — first file in a "Open with..." batch (lpData = wide path)
            //   2 — subsequent file in that same batch
            //   3 — bare relaunch (no payload) → restore window, foreground it
            //   4 — CLI switch payload ("verb\0param\0" UTF-16) — see cli_switches
            // Sentinels 1/2 funnel through a brief BATCH_DELAY coalescing
            // window (IDT_BATCH_FILES) so Explorer's per-file SendMessage
            // storm doesn't restart playback once per file.
            COPYDATASTRUCT* cds = reinterpret_cast<COPYDATASTRUCT*>(lParam);
            // v1.63 — if we're already tearing down (WM_DESTROY in flight),
            // drop late deliveries silently rather than touch a half-freed
            // BASS state.
            if (g_isShuttingDown) return TRUE;
            // v2.72 — a relaunch during a deferred exit (yt-dlp update still
            // running) brings the app back, unless it is a /quit.
            if (g_exitDeferred) {
                bool isQuit = false;
                if (cds && cds->dwData == 4 && cds->lpData && cds->cbData > 0) {
                    CliCommand q;
                    isQuit = DecodeCliPayload(cds->lpData, cds->cbData, q) && q.verb == CliVerb::Quit;
                }
                if (!isQuit) CancelDeferredExit(hwnd);
            }
            // v1.63 — dwData == 4: CLI switch ("verb\0param\0" UTF-16).
            if (cds && cds->dwData == 4 && cds->lpData && cds->cbData > 0) {
                CliCommand cmd;
                if (DecodeCliPayload(cds->lpData, cds->cbData, cmd)) {
                    ApplyCliCommand(hwnd, cmd, /*fromRemote=*/true);
                }
                return TRUE;
            }
            // dwData == 3: second launch with no file args — just bring the
            // existing window back. Fixes "desktop icon does nothing when
            // MediaAccess is hidden in the system tray".
            if (cds && cds->dwData == 3) {
                RestoreFromTray(hwnd);
                // v2.33 — route through ForceForegroundWindow, not a plain
                // SetForegroundWindow: when a relaunch after an in-app update
                // loses the single-instance race, the new process exits and
                // this activate path is what brings the existing window back.
                // It must defeat the foreground lock so NVDA follows the focus
                // (ForceForegroundWindow also handles the iconic/show steps).
                ForceForegroundWindow(hwnd);
                return TRUE;
            }
            if (cds && (cds->dwData == 1 || cds->dwData == 2) && cds->lpData) {
                const wchar_t* filePath = static_cast<const wchar_t*>(cds->lpData);
                DWORD attrs = GetFileAttributesW(filePath);
                if (attrs != INVALID_FILE_ATTRIBUTES) {
                    std::wstring path = filePath;
                    bool isFolder = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
                    // v1.85 — explicit flag (set in WM_CREATE, cleared by
                    // IDT_STARTUP_OVER after BATCH_DELAY ms). Replaces the
                    // GetTickCount()-based check that misbehaved on the .ts
                    // Explorer-open bug Sèb reported: when the elapsed window
                    // was active and g_playlist had been pre-populated by the
                    // first Explorer drop, the file silently got pushed into
                    // g_playlist with no PlayTrack call ever scheduled.
                    // v1.93 — folder paths handled like Ctrl+V (Jack's CLI bug):
                    // recursively enumerate instead of pushing the raw string.
                    // v2.34 — a .cue is a single logical "open album", not a
                    // member of an Explorer multi-file storm. Route it OUTSIDE
                    // the batch coalescer and open it synchronously so the
                    // SetExternalChapters + load stay atomic (a deferred path
                    // risks the one-shot external-chapter latch firing on the
                    // wrong load).
                    if (!isFolder && IsCueFile(path)) {
                        OpenCueSheet(path);
                    } else if (!g_disableBatchDelay && g_startupBatchOpen && !g_playlist.empty()) {
                        if (isFolder) {
                            AddFilesFromFolder(path, g_playlist, /*includeVideo=*/true);
                        } else if (IsPlaylistFile(path)) {
                            auto entries = ParsePlaylist(path);
                            g_playlist.insert(g_playlist.end(), entries.begin(), entries.end());
                        } else if (IsOpenableMediaPath(path)) {  // v2.51 — skip unsupported (e.g. .jpg)
                            g_playlist.push_back(path);
                        }
                    } else {
                        if (isFolder) {
                            AddFilesFromFolder(path, g_pendingFiles, /*includeVideo=*/true);
                        } else if (IsPlaylistFile(path)) {
                            auto entries = ParsePlaylist(path);
                            g_pendingFiles.insert(g_pendingFiles.end(), entries.begin(), entries.end());
                        } else if (IsOpenableMediaPath(path)) {  // v2.51 — skip unsupported (e.g. .jpg)
                            g_pendingFiles.push_back(path);
                        }
                        g_batchFilesPending = true;   // v2.64 — defer any enqueue batch until this lands
                        SetTimer(hwnd, IDT_BATCH_FILES, g_disableBatchDelay ? 0 : BATCH_DELAY, nullptr);
                    }
                }
            }
            return TRUE;
        }

        case WM_INITMENUPOPUP:
            // Lazy-populate the "Recent files" submenu the instant a top-level
            // menu is about to open. Avoids dynamically tracking recent-files
            // changes during normal playback — we just rebuild on demand.
            // HIWORD(lParam) is TRUE for the window menu (Alt+Space); skip it.
            //
            // v2.11 (issue #3) — only rebuild when the FILE menu itself is
            // opening (wParam is the popup about to appear). WM_INITMENUPOPUP
            // also fires when the Recent Files SUBMENU opens; rebuilding it then
            // would DeleteMenu+AppendMenu the very items the user is about to
            // activate, and the resulting WM_COMMAND was lost (recent-file entry
            // did nothing). Guarding on the File menu rebuilds one step earlier,
            // while the items stay stable at activation time — and also stops the
            // needless rebuild on every other menu (Tools, Help, …).
            if (HIWORD(lParam) == FALSE) {
                HMENU hMenu = GetMenu(hwnd);
                if (hMenu &&
                    reinterpret_cast<HMENU>(wParam) == GetSubMenu(hMenu, 0)) {
                    UpdateRecentFilesMenu(hMenu);
                }
                UpdateRepeatMenuRadio(hwnd);   // v2.45 — reflect g_repeatMode (e.g. after the E cycle)
                // Crossfade can also change in Options.
                CheckMenuItem(GetMenu(hwnd), IDM_PLAY_CROSSFADE_TOGGLE,
                              g_crossfadeEnabled ? MF_CHECKED : MF_UNCHECKED);
            }
            break;

        case WM_CONTEXTMENU:
            // Applications key / Shift+F10 / right click in the main window: the
            // playback toggles, with their keys, named like their announcements.
            if (!g_isVideoPlaying) {
                ShowMainContextMenu(hwnd, lParam);
                return 0;
            }
            break;

        case WM_COMMAND:
            // Giant menu/action dispatch. Most IDM_* ids come from either the
            // menu bar, the accelerator table, the keymap dispatcher above, or
            // global hotkeys (WM_HOTKEY). Dynamic-range IDs (recent files,
            // audio devices, effect presets) fall through to the default and
            // are routed by DispatchDynamicRangeCommand.
            switch (LOWORD(wParam)) {
                case IDM_FILE_OPEN:
                    ShowOpenDialog();
                    break;
                case IDM_FILE_ADD_FOLDER:
                    ShowAddFolderDialog();
                    break;
                case IDM_FILE_PLAYLIST:
                    ShowPlaylistDialog();
                    break;
                case IDM_FILE_OPEN_URL:
                    ShowOpenURLDialog();
                    break;
                case IDM_FILE_YOUTUBE:
                    ShowYouTubeDialog(hwnd);
                    break;
                // v2.28 (issue #6) — user-assignable Global YouTube download actions.
                // These ids are also context-menu return values inside YouTubeDlgProc
                // (TrackPopupMenu TPM_RETURNCMD, not posted as WM_COMMAND), so handling
                // them here only catches the WM_HOTKEY->WM_COMMAND path; no conflict.
                case IDM_YT_CTX_DL_M4A:
                case IDM_YT_CTX_DL_MP3:
                case IDM_YT_CTX_DL_OGG:
                case IDM_YT_CTX_DL_WAV:
                case IDM_YT_CTX_DL_VIDEO:
                case IDM_YT_CTX_DL_OPTS:
                    YouTubeDownloadSelectedFromAction(LOWORD(wParam));
                    break;
                case IDM_YT_DL_PLAYING:
                    YouTubeDownloadCurrentlyPlaying();
                    break;
                case IDM_YT_DL_PLAYING_MP3:
                    YouTubeDownloadCurrentlyPlayingMp3();
                    break;
                case IDM_YT_DL_PLAYING_OGG:
                    YouTubeDownloadCurrentlyPlayingOgg();
                    break;
                case IDM_YT_DL_PLAYING_WAV:   // v2.64 — WAV 24-bit / 44.1 kHz
                    YouTubeDownloadCurrentlyPlayingWav();
                    break;
                case IDM_YT_DL_PLAYING_VIDEO:
                    YouTubeDownloadCurrentlyPlayingVideo();
                    break;
                case IDM_FILE_RADIO:
                    ShowRadioDialog();
                    break;
                case IDM_FILE_ADD_TO_FAVORITES:
                    AddCurrentStreamToFavorites();
                    break;
                case IDM_FILE_SCHEDULE:
                    ShowSchedulerDialog();
                    break;
                case IDM_FILE_PODCAST:
                    ShowPodcastDialog();
                    break;
                case IDM_FILE_YTSUBS:   // v2.61 (Phase 3b) — YouTube channel subscriptions
                    ShowYtSubscriptionsDialog(hwnd);
                    break;
                case IDM_CD_RIP_OPEN:   // v2.78 — audio CD extraction (modeless)
                    ShowCdRipDialog(hwnd);
                    break;
                case IDM_FILE_EXIT:
                    // v2.72 — through DestroyWindow (WM_DESTROY saves the
                    // settings), deferred while a yt-dlp update runs.
                    RequestAppExit(hwnd);
                    break;
                case IDM_FILE_HIDE_TRAY:
                    HideToTray(hwnd);
                    break;
                case IDM_FILE_PASTE:
                    PasteMediaFromClipboard();
                    break;
                case IDM_TOOLS_OPTIONS:
                    ShowOptionsDialog();
                    break;
                case IDM_HELP_PLUGINS:
                    MessageBoxW(hwnd, GetLoadedPluginsInfo().c_str(), T("Loaded Plugins"), MB_OK | MB_ICONINFORMATION);
                    break;
                case IDM_HELP_TEST_YOUTUBE:
                    ShowTestYouTubePlayback();
                    break;
                case IDM_HELP_CLEAR_YT_CACHE:
                    HelpClearYouTubeCache(hwnd);
                    break;
                case IDM_HELP_UPDATES:
                    ShowCheckForUpdatesDialog(hwnd, false);
                    break;
                case IDM_HELP_DOWNLOAD_LATEST:
                    // Direct, permanent download of the latest full installer — a
                    // reliable fallback when the in-app auto-update can't complete
                    // (e.g. a network that truncates the download). The fixed-name
                    // "MediaAccessInstaller.exe" mirror is uploaded to every
                    // release, so /latest/download/<name> always fetches the newest
                    // one in a single click. Requested by a user (David).
                    ShellExecuteW(hwnd, L"open",
                        L"https://github.com/reaperaccessible/MediaAccess/releases/latest/download/MediaAccessInstaller.exe",
                        nullptr, nullptr, SW_SHOWNORMAL);
                    break;
                case IDM_HELP_SET_DEFAULT:
                    HelpSetAsDefault(hwnd);
                    break;
                case IDM_HELP_AUDIT_LAYOUT:
                    AuditOptionsLayout();
                    break;
                case IDM_HELP_AUDIO_DIAG: {
                    // v2.12 — dump the BASS/BASSWASAPI device tables to a text
                    // file so a tester (Sèb) can email it; this is how we'll
                    // finally diagnose Automatic loopback detection with real
                    // data instead of guessing.
                    std::wstring p = mediaaccess::WriteAudioDiagnostic();
                    if (!p.empty()) {
                        std::wstring body = T("Audio diagnostic saved to:");
                        body += L"\n\n";
                        body += p;
                        MessageBoxW(hwnd, body.c_str(), T("Audio diagnostic"),
                                    MB_OK | MB_ICONINFORMATION);
                    } else {
                        MessageBoxW(hwnd, T("Could not save the audio diagnostic."),
                                    T("Audio diagnostic"), MB_OK | MB_ICONERROR);
                    }
                    break;
                }
                case IDM_KEYBOARD_HELP_TOGGLE:
                    g_keyboardHelpMode = !g_keyboardHelpMode;
                    Speak(Ts(g_keyboardHelpMode ? "Keyboard help on"
                                                : "Keyboard help off"));
                    break;
                case IDM_TOOLS_ACTIONS:
                    mediaaccess::ShowActionsWindow(hwnd);
                    break;
                // -----------------------------------------------------------
                // DAISY / EPUB book reader (v1.49 Phase 1)
                // -----------------------------------------------------------
                case IDM_FILE_OPEN_BOOK:
                    mediaaccess::OpenBookFromDialog(hwnd);
                    break;
                case IDM_TOOLS_BOOK_LIBRARY:
                    mediaaccess::ShowBookLibrary(hwnd);
                    break;
                case IDM_TOOLS_AUDIO_SLOTS:
                    ShowAudioSlotsDialog(hwnd);
                    break;
                case IDM_AUDIO_DEVICE_CYCLE:
                    CycleAudioDevice();
                    break;
                case IDM_AUDIO_DEVICE_SPEAK:
                    SpeakCurrentAudioDevice();
                    break;
                case IDM_BOOK_NAV_LEVEL_UP:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyCycleNavLevel(+1);
                    break;
                case IDM_BOOK_NAV_LEVEL_DOWN:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyCycleNavLevel(-1);
                    break;
                case IDM_BOOK_NAV_FORWARD:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyNavigateForward();
                    break;
                case IDM_BOOK_NAV_BACKWARD:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyNavigateBackward();
                    break;
                case IDM_BOOK_ANNOUNCE_LOCATION:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyAnnounceCurrentLocation();
                    break;
                case IDM_BOOK_ADD_BOOKMARK_WITH_NOTE:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::PromptAddBookmark(hwnd);
                    break;
                case IDM_BOOK_GO_TO_PAGE:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::PromptGoToPage(hwnd);
                    break;
                case IDM_BOOK_TOGGLE_TEXT_WINDOW:
                    mediaaccess::BookTextWindowToggle(hwnd);
                    break;
                case IDM_BOOK_SEARCH:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::PromptSearchInBook(hwnd);
                    break;
                case IDM_BOOK_BOOKMARK_LIST:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::ShowBookmarkList(hwnd);
                    break;
                case IDM_BOOK_ANNOUNCE_PROGRESS:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::DaisyAnnounceProgress();
                    break;
                case IDM_BOOK_TOGGLE_SKIP:
                    if (mediaaccess::DaisyIsActive()) {
                        g_bookSkipBypass = !g_bookSkipBypass;
                        Speak(g_bookSkipBypass
                              ? Ts("Skip filter off")
                              : Ts("Skip filter on"));
                    }
                    break;
                case IDM_SLEEP_TIMER_OPEN: {
                    int minutes = 0;
                    if (mediaaccess::SleepPromptCustomMinutes(hwnd, minutes)) {
                        mediaaccess::SleepStart(minutes);
                    }
                    break;
                }
                case IDM_SLEEP_TIMER_CANCEL:
                    mediaaccess::SleepCancel();
                    break;
                case IDM_SLEEP_TIMER_SPEAK:
                    mediaaccess::SleepSpeakRemaining();
                    break;
                // Sleep-timer quick presets (IDM_SLEEP_PRESET_BASE + 0..5).
                case IDM_SLEEP_PRESET_BASE + 0: mediaaccess::SleepStart(kSleepPresetMinutes[0]); break;
                case IDM_SLEEP_PRESET_BASE + 1: mediaaccess::SleepStart(kSleepPresetMinutes[1]); break;
                case IDM_SLEEP_PRESET_BASE + 2: mediaaccess::SleepStart(kSleepPresetMinutes[2]); break;
                case IDM_SLEEP_PRESET_BASE + 3: mediaaccess::SleepStart(kSleepPresetMinutes[3]); break;
                case IDM_SLEEP_PRESET_BASE + 4: mediaaccess::SleepStart(kSleepPresetMinutes[4]); break;
                case IDM_SLEEP_PRESET_BASE + 5: mediaaccess::SleepStart(kSleepPresetMinutes[5]); break;
                // v1.63 — audio slot activations (IDM_AUDIO_SLOT_BASE + 0..9)
                case IDM_AUDIO_SLOT_BASE + 0: ActivateAudioSlot(0); break;
                case IDM_AUDIO_SLOT_BASE + 1: ActivateAudioSlot(1); break;
                case IDM_AUDIO_SLOT_BASE + 2: ActivateAudioSlot(2); break;
                case IDM_AUDIO_SLOT_BASE + 3: ActivateAudioSlot(3); break;
                case IDM_AUDIO_SLOT_BASE + 4: ActivateAudioSlot(4); break;
                case IDM_AUDIO_SLOT_BASE + 5: ActivateAudioSlot(5); break;
                case IDM_AUDIO_SLOT_BASE + 6: ActivateAudioSlot(6); break;
                case IDM_AUDIO_SLOT_BASE + 7: ActivateAudioSlot(7); break;
                case IDM_AUDIO_SLOT_BASE + 8: ActivateAudioSlot(8); break;
                case IDM_AUDIO_SLOT_BASE + 9: ActivateAudioSlot(9); break;
                case IDM_BOOK_SEARCH_NEXT:
                    if (mediaaccess::DaisyIsActive()) mediaaccess::FindNextInBook();
                    break;
                case IDM_HELP_MANUAL:
                    OpenHelpManual(hwnd);
                    break;
                case IDM_HELP_CHANGELOG:
                    OpenHelpChangelog(hwnd);
                    break;
                case IDM_HELP_README:
                    OpenHelpReadme(hwnd);
                    break;
                case IDM_HELP_CONTACT:
                    OpenHelpContact(hwnd);
                    break;
                case IDM_HELP_DONATE:
                    OpenHelpDonate(hwnd);
                    break;
                case IDM_HELP_ABOUT:
                    ShowAboutDialog(hwnd);
                    break;
                case IDM_BOOKMARK_ADD:
                    AddBookmarkHere(false, hwnd);
                    break;
                case IDM_BOOKMARK_ADD_NAMED:   // v2.80 (Spring) — Shift+M
                    AddBookmarkHere(true, hwnd);
                    break;
                case IDM_BOOKMARK_LIST:
                    ShowBookmarksDialog();
                    break;
                case IDM_BOOKMARK_PREV:
                    SeekToPrevBookmark();
                    break;
                case IDM_BOOKMARK_NEXT:
                    SeekToNextBookmark();
                    break;
                case IDM_VIEW_SONG_HISTORY:
                    ShowSongHistoryDialog();
                    break;
                case IDM_PLAY_PLAYPAUSE:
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
                    // v2.83 — at the edge, no gesture fade: PrevTrack says
                    // "First," and the song goes on at full volume.
                    if (!PrevIsAtEdge() && GestureFadeBegin(IDM_PLAY_PREV)) break;
                    PrevTrack();
                    break;
                case IDM_PLAY_NEXT:
                    // v2.61 — YouTube autoplay-next intercepts the shared "next"
                    // event when a YouTube result is playing and the option is on;
                    // it returns true once it has advanced (or announced end-of-
                    // results), so we skip the local-playlist NextTrack below.
                    if (YouTubeAutoplayNext()) break;
                    // v2.83 — only a track end (OnTrackEnd, the end of an mpv
                    // file) posts kNextTrackEnd*: paused = don't auto-play
                    // (auto-advance off). Everything else is the user; at the
                    // edge there is no gesture fade (NextTrack says "Last,").
                    {
                        const bool trackEnd = lParam == kNextTrackEndPlay || lParam == kNextTrackEndPaused;
                        if (!trackEnd && !NextIsAtEdge() && GestureFadeBegin(IDM_PLAY_NEXT)) break;
                        NextTrack(lParam != kNextTrackEndPaused, trackEnd ? NextCause::TrackEnd : NextCause::User);
                    }
                    break;
                case IDM_PLAY_SHUFFLE:
                    g_shuffle = !g_shuffle;
                    // v2.83 — on: a new cycle starts with the current track;
                    // off: the order of the list resumes after it.
                    if (g_shuffle) mediaaccess::shuffle::StartFrom(g_playlist, g_currentTrack);
                    else mediaaccess::shuffle::Reset();
                    Speak(g_shuffle ? Ts("Shuffle on") : Ts("Shuffle off"));
                    CheckMenuItem(GetMenu(hwnd), IDM_PLAY_SHUFFLE, g_shuffle ? MF_CHECKED : MF_UNCHECKED);
                    SaveSettings();
                    CrossfadeMaintain();   // the next song is decided anew
                    break;
                case IDM_PLAY_CROSSFADE_TOGGLE:
                    ToggleCrossfade();
                    CheckMenuItem(GetMenu(hwnd), IDM_PLAY_CROSSFADE_TOGGLE,
                                  g_crossfadeEnabled ? MF_CHECKED : MF_UNCHECKED);
                    break;
                case IDM_PLAY_TOGGLE_SEEK_ANNOUNCE:
                    // Toggles g_speechSeekPosition (the v1.65 preference that controls
                    // whether the new timecode is spoken after each left/right seek).
                    // The Options > Speech checkbox re-reads the variable on every
                    // dialog open, so cohesion is preserved without a CheckMenuItem
                    // call. SaveSettings() persists under [Speech] AnnounceSeekPosition.
                    // Requested by user Sèb so he can flip the announcement on/off
                    // from a system-wide hotkey without opening Preferences.
                    g_speechSeekPosition = !g_speechSeekPosition;
                    Speak(g_speechSeekPosition ? Ts("Position announcement on")
                                               : Ts("Position announcement off"));
                    SaveSettings();
                    break;
                case IDM_TOGGLE_SUBTITLE_SPEECH:
                    // v1.81 — Toggle g_speakSubtitles. When ON, every new
                    // sub-text line spoken by libmpv is routed to the screen
                    // reader via WM_SPEAK_SUBTITLE. Requested by user Spring.
                    // v2.73 — during a YouTube video the key toggles the
                    // YouTube "read aloud" box (Options > YouTube); local
                    // media keep "Speak subtitles".
                    if (!GetCurrentYtVideoId().empty()) {
                        g_ytCaptionsSpeak = !g_ytCaptionsSpeak;
                        Speak(g_ytCaptionsSpeak ? Ts("Subtitle speech on")
                                                : Ts("Subtitle speech off"));
                        bool haveCap = !s_ytCaptionVtt.empty() &&
                                       s_ytCaptionVideoId == GetCurrentYtVideoId();
                        if (g_ytCaptionsSpeak && !haveCap) YouTubeRefreshCaptionsForCurrent();
                        RefreshSubtitleEdge();
                        SaveSettings();
                        break;
                    }
                    g_speakSubtitles = !g_speakSubtitles;
                    Speak(g_speakSubtitles ? Ts("Subtitle speech on")
                                           : Ts("Subtitle speech off"));
                    RefreshSubtitleEdge();  // start/stop the Edge reader if that's the method
                    SaveSettings();
                    break;
                case IDM_PLAY_REPEAT_OFF:
                case IDM_PLAY_REPEAT_ONE:
                case IDM_PLAY_REPEAT_ALL: {
                    // v2.45 — direct mode selection from the Repeat radio submenu.
                    g_repeatMode = LOWORD(wParam) - IDM_PLAY_REPEAT_OFF;   // 225/226/227 -> 0/1/2
                    const char* names[] = { "Repeat off", "Repeat track", "Repeat all" };
                    Speak(Ts(names[g_repeatMode]));
                    UpdateRepeatMenuRadio(hwnd);
                    SaveSettings();
                    CrossfadeMaintain();
                    break;
                }
                case IDM_PLAY_REPEAT_TOGGLE:
                    ToggleRepeatMode();
                    CrossfadeMaintain();
                    break;
                case IDM_EFFECT_PRESETS:
                    ShowEffectPresetsMenu(hwnd);
                    break;
                case IDM_PLAY_BEGINNING:
                    SeekToPosition(0);
                    break;
                case IDM_PLAY_NEAR_END: {
                    // Jump to 30 seconds before the end of the track (or
                    // to the very beginning for tracks shorter than 30 s).
                    // Useful for previewing endings, skipping bonus tracks,
                    // or finding where an audiobook chapter wraps up.
                    double len = GetTrackLength();
                    if (len <= 0.0) break;  // length unknown (e.g. live stream)
                    double target = len - 30.0;
                    if (target < 0.0) target = 0.0;
                    SeekToPosition(target);
                    break;
                }
                case IDM_PLAY_JUMPTOTIME:
                    ShowJumpToTimeDialog();
                    break;
                case IDM_PLAY_SEEKBACK:
                    if (mediaaccess::DaisyIsActive()) {
                        mediaaccess::DaisySeekRelative(-GetCurrentSeekAmount());
                        break;
                    }
                    if (g_currentSeekIndex == 12) {
                        // Chapter seeking
                        if (!g_chapters.empty()) {
                            SeekToPrevChapter();
                        }
                    } else if (g_currentSeekIndex == 13) {
                        // v1.83 — Subtitle seek (MPV only). Audio engines hit
                        // this branch silently when the user happens to land on
                        // the subtitle unit during audio playback; that's
                        // intentional, the cycle announcement already told them.
                        if (g_activeEngine == PlaybackEngine::MPV) {
                            MPVSubSeek(-1);
                        }
                    } else if (g_seekAmounts[g_currentSeekIndex].isTrack && g_playlist.size() <= 1) {
                        for (int i = 0; i < g_seekAmountCount; i++) {
                            if (g_seekEnabled[i] && !g_seekAmounts[i].isTrack) {
                                Seek(-g_seekAmounts[i].value);
                                break;
                            }
                        }
                    } else if (g_seekAmounts[g_currentSeekIndex].isTrack) {
                        SeekTracks(-static_cast<int>(g_seekAmounts[g_currentSeekIndex].value));
                    } else {
                        Seek(-GetCurrentSeekAmount());
                    }
                    break;
                case IDM_PLAY_SEEKFWD:
                    if (mediaaccess::DaisyIsActive()) {
                        mediaaccess::DaisySeekRelative(GetCurrentSeekAmount());
                        break;
                    }
                    if (g_currentSeekIndex == 12) {
                        // Chapter seeking
                        if (!g_chapters.empty()) {
                            SeekToNextChapter();
                        }
                    } else if (g_currentSeekIndex == 13) {
                        // v1.83 — Subtitle seek (MPV only). See SEEKBACK above.
                        if (g_activeEngine == PlaybackEngine::MPV) {
                            MPVSubSeek(+1);
                        }
                    } else if (g_seekAmounts[g_currentSeekIndex].isTrack && g_playlist.size() <= 1) {
                        for (int i = 0; i < g_seekAmountCount; i++) {
                            if (g_seekEnabled[i] && !g_seekAmounts[i].isTrack) {
                                Seek(g_seekAmounts[i].value);
                                break;
                            }
                        }
                    } else if (g_seekAmounts[g_currentSeekIndex].isTrack) {
                        SeekTracks(static_cast<int>(g_seekAmounts[g_currentSeekIndex].value));
                    } else {
                        Seek(GetCurrentSeekAmount());
                    }
                    break;
                // v1.79 — Granular seek actions (Spring's request). Each IDM
                // maps to a fixed (unit, direction) pair; back = base..base+12,
                // fwd = base+13..base+25. The handler delegates to
                // PerformGranularSeek which reproduces the legacy
                // SEEKBACK/FWD fallback rules (track→time fallback when
                // playlist is empty, silent no-op when no chapters).
                case IDM_SEEK_BACK_1S:  case IDM_SEEK_BACK_5S:
                case IDM_SEEK_BACK_10S: case IDM_SEEK_BACK_30S:
                case IDM_SEEK_BACK_1M:  case IDM_SEEK_BACK_5M:
                case IDM_SEEK_BACK_10M: case IDM_SEEK_BACK_30M:
                case IDM_SEEK_BACK_1H:
                case IDM_SEEK_BACK_1T:  case IDM_SEEK_BACK_5T:
                case IDM_SEEK_BACK_10T:
                case IDM_SEEK_BACK_CHAPTER:
                case IDM_SEEK_FWD_1S:   case IDM_SEEK_FWD_5S:
                case IDM_SEEK_FWD_10S:  case IDM_SEEK_FWD_30S:
                case IDM_SEEK_FWD_1M:   case IDM_SEEK_FWD_5M:
                case IDM_SEEK_FWD_10M:  case IDM_SEEK_FWD_30M:
                case IDM_SEEK_FWD_1H:
                case IDM_SEEK_FWD_1T:   case IDM_SEEK_FWD_5T:
                case IDM_SEEK_FWD_10T:
                case IDM_SEEK_FWD_CHAPTER: {
                    int rel = LOWORD(wParam) - IDM_SEEK_BACK_1S;
                    bool fwd = rel >= 13;
                    int unitIdx = fwd ? rel - 13 : rel;
                    PerformGranularSeek(unitIdx, fwd ? +1 : -1);
                    break;
                }
                case IDM_SEEK_DECREASE:
                    CycleSeekAmount(-1);
                    break;
                case IDM_SEEK_INCREASE:
                    CycleSeekAmount(1);
                    break;
                case IDM_PLAY_VOLUP:
                    SetVolume(g_volume + g_volumeStep);
                    break;
                case IDM_PLAY_VOLDOWN:
                    SetVolume(g_volume - g_volumeStep);
                    break;
                case IDM_PLAY_VOLUP_10DB: {
                    // Coarse +10% step (volume is a linear 0..1 gain = 0..100%).
                    // Additive, NOT logarithmic: 10 presses span 0% to 100%.
                    // SetVolume clamps to the max (respecting g_allowAmplify) and
                    // announces "Volume X%".
                    SetVolume(g_volume + 0.10f);
                    break;
                }
                case IDM_PLAY_VOLDOWN_10DB: {
                    // Coarse -10% step. SetVolume clamps negatives to 0, so the
                    // last step from 10% lands exactly on 0%.
                    SetVolume(g_volume - 0.10f);
                    break;
                }
                case IDM_PLAY_MUTE:
                    ToggleMute();
                    break;
                case IDM_PLAY_ELAPSED:
                    SpeakElapsed();
                    break;
                case IDM_PLAY_REMAINING:
                    SpeakRemaining();
                    break;
                case IDM_PLAY_TOTAL:
                    SpeakTotal();
                    break;
                case IDM_PLAY_PLAYLIST_TOTAL:  // v2.64 — total duration of the whole list
                    SpeakPlaylistTotalAsync();
                    break;
                case IDM_PLAY_NOWPLAYING:
                    SpeakTagTitle();
                    break;
                // .cue sheet (v2.34) — dedicated cases, outside the granular-seek
                // ID range so the subtraction decode at the seek block never sees
                // them.
                case IDM_CUE_ANNOUNCE_TRACK:
                    AnnounceCurrentCueTrack();
                    break;
                case IDM_SHOW_TRACK_LIST:
                    ShowTrackListDialog();
                    break;
                case IDM_TOGGLE_WINDOW:
                    ToggleWindow(hwnd);
                    break;
                case IDM_SHOW_WINDOW:
                    // v2.38 — show-only: always bring the window to the front
                    // (never hides). ForceForegroundWindow also restores from
                    // iconic and moves focus so NVDA follows.
                    ForceForegroundWindow(hwnd);
                    break;
                case IDM_TRAY_RESTORE:
                    RestoreFromTray(hwnd);
                    break;
                case IDM_TRAY_EXIT:
                    RequestAppExit(hwnd);   // v2.72 — deferred during a yt-dlp update
                    break;
                // Effect controls
                case IDM_EFFECT_PREV:
                    CycleEffect(-1);
                    break;
                case IDM_EFFECT_NEXT:
                    CycleEffect(1);
                    break;
                case IDM_EFFECT_UP:
                    AdjustCurrentEffect(1);
                    break;
                case IDM_EFFECT_DOWN:
                    AdjustCurrentEffect(-1);
                    break;
                case IDM_EFFECT_RESET:
                    ResetCurrentParam();
                    break;
                case IDM_EFFECT_MIN:
                    SetCurrentParamToMin();
                    break;
                case IDM_EFFECT_MAX:
                    SetCurrentParamToMax();
                    break;
                // A-B loop (v2.50, Feature #10). Audio only; live streams and
                // video are guarded with a spoken notice. Markers in source
                // seconds; ArmLoopSync pushes them into the tempo processor.
                case IDM_SET_LOOP_START:
                    if (g_isLiveStream) { SpeakW(T("A-B loop is not available for live streams")); break; }
                    if (g_activeEngine == PlaybackEngine::MPV) { SpeakW(T("A-B loop is not available for video")); break; }
                    g_loopStart = GetCurrentPosition();
                    if (g_loopEnd >= 0 && g_loopEnd <= g_loopStart) g_loopEnd = -1.0;  // stale end
                    ArmLoopSync();
                    SpeakW(std::wstring(T("Loop start at ")) + FormatTimeSpoken(g_loopStart));
                    break;
                case IDM_SET_LOOP_END: {
                    if (g_isLiveStream) { SpeakW(T("A-B loop is not available for live streams")); break; }
                    if (g_activeEngine == PlaybackEngine::MPV) { SpeakW(T("A-B loop is not available for video")); break; }
                    double end = GetCurrentPosition();
                    double maxEnd = GetTrackLength() - 0.05;
                    if (maxEnd > 0 && end > maxEnd) end = maxEnd;  // keep clear of BASS_SYNC_END
                    if (g_loopStart < 0 || end <= g_loopStart) { SpeakW(T("Loop end must be after loop start")); break; }
                    if (end - g_loopStart < 0.25) { SpeakW(T("Loop too short")); break; }
                    g_loopEnd = end;
                    g_loopEnabled = true;
                    ArmLoopSync();
                    SpeakW(std::wstring(T("Loop end at ")) + FormatTimeSpoken(g_loopEnd));
                    break;
                }
                case IDM_TOGGLE_LOOP:
                    if (g_isLiveStream) { SpeakW(T("A-B loop is not available for live streams")); break; }
                    if (g_activeEngine == PlaybackEngine::MPV) { SpeakW(T("A-B loop is not available for video")); break; }
                    if (g_loopStart < 0 || g_loopEnd < 0) { SpeakW(T("Loop cleared")); break; }  // nothing set
                    g_loopEnabled = !g_loopEnabled;
                    ArmLoopSync();
                    SpeakW(T(g_loopEnabled ? "Loop on" : "Loop off"));
                    break;
                case IDM_CLEAR_LOOP:
                    g_loopStart = g_loopEnd = -1.0;
                    g_loopEnabled = false;
                    ArmLoopSync();
                    SpeakW(T("Loop cleared"));
                    break;
                case IDM_GOTO_LOOP_START:
                    if (g_loopStart < 0) { SpeakW(T("No loop")); break; }
                    SeekToPosition(g_loopStart);
                    break;
                case IDM_GOTO_LOOP_END:
                    if (g_loopEnd < 0) { SpeakW(T("No loop")); break; }
                    SeekToPosition(g_loopEnd);
                    break;
                // Effect toggles
                case IDM_TOGGLE_VOLUME:
                    ToggleStreamEffect(0);
                    break;
                case IDM_TOGGLE_PITCH:
                    ToggleStreamEffect(1);
                    break;
                case IDM_TOGGLE_TEMPO:
                    ToggleStreamEffect(2);
                    break;
                case IDM_TOGGLE_RATE:
                    ToggleStreamEffect(3);
                    break;
                case IDM_TOGGLE_REVERB:
                    ToggleDSPEffect(DSPEffectType::Reverb);
                    break;
                case IDM_TOGGLE_ECHO:
                    ToggleDSPEffect(DSPEffectType::Echo);
                    break;
                case IDM_TOGGLE_EQ:
                    ToggleDSPEffect(DSPEffectType::EQ);
                    break;
                case IDM_TOGGLE_COMPRESSOR:
                    ToggleDSPEffect(DSPEffectType::Compressor);
                    break;
                case IDM_TOGGLE_STEREOWIDTH:
                    ToggleDSPEffect(DSPEffectType::StereoWidth);
                    break;
                case IDM_TOGGLE_CENTERCANCEL:
                    ToggleDSPEffect(DSPEffectType::CenterCancel);
                    break;
                case IDM_TOGGLE_CONVOLUTION:
                    ToggleDSPEffect(DSPEffectType::Convolution);
                    break;
                case IDM_TOGGLE_SPATIAL:
                    ToggleDSPEffect(DSPEffectType::SpatialAudio);
                    break;
                // Speak seek amount
                case IDM_SPEAK_SEEK:
                    SpeakSeekAmount();
                    break;
                // Tag reading (1-0 keys)
                case IDM_READ_TAG_TITLE:
                    SpeakTagTitle();
                    break;
                case IDM_READ_TAG_ARTIST:
                    SpeakTagArtist();
                    break;
                case IDM_READ_TAG_ALBUM:
                    SpeakTagAlbum();
                    break;
                case IDM_READ_TAG_YEAR:
                    SpeakTagYear();
                    break;
                case IDM_READ_TAG_TRACK:
                    SpeakTagTrack();
                    break;
                case IDM_READ_TAG_GENRE:
                    SpeakTagGenre();
                    break;
                case IDM_READ_TAG_COMMENT:
                    SpeakTagComment();
                    break;
                case IDM_READ_TAG_BITRATE:
                    SpeakTagBitrate();
                    break;
                case IDM_READ_TAG_DURATION:
                    SpeakTagDuration();
                    break;
                case IDM_READ_TAG_FILENAME:
                    SpeakTagFilename();
                    break;
                // View tags in dialog (Shift+1-0)
                case IDM_VIEW_TAG_TITLE:
                    ShowTagDialog(L"Title", GetTagTitle());
                    break;
                case IDM_VIEW_TAG_ARTIST:
                    ShowTagDialog(L"Artist", GetTagArtist());
                    break;
                case IDM_VIEW_TAG_ALBUM:
                    ShowTagDialog(L"Album", GetTagAlbum());
                    break;
                case IDM_VIEW_TAG_YEAR:
                    ShowTagDialog(L"Year", GetTagYear());
                    break;
                case IDM_VIEW_TAG_TRACK:
                    ShowTagDialog(L"Track", GetTagTrack());
                    break;
                case IDM_VIEW_TAG_GENRE:
                    ShowTagDialog(L"Genre", GetTagGenre());
                    break;
                case IDM_VIEW_TAG_COMMENT:
                    ShowTagDialog(L"Comment", GetTagComment());
                    break;
                case IDM_VIEW_TAG_BITRATE:
                    ShowTagDialog(L"Bitrate", GetTagBitrate());
                    break;
                case IDM_VIEW_TAG_DURATION:
                    ShowTagDialog(L"Duration", GetTagDuration());
                    break;
                case IDM_VIEW_TAG_FILENAME:
                    ShowTagDialog(L"Filename", GetTagFilename());
                    break;
                case IDM_RECORD_TOGGLE:
                    ToggleRecording();
                    break;
                case IDM_RECORD_PAUSE_TOGGLE:
                    ToggleRecordingPause();
                    break;
                case IDM_SHOW_AUDIO_DEVICES:
                    ShowAudioDeviceMenu(hwnd);
                    break;
                // v1.94 — cycle the recording source (MediaAccess output /
                // Windows system audio). Refuse while ANY recording is active so
                // we never swap engines mid-capture.
                case IDM_CYCLE_RECORD_SOURCE:
                    if (g_isRecording || mediaaccess::IsSystemCapturing()) {
                        Speak(Ts("Cannot change recording source while recording"));
                    } else {
                        g_recordSource = (g_recordSource == 0) ? 1 : 0;
                        SaveSettings();
                        Speak(g_recordSource == 1
                                  ? Ts("Recording source: Windows system")
                                  : Ts("Recording source: MediaAccess output"));
                    }
                    break;
                // ===== Video commands =====
                case IDM_VIDEO_FULLSCREEN:
                    if (g_isVideoPlaying) MPVToggleFullscreen(hwnd);
                    break;
                case IDM_VIDEO_SUB_CYCLE:
                    if (g_activeEngine == PlaybackEngine::MPV) MPVCycleSubtitles();
                    RefreshSubtitleEdge();  // follow the newly-active track
                    break;
                case IDM_VIDEO_SUB_LOAD:
                    OpenSubtitleFile(hwnd);
                    RefreshSubtitleEdge();
                    break;
                case IDM_VIDEO_SUB_OFF:
                    if (g_activeEngine == PlaybackEngine::MPV) MPVSetSubtitleTrack(0);
                    RefreshSubtitleEdge();
                    break;
                case IDM_VIDEO_AUDIO_CYCLE:
                    if (g_activeEngine == PlaybackEngine::MPV) MPVCycleAudioTracks();
                    break;
                case IDM_VIDEO_ASPECT:
                    if (g_activeEngine == PlaybackEngine::MPV) MPVCycleAspectRatio();
                    break;
                case IDM_VIDEO_SCREENSHOT:
                    if (g_activeEngine == PlaybackEngine::MPV) MPVTakeScreenshot();
                    break;
                default:
                    // Dynamic-range command IDs (audio devices, recent files,
                    // effect presets). Helper returns true if handled.
                    DispatchDynamicRangeCommand(LOWORD(wParam));
                    break;
            }
            return 0;

        case WM_CLOSE:
            // v2.72 — Alt+F4, /quit: one exit path, deferred during a yt-dlp update.
            RequestAppExit(hwnd);
            return 0;

        case WM_POWERBROADCAST:
            // v2.72 — back from sleep: check yt-dlp again.
            if (wParam == PBT_APMRESUMEAUTOMATIC) YtdlpMaybeRecheck(true);
            return TRUE;

        case WM_QUERYENDSESSION:
            return TRUE;   // v2.72 — never block a Windows shutdown

        case WM_ENDSESSION:
            // v2.72 — Windows is ending the session: stop a running yt-dlp
            // update (the file swap itself is never cut; startup repairs the rest).
            if (wParam) YtdlpAbortAndWait(2000);
            return 0;

        case WM_DESTROY:
            // v1.63 — mark shutdown so WM_COPYDATA dwData=4 (CLI deliveries)
            // arriving after this point are dropped before they touch BASS.
            g_isShuttingDown = true;
            mediaaccess::SubShutdownExtraction();  // v2.44 — kill any orphan ffmpeg extraction
            mediaaccess::SubStop();  // stop subtitle prefetch worker + clip before BASS teardown
            mediaaccess::BookEdgeShutdown();  // v2.48 — stop book Edge worker + clip before BASS teardown
            // -----------------------------------------------------------
            // Kill audio IMMEDIATELY before doing anything else.
            // Otherwise the BASS device keeps producing sound for the
            // multi-second duration of the save/cleanup chain below
            // (settings flush, YouTube temp wipe, FreeMPV's 3-second
            // thread-join wait, etc.) — the user hears playback continue
            // after the window has already disappeared.
            //
            // BASS_Pause() suspends the output device synchronously; the
            // individual streams get freed properly later inside
            // FreeBass(). This pair guarantees silence on the first line
            // of shutdown no matter how slow the rest of the chain is.
            // -----------------------------------------------------------
            mediaaccess::DaisyClose();  // Save book position + free book stream first
            mediaaccess::BookTextWindowDestroy();
            mediaaccess::TtsShutdown();
            if (g_fxStream) BASS_ChannelStop(g_fxStream);
            if (g_stream)   BASS_ChannelStop(g_stream);
            BASS_Pause();
            KillTimer(hwnd, IDT_UPDATE_TITLE);
            KillTimer(hwnd, IDT_SCHEDULER);
            KillTimer(hwnd, IDT_SCHED_DURATION);
            KillTimer(hwnd, IDT_DEVICE_REROUTE);  // v2.32 — cancel pending reroute
            KillTimer(hwnd, IDT_YTDLP_RECHECK);   // v2.72
            KillTimer(hwnd, IDT_YTDLP_EXIT_CAP);  // v2.72
            KillTimer(hwnd, IDT_SUBTITLE_FADE);   // cancel any subtitle duck fade
            KillTimer(hwnd, IDT_SONG_END);        // crossfade phase 1
            KillTimer(hwnd, IDT_GESTURE_FADE);    // crossfade phase 6
            KillTimer(hwnd, IDT_XF_SOFTFREE);
            // v2.32 — stop the device watcher BEFORE FreeBass so no late
            // PostMessage can hit a dead window / torn-down BASS state.
            StopAudioDeviceWatch();
            mediaaccess::SleepShutdown();
            RemoveTrayIcon();
            UnregisterGlobalHotkeys();
            StopRecording();  // Stop recording on exit
            if (g_fxStream && g_currentTrack >= 0 && g_currentTrack < static_cast<int>(g_playlist.size())) {
                SaveFilePosition(g_playlist[g_currentTrack]);
            }
            SavePlaybackState();
            SaveSettings();
            YouTubeCleanup();  // Clean up temp files
            CloseDatabase();
            FreeMPV();  // Free video engine before BASS
            YtdlpAbortAndWait(1500);  // v2.72 — worker must not log after FreeLogger
            FreeLogger();
            FreeBass();
            // After BASS is released, any cache file that was open as the
            // playing stream is now closed and safe to delete.
            if (g_clearYtCacheOnExit) ClearYouTubeCache();
            FreeSpeech();
            PostQuitMessage(0);
            return 0;
    }

    // v1.63 — drain the CLI command queue accumulated when this is the
    // first instance and the launcher saw control switches on argv.
    if (msg == WM_APP_CLI) {
        DrainPendingCliCommands(hwnd);
        return 0;
    }

    // v2.32 — audio output device changed (posted from the Core Audio watcher
    // on a COM worker thread). Coalesce the burst of notifications into a single
    // reroute via a short one-shot timer.
    if (msg == WM_AUDIO_DEVICE_CHANGED) {
        SetTimer(hwnd, IDT_DEVICE_REROUTE, 600, nullptr);
        return 0;
    }

    // v2.72 — a yt-dlp update run ended. Refresh mpv's ytdl_path when the
    // path changed, and finish a deferred exit.
    if (msg == WM_YTDLP_UPDATE_DONE) {
        if (wParam) MPVRefreshYtdlPath();
        if (g_exitDeferred) {
            KillTimer(hwnd, IDT_YTDLP_EXIT_CAP);
            Log("YTDLP", std::string("deferred exit: update ended, closing"));
            if (YtdlpWaitShown()) {   // never destroy under a wait loop
                g_exitDeferred = false;
                YtdlpEndWaitForExit();
            } else {
                DestroyWindow(hwnd);
            }
        }
        return 0;
    }

    // Download completion from DownloadManager (posted to main window)
    if (msg == WM_DOWNLOAD_COMPLETE) {
        int id = static_cast<int>(wParam);
        bool success = (lParam != 0);
        DownloadManager::Instance().ProcessCompletion(id, success);
        return 0;
    }

    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// Entry point
// v2.33 — force a window to the foreground, defeating Windows' foreground
// lock. Needed when the installer relaunches us after an in-app update: the
// new process starts outside any user-input context, so a plain
// SetForegroundWindow silently fails and the window comes up without focus —
// which leaves screen-reader (NVDA) users with nothing to read. Attaching to
// the current foreground thread's input queue lets us legitimately steal focus.
static void ForceForegroundWindow(HWND hwnd) {
    HWND fg = GetForegroundWindow();
    DWORD fgThread = fg ? GetWindowThreadProcessId(fg, nullptr) : 0;
    DWORD thisThread = GetCurrentThreadId();
    DWORD lockTimeout = 0;

    if (fgThread && fgThread != thisThread) {
        AttachThreadInput(fgThread, thisThread, TRUE);
    }
    // Temporarily zero the foreground-lock timeout so SetForegroundWindow is
    // honoured, then restore it.
    SystemParametersInfoW(SPI_GETFOREGROUNDLOCKTIMEOUT, 0, &lockTimeout, 0);
    SystemParametersInfoW(SPI_SETFOREGROUNDLOCKTIMEOUT, 0, (PVOID)0, SPIF_SENDCHANGE);

    if (IsIconic(hwnd)) ShowWindow(hwnd, SW_RESTORE);
    ShowWindow(hwnd, SW_SHOW);
    // v2.77 — an open modal takes the foreground, not the disabled main
    // window (see ActiveWindowFor); the dialog restores its own focus.
    HWND target = ActiveWindowFor(hwnd);
    BringWindowToTop(target);
    SetForegroundWindow(target);
    if (target == hwnd) SetFocus(hwnd);

    SystemParametersInfoW(SPI_SETFOREGROUNDLOCKTIMEOUT, 0,
                          (PVOID)(UINT_PTR)lockTimeout, SPIF_SENDCHANGE);
    if (fgThread && fgThread != thisThread) {
        AttachThreadInput(fgThread, thisThread, FALSE);
    }
}

// v2.33 — was this instance relaunched by the installer right after an in-app
// update? The installer's [Run] entry passes /fromupdate. It is deliberately
// NOT a registered CLI switch (IsKnownCliSwitch), so wWinMain's argv scan
// ignores it for single-instance/file routing; we only use it to grab focus.
static bool LaunchedFromUpdate() {
    const wchar_t* cmd = GetCommandLineW();
    if (!cmd) return false;
    std::wstring lower(cmd);
    for (wchar_t& c : lower) {
        if (c >= L'A' && c <= L'Z') c = (wchar_t)(c + 32);  // ASCII lower, dependency-free
    }
    return lower.find(L"/fromupdate") != std::wstring::npos ||
           lower.find(L"-fromupdate") != std::wstring::npos;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
    // Restrict DLL search order to system32 + app dir + user-added dirs (prevents DLL hijacking
    // while still allowing SetDllDirectoryW below to add the lib subfolder)
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32 | LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_USER_DIRS);

    InitLogger();

    // Set DLL search path to lib subfolder (must be before any DLL loads)
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    if (lastSlash) {
        *(lastSlash + 1) = L'\0';
        wcscat_s(exePath, MAX_PATH, L"lib");
        SetDllDirectoryW(exePath);
    }

    // Resolve the real config path (AppData in installed mode, exe-dir in
    // portable mode). Without this, the multi-instance flag read below
    // would always come from <exe-dir>\MediaAccess.ini even when Options
    // saved it to %APPDATA%\MediaAccess\MediaAccess.ini — i.e. the
    // checkbox would never appear to take effect after install.
    InitConfigPath();

    // Check if multiple instances are allowed
    bool allowMultiple = GetPrivateProfileIntW(L"Playback", L"AllowMultipleInstances", 0, g_configPath.c_str()) != 0;

    // Walk argv once: classify each token as file vs CLI switch (v1.63) vs ignored.
    // A token is a switch iff it starts with "/" AND IsKnownCliSwitch returns true
    // AND it doesn't also resolve to a real file (paranoid edge case).
    bool hasFileArgs = false;
    std::vector<CliCommand> cliCmds;
    int argc;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (argv) {
        for (int i = 1; i < argc; i++) {
            bool isFile = (GetFileAttributesW(argv[i]) != INVALID_FILE_ATTRIBUTES);
            if (isFile) { hasFileArgs = true; continue; }
            if (IsKnownCliSwitch(argv[i])) {
                CliCommand cmd;
                if (ParseCliSwitch(argv[i], cmd)) {
                    cliCmds.push_back(std::move(cmd));
                }
            }
            // Otherwise silently ignored — bogus arg or path that doesn't exist.
        }
    }
    bool hasCliSwitches = !cliCmds.empty();

    // Single instance logic:
    // - If multiple instances NOT allowed: always use single instance
    // - If multiple instances allowed AND has file/cli args: send to existing instance
    // - If multiple instances allowed AND no args: start new instance
    bool useSingleInstance = !allowMultiple || hasFileArgs || hasCliSwitches;

    HANDLE hMutex = CreateMutexW(nullptr, TRUE, MUTEX_NAME);
    if (GetLastError() == ERROR_ALREADY_EXISTS && useSingleInstance) {
        // v1.92 — poll FindWindowW for up to 3 seconds before giving up.
        // When Explorer launches several MediaAccess.exe instances in
        // parallel (multi-file selection with mixed extensions hits this
        // every time), the first process to call CreateMutex wins, but
        // CreateWindowExW hasn't run yet (BASS init, settings, keymaps
        // take 200-500 ms). Latecomers that called FindWindowW too early
        // got nullptr, fell through, and became autonomous second
        // instances — split the user's selection across two windows.
        HWND existingWnd = nullptr;
        for (int waited = 0; waited < 3000; waited += 50) {
            existingWnd = FindWindowW(WINDOW_CLASS, nullptr);
            if (existingWnd) break;
            Sleep(50);
        }
        if (existingWnd) {
            if (argv && hasFileArgs) {
                bool firstFile = true;
                for (int i = 1; i < argc; i++) {
                    if (GetFileAttributesW(argv[i]) != INVALID_FILE_ATTRIBUTES) {
                        COPYDATASTRUCT cds;
                        cds.dwData = firstFile ? 1 : 2;
                        cds.cbData = static_cast<DWORD>((wcslen(argv[i]) + 1) * sizeof(wchar_t));
                        cds.lpData = argv[i];
                        SendMessageW(existingWnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds));
                        firstFile = false;
                    }
                }
            } else if (!hasCliSwitches) {
                // No file args AND no CLI switches: user launched MediaAccess
                // again (desktop icon, Start menu, Win+R, etc.) while it's
                // already running — possibly hidden in the system tray. Ask
                // the existing instance to restore and come to the foreground.
                COPYDATASTRUCT cds;
                cds.dwData = 3;       // "activate" sentinel
                cds.cbData = 0;
                cds.lpData = nullptr;
                SendMessageW(existingWnd, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&cds));
                // Also try to allow SetForegroundWindow on the other process
                DWORD existingPid = 0;
                GetWindowThreadProcessId(existingWnd, &existingPid);
                if (existingPid) AllowSetForegroundWindow(existingPid);
            }

            // v1.63 — relay CLI switches via WM_COPYDATA dwData=4. Use
            // SendMessageTimeoutW with SMTO_ABORTIFHUNG so a modal dialog in
            // the existing instance doesn't freeze every CLI invocation.
            // Also allow the existing instance to take foreground when /show
            // is among the switches.
            if (hasCliSwitches) {
                DWORD existingPid = 0;
                GetWindowThreadProcessId(existingWnd, &existingPid);
                if (existingPid) AllowSetForegroundWindow(existingPid);
                for (const auto& cmd : cliCmds) {
                    std::wstring payload;
                    EncodeCliPayload(cmd, payload);
                    if (payload.empty()) continue;
                    COPYDATASTRUCT cds;
                    cds.dwData = 4;
                    cds.cbData = static_cast<DWORD>(payload.size() * sizeof(wchar_t));
                    cds.lpData = const_cast<wchar_t*>(payload.c_str());
                    DWORD_PTR result = 0;
                    SendMessageTimeoutW(existingWnd, WM_COPYDATA, 0,
                                        reinterpret_cast<LPARAM>(&cds),
                                        SMTO_ABORTIFHUNG, 5000, &result);
                }
            }
            if (argv) LocalFree(argv);
            CloseHandle(hMutex);
            return 0;
        }
    }
    if (argv) LocalFree(argv);

    // v1.63 — no other instance, but CLI commands are present. Stash them
    // for DrainPendingCliCommands which fires after WM_CREATE finishes
    // initial setup. Special case: if the ONLY commands are quit/hide,
    // there's nothing to act on yet — exit 0 silently rather than spawn
    // an instance that immediately dies.
    if (hasCliSwitches && !hasFileArgs) {
        bool anyMeaningful = false;
        for (const auto& c : cliCmds) {
            if (c.verb != CliVerb::Quit && c.verb != CliVerb::Hide) {
                anyMeaningful = true; break;
            }
        }
        if (!anyMeaningful) {
            CloseHandle(hMutex);
            return 0;
        }
    }
    if (hasCliSwitches) {
        g_pendingCliCommands = std::move(cliCmds);
    }

    // Register translations before LoadSettings: LoadSettings reads the saved
    // language and immediately calls SetLanguage() so any UI built afterwards
    // uses the correct language.
    InitTranslations();
    YtdlpInit();   // v2.72 — records the UI thread; LoadSettings prepares yt-dlp
    LoadSettings();
    // Initialize COM for SAPI (TTS) and any other COM-using helpers. Tolerate
    // RPC_E_CHANGED_MODE if some other component already initialized it with
    // a different threading model.
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    mediaaccess::TtsInit();
    // Load the active keymap (and ship USA/FR-CA/FR-FR defaults if missing).
    // Must happen AFTER LoadSettings (which reads the language preference) so
    // the keymap dispatcher sees the right active keymap from the very first
    // WM_KEYDOWN, and the bilingual action names display in the right tongue.
    mediaaccess::LoadActiveKeyMapAtStartup();
    if (g_registerFileTypes) {
        RegisterAllFileTypes();
    }
    LoadHotkeys();  // Legacy [Hotkeys] INI. Migrated to the keymap below.
    // One-shot migration: pre-v1.41 global hotkeys are injected into the
    // active keymap's Global category, the [Hotkeys] section is erased,
    // and the keymap file is rewritten. Subsequent launches find g_hotkeys
    // empty after LoadHotkeys() and this is a no-op.
    mediaaccess::MigrateLegacyHotkeysIfPresent();
    mediaaccess::SyncGlobalHotkeysFromKeymap();
    YouTubeCleanup();  // Clean up any leftover temp files from previous sessions
    // Enforce user-configured cache size cap (0 = unlimited, no-op).
    // Runs at startup so the user notices the cache shrinking when they
    // launch, not at unpredictable mid-session moments.
    if (g_ytCacheLimitMB > 0) EnforceYouTubeCacheLimit(g_ytCacheLimitMB);
    ParseCommandLine();

    WNDCLASSEXW wc = {0};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APPICON));
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszMenuName = MAKEINTRESOURCEW(IDM_MAIN_MENU);
    wc.lpszClassName = WINDOW_CLASS;
    wc.hIconSm = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APPICON));

    if (!RegisterClassExW(&wc)) {
        MessageBoxW(nullptr, T("Failed to register window class."), APP_NAME, MB_ICONERROR);
        return 1;
    }

    HACCEL hAccel = LoadAcceleratorsW(hInstance, MAKEINTRESOURCEW(IDA_ACCEL));

    HWND hwnd = CreateWindowExW(
        0,
        WINDOW_CLASS,
        APP_NAME,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        DEFAULT_WINDOW_WIDTH, DEFAULT_WINDOW_HEIGHT,
        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!hwnd) {
        MessageBoxW(nullptr, T("Failed to create window."), APP_NAME, MB_ICONERROR);
        return 1;
    }

    // Localize the main menu now that it has been attached to the window
    LocalizeMenu(GetMenu(hwnd));
    // Rewrite each menu item's accelerator hint to match the active keymap.
    // Must come after LocalizeMenu (which may rewrite the text portion).
    mediaaccess::RefreshMenuAcceleratorHints();
    DrawMenuBar(hwnd);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // v2.33 — if the installer relaunched us after an in-app update, force the
    // window to the foreground so the screen reader announces it (the relaunch
    // happens outside a user-input context and would otherwise come up unfocused).
    if (LaunchedFromUpdate()) {
        ForceForegroundWindow(hwnd);
    }

    if (g_playlist.empty()) {
        LoadPlaybackState();
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        // Handle modeless YouTube dialog. Only when it is actually VISIBLE:
        // closing the window now just hides it (keeping the search alive), and a
        // hidden dialog must never intercept the main window's keys.
        HWND ytDlg = GetYouTubeDialog();
        if (ytDlg && IsWindowVisible(ytDlg) && IsDialogMessageW(ytDlg, &msg)) {
            continue;  // Message was handled by the dialog
        }
        // v2.78 — same routing for the modeless "Extract audio CD" window.
        HWND cdDlg = GetCdRipDialog();
        if (cdDlg && IsWindowVisible(cdDlg) &&
            (CdRipTryShortcut(msg) || IsDialogMessageW(cdDlg, &msg))) {
            continue;
        }

        // Only process accelerators if YouTube dialog doesn't have focus
        bool ytHasFocus = ytDlg && (GetForegroundWindow() == ytDlg || IsChild(ytDlg, GetFocus()));

        // Skip accelerators when keyboard help is on, so the WM_KEYDOWN
        // describe-the-key path receives Space, arrows, and every other
        // accelerator-bound key. The key bound to "Keyboard help" still
        // needs to pass through so the user can toggle the mode back off;
        // we let it reach the accelerator translator. This follows the
        // user's remapped binding, not a hardcoded F12 (issue #11).
        bool kbHelpBlock = g_keyboardHelpMode &&
                           msg.hwnd == hwnd &&
                           (msg.message == WM_KEYDOWN || msg.message == WM_SYSKEYDOWN) &&
                           !IsKeyboardHelpToggleKey(msg.wParam);

        if (ytHasFocus || kbHelpBlock || !TranslateAcceleratorW(hwnd, hAccel, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }

    return static_cast<int>(msg.wParam);
}
