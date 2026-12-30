// window_accessible.cpp — v2.83: the main window gives screen readers a fixed
// name. Its title shows the track playing and changes at every track; the main
// window holds the focus itself, so NVDA and JAWS read the new title on their
// own (EVENT_OBJECT_NAMECHANGE on the focus) on top of MediaAccess's own
// announcement: two voices. Used only while "Announce track changes" is on;
// with it off, the title read by the screen reader is the only voice. The proxy answers WM_GETOBJECT with the standard
// accessible object, except for the name of the window itself. The title bar
// text is unchanged (Alt+Tab, OBS and other title readers still see it).
#include "mediaaccess/window_accessible.h"
#include <oleacc.h>

namespace {

class NameProxy : public IAccessible {
    LONG ref_ = 1;
    IAccessible* in_;
    const wchar_t* name_;
public:
    NameProxy(IAccessible* in, const wchar_t* name) : in_(in), name_(name) {}
    ~NameProxy() { in_->Release(); }
    STDMETHODIMP QueryInterface(REFIID riid, void** ppv) override {
        if (riid == IID_IUnknown || riid == IID_IDispatch || riid == IID_IAccessible) {
            *ppv = static_cast<IAccessible*>(this); AddRef(); return S_OK;
        }
        return in_->QueryInterface(riid, ppv);
    }
    STDMETHODIMP_(ULONG) AddRef() override { return InterlockedIncrement(&ref_); }
    STDMETHODIMP_(ULONG) Release() override { LONG r = InterlockedDecrement(&ref_); if (!r) delete this; return r; }
    STDMETHODIMP GetTypeInfoCount(UINT* p) override { return in_->GetTypeInfoCount(p); }
    STDMETHODIMP GetTypeInfo(UINT a, LCID b, ITypeInfo** c) override { return in_->GetTypeInfo(a, b, c); }
    STDMETHODIMP GetIDsOfNames(REFIID a, LPOLESTR* b, UINT c, LCID d, DISPID* e) override { return in_->GetIDsOfNames(a, b, c, d, e); }
    STDMETHODIMP Invoke(DISPID a, REFIID b, LCID c, WORD d, DISPPARAMS* e, VARIANT* f, EXCEPINFO* g, UINT* h) override { return in_->Invoke(a, b, c, d, e, f, g, h); }
    STDMETHODIMP get_accParent(IDispatch** p) override { return in_->get_accParent(p); }
    STDMETHODIMP get_accChildCount(long* p) override { return in_->get_accChildCount(p); }
    STDMETHODIMP get_accChild(VARIANT v, IDispatch** p) override { return in_->get_accChild(v, p); }
    STDMETHODIMP get_accName(VARIANT v, BSTR* p) override {
        if (v.vt == VT_I4 && v.lVal == CHILDID_SELF) { *p = SysAllocString(name_); return S_OK; }
        return in_->get_accName(v, p);
    }
    STDMETHODIMP get_accValue(VARIANT v, BSTR* p) override { return in_->get_accValue(v, p); }
    STDMETHODIMP get_accDescription(VARIANT v, BSTR* p) override { return in_->get_accDescription(v, p); }
    STDMETHODIMP get_accRole(VARIANT v, VARIANT* p) override { return in_->get_accRole(v, p); }
    STDMETHODIMP get_accState(VARIANT v, VARIANT* p) override { return in_->get_accState(v, p); }
    STDMETHODIMP get_accHelp(VARIANT v, BSTR* p) override { return in_->get_accHelp(v, p); }
    STDMETHODIMP get_accHelpTopic(BSTR* a, VARIANT v, long* b) override { return in_->get_accHelpTopic(a, v, b); }
    STDMETHODIMP get_accKeyboardShortcut(VARIANT v, BSTR* p) override { return in_->get_accKeyboardShortcut(v, p); }
    STDMETHODIMP get_accFocus(VARIANT* p) override { return in_->get_accFocus(p); }
    STDMETHODIMP get_accSelection(VARIANT* p) override { return in_->get_accSelection(p); }
    STDMETHODIMP get_accDefaultAction(VARIANT v, BSTR* p) override { return in_->get_accDefaultAction(v, p); }
    STDMETHODIMP accSelect(long a, VARIANT v) override { return in_->accSelect(a, v); }
    STDMETHODIMP accLocation(long* a, long* b, long* c, long* d, VARIANT v) override { return in_->accLocation(a, b, c, d, v); }
    STDMETHODIMP accNavigate(long a, VARIANT v, VARIANT* p) override { return in_->accNavigate(a, v, p); }
    STDMETHODIMP accHitTest(long x, long y, VARIANT* p) override { return in_->accHitTest(x, y, p); }
    STDMETHODIMP accDoDefaultAction(VARIANT v) override { return in_->accDoDefaultAction(v); }
    STDMETHODIMP put_accName(VARIANT v, BSTR b) override { return in_->put_accName(v, b); }
    STDMETHODIMP put_accValue(VARIANT v, BSTR b) override { return in_->put_accValue(v, b); }
};

}  // namespace

LRESULT FixedNameAccessible(HWND hwnd, WPARAM wp, LPARAM lp, const wchar_t* name) {
    const LONG objid = static_cast<LONG>(lp);
    if (objid != OBJID_CLIENT && objid != OBJID_WINDOW) return 0;
    IAccessible* std = nullptr;
    if (FAILED(CreateStdAccessibleObject(hwnd, objid, IID_IAccessible, (void**)&std))) return 0;
    NameProxy* p = new NameProxy(std, name);
    LRESULT r = LresultFromObject(IID_IAccessible, wp, static_cast<IAccessible*>(p));
    p->Release();
    return r;
}
