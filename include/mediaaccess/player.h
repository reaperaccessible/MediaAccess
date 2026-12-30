#pragma once
#ifndef MEDIAACCESS_PLAYER_H
#define MEDIAACCESS_PLAYER_H

#include <windows.h>
#include <string>
#include <vector>
#include "bass.h"
#include "mediaaccess/shuffle.h"  // v2.83 — the shuffle cycle

struct Chapter;  // forward decl, full struct in types.h

// BASS initialization
bool InitBass(HWND hwnd);
void FreeBass();
void LoadBassPlugins();
std::wstring GetLoadedPluginsInfo();

// Playback control
bool LoadFile(const wchar_t* path);
// LoadURL — load and play a stream URL.
//   silentOnFail = true → suppresses the BASS error MessageBox so the caller
//   can attempt a fallback (used by the YouTube path to retry via libmpv).
//   mpvFileOptions (v2.71) — mpv per-file options for a URL routed to libmpv
//   (YouTube), e.g. "ytdl-format=bestaudio/best,vid=no" for audio-only
//   streaming. Applied before the ytdl hook runs, undone by mpv at end of file.
bool LoadURL(const wchar_t* url, bool silentOnFail = false, const char* mpvFileOptions = nullptr);
bool IsURL(const wchar_t* path);
void PlayPause();
void Play();
void Pause();
void Stop();
void FreeCurrentStream();

// Seeking
void Seek(double seconds);
void SeekTracks(int tracks);
// announce=false performs a silent seek (no spoken position). Used by the
// A-B loop wrap so looping never speaks the time over the loop announcement.
void SeekToPosition(double seconds, bool announce = true);

// v2.50 — push the current A-B loop region (g_loopStart/g_loopEnd/g_loopEnabled)
// into the active tempo processor. Call after changing any of those globals.
void ArmLoopSync();

// v1.79 — Granular seek. unitIdx in [0..12]: 0..8 map 1:1 to the time entries
// of g_seekAmounts (1 s, 5 s, 10 s, 30 s, 1 m, 5 m, 10 m, 30 m, 1 h); 9..11
// are 1/5/10 tracks; 12 is "1 chapter". direction is -1 (back) or +1 (forward).
// Fallbacks mirror the legacy IDM_PLAY_SEEKBACK/FWD handler: track jumps fall
// back to the first enabled time unit when the playlist has 0/1 item, and
// chapter jumps no-op silently when the current file has no chapters.
void PerformGranularSeek(int unitIdx, int direction);
double GetCurrentPosition();

// Chapter support
void ParseChapters(HSTREAM stream);
bool SeekToNextChapter();
bool SeekToPrevChapter();
int GetCurrentChapterIndex();

// v2.43 — media bookmark navigation (Feature #9, Romain)
void SeekToNextBookmark();
void SeekToPrevBookmark();

// Volume. announce=false suppresses the spoken volume readout (used by the
// sleep-timer fade/restore so it doesn't talk on every tick — issue #14).
void SetVolume(float vol, bool announce = true);
void ToggleMute();

// Track navigation
// v2.83 — where a Next comes from. Only the track end (OnTrackEnd, the end
// of an mpv file) posts IDM_PLAY_NEXT with these lParam values; every other
// sender (key, menu, tray, media key, command line) is the user.
enum class NextCause { User, TrackEnd };
constexpr LPARAM kNextTrackEndPaused = 0x4D41 + 1;  // end, next loaded paused (auto-advance off)
constexpr LPARAM kNextTrackEndPlay   = 0x4D41 + 2;  // end, next plays
void NextTrack(bool autoPlay = true, NextCause cause = NextCause::User);
void PrevTrack();
// intent: what the caller means (shuffle cycle); a plain call is a choice.
void PlayTrack(int index, bool autoPlay = true,
               mediaaccess::shuffle::Intent intent = mediaaccess::shuffle::Intent::Choice);
// v2.83 — loaders that replace g_playlist: the track to start with (shuffle
// on: a new cycle; `chosen` = -1 for a whole list, first track at random).
int StartIndexForNewList(int chosen);
// v2.83 — "First," / "Last," and the current title, in one sentence.
void SpeakListEdge(bool first);
// v2.83 — decided before the gesture fade: nothing to play that way.
bool NextIsAtEdge();
bool PrevIsAtEdge();
bool PrevRestartsCurrent();   // the 3-second rule, BASS and mpv
void ToggleRepeatMode();

// v2.11 — set the now-playing globals (and refresh the window title) for the
// current playlist entry, based on whether it is a local file or a URL. Shared
// by PlayTrack (normal playback) and the startup state-restore path so the two
// can't drift. Local file -> SourceType::Local + tag/filename; URL -> RadioUrl
// (icy/tag fills the item later) unless a typed source was already preset.
void ApplyNowPlayingForCurrentTrack();

// Track end callback
void CALLBACK OnTrackEnd(HSYNC handle, DWORD channel, DWORD data, void* user);
void HandleSongDecodeEnd(WPARAM songStream);  // crossfade phase 1 — WM_SONG_DECODE_END
void PollSongEnd();                          // crossfade phase 1 — IDT_SONG_END tick

// Crossfade (docs/PLAN_FONDU_ENCHAINE.md)
void HandleCrossfadeStart(WPARAM nextSong, LPARAM outSong);  // WM_CROSSFADE_START
void HandleCrossfadeOutDone(WPARAM song);                    // WM_CROSSFADE_OUT_DONE
void CrossfadeMaintain();      // plan, keep or drop the next fade (UI thread; cheap)
void CrossfadeGesture();       // pause/stop/seek: a fade in progress ends first
int  CrossfadePlannedNext();   // the next index a crossfade decided, or -1
void ToggleCrossfade();        // F key: on/off, announced
void HandleCrossfadeSilence(LPARAM result);   // WM_CROSSFADE_SILENCE
void HandleCrossfadeCdJoin(WPARAM stream);     // WM_CROSSFADE_CD_JOIN
void CrossfadeGainRefresh();   // volume settings or analysis changed: the songs in the mixer again
// Phase 6 — the short fade of the user's gestures (WM_COMMAND level only).
bool GestureFadeBegin(UINT command);   // true: deferred until the fade is heard out
bool GestureResume();                  // play from pause with a short rise; true if done
void HandleGestureFadeTimer();         // IDT_GESTURE_FADE
void HandleCrossfadeSoftFree();        // IDT_XF_SOFTFREE
bool StreamHasOwnGain(HSTREAM s);         // a ReplayGain or R128 tag (any thread)
std::string StreamAlbumTag(HSTREAM s);    // album tag, UTF-8 (any thread)

// Stream metadata change callback (for internet radio)
void CALLBACK OnMetaChange(HSYNC handle, DWORD channel, DWORD data, void* user);
void AnnounceStreamMetadata();

// Device management
bool ReinitBass(int device);
int FindDeviceByName(const std::wstring& name);
std::wstring GetDeviceName(int device);
void ShowAudioDeviceMenu(HWND hwnd);
void SelectAudioDevice(int deviceIndex);

// Speak functions
void SpeakElapsed();
void SpeakRemaining();
void SpeakTotal();
// v2.65 - true for audio containers BASS cannot parse (.caf), played via libmpv.
bool IsMpvOnlyAudioFile(const std::wstring& path);
// v2.64 — announce the TOTAL duration of the current local-file playlist (async;
// probes each file on a worker thread, then announces on the UI thread).
void SpeakPlaylistTotalAsync();
void OnPlaylistTotalDone(LPARAM lParam);  // WM_PLAYLIST_TOTAL_DONE handler
// v2.76 — media duration, shared session cache (path + size + date). Measure on
// worker threads only; the cached lookup is cheap and thread-safe.
bool CachedMediaDuration(const std::wstring& path, double& seconds);
bool CachedMediaDurationQuick(const std::wstring& path, double& seconds);   // UI thread: no disk access
double MeasureMediaDuration(const std::wstring& path, const std::wstring& ffprobe);
std::wstring BundledFfprobePath();

// Tag reading functions (speak ID3/metadata tags)
void SpeakTagTitle();
void SpeakTagArtist();
void SpeakTagAlbum();
void SpeakTagYear();
void SpeakTagTrack();
void SpeakTagGenre();
void SpeakTagComment();
void SpeakTagBitrate();
int GetCurrentBitrate();  // Returns current stream bitrate in kbps, or 0 if unavailable
void SpeakTagDuration();
void SpeakTagFilename();

// Tag retrieval functions (return tag text for display)
std::wstring GetTagTitle();
std::wstring GetTagArtist();
std::wstring GetTagAlbum();
std::wstring GetTagYear();
std::wstring GetTagTrack();
std::wstring GetTagGenre();
std::wstring GetTagComment();
std::wstring GetTagBitrate();
std::wstring GetTagDuration();
std::wstring GetTagFilename();

// Recording functions
void ToggleRecording();
void ToggleRecordingPause();   // v2.24 — pause/resume whichever recording is active
void StopRecording();

// Expand friendly date tokens ({année}/{year}/etc.) to strftime codes (%Y/%m/etc.)
std::wstring ExpandFilenameTokens(const std::wstring& tmpl);

// Externally provided chapter list (e.g. Podcast 2.0 RSS chapter JSON).
// Call BEFORE PlayTrack/LoadFile/LoadURL so the URL parser preserves them
// instead of overwriting with whatever it finds in the audio file.
// Pass an empty vector to clear.
void SetExternalChapters(const std::vector<Chapter>& chapters);

double GetTrackLength();
bool IsCurrentlyPlaying();
bool IsCurrentlyPaused();
bool IsCurrentlyStopped();

// Effective playback-speed multiplier combining tempo and rate effects.
// Returns 1.0 when both are at default. Used by time displays to convert
// nominal source-content seconds into real wall-clock seconds — a 33-min
// file played at 3.0 reports 11 min total / position / remaining.
// Pitch alone does not affect duration and is ignored. Always >= 0.01 to
// avoid divide-by-zero when the user inches tempo toward -100%.
double GetEffectivePlaybackSpeed();

#endif // MEDIAACCESS_PLAYER_H
