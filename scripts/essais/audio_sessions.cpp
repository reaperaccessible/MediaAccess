// v2.82 (Jack) — which outputs does a process really play on?
//   audio_sessions.exe <pid>
// Prints, for every active render endpoint, its name, its id, and whether the
// process has an ACTIVE audio session on it. Built by build_audio_sessions.bat.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmdeviceapi.h>
#include <audiopolicy.h>
#include <functiondiscoverykeys_devpkey.h>
#include <cstdio>
#include <cstdlib>

#pragma comment(lib, "ole32.lib")

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) { fwprintf(stderr, L"usage: audio_sessions <pid>\n"); return 2; }
    const DWORD pid = (DWORD)_wtoi(argv[1]);
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    IMMDeviceEnumerator* en = nullptr;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                __uuidof(IMMDeviceEnumerator), (void**)&en))) return 3;
    IMMDeviceCollection* col = nullptr;
    en->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &col);
    UINT n = 0;
    col->GetCount(&n);
    IMMDevice* def = nullptr;
    LPWSTR defId = nullptr;
    if (SUCCEEDED(en->GetDefaultAudioEndpoint(eRender, eConsole, &def))) def->GetId(&defId);
    for (UINT i = 0; i < n; ++i) {
        IMMDevice* dev = nullptr;
        col->Item(i, &dev);
        LPWSTR id = nullptr;
        dev->GetId(&id);
        IPropertyStore* ps = nullptr;
        PROPVARIANT name;
        PropVariantInit(&name);
        if (SUCCEEDED(dev->OpenPropertyStore(STGM_READ, &ps))) ps->GetValue(PKEY_Device_FriendlyName, &name);
        int active = 0, inactive = 0;
        IAudioSessionManager2* mgr = nullptr;
        if (SUCCEEDED(dev->Activate(__uuidof(IAudioSessionManager2), CLSCTX_ALL, nullptr, (void**)&mgr))) {
            IAudioSessionEnumerator* se = nullptr;
            if (SUCCEEDED(mgr->GetSessionEnumerator(&se))) {
                int c = 0;
                se->GetCount(&c);
                for (int k = 0; k < c; ++k) {
                    IAudioSessionControl* sc = nullptr;
                    se->GetSession(k, &sc);
                    IAudioSessionControl2* sc2 = nullptr;
                    if (sc && SUCCEEDED(sc->QueryInterface(__uuidof(IAudioSessionControl2), (void**)&sc2))) {
                        DWORD p = 0;
                        sc2->GetProcessId(&p);
                        AudioSessionState st;
                        sc2->GetState(&st);
                        if (p == pid) (st == AudioSessionStateActive ? active : inactive)++;
                        sc2->Release();
                    }
                    if (sc) sc->Release();
                }
                se->Release();
            }
            mgr->Release();
        }
        const bool isDef = defId && id && wcscmp(defId, id) == 0;
        wprintf(L"%s%s | %s | active=%d inactive=%d\n", isDef ? L"[default] " : L"",
                name.vt == VT_LPWSTR ? name.pwszVal : L"?", id ? id : L"?", active, inactive);
        PropVariantClear(&name);
        if (ps) ps->Release();
        CoTaskMemFree(id);
        dev->Release();
    }
    CoTaskMemFree(defId);
    if (def) def->Release();
    col->Release();
    en->Release();
    CoUninitialize();
    return 0;
}
