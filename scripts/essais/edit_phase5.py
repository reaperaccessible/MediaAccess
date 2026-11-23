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


edit('src/loudness.cpp', '#include "globals.h"\n', '#include "globals.h"\n#include "utils.h"\n')
edit('build_new.bat', 'src\\cd_ripper.cpp src\\cd_metadata.cpp src\\cd_verify.cpp"',
     'src\\cd_ripper.cpp src\\cd_metadata.cpp src\\cd_verify.cpp src\\loudness.cpp"')

# ---- globals / settings
edit('include/mediaaccess/globals.h', 'extern bool g_crossfadeAlbumGapless;    // no fade inside a continuous album: joined without a gap (default on)\n',
     '''extern bool g_crossfadeAlbumGapless;    // no fade inside a continuous album: joined without a gap (default on)
extern int  g_crossfadeNormalize;       // even out the volume: 0 = no, 1 = track gain, 2 = album gain
extern int  g_crossfadePreampDb;        // added to the gain, -6 to +6 dB (default 0)
''')
edit('src/globals.cpp', 'bool g_crossfadeAlbumGapless = true;\n', 'bool g_crossfadeAlbumGapless = true;\nint  g_crossfadeNormalize = 0;\nint  g_crossfadePreampDb = 0;\n')
edit('src/settings.cpp', '''    g_crossfadeAlbumGapless = GetPrivateProfileIntW(L"Crossfade", L"AlbumNoFade", 1, g_configPath.c_str()) != 0;
''', '''    g_crossfadeAlbumGapless = GetPrivateProfileIntW(L"Crossfade", L"AlbumNoFade", 1, g_configPath.c_str()) != 0;
    g_crossfadeNormalize = GetPrivateProfileIntW(L"Crossfade", L"Normalize", 0, g_configPath.c_str());
    if (g_crossfadeNormalize < 0 || g_crossfadeNormalize > 2) g_crossfadeNormalize = 0;
    g_crossfadePreampDb = GetPrivateProfileIntW(L"Crossfade", L"PreampDb", 0, g_configPath.c_str());
    if (g_crossfadePreampDb < -6 || g_crossfadePreampDb > 6) g_crossfadePreampDb = 0;
''')
edit('src/settings.cpp', '''    WritePrivateProfileStringW(L"Crossfade", L"AlbumNoFade", g_crossfadeAlbumGapless ? L"1" : L"0", g_configPath.c_str());
''', '''    WritePrivateProfileStringW(L"Crossfade", L"AlbumNoFade", g_crossfadeAlbumGapless ? L"1" : L"0", g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadeNormalize);
    WritePrivateProfileStringW(L"Crossfade", L"Normalize", buf, g_configPath.c_str());
    swprintf(buf, 32, L"%d", g_crossfadePreampDb);
    WritePrivateProfileStringW(L"Crossfade", L"PreampDb", buf, g_configPath.c_str());
''')

# ---- resource
edit('resource.h', '#define IDC_XF_ALBUM             1789\n', '''#define IDC_XF_ALBUM             1789
#define IDC_LABEL_XF_NORMALIZE   1790
#define IDC_XF_NORMALIZE         1791
#define IDC_LABEL_XF_PREAMP      1792
#define IDC_XF_PREAMP            1793
''')
edit('resource.h', '#define WM_CROSSFADE_CD_JOIN   (WM_USER + 31) // crossfade — a CD stream went on to the next track (wParam=stream)\n',
     '''#define WM_CROSSFADE_CD_JOIN   (WM_USER + 31) // crossfade — a CD stream went on to the next track (wParam=stream)
#define WM_LOUDNESS_RESULT     (WM_USER + 32) // volume analysis: one file done (lParam=heap result) or the batch is over (0)
''')
edit('resource.h', '#define IDM_CDRIP_OPENFOLDER     2007   // Ctrl+O: folder of the last extraction\n',
     '''#define IDM_CDRIP_OPENFOLDER     2007   // Ctrl+O: folder of the last extraction
#define IDM_PL_ANALYZE_VOLUME    2010   // Playlist manager: analyse the volume of the tracks / stop (Ctrl+Shift+A)
#define IDM_PL_ANALYZE_PROGRESS  2011   // Playlist manager: say how far the analysis is (Ctrl+I)
''')

# ---- actions + keymaps
edit('src/actions.cpp', '''    { "PL_MUTE", IDM_PLAY_MUTE, ActionCategory::Playlist,
      "Mute", "Sourdine", {} },
''', '''    { "PL_MUTE", IDM_PLAY_MUTE, ActionCategory::Playlist,
      "Mute", "Sourdine", {} },
    // Crossfade, phase 5 — volume analysis, started (and stopped) by the user.
    { "PL_ANALYZE_VOLUME", IDM_PL_ANALYZE_VOLUME, ActionCategory::Playlist,
      "Analyse the volume of the tracks / Stop", "Analyser le volume des pistes / Arrêter",
      { 'A', true,  true,  false } },          // Ctrl+Shift+A
    { "PL_ANALYZE_PROGRESS", IDM_PL_ANALYZE_PROGRESS, ActionCategory::Playlist,
      "Announce the progress of the volume analysis", "Annoncer la progression de l'analyse du volume",
      { 'I', true,  false, false } },          // Ctrl+I
''')
for k in ('USA', 'FR-CA', 'FR-FR'):
    edit('KeyMaps/%s.MediaAccessKeyMap' % k, '# ----- CdRip -----\n',
         '# ----- Playlist -----\nPL_ANALYZE_VOLUME = Ctrl+Shift+A\nPL_ANALYZE_PROGRESS = Ctrl+I\n\n# ----- CdRip -----\n')

# ---- database
edit('include/mediaaccess/database.h', '''// File position operations
void SaveFilePositionDB(const std::wstring& filePath, double position);''', '''// Crossfade, phase 5 — volume analysis, per file (size and time of the file
// kept: a file changed since is measured again).
struct LoudnessRow {
    double lufs = 0.0, peak = 0.0, seconds = 0.0;
    bool   hasAlbum = false;
    double albumLufs = 0.0, albumPeak = 0.0;
};
bool LoadLoudnessDB(const std::wstring& filePath, LoudnessRow& row);
void SaveLoudnessDB(const std::wstring& filePath, const LoudnessRow& row);

// File position operations
void SaveFilePositionDB(const std::wstring& filePath, double position);''')
edit('src/database.cpp', '''    // v2.78 — audio CD metadata, by MusicBrainz Disc ID: the release chosen and''', '''    // Crossfade, phase 5 — the volume analysis the user ran from the playlist
    // manager: integrated loudness (LUFS) and peak of each file, and of its
    // album when the album was analysed together.
    sqlite3_exec(g_db,
        "CREATE TABLE IF NOT EXISTS loudness ("
        "  path TEXT PRIMARY KEY,"
        "  size INTEGER NOT NULL,"
        "  mtime INTEGER NOT NULL,"
        "  lufs REAL NOT NULL,"
        "  peak REAL NOT NULL,"
        "  seconds REAL NOT NULL,"
        "  album_lufs REAL,"
        "  album_peak REAL,"
        "  measured_at INTEGER NOT NULL"
        ");", nullptr, nullptr, nullptr);

    // v2.78 — audio CD metadata, by MusicBrainz Disc ID: the release chosen and''')
edit('src/database.cpp', '''// Load file position from database
double LoadFilePositionDB(const std::wstring& filePath) {''', '''static bool LoudnessStamp(const std::wstring& path, sqlite3_int64& size, sqlite3_int64& mtime) {
    WIN32_FILE_ATTRIBUTE_DATA fa;
    if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &fa)) return false;
    size = static_cast<sqlite3_int64>(((ULONGLONG)fa.nFileSizeHigh << 32) | fa.nFileSizeLow);
    mtime = static_cast<sqlite3_int64>(((ULONGLONG)fa.ftLastWriteTime.dwHighDateTime << 32) |
                                       fa.ftLastWriteTime.dwLowDateTime);
    return true;
}

bool LoadLoudnessDB(const std::wstring& filePath, LoudnessRow& row) {
    if (!g_db) return false;
    sqlite3_int64 size = 0, mtime = 0;
    if (!LoudnessStamp(filePath, size, mtime)) return false;
    std::string p = WideToUtf8(filePath);
    sqlite3_stmt* st = nullptr;
    bool found = false;
    if (sqlite3_prepare_v2(g_db, "SELECT size, mtime, lufs, peak, seconds, album_lufs, album_peak "
                                 "FROM loudness WHERE path = ?;", -1, &st, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, p.c_str(), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(st) == SQLITE_ROW && sqlite3_column_int64(st, 0) == size &&
            sqlite3_column_int64(st, 1) == mtime) {
            row.lufs = sqlite3_column_double(st, 2);
            row.peak = sqlite3_column_double(st, 3);
            row.seconds = sqlite3_column_double(st, 4);
            row.hasAlbum = sqlite3_column_type(st, 5) != SQLITE_NULL;
            row.albumLufs = row.hasAlbum ? sqlite3_column_double(st, 5) : 0.0;
            row.albumPeak = row.hasAlbum ? sqlite3_column_double(st, 6) : 0.0;
            found = true;
        }
        sqlite3_finalize(st);
    }
    return found;
}

void SaveLoudnessDB(const std::wstring& filePath, const LoudnessRow& row) {
    if (!g_db) return;
    sqlite3_int64 size = 0, mtime = 0;
    if (!LoudnessStamp(filePath, size, mtime)) return;
    std::string p = WideToUtf8(filePath);
    sqlite3_stmt* st = nullptr;
    if (sqlite3_prepare_v2(g_db, "INSERT OR REPLACE INTO loudness (path, size, mtime, lufs, peak, seconds, "
                                 "album_lufs, album_peak, measured_at) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?);",
                           -1, &st, nullptr) == SQLITE_OK) {
        sqlite3_bind_text(st, 1, p.c_str(), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(st, 2, size);
        sqlite3_bind_int64(st, 3, mtime);
        sqlite3_bind_double(st, 4, row.lufs);
        sqlite3_bind_double(st, 5, row.peak);
        sqlite3_bind_double(st, 6, row.seconds);
        if (row.hasAlbum) {
            sqlite3_bind_double(st, 7, row.albumLufs);
            sqlite3_bind_double(st, 8, row.albumPeak);
        } else {
            sqlite3_bind_null(st, 7);
            sqlite3_bind_null(st, 8);
        }
        sqlite3_bind_int64(st, 9, static_cast<sqlite3_int64>(time(nullptr)));
        sqlite3_step(st);
        sqlite3_finalize(st);
    }
}

// Load file position from database
double LoadFilePositionDB(const std::wstring& filePath) {''')

# ---- main.cpp
edit('src/main.cpp', '''        case WM_CROSSFADE_CD_JOIN:
            HandleCrossfadeCdJoin(wParam);
            return 0;
''', '''        case WM_CROSSFADE_CD_JOIN:
            HandleCrossfadeCdJoin(wParam);
            return 0;

        case WM_LOUDNESS_RESULT:
            mediaaccess::HandleLoudnessResult(lParam);
            return 0;
''')
edit('src/main.cpp', '#include "resource.h"\n', '#include "resource.h"\n#include "mediaaccess/loudness.h"   // crossfade phase 5 — volume analysis\n')

# ---- player.h
edit('include/mediaaccess/player.h', 'void HandleCrossfadeCdJoin(WPARAM stream);     // WM_CROSSFADE_CD_JOIN\n',
     '''void HandleCrossfadeCdJoin(WPARAM stream);     // WM_CROSSFADE_CD_JOIN
void CrossfadeGainRefresh();   // volume settings or analysis changed: the songs in the mixer again
bool StreamHasOwnGain(HSTREAM s);         // a ReplayGain or R128 tag (any thread)
std::string StreamAlbumTag(HSTREAM s);    // album tag, UTF-8 (any thread)
''')

# ---- options
edit('MediaAccess.rc', '''    AUTOCHECKBOX    "No crossfade between the tracks of the same &album", IDC_XF_ALBUM, 17, 136, 290, 10
''', '''    AUTOCHECKBOX    "No crossfade between the tracks of the same &album", IDC_XF_ALBUM, 17, 136, 290, 10
    LTEXT           "Even out the &volume:", IDC_LABEL_XF_NORMALIZE, 17, 156, 110, 10
    COMBOBOX        IDC_XF_NORMALIZE, 130, 154, 150, 100, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
    LTEXT           "&Preamplification:", IDC_LABEL_XF_PREAMP, 17, 174, 110, 10
    COMBOBOX        IDC_XF_PREAMP, 130, 172, 90, 200, CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP
''')
edit('src/translations_rc.cpp', '''    AddTranslation("fr", "No crossfade between the tracks of the same &album",
                   L"Pas de fondu enchaîné entre les pistes d'un même &album");
''', '''    AddTranslation("fr", "No crossfade between the tracks of the same &album",
                   L"Pas de fondu enchaîné entre les pistes d'un même &album");
    AddTranslation("en", "Even out the &volume:", L"Even out the &volume:");
    AddTranslation("fr", "Even out the &volume:", L"Égaliser le &volume :");
    AddTranslation("en", "&Preamplification:", L"&Preamplification:");
    AddTranslation("fr", "&Preamplification:", L"&Préamplification :");
    AddTranslation("en", "No", L"No");
    AddTranslation("fr", "No", L"Non");
    AddTranslation("en", "Track gain", L"Track gain");
    AddTranslation("fr", "Track gain", L"Gain de la piste");
    AddTranslation("en", "Album gain", L"Album gain");
    AddTranslation("fr", "Album gain", L"Gain de l'album");
''')
edit('src/ui_options.cpp', '''                            IDC_XF_ALBUM};''', '''                            IDC_XF_ALBUM, IDC_LABEL_XF_NORMALIZE, IDC_XF_NORMALIZE,
                            IDC_LABEL_XF_PREAMP, IDC_XF_PREAMP};''')
edit('src/ui_options.cpp', '''                CheckDlgButton(hwnd, IDC_XF_ALBUM, g_crossfadeAlbumGapless ? BST_CHECKED : BST_UNCHECKED);
''', '''                CheckDlgButton(hwnd, IDC_XF_ALBUM, g_crossfadeAlbumGapless ? BST_CHECKED : BST_UNCHECKED);
                HWND hNorm = GetDlgItem(hwnd, IDC_XF_NORMALIZE);
                SendMessageW(hNorm, CB_RESETCONTENT, 0, 0);
                SendMessageW(hNorm, CB_ADDSTRING, 0, (LPARAM)T("No"));
                SendMessageW(hNorm, CB_ADDSTRING, 0, (LPARAM)T("Track gain"));
                SendMessageW(hNorm, CB_ADDSTRING, 0, (LPARAM)T("Album gain"));
                SendMessageW(hNorm, CB_SETCURSEL, g_crossfadeNormalize, 0);
                HWND hPre = GetDlgItem(hwnd, IDC_XF_PREAMP);
                SendMessageW(hPre, CB_RESETCONTENT, 0, 0);
                for (int d = -6; d <= 6; ++d) {
                    wchar_t buf[32];
                    swprintf(buf, 32, d > 0 ? L"+%d dB" : L"%d dB", d);
                    SendMessageW(hPre, CB_ADDSTRING, 0, (LPARAM)buf);
                }
                SendMessageW(hPre, CB_SETCURSEL, g_crossfadePreampDb + 6, 0);
''')
edit('src/ui_options.cpp', '''                        g_crossfadeAlbumGapless = (IsDlgButtonChecked(hwnd, IDC_XF_ALBUM) == BST_CHECKED);
''', '''                        g_crossfadeAlbumGapless = (IsDlgButtonChecked(hwnd, IDC_XF_ALBUM) == BST_CHECKED);
                        int nm = (int)SendMessageW(GetDlgItem(hwnd, IDC_XF_NORMALIZE), CB_GETCURSEL, 0, 0);
                        if (nm >= 0 && nm <= 2) g_crossfadeNormalize = nm;
                        int pa = (int)SendMessageW(GetDlgItem(hwnd, IDC_XF_PREAMP), CB_GETCURSEL, 0, 0);
                        if (pa >= 0 && pa <= 12) g_crossfadePreampDb = pa - 6;
                        CrossfadeGainRefresh();
''')

# ---- translations of the analysis messages
edit('src/translations_ui.cpp', '''    // Main window Applications menu: the toggle's name, as in its announcement''', '''    // Volume analysis (playlist manager)
    AddTranslation("en", "Analysing the volume of %d tracks", L"Analysing the volume of %d tracks");
    AddTranslation("fr", "Analysing the volume of %d tracks", L"Analyse du volume de %d pistes");
    AddTranslation("en", "Analysing the volume of 1 track", L"Analysing the volume of 1 track");
    AddTranslation("fr", "Analysing the volume of 1 track", L"Analyse du volume d'une piste");
    AddTranslation("en", "Volume analysis: %d of %d", L"Volume analysis: %d of %d");
    AddTranslation("fr", "Volume analysis: %d of %d", L"Analyse du volume : %d sur %d");
    AddTranslation("en", "No volume analysis running", L"No volume analysis running");
    AddTranslation("fr", "No volume analysis running", L"Aucune analyse du volume en cours");
    AddTranslation("en", "%d tracks analysed", L"%d tracks analysed");
    AddTranslation("fr", "%d tracks analysed", L"%d pistes analysées");
    AddTranslation("en", "1 track analysed", L"1 track analysed");
    AddTranslation("fr", "1 track analysed", L"1 piste analysée");
    AddTranslation("en", "Volume analysis stopped, %d tracks analysed", L"Volume analysis stopped, %d tracks analysed");
    AddTranslation("fr", "Volume analysis stopped, %d tracks analysed", L"Analyse du volume arrêtée, %d pistes analysées");
    AddTranslation("en", "Volume analysis stopped, 1 track analysed", L"Volume analysis stopped, 1 track analysed");
    AddTranslation("fr", "Volume analysis stopped, 1 track analysed", L"Analyse du volume arrêtée, 1 piste analysée");
    AddTranslation("en", "No track to analyse", L"No track to analyse");
    AddTranslation("fr", "No track to analyse", L"Aucune piste à analyser");
    AddTranslation("en", "Analyse the volume of the tracks", L"Analyse the volume of the tracks");
    AddTranslation("fr", "Analyse the volume of the tracks", L"Analyser le volume des pistes");
    AddTranslation("en", "Stop the volume analysis", L"Stop the volume analysis");
    AddTranslation("fr", "Stop the volume analysis", L"Arrêter l'analyse du volume");
    AddTranslation("en", "Announce the progress of the volume analysis", L"Announce the progress of the volume analysis");
    AddTranslation("fr", "Announce the progress of the volume analysis", L"Annoncer la progression de l'analyse du volume");
    // Main window Applications menu: the toggle's name, as in its announcement''')
print('ok')
