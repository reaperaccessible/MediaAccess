/*
 * video_engine.cpp -- libmpv integration for MediaAccess
 *
 * All mpv functions are loaded at runtime via LoadLibrary / GetProcAddress
 * so the build does not link against mpv at compile time.  If mpv-1.dll (or
 * mpv-2.dll) is not present the video engine simply reports "unavailable" and
 * all entry points become safe no-ops.
 */

#include "mediaaccess/video_engine.h"
#include "mediaaccess/accessibility.h"
#include "mediaaccess/globals.h"
#include "mediaaccess/utils.h"
#include "mediaaccess/translations.h"
#include "mediaaccess/logger.h"
#include "mediaaccess/ytdlp_updater.h"  // v2.72 — GetYtdlpPath
#include "mediaaccess/wasapi_loopback.h" // v2.82 — endpoint-id comparison
#include "mediaaccess/player.h"          // v2.83 — kNextTrackEndPlay
#include "mpv/client.h"
#include "resource.h"

#include <windows.h>
#include <string>
#include <vector>
#include <atomic>
#include <cstdio>
#include <cstring>

/* ================================================================
 *  Runtime linking
 * ================================================================ */
static HMODULE g_mpvDll = nullptr;

static pfn_mpv_create              fn_mpv_create              = nullptr;
static pfn_mpv_initialize          fn_mpv_initialize          = nullptr;
static pfn_mpv_destroy             fn_mpv_destroy             = nullptr;
static pfn_mpv_terminate_destroy   fn_mpv_terminate_destroy   = nullptr;
static pfn_mpv_set_option          fn_mpv_set_option          = nullptr;
static pfn_mpv_set_option_string   fn_mpv_set_option_string   = nullptr;
static pfn_mpv_command             fn_mpv_command             = nullptr;
static pfn_mpv_command_async       fn_mpv_command_async       = nullptr;
static pfn_mpv_command_string      fn_mpv_command_string      = nullptr;
static pfn_mpv_set_property        fn_mpv_set_property        = nullptr;
static pfn_mpv_set_property_string fn_mpv_set_property_string = nullptr;
static pfn_mpv_get_property        fn_mpv_get_property        = nullptr;
static pfn_mpv_get_property_string fn_mpv_get_property_string = nullptr;
static pfn_mpv_observe_property    fn_mpv_observe_property    = nullptr;
static pfn_mpv_wait_event          fn_mpv_wait_event          = nullptr;
static pfn_mpv_request_log_messages fn_mpv_request_log_messages = nullptr;
static pfn_mpv_free                fn_mpv_free                = nullptr;
static pfn_mpv_free_node_contents  fn_mpv_free_node_contents  = nullptr;
static pfn_mpv_error_string        fn_mpv_error_string        = nullptr;

// Diagnostic: populated by LoadMPVLibrary on failure. Surfaced verbatim
// in the user-visible "please reinstall" dialog so we can diagnose without
// asking the user for log files.
std::wstring g_lastMpvLoadError;

static std::wstring FormatWin32Error(DWORD err)
{
    wchar_t* buf = nullptr;
    DWORD len = FormatMessageW(
        FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
        FORMAT_MESSAGE_IGNORE_INSERTS,
        nullptr, err, MAKELANGID(LANG_NEUTRAL, SUBLANG_DEFAULT),
        (LPWSTR)&buf, 0, nullptr);
    std::wstring out;
    if (len && buf) {
        out.assign(buf, len);
        while (!out.empty() && (out.back() == L'\r' || out.back() == L'\n' ||
                                out.back() == L' '  || out.back() == L'.'))
            out.pop_back();
    }
    if (buf) LocalFree(buf);
    wchar_t numbuf[32];
    swprintf(numbuf, 32, L" (0x%08lX)", err);
    out += numbuf;
    return out;
}

#define LOAD_FN(handle, name)                                                  \
    do {                                                                       \
        fn_##name = (pfn_##name)GetProcAddress(handle, #name);                 \
        if (!fn_##name) {                                                      \
            DWORD err = GetLastError();                                        \
            g_lastMpvLoadError = L"GetProcAddress(\"" L#name L"\") failed: " + \
                                 FormatWin32Error(err);                        \
            LogF("MPV", "GetProcAddress(\"%s\") failed: 0x%08lX", #name, err); \
            FreeLibrary(g_mpvDll);                                             \
            g_mpvDll = nullptr;                                                \
            return false;                                                      \
        }                                                                      \
    } while (0)

static bool LoadMPVLibrary()
{
    if (g_mpvDll) return true;

    g_lastMpvLoadError.clear();
    std::wstring lastAttemptError;

    // libmpv-2.dll is shipped in {exeDir}\lib\. We MUST load it by absolute
    // path: the bare-name LoadLibraryW("libmpv-2.dll") path used to fail
    // because SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_USER_DIRS) makes
    // Windows ignore the directory set via SetDllDirectoryW — only
    // AddDllDirectory-registered ones count under that flag. Loading by
    // full path sidesteps the search order entirely.
    //
    // Buffers are sized generously (32k) instead of MAX_PATH (260) because
    // install paths can exceed 260 on Win10+ with long-path support, and
    // silent swprintf truncation would otherwise produce an invalid path
    // that LoadLibraryExW rejects with a misleading error.
    auto tryLoadFromLibDir = [&](const wchar_t* name) -> HMODULE {
        wchar_t exePath[32768];
        DWORD got = GetModuleFileNameW(nullptr, exePath, 32768);
        if (got == 0 || got >= 32768) return nullptr;
        wchar_t* slash = wcsrchr(exePath, L'\\');
        if (!slash) return nullptr;
        *(slash + 1) = L'\0';
        wchar_t full[32768];
        int n = swprintf(full, 32768, L"%slib\\%s", exePath, name);
        if (n < 0 || n >= 32768) return nullptr;

        LogF("MPV", "Trying LoadLibraryExW: %ls", full);
        // Also check existence so we can report "missing" vs "won't load"
        DWORD attrs = GetFileAttributesW(full);
        if (attrs == INVALID_FILE_ATTRIBUTES) {
            LogF("MPV", "  -> file not present at this path");
            lastAttemptError = std::wstring(L"File not found: ") + full;
            return nullptr;
        }
        HMODULE h = LoadLibraryExW(full, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
        if (!h) {
            DWORD err = GetLastError();
            lastAttemptError = L"LoadLibraryExW(\"" + std::wstring(full) +
                               L"\") failed: " + FormatWin32Error(err);
            LogF("MPV", "  -> failed: 0x%08lX", err);
        } else {
            LogF("MPV", "  -> loaded OK");
        }
        return h;
    };

    auto tryLoadBare = [&](const wchar_t* name) -> HMODULE {
        LogF("MPV", "Trying LoadLibraryW (bare): %ls", name);
        HMODULE h = LoadLibraryW(name);
        if (!h) {
            DWORD err = GetLastError();
            lastAttemptError = L"LoadLibraryW(\"" + std::wstring(name) +
                               L"\") failed: " + FormatWin32Error(err);
            LogF("MPV", "  -> failed: 0x%08lX", err);
        } else {
            LogF("MPV", "  -> loaded OK");
        }
        return h;
    };

    // Bundled location first (current and legacy DLL names)
    g_mpvDll = tryLoadFromLibDir(L"libmpv-2.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadFromLibDir(L"mpv-2.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadFromLibDir(L"mpv-1.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadFromLibDir(L"libmpv.dll");

    // Fallback: let Windows search (in case a user dropped the DLL elsewhere)
    if (!g_mpvDll) g_mpvDll = tryLoadBare(L"libmpv-2.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadBare(L"mpv-2.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadBare(L"mpv-1.dll");
    if (!g_mpvDll) g_mpvDll = tryLoadBare(L"libmpv.dll");

    if (!g_mpvDll) {
        g_lastMpvLoadError = lastAttemptError.empty()
            ? std::wstring(L"libmpv-2.dll not found")
            : lastAttemptError;
        Log("MPV", std::wstring(L"All load attempts failed. Last error: ") +
                   g_lastMpvLoadError);
        return false;
    }

    LogF("MPV", "DLL loaded, resolving exports...");

    LOAD_FN(g_mpvDll, mpv_create);
    LOAD_FN(g_mpvDll, mpv_initialize);
    LOAD_FN(g_mpvDll, mpv_destroy);
    LOAD_FN(g_mpvDll, mpv_terminate_destroy);
    LOAD_FN(g_mpvDll, mpv_set_option);
    LOAD_FN(g_mpvDll, mpv_set_option_string);
    LOAD_FN(g_mpvDll, mpv_command);
    LOAD_FN(g_mpvDll, mpv_command_async);
    LOAD_FN(g_mpvDll, mpv_command_string);
    LOAD_FN(g_mpvDll, mpv_set_property);
    LOAD_FN(g_mpvDll, mpv_set_property_string);
    LOAD_FN(g_mpvDll, mpv_get_property);
    LOAD_FN(g_mpvDll, mpv_get_property_string);
    LOAD_FN(g_mpvDll, mpv_observe_property);
    LOAD_FN(g_mpvDll, mpv_wait_event);
    LOAD_FN(g_mpvDll, mpv_request_log_messages);
    LOAD_FN(g_mpvDll, mpv_free);
    LOAD_FN(g_mpvDll, mpv_free_node_contents);
    LOAD_FN(g_mpvDll, mpv_error_string);

    return true;
}

#undef LOAD_FN

/* ================================================================
 *  Module state
 * ================================================================ */
static mpv_handle* g_mpv         = nullptr;
static HANDLE      g_mpvThread   = nullptr;

static std::atomic<bool>   g_mpvThreadRunning{false};
static std::atomic<double> g_mpvPosition{0.0};
static std::atomic<double> g_mpvDuration{0.0};
static std::atomic<bool>   g_mpvPaused{true};
static std::atomic<bool>   g_mpvIdle{true};
static std::atomic<bool>   g_mpvEofReached{false};
// v2.61 — mpv signals a single natural end via BOTH the "eof-reached" property
// AND MPV_EVENT_END_FILE(reason=EOF). Posting IDM_PLAY_NEXT from both double-
// advances (skips a track in a local video playlist, and skips a result under
// YouTube autoplay-next). This one-shot guard makes each natural end post the
// "next" command exactly once; it is cleared when new content loads (MPVLoadFile)
// or when eof-reached goes false again (e.g. a seek back after end).
static std::atomic<bool>   g_mpvEndPosted{false};
static std::atomic<bool>   g_mpvAudioLogged{false};   // v2.82 — output logged for this file
// v2.82 — last audio-device value given to mpv. UI thread only.
static std::string         g_mpvAudioDevSent;

/* Fullscreen */
static RECT  g_savedWindowRect = {};
static LONG  g_savedWindowStyle = 0;
static bool  g_fullscreen = false;

/* Aspect-ratio cycle */
static int          g_aspectIndex = 0;
static const char*  g_aspectRatios[] = {"-1", "4:3", "16:9", "16:10", "2.35:1"};
static const wchar_t* g_aspectNames[] = {L"Auto", L"4:3", L"16:9", L"16:10", L"2.35:1"};
static const int    g_aspectCount = 5;

/* ================================================================
 *  Helpers -- track enumeration by type
 * ================================================================ */

/* Count tracks whose "type" matches |wantType| ("sub", "audio", "video"). */
static int CountTracksByType(const char* wantType)
{
    if (!g_mpv) return 0;
    __int64 count = 0;
    fn_mpv_get_property(g_mpv, "track-list/count", MPV_FORMAT_INT64, &count);
    int matched = 0;
    for (__int64 i = 0; i < count; i++) {
        char key[80];
        _snprintf_s(key, sizeof(key), _TRUNCATE, "track-list/%lld/type", (long long)i);
        char* type = fn_mpv_get_property_string(g_mpv, key);
        if (type) {
            if (strcmp(type, wantType) == 0) matched++;
            fn_mpv_free(type);
        }
    }
    return matched;
}

/* Return the display name of the Nth track of |wantType|.  Falls back to
   lang, then "Track N". */
static std::wstring GetTrackNameByType(const char* wantType, int index)
{
    if (!g_mpv) return L"";
    __int64 count = 0;
    fn_mpv_get_property(g_mpv, "track-list/count", MPV_FORMAT_INT64, &count);
    int idx = 0;
    for (__int64 i = 0; i < count; i++) {
        char typeKey[80];
        _snprintf_s(typeKey, sizeof(typeKey), _TRUNCATE, "track-list/%lld/type", (long long)i);
        char* type = fn_mpv_get_property_string(g_mpv, typeKey);
        bool match = (type && strcmp(type, wantType) == 0);
        if (type) fn_mpv_free(type);
        if (!match) continue;

        if (idx == index) {
            /* Try title first */
            char titleKey[80];
            _snprintf_s(titleKey, sizeof(titleKey), _TRUNCATE, "track-list/%lld/title", (long long)i);
            char* title = fn_mpv_get_property_string(g_mpv, titleKey);
            if (title) {
                std::wstring result = Utf8ToWide(title);
                fn_mpv_free(title);
                return result;
            }
            /* Try lang */
            char langKey[80];
            _snprintf_s(langKey, sizeof(langKey), _TRUNCATE, "track-list/%lld/lang", (long long)i);
            char* lang = fn_mpv_get_property_string(g_mpv, langKey);
            if (lang) {
                std::wstring result = Utf8ToWide(lang);
                fn_mpv_free(lang);
                return result;
            }
            return L"Track " + std::to_wstring(index + 1);
        }
        idx++;
    }
    return L"";
}

/* ================================================================
 *  Event thread
 * ================================================================ */
static DWORD WINAPI MPVEventThread(LPVOID /*param*/)
{
    while (g_mpvThreadRunning.load()) {
        mpv_event* ev = fn_mpv_wait_event(g_mpv, 0.1);
        if (!ev || ev->event_id == MPV_EVENT_NONE) continue;

        switch (ev->event_id) {

        case MPV_EVENT_PROPERTY_CHANGE: {
            auto* prop = static_cast<mpv_event_property*>(ev->data);
            if (!prop) break;

            if (strcmp(prop->name, "time-pos") == 0 &&
                prop->format == MPV_FORMAT_DOUBLE && prop->data)
            {
                g_mpvPosition.store(*static_cast<double*>(prop->data));
            }
            else if (strcmp(prop->name, "duration") == 0 &&
                     prop->format == MPV_FORMAT_DOUBLE && prop->data)
            {
                g_mpvDuration.store(*static_cast<double*>(prop->data));
            }
            else if (strcmp(prop->name, "pause") == 0 &&
                     prop->format == MPV_FORMAT_FLAG && prop->data)
            {
                g_mpvPaused.store(*static_cast<int*>(prop->data) != 0);
            }
            else if (strcmp(prop->name, "idle-active") == 0 &&
                     prop->format == MPV_FORMAT_FLAG && prop->data)
            {
                g_mpvIdle.store(*static_cast<int*>(prop->data) != 0);
            }
            else if (strcmp(prop->name, "eof-reached") == 0 &&
                     prop->format == MPV_FORMAT_FLAG && prop->data)
            {
                bool eof = *static_cast<int*>(prop->data) != 0;
                g_mpvEofReached.store(eof);
                if (eof) {
                    if (!g_mpvEndPosted.exchange(true))   // post at most once per end
                        PostMessageW(g_hwnd, WM_COMMAND, MAKEWPARAM(204, 0), kNextTrackEndPlay);  // v2.83: a track end
                } else {
                    g_mpvEndPosted.store(false);          // re-armed for the next end
                }
            }
            else if (ev->reply_userdata == 0x5B5B5B &&
                     strcmp(prop->name, "sub-text") == 0 &&
                     prop->format == MPV_FORMAT_STRING && prop->data)
            {
                // v1.81 — speak subtitle lines. mpv passes a char** here that
                // it frees as soon as we return from this event, so we must
                // copy. The handler on the main thread frees the wide copy.
                // De-dup against the last-spoken line so a re-render of the
                // same subtitle (e.g. on seek) does not stutter; the empty
                // string emitted when a subtitle disappears is filtered out
                // here so we never speak silence.
                static std::wstring s_lastSub;
                const char* utf8 = *static_cast<char**>(prop->data);
                if (utf8 && *utf8) {
                    std::wstring w = Utf8ToWide(utf8);
                    if (!w.empty() && w != s_lastSub) {
                        s_lastSub = w;
                        size_t bytes = (w.size() + 1) * sizeof(wchar_t);
                        wchar_t* heap = static_cast<wchar_t*>(malloc(bytes));
                        if (heap) {
                            memcpy(heap, w.c_str(), bytes);
                            PostMessageW(g_hwnd, WM_SPEAK_SUBTITLE, 0,
                                         (LPARAM)heap);
                        }
                    }
                } else {
                    // subtitle cleared — reset de-dup so the same line
                    // spoken again after a gap is announced fresh
                    s_lastSub.clear();
                }
            }
            break;
        }

        case MPV_EVENT_END_FILE: {
            auto* ef = static_cast<mpv_event_end_file*>(ev->data);
            if (ef && ef->reason == MPV_END_FILE_REASON_EOF) {
                if (!g_mpvEndPosted.exchange(true))   // paired with the eof-reached guard above
                    PostMessageW(g_hwnd, WM_COMMAND, MAKEWPARAM(204, 0), kNextTrackEndPlay);  // v2.83: a track end
            } else if (ef && ef->reason == MPV_END_FILE_REASON_ERROR) {
                // v1.77 — surface load failures (the bug Sèb reported on
                // W9 .ts: MPV silently rejected the file). Capture the
                // mpv_error code + textual reason via mpv_error_string.
                const char* errStr = fn_mpv_error_string
                    ? fn_mpv_error_string(ef->error) : "(no decoder)";
                LogF("MPV", "END_FILE error=%d (%s)", ef->error,
                     errStr ? errStr : "(null)");
            }
            break;
        }

        case MPV_EVENT_LOG_MESSAGE: {
            // v1.77 — Forward libmpv's own log lines into MediaAccess's log
            // so we can see why a file like W9.ts is rejected (typically
            // an ffmpeg demuxer message about unknown PIDs or codec).
            auto* lm = static_cast<mpv_event_log_message*>(ev->data);
            if (lm && lm->text) {
                // text usually carries a trailing newline — strip for the
                // single-line log format.
                std::string t = lm->text;
                while (!t.empty() && (t.back() == '\n' || t.back() == '\r'))
                    t.pop_back();
                LogF("MPV", "[%s/%s] %s",
                     lm->prefix ? lm->prefix : "?",
                     lm->level  ? lm->level  : "?",
                     t.c_str());
                // v2.82 — mpv could not open the chosen output. Only noticed
                // here; the UI thread falls back to "auto" (no shared state
                // is touched on this thread).
                if (t.find("Could not open/initialize audio device") != std::string::npos && g_hwnd)
                    PostMessageW(g_hwnd, WM_MPV_AUDIO_FAIL, 0, 0);
            }
            break;
        }

        case MPV_EVENT_FILE_LOADED: {
            // v2.71 — diagnostic: what did we actually ask for and select? A
            // future "sound but no picture" then explains itself in the log.
            // Not a count of track-list entries: in the ytdl hook's all_formats
            // mode every YouTube format is LISTED as a track but only opened
            // when selected, so a listed video track proves nothing. What does:
            // the format requested from yt-dlp (options/ytdl-format, per-file
            // value included) and the video track actually SELECTED.
            {
                char* fmt   = fn_mpv_get_property_string(g_mpv, "options/ytdl-format");
                char* codec = fn_mpv_get_property_string(g_mpv, "current-tracks/video/codec");
                char* w     = fn_mpv_get_property_string(g_mpv, "current-tracks/video/demux-w");
                char* h     = fn_mpv_get_property_string(g_mpv, "current-tracks/video/demux-h");
                char* acod  = fn_mpv_get_property_string(g_mpv, "current-tracks/audio/codec");
                LogF("VIDEO", "file loaded: selected video=%s %sx%s, audio=%s, requested format='%s'",
                     codec ? codec : "(none)", w ? w : "?", h ? h : "?",
                     acod ? acod : "(none)",
                     (fmt && *fmt) ? fmt : "(default)");
                if (fmt)   fn_mpv_free(fmt);
                if (codec) fn_mpv_free(codec);
                if (w)     fn_mpv_free(w);
                if (h)     fn_mpv_free(h);
                if (acod)  fn_mpv_free(acod);
            }
            // A new video finished loading and its track list is now known.
            // Let the UI thread (re)start the Edge subtitle reader for this
            // file if that method is enabled — the subtitle ff-index is valid
            // at this point. Posted so the work happens off the mpv thread.
            if (g_hwnd) PostMessageW(g_hwnd, WM_SUBTITLE_AUTOSTART, 0, 0);
            break;
        }

        case MPV_EVENT_PLAYBACK_RESTART: {
            // v2.82 — diagnostic, once per file: the output mpv really uses.
            // Not at FILE_LOADED: mpv opens its audio output after that.
            if (!g_mpvAudioLogged.exchange(true)) {
                char* dev = fn_mpv_get_property_string(g_mpv, "audio-device");
                char* ao  = fn_mpv_get_property_string(g_mpv, "current-ao");
                LogF("AUDIO", "mpv playing: audio-device=%s current-ao=%s",
                     dev ? dev : "(none)", (ao && *ao) ? ao : "(none)");
                if (dev) fn_mpv_free(dev);
                if (ao)  fn_mpv_free(ao);
            }
            break;
        }

        case MPV_EVENT_VIDEO_RECONFIG: {
            // v2.71 — diagnostic: the decoder actually in use (hardware or not)
            // and the output size. May fire more than once per file.
            char* hw = fn_mpv_get_property_string(g_mpv, "hwdec-current");
            char* w  = fn_mpv_get_property_string(g_mpv, "video-params/w");
            char* h  = fn_mpv_get_property_string(g_mpv, "video-params/h");
            if (w && h) {
                LogF("VIDEO", "video output: %sx%s, hardware decoding=%s",
                     w, h, (hw && *hw) ? hw : "no");
            }
            if (hw) fn_mpv_free(hw);
            if (w)  fn_mpv_free(w);
            if (h)  fn_mpv_free(h);
            break;
        }

        case MPV_EVENT_SHUTDOWN:
            g_mpvThreadRunning.store(false);
            break;

        default:
            break;
        }
    }
    return 0;
}

/* ================================================================
 *  Initialization / teardown
 * ================================================================ */

bool IsMPVAvailable()
{
    static int cached = -1;
    if (cached < 0) cached = LoadMPVLibrary() ? 1 : 0;
    return cached == 1;
}

/* v2.72 — tell mpv's ytdl_hook where yt-dlp lives (GetYtdlpPath: the local
 * %LOCALAPPDATA% copy kept current by ytdlp_updater.cpp, else the bundled
 * lib copy) so it never relies on PATH. At init this is an option; later
 * (MPVRefreshYtdlPath) a property — mpv 0.41's ytdl_hook watches script-opts
 * and re-reads ytdl_path on the next load. */
static void ApplyYtdlPathOption(bool running)
{
    std::string utf8Path = WideToUtf8(GetYtdlpPath());
    if (utf8Path.empty() || !g_mpv) return;
    /* mpv treats backslashes as escape characters inside script-opts
     * values; forward slashes work fine on Windows for file paths. */
    for (auto& c : utf8Path) if (c == 0x5C) c = '/';
    std::string scriptOpts = "ytdl_hook-ytdl_path=" + utf8Path;
    if (running) fn_mpv_set_property_string(g_mpv, "script-opts", scriptOpts.c_str());
    else         fn_mpv_set_option_string(g_mpv, "script-opts", scriptOpts.c_str());
}

void MPVRefreshYtdlPath()
{
    if (!g_mpv) return;   // InitMPV applies it when mpv starts
    ApplyYtdlPathOption(true);
    LogF("YTDLP", "mpv ytdl_path refreshed");
}

bool InitMPV(HWND parentHwnd)
{
    if (g_mpv) return true;
    if (!LoadMPVLibrary()) return false;

    g_mpv = fn_mpv_create();
    if (!g_mpv) return false;

    /* Embed video inside our window */
    __int64 wid = (__int64)(intptr_t)parentHwnd;
    fn_mpv_set_option(g_mpv, "wid", MPV_FORMAT_INT64, &wid);

    /* Video output & hardware decoding */
    fn_mpv_set_option_string(g_mpv, "vo", "gpu");
    fn_mpv_set_option_string(g_mpv, "hwdec", "auto");

    /* Keep the window open when playback ends (we handle auto-advance) */
    fn_mpv_set_option_string(g_mpv, "keep-open", "yes");

    /* v2.63 — raise mpv's volume ceiling to 400% so the "Allow volume above 100%"
     * option (MAX_VOLUME_AMPLIFY = 4.0) actually works for video. mpv's default
     * volume-max (~130) otherwise clamps our up-to-400 volume writes, so amplify
     * had almost no effect on video. This only lifts the ceiling; the actual level
     * still follows g_volume (which respects g_allowAmplify). Applies to every
     * video type since it's a global mpv option set before init. */
    fn_mpv_set_option_string(g_mpv, "volume-max", "400");

    /* Disable mpv's own key bindings -- MediaAccess handles all hotkeys */
    fn_mpv_set_option_string(g_mpv, "input-default-bindings", "no");
    fn_mpv_set_option_string(g_mpv, "input-vo-keyboard", "no");

    /* OSD level 1: show seek/time on OSD */
    fn_mpv_set_option_string(g_mpv, "osd-level", "1");

    /* Enable yt-dlp integration for URL playback */
    fn_mpv_set_option_string(g_mpv, "ytdl", "yes");

    /* v2.71 — YouTube video quality (see YtFormatForQuality). Empty = best
     * available, in which case ytdl-format is left at mpv's default so the hook
     * keeps its own behaviour (including bestaudio/best when vid=no). */
    {
        std::string fmt = YtFormatForQuality(g_ytVideoQuality);
        if (!fmt.empty()) fn_mpv_set_option_string(g_mpv, "ytdl-format", fmt.c_str());
    }

    /* Tell mpv's ytdl_hook where yt-dlp lives (see ApplyYtdlPathOption). */
    ApplyYtdlPathOption(false);

    /* Network cache settings for smoother streaming (especially livestreams
     * and long YouTube videos). */
    fn_mpv_set_option_string(g_mpv, "cache", "yes");
    fn_mpv_set_option_string(g_mpv, "demuxer-max-bytes", "150MiB");

    /* v1.77 — Help ffmpeg play MPEG-TS captures from DVB TNT (W9, France 5,
     * etc.) and similar live-recorded streams that start in the middle of a
     * GOP. The default behaviour gives up with "No video or audio streams
     * selected" because (a) the first frames reference a PPS the demuxer
     * hasn't seen yet (capture started mid-stream, so the PPS appears later),
     * and (b) the TS contains private-data PIDs of unknown codec type
     * (0x0B / 0x0C) that distract the analyser. The three knobs below:
     *   - analyzeduration=10 seconds (vs the default ~5) and probesize=50MB
     *     give ffmpeg enough headroom to find the real H.264 + E-AC-3
     *     streams behind the unknown PIDs.
     *   - fflags=+discardcorrupt+genpts tells ffmpeg to drop the leading
     *     PPS-missing frames as expected garbage and synthesise timestamps
     *     when the TS PCR is broken. err_detect=ignore_err keeps the
     *     demuxer running through these errors instead of declaring the
     *     whole file unplayable.
     * Diagnosed via mpv_request_log_messages on W9 .ts (Sèb's report). */
    fn_mpv_set_option_string(g_mpv, "demuxer-lavf-analyzeduration", "30");
    fn_mpv_set_option_string(g_mpv, "demuxer-lavf-probesize", "100000000");
    fn_mpv_set_option_string(g_mpv, "demuxer-lavf-o",
        "fflags=+discardcorrupt+genpts,err_detect=ignore_err,"
        "scan_all_pmts=0,resync_size=16777216");
    // v1.78 — DO NOT set demuxer-lavf-format here. In v1.76 we set it to ""
    // thinking the empty string meant "auto-detect", but it actually tells
    // libavformat to look up a demuxer whose name is the empty string —
    // which obviously doesn't exist, so EVERY video file failed silently
    // with MPV_END_FILE_REASON_ERROR right after loadfile. The correct way
    // to ask for auto-detection is to omit the option entirely; libavformat
    // then probes the file content. (Same applies to vid/aid auto: the
    // default is already auto, no need to set it.)

    /* Subtitle auto-detection */
    fn_mpv_set_option_string(g_mpv, "sub-auto", "fuzzy");

    /* v1.82 — Force the default subtitle track on at load time even when it is
       marked "forced" and we have no preferred language configured. Without
       these, libmpv's default heuristic (subs-with-matching-audio-forced=yes
       requiring a language match it cannot compute when slang is empty) skips
       tracks like the single "French.Forced" track in many TV recordings.
       Result: sub-text stayed empty for the whole file and the v1.81 "Speak
       subtitles aloud" feature had nothing to speak. Reported by Spring on
       Bad.Blood.2017.S01E01 (NF WEBRip).

       The options must be set BEFORE mpv_initialize. */
    fn_mpv_set_option_string(g_mpv, "sid",                      "auto");
    fn_mpv_set_option_string(g_mpv, "sub-visibility",           "yes");
    fn_mpv_set_option_string(g_mpv, "subs-with-matching-audio", "yes");
    fn_mpv_set_option_string(g_mpv, "subs-fallback",            "yes");
    fn_mpv_set_option_string(g_mpv, "subs-fallback-forced",     "yes");

    if (fn_mpv_initialize(g_mpv) < 0) {
        fn_mpv_destroy(g_mpv);
        g_mpv = nullptr;
        return false;
    }

    /* v1.77 — Request log messages from libmpv at "warn" level. This surfaces
       demuxer/codec failures (e.g. a TS file with odd PIDs that libmpv
       refuses) into MediaAccess's log via the MPV_EVENT_LOG_MESSAGE handler
       in MPVEventThread. Cost is negligible; the log is rate-limited by mpv
       itself and almost silent on healthy files. */
    if (fn_mpv_request_log_messages) {
        fn_mpv_request_log_messages(g_mpv, "warn");
    }

    /* Observe properties we need to track */
    fn_mpv_observe_property(g_mpv, 0, "time-pos",     MPV_FORMAT_DOUBLE);
    fn_mpv_observe_property(g_mpv, 0, "duration",     MPV_FORMAT_DOUBLE);
    fn_mpv_observe_property(g_mpv, 0, "pause",        MPV_FORMAT_FLAG);
    fn_mpv_observe_property(g_mpv, 0, "idle-active",  MPV_FORMAT_FLAG);
    fn_mpv_observe_property(g_mpv, 0, "eof-reached",  MPV_FORMAT_FLAG);

    /* v1.81 — observe sub-text so we can route each subtitle line to the
       screen reader when the user enables "Speak subtitles aloud".
       reply_userdata 0x5B5B5B lets the event handler filter precisely. */
    fn_mpv_observe_property(g_mpv, 0x5B5B5B, "sub-text", MPV_FORMAT_STRING);

    /* Start event-processing thread */
    g_mpvThreadRunning.store(true);
    g_mpvThread = CreateThread(nullptr, 0, MPVEventThread, nullptr, 0, nullptr);

    /* v2.82 — the output chosen in MediaAccess. The device list only exists
       after mpv_initialize; nothing is playing yet. */
    g_mpvAudioDevSent.clear();
    MPVApplyAudioDevice();
    return true;
}

void FreeMPV()
{
    if (!g_mpv) return;

    g_mpvThreadRunning.store(false);
    if (g_mpvThread) {
        WaitForSingleObject(g_mpvThread, 3000);
        CloseHandle(g_mpvThread);
        g_mpvThread = nullptr;
    }

    fn_mpv_terminate_destroy(g_mpv);
    g_mpv = nullptr;
    g_mpvAudioDevSent.clear();   // v2.82 — a later InitMPV applies the output again

    /* Reset cached state */
    g_mpvPosition.store(0.0);
    g_mpvDuration.store(0.0);
    g_mpvPaused.store(true);
    g_mpvIdle.store(true);
    g_mpvEofReached.store(false);
}

bool IsMPVInitialized()
{
    return g_mpv != nullptr;
}

/* ================================================================
 *  Video file detection
 * ================================================================ */

bool IsVideoFile(const std::wstring& path)
{
    if (!IsMPVAvailable()) return false;

    const wchar_t* ext = wcsrchr(path.c_str(), L'.');
    if (!ext) return false;

    /* Unambiguous video extensions.  .mp4 is excluded because it may be an
       audio-only container (LoadFile probes it for a video track).
       v2.67 - .wmv is IN: basswma happily decodes the audio stream of a .wmv,
       so routing it to BASS silently dropped the picture. Audio-only ASF uses
       .wma, which stays on BASS. */
    static const wchar_t* videoExts[] = {
        L".mkv", L".avi", L".mov", L".webm", L".flv", L".ts", L".m2ts",
        L".vob", L".ogv", L".3gp", L".mpg", L".mpeg", L".m4v", L".divx",
        L".rmvb", L".wmv"
    };
    for (auto ve : videoExts) {
        if (_wcsicmp(ext, ve) == 0) return true;
    }
    return false;
}

/* ================================================================
 *  Audio output (v2.82, Jack)
 * ================================================================ */

// The mpv name for the target output: the audio-device-list entry whose name
// holds the endpoint id, else the one whose description is the device name,
// else "auto". `rule` says which matched, for the log.
static std::string MPVPickAudioDevice(const std::string& endpointId, const std::wstring& name,
                                      const char** rule)
{
    *rule = "auto";
    if (endpointId.empty() && name.empty()) return "auto";
    mpv_node list{};
    if (fn_mpv_get_property(g_mpv, "audio-device-list", MPV_FORMAT_NODE, &list) < 0) return "auto";
    std::string byId, byGuid, byName;
    const std::string wantName = WideToUtf8(name);
    const std::string wantTail = mediaaccess::EndpointGuidTailLower(endpointId.c_str());
    int guidHits = 0;
    if (list.format == MPV_FORMAT_NODE_ARRAY && list.u.list) {
        for (int i = 0; i < list.u.list->num; ++i) {
            const mpv_node& e = list.u.list->values[i];
            if (e.format != MPV_FORMAT_NODE_MAP || !e.u.list) continue;
            const char* n = nullptr;
            const char* d = nullptr;
            for (int k = 0; k < e.u.list->num; ++k) {
                const mpv_node& v = e.u.list->values[k];
                if (v.format != MPV_FORMAT_STRING) continue;
                if (strcmp(e.u.list->keys[k], "name") == 0) n = v.u.string;
                else if (strcmp(e.u.list->keys[k], "description") == 0) d = v.u.string;
            }
            if (!n || strcmp(n, "auto") == 0) continue;
            const char* id = strchr(n, '/');
            id = id ? id + 1 : n;   // "wasapi/{0.0.0.00000000}.{guid}"
            if (!endpointId.empty()) {
                if (byId.empty() && mediaaccess::EndpointIdExactOrCase(id, endpointId.c_str())) byId = n;
                if (!wantTail.empty() && mediaaccess::EndpointGuidTailLower(id) == wantTail) {
                    ++guidHits;
                    if (byGuid.empty()) byGuid = n;
                }
            }
            if (byName.empty() && d && !wantName.empty() && wantName == d) byName = n;
        }
    }
    fn_mpv_free_node_contents(&list);
    if (!byId.empty())                     { *rule = "endpoint id"; return byId; }
    if (!byGuid.empty() && guidHits == 1)  { *rule = "endpoint guid"; return byGuid; }
    if (!byName.empty())                   { *rule = "device name"; return byName; }
    return "auto";
}

void MPVApplyAudioDevice()
{
    if (!g_mpv || !fn_mpv_set_property_string) return;
    std::string endpointId;
    std::wstring name;
    MpvOutputTarget(&endpointId, &name);
    const char* rule = "auto";
    const std::string dev = MPVPickAudioDevice(endpointId, name, &rule);
    if (dev == g_mpvAudioDevSent) return;
    int rc = fn_mpv_set_property_string(g_mpv, "audio-device", dev.c_str());
    LogF("AUDIO", "mpv audio-device=%s (%s; endpoint=%s) rc=%d", dev.c_str(), rule,
         endpointId.empty() ? "-" : endpointId.c_str(), rc);
    if (rc >= 0) g_mpvAudioDevSent = dev;
}

void MPVAudioDeviceFallback()
{
    if (!g_mpv || g_mpvAudioDevSent == "auto") return;
    int rc = fn_mpv_set_property_string(g_mpv, "audio-device", "auto");
    LogF("AUDIO", "mpv could not open %s: back to auto for this file (rc=%d)",
         g_mpvAudioDevSent.c_str(), rc);
    g_mpvAudioDevSent = "auto";
}

/* ================================================================
 *  Playback
 * ================================================================ */

// v2.71 — one loader for both forms. With fileOptions, uses the mpv >= 0.38
// syntax "loadfile <url> replace -1 <options>" (the bundled libmpv is 0.41).
static bool MPVLoadInternal(const wchar_t* path, const char* fileOptions)
{
    if (!g_mpv) return false;
    std::string utf8 = WideToUtf8(std::wstring(path));
    const char* cmdPlain[] = {"loadfile", utf8.c_str(), nullptr};
    const char* cmdOpts[]  = {"loadfile", utf8.c_str(), "replace", "-1", fileOptions, nullptr};
    const char** cmd = (fileOptions && *fileOptions) ? cmdOpts : cmdPlain;
    g_mpvEofReached.store(false);
    g_mpvEndPosted.store(false);   // re-arm the once-per-end guard for new content
    g_mpvIdle.store(false);
    // Force pause off before loadfile: mpv's `pause` property is process-
    // wide and persists across loadfile calls. If the previous media was
    // paused (user pressed Space, opened a different file, etc.), the new
    // media would silently load and stay paused. Always start fresh.
    int flag = 0;
    fn_mpv_set_property(g_mpv, "pause", MPV_FORMAT_FLAG, &flag);
    // v2.82 — check the output on every file: after a fallback to "auto" the
    // chosen output is tried again, and a device that came back is used.
    g_mpvAudioDevSent.clear();
    g_mpvAudioLogged.store(false);
    MPVApplyAudioDevice();
    int rc = fn_mpv_command(g_mpv, cmd);
    if (rc < 0 && cmd == cmdOpts) {
        LogF("MPV", "loadfile with options '%s' failed (%d)", fileOptions, rc);
    }
    return rc == 0;
}

bool MPVLoadFile(const wchar_t* path)
{
    return MPVLoadInternal(path, nullptr);
}

bool MPVLoadURL(const wchar_t* url)
{
    /* mpv handles URLs the same way as local files */
    return MPVLoadInternal(url, nullptr);
}

bool MPVLoadURLWithOptions(const wchar_t* url, const char* fileOptions)
{
    return MPVLoadInternal(url, fileOptions);
}

// v2.71 (Lee's ASUS laptop: Intel UHD 620 + GeForce MX150) — without a format,
// the ytdl hook takes YouTube's best stream, typically AV1 in 4K. Neither chip
// decodes AV1 in hardware ("Your platform doesn't support hardware accelerated
// AV1 decoding" in its log), the CPU cannot keep up in 4K: sound, no picture.
// Capped settings therefore also exclude AV1 (YouTube offers AV1 at 1080p too),
// which lands on VP9 or H.264. The trailing fallbacks only matter for streams
// that are already muxed (format 18, live HLS), so no video ever refuses to play.
std::string YtFormatForQuality(int quality)
{
    if (quality <= 0) return "";   // best available: leave mpv/yt-dlp defaults alone
    std::string h = std::to_string(quality);
    return "bestvideo[height<=?" + h + "][vcodec!^=av01]+bestaudio"
           "/best[height<=?" + h + "][vcodec!^=av01]"
           "/best[height<=?" + h + "]"
           "/best";
}

void MPVApplyYouTubeQuality()
{
    if (!g_mpv) return;   // InitMPV applies it when mpv starts
    std::string fmt = YtFormatForQuality(g_ytVideoQuality);
    fn_mpv_set_property_string(g_mpv, "ytdl-format", fmt.c_str());
    LogF("VIDEO", "YouTube quality %d -> ytdl-format '%s'", g_ytVideoQuality, fmt.c_str());
}

void MPVPlay()
{
    if (!g_mpv) return;
    int flag = 0;
    fn_mpv_set_property(g_mpv, "pause", MPV_FORMAT_FLAG, &flag);
}

void MPVPause()
{
    if (!g_mpv) return;
    int flag = 1;
    fn_mpv_set_property(g_mpv, "pause", MPV_FORMAT_FLAG, &flag);
}

void MPVPlayPause()
{
    if (!g_mpv) return;
    if (g_mpvPaused.load()) MPVPlay(); else MPVPause();
}

void MPVStop()
{
    if (!g_mpv) return;
    const char* cmd[] = {"stop", nullptr};
    fn_mpv_command(g_mpv, cmd);
    g_mpvPosition.store(0.0);
    g_mpvDuration.store(0.0);
    g_mpvIdle.store(true);
}

// Toggle mpv's video output. Setting "vid" to "no" disables video decoding
// entirely (no demuxing, no decoder, no window). Useful for YouTube hybrid
// streaming where we only want the audio. Should be called BEFORE the next
// LoadFile/LoadURL — mpv applies the property to the next loaded media.
void MPVSetAudioOnly(bool audioOnly)
{
    if (!g_mpv) return;
    fn_mpv_set_property_string(g_mpv, "vid", audioOnly ? "no" : "auto");
}

/* ================================================================
 *  Seeking
 * ================================================================ */

void MPVSeek(double seconds)
{
    if (!g_mpv) return;
    char buf[64];
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.1f", seconds);
    const char* cmd[] = {"seek", buf, "relative", nullptr};
    fn_mpv_command(g_mpv, cmd);
}

void MPVSeekToPosition(double seconds)
{
    if (!g_mpv) return;
    char buf[64];
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%.1f", seconds);
    const char* cmd[] = {"seek", buf, "absolute", nullptr};
    fn_mpv_command(g_mpv, cmd);
}

double MPVGetPosition()
{
    return g_mpvPosition.load();
}

double MPVGetLength()
{
    return g_mpvDuration.load();
}

/* ================================================================
 *  Volume
 * ================================================================ */

void MPVSetVolume(float vol)
{
    if (!g_mpv) return;
    /* MediaAccess volume range is 0.0-4.0 (with amplify); mpv expects 0-400. */
    double v = static_cast<double>(vol) * 100.0;
    fn_mpv_set_property(g_mpv, "volume", MPV_FORMAT_DOUBLE, &v);
}

/* v2.44 — single-owner video volume. The subtitle reader ducks the video by
 * setting s_videoDuck < 1.0; all volume writes go through ApplyVideoVolume so
 * the duck and the user's g_volume never fight (see video_engine.h). */
static float s_videoDuck = 1.0f;

void ApplyVideoVolume()
{
    MPVSetVolume(g_volume * s_videoDuck);
}

void MPVSetDuck(float mul)
{
    if (mul < 0.0f) mul = 0.0f;
    if (mul > 1.0f) mul = 1.0f;
    s_videoDuck = mul;
    ApplyVideoVolume();
}

void MPVSetMute(bool mute)
{
    if (!g_mpv) return;
    int flag = mute ? 1 : 0;
    fn_mpv_set_property(g_mpv, "mute", MPV_FORMAT_FLAG, &flag);
}

/* ================================================================
 *  State queries
 * ================================================================ */

bool MPVIsPlaying()
{
    return g_mpv && !g_mpvPaused.load() && !g_mpvIdle.load();
}

bool MPVIsPaused()
{
    return g_mpv && g_mpvPaused.load() && !g_mpvIdle.load();
}

bool MPVIsStopped()
{
    return !g_mpv || g_mpvIdle.load();
}

/* ================================================================
 *  Fullscreen
 * ================================================================ */

void MPVToggleFullscreen(HWND mainHwnd)
{
    g_fullscreen = !g_fullscreen;

    if (g_fullscreen) {
        /* Save current geometry */
        GetWindowRect(mainHwnd, &g_savedWindowRect);
        g_savedWindowStyle = GetWindowLongW(mainHwnd, GWL_STYLE);

        /* Switch to borderless fullscreen on the current monitor */
        SetWindowLongW(mainHwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

        HMONITOR hMon = MonitorFromWindow(mainHwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        GetMonitorInfoW(hMon, &mi);

        SetWindowPos(mainHwnd, HWND_TOP,
                     mi.rcMonitor.left, mi.rcMonitor.top,
                     mi.rcMonitor.right  - mi.rcMonitor.left,
                     mi.rcMonitor.bottom - mi.rcMonitor.top,
                     SWP_FRAMECHANGED);

        /* Hide chrome (status bar, menu) */
        ShowWindow(g_statusBar, SW_HIDE);
        SetMenu(mainHwnd, nullptr);

        Speak(Ts("Fullscreen"));
    } else {
        /* Restore windowed mode */
        SetWindowLongW(mainHwnd, GWL_STYLE, g_savedWindowStyle);
        SetWindowPos(mainHwnd, nullptr,
                     g_savedWindowRect.left,  g_savedWindowRect.top,
                     g_savedWindowRect.right  - g_savedWindowRect.left,
                     g_savedWindowRect.bottom - g_savedWindowRect.top,
                     SWP_FRAMECHANGED | SWP_NOZORDER);

        ShowWindow(g_statusBar, SW_SHOW);
        /* Reload the main menu from resources (IDM_MAIN_MENU = 100) */
        SetMenu(mainHwnd, LoadMenuW(GetModuleHandle(nullptr), MAKEINTRESOURCEW(100)));

        Speak(Ts("Windowed"));
    }

    /* Trigger WM_SIZE so the video area is relaid out */
    PostMessageW(mainHwnd, WM_SIZE, 0, 0);
}

bool MPVIsFullscreen()
{
    return g_fullscreen;
}

/* ================================================================
 *  Subtitles
 * ================================================================ */

int MPVGetSubtitleTrackCount()
{
    return CountTracksByType("sub");
}

std::wstring MPVGetSubtitleTrackName(int index)
{
    return GetTrackNameByType("sub", index);
}

long MPVGetActiveSubtitleFfIndex()
{
    if (!g_mpv) return -1;
    __int64 idx = -1;
    if (fn_mpv_get_property(g_mpv, "current-tracks/sub/ff-index",
                            MPV_FORMAT_INT64, &idx) < 0)
        return -1;
    return (long)idx;
}

std::wstring MPVGetActiveSubtitleCodec()
{
    if (!g_mpv) return L"";
    char* codec = fn_mpv_get_property_string(g_mpv, "current-tracks/sub/codec");
    if (!codec) return L"";
    std::wstring w = Utf8ToWide(codec);
    fn_mpv_free(codec);
    return w;
}

double MPVGetSpeed()
{
    if (!g_mpv) return 1.0;
    double s = 1.0;
    if (fn_mpv_get_property(g_mpv, "speed", MPV_FORMAT_DOUBLE, &s) < 0) return 1.0;
    return s;
}

void MPVSetSubtitleTrack(int index)
{
    if (!g_mpv) return;
    if (index <= 0) {
        fn_mpv_set_property_string(g_mpv, "sid", "no");
        Speak(Ts("Subtitles off"));
    } else {
        /* Map our zero-based visible index to mpv track ID.
           Walk track-list to find the Nth sub track's ID. */
        __int64 count = 0;
        fn_mpv_get_property(g_mpv, "track-list/count", MPV_FORMAT_INT64, &count);
        int subIdx = 0;
        for (__int64 i = 0; i < count; i++) {
            char typeKey[80];
            _snprintf_s(typeKey, sizeof(typeKey), _TRUNCATE,
                        "track-list/%lld/type", (long long)i);
            char* type = fn_mpv_get_property_string(g_mpv, typeKey);
            bool isSub = (type && strcmp(type, "sub") == 0);
            if (type) fn_mpv_free(type);

            if (isSub) {
                if (subIdx == index - 1) {
                    char idKey[80];
                    _snprintf_s(idKey, sizeof(idKey), _TRUNCATE,
                                "track-list/%lld/id", (long long)i);
                    __int64 id = 0;
                    fn_mpv_get_property(g_mpv, idKey, MPV_FORMAT_INT64, &id);
                    char buf[16];
                    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%lld", (long long)id);
                    fn_mpv_set_property_string(g_mpv, "sid", buf);
                    return;
                }
                subIdx++;
            }
        }
    }
}

void MPVCycleSubtitles()
{
    if (!g_mpv) return;
    const char* cmd[] = {"cycle", "sub", nullptr};
    fn_mpv_command(g_mpv, cmd);

    /* Announce the new subtitle track for accessibility */
    char* title = fn_mpv_get_property_string(g_mpv, "current-tracks/sub/title");
    if (title) {
        SpeakW((std::wstring(T("Subtitle: ")) + Utf8ToWide(title)).c_str());
        fn_mpv_free(title);
    } else {
        char* lang = fn_mpv_get_property_string(g_mpv, "current-tracks/sub/lang");
        if (lang) {
            SpeakW((std::wstring(T("Subtitle: ")) + Utf8ToWide(lang)).c_str());
            fn_mpv_free(lang);
        } else {
            Speak(Ts("Subtitles off"));
        }
    }
}

/* v2.73 — "Show YouTube subtitles on the picture" was unchecked while a video
 * plays: deselect the subtitle track silently. */
void MPVHideSubtitles()
{
    if (!g_mpv) return;
    fn_mpv_set_property_string(g_mpv, "sid", "no");
}

bool MPVLoadExternalSubtitle(const wchar_t* path)
{
    if (!g_mpv) return false;
    std::string utf8 = WideToUtf8(std::wstring(path));
    const char* cmd[] = {"sub-add", utf8.c_str(), nullptr};
    int err = fn_mpv_command(g_mpv, cmd);
    LogF("VIDEO", "subtitle file added (%s)", err == 0 ? "ok" : "failed");   // v2.73 diagnostic
    if (err == 0)
        Speak(Ts("Subtitle loaded"));
    else
        Speak(Ts("Failed to load subtitle"));
    return err == 0;
}

/* ================================================================
 *  Audio tracks
 * ================================================================ */

int MPVGetAudioTrackCount()
{
    return CountTracksByType("audio");
}

std::wstring MPVGetAudioTrackName(int index)
{
    return GetTrackNameByType("audio", index);
}

void MPVSetAudioTrack(int index)
{
    if (!g_mpv) return;
    if (index <= 0) {
        fn_mpv_set_property_string(g_mpv, "aid", "auto");
        return;
    }

    /* Map visible index to mpv track ID (same logic as subtitle) */
    __int64 count = 0;
    fn_mpv_get_property(g_mpv, "track-list/count", MPV_FORMAT_INT64, &count);
    int audIdx = 0;
    for (__int64 i = 0; i < count; i++) {
        char typeKey[80];
        _snprintf_s(typeKey, sizeof(typeKey), _TRUNCATE,
                    "track-list/%lld/type", (long long)i);
        char* type = fn_mpv_get_property_string(g_mpv, typeKey);
        bool isAudio = (type && strcmp(type, "audio") == 0);
        if (type) fn_mpv_free(type);

        if (isAudio) {
            if (audIdx == index - 1) {
                char idKey[80];
                _snprintf_s(idKey, sizeof(idKey), _TRUNCATE,
                            "track-list/%lld/id", (long long)i);
                __int64 id = 0;
                fn_mpv_get_property(g_mpv, idKey, MPV_FORMAT_INT64, &id);
                char buf[16];
                _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%lld", (long long)id);
                fn_mpv_set_property_string(g_mpv, "aid", buf);
                return;
            }
            audIdx++;
        }
    }
}

void MPVCycleAudioTracks()
{
    if (!g_mpv) return;
    const char* cmd[] = {"cycle", "audio", nullptr};
    fn_mpv_command(g_mpv, cmd);

    /* Announce the new audio track for accessibility */
    char* title = fn_mpv_get_property_string(g_mpv, "current-tracks/audio/title");
    if (title) {
        SpeakW((std::wstring(T("Audio: ")) + Utf8ToWide(title)).c_str());
        fn_mpv_free(title);
    } else {
        char* lang = fn_mpv_get_property_string(g_mpv, "current-tracks/audio/lang");
        if (lang) {
            SpeakW((std::wstring(T("Audio: ")) + Utf8ToWide(lang)).c_str());
            fn_mpv_free(lang);
        }
    }
}

/* ================================================================
 *  Aspect ratio
 * ================================================================ */

void MPVCycleAspectRatio()
{
    if (!g_mpv) return;
    g_aspectIndex = (g_aspectIndex + 1) % g_aspectCount;
    fn_mpv_set_property_string(g_mpv, "video-aspect-override",
                               g_aspectRatios[g_aspectIndex]);
    SpeakW((std::wstring(T("Aspect: ")) + g_aspectNames[g_aspectIndex]).c_str());
}

std::wstring MPVGetCurrentAspectRatio()
{
    return g_aspectNames[g_aspectIndex];
}

/* ================================================================
 *  Speed
 * ================================================================ */

void MPVSetSpeed(double speed)
{
    if (!g_mpv) return;
    fn_mpv_set_property(g_mpv, "speed", MPV_FORMAT_DOUBLE, &speed);
}

/* ================================================================
 *  OSD
 * ================================================================ */

void MPVShowOSD(const wchar_t* text, int durationMs)
{
    if (!g_mpv) return;
    std::string utf8 = WideToUtf8(std::wstring(text));
    char durBuf[16];
    _snprintf_s(durBuf, sizeof(durBuf), _TRUNCATE, "%d", durationMs);
    const char* cmd[] = {"show-text", utf8.c_str(), durBuf, nullptr};
    fn_mpv_command(g_mpv, cmd);
}

/* ================================================================
 *  Screenshot
 * ================================================================ */

void MPVTakeScreenshot()
{
    if (!g_mpv) return;
    const char* cmd[] = {"screenshot", nullptr};
    fn_mpv_command(g_mpv, cmd);
    Speak(Ts("Screenshot saved"));
}

/* ================================================================
 *  Chapters
 * ================================================================ */

int MPVGetChapterCount()
{
    if (!g_mpv) return 0;
    __int64 count = 0;
    fn_mpv_get_property(g_mpv, "chapter-list/count", MPV_FORMAT_INT64, &count);
    return static_cast<int>(count);
}

std::wstring MPVGetChapterTitle(int index)
{
    if (!g_mpv) return L"";
    char key[80];
    _snprintf_s(key, sizeof(key), _TRUNCATE, "chapter-list/%d/title", index);
    char* title = fn_mpv_get_property_string(g_mpv, key);
    std::wstring result;
    if (title) {
        result = Utf8ToWide(title);
        fn_mpv_free(title);
    } else {
        result = std::wstring(T("Chapter ")) + std::to_wstring(index + 1);
    }
    return result;
}

void MPVSeekToChapter(int index)
{
    if (!g_mpv) return;
    __int64 ch = index;
    fn_mpv_set_property(g_mpv, "chapter", MPV_FORMAT_INT64, &ch);
    SpeakW(MPVGetChapterTitle(index).c_str());
}

// v1.83 — Subtitle jump (Spring's request). Dispatches `sub-seek <delta>` to
// libmpv. The mpv property observer set up in v1.81 will fire WM_SPEAK_SUBTITLE
// with the new sub line if subtitle speech is enabled, so the user hears
// where they landed without us announcing anything explicit here.
void MPVSubSeek(int delta)
{
    if (!g_mpv) return;
    char buf[16];
    _snprintf_s(buf, sizeof(buf), _TRUNCATE, "%d", delta);
    const char* cmd[] = { "sub-seek", buf, nullptr };
    fn_mpv_command(g_mpv, cmd);
}

/* ================================================================
 *  Metadata
 * ================================================================ */

std::wstring MPVGetMediaTitle()
{
    if (!g_mpv) return L"";
    char* title = fn_mpv_get_property_string(g_mpv, "media-title");
    std::wstring result;
    if (title) {
        result = Utf8ToWide(title);
        fn_mpv_free(title);
    }
    return result;
}

// v2.13 — technical info for the "bitrate" shortcut while a video plays via MPV
// (BASS has no stream then). Builds e.g. "1920x1080, h264, 4500 kbps" from MPV
// properties; pieces that MPV doesn't expose for the file are simply omitted.
std::wstring MPVGetVideoInfo()
{
    if (!g_mpv) return L"";
    std::wstring parts;
    auto append = [&](const std::wstring& s) {
        if (s.empty()) return;
        if (!parts.empty()) parts += L", ";
        parts += s;
    };

    int64_t w = 0, h = 0;
    fn_mpv_get_property(g_mpv, "width",  MPV_FORMAT_INT64, &w);
    fn_mpv_get_property(g_mpv, "height", MPV_FORMAT_INT64, &h);
    if (w > 0 && h > 0) {
        append(std::to_wstring(w) + L"x" + std::to_wstring(h));
    }

    char* codec = fn_mpv_get_property_string(g_mpv, "video-format");
    if (codec) {
        if (codec[0]) append(Utf8ToWide(codec));
        fn_mpv_free(codec);
    }

    int64_t vbr = 0;
    if (fn_mpv_get_property(g_mpv, "video-bitrate", MPV_FORMAT_INT64, &vbr) >= 0 &&
        vbr > 0) {
        append(std::to_wstring(vbr / 1000) + L" kbps");
    }

    return parts;
}
