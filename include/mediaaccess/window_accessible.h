#pragma once
#include <windows.h>

// Answer WM_GETOBJECT for the window itself (OBJID_CLIENT, OBJID_WINDOW) with
// the standard accessible object under a fixed name. Returns 0 for any other
// object id: pass the message on to DefWindowProc then.
LRESULT FixedNameAccessible(HWND hwnd, WPARAM wParam, LPARAM lParam, const wchar_t* name);
