#pragma once

// ===== Video playback IDs =====
#define IDM_VIDEO_FULLSCREEN    1200
#define IDM_VIDEO_SUB_CYCLE     1201
#define IDM_VIDEO_SUB_LOAD      1202
#define IDM_VIDEO_SUB_OFF       1203
#define IDM_VIDEO_AUDIO_CYCLE   1240
#define IDM_VIDEO_ASPECT        1270
#define IDM_VIDEO_SCREENSHOT    1280
#define IDT_CURSOR_HIDE         410
#define IDC_YT_VIDEO_MODE       1304
#define IDC_LABEL_YT_VIDEO_MODE 1305

// Menu IDs
#define IDI_APPICON         99
#define IDM_MAIN_MENU       100
#define IDM_FILE_OPEN       101
#define IDM_FILE_EXIT       102
#define IDM_TOOLS_OPTIONS   103
#define IDM_FILE_OPEN_URL   104
#define IDM_FILE_HIDE_TRAY  106
#define IDM_FILE_ADD_FOLDER 110
#define IDM_FILE_PLAYLIST   111
// v2.69 - dedicated folder for saved playlists (Options > Playback)
#define IDC_LABEL_PLAYLIST_FOLDER   1767
#define IDC_PLAYLIST_FOLDER         1768
#define IDC_PLAYLIST_FOLDER_BROWSE  1769
// v2.69 - playlist manager: saved-playlist picker and the two delete buttons
#define IDC_LABEL_PLAYLIST_COMBO    1770
#define IDC_PLAYLIST_COMBO          1771
#define IDC_PLAYLIST_DEL_LIST       1772
#define IDC_PLAYLIST_DEL_TRACK      1773
#define IDC_PLAYLIST_SPACE          1774
#define IDM_FILE_PASTE      122
#define IDM_FILE_RECENT_BASE 6000  // Recent files use IDs 6000-6009

// Playlist manager dialog
#define IDD_PLAYLIST        930
#define IDC_PLAYLIST_LIST   931
#define IDC_PLAYLIST_SAVE   932

// URL dialog
#define IDD_URL             650
#define IDC_URL_EDIT        651

// Jump to time dialog
#define IDD_JUMPTOTIME      660
#define IDC_JUMPTIME_EDIT   661
#define IDM_PLAY_PLAYPAUSE  201
#define IDM_PLAY_STOP       202
#define IDM_PLAY_PREV       203
#define IDM_PLAY_NEXT       204
#define IDM_PLAY_PLAY       212
#define IDM_PLAY_PAUSE      213
#define IDM_PLAY_SEEKBACK   205
#define IDM_PLAY_SEEKFWD    206
#define IDM_PLAY_VOLUP      207
#define IDM_PLAY_VOLDOWN    208
#define IDM_PLAY_ELAPSED    209
#define IDM_PLAY_REMAINING  210
#define IDM_PLAY_TOTAL      211
#define IDM_PLAY_NOWPLAYING 214
#define IDM_PLAY_SHUFFLE    215
#define IDM_PLAY_BEGINNING  216
#define IDM_PLAY_JUMPTOTIME 217
#define IDM_PLAY_NEAR_END   222
#define IDM_PLAY_MUTE       218
#define IDM_PLAY_REPEAT_TOGGLE 219
#define IDM_PLAY_VOLUP_10DB    223   // +10 dB coarse volume step (Ctrl+Shift+Up)
#define IDM_PLAY_VOLDOWN_10DB  224   // -10 dB coarse volume step (Ctrl+Shift+Down)
#define IDM_PLAY_REPEAT_OFF    225   // menu-only radio: repeat off   (g_repeatMode 0)
#define IDM_PLAY_REPEAT_ONE    226   // menu-only radio: repeat track (g_repeatMode 1)
#define IDM_PLAY_REPEAT_ALL    227   // menu-only radio: repeat all   (g_repeatMode 2)
#define IDM_PLAY_CROSSFADE_TOGGLE 229  // crossfade on/off (F)
#define IDM_PLAY_PLAYLIST_TOTAL 228  // v2.64 — announce total duration of the current local-file playlist
#define IDM_PLAY_TOGGLE_SEEK_ANNOUNCE 1800

// v1.79 — Granular seek actions (26 IDs, 1810-1835).
// Spring's request: bind individual seek units (5 s, 1 min, etc.) to a single
// keystroke without first having to change the active seek unit. Indexes 0..12
// map 1:1 to (g_seekAmounts[0..11], chapter). Back = base ID, Fwd = base + 13.
#define IDM_SEEK_BACK_1S         1810
#define IDM_SEEK_BACK_5S         1811
#define IDM_SEEK_BACK_10S        1812
#define IDM_SEEK_BACK_30S        1813
#define IDM_SEEK_BACK_1M         1814
#define IDM_SEEK_BACK_5M         1815
#define IDM_SEEK_BACK_10M        1816
#define IDM_SEEK_BACK_30M        1817
#define IDM_SEEK_BACK_1H         1818
#define IDM_SEEK_BACK_1T         1819
#define IDM_SEEK_BACK_5T         1820
#define IDM_SEEK_BACK_10T        1821
#define IDM_SEEK_BACK_CHAPTER    1822
#define IDM_SEEK_FWD_1S          1823
#define IDM_SEEK_FWD_5S          1824
#define IDM_SEEK_FWD_10S         1825
#define IDM_SEEK_FWD_30S         1826
#define IDM_SEEK_FWD_1M          1827
#define IDM_SEEK_FWD_5M          1828
#define IDM_SEEK_FWD_10M         1829
#define IDM_SEEK_FWD_30M         1830
#define IDM_SEEK_FWD_1H          1831
#define IDM_SEEK_FWD_1T          1832
#define IDM_SEEK_FWD_5T          1833
#define IDM_SEEK_FWD_10T         1834
#define IDM_SEEK_FWD_CHAPTER     1835
// v2.50 — A-B loop commands (Feature #10)
#define IDM_SET_LOOP_START   1836
#define IDM_SET_LOOP_END     1837
#define IDM_TOGGLE_LOOP      1838
#define IDM_CLEAR_LOOP       1839
#define IDM_GOTO_LOOP_START  1840
#define IDM_GOTO_LOOP_END    1841

// v2.78 — audio CD extraction (docs/PLAN_EXTRACTION_CD.md). Range 2000-2099 is
// reserved for it; CD/DVD playback (docs/PLAN_CD_DVD.md) must take 2100-2199.
#define IDM_CD_RIP_OPEN          2000   // File > Extract audio CD...
#define IDM_CDRIP_START          2001   // CdRip actions (window-local shortcuts)
#define IDM_CDRIP_PROGRESS       2002
#define IDM_CDRIP_REFRESH        2003   // F5: look the disc up again
#define IDM_CDRIP_RELEASE        2004   // Ctrl+M: choose another edition
#define IDM_CDRIP_RERIP          2005   // Ctrl+Shift+R: tracks not confirmed, again in Secure mode
#define IDM_CDRIP_OPENLOG        2006   // Ctrl+L: log of the last extraction
#define IDM_CDRIP_OPENFOLDER     2007   // Ctrl+O: folder of the last extraction
#define IDM_PL_ANALYZE_VOLUME    2010   // Playlist manager: analyse the volume of the tracks / stop (Ctrl+Shift+A)
#define IDM_PL_ANALYZE_PROGRESS  2011   // Playlist manager: say how far the analysis is (Ctrl+I)
#define IDD_CD_RIP               2020
#define IDC_CDRIP_DRIVE_LABEL    2021
#define IDC_CDRIP_DRIVE          2022
#define IDC_CDRIP_TRACKS_LABEL   2023
#define IDC_CDRIP_TRACKS         2024
#define IDC_CDRIP_EJECT          2025
#define IDC_CDRIP_STATUS_LABEL   2026
#define IDC_CDRIP_STATUS         2027
#define IDC_CDRIP_FORMAT_LABEL   2028
#define IDC_CDRIP_FORMAT         2029
#define IDC_CDRIP_FOLDER_LABEL   2030
#define IDC_CDRIP_FOLDER         2031
#define IDC_CDRIP_BROWSE         2032
#define IDC_CDRIP_START          2033
#define IDC_CDRIP_STOP           2034
#define IDC_CDRIP_ALBUM_LABEL    2035
#define IDC_CDRIP_ALBUM          2036
#define IDC_CDRIP_ARTIST_LABEL   2037
#define IDC_CDRIP_ARTIST         2038
#define IDC_CDRIP_YEAR_LABEL     2039
#define IDC_CDRIP_YEAR           2040
#define IDC_CDRIP_GENRE_LABEL    2041
#define IDC_CDRIP_GENRE          2042
#define IDC_CDRIP_DISC_LABEL     2043
#define IDC_CDRIP_DISC           2044
#define IDC_CDRIP_DISCTOTAL_LABEL 2045
#define IDC_CDRIP_DISCTOTAL      2046
#define IDC_CDRIP_COMPILATION    2047
#define IDC_CDRIP_TTITLE_LABEL   2048
#define IDC_CDRIP_TTITLE         2049
#define IDD_CD_RELEASE           2050
#define IDC_CDREL_LABEL          2051
#define IDC_CDREL_LIST           2052
#define IDC_CDREL_OPEN_MB        2053
#define IDC_CDREL_SEARCH         2054
#define IDC_CDREL_SUBMIT         2055
#define IDC_CDRIP_TARTIST_LABEL  2056
#define IDC_CDRIP_TARTIST        2057
#define IDC_CDRIP_EDITIONS       2058
#define IDC_CDRIP_QUALITY_LABEL  2059
#define IDD_CD_RIP_OPTIONS       2060
#define IDC_CDOPT_FOLDER_LABEL   2061
#define IDC_CDOPT_FOLDER         2062
#define IDC_CDOPT_FILE_LABEL     2063
#define IDC_CDOPT_FILE           2064
#define IDC_CDOPT_VARIABLES      2065
#define IDC_CDOPT_PREVIEW_LABEL  2066
#define IDC_CDOPT_PREVIEW        2067
#define IDC_CDOPT_EMBED          2068
#define IDC_CDOPT_FOLDERJPG      2069
#define IDC_CDOPT_CUE            2070
#define IDC_CDOPT_M3U            2071
#define IDC_CDOPT_EJECT          2072
#define IDC_CDOPT_DEFAULTS       2073
#define IDC_CDRIP_QUALITY        2074
#define IDC_CDRIP_OPTIONS        2075
#define IDC_CDOPT_MODE_LABEL     2076
#define IDC_CDOPT_MODE           2077
#define IDC_CDOPT_OFFSET_LABEL   2078
#define IDC_CDOPT_OFFSET         2079
#define IDC_CDOPT_DETECT         2080
#define IDC_CDOPT_VERIFY         2081
#define IDC_CDOPT_LOG            2082
#define IDC_CDOPT_GAIN           2083   // crossfade phase 5 — ReplayGain written into the files

#define IDM_EFFECT_PRESETS  238

// Accelerator table
#define IDA_ACCEL           300

// Timer
#define IDT_UPDATE_TITLE    400
#define IDT_BATCH_FILES     401
#define IDT_SLEEP_TIMER     404   // v1.55 — sleep timer tick (1 s)
#define IDT_STARTUP_OVER    405   // v1.85 — one-shot: ends startup batch-open coalescing window
#define IDT_DEFERRED_SPEAK  406   // v2.06 — one-shot: fallback for AnnounceStatus when UIA unavailable
#define IDT_DEVICE_REROUTE  407   // v2.32 — one-shot: coalesce audio-device-change burst before reroute
#define IDT_SUBTITLE_FADE   408   // smooth duck fade of the mpv video volume while a subtitle is spoken
#define IDT_BATCH_ENQUEUE   409   // v2.64 — one-shot: coalesce an Explorer "Add to queue" burst (409, not 406: taken)
#define IDT_SONG_END        413   // crossfade phase 1 — short poll from a song's decode end until it is heard (410-412 taken)
#define IDT_GESTURE_FADE    414   // crossfade phase 6 — the short fade of a gesture is over: do the gesture
#define IDT_XF_SOFTFREE     415   // crossfade phase 6 — let go of a song faded out by a gesture

// Custom messages
#define WM_SPEAK            (WM_USER + 1)
#define WM_ADDFILE          (WM_USER + 2)
#define WM_META_CHANGED     (WM_USER + 3)
#define WM_PLAYLIST_TRACK_CHANGED (WM_USER + 4)
#define WM_YT_HYBRID_READY  (WM_USER + 5)  // YouTube background download finished — swap mpv→BASS
#define WM_YT_LOAD_MORE_DONE (WM_USER + 6) // Background "load more YouTube results" finished
#define WM_SPEAK_SUBTITLE   (WM_USER + 7)  // v1.81 — speak a subtitle line (lParam = wchar_t* heap)
#define WM_YT_FORMATS_READY  (WM_USER + 8) // v1.98 — background format query finished (lParam = YtFormatsResult* heap)
#define WM_YT_DOWNLOAD_DONE  (WM_USER + 9) // v1.98 — background YouTube download finished (lParam = YtDownloadResult* heap)
#define WM_YT_SEARCH_DONE    (WM_USER + 11) // v1.99 — background first-page search / playlist / single-URL finished (lParam = YtSearchResult* heap)
#define WM_APP_DEFERRED_SPEAK (WM_USER + 12) // v2.06 — AnnounceStatus fallback: arm IDT_DEFERRED_SPEAK to Speak after focus settles
#define WM_YT_BATCH_PROGRESS (WM_USER + 13) // v2.12 — "Download all" per-item progress (wParam=done, lParam=total)
#define WM_YT_BATCH_DONE     (WM_USER + 14) // v2.12 — "Download all" finished (lParam = YtBatchResult* heap)
#define WM_YT_DESC_READY     (WM_USER + 15) // v2.27 — background description fetch finished (lParam = YtDescResult* heap). (WM_USER+10 is WM_TRAYICON.)
#define WM_MPV_AUDIO_FAIL     (WM_USER + 60) // v2.82 — mpv could not open the chosen output -> "auto" on the UI thread
#define WM_SUBTITLE_AUTOSTART (WM_USER + 16) // mpv FILE_LOADED -> (re)start the Edge subtitle reader on the UI thread
#define WM_SUBTITLE_READY     (WM_USER + 17) // background cue extraction done (lParam = SubPrepResult* heap)
#define WM_BOOKEDGE_READY     (WM_USER + 18) // v2.48 — Edge synth ready for the current book paragraph (wParam=gen, lParam=segIdx)
#define WM_BOOKEDGE_END       (WM_USER + 19) // v2.48 — Edge book paragraph clip finished (wParam=gen, lParam=segIdx) -> advance
#define WM_YT_CAPTION_READY   (WM_USER + 20) // v2.52 — YouTube auto-caption fetch done (wParam=gen, lParam=std::wstring* vtt path or null)
#define WM_YT_SUBS_CHECK_DONE (WM_USER + 21) // v2.61 (Phase 3b) — subscription new-video check finished (lParam=YtSubsCheckResult* heap)
#define WM_PLAYLIST_CONTENT_CHANGED (WM_USER + 23) // v2.69 — playlist CONTENT replaced (Explorer open, paste): the manager must rebuild, not just move its caret
#define WM_PLAYLIST_DURATIONS  (WM_USER + 25) // v2.76 — playlist manager: new track durations measured (no data; relayed to the manager)
#define WM_PLAYLIST_TOTAL_DONE (WM_USER + 22) // v2.64 — playlist total-duration worker finished (lParam=PlaylistTotalResult* heap)
#define WM_SONG_DECODE_END     (WM_USER + 26) // crossfade phase 1 — a local song left the mixer (wParam=song stream); wait until it is heard
#define WM_CROSSFADE_START     (WM_USER + 27) // crossfade — the fade has begun in the mixer (wParam=incoming song, lParam=outgoing song)
#define WM_CROSSFADE_OUT_DONE  (WM_USER + 28) // crossfade — the outgoing song left the mixer (wParam=song): free it
#define WM_CROSSFADE_MAINTAIN  (WM_USER + 29) // crossfade — plan (or re-plan) the next fade
#define WM_CROSSFADE_SILENCE   (WM_USER + 30) // crossfade — a silence measure finished (lParam=heap result)
#define WM_CROSSFADE_CD_JOIN   (WM_USER + 31) // crossfade — a CD stream went on to the next track (wParam=stream)
#define WM_LOUDNESS_RESULT     (WM_USER + 32) // volume analysis: one file done (lParam=heap result) or the batch is over (0)

// v2.52 — YouTube automatic-caption options (YouTube tab). 1760-1762 verified free.
#define IDC_YT_FETCH_CAPTIONS    1760
// Crossfade tab of the Options (the last tab). 1780-1799 reserved for it.
#define IDC_LABEL_XF_DESCRIPTION 1780
#define IDC_XF_ENABLE            1781
#define IDC_LABEL_XF_SECONDS     1782
#define IDC_XF_SECONDS           1783
#define IDC_LABEL_XF_SHAPE       1784
#define IDC_XF_SHAPE             1785
#define IDC_XF_SKIP_SILENCE      1786
#define IDC_LABEL_XF_SILENCE     1787
#define IDC_XF_SILENCE           1788
#define IDC_XF_ALBUM             1789
#define IDC_LABEL_XF_NORMALIZE   1790
#define IDC_XF_NORMALIZE         1791
#define IDC_LABEL_XF_PREAMP      1792
#define IDC_XF_PREAMP            1793
#define IDC_LABEL_XF_GESTURE     1794
#define IDC_XF_GESTURE           1795
#define IDC_YT_CAPTION_LANG      1761
#define IDC_LABEL_YT_CAPTION_LANG 1762
#define IDC_YT_AUTOPLAY_NEXT     1766   // v2.61 — autoplay next result when a YouTube video ends
#define IDC_SUBTITLE_VOICE_VOL   1763
#define IDC_LABEL_SUBTITLE_VOICE_VOL 1764

// Playback tab controls
#define IDC_BRING_TO_FRONT  531
#define IDC_LOAD_FOLDER     532
#define IDC_MINIMIZE_TO_TRAY 539
#define IDC_REGISTER_FILE_TYPES 548

// Global hotkeys tab
#define IDC_HOTKEY_LIST     540
#define IDC_HOTKEY_ADD      541
#define IDC_HOTKEY_EDIT     542
#define IDC_HOTKEY_REMOVE   543
#define IDC_HOTKEY_ENABLED  544

// Hotkey assignment dialog
#define IDD_HOTKEY          600
#define IDC_HOTKEY_KEY      601
#define IDC_HOTKEY_ACTION   602

// Options dialog
#define IDD_OPTIONS         500
#define IDC_TAB             501
#define IDC_SOUNDCARD       502
#define IDC_ALLOW_AMPLIFY   503
#define IDC_REMEMBER_STATE  504
#define IDC_REMEMBER_POS    505
#define IDC_VOLUME_STEP     506
#define IDC_SHOW_TITLE      507
#define IDC_HISTORY_LIMIT   508   // v2.11 — play-history size combo (Playback tab)

// Movement settings (checkboxes for seek amounts)
#define IDC_SEEK_1S         510
#define IDC_SEEK_5S         511
#define IDC_SEEK_10S        512
#define IDC_SEEK_30S        513
#define IDC_SEEK_1M         514
#define IDC_SEEK_5M         515
#define IDC_SEEK_10M        516
#define IDC_SEEK_30M        545
#define IDC_SEEK_1H         546
#define IDC_SEEK_1T         517
#define IDC_SEEK_5T         518
#define IDC_SEEK_10T        519

// Menu commands for seek amount
#define IDM_SEEK_DECREASE   220
#define IDM_SEEK_INCREASE   221

// Effect controls
#define IDM_EFFECT_PREV     230
#define IDM_EFFECT_NEXT     231
#define IDM_EFFECT_UP       232
#define IDM_EFFECT_DOWN     233
#define IDM_EFFECT_RESET    234
#define IDM_EFFECT_MIN      235
#define IDM_EFFECT_MAX      236

// Audio device menu
#define IDM_SHOW_AUDIO_DEVICES  237
#define IDM_AUDIO_DEVICE_BASE   5000  // Actual device IDs are IDM_AUDIO_DEVICE_BASE + device index

// Effect toggles (for hotkeys)
#define IDM_TOGGLE_VOLUME       240
#define IDM_TOGGLE_PITCH        241
#define IDM_TOGGLE_TEMPO        242
#define IDM_TOGGLE_RATE         243
#define IDM_TOGGLE_REVERB       244
#define IDM_TOGGLE_ECHO         245
#define IDM_TOGGLE_EQ           246
#define IDM_TOGGLE_COMPRESSOR   247
#define IDM_TOGGLE_STEREOWIDTH  248
#define IDM_TOGGLE_CENTERCANCEL 249
#define IDM_TOGGLE_SPATIAL      251
#define IDM_TOGGLE_CONVOLUTION  252
#define IDM_TOGGLE_SUBTITLE_SPEECH 253  // v1.81 — toggle g_speakSubtitles
#define IDM_CYCLE_RECORD_SOURCE 254  // v1.94 — cycle g_recordSource (MediaAccess output / Windows system)
#define IDM_RECORD_PAUSE_TOGGLE 255  // v2.24 — pause/resume the active recording (punch-in/out)

// Speak commands
#define IDM_SPEAK_SEEK          250

// Tag reading commands (keys 1-0)
#define IDM_READ_TAG_TITLE      261
#define IDM_READ_TAG_ARTIST     262
#define IDM_READ_TAG_ALBUM      263
#define IDM_READ_TAG_YEAR       264
#define IDM_READ_TAG_TRACK      265
#define IDM_READ_TAG_GENRE      266
#define IDM_READ_TAG_COMMENT    267
#define IDM_READ_TAG_BITRATE    268
#define IDM_READ_TAG_DURATION   269
#define IDM_READ_TAG_FILENAME   260

// Effect settings (checkboxes)
#define IDC_EFFECT_VOLUME   550
#define IDC_EFFECT_PITCH    551
#define IDC_EFFECT_TEMPO    552
#define IDC_EFFECT_RATE     553
#define IDC_RATE_STEP_MODE  554

// DSP effect settings (checkboxes)
#define IDC_DSP_REVERB      560
#define IDC_DSP_ECHO        561
#define IDC_DSP_EQ          562
#define IDC_DSP_COMPRESSOR  563
#define IDC_DSP_STEREOWIDTH 564
#define IDC_DSP_CENTERCANCEL 565
#define IDC_DSP_SPATIAL     566

// Advanced tab controls
#define IDC_BUFFER_SIZE     570
#define IDC_UPDATE_PERIOD   571
#define IDC_TEMPO_ALGORITHM 572
#define IDC_EQ_BASS_FREQ    573
#define IDC_EQ_MID_FREQ     574
#define IDC_EQ_TREBLE_FREQ  575
#define IDC_LEGACY_VOLUME   576
#define IDC_DISABLE_BATCH   577
#define IDC_RESET_LIST_ORDER 578

// SoundTouch settings (tab 7)
#define IDC_ST_AA_FILTER        580
#define IDC_ST_AA_LENGTH        581
#define IDC_ST_QUICK_ALGO       582
#define IDC_ST_SEQUENCE         583
#define IDC_ST_SEEKWINDOW       584
#define IDC_ST_OVERLAP          585
#define IDC_ST_PREVENT_CLICK    586
#define IDC_ST_ALGORITHM        587


// 3D Audio settings (tab 14)
#define IDC_SPATIAL_MODE        605
#define IDC_SPATIAL_REAR_CENTER 606

// Speedy settings (tab 9)
#define IDC_SPEEDY_NONLINEAR    610

// Signalsmith settings (tab 10)
#define IDC_SS_PRESET           615
#define IDC_SS_TONALITY         616

// MIDI settings (tab 11)
#define IDC_MIDI_SOUNDFONT      620
#define IDC_MIDI_SF_BROWSE      621
#define IDC_MIDI_VOICES         622
#define IDC_MIDI_SINC           623

// System tray
#define IDM_TRAY_RESTORE    700
#define IDM_TRAY_EXIT       701
#define WM_TRAYICON         (WM_USER + 10)
#define IDM_TOGGLE_WINDOW   702
#define IDM_SHOW_WINDOW     703   // v2.38 — show-only (never hide) MediaAccess window

// YouTube menu and dialog
#define IDM_FILE_YOUTUBE    105
#define IDD_YOUTUBE         750
#define IDC_YT_SEARCH       751
#define IDC_YT_RESULTS      752
#define IDC_YT_LOADMORE     753
#define IDC_YT_DOWNLOAD     754
#define IDC_YT_DOWNLOAD_OPTS 755    // v1.95 — "Download with options..." button in IDD_YOUTUBE
#define IDC_YT_DOWNLOAD_ALL  756    // v2.12 — "Download all" (whole playlist/channel)
#define IDM_HELP_CLEAR_YT_CACHE 119

// v1.95 — Format picker dialog (Download with options)
#define IDD_YT_FORMATS      756
#define IDC_YTF_LIST        757
#define IDC_YTF_HINT        758

// YouTube tab in Options
#define IDC_YTDLP_PATH      760
#define IDC_YTDLP_BROWSE    761
#define IDC_YT_APIKEY       762
#define IDC_YT_CLEAR_ON_EXIT 763
#define IDC_YT_CLEAR_NOW    764
#define IDC_YT_CACHE_LIMIT  765
#define IDC_LABEL_YT_LIMIT  766
#define IDC_YT_DOWNLOAD_PATH         767
#define IDC_YT_DOWNLOAD_PATH_BROWSE  768
#define IDC_LABEL_YT_DOWNLOAD_PATH   769
// v2.23 — YouTube results context menu (Download submenu + future actions).
// TrackPopupMenu return ids dispatched in YouTubeDlgProc. 770-789 reserved.
#define IDM_YT_CTX_DL_M4A    770   // Audio (M4A) — bestaudio m4a, no transcode
#define IDM_YT_CTX_DL_MP3    771   // Audio (MP3) — ffmpeg transcode
#define IDM_YT_CTX_DL_OGG    772   // Audio (OGG/vorbis) — ffmpeg transcode
#define IDM_YT_CTX_DL_VIDEO  773   // Video — bv*+ba/b merged mp4
#define IDM_YT_CTX_DL_OPTS   774   // Download with options... (existing picker)
// v2.25 — Radio list context menu. TrackPopupMenu return ids dispatched in RadioDlgProc.
#define IDM_RADIO_CTX_COPY_LINK  775   // Copy selected station's stream URL
// v2.26 — YouTube results context menu copy actions (778-789 reserved).
#define IDM_YT_CTX_COPY_LINK     776   // Copy selected result's video URL
#define IDM_YT_CTX_COPY_CHANNEL  777   // Copy selected result's channel URL
#define IDM_YT_CTX_COPY_DESC     778   // v2.27 — Copy selected video's full description (async yt-dlp fetch)
#define IDM_YT_DL_PLAYING        779   // v2.28 — download the currently-playing YouTube video as audio M4A (Global, user-bindable)
#define IDM_YT_DL_PLAYING_VIDEO  780   // v2.31 — download the currently-playing YouTube video as VIDEO (Global, user-bindable)
#define IDM_YT_DL_PLAYING_MP3    781   // v2.54 — download the currently-playing YouTube video as audio MP3 (Global, user-bindable)
#define IDM_YT_DL_PLAYING_OGG    782   // v2.54 — download the currently-playing YouTube video as audio OGG (Global, user-bindable)
#define IDM_YT_CTX_SUBSCRIBE     783   // v2.61 (Phase 3b) — subscribe to the open channel (results context menu)
#define IDM_YT_CTX_UNSUBSCRIBE   784   // v2.61 (Phase 3b) — unsubscribe from the open channel
#define IDM_YT_CTX_DL_WAV        785   // v2.64 — download selected result as WAV 24-bit / 44.1 kHz
#define IDM_PL_LIST_TOTAL        787   // v2.76 — Playlist manager: total duration of the SHOWN list (handled in the manager)
#define IDM_YT_DL_PLAYING_WAV    786   // v2.64 — download the currently-playing video as WAV 24-bit (Global)

// YouTube search filter dropdowns (IDD_YOUTUBE). 790-799 used.
#define IDC_YT_FILTER_DURATION   790
#define IDC_YT_FILTER_DATE       791
#define IDC_YT_FILTER_SORT       792
#define IDC_YT_FILTER_FEATURE    793
#define IDC_YT_LBL_DURATION      794
#define IDC_YT_LBL_DATE          795
#define IDC_YT_LBL_SORT          796
#define IDC_YT_LBL_FEATURE       797
#define IDC_YT_FILTER_TYPE       798   // v2.61 (Phase 1) — Type filter (All/Video/Channel/Playlist)
#define IDC_YT_LBL_TYPE          799

// Bookmarks
#define IDM_BOOKMARK_ADD    800
#define IDM_BOOKMARK_LIST   801
#define IDM_BOOKMARK_PREV   802   // Feature #9 (Romain) — seek to previous media bookmark
#define IDM_BOOKMARK_NEXT   803   // Feature #9 (Romain) — seek to next media bookmark
#define IDM_BOOKMARK_ADD_NAMED 804 // v2.80 (Spring) — Shift+M: add a bookmark and type its name
#define IDD_BOOKMARK_NAME   805   // v2.80 — one-line name of a bookmark (add or rename)
#define IDC_BOOKMARK_NAME_EDIT 806
#define IDM_BOOKMARK_CTX_GO     807   // v2.80 — bookmarks manager context menu
#define IDM_BOOKMARK_CTX_RENAME 808
#define IDM_BOOKMARK_CTX_DELETE 809
#define IDD_BOOKMARKS       810
#define IDC_BOOKMARK_LIST   811
#define IDC_BOOKMARK_FILTER 812

// Recording
#define IDM_RECORD_TOGGLE   820
#define IDC_REC_PATH        830
#define IDC_REC_BROWSE      831
#define IDC_REC_TEMPLATE    832
#define IDC_REC_FORMAT      833
#define IDC_REC_BITRATE     834
#define IDC_REC_SOURCE          835  // v1.94 — recording source combo (output / system)
#define IDC_REC_SOURCE_LABEL    836  // v1.94 — label for source combo
#define IDC_REC_SYSTEM_DEVICE       837  // v1.94 — system loopback device combo
#define IDC_REC_SYSTEM_DEVICE_LABEL 838  // v1.94 — label for system device combo

// Speech tab
#define IDC_SPEECH_TRACKCHANGE  840
#define IDC_SPEECH_VOLUME       841
#define IDC_SPEECH_EFFECT       842
#define IDC_SPEECH_YT_HYBRID    843
#define IDC_SPEECH_SEEK_POSITION 844  // v1.65 — announce position after seek
#define IDC_SPEAK_SUBTITLES      845  // v1.81 — speak video subtitle lines aloud
#define IDC_SUBTITLE_EDGE        846  // use a prefetched Edge neural voice instead of the screen reader
#define IDC_SUBTITLE_EDGE_VOICE  847  // Edge voice picker (combo)
#define IDC_LABEL_SUBTITLE_EDGE_VOICE 848
#define IDC_SUBTITLE_EDGE_LANG   893  // language filter for the voice list (combo)
#define IDC_LABEL_SUBTITLE_EDGE_LANG 894
#define IDC_SUBTITLE_EDGE_PREVIEW 895 // play a sample of the selected voice (button)
#define IDC_SUBTITLE_DUCK        896  // how far to lower video volume while speaking (combo)
#define IDC_LABEL_SUBTITLE_DUCK  897
#define IDC_SUBTITLE_RATE        898  // Edge speech rate (combo)
#define IDC_LABEL_SUBTITLE_RATE  899

// Radio dialog
#define IDM_FILE_RADIO      107
#define IDM_FILE_ADD_TO_FAVORITES 113
#define IDM_HELP_PLUGINS    109
#define IDM_HELP_UPDATES    112
#define IDM_HELP_README     114
#define IDM_HELP_TEST_YOUTUBE   118
#define IDM_HELP_AUDIT_LAYOUT   120
#define IDM_HELP_MANUAL         121
#define IDM_KEYBOARD_HELP_TOGGLE 123
#define IDM_HELP_SET_DEFAULT     124
#define IDM_HELP_CONTACT         125   // v1.54 — mailto: reaperaccessible@gmail.com
#define IDM_HELP_DONATE          126   // v1.54 — open PayPal donation URL
#define IDM_HELP_AUDIO_DIAG      130   // v2.12 — dump audio device tables for support
#define IDM_HELP_ABOUT           131   // v2.29 — Help -> About: app name, version, publisher, repo
#define IDM_HELP_CHANGELOG       132   // v2.46 — Help -> open docs\changelog_<lang>.html in browser (default F2)
#define IDM_HELP_DOWNLOAD_LATEST 133   // v2.58 — Help -> open the releases page to download the full installer manually

// Sleep timer (v1.55)
#define IDM_SLEEP_TIMER_OPEN     127   // F8 — opens dialog
#define IDM_SLEEP_TIMER_CANCEL   128   // Shift+F8 — cancel running timer
#define IDM_SLEEP_TIMER_SPEAK    129   // Ctrl+F8 — announce remaining
#define IDM_SLEEP_PRESET_BASE    7300  // +0..+5 = 15/30/45/60/90/120 min
#define IDD_SLEEP_TIMER          1590
#define IDC_SLEEP_PRESET_COMBO   1591
#define IDC_SLEEP_CUSTOM_EDIT    1592
#define IDC_SLEEP_FADE_CHECK     1593
#define IDC_LABEL_SLEEP_PRESET   1594
#define IDC_LABEL_SLEEP_CUSTOM   1595

// =========================================================================
// DAISY / EPUB book reader (v1.49 — Phase 1)
// =========================================================================
// Menu commands
#define IDM_FILE_OPEN_BOOK              1500
#define IDM_TOOLS_BOOK_LIBRARY          1501

// Book actions (bound via the keymap)
#define IDM_BOOK_NAV_LEVEL_UP           1510   // Shift+Up   — cycle nav level up
#define IDM_BOOK_NAV_LEVEL_DOWN         1511   // Shift+Down — cycle nav level down
#define IDM_BOOK_NAV_FORWARD            1512   // Shift+Right — jump to next nav point
#define IDM_BOOK_NAV_BACKWARD           1513   // Shift+Left  — jump to previous nav point
#define IDM_BOOK_ANNOUNCE_LOCATION      1514   // Announce current chapter / page
#define IDM_BOOK_ADD_BOOKMARK_WITH_NOTE 1515   // Bookmark with optional note
#define IDM_BOOK_GO_TO_PAGE             1516   // G — jump to a specific page
#define IDM_BOOK_ANNOUNCE_PROGRESS      1518   // v1.55 — Shift+P: speak % + location + ETA
#define IDM_BOOK_TOGGLE_SKIP            1519   // v1.55 — Shift+S: bypass skip filter (per-session)

// Books preferences — skip checkboxes (v1.55)
#define IDC_BOOK_SKIP_PAGES             1600
#define IDC_BOOK_SKIP_NOTES             1601
#define IDC_BOOK_SKIP_SIDEBARS          1602
#define IDC_BOOK_SKIP_PRODNOTES         1603
#define IDC_BOOK_SKIP_FOOTNOTES         1604
#define IDC_BOOK_SKIP_REFERENCES        1605
#define IDC_LABEL_BOOK_SKIP_GROUP       1606

// Books preferences — Edge online neural voice for book reading (v2.48)
#define IDC_BOOK_EDGE                   1610   // checkbox: read books with an online neural voice
#define IDC_BOOK_EDGE_LANG             1611   // combo: language filter
#define IDC_LABEL_BOOK_EDGE_LANG       1612
#define IDC_BOOK_EDGE_VOICE            1613   // combo: voice picker
#define IDC_LABEL_BOOK_EDGE_VOICE      1614
#define IDC_BOOK_EDGE_PREVIEW          1615   // button: play a sample of the selected voice
#define IDC_BOOK_EDGE_RATE             1616   // combo: speech rate offset
#define IDC_LABEL_BOOK_EDGE_RATE       1617

// Books library dialog
#define IDD_BOOK_LIBRARY                1520
#define IDC_BOOK_LIST                   1521
#define IDC_BOOK_OPEN_SELECTED          1522
#define IDC_BOOK_REMOVE_SELECTED        1523
#define IDC_BOOK_RESCAN                 1524
#define IDC_LABEL_BOOK_LIST             1525

// Bookmark-note input dialog
#define IDD_BOOK_BOOKMARK_NOTE          1530
#define IDC_BOOK_BOOKMARK_NOTE_EDIT     1531
#define IDC_LABEL_BOOK_BOOKMARK_PROMPT  1532

// Go-to-page dialog
#define IDD_BOOK_GO_TO_PAGE             1540
#define IDC_BOOK_GO_TO_PAGE_EDIT        1541
#define IDC_LABEL_BOOK_GO_TO_PAGE       1542

// Books preferences tab controls
#define IDC_BOOK_FOLDERS_LIST           1550
#define IDC_BOOK_FOLDER_ADD             1551
#define IDC_BOOK_FOLDER_REMOVE          1552
#define IDC_LABEL_BOOK_FOLDERS          1553
// v1.50 Phase 2 — extended Books prefs
#define IDC_BOOK_TTS_VOICE              1554
#define IDC_LABEL_BOOK_TTS_VOICE        1555
#define IDC_BOOK_TEXT_THEME             1556
#define IDC_LABEL_BOOK_TEXT_THEME       1557
#define IDC_BOOK_HIDE_TEXT_WINDOW       1558

// =========================================================================
// DAISY/EPUB reader — Phase 2 (v1.50): text window + F3 search + TTS
// =========================================================================
// Text display window (modeless)
#define IDD_BOOK_TEXT_WINDOW            1560
#define IDC_BOOK_TEXT_EDIT              1561

// Toggle / focus the text window
#define IDM_BOOK_TOGGLE_TEXT_WINDOW     1562

// F3 search dialog
#define IDD_BOOK_SEARCH                 1565
#define IDC_BOOK_SEARCH_EDIT            1566
#define IDC_BOOK_SEARCH_NEXT            1567
#define IDC_LABEL_BOOK_SEARCH_PROMPT    1568
#define IDM_BOOK_SEARCH                 1569
#define IDM_BOOK_SEARCH_NEXT            1570

// =========================================================================
// DAISY/EPUB reader — Phase 3 (v1.53): bookmarks management
// =========================================================================
#define IDM_BOOK_BOOKMARK_LIST          1571   // M — open bookmarks dialog

#define IDD_BOOK_BOOKMARK_LIST          1572
#define IDC_BOOK_BOOKMARK_LIST          1573
#define IDC_BOOK_BOOKMARK_JUMP          1574
#define IDC_BOOK_BOOKMARK_EDIT_NOTE     1575
#define IDC_BOOK_BOOKMARK_DELETE        1576
#define IDC_LABEL_BOOK_BOOKMARK_LIST    1577

// Progress dialog (for updates)
#define IDD_PROGRESS        995
#define IDC_PROGRESS_BAR    996
#define IDC_PROGRESS_TEXT   997
#define IDC_CHECK_UPDATES   998
#define IDC_ANNOUNCE_ON_FOCUS   1700  // v1.59 — speak "Now playing" on app focus
#define IDC_AUTO_FOLLOW_DEVICE  1701  // v2.32 — auto-follow default output device checkbox

// v1.63 — Audio slots (Jack's request)
#define IDM_TOOLS_AUDIO_SLOTS       1710  // Menu Tools → Audio slots...
#define IDD_AUDIO_SLOTS             1711  // Dialog template
#define IDC_AUDIO_SLOT_BASE         1720  // 1720..1729 = combos
#define IDC_AUDIO_SLOT_LABEL_BASE   1740  // 1740..1749 = labels
#define IDC_AUDIO_SLOTS_HELP        1750  // Help LTEXT at bottom
#define IDC_AUDIO_SLOTS_REFRESH     1751  // Refresh button
#define IDM_AUDIO_SLOT_BASE         7400  // 7400..7409 = activate slot N (1-10)
#define IDM_AUDIO_DEVICE_CYCLE      7410
#define IDM_AUDIO_DEVICE_SPEAK      7411

// v1.63 — CLI switch infrastructure
#define WM_APP_CLI                  (WM_APP + 7)  // self-post to drain CLI queue
#define IDC_MULTI_INSTANCE  999
#define IDD_RADIO           850
#define IDC_RADIO_TAB       851
#define IDC_RADIO_LIST      852
#define IDC_RADIO_ADD       853
#define IDC_RADIO_IMPORT    854
#define IDC_RADIO_SEARCH_EDIT   855
#define IDC_RADIO_SEARCH_BTN    856
#define IDC_RADIO_SEARCH_LIST   857
#define IDC_RADIO_SEARCH_ADD    858
#define IDC_RADIO_SEARCH_SOURCE 859
#define IDC_RADIO_SEARCH_COUNTRY       864
#define IDC_RADIO_SEARCH_COUNTRY_LABEL 865
#define IDC_RADIO_SEARCH_LIST_LABEL    866

// v1.61 — extended search filters (disclosure-progressive UI)
#define IDC_RADIO_SEARCH_ADVANCED      870  // Toggle checkbox: show filters
#define IDC_RADIO_SEARCH_GENRE         871  // Genre/tag combo (editable)
#define IDC_RADIO_SEARCH_GENRE_LABEL   872
#define IDC_RADIO_SEARCH_LANGUAGE      873  // Language combo (editable)
#define IDC_RADIO_SEARCH_LANGUAGE_LABEL 874
#define IDC_RADIO_SEARCH_BITRATE       875  // Bitrate-min combo (Any/64/128/256)
#define IDC_RADIO_SEARCH_BITRATE_LABEL 876
#define IDC_RADIO_SEARCH_SORT          877  // Sort combo (Popularity/Name/...)
#define IDC_RADIO_SEARCH_SORT_LABEL    878
#define IDC_RADIO_SEARCH_RESULT_COUNT  879  // Live result-count static

// Add station dialog
#define IDD_RADIO_ADD       860
#define IDC_RADIO_NAME      861
#define IDC_RADIO_URL       862
#define IDC_RADIO_EXPORT    863

// Scheduler
#define IDM_FILE_SCHEDULE   108
#define IDD_SCHEDULER       870
#define IDC_SCHED_LIST      871
#define IDC_SCHED_ADD       872
#define IDC_SCHED_EDIT      873

// Add schedule dialog
#define IDD_SCHED_ADD       880
#define IDC_SCHED_NAME      881
#define IDC_SCHED_ACTION    882
#define IDC_SCHED_SOURCE    883
#define IDC_SCHED_FILE      884
#define IDC_SCHED_BROWSE    885
#define IDC_SCHED_RADIO     886
#define IDC_SCHED_DATE      887
#define IDC_SCHED_TIME      888
#define IDC_SCHED_REPEAT    889
#define IDC_SCHED_ENABLED   890
#define IDC_SCHED_DURATION  891
#define IDC_SCHED_STOP      892

// Scheduler timer
#define IDT_SCHEDULER       402
#define IDT_SCHED_DURATION  403

// Chapter seeking
#define IDC_CHAPTER_SEEK    900

// Subtitle seeking (v1.83 — Spring's request: cycle unit jumping to next/prev sub line via mpv sub-seek)
#define IDC_SEEK_SUBTITLE   905

// Auto-advance playlist
#define IDC_AUTO_ADVANCE    901
#define IDC_REWIND_ON_PAUSE 902
#define IDC_REWIND_LABEL    903
#define IDC_PLAYLIST_FOLLOW 904

// Tag view dialog
#define IDD_TAG_VIEW        910
#define IDC_TAG_TEXT        911

// Preset name input dialog
#define IDD_PRESET_NAME     915
#define IDC_PRESET_NAME     916

// Preset menu base IDs (dynamic)
#define IDM_PRESET_BASE     7000  // Apply preset: IDM_PRESET_BASE + index (up to 100)
#define IDM_PRESET_DELETE_BASE 7100  // Delete preset: IDM_PRESET_DELETE_BASE + index (up to 100)
#define IDM_PRESET_SAVE_NEW 7200

// Convolution reverb controls
#define IDC_DSP_CONVOLUTION     920
#define IDC_CONV_IR             921
#define IDC_CONV_BROWSE         922

// View tag commands (Shift+1-0)
#define IDM_VIEW_TAG_TITLE      270
#define IDM_VIEW_TAG_ARTIST     271
#define IDM_VIEW_TAG_ALBUM      272
#define IDM_VIEW_TAG_YEAR       273
#define IDM_VIEW_TAG_TRACK      274
#define IDM_VIEW_TAG_GENRE      275
#define IDM_VIEW_TAG_COMMENT    276
#define IDM_VIEW_TAG_BITRATE    277
#define IDM_VIEW_TAG_DURATION   278
#define IDM_VIEW_TAG_FILENAME   279

// Podcast dialog
#define IDM_FILE_PODCAST        940
#define IDD_PODCAST             950
#define IDC_PODCAST_TAB         951
#define IDC_PODCAST_SUBS_LIST   952
#define IDC_PODCAST_EPISODES    953
#define IDC_PODCAST_ADD_FEED    954
#define IDC_PODCAST_REFRESH     956
#define IDC_PODCAST_SEARCH_EDIT 960
#define IDC_PODCAST_SEARCH_BTN  961
#define IDC_PODCAST_SEARCH_LIST 962
#define IDC_PODCAST_SUBSCRIBE   963
#define IDC_PODCAST_ADD_URL     964
#define IDC_PODCAST_SUBS_LABEL  965
#define IDC_PODCAST_EP_LABEL    966
#define IDC_PODCAST_SUBS_HELP   967
#define IDC_PODCAST_SEARCH_LABEL 968
#define IDC_PODCAST_SEARCH_HELP 969
#define IDC_PODCAST_EP_DESC     955

// YouTube subscriptions dialog (v2.61, Phase 3b). IDs in the free 1618-1699 gap;
// IDM_FILE_YTSUBS uses free low id 115.
#define IDM_FILE_YTSUBS         115
#define IDD_YTSUBS              1620
#define IDC_YTSUBS_LIST         1621
#define IDC_YTSUBS_OPEN         1622
#define IDC_YTSUBS_CHECK        1623
#define IDC_YTSUBS_UNSUB        1624
#define IDC_YTSUBS_LABEL        1625

// Add podcast subscription dialog
#define IDD_PODCAST_ADD         970
#define IDC_PODCAST_NAME        971
#define IDC_PODCAST_FEED_URL    972
#define IDC_PODCAST_USERNAME    973
#define IDC_PODCAST_PASSWORD    974
#define IDC_PODCAST_DOWNLOAD    975
#define IDC_PODCAST_IMPORT_OPML 976
#define IDC_PODCAST_DOWNLOAD_ALL 977
#define IDC_PODCAST_EXPORT_OPML 978

// Downloads tab
#define IDC_DOWNLOAD_PATH       980
#define IDC_DOWNLOAD_BROWSE     981
#define IDC_DOWNLOAD_ORGANIZE   982
// v2.74 — download-finished sounds (Downloads tab)
#define IDC_DL_SOUND_ENABLE     983
#define IDC_DL_SOUND_OK_GROUP   984
#define IDC_DL_SOUND_OK_PATH    985
#define IDC_DL_SOUND_OK_BROWSE  986
#define IDC_DL_SOUND_OK_PLAY    987
#define IDC_DL_SOUND_OK_DEFAULT 988
#define IDC_DL_SOUND_KO_GROUP   989
#define IDC_DL_SOUND_KO_PATH    1022
#define IDC_DL_SOUND_KO_BROWSE  1023
#define IDC_DL_SOUND_KO_PLAY    1024
#define IDC_DL_SOUND_KO_DEFAULT 1025
#define IDC_LABEL_DL_SOUND_OK   1026
#define IDC_LABEL_DL_SOUND_KO   1027

// Song history dialog
#define IDM_VIEW_SONG_HISTORY   990
#define IDD_SONG_HISTORY        991
#define IDC_HISTORY_LIST        992
#define IDC_HISTORY_COPY        993
#define IDC_HISTORY_CLEAR       994


// Static label IDs for IDD_OPTIONS (so ShowTabControls can hide/show them per tab)
// Playback tab labels
#define IDC_LABEL_PLAYBACK_OUTPUT_DEVICE    1000
#define IDC_LABEL_PLAYBACK_REMEMBER_POS     1001
#define IDC_LABEL_PLAYBACK_VOLUME_STEP      1002
#define IDC_LABEL_PLAYBACK_HISTORY_LIMIT    1003   // v2.11

// Recording tab labels
#define IDC_LABEL_RECORDING_DESCRIPTION     1010
#define IDC_LABEL_RECORDING_OUTPUT_FOLDER   1011
#define IDC_LABEL_RECORDING_TEMPLATE        1012
#define IDC_LABEL_RECORDING_TEMPLATE_HELP   1013
#define IDC_LABEL_RECORDING_FORMAT          1014
#define IDC_LABEL_RECORDING_BITRATE         1015
#define IDC_LABEL_RECORDING_BITRATE_NOTE    1016

// Downloads tab labels
#define IDC_LABEL_DOWNLOADS_DESCRIPTION     1020
#define IDC_LABEL_DOWNLOADS_FOLDER          1021

// Speech tab labels
#define IDC_LABEL_SPEECH_DESCRIPTION        1030

// Movement tab labels
#define IDC_LABEL_MOVEMENT_DESCRIPTION      1040

// Effects tab labels
#define IDC_LABEL_EFFECTS_DESCRIPTION       1050
#define IDC_LABEL_EFFECTS_STEP              1051
#define IDC_LABEL_EFFECTS_DSP_DESCRIPTION   1052
#define IDC_LABEL_EFFECTS_REVERB            1053
#define IDC_LABEL_EFFECTS_IR_FILE           1054

// Advanced tab labels
#define IDC_LABEL_ADVANCED_BUFFER_DESC      1060
#define IDC_LABEL_ADVANCED_BUFFER_SIZE      1061
#define IDC_LABEL_ADVANCED_UPDATE_PERIOD    1062
#define IDC_LABEL_ADVANCED_LATENCY_NOTE     1063
#define IDC_LABEL_ADVANCED_TEMPO_ALGO       1064
#define IDC_LABEL_ADVANCED_EQ_FREQ          1065
#define IDC_LABEL_ADVANCED_EQ_BASS          1066
#define IDC_LABEL_ADVANCED_EQ_MID           1067
#define IDC_LABEL_ADVANCED_EQ_TREBLE        1068

// YouTube tab labels
#define IDC_LABEL_YOUTUBE_YTDLP_PATH        1070
#define IDC_LABEL_YOUTUBE_API_KEY           1071
#define IDC_LABEL_YOUTUBE_API_HELP          1072
#define IDC_LABEL_YOUTUBE_API_NOTE          1073

// SoundTouch tab labels
#define IDC_LABEL_SOUNDTOUCH_DESCRIPTION    1080
#define IDC_LABEL_SOUNDTOUCH_AA_LENGTH      1081
#define IDC_LABEL_SOUNDTOUCH_INTERPOLATION  1082
#define IDC_LABEL_SOUNDTOUCH_SEQUENCE       1083
#define IDC_LABEL_SOUNDTOUCH_SEEKWINDOW     1084
#define IDC_LABEL_SOUNDTOUCH_OVERLAP        1085
#define IDC_LABEL_SOUNDTOUCH_AUTO_NOTE      1086

// Speedy tab labels
#define IDC_LABEL_SPEEDY_DESCRIPTION        1090
#define IDC_LABEL_SPEEDY_INFO1              1091
#define IDC_LABEL_SPEEDY_INFO2              1092

// Signalsmith tab labels
#define IDC_LABEL_SIGNALSMITH_DESCRIPTION   1100
#define IDC_LABEL_SIGNALSMITH_QUALITY       1101
#define IDC_LABEL_SIGNALSMITH_TONALITY      1102
#define IDC_LABEL_SIGNALSMITH_HARMONICS     1103
#define IDC_LABEL_SIGNALSMITH_VALUES        1104

// MIDI tab labels
#define IDC_LABEL_MIDI_DESCRIPTION          1110
#define IDC_LABEL_MIDI_SOUNDFONT            1111
#define IDC_LABEL_MIDI_VOICES               1112
#define IDC_LABEL_MIDI_VOICES_RANGE         1113
#define IDC_LABEL_MIDI_SF_BUNDLED           1114

// Language selector (placed on Playback tab)
#define IDC_LANGUAGE_COMBO                  1310
#define IDC_LABEL_LANGUAGE                  1311

// =========================================================================
// Actions / Keymap system (REAPER-style)
// =========================================================================
// Menu command for Tools → Actions...
#define IDM_TOOLS_ACTIONS                   1400

// Actions dialog (the F4 window)
#define IDD_ACTIONS                         1410
#define IDC_ACTIONS_CATEGORY                1411
#define IDC_ACTIONS_SEARCH                  1412
#define IDC_ACTIONS_LIST                    1413
#define IDC_ACTIONS_SHORTCUTS               1414
#define IDC_ACTIONS_ADD                     1415
#define IDC_ACTIONS_DELETE                  1416
#define IDC_ACTIONS_EDIT                    1417
// IDC_ACTIONS_LOAD (was 1418) — retired in v1.72; replaced by the combo + Import button.
#define IDC_ACTIONS_NEW_KEYMAP              1419   // v1.72 — renamed from IDC_ACTIONS_SAVE_AS
#define IDC_ACTIONS_RESET                   1420
#define IDC_ACTIONS_GLOBAL_CHECK            1421
#define IDC_LABEL_ACTIONS_CATEGORY          1422
#define IDC_LABEL_ACTIONS_SEARCH            1423
#define IDC_LABEL_ACTIONS_LIST              1424
#define IDC_LABEL_ACTIONS_SHORTCUTS         1425
#define IDC_LABEL_ACTIONS_KEYMAP            1426
#define IDC_ACTIONS_KEYMAP_NAME             1427

// Shortcut assignment dialog (press a key to learn it)
#define IDD_SHORTCUT_ASSIGN                 1430
#define IDC_SHORTCUT_DISPLAY                1431
#define IDC_LABEL_SHORTCUT_PROMPT           1432
#define IDC_LABEL_SHORTCUT_CURRENT          1433

// Find-by-shortcut dialog (press a shortcut, jump to the matching action)
#define IDC_ACTIONS_FIND_SHORTCUT           1440
#define IDD_FIND_SHORTCUT                   1441
#define IDC_FIND_SHORTCUT_DISPLAY           1442
#define IDC_LABEL_FIND_SHORTCUT_PROMPT      1443
#define IDC_LABEL_FIND_SHORTCUT_HINT        1444
#define IDC_FIND_SHORTCUT_SEARCH            1445

// v1.72 — Actions dialog keymap-selector combo + side buttons
#define IDC_ACTIONS_KEYMAP_COMBO            1446
#define IDC_LABEL_ACTIONS_KEYMAP_COMBO      1447
#define IDC_ACTIONS_KEYMAP_IMPORT           1448
#define IDC_ACTIONS_KEYMAP_DELETE           1449
// Export the active keymap to a user-chosen file (issue #13). Numbered out of
// the 1440s block (1450+ already taken by the New-keymap sub-dialog).
#define IDC_ACTIONS_KEYMAP_EXPORT           1765

// v1.72 — "New keymap..." prompt sub-dialog
#define IDD_NEW_KEYMAP_NAME                 1450
#define IDC_NEW_KEYMAP_LABEL                1451
#define IDC_NEW_KEYMAP_EDIT                 1452

// =========================================================================
// .cue sheet support (v2.34) — command IDs deliberately OUTSIDE the granular
// seek range (1810-1835), each with its own dedicated WM_COMMAND case.
// =========================================================================
#define IDM_CUE_ANNOUNCE_TRACK             1453   // "Announce current track" (user-assignable)
#define IDM_SHOW_TRACK_LIST                1454   // "Show track list"
#define IDD_TRACK_LIST                     1455   // track-list dialog template
#define IDC_TRACK_LIST                     1456   // listbox inside IDD_TRACK_LIST
#define IDD_CUE_SEARCH                     1457   // "Find track" dialog (v2.36)
#define IDC_CUE_SEARCH_EDIT                1458   // edit box inside IDD_CUE_SEARCH

// Update-notes dialog (v2.42) — release notes shown when an update is offered
#define IDD_UPDATE_NOTES                   1460
#define IDD_PLAYLIST_RENAME                1461   // v2.69 - rename a saved playlist (F2)
#define IDC_PLAYLIST_RENAME_EDIT           1775
#define IDC_LABEL_YT_VIDEO_QUALITY         1776   // v2.71 - Options > YouTube
#define IDC_YT_VIDEO_QUALITY               1777   // v2.71 - combo: 1080 / 720 / 480 / best
#define IDC_LABEL_YT_AUDIO_ONLY_HELP       1778   // v2.73 - explanation under "audio only"
#define IDC_YT_CAPTIONS_SHOW               1779   // v2.73 - show YouTube subtitles on the picture
#define IDC_UPDATE_NOTES_SUMMARY           1461   // LTEXT, version summary (set at runtime)
#define IDC_UPDATE_NOTES_LABEL             1462   // LTEXT "What's new:"
#define IDC_UPDATE_NOTES_EDIT              1463   // read-only multiline edit (the notes)

#define IDOK                1
#define IDCANCEL            2
