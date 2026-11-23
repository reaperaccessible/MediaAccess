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


U = 'src/ui_playlist.cpp'
edit(U, '''    if (cmd == IDM_PL_LIST_TOTAL) SpeakShownListTotal();
    else SendMessageW(g_hwnd, WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
    return true;
}''', '''    if (cmd == IDM_PL_LIST_TOTAL) SpeakShownListTotal();
    else if (cmd == IDM_PL_ANALYZE_VOLUME) mediaaccess::LoudnessBatchToggle(ShownList());
    else if (cmd == IDM_PL_ANALYZE_PROGRESS) mediaaccess::LoudnessBatchSpeakProgress();
    else SendMessageW(g_hwnd, WM_COMMAND, MAKEWPARAM(cmd, 0), 0);
    return true;
}

// Crossfade, phase 5 — the Applications menu of the track list (Applications
// key, Shift+F10, right click): the volume analysis, with its keys, in the
// words of the actions (house rule).
static std::wstring PlaylistKeyHint(const char* actionId) {
    const std::vector<mediaaccess::Shortcut>* keys = mediaaccess::GetActiveKeyMap().GetShortcuts(actionId);
    if (!keys || keys->empty()) return std::wstring();
    return L"\\t" + Utf8ToWide(mediaaccess::ShortcutToDisplay(keys->front()));
}

static void ShowPlaylistMenu(HWND dlg, HWND list, LPARAM lParam) {
    POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    if (lParam == (LPARAM)-1) {   // from the keyboard: at the line with the caret
        RECT rc = {};
        int cur = (int)SendMessageW(list, LB_GETCARETINDEX, 0, 0);
        if (cur < 0 || SendMessageW(list, LB_GETITEMRECT, cur, (LPARAM)&rc) == LB_ERR) GetClientRect(list, &rc);
        pt.x = rc.left;
        pt.y = rc.bottom;
        ClientToScreen(list, &pt);
    }
    std::wstring analyse = std::wstring(T(mediaaccess::LoudnessBatchRunning() ? "Stop the volume analysis"
                                                                               : "Analyse the volume of the tracks"))
                           + PlaylistKeyHint("PL_ANALYZE_VOLUME");
    std::wstring progress = std::wstring(T("Announce the progress of the volume analysis"))
                            + PlaylistKeyHint("PL_ANALYZE_PROGRESS");
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_PL_ANALYZE_VOLUME, analyse.c_str());
    AppendMenuW(menu, MF_STRING, IDM_PL_ANALYZE_PROGRESS, progress.c_str());
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, dlg, nullptr);
    DestroyMenu(menu);
    if (cmd == IDM_PL_ANALYZE_VOLUME) mediaaccess::LoudnessBatchToggle(ShownList());
    else if (cmd == IDM_PL_ANALYZE_PROGRESS) mediaaccess::LoudnessBatchSpeakProgress();
}''')
edit(U, '''        case WM_PLAYLIST_TRACK_CHANGED:''', '''        case WM_CONTEXTMENU:   // crossfade phase 5 — the track list's Applications menu
            if ((HWND)wParam == GetDlgItem(hwnd, IDC_PLAYLIST_LIST)) {
                ShowPlaylistMenu(hwnd, (HWND)wParam, lParam);
                return TRUE;
            }
            break;

        case WM_PLAYLIST_TRACK_CHANGED:''')
edit(U, '#include', '#include "mediaaccess/loudness.h"   // crossfade phase 5 — volume analysis\n#include', 1)
print('ok')
