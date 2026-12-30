#include "ui_internal.h"
#include "mediaaccess/translations.h"
#include "mediaaccess/daisy_player.h"
#include "mediaaccess/disc_drives.h"
#include <functional>

// Bookmarks of media files: M adds one, Shift+M adds a named one (v2.80),
// Ctrl+M opens the manager (jump, rename with F2, delete, context menu).

static std::vector<Bookmark> g_allBookmarks;       // All bookmarks from database
static std::vector<Bookmark> g_dialogBookmarks;    // Filtered bookmarks shown in list
static std::wstring g_currentFilePath;             // Current file path for filtering
static HWND g_bookmarksDlg = nullptr;              // Dialog handle for subclass access

// ---------------------------------------------------------------------------
// Where a bookmark can go (v2.80)
// ---------------------------------------------------------------------------
// g_playlist[g_currentTrack] is not always what is heard: a book, a YouTube
// video (also once switched to its cache file) and a radio do not go through
// it, and a CD track path ("E:\Track03.cda") is the same for every disc. In
// those cases there is no bookmark: it would land on the wrong thing.
bool BookmarkTargetHere(std::wstring& path) {
    if (mediaaccess::DaisyIsActive()) return false;
    if (g_nowPlayingType == SourceType::YouTube || g_nowPlayingType == SourceType::Book ||
        g_nowPlayingType == SourceType::RadioFavorite || g_nowPlayingType == SourceType::RadioUrl) {
        return false;
    }
    if (g_currentTrack < 0 || g_currentTrack >= static_cast<int>(g_playlist.size())) return false;
    const std::wstring& p = g_playlist[g_currentTrack];
    if (p.empty() || IsURL(p.c_str()) || mediaaccess::IsCdaFile(p.c_str())) return false;
    path = p;
    return true;
}

// ---------------------------------------------------------------------------
// The name dialog (add with Shift+M, rename with F2)
// ---------------------------------------------------------------------------
static const size_t kBookmarkNameMax = 200;
static std::wstring g_nameTitle;                   // dialog caption (key, translated)
static std::wstring g_nameValue;                   // in: initial text, out: typed name
static std::function<void(const std::wstring&)> g_nameOnOk;   // runs before the dialog closes

// Trim, drop control characters (tabs, line breaks), keep at most 200 characters.
static std::wstring CleanBookmarkName(const std::wstring& in) {
    std::wstring out;
    for (wchar_t c : in) {
        if (c < 0x20 || c == 0x7F) c = L' ';
        out += c;
    }
    while (!out.empty() && out.front() == L' ') out.erase(out.begin());
    while (!out.empty() && out.back() == L' ') out.pop_back();
    if (out.size() > kBookmarkNameMax) out.resize(kBookmarkNameMax);
    return out;
}

static INT_PTR CALLBACK BookmarkNameDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM) {
    switch (msg) {
        case WM_INITDIALOG:
            LocalizeDialog(hwnd);
            if (!g_nameTitle.empty()) SetWindowTextW(hwnd, g_nameTitle.c_str());
            SendDlgItemMessageW(hwnd, IDC_BOOKMARK_NAME_EDIT, EM_LIMITTEXT, kBookmarkNameMax, 0);
            SetDlgItemTextW(hwnd, IDC_BOOKMARK_NAME_EDIT, g_nameValue.c_str());
            SendDlgItemMessageW(hwnd, IDC_BOOKMARK_NAME_EDIT, EM_SETSEL, 0, -1);
            SetFocus(GetDlgItem(hwnd, IDC_BOOKMARK_NAME_EDIT));
            return FALSE;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDOK) {
                wchar_t buf[kBookmarkNameMax + 1] = {0};
                GetDlgItemTextW(hwnd, IDC_BOOKMARK_NAME_EDIT, buf, kBookmarkNameMax + 1);
                g_nameValue = CleanBookmarkName(buf);
                // The caller updates its list here, while this dialog still has
                // the focus: when it closes, the screen reader reads the new
                // text once instead of the old one then the new one.
                if (g_nameOnOk) g_nameOnOk(g_nameValue);
                EndDialog(hwnd, IDOK);
                return TRUE;
            }
            if (LOWORD(wParam) == IDCANCEL) { EndDialog(hwnd, IDCANCEL); return TRUE; }
            break;
        case WM_CLOSE:
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
    }
    return FALSE;
}

static bool PromptBookmarkName(HWND owner, const char* titleKey, std::wstring& name,
                               std::function<void(const std::wstring&)> onOk = nullptr) {
    g_nameTitle = T(titleKey);
    g_nameValue = name;
    g_nameOnOk = std::move(onOk);
    INT_PTR r = DialogBoxW(GetModuleHandle(nullptr), MAKEINTRESOURCEW(IDD_BOOKMARK_NAME),
                           owner, BookmarkNameDlgProc);
    g_nameOnOk = nullptr;
    if (r != IDOK) return false;
    name = g_nameValue;
    return true;
}

// M (named=false) and Shift+M (named=true). The file AND the position are
// taken when the key is pressed: playback goes on while the name is typed,
// and the bookmark stays right even if the song changes meanwhile.
void AddBookmarkHere(bool named, HWND owner) {
    std::wstring path;
    if (!BookmarkTargetHere(path)) {
        Speak(Ts("No bookmark here"));
        return;
    }
    double pos = GetCurrentPosition();
    std::wstring name;
    if (named && !PromptBookmarkName(owner, "Add bookmark", name)) return;
    if (AddBookmark(path, pos, name) >= 0) {
        Speak(Ts("Bookmark added"));
    }
}

// ---------------------------------------------------------------------------
// The manager (Ctrl+M)
// ---------------------------------------------------------------------------

// What a line says: the name first (it is what one looks for), then the time
// in words ("1:23" is read as a clock time by some screen readers). With all
// bookmarks shown, the file name follows; for the current file it would only
// fill the braille line.
static std::wstring BookmarkLineText(const Bookmark& bm, bool showAll) {
    std::wstring s;
    if (!bm.name.empty()) s = bm.name + L", ";
    s += FormatTimeSpoken(bm.position);
    if (showAll) s += L", " + GetFileName(bm.filePath);
    return s;
}

static bool ManagerShowsAll(HWND hwnd) {
    return SendDlgItemMessageW(hwnd, IDC_BOOKMARK_FILTER, CB_GETCURSEL, 0, 0) == 1;
}

// Jump to a bookmark (load file if needed and seek to position)
static void JumpToBookmark(const Bookmark& bm) {
    // Check if the file is in the current playlist
    int trackIndex = -1;
    for (size_t i = 0; i < g_playlist.size(); i++) {
        if (_wcsicmp(g_playlist[i].c_str(), bm.filePath.c_str()) == 0) {
            trackIndex = static_cast<int>(i);
            break;
        }
    }

    if (trackIndex >= 0) {
        // File is in playlist, switch to it if not current
        if (trackIndex != g_currentTrack) {
            PlayTrack(trackIndex);
        }
    } else {
        // Load the file
        g_playlist.clear();
        g_playlist.push_back(bm.filePath);
        g_currentTrack = -1;
        PlayTrack(StartIndexForNewList(-1), true, mediaaccess::shuffle::Intent::NewList);   // v2.83: one entry, the shuffle cycle starts anew
    }

    // Seek to position (give a moment for file to load if needed)
    SeekToPosition(bm.position);
}

// Refresh the bookmark listbox based on the current filter; selectId keeps a
// given bookmark selected (-1 = the first one).
static void RefreshBookmarkList(HWND hwnd, int selectId = -1) {
    HWND hList = GetDlgItem(hwnd, IDC_BOOKMARK_LIST);
    bool showAll = ManagerShowsAll(hwnd);

    SendMessageW(hList, LB_RESETCONTENT, 0, 0);
    g_dialogBookmarks.clear();

    int selIndex = 0;
    for (const auto& bm : g_allBookmarks) {
        if (showAll || _wcsicmp(bm.filePath.c_str(), g_currentFilePath.c_str()) == 0) {
            if (bm.id == selectId) selIndex = static_cast<int>(g_dialogBookmarks.size());
            g_dialogBookmarks.push_back(bm);
            std::wstring text = BookmarkLineText(bm, showAll);
            SendMessageW(hList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        }
    }

    if (!g_dialogBookmarks.empty()) {
        SendMessageW(hList, LB_SETCURSEL, selIndex, 0);
    }
}

static int SelectedIndex(HWND hList) {
    int sel = static_cast<int>(SendMessageW(hList, LB_GETCURSEL, 0, 0));
    if (sel < 0 || sel >= static_cast<int>(g_dialogBookmarks.size())) return -1;
    return sel;
}

static void GoToSelected(HWND hDlg, HWND hList) {
    int sel = SelectedIndex(hList);
    if (sel < 0) return;
    JumpToBookmark(g_dialogBookmarks[sel]);
    EndDialog(hDlg, IDOK);
}

static void DeleteSelected(HWND hList) {
    int sel = SelectedIndex(hList);
    if (sel < 0) return;
    int bookmarkId = g_dialogBookmarks[sel].id;
    RemoveBookmark(bookmarkId);

    // Remove from both lists
    g_dialogBookmarks.erase(g_dialogBookmarks.begin() + sel);
    for (auto it = g_allBookmarks.begin(); it != g_allBookmarks.end(); ++it) {
        if (it->id == bookmarkId) {
            g_allBookmarks.erase(it);
            break;
        }
    }

    SendMessageW(hList, LB_DELETESTRING, sel, 0);

    // Select next item
    int count = static_cast<int>(SendMessageW(hList, LB_GETCOUNT, 0, 0));
    if (count > 0) {
        if (sel >= count) sel = count - 1;
        SendMessageW(hList, LB_SETCURSEL, sel, 0);
    }

    Speak(Ts("Bookmark removed"));
}

// F2: the name dialog, with the current name written and selected. The line
// is rewritten before the dialog closes (see BookmarkNameDlgProc).
static void RenameSelected(HWND hDlg, HWND hList) {
    int sel = SelectedIndex(hList);
    if (sel < 0) return;
    const int id = g_dialogBookmarks[sel].id;
    const bool showAll = ManagerShowsAll(hDlg);
    std::wstring name = g_dialogBookmarks[sel].name;
    PromptBookmarkName(hDlg, "Rename bookmark", name, [&](const std::wstring& newName) {
        if (!RenameBookmark(id, newName)) return;
        for (auto& bm : g_allBookmarks) if (bm.id == id) bm.name = newName;
        g_dialogBookmarks[sel].name = newName;
        std::wstring text = BookmarkLineText(g_dialogBookmarks[sel], showAll);
        SendMessageW(hList, LB_DELETESTRING, sel, 0);
        SendMessageW(hList, LB_INSERTSTRING, sel, reinterpret_cast<LPARAM>(text.c_str()));
        SendMessageW(hList, LB_SETCURSEL, sel, 0);
    });
}

// Applications key / Shift+F10 (WM_CONTEXTMENU) on the list.
static void ShowBookmarkContextMenu(HWND hDlg, HWND hList, LPARAM lParam) {
    if (SelectedIndex(hList) < 0) return;
    POINT pt = { (short)LOWORD(lParam), (short)HIWORD(lParam) };
    if (lParam == (LPARAM)-1) {   // from the keyboard: at the selected line
        RECT rc = {};
        int sel = static_cast<int>(SendMessageW(hList, LB_GETCURSEL, 0, 0));
        SendMessageW(hList, LB_GETITEMRECT, sel, reinterpret_cast<LPARAM>(&rc));
        pt.x = rc.left + 10;
        pt.y = rc.top + 5;
        ClientToScreen(hList, &pt);
    }
    std::wstring go  = std::wstring(T("Go to bookmark")) + L"\t" + T("Enter");
    std::wstring ren = std::wstring(T("Rename")) + L"\tF2";
    std::wstring del = std::wstring(T("Delete")) + L"\t" + T("Del");
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_CTX_GO, go.c_str());
    AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_CTX_RENAME, ren.c_str());
    AppendMenuW(menu, MF_STRING, IDM_BOOKMARK_CTX_DELETE, del.c_str());
    int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, pt.x, pt.y, 0, hDlg, nullptr);
    DestroyMenu(menu);
    switch (cmd) {
        case IDM_BOOKMARK_CTX_GO:     GoToSelected(hDlg, hList); break;
        case IDM_BOOKMARK_CTX_RENAME: RenameSelected(hDlg, hList); break;
        case IDM_BOOKMARK_CTX_DELETE: DeleteSelected(hList); break;
    }
}

// Subclass procedure for the bookmark listbox: Enter, F2, Delete and Escape
static WNDPROC g_origListProc = nullptr;

static LRESULT CALLBACK BookmarkListSubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_KEYDOWN) {
        if (wParam == VK_RETURN) {
            GoToSelected(GetParent(hwnd), hwnd);
            return 0;
        } else if (wParam == VK_F2) {
            RenameSelected(GetParent(hwnd), hwnd);
            return 0;
        } else if (wParam == VK_DELETE) {
            DeleteSelected(hwnd);
            return 0;
        } else if (wParam == VK_ESCAPE) {
            // Escape - close dialog
            EndDialog(GetParent(hwnd), IDCANCEL);
            return 0;
        }
    } else if (msg == WM_GETDLGCODE) {
        // Only capture Enter/Escape, let Tab pass through for dialog navigation
        MSG* pmsg = reinterpret_cast<MSG*>(lParam);
        if (pmsg && (pmsg->wParam == VK_RETURN || pmsg->wParam == VK_ESCAPE)) {
            return DLGC_WANTMESSAGE;
        }
        return CallWindowProcW(g_origListProc, hwnd, msg, wParam, lParam);
    }
    return CallWindowProcW(g_origListProc, hwnd, msg, wParam, lParam);
}

// Bookmarks dialog procedure
static INT_PTR CALLBACK BookmarksDlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_INITDIALOG: {
            LocalizeDialog(hwnd);
            g_bookmarksDlg = hwnd;

            // Get current file path
            if (g_currentTrack >= 0 && g_currentTrack < static_cast<int>(g_playlist.size())) {
                g_currentFilePath = g_playlist[g_currentTrack];
            } else {
                g_currentFilePath.clear();
            }

            // Load all bookmarks
            g_allBookmarks = GetAllBookmarks();

            // Setup filter combobox
            HWND hFilter = GetDlgItem(hwnd, IDC_BOOKMARK_FILTER);
            SendMessageW(hFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T("Current file")));
            SendMessageW(hFilter, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(T("All bookmarks")));

            // Default to current file if playing, otherwise all bookmarks
            SendMessageW(hFilter, CB_SETCURSEL, g_currentFilePath.empty() ? 1 : 0, 0);

            // Subclass the listbox to handle Enter, F2, Delete, and Escape
            HWND hList = GetDlgItem(hwnd, IDC_BOOKMARK_LIST);
            g_origListProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrW(hList, GWLP_WNDPROC,
                reinterpret_cast<LONG_PTR>(BookmarkListSubclassProc)));

            // Populate listbox
            RefreshBookmarkList(hwnd);

            SetFocus(hList);
            return FALSE;
        }

        case WM_CONTEXTMENU: {
            HWND hList = GetDlgItem(hwnd, IDC_BOOKMARK_LIST);
            if (reinterpret_cast<HWND>(wParam) == hList) {
                ShowBookmarkContextMenu(hwnd, hList, lParam);
                return TRUE;
            }
            break;
        }

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDC_BOOKMARK_FILTER:
                    if (HIWORD(wParam) == CBN_SELCHANGE) {
                        RefreshBookmarkList(hwnd);
                        SetFocus(GetDlgItem(hwnd, IDC_BOOKMARK_LIST));
                        return TRUE;
                    }
                    break;

                case IDC_BOOKMARK_LIST:
                    if (HIWORD(wParam) == LBN_DBLCLK) {
                        // Double-click to jump to bookmark
                        GoToSelected(hwnd, GetDlgItem(hwnd, IDC_BOOKMARK_LIST));
                        return TRUE;
                    }
                    break;

                case IDCANCEL:
                    EndDialog(hwnd, IDCANCEL);
                    return TRUE;
            }
            break;

        case WM_SIZE: {
            if (wParam == SIZE_MINIMIZED) break;
            RECT rc;
            GetClientRect(hwnd, &rc);
            int w = rc.right - rc.left;
            int h = rc.bottom - rc.top;

            // Reposition filter combo at top (keep y position, stretch width)
            SetWindowPos(GetDlgItem(hwnd, IDC_BOOKMARK_FILTER), nullptr,
                35, 8, 120, 60, SWP_NOZORDER);
            // Resize listbox to fill space, leaving room for filter at top and button at bottom
            SetWindowPos(GetDlgItem(hwnd, IDC_BOOKMARK_LIST), nullptr,
                7, 26, w - 14, h - 52, SWP_NOZORDER);
            // Reposition Close button at bottom-right
            SetWindowPos(GetDlgItem(hwnd, IDCANCEL), nullptr,
                w - 57, h - 20, 50, 14, SWP_NOZORDER);
            InvalidateRect(hwnd, nullptr, TRUE);
            return TRUE;
        }

        case WM_GETMINMAXINFO: {
            MINMAXINFO* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 300;
            mmi->ptMinTrackSize.y = 200;
            return TRUE;
        }

        case WM_DESTROY: {
            // Restore original listbox proc
            HWND hList = GetDlgItem(hwnd, IDC_BOOKMARK_LIST);
            if (g_origListProc) {
                SetWindowLongPtrW(hList, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(g_origListProc));
                g_origListProc = nullptr;
            }
            g_bookmarksDlg = nullptr;
            break;
        }
    }
    return FALSE;
}

// Show bookmarks dialog
void ShowBookmarksDialog() {
    DialogBoxW(GetModuleHandle(nullptr), MAKEINTRESOURCEW(IDD_BOOKMARKS), g_hwnd, BookmarksDlgProc);
}
