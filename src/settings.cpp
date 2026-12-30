#include "settings.h"
#include "globals.h"
#include "player.h"
#include "effects.h"
#include "convolution.h"
#include "database.h"
#include "accessibility.h"
#include "tempo_processor.h"
#include "mediaaccess/audio_slots.h"  // v1.63 — LoadAudioSlots / SaveAudioSlots
#include "updater.h"
#include "youtube.h"
#include "translations.h"
#include "resource.h"
#include "mediaaccess/cue_sheet.h"  // v2.34 — cross-restart cue restore
#include "mediaaccess/ytdlp_updater.h"  // v2.72 — nightly yt-dlp updater
#include <cstdio>
#include <shlobj.h>
#include <shlwapi.h>  // PathFileExistsW

// Video settings (file-scope, accessed via getters)
static bool s_hwdecEnabled = true;
static std::wstring s_videoOutput = L"gpu";
bool GetHwdecEnabled() { return s_hwdecEnabled; }
const std::wstring& GetVideoOutput() { return s_videoOutput; }

// Initialize config file path
void InitConfigPath() {
    if (IsInstalledMode()) {
        // Installed mode: use AppData\Roaming\MediaAccess
        wchar_t appDataPath[MAX_PATH];
        if (SUCCEEDED(SHGetFolderPathW(NULL, CSIDL_APPDATA, NULL, 0, appDataPath))) {
            g_configPath = appDataPath;
            g_configPath += L"\\MediaAccess";

            // Create directory if it doesn't exist
            CreateDirectoryW(g_configPath.c_str(), NULL);

            g_configPath += L"\\MediaAccess.ini";
        } else {
            // Fallback to exe directory if AppData fails
            wchar_t exePath[MAX_PATH];
            GetModuleFileNameW(nullptr, exePath, MAX_PATH);
            g_configPath = exePath;
            size_t pos = g_configPath.find_last_of(L"\\/");
            if (pos != std::wstring::npos) {
                g_configPath = g_configPath.substr(0, pos + 1);
            }
            g_configPath += L"MediaAccess.ini";
        }
    } else {
        // Portable mode: use exe directory
        wchar_t exePath[MAX_PATH];
        GetModuleFileNameW(nullptr, exePath, MAX_PATH);
        g_configPath = exePath;
        size_t pos = g_configPath.find_last_of(L"\\/");
        if (pos != std::wstring::npos) {
            g_configPath = g_configPath.substr(0, pos + 1);
        }
        g_configPath += L"MediaAccess.ini";
    }
}

// Load settings from INI file
void LoadSettings() {
    InitConfigPath();

    // Load device name (empty means default device)
    wchar_t deviceName[256] = {0};
    GetPrivateProfileStringW(L"Playback", L"DeviceName", L"", deviceName, 256, g_configPath.c_str());
    g_selectedDeviceName = deviceName;
    g_selectedDevice = -1;  // Will be resolved by name in InitBass

    g_rewindOnPauseMs = GetPrivateProfileIntW(L"Playback", L"RewindOnPauseMs", 0, g_configPath.c_str());
    if (g_rewindOnPauseMs < 0) g_rewindOnPauseMs = 0;

    g_allowAmplify = GetPrivateProfileIntW(L"Playback", L"AllowAmplify", 0, g_configPath.c_str()) != 0;
    g_rememberState = GetPrivateProfileIntW(L"Playback", L"RememberState", 0, g_configPath.c_str()) != 0;
    g_rememberPosMinutes = GetPrivateProfileIntW(L"Playback", L"RememberPosMinutes", 0, g_configPath.c_str());
    g_historyLimit = GetPrivateProfileIntW(L"Playback", L"HistoryLimit", 50, g_configPath.c_str());
    if (g_historyLimit < 1)  g_historyLimit = 1;
    if (g_historyLimit > 50) g_historyLimit = 50;   // v2.11 — hard maximum 50
    g_bringToFront = GetPrivateProfileIntW(L"Playback", L"BringToFront", 1, g_configPath.c_str()) != 0;
    g_minimizeToTray = GetPrivateProfileIntW(L"Playback", L"MinimizeToTray", 1, g_configPath.c_str()) != 0;
    g_loadFolder = GetPrivateProfileIntW(L"Playback", L"LoadFolder", 0, g_configPath.c_str()) != 0;
    // v2.75 (issue #17) — last folders used by Open and Add Folder
    {
        wchar_t lf[MAX_PATH] = {0};
        GetPrivateProfileStringW(L"Playback", L"LastOpenFolder", L"", lf, MAX_PATH, g_configPath.c_str());
        g_lastOpenFolder = lf;
        GetPrivateProfileStringW(L"Playback", L"LastAddFolder", L"", lf, MAX_PATH, g_configPath.c_str());
        g_lastAddFolder = lf;
    }
    g_registerFileTypes = GetPrivateProfileIntW(L"Playback", L"RegisterFileTypes", 0, g_configPath.c_str()) != 0;
    g_volumeStep = GetPrivateProfileIntW(L"Playback", L"VolumeStep", 2, g_configPath.c_str()) / 100.0f;
    if (g_volumeStep < 0.01f) g_volumeStep = 0.01f;
    if (g_volumeStep > 0.25f) g_volumeStep = 0.25f;
    g_showTitleInWindow = GetPrivateProfileIntW(L"Playback", L"ShowTitleInWindow", 1, g_configPath.c_str()) != 0;
    g_volume = GetPrivateProfileIntW(L"Playback", L"Volume", 100, g_configPath.c_str()) / 100.0f;

    // Clamp volume
    float maxVol = g_allowAmplify ? MAX_VOLUME_AMPLIFY : MAX_VOLUME_NORMAL;
    if (g_volume < 0.0f) g_volume = 0.0f;
    if (g_volume > maxVol) g_volume = maxVol;

    // Load stream effect values (pitch, tempo, rate)
    wchar_t buf[32] = {0};
    GetPrivateProfileStringW(L"Playback", L"Pitch", L"0", buf, 32, g_configPath.c_str());
    g_pitch = static_cast<float>(_wtof(buf));
    if (g_pitch < -12.0f) g_pitch = -12.0f;
    if (g_pitch > 12.0f) g_pitch = 12.0f;

    GetPrivateProfileStringW(L"Playback", L"Tempo", L"0", buf, 32, g_configPath.c_str());
    g_tempo = static_cast<float>(_wtof(buf));
    if (g_tempo < -75.0f) g_tempo = -75.0f;
    if (g_tempo > 200.0f) g_tempo = 200.0f;

    GetPrivateProfileStringW(L"Playback", L"Rate", L"1.0", buf, 32, g_configPath.c_str());
    g_rate = static_cast<float>(_wtof(buf));
    if (g_rate < 0.25f) g_rate = 0.25f;
    if (g_rate > 4.0f) g_rate = 4.0f;

    // Load advanced settings (buffer)
    g_bufferSize = GetPrivateProfileIntW(L"Advanced", L"BufferSize", 500, g_configPath.c_str());
    if (g_bufferSize < 100) g_bufferSize = 100;
    if (g_bufferSize > 5000) g_bufferSize = 5000;

    g_updatePeriod = GetPrivateProfileIntW(L"Advanced", L"UpdatePeriod", 100, g_configPath.c_str());
    if (g_updatePeriod < 5) g_updatePeriod = 5;
    if (g_updatePeriod > 500) g_updatePeriod = 500;

    g_tempoAlgorithm = GetPrivateProfileIntW(L"Advanced", L"TempoAlgorithm", 0, g_configPath.c_str());
    if (g_tempoAlgorithm < 0) g_tempoAlgorithm = 0;
    if (g_tempoAlgorithm >= static_cast<int>(TempoAlgorithm::COUNT)) g_tempoAlgorithm = 0;

    g_legacyVolume = GetPrivateProfileIntW(L"Advanced", L"LegacyVolume", 0, g_configPath.c_str()) != 0;
    g_disableBatchDelay = GetPrivateProfileIntW(L"Advanced", L"DisableBatchDelay", 0, g_configPath.c_str()) != 0;

    // Load SoundTouch settings
    g_stAntiAliasFilter = GetPrivateProfileIntW(L"SoundTouch", L"AntiAliasFilter", 1, g_configPath.c_str()) != 0;
    g_stAAFilterLength = GetPrivateProfileIntW(L"SoundTouch", L"AAFilterLength", 32, g_configPath.c_str());
    if (g_stAAFilterLength < 8) g_stAAFilterLength = 8;
    if (g_stAAFilterLength > 128) g_stAAFilterLength = 128;
    g_stQuickAlgorithm = GetPrivateProfileIntW(L"SoundTouch", L"QuickAlgorithm", 0, g_configPath.c_str()) != 0;
    g_stSequenceMs = GetPrivateProfileIntW(L"SoundTouch", L"SequenceMs", 82, g_configPath.c_str());
    if (g_stSequenceMs < 0) g_stSequenceMs = 0;
    if (g_stSequenceMs > 200) g_stSequenceMs = 200;
    g_stSeekWindowMs = GetPrivateProfileIntW(L"SoundTouch", L"SeekWindowMs", 28, g_configPath.c_str());
    if (g_stSeekWindowMs < 0) g_stSeekWindowMs = 0;
    if (g_stSeekWindowMs > 100) g_stSeekWindowMs = 100;
    g_stOverlapMs = GetPrivateProfileIntW(L"SoundTouch", L"OverlapMs", 8, g_configPath.c_str());
    if (g_stOverlapMs < 0) g_stOverlapMs = 0;
    if (g_stOverlapMs > 50) g_stOverlapMs = 50;
    g_stPreventClick = GetPrivateProfileIntW(L"SoundTouch", L"PreventClick", 0, g_configPath.c_str()) != 0;
    g_stAlgorithm = GetPrivateProfileIntW(L"SoundTouch", L"Algorithm", 1, g_configPath.c_str());
    if (g_stAlgorithm < 0) g_stAlgorithm = 0;
    if (g_stAlgorithm > 2) g_stAlgorithm = 2;

    // Load Speedy settings
    g_speedyNonlinear = GetPrivateProfileIntW(L"Speedy", L"NonlinearSpeedup", 1, g_configPath.c_str()) != 0;

    // Load Signalsmith Stretch settings
    g_ssPreset = GetPrivateProfileIntW(L"Signalsmith", L"Preset", 0, g_configPath.c_str());
    if (g_ssPreset < 0) g_ssPreset = 0;
    if (g_ssPreset > 1) g_ssPreset = 1;
    g_ssTonalityLimit = GetPrivateProfileIntW(L"Signalsmith", L"TonalityLimit", 0, g_configPath.c_str());
    if (g_ssTonalityLimit < 0) g_ssTonalityLimit = 0;
    if (g_ssTonalityLimit > 20000) g_ssTonalityLimit = 20000;

    // Load reverb algorithm (0=Off, 1=Freeverb, 2=DX8, 3=I3DL2)
    g_reverbAlgorithm = GetPrivateProfileIntW(L"Effects", L"ReverbAlgorithm", 0, g_configPath.c_str());
    if (g_reverbAlgorithm < 0) g_reverbAlgorithm = 0;
    if (g_reverbAlgorithm > 3) g_reverbAlgorithm = 3;

    // Load MIDI settings
    wchar_t midiBuf[MAX_PATH] = {0};
    GetPrivateProfileStringW(L"MIDI", L"SoundFont", L"", midiBuf, MAX_PATH, g_configPath.c_str());
    g_midiSoundFont = midiBuf;
    g_midiMaxVoices = GetPrivateProfileIntW(L"MIDI", L"MaxVoices", 128, g_configPath.c_str());
    if (g_midiMaxVoices < 1) g_midiMaxVoices = 1;
    if (g_midiMaxVoices > 1000) g_midiMaxVoices = 1000;
    g_midiSincInterp = GetPrivateProfileIntW(L"MIDI", L"SincInterp", 0, g_configPath.c_str()) != 0;

    // EQ frequencies loaded using string conversion (GetPrivateProfileFloatW defined later)
    wchar_t eqBuf[32];
    GetPrivateProfileStringW(L"Advanced", L"EQBassFreq", L"50", eqBuf, 32, g_configPath.c_str());
    g_eqBassFreq = static_cast<float>(_wtof(eqBuf));
    GetPrivateProfileStringW(L"Advanced", L"EQMidFreq", L"1000", eqBuf, 32, g_configPath.c_str());
    g_eqMidFreq = static_cast<float>(_wtof(eqBuf));
    GetPrivateProfileStringW(L"Advanced", L"EQTrebleFreq", L"12000", eqBuf, 32, g_configPath.c_str());
    g_eqTrebleFreq = static_cast<float>(_wtof(eqBuf));

    // Auto-detect yt-dlp.exe. We ignore any saved [YouTube] YtdlpPath
    // because yt-dlp is now bundled & auto-updated; the UI no longer exposes
    // a path field, so respecting an old INI value would just trap users on
    // a stale install. Detection order:
    //   1. %LOCALAPPDATA%\MediaAccess\yt-dlp.exe (auto-updated copy)
    //   2. <app>\lib\yt-dlp.exe (bundled fallback)
    //   3. <app>\yt-dlp.exe
    //   4. system PATH
    //
    // m4 (v2.03 — security trade-off, documented deliberately): unlike
    // GetFfmpegLocation() in youtube.cpp, which is BUNDLED-FIRST (the
    // user-writable copy can never shadow the bundled binary), this resolver is
    // LOCALAPPDATA-FIRST *on purpose*. %LOCALAPPDATA%\MediaAccess\yt-dlp.exe is
    // the destination the in-app updater (ytdlp_updater.cpp) writes to, and
    // YouTube routinely breaks the bundled yt-dlp within weeks as the site
    // changes — so the freshly auto-updated copy MUST win, or YouTube stops
    // working until the next app release. The accepted risk is low and
    // same-user: %LOCALAPPDATA% is per-user and only writable by that same user
    // (or an attacker who already has the user's token, at which point the box is
    // already lost). We do NOT swap to bundled-first here because that would
    // silently disable the auto-update mechanism (the stale bundled copy would
    // always be picked, masking every update). If a hardening pass ever wants
    // bundled-first, it must also teach the updater to overwrite the BUNDLED copy
    // (needs elevation) or add a freshness comparison — out of scope here.
    wchar_t ytBuf[512] = {0};
    std::wstring ytdlpPath;
    wchar_t exePath[MAX_PATH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    wchar_t* lastSlash = wcsrchr(exePath, L'\\');
    std::wstring appDir;
    if (lastSlash) { *(lastSlash + 1) = L'\0'; appDir = exePath; }

    // Build %LOCALAPPDATA%\MediaAccess\yt-dlp.exe
    wchar_t localAppData[MAX_PATH] = {0};
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, localAppData);
    std::wstring localCopy = std::wstring(localAppData) + L"\\MediaAccess\\yt-dlp.exe";

    // v2.72 — repair a half-done swap, install a verified pending build, and
    // seed the local copy from lib\ so the path never changes at run time.
    YtdlpPrepareAtStartup(appDir);

    std::wstring candidates[] = {
        localCopy,
        appDir + L"lib\\yt-dlp.exe",
        appDir + L"yt-dlp.exe",
    };
    for (const auto& candidate : candidates) {
        if (PathFileExistsW(candidate.c_str())) {
            ytdlpPath = candidate;
            break;
        }
    }
    if (ytdlpPath.empty()) {
        // SECURITY: enable safe-search before the PATH fallback so the current
        // working directory is searched AFTER the system dirs, closing the
        // binary-planting hole where a malicious "yt-dlp.exe" in the launch
        // folder could be picked up. The bundled copies above should always
        // win; this only fires on a broken install.
        SetSearchPathMode(BASE_SEARCH_PATH_ENABLE_SAFE_SEARCHMODE |
                          BASE_SEARCH_PATH_PERMANENT);
        wchar_t found[MAX_PATH] = {0};
        if (SearchPathW(nullptr, L"yt-dlp.exe", L".exe", MAX_PATH, found, nullptr) > 0) {
            ytdlpPath = found;
        }
    }
    SetYtdlpPath(ytdlpPath);

    GetPrivateProfileStringW(L"YouTube", L"ApiKey", L"", ytBuf, 512, g_configPath.c_str());
    g_ytApiKey = ytBuf;
    // v1.71 — user-chosen download folder for permanent YouTube downloads.
    // Empty (the upgrade default for everyone who installed before v1.71) keeps
    // the historical Downloads\MediaAccess\YouTube behavior via the legacy
    // fallback inside youtube.cpp's GetDownloadsTargetDir().
    wchar_t ytDlBuf[MAX_PATH] = {0};
    GetPrivateProfileStringW(L"YouTube", L"DownloadPath", L"", ytDlBuf, MAX_PATH, g_configPath.c_str());
    g_ytDownloadPath = ytDlBuf;

    // v2.69 - folder where playlists are saved. Empty = <download root>\Playlist,
    // resolved at use time by GetPlaylistsDir() so it follows the download folder.
    wchar_t plBuf[MAX_PATH] = {0};
    GetPrivateProfileStringW(L"Playlist", L"Folder", L"", plBuf, MAX_PATH, g_configPath.c_str());
    g_playlistFolder = plBuf;

    g_playlistSpacePlayPause =
        GetPrivateProfileIntW(L"Playlist", L"SpacePlayPause", 1, g_configPath.c_str()) != 0;

    // v2.69 — saved playlists offered by the manager's picker. Capped at 50:
    // this is a shortlist the user curates, not a history.
    g_playlistRegistry.clear();
    for (int i = 0; i < 50; i++) {
        wchar_t key[32];
        swprintf(key, 32, L"Recent%d", i);
        wchar_t buf[MAX_PATH] = {0};
        GetPrivateProfileStringW(L"Playlist", key, L"", buf, MAX_PATH, g_configPath.c_str());
        if (buf[0] == 0) break;
        g_playlistRegistry.push_back(buf);
    }

    // Load downloads settings
    wchar_t dlBuf[512] = {0};
    GetPrivateProfileStringW(L"Downloads", L"Path", L"", dlBuf, 512, g_configPath.c_str());
    g_downloadPath = dlBuf;
    g_downloadOrganizeByFeed = GetPrivateProfileIntW(L"Downloads", L"OrganizeByFeed", 0, g_configPath.c_str()) != 0;
    // v2.74 — download-finished sounds
    g_downloadSoundOnFinish = GetPrivateProfileIntW(L"Downloads", L"SoundOnFinish", 0, g_configPath.c_str()) != 0;
    {
        wchar_t sb[MAX_PATH] = {0};
        GetPrivateProfileStringW(L"Downloads", L"SoundSuccess", L"", sb, MAX_PATH, g_configPath.c_str());
        g_downloadSoundSuccess = sb;
        GetPrivateProfileStringW(L"Downloads", L"SoundFailure", L"", sb, MAX_PATH, g_configPath.c_str());
        g_downloadSoundFailure = sb;
    }

    // Load recording settings
    wchar_t recBuf[512] = {0};
    GetPrivateProfileStringW(L"Recording", L"Path", L"", recBuf, 512, g_configPath.c_str());
    g_recordPath = recBuf;
    GetPrivateProfileStringW(L"Recording", L"Template", L"%Y-%m-%d_%H-%M-%S", recBuf, 512, g_configPath.c_str());
    g_recordTemplate = recBuf;
    g_recordFormat = GetPrivateProfileIntW(L"Recording", L"Format", 0, g_configPath.c_str());
    if (g_recordFormat < 0) g_recordFormat = 0;
    if (g_recordFormat > 3) g_recordFormat = 3;
    g_recordBitrate = GetPrivateProfileIntW(L"Recording", L"Bitrate", 192, g_configPath.c_str());
    // v1.94 — recording source: 0 = MediaAccess output (legacy), 1 = system.
    g_recordSource = GetPrivateProfileIntW(L"Recording", L"Source", 0, g_configPath.c_str());
    if (g_recordSource != 0 && g_recordSource != 1) g_recordSource = 0;
    // System loopback device: -1 = auto (follow active output). GetPrivateProfileIntW
    // returns an unsigned value, so -1 cannot be stored directly. We persist the
    // index OFFSET BY +1 (auto -> 0, device N -> N+1) and decode here, which keeps
    // every stored value non-negative and round-trips robustly.
    {
        UINT stored = (UINT)GetPrivateProfileIntW(L"Recording", L"SystemDevice", 0, g_configPath.c_str());
        g_systemRecordDevice = (int)stored - 1;       // 0 -> -1 (auto)
        if (g_systemRecordDevice < -1) g_systemRecordDevice = -1;
    }

    // Load speech settings
    g_speechTrackChange = GetPrivateProfileIntW(L"Speech", L"TrackChange", 1, g_configPath.c_str()) != 0;
    g_speechVolume = GetPrivateProfileIntW(L"Speech", L"Volume", 1, g_configPath.c_str()) != 0;
    g_speechSeekPosition = GetPrivateProfileIntW(L"Speech", L"AnnounceSeekPosition", 1, g_configPath.c_str()) != 0;  // v1.65
    g_speakSubtitles = GetPrivateProfileIntW(L"Speech", L"SpeakSubtitles", 0, g_configPath.c_str()) != 0;  // v1.81
    g_subtitleUseEdgeVoice = GetPrivateProfileIntW(L"Speech", L"SubtitleEdge", 0, g_configPath.c_str()) != 0;
    {
        wchar_t buf[128] = {0};
        GetPrivateProfileStringW(L"Speech", L"SubtitleEdgeVoice", L"", buf, 128, g_configPath.c_str());
        g_subtitleEdgeVoice = buf;
    }
    g_subtitleDuckLevel = GetPrivateProfileIntW(L"Speech", L"SubtitleDuck", 30, g_configPath.c_str()) / 100.0;
    if (g_subtitleDuckLevel < 0.0)      g_subtitleDuckLevel = 0.0;   // v2.44 — clamp a hand-edited INI
    else if (g_subtitleDuckLevel > 1.0) g_subtitleDuckLevel = 1.0;   // (SubtitleDuck=500 would over-amplify)
    // v2.52 — subtitle voice volume (percent; 25..150)
    g_subtitleVoiceVolume = GetPrivateProfileIntW(L"Speech", L"SubtitleVoiceVolume", 100, g_configPath.c_str()) / 100.0f;
    if (g_subtitleVoiceVolume < 0.0f)      g_subtitleVoiceVolume = 0.0f;
    else if (g_subtitleVoiceVolume > 2.0f) g_subtitleVoiceVolume = 2.0f;
    {
        wchar_t rb[16] = {0};   // string read so a negative rate parses correctly
        GetPrivateProfileStringW(L"Speech", L"SubtitleEdgeRate", L"0", rb, 16, g_configPath.c_str());
        g_subtitleEdgeRate = _wtoi(rb);
        if (g_subtitleEdgeRate < -50)       g_subtitleEdgeRate = -50;   // clamp a hand-edited INI
        else if (g_subtitleEdgeRate > 100)  g_subtitleEdgeRate = 100;
    }
    g_speechEffect = GetPrivateProfileIntW(L"Speech", L"Effect", 1, g_configPath.c_str()) != 0;
    g_speechYTHybrid = GetPrivateProfileIntW(L"Speech", L"YTHybrid", 1, g_configPath.c_str()) != 0;

    // Load shuffle and auto-advance settings
    g_shuffle = GetPrivateProfileIntW(L"Playback", L"Shuffle", 0, g_configPath.c_str()) != 0;
    g_autoAdvance = GetPrivateProfileIntW(L"Playback", L"AutoAdvance", 1, g_configPath.c_str()) != 0;
    g_repeatMode = GetPrivateProfileIntW(L"Playback", L"RepeatMode", 0, g_configPath.c_str());
    if (g_repeatMode < 0 || g_repeatMode > 2) g_repeatMode = 0;

    // Crossfade
    g_crossfadeEnabled = GetPrivateProfileIntW(L"Crossfade", L"Enabled", 0, g_configPath.c_str()) != 0;
    g_crossfadeSeconds = GetPrivateProfileIntW(L"Crossfade", L"Seconds", 6, g_configPath.c_str());
    if (g_crossfadeSeconds < 1) g_crossfadeSeconds = 1;
    else if (g_crossfadeSeconds > 15) g_crossfadeSeconds = 15;
    g_crossfadeShape = GetPrivateProfileIntW(L"Crossfade", L"Shape", 0, g_configPath.c_str());
    if (g_crossfadeShape < 0 || g_crossfadeShape > 1) g_crossfadeShape = 0;
    g_crossfadeSkipSilence = GetPrivateProfileIntW(L"Crossfade", L"SkipSilence", 1, g_configPath.c_str()) != 0;
    g_crossfadeSilenceDb = GetPrivateProfileIntW(L"Crossfade", L"SilenceDb", -50, g_configPath.c_str());
    if (g_crossfadeSilenceDb > -40 || g_crossfadeSilenceDb < -70) g_crossfadeSilenceDb = -50;
    g_crossfadeAlbumGapless = GetPrivateProfileIntW(L"Crossfade", L"AlbumNoFade", 1, g_configPath.c_str()) != 0;
    g_crossfadeNormalize = GetPrivateProfileIntW(L"Crossfade", L"Normalize", 0, g_configPath.c_str());
    if (g_crossfadeNormalize < 0 || g_crossfadeNormalize > 2) g_crossfadeNormalize = 0;
    g_crossfadePreampDb = GetPrivateProfileIntW(L"Crossfade", L"PreampDb", 0, g_configPath.c_str());
    if (g_crossfadePreampDb < -6 || g_crossfadePreampDb > 6) g_crossfadePreampDb = 0;
    g_crossfadeGestureMs = GetPrivateProfileIntW(L"Crossfade", L"GestureMs", 500, g_configPath.c_str());
    if (g_crossfadeGestureMs < 0 || g_crossfadeGestureMs > 2000) g_crossfadeGestureMs = 500;
    g_playlistFollowPlayback = GetPrivateProfileIntW(L"Playback", L"PlaylistFollow", 1, g_configPath.c_str()) != 0;
    g_checkForUpdates = GetPrivateProfileIntW(L"Playback", L"CheckForUpdates", 1, g_configPath.c_str()) != 0;
    g_autoFollowDevice = GetPrivateProfileIntW(L"Playback", L"AutoFollowDevice", 1, g_configPath.c_str()) != 0;  // v2.32
    g_allowMultipleInstances = GetPrivateProfileIntW(L"Playback", L"AllowMultipleInstances", 0, g_configPath.c_str()) != 0;
    g_bookSkipMask = (uint32_t)GetPrivateProfileIntW(L"Books", L"SkipMask", 0, g_configPath.c_str());
    // v2.48 — book reading via Edge neural voice (independent of subtitle Edge).
    g_bookUseEdgeVoice = GetPrivateProfileIntW(L"Books", L"BookEdge", 0, g_configPath.c_str()) != 0;
    {
        wchar_t buf[128] = {0};
        GetPrivateProfileStringW(L"Books", L"BookEdgeVoice", L"", buf, 128, g_configPath.c_str());
        g_bookEdgeVoice = buf;
    }
    {
        wchar_t rb[16] = {0};   // string read so a negative rate parses correctly
        GetPrivateProfileStringW(L"Books", L"BookEdgeRate", L"0", rb, 16, g_configPath.c_str());
        g_bookEdgeRate = _wtoi(rb);
        if (g_bookEdgeRate < -50)       g_bookEdgeRate = -50;   // clamp a hand-edited INI
        else if (g_bookEdgeRate > 100)  g_bookEdgeRate = 100;
    }
    g_announceTrackOnFocus = GetPrivateProfileIntW(L"Playback", L"AnnounceTrackOnFocus", 1, g_configPath.c_str()) != 0;
    LoadAudioSlots();  // v1.63 — [AudioSlots] Slot1..Slot10

    // Load seek settings
    g_seekEnabled[0] = GetPrivateProfileIntW(L"Movement", L"Seek1s", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[1] = GetPrivateProfileIntW(L"Movement", L"Seek5s", 1, g_configPath.c_str()) != 0;
    g_seekEnabled[2] = GetPrivateProfileIntW(L"Movement", L"Seek10s", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[3] = GetPrivateProfileIntW(L"Movement", L"Seek30s", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[4] = GetPrivateProfileIntW(L"Movement", L"Seek1m", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[5] = GetPrivateProfileIntW(L"Movement", L"Seek5m", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[6] = GetPrivateProfileIntW(L"Movement", L"Seek10m", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[7] = GetPrivateProfileIntW(L"Movement", L"Seek30m", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[8] = GetPrivateProfileIntW(L"Movement", L"Seek1h", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[9] = GetPrivateProfileIntW(L"Movement", L"Seek1t", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[10] = GetPrivateProfileIntW(L"Movement", L"Seek5t", 0, g_configPath.c_str()) != 0;
    g_seekEnabled[11] = GetPrivateProfileIntW(L"Movement", L"Seek10t", 0, g_configPath.c_str()) != 0;
    g_chapterSeekEnabled = GetPrivateProfileIntW(L"Movement", L"ChapterSeek", 1, g_configPath.c_str()) != 0;
    // v1.83 — Subtitle seek cycle unit (default on); only active when MPV is playing.
    g_subtitleSeekEnabled = GetPrivateProfileIntW(L"Movement", L"Seek_Subtitle", 1, g_configPath.c_str()) != 0;
    g_currentSeekIndex = GetPrivateProfileIntW(L"Movement", L"CurrentSeek", 1, g_configPath.c_str());

    // Validate current seek index
    if (g_currentSeekIndex < 0 || g_currentSeekIndex >= g_seekAmountCount || !g_seekEnabled[g_currentSeekIndex]) {
        // Find first enabled seek amount
        g_currentSeekIndex = 1;  // Default to 5s
        for (int i = 0; i < g_seekAmountCount; i++) {
            if (g_seekEnabled[i]) {
                g_currentSeekIndex = i;
                break;
            }
        }
    }

    // Load effect settings
    g_effectEnabled[0] = GetPrivateProfileIntW(L"Effects", L"Volume", 1, g_configPath.c_str()) != 0;  // Volume enabled by default
    g_effectEnabled[1] = GetPrivateProfileIntW(L"Effects", L"Pitch", 0, g_configPath.c_str()) != 0;
    g_effectEnabled[2] = GetPrivateProfileIntW(L"Effects", L"Tempo", 0, g_configPath.c_str()) != 0;
    g_effectEnabled[3] = GetPrivateProfileIntW(L"Effects", L"Rate", 0, g_configPath.c_str()) != 0;
    g_currentEffectIndex = GetPrivateProfileIntW(L"Effects", L"CurrentEffect", 0, g_configPath.c_str());
    g_rateStepMode = GetPrivateProfileIntW(L"Effects", L"RateStepMode", 0, g_configPath.c_str());
    if (g_rateStepMode < 0 || g_rateStepMode > 1) g_rateStepMode = 0;

    // Validate current effect index
    if (g_currentEffectIndex < 0 || g_currentEffectIndex >= 4 || !g_effectEnabled[g_currentEffectIndex]) {
        // Find first enabled effect
        g_currentEffectIndex = 0;  // Default to volume
        for (int i = 0; i < 4; i++) {
            if (g_effectEnabled[i]) {
                g_currentEffectIndex = i;
                break;
            }
        }
    }

    // Note: DSP effect enabled states are loaded in LoadDSPSettings() after InitEffects()

    // Video settings
    s_hwdecEnabled = GetPrivateProfileIntW(L"Video", L"HardwareDecoding", 1, g_configPath.c_str()) != 0;
    wchar_t voBuf[64] = {0};
    GetPrivateProfileStringW(L"Video", L"VideoOutput", L"gpu", voBuf, 64, g_configPath.c_str());
    s_videoOutput = voBuf;
    // YouTube video mode
    SetYouTubeVideoMode(GetPrivateProfileIntW(L"YouTube", L"VideoMode", 0, g_configPath.c_str()) != 0);
    g_clearYtCacheOnExit = GetPrivateProfileIntW(L"YouTube", L"ClearCacheOnExit", 0, g_configPath.c_str()) != 0;
    g_ytCacheLimitMB = GetPrivateProfileIntW(L"YouTube", L"CacheLimitMB", 0, g_configPath.c_str());
    if (g_ytCacheLimitMB < 0) g_ytCacheLimitMB = 0;
    // v2.73 — YouTube subtitles: read aloud / shown on the picture. Before
    // 2.73 one box (FetchCaptions) did both, and reading also needed "Speak
    // subtitles": derive the two new values from those when absent, so nobody
    // loses their setting.
    {
        int speak = GetPrivateProfileIntW(L"YouTube", L"CaptionsSpeak", -1, g_configPath.c_str());
        int show  = GetPrivateProfileIntW(L"YouTube", L"CaptionsShow", -1, g_configPath.c_str());
        bool legacy = GetPrivateProfileIntW(L"YouTube", L"FetchCaptions", 0, g_configPath.c_str()) != 0;
        g_ytCaptionsSpeak = (speak >= 0) ? (speak != 0) : (legacy && g_speakSubtitles);
        g_ytCaptionsShow  = (show  >= 0) ? (show  != 0) : legacy;
    }
    // v2.61 — YouTube autoplay next result (default off)
    g_ytAutoplayNext = GetPrivateProfileIntW(L"YouTube", L"AutoplayNext", 0, g_configPath.c_str()) != 0;
    // v2.71 — YouTube video quality (max stream height, 0 = best). Unknown -> 1080.
    g_ytVideoQuality = GetPrivateProfileIntW(L"YouTube", L"VideoQuality", 1080, g_configPath.c_str());
    if (g_ytVideoQuality != 0 && g_ytVideoQuality != 1080 &&
        g_ytVideoQuality != 720 && g_ytVideoQuality != 480) {
        g_ytVideoQuality = 1080;
    }
    {
        wchar_t capLang[64] = {0};
        GetPrivateProfileStringW(L"YouTube", L"CaptionLang", L"", capLang, 64, g_configPath.c_str());
        g_ytCaptionLang = capLang;
    }

    // Language: load saved setting, or auto-detect from Windows on first run.
    // Note: InitTranslations() must have been called before this so SetLanguage()
    // can apply the chosen language to subsequently-localized UI.
    {
        wchar_t langBuf[8] = {0};
        GetPrivateProfileStringW(L"General", L"Language", L"", langBuf, 8, g_configPath.c_str());
        if (langBuf[0] == L'\0') {
            // First run: auto-detect from Windows UI language.
            g_language = DetectSystemLanguage();
        } else {
            char utf8[8] = {0};
            WideCharToMultiByte(CP_UTF8, 0, langBuf, -1, utf8, 8, nullptr, nullptr);
            g_language = utf8;
        }
        SetLanguage(g_language.c_str());
    }
}

// Helper to read float from INI with default
static float GetPrivateProfileFloatW(const wchar_t* section, const wchar_t* key, float defaultVal, const wchar_t* path) {
    wchar_t buf[32] = {0};
    GetPrivateProfileStringW(section, key, L"", buf, 32, path);
    if (buf[0] == L'\0') return defaultVal;
    return static_cast<float>(_wtof(buf));
}

// Load DSP effect settings (call after InitEffects)
void LoadDSPSettings() {
    // Load DSP effect enabled states
    EnableDSPEffect(DSPEffectType::Reverb, GetPrivateProfileIntW(L"DSPEffects", L"Reverb", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::Echo, GetPrivateProfileIntW(L"DSPEffects", L"Echo", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::EQ, GetPrivateProfileIntW(L"DSPEffects", L"EQ", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::Compressor, GetPrivateProfileIntW(L"DSPEffects", L"Compressor", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::StereoWidth, GetPrivateProfileIntW(L"DSPEffects", L"StereoWidth", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::CenterCancel, GetPrivateProfileIntW(L"DSPEffects", L"CenterCancel", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::Convolution, GetPrivateProfileIntW(L"DSPEffects", L"Convolution", 0, g_configPath.c_str()) != 0);
    EnableDSPEffect(DSPEffectType::SpatialAudio, GetPrivateProfileIntW(L"DSPEffects", L"SpatialAudio", 0, g_configPath.c_str()) != 0);

    // Load convolution IR path
    {
        wchar_t irPath[MAX_PATH] = {0};
        GetPrivateProfileStringW(L"DSPEffects", L"ConvolutionIR", L"", irPath, MAX_PATH, g_configPath.c_str());
        g_convolutionIRPath = irPath;
        if (!g_convolutionIRPath.empty()) {
            ConvolutionReverb* conv = GetConvolutionReverb();
            if (conv) {
                conv->LoadIR(g_convolutionIRPath.c_str());
            }
        }
    }

    // Load DSP parameter values (use GetParamDef for defaults)
    const ParamDef* def;

    def = GetParamDef(ParamId::ReverbMix);
    SetParamValue(ParamId::ReverbMix, GetPrivateProfileFloatW(L"DSPParams", L"ReverbMix", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::ReverbRoom);
    SetParamValue(ParamId::ReverbRoom, GetPrivateProfileFloatW(L"DSPParams", L"ReverbRoom", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::ReverbDamp);
    SetParamValue(ParamId::ReverbDamp, GetPrivateProfileFloatW(L"DSPParams", L"ReverbDamp", def->defaultValue, g_configPath.c_str()));

    // DX8 Reverb parameters
    def = GetParamDef(ParamId::DX8ReverbTime);
    SetParamValue(ParamId::DX8ReverbTime, GetPrivateProfileFloatW(L"DSPParams", L"DX8ReverbTime", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::DX8ReverbHFRatio);
    SetParamValue(ParamId::DX8ReverbHFRatio, GetPrivateProfileFloatW(L"DSPParams", L"DX8ReverbHFRatio", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::DX8ReverbMix);
    SetParamValue(ParamId::DX8ReverbMix, GetPrivateProfileFloatW(L"DSPParams", L"DX8ReverbMix", def->defaultValue, g_configPath.c_str()));

    // I3DL2 Reverb parameters
    def = GetParamDef(ParamId::I3DL2Room);
    SetParamValue(ParamId::I3DL2Room, GetPrivateProfileFloatW(L"DSPParams", L"I3DL2Room", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::I3DL2DecayTime);
    SetParamValue(ParamId::I3DL2DecayTime, GetPrivateProfileFloatW(L"DSPParams", L"I3DL2DecayTime", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::I3DL2Diffusion);
    SetParamValue(ParamId::I3DL2Diffusion, GetPrivateProfileFloatW(L"DSPParams", L"I3DL2Diffusion", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::I3DL2Density);
    SetParamValue(ParamId::I3DL2Density, GetPrivateProfileFloatW(L"DSPParams", L"I3DL2Density", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::EchoDelay);
    SetParamValue(ParamId::EchoDelay, GetPrivateProfileFloatW(L"DSPParams", L"EchoDelay", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::EchoFeedback);
    SetParamValue(ParamId::EchoFeedback, GetPrivateProfileFloatW(L"DSPParams", L"EchoFeedback", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::EchoMix);
    SetParamValue(ParamId::EchoMix, GetPrivateProfileFloatW(L"DSPParams", L"EchoMix", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::EQPreamp);
    SetParamValue(ParamId::EQPreamp, GetPrivateProfileFloatW(L"DSPParams", L"EQPreamp", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::EQBass);
    SetParamValue(ParamId::EQBass, GetPrivateProfileFloatW(L"DSPParams", L"EQBass", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::EQMid);
    SetParamValue(ParamId::EQMid, GetPrivateProfileFloatW(L"DSPParams", L"EQMid", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::EQTreble);
    SetParamValue(ParamId::EQTreble, GetPrivateProfileFloatW(L"DSPParams", L"EQTreble", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::CompThreshold);
    SetParamValue(ParamId::CompThreshold, GetPrivateProfileFloatW(L"DSPParams", L"CompThreshold", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::CompRatio);
    SetParamValue(ParamId::CompRatio, GetPrivateProfileFloatW(L"DSPParams", L"CompRatio", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::CompAttack);
    SetParamValue(ParamId::CompAttack, GetPrivateProfileFloatW(L"DSPParams", L"CompAttack", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::CompRelease);
    SetParamValue(ParamId::CompRelease, GetPrivateProfileFloatW(L"DSPParams", L"CompRelease", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::CompGain);
    SetParamValue(ParamId::CompGain, GetPrivateProfileFloatW(L"DSPParams", L"CompGain", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::StereoWidth);
    SetParamValue(ParamId::StereoWidth, GetPrivateProfileFloatW(L"DSPParams", L"StereoWidth", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::CenterCancel);
    SetParamValue(ParamId::CenterCancel, GetPrivateProfileFloatW(L"DSPParams", L"CenterCancel", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::ConvolutionMix);
    SetParamValue(ParamId::ConvolutionMix, GetPrivateProfileFloatW(L"DSPParams", L"ConvolutionMix", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::ConvolutionGain);
    SetParamValue(ParamId::ConvolutionGain, GetPrivateProfileFloatW(L"DSPParams", L"ConvolutionGain", def->defaultValue, g_configPath.c_str()));

    def = GetParamDef(ParamId::SpatialBlend);
    SetParamValue(ParamId::SpatialBlend, GetPrivateProfileFloatW(L"DSPParams", L"SpatialBlend", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialWidth);
    SetParamValue(ParamId::SpatialWidth, GetPrivateProfileFloatW(L"DSPParams", L"SpatialWidth", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialRotation);
    SetParamValue(ParamId::SpatialRotation, GetPrivateProfileFloatW(L"DSPParams", L"SpatialRotation", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialMode);
    SetParamValue(ParamId::SpatialMode, GetPrivateProfileFloatW(L"DSPParams", L"SpatialMode", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialRearCenter);
    SetParamValue(ParamId::SpatialRearCenter, GetPrivateProfileFloatW(L"DSPParams", L"SpatialRearCenter", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialX);
    SetParamValue(ParamId::SpatialX, GetPrivateProfileFloatW(L"DSPParams", L"SpatialX", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialY);
    SetParamValue(ParamId::SpatialY, GetPrivateProfileFloatW(L"DSPParams", L"SpatialY", def->defaultValue, g_configPath.c_str()));
    def = GetParamDef(ParamId::SpatialZ);
    SetParamValue(ParamId::SpatialZ, GetPrivateProfileFloatW(L"DSPParams", L"SpatialZ", def->defaultValue, g_configPath.c_str()));

    // Load recent files
    g_recentFiles.clear();
    for (int i = 0; i < MAX_RECENT_FILES; i++) {
        wchar_t key[32];
        swprintf(key, 32, L"File%d", i);
        wchar_t path[MAX_PATH] = {0};
        GetPrivateProfileStringW(L"RecentFiles", key, L"", path, MAX_PATH, g_configPath.c_str());
        if (path[0] != L'\0') {
            g_recentFiles.push_back(path);
        }
    }
}

// Save settings to INI file
void SaveSettings() {
    wchar_t buf[32];

    // Save device name (empty for default device)
    WritePrivateProfileStringW(L"Playback", L"DeviceName", g_selectedDeviceName.c_str(), g_configPath.c_str());

    swprintf(buf, 32, L"%d", g_rewindOnPauseMs);
    WritePrivateProfileStringW(L"Playback", L"RewindOnPauseMs", buf, g_configPath.c_str());

    WritePrivateProfileStringW(L"Playback", L"AllowAmplify", g_allowAmplify ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"RememberState", g_rememberState ? L"1" : L"0", g_configPath.c_str());

    swprintf(buf, 32, L"%d", g_rememberPosMinutes);
    WritePrivateProfileStringW(L"Playback", L"RememberPosMinutes", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%d", g_historyLimit);
    WritePrivateProfileStringW(L"Playback", L"HistoryLimit", buf, g_configPath.c_str());

    WritePrivateProfileStringW(L"Playback", L"BringToFront", g_bringToFront ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"MinimizeToTray", g_minimizeToTray ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"LoadFolder", g_loadFolder ? L"1" : L"0", g_configPath.c_str());
    // v2.75 (issue #17)
    WritePrivateProfileStringW(L"Playback", L"LastOpenFolder", g_lastOpenFolder.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"LastAddFolder", g_lastAddFolder.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"RegisterFileTypes", g_registerFileTypes ? L"1" : L"0", g_configPath.c_str());

    swprintf(buf, 32, L"%d", static_cast<int>(g_volumeStep * 100 + 0.5f));
    WritePrivateProfileStringW(L"Playback", L"VolumeStep", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"ShowTitleInWindow", g_showTitleInWindow ? L"1" : L"0", g_configPath.c_str());

    swprintf(buf, 32, L"%d", static_cast<int>(g_volume * 100 + 0.5f));
    WritePrivateProfileStringW(L"Playback", L"Volume", buf, g_configPath.c_str());

    // Save stream effect values (pitch, tempo, rate)
    swprintf(buf, 32, L"%.1f", g_pitch);
    WritePrivateProfileStringW(L"Playback", L"Pitch", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.1f", g_tempo);
    WritePrivateProfileStringW(L"Playback", L"Tempo", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", g_rate);
    WritePrivateProfileStringW(L"Playback", L"Rate", buf, g_configPath.c_str());

    // Save advanced settings (buffer)
    swprintf(buf, 32, L"%d", g_bufferSize);
    WritePrivateProfileStringW(L"Advanced", L"BufferSize", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_updatePeriod);
    WritePrivateProfileStringW(L"Advanced", L"UpdatePeriod", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_tempoAlgorithm);
    WritePrivateProfileStringW(L"Advanced", L"TempoAlgorithm", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Advanced", L"LegacyVolume", g_legacyVolume ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Advanced", L"DisableBatchDelay", g_disableBatchDelay ? L"1" : L"0", g_configPath.c_str());

    // Save SoundTouch settings
    WritePrivateProfileStringW(L"SoundTouch", L"AntiAliasFilter", g_stAntiAliasFilter ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_stAAFilterLength);
    WritePrivateProfileStringW(L"SoundTouch", L"AAFilterLength", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"SoundTouch", L"QuickAlgorithm", g_stQuickAlgorithm ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_stSequenceMs);
    WritePrivateProfileStringW(L"SoundTouch", L"SequenceMs", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_stSeekWindowMs);
    WritePrivateProfileStringW(L"SoundTouch", L"SeekWindowMs", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_stOverlapMs);
    WritePrivateProfileStringW(L"SoundTouch", L"OverlapMs", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"SoundTouch", L"PreventClick", g_stPreventClick ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_stAlgorithm);
    WritePrivateProfileStringW(L"SoundTouch", L"Algorithm", buf, g_configPath.c_str());

    // Save Speedy settings
    WritePrivateProfileStringW(L"Speedy", L"NonlinearSpeedup", g_speedyNonlinear ? L"1" : L"0", g_configPath.c_str());

    // Save Signalsmith Stretch settings
    swprintf(buf, 32, L"%d", g_ssPreset);
    WritePrivateProfileStringW(L"Signalsmith", L"Preset", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_ssTonalityLimit);
    WritePrivateProfileStringW(L"Signalsmith", L"TonalityLimit", buf, g_configPath.c_str());

    // Save reverb algorithm
    swprintf(buf, 32, L"%d", g_reverbAlgorithm);
    WritePrivateProfileStringW(L"Effects", L"ReverbAlgorithm", buf, g_configPath.c_str());

    // Save MIDI settings
    WritePrivateProfileStringW(L"MIDI", L"SoundFont", g_midiSoundFont.c_str(), g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_midiMaxVoices);
    WritePrivateProfileStringW(L"MIDI", L"MaxVoices", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"MIDI", L"SincInterp", g_midiSincInterp ? L"1" : L"0", g_configPath.c_str());

    swprintf(buf, 32, L"%.1f", g_eqBassFreq);
    WritePrivateProfileStringW(L"Advanced", L"EQBassFreq", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.1f", g_eqMidFreq);
    WritePrivateProfileStringW(L"Advanced", L"EQMidFreq", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.1f", g_eqTrebleFreq);
    WritePrivateProfileStringW(L"Advanced", L"EQTrebleFreq", buf, g_configPath.c_str());

    // Save YouTube settings — YtdlpPath is no longer persisted (auto-detected
    // each run from %LOCALAPPDATA% / bundled lib / PATH).
    WritePrivateProfileStringW(L"YouTube", L"ApiKey", g_ytApiKey.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"YouTube", L"DownloadPath", g_ytDownloadPath.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Playlist", L"Folder", g_playlistFolder.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Playlist", L"SpacePlayPause",
                               g_playlistSpacePlayPause ? L"1" : L"0", g_configPath.c_str());
    // v2.69 — rewrite the whole picker list, then clear the first stale key so a
    // shortened list does not keep a trailing ghost entry.
    for (size_t i = 0; i < g_playlistRegistry.size() && i < 50; i++) {
        wchar_t key[32];
        swprintf(key, 32, L"Recent%d", (int)i);
        WritePrivateProfileStringW(L"Playlist", key, g_playlistRegistry[i].c_str(), g_configPath.c_str());
    }
    {
        wchar_t key[32];
        swprintf(key, 32, L"Recent%d", (int)g_playlistRegistry.size());
        WritePrivateProfileStringW(L"Playlist", key, nullptr, g_configPath.c_str());
    }

    // Save downloads settings
    WritePrivateProfileStringW(L"Downloads", L"Path", g_downloadPath.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Downloads", L"OrganizeByFeed", g_downloadOrganizeByFeed ? L"1" : L"0", g_configPath.c_str());
    // v2.74 — download-finished sounds
    WritePrivateProfileStringW(L"Downloads", L"SoundOnFinish", g_downloadSoundOnFinish ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Downloads", L"SoundSuccess", g_downloadSoundSuccess.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Downloads", L"SoundFailure", g_downloadSoundFailure.c_str(), g_configPath.c_str());

    // Save recording settings
    WritePrivateProfileStringW(L"Recording", L"Path", g_recordPath.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Recording", L"Template", g_recordTemplate.c_str(), g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_recordFormat);
    WritePrivateProfileStringW(L"Recording", L"Format", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_recordBitrate);
    WritePrivateProfileStringW(L"Recording", L"Bitrate", buf, g_configPath.c_str());
    // v1.94 — recording source + system device (see LoadSettings for the +1
    // offset encoding that keeps the -1 "auto" sentinel storable as unsigned).
    swprintf(buf, 32, L"%d", g_recordSource);
    WritePrivateProfileStringW(L"Recording", L"Source", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_systemRecordDevice + 1);  // -1 (auto) -> 0
    WritePrivateProfileStringW(L"Recording", L"SystemDevice", buf, g_configPath.c_str());

    // Save speech settings
    WritePrivateProfileStringW(L"Speech", L"TrackChange", g_speechTrackChange ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Speech", L"Volume", g_speechVolume ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Speech", L"AnnounceSeekPosition", g_speechSeekPosition ? L"1" : L"0", g_configPath.c_str());  // v1.65
    WritePrivateProfileStringW(L"Speech", L"SpeakSubtitles", g_speakSubtitles ? L"1" : L"0", g_configPath.c_str());  // v1.81
    WritePrivateProfileStringW(L"Speech", L"SubtitleEdge", g_subtitleUseEdgeVoice ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Speech", L"SubtitleEdgeVoice",
                               g_subtitleEdgeVoice.empty() ? nullptr : g_subtitleEdgeVoice.c_str(), g_configPath.c_str());
    {
        wchar_t db[8]; _snwprintf_s(db, _TRUNCATE, L"%d", (int)(g_subtitleDuckLevel * 100 + 0.5));
        WritePrivateProfileStringW(L"Speech", L"SubtitleDuck", db, g_configPath.c_str());
        wchar_t vv[8]; _snwprintf_s(vv, _TRUNCATE, L"%d", (int)(g_subtitleVoiceVolume * 100 + 0.5f));
        WritePrivateProfileStringW(L"Speech", L"SubtitleVoiceVolume", vv, g_configPath.c_str());
        wchar_t rb[8]; _snwprintf_s(rb, _TRUNCATE, L"%d", g_subtitleEdgeRate);
        WritePrivateProfileStringW(L"Speech", L"SubtitleEdgeRate", rb, g_configPath.c_str());
    }
    WritePrivateProfileStringW(L"Speech", L"Effect", g_speechEffect ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Speech", L"YTHybrid", g_speechYTHybrid ? L"1" : L"0", g_configPath.c_str());

    // Save shuffle and auto-advance settings
    WritePrivateProfileStringW(L"Playback", L"Shuffle", g_shuffle ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"AutoAdvance", g_autoAdvance ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_repeatMode);
    WritePrivateProfileStringW(L"Playback", L"RepeatMode", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Crossfade", L"Enabled", g_crossfadeEnabled ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeSeconds);
    WritePrivateProfileStringW(L"Crossfade", L"Seconds", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeShape);
    WritePrivateProfileStringW(L"Crossfade", L"Shape", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Crossfade", L"SkipSilence", g_crossfadeSkipSilence ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeSilenceDb);
    WritePrivateProfileStringW(L"Crossfade", L"SilenceDb", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Crossfade", L"AlbumNoFade", g_crossfadeAlbumGapless ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeNormalize);
    WritePrivateProfileStringW(L"Crossfade", L"Normalize", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadePreampDb);
    WritePrivateProfileStringW(L"Crossfade", L"PreampDb", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeGestureMs);
    WritePrivateProfileStringW(L"Crossfade", L"GestureMs", buf, g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"PlaylistFollow", g_playlistFollowPlayback ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"CheckForUpdates", g_checkForUpdates ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Playback", L"AutoFollowDevice", g_autoFollowDevice ? L"1" : L"0", g_configPath.c_str());  // v2.32
    WritePrivateProfileStringW(L"Playback", L"AllowMultipleInstances", g_allowMultipleInstances ? L"1" : L"0", g_configPath.c_str());
    {
        wchar_t skipBuf[16];
        swprintf(skipBuf, 16, L"%u", g_bookSkipMask);
        WritePrivateProfileStringW(L"Books", L"SkipMask", skipBuf, g_configPath.c_str());
    }
    // v2.48 — book Edge neural voice settings.
    WritePrivateProfileStringW(L"Books", L"BookEdge", g_bookUseEdgeVoice ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Books", L"BookEdgeVoice",
                               g_bookEdgeVoice.empty() ? nullptr : g_bookEdgeVoice.c_str(), g_configPath.c_str());
    {
        wchar_t rb[8]; _snwprintf_s(rb, _TRUNCATE, L"%d", g_bookEdgeRate);
        WritePrivateProfileStringW(L"Books", L"BookEdgeRate", rb, g_configPath.c_str());
    }
    WritePrivateProfileStringW(L"Playback", L"AnnounceTrackOnFocus", g_announceTrackOnFocus ? L"1" : L"0", g_configPath.c_str());
    SaveAudioSlots();  // v1.63

    // Save seek settings
    WritePrivateProfileStringW(L"Movement", L"Seek1s", g_seekEnabled[0] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek5s", g_seekEnabled[1] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek10s", g_seekEnabled[2] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek30s", g_seekEnabled[3] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek1m", g_seekEnabled[4] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek5m", g_seekEnabled[5] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek10m", g_seekEnabled[6] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek30m", g_seekEnabled[7] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek1h", g_seekEnabled[8] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek1t", g_seekEnabled[9] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek5t", g_seekEnabled[10] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek10t", g_seekEnabled[11] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"ChapterSeek", g_chapterSeekEnabled ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Movement", L"Seek_Subtitle", g_subtitleSeekEnabled ? L"1" : L"0", g_configPath.c_str());

    swprintf(buf, 32, L"%d", g_currentSeekIndex);
    WritePrivateProfileStringW(L"Movement", L"CurrentSeek", buf, g_configPath.c_str());

    // Save effect settings
    WritePrivateProfileStringW(L"Effects", L"Volume", g_effectEnabled[0] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Effects", L"Pitch", g_effectEnabled[1] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Effects", L"Tempo", g_effectEnabled[2] ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Effects", L"Rate", g_effectEnabled[3] ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_currentEffectIndex);
    WritePrivateProfileStringW(L"Effects", L"CurrentEffect", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_rateStepMode);
    WritePrivateProfileStringW(L"Effects", L"RateStepMode", buf, g_configPath.c_str());

    // Save DSP effect settings
    WritePrivateProfileStringW(L"DSPEffects", L"Reverb", IsDSPEffectEnabled(DSPEffectType::Reverb) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"Echo", IsDSPEffectEnabled(DSPEffectType::Echo) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"EQ", IsDSPEffectEnabled(DSPEffectType::EQ) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"Compressor", IsDSPEffectEnabled(DSPEffectType::Compressor) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"StereoWidth", IsDSPEffectEnabled(DSPEffectType::StereoWidth) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"CenterCancel", IsDSPEffectEnabled(DSPEffectType::CenterCancel) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"Convolution", IsDSPEffectEnabled(DSPEffectType::Convolution) ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"ConvolutionIR", g_convolutionIRPath.c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"DSPEffects", L"SpatialAudio", IsDSPEffectEnabled(DSPEffectType::SpatialAudio) ? L"1" : L"0", g_configPath.c_str());

    // Save DSP effect parameter values
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::ReverbMix));
    WritePrivateProfileStringW(L"DSPParams", L"ReverbMix", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::ReverbRoom));
    WritePrivateProfileStringW(L"DSPParams", L"ReverbRoom", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::ReverbDamp));
    WritePrivateProfileStringW(L"DSPParams", L"ReverbDamp", buf, g_configPath.c_str());

    // DX8 Reverb parameters
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::DX8ReverbTime));
    WritePrivateProfileStringW(L"DSPParams", L"DX8ReverbTime", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.3f", GetParamValue(ParamId::DX8ReverbHFRatio));
    WritePrivateProfileStringW(L"DSPParams", L"DX8ReverbHFRatio", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::DX8ReverbMix));
    WritePrivateProfileStringW(L"DSPParams", L"DX8ReverbMix", buf, g_configPath.c_str());

    // I3DL2 Reverb parameters
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::I3DL2Room));
    WritePrivateProfileStringW(L"DSPParams", L"I3DL2Room", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::I3DL2DecayTime));
    WritePrivateProfileStringW(L"DSPParams", L"I3DL2DecayTime", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::I3DL2Diffusion));
    WritePrivateProfileStringW(L"DSPParams", L"I3DL2Diffusion", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::I3DL2Density));
    WritePrivateProfileStringW(L"DSPParams", L"I3DL2Density", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EchoDelay));
    WritePrivateProfileStringW(L"DSPParams", L"EchoDelay", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EchoFeedback));
    WritePrivateProfileStringW(L"DSPParams", L"EchoFeedback", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EchoMix));
    WritePrivateProfileStringW(L"DSPParams", L"EchoMix", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EQPreamp));
    WritePrivateProfileStringW(L"DSPParams", L"EQPreamp", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EQBass));
    WritePrivateProfileStringW(L"DSPParams", L"EQBass", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EQMid));
    WritePrivateProfileStringW(L"DSPParams", L"EQMid", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::EQTreble));
    WritePrivateProfileStringW(L"DSPParams", L"EQTreble", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CompThreshold));
    WritePrivateProfileStringW(L"DSPParams", L"CompThreshold", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CompRatio));
    WritePrivateProfileStringW(L"DSPParams", L"CompRatio", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CompAttack));
    WritePrivateProfileStringW(L"DSPParams", L"CompAttack", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CompRelease));
    WritePrivateProfileStringW(L"DSPParams", L"CompRelease", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CompGain));
    WritePrivateProfileStringW(L"DSPParams", L"CompGain", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::StereoWidth));
    WritePrivateProfileStringW(L"DSPParams", L"StereoWidth", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::CenterCancel));
    WritePrivateProfileStringW(L"DSPParams", L"CenterCancel", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::ConvolutionMix));
    WritePrivateProfileStringW(L"DSPParams", L"ConvolutionMix", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::ConvolutionGain));
    WritePrivateProfileStringW(L"DSPParams", L"ConvolutionGain", buf, g_configPath.c_str());

    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialBlend));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialBlend", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialWidth));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialWidth", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialRotation));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialRotation", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialMode));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialMode", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialRearCenter));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialRearCenter", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialX));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialX", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialY));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialY", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%.2f", GetParamValue(ParamId::SpatialZ));
    WritePrivateProfileStringW(L"DSPParams", L"SpatialZ", buf, g_configPath.c_str());

    // Save recent files
    // First clear the section
    WritePrivateProfileSectionW(L"RecentFiles", L"", g_configPath.c_str());
    for (size_t i = 0; i < g_recentFiles.size() && i < MAX_RECENT_FILES; i++) {
        wchar_t key[32];
        swprintf(key, 32, L"File%d", static_cast<int>(i));
        WritePrivateProfileStringW(L"RecentFiles", key, g_recentFiles[i].c_str(), g_configPath.c_str());
    }

    // Video settings
    WritePrivateProfileStringW(L"Video", L"HardwareDecoding", s_hwdecEnabled ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"Video", L"VideoOutput", s_videoOutput.c_str(), g_configPath.c_str());
    // YouTube video mode
    WritePrivateProfileStringW(L"YouTube", L"VideoMode", GetYouTubeVideoMode() ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"YouTube", L"ClearCacheOnExit", g_clearYtCacheOnExit ? L"1" : L"0", g_configPath.c_str());
    // v2.73 — YouTube subtitles (FetchCaptions is no longer written)
    WritePrivateProfileStringW(L"YouTube", L"CaptionsSpeak", g_ytCaptionsSpeak ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"YouTube", L"CaptionsShow", g_ytCaptionsShow ? L"1" : L"0", g_configPath.c_str());
    // v2.61 — YouTube autoplay next result
    WritePrivateProfileStringW(L"YouTube", L"AutoplayNext", g_ytAutoplayNext ? L"1" : L"0", g_configPath.c_str());
    WritePrivateProfileStringW(L"YouTube", L"VideoQuality",
                               std::to_wstring(g_ytVideoQuality).c_str(), g_configPath.c_str());   // v2.71
    WritePrivateProfileStringW(L"YouTube", L"CaptionLang", g_ytCaptionLang.c_str(), g_configPath.c_str());
    {
        wchar_t buf[32]; swprintf(buf, 32, L"%d", g_ytCacheLimitMB);
        WritePrivateProfileStringW(L"YouTube", L"CacheLimitMB", buf, g_configPath.c_str());
    }

    // Save UI language
    {
        wchar_t langBuf[8] = {0};
        MultiByteToWideChar(CP_UTF8, 0, g_language.c_str(), -1, langBuf, 8);
        WritePrivateProfileStringW(L"General", L"Language", langBuf, g_configPath.c_str());
    }
}

// v2.83 — the shuffle cycle, in a section of its own, emptied at every save
// like [Playlist] so no old part can stay: Tracks= (the list size), Parts=,
// then Part0=, Part1=... of at most 1,000 characters. Empty when the state is
// not remembered, shuffle is off, or nothing is worth keeping.
static void SaveShuffleState() {
    WritePrivateProfileSectionW(L"Shuffle", L"", g_configPath.c_str());
    if (!g_rememberState || !g_shuffle) return;
    const std::wstring data = mediaaccess::shuffle::Save(g_playlist);
    if (data.empty()) return;
    const size_t kPart = 1000;
    const size_t parts = (data.size() + kPart - 1) / kPart;
    WritePrivateProfileStringW(L"Shuffle", L"Tracks", std::to_wstring(g_playlist.size()).c_str(), g_configPath.c_str());
    WritePrivateProfileStringW(L"Shuffle", L"Parts", std::to_wstring(parts).c_str(), g_configPath.c_str());
    for (size_t i = 0; i < parts; ++i) {
        const std::wstring key = L"Part" + std::to_wstring(i);
        WritePrivateProfileStringW(L"Shuffle", key.c_str(), data.substr(i * kPart, kPart).c_str(), g_configPath.c_str());
    }
}

// "" when the section is missing or does not match the restored list; the
// shuffle module checks everything else and starts a new cycle on any doubt.
static std::wstring ReadShuffleState() {
    const int tracks = GetPrivateProfileIntW(L"Shuffle", L"Tracks", -1, g_configPath.c_str());
    const int parts = GetPrivateProfileIntW(L"Shuffle", L"Parts", 0, g_configPath.c_str());
    if (tracks != static_cast<int>(g_playlist.size()) || parts <= 0 || parts > 100000) return L"";
    std::wstring data;
    for (int i = 0; i < parts; ++i) {
        const std::wstring key = L"Part" + std::to_wstring(i);
        wchar_t buf[2048] = {0};
        GetPrivateProfileStringW(L"Shuffle", key.c_str(), L"", buf, 2048, g_configPath.c_str());
        if (buf[0] == L'\0') return L"";
        data += buf;
    }
    return data;
}

// Save current playback state (file and position)
void SavePlaybackState() {
    // Clear old playlist entries
    WritePrivateProfileSectionW(L"Playlist", L"", g_configPath.c_str());
    SaveShuffleState();   // v2.83

    if (!g_rememberState) {
        WritePrivateProfileStringW(L"State", L"LastFile", L"", g_configPath.c_str());
        WritePrivateProfileStringW(L"State", L"LastPosition", L"0", g_configPath.c_str());
        WritePrivateProfileStringW(L"State", L"TrackCount", L"0", g_configPath.c_str());
        WritePrivateProfileStringW(L"State", L"CurrentTrack", L"0", g_configPath.c_str());
        WritePrivateProfileStringW(L"State", L"LastCuePath", L"", g_configPath.c_str());
        return;
    }

    // v2.34 — remember the active .cue so its track names can be re-injected on
    // restart. Cleared (to "") when no cue is driving playback.
    WritePrivateProfileStringW(L"State", L"LastCuePath",
                               g_currentCuePath.c_str(), g_configPath.c_str());

    // Save playlist
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", static_cast<int>(g_playlist.size()));
    WritePrivateProfileStringW(L"State", L"TrackCount", buf, g_configPath.c_str());

    for (size_t i = 0; i < g_playlist.size(); i++) {
        wchar_t key[32];
        swprintf(key, 32, L"Track%zu", i);
        WritePrivateProfileStringW(L"Playlist", key, g_playlist[i].c_str(), g_configPath.c_str());
    }

    // Save current track index
    swprintf(buf, 32, L"%d", g_currentTrack);
    WritePrivateProfileStringW(L"State", L"CurrentTrack", buf, g_configPath.c_str());

    // Save current file (for backwards compatibility) and position
    if (g_currentTrack >= 0 && g_currentTrack < static_cast<int>(g_playlist.size())) {
        WritePrivateProfileStringW(L"State", L"LastFile", g_playlist[g_currentTrack].c_str(), g_configPath.c_str());

        // Always save position with playback state (use GetCurrentPosition for tempo processor compatibility)
        double position = GetCurrentPosition();
        swprintf(buf, 32, L"%.2f", position);
        WritePrivateProfileStringW(L"State", L"LastPosition", buf, g_configPath.c_str());
    } else {
        WritePrivateProfileStringW(L"State", L"LastFile", L"", g_configPath.c_str());
        WritePrivateProfileStringW(L"State", L"LastPosition", L"0", g_configPath.c_str());
    }
}

// Load last playback state and resume if enabled
void LoadPlaybackState() {
    if (!g_rememberState) return;

    // v2.34 — if a .cue was driving playback last session, re-open it so the
    // track names are restored (a plain LoadFile would only re-parse embedded
    // chapters and lose them). OpenCueSheet rebuilds g_playlist + chapters and
    // starts playback; we then restore the saved position. Falls through to the
    // generic restore if the cue is gone or fails to parse.
    {
        wchar_t cueBuf[2048] = {0};
        GetPrivateProfileStringW(L"State", L"LastCuePath", L"", cueBuf, 2048, g_configPath.c_str());
        if (cueBuf[0] != L'\0' && GetFileAttributesW(cueBuf) != INVALID_FILE_ATTRIBUTES) {
            if (OpenCueSheet(cueBuf, /*restoreMode=*/true)) {
                if (!g_isLiveStream) {
                    wchar_t posBuf[32] = {0};
                    GetPrivateProfileStringW(L"State", L"LastPosition", L"0", posBuf, 32, g_configPath.c_str());
                    double position = _wtof(posBuf);
                    if (position > 0) SeekToPosition(position);
                }
                ApplyNowPlayingForCurrentTrack();
                return;
            }
        }
    }

    // Try to load full playlist first
    int trackCount = GetPrivateProfileIntW(L"State", L"TrackCount", 0, g_configPath.c_str());
    int currentTrack = GetPrivateProfileIntW(L"State", L"CurrentTrack", 0, g_configPath.c_str());

    g_playlist.clear();

    if (trackCount > 0) {
        // Load playlist from [Playlist] section
        for (int i = 0; i < trackCount; i++) {
            wchar_t key[32];
            swprintf(key, 32, L"Track%d", i);
            wchar_t filePath[2048] = {0};  // Larger buffer for URLs
            GetPrivateProfileStringW(L"Playlist", key, L"", filePath, 2048, g_configPath.c_str());

            // Add to playlist if non-empty (trust save code - don't validate files/URLs here)
            if (filePath[0] != L'\0') {
                g_playlist.push_back(filePath);
            }
        }

        // Adjust current track if some files were missing
        if (!g_playlist.empty()) {
            if (currentTrack < 0 || currentTrack >= static_cast<int>(g_playlist.size())) {
                currentTrack = 0;
            }
            g_currentTrack = currentTrack;
            // v2.83 — the shuffle cycle goes on where it was; at the slightest
            // mismatch a new cycle starts with the current track.
            if (g_shuffle) mediaaccess::shuffle::Load(g_playlist, g_currentTrack, ReadShuffleState());

            // LoadFile handles both files and URLs
            if (LoadFile(g_playlist[g_currentTrack].c_str())) {
                // Restore position for seekable streams only (not live streams)
                if (!g_isLiveStream) {
                    wchar_t posBuf[32] = {0};
                    GetPrivateProfileStringW(L"State", L"LastPosition", L"0", posBuf, 32, g_configPath.c_str());
                    double position = _wtof(posBuf);

                    if (position > 0) {
                        SeekToPosition(position);
                    }
                }
                // v2.11 (issue #4) — restore opens via LoadFile, which does NOT
                // set the now-playing state PlayTrack normally would, so the
                // window title stayed "MediaAccess" and the now-playing-on-focus
                // announcement was empty. Apply it here (also fixes the focus
                // announcement after a resumed session).
                ApplyNowPlayingForCurrentTrack();
            }
            return;
        }
    }

    // Fall back to single file (backwards compatibility)
    wchar_t lastFile[2048] = {0};  // Larger buffer for URLs
    GetPrivateProfileStringW(L"State", L"LastFile", L"", lastFile, 2048, g_configPath.c_str());

    // Trust save code - don't validate files/URLs here
    if (lastFile[0] != L'\0') {
        g_playlist.push_back(lastFile);
        g_currentTrack = 0;

        // LoadFile handles both files and URLs
        if (LoadFile(lastFile)) {
            // Restore position for seekable streams only (not live streams)
            if (!g_isLiveStream) {
                wchar_t posBuf[32] = {0};
                GetPrivateProfileStringW(L"State", L"LastPosition", L"0", posBuf, 32, g_configPath.c_str());
                double position = _wtof(posBuf);

                if (position > 0) {
                    SeekToPosition(position);
                }
            }
            // v2.11 (issue #4) — see the playlist branch above: set now-playing
            // so the window title shows the restored item instead of just
            // "MediaAccess".
            ApplyNowPlayingForCurrentTrack();
        }
    }
}

// Save position for a specific file (if it's long enough)
void SaveFilePosition(const std::wstring& filePath) {
    if (g_rememberPosMinutes == 0 || !g_fxStream) return;

    // Use tempo processor to get length and position
    TempoProcessor* processor = GetTempoProcessor();
    if (!processor || !processor->IsActive()) return;

    double length = processor->GetLength();

    // Only save if file is longer than threshold
    if (length < g_rememberPosMinutes * 60.0) return;

    double position = processor->GetPosition();

    SaveFilePositionDB(filePath, position);
}

// Load saved position for a specific file (returns 0 if none or file too short)
double LoadFilePosition(const std::wstring& filePath) {
    if (g_rememberPosMinutes == 0 || !g_fxStream) return 0.0;

    // Use tempo processor to get length
    TempoProcessor* processor = GetTempoProcessor();
    if (!processor || !processor->IsActive()) return 0.0;

    double length = processor->GetLength();

    // Only load if file is longer than threshold
    if (length < g_rememberPosMinutes * 60.0) return 0.0;

    double position = LoadFilePositionDB(filePath);
    if (position > 0 && position < length) {
        return position;
    }
    return 0.0;
}

// Get current seek amount in seconds
double GetCurrentSeekAmount() {
    if (g_currentSeekIndex >= 0 && g_currentSeekIndex < g_seekAmountCount) {
        return g_seekAmounts[g_currentSeekIndex].value;
    }
    return 5.0;  // Default fallback
}

// Check if a seek amount is currently available (track options need multiple tracks)
bool IsSeekAmountAvailable(int index) {
    // Index 12 is chapter seeking (virtual, not in g_seekAmounts array)
    if (index == 12) {
        return g_chapterSeekEnabled && !g_chapters.empty();
    }
    // v1.83 — Index 13 is "1 subtitle" (virtual). Available only when MPV is the
    // active engine (audio engines BASS/DAISY can't sub-seek). We don't gate on
    // whether a subtitle track is currently loaded — mpv's sub-seek silently
    // no-ops when there's nothing to jump to, and the user still wants the
    // unit visible in the cycle so they can prep before enabling subtitles.
    if (index == 13) {
        return g_subtitleSeekEnabled && g_activeEngine == PlaybackEngine::MPV;
    }
    if (index < 0 || index >= g_seekAmountCount) return false;
    if (!g_seekEnabled[index]) return false;
    // Track-based options only available with multiple tracks
    if (g_seekAmounts[index].isTrack && g_playlist.size() <= 1) return false;
    return true;
}

// Total number of seek options including chapter (index 12) and subtitle (index 13)
constexpr int SEEK_AMOUNT_TOTAL = 14;

// v1.83 — Speak the label of the currently selected seek unit, handling the
// two virtual entries (chapter at index 12, subtitle at index 13) that don't
// live in g_seekAmounts. Centralises the four call sites that used to inline
// `if (index == 12) Speak("1 chapter") else Speak(g_seekAmounts[...].label)`.
static void SpeakCurrentSeekUnit() {
    if (g_currentSeekIndex == 12) {
        Speak(Ts("1 chapter"));
    } else if (g_currentSeekIndex == 13) {
        // Singular: we're naming the *unit of measure*, not announcing N items.
        Speak(Ts("1 subtitle"));
    } else if (g_currentSeekIndex >= 0 && g_currentSeekIndex < g_seekAmountCount) {
        Speak(Ts(g_seekAmounts[g_currentSeekIndex].label));
    }
}

// Cycle through enabled seek amounts
void CycleSeekAmount(int direction) {
    // Count available amounts (track options need multiple tracks, chapter needs chapters)
    int availableCount = 0;
    for (int i = 0; i < SEEK_AMOUNT_TOTAL; i++) {
        if (IsSeekAmountAvailable(i)) availableCount++;
    }

    if (availableCount == 0) {
        // No seek amounts available, default to 5s
        g_currentSeekIndex = 1;
        Speak(Ts("5 seconds"));
        return;
    }

    // If current selection is not available, find a valid one
    if (!IsSeekAmountAvailable(g_currentSeekIndex)) {
        for (int i = 0; i < SEEK_AMOUNT_TOTAL; i++) {
            if (IsSeekAmountAvailable(i)) {
                g_currentSeekIndex = i;
                break;
            }
        }
    }

    if (availableCount == 1) {
        // Only one available, just announce it
        SpeakCurrentSeekUnit();
        return;
    }

    // Find next/previous available amount (no wrapping)
    int newIndex = g_currentSeekIndex;
    for (int i = 0; i < SEEK_AMOUNT_TOTAL; i++) {
        newIndex += direction;

        // Stop at boundaries instead of wrapping
        if (newIndex >= SEEK_AMOUNT_TOTAL || newIndex < 0) {
            // Already at the edge, just announce current
            SpeakCurrentSeekUnit();
            return;
        }

        if (IsSeekAmountAvailable(newIndex)) {
            g_currentSeekIndex = newIndex;
            break;
        }
    }

    // Announce the new seek amount
    SpeakCurrentSeekUnit();
}

void SpeakSeekAmount() {
    SpeakCurrentSeekUnit();
}

// Add a file to the recent files list
void AddToRecentFiles(const std::wstring& filePath) {
    if (filePath.empty()) return;

    // Don't add URLs to recent files
    if (filePath.find(L"://") != std::wstring::npos) return;

    // Remove if already in list (to move to top)
    for (auto it = g_recentFiles.begin(); it != g_recentFiles.end(); ++it) {
        if (_wcsicmp(it->c_str(), filePath.c_str()) == 0) {
            g_recentFiles.erase(it);
            break;
        }
    }

    // Add to front
    g_recentFiles.insert(g_recentFiles.begin(), filePath);

    // Trim to max size
    if (g_recentFiles.size() > MAX_RECENT_FILES) {
        g_recentFiles.resize(MAX_RECENT_FILES);
    }
}

// Update the Recent Files submenu
void UpdateRecentFilesMenu(HMENU hMenu) {
    // Find the File menu
    HMENU hFileMenu = GetSubMenu(hMenu, 0);
    if (!hFileMenu) return;

    // Find the Recent Files submenu by iterating through items.
    // NOTE (issue #3): the submenu caption is localized at startup by
    // LocalizeMenu (e.g. FR "Recent &Files" -> "&Fichiers récents"), so the old
    // hard-coded wcsstr(text, L"Recent") match failed in the French build and the
    // submenu was never populated. Match against the LOCALIZED label instead
    // (T("Recent &Files") returns exactly what LocalizeMenu wrote), keeping the
    // English substring as a belt-and-suspenders fallback.
    const wchar_t* recentLabel = T("Recent &Files");
    int itemCount = GetMenuItemCount(hFileMenu);
    HMENU hRecentMenu = nullptr;
    for (int i = 0; i < itemCount; i++) {
        HMENU hSub = GetSubMenu(hFileMenu, i);
        if (hSub) {
            wchar_t text[64] = {0};
            GetMenuStringW(hFileMenu, i, text, 64, MF_BYPOSITION);
            if (wcsstr(text, L"Recent") != nullptr ||
                (recentLabel && recentLabel[0] && wcscmp(text, recentLabel) == 0)) {
                hRecentMenu = hSub;
                break;
            }
        }
    }

    if (!hRecentMenu) return;

    // Clear the submenu
    while (GetMenuItemCount(hRecentMenu) > 0) {
        DeleteMenu(hRecentMenu, 0, MF_BYPOSITION);
    }

    // Add recent files
    if (g_recentFiles.empty()) {
        AppendMenuW(hRecentMenu, MF_STRING | MF_GRAYED, 0, L"(Empty)");
    } else {
        for (size_t i = 0; i < g_recentFiles.size(); i++) {
            // Get just the filename for display
            std::wstring display = g_recentFiles[i];
            size_t pos = display.find_last_of(L"\\/");
            if (pos != std::wstring::npos) {
                display = display.substr(pos + 1);
            }
            // Add number prefix for keyboard access
            wchar_t menuText[MAX_PATH + 10];
            swprintf(menuText, MAX_PATH + 10, L"&%d %s", static_cast<int>((i + 1) % 10), display.c_str());
            AppendMenuW(hRecentMenu, MF_STRING, IDM_FILE_RECENT_BASE + i, menuText);
        }
    }
}
