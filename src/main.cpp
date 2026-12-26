// Pencere ve arayüz köprüsü. Ölçüm ayrı bir iş parçacığında çalışır, arayüze JSON yollar.
#include "ortak.hpp"
#include <shlobj.h>
#include <dwmapi.h>
#include <commdlg.h>
#include <thread>
#include <algorithm>
#include <memory>
#include "WebView2.h"
#include "sistem.hpp"
#include "duzelt.hpp"
#define SURUM L"1.3.1"
#ifdef AXG_HOST
#define PROGRAM L"AXG Host"
#else
#define PROGRAM L"AXG Optimizasyon"
#endif

std::atomic<bool> g_dur{false};
static HWND g_h; static ICoreWebView2Controller* g_k; static ICoreWebView2* g_w; static std::thread g_is; static std::atomic<bool> g_mesgul{false}, g_kapat{false}; std::wstring g_klasor;
enum { WM_JSON = WM_APP + 1 };

// WebView2 geri çağrıları için en küçük COM nesnesi.
template <class I, class A, class B> struct Cb : I {
    using F = std::function<HRESULT(A, B)>; F f; IID iid; LONG n = 1;
    Cb(const wchar_t* g, F x) : f(x) { IIDFromString(g, &iid); }
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID r, void** p) override { if (!p) return E_POINTER; if (IsEqualIID(r, IID_IUnknown) || IsEqualIID(r, iid)) { *p = this; AddRef(); return S_OK; } *p = 0; return E_NOINTERFACE; }
    ULONG STDMETHODCALLTYPE AddRef() override { return InterlockedIncrement(&n); }
    ULONG STDMETHODCALLTYPE Release() override { LONG k = InterlockedDecrement(&n); if (!k) delete this; return k; }
    HRESULT STDMETHODCALLTYPE Invoke(A a, B b) override { return f(a, b); }
    virtual ~Cb() {}
};

static std::string kaynak(int id) { HRSRC r = FindResourceW(0, MAKEINTRESOURCEW(id), RT_RCDATA); if (!r) return {}; return std::string((char*)LockResource(LoadResource(0, r)), SizeofResource(0, r)); }
bool dosyaYaz(const std::wstring& y, const std::string& s) { HANDLE h = CreateFileW(y.c_str(), GENERIC_WRITE, 0, 0, CREATE_ALWAYS, 0, 0); if (h == INVALID_HANDLE_VALUE) return false; DWORD n = 0; bool k = WriteFile(h, s.data(), (DWORD)s.size(), &n, 0) && n == s.size(); CloseHandle(h); return k; }
static void yolla(const std::string& s) { auto* p = new std::string(s); if (!PostMessageW(g_h, WM_JSON, 0, (LPARAM)p)) delete p; }
static void bilgi(const char* m) { yolla(Json().m("t", std::string("bilgi")).m("metin", std::string(m)).son()); }
[[noreturn]] static void olumcul(const std::wstring& m) { MessageBoxW(g_h, m.c_str(), PROGRAM, MB_ICONERROR); ExitProcess(1); }

static void calistir(const char* ad, void (*is)(const Gonder&)) {
    if (g_mesgul.exchange(true)) return;
    if (g_is.joinable()) g_is.join();
    g_dur = false; std::string a = ad;
    g_is = std::thread([a, is] { yolla(Json().m("t", std::string("basladi")).m("is", a).son()); is(yolla); g_mesgul = false; yolla(Json().m("t", std::string("bitti")).m("is", a).b("durduruldu", g_dur).son()); });
}
static void panoyaKopyala(const std::wstring& w) {
    if (!OpenClipboard(g_h)) { bilgi("Pano başka bir program tarafından kullanılıyor, yeniden dene."); return; }
    EmptyClipboard(); HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (w.size() + 1) * 2); memcpy(GlobalLock(g), w.c_str(), (w.size() + 1) * 2); GlobalUnlock(g); bool k = SetClipboardData(CF_UNICODETEXT, g); CloseClipboard(); bilgi(k ? "Sonuç kopyalandı." : "Sonuç kopyalanamadı.");
}
static void dosyayaKaydet(const std::string& s) {
    wchar_t f[MAX_PATH] = L"axg-sonuc.txt"; OPENFILENAMEW o{}; o.lStructSize = sizeof o; o.hwndOwner = g_h; o.lpstrFilter = L"Metin dosyası\0*.txt\0"; o.lpstrFile = f; o.nMaxFile = MAX_PATH; o.lpstrDefExt = L"txt"; o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR;
    if (GetSaveFileNameW(&o)) bilgi(dosyaYaz(f, "\xEF\xBB\xBF" + s) ? "Sonuç kaydedildi." : "Dosya yazılamadı.");
}
static void komut(const std::wstring& m) {
    size_t p = m.find(L'|'); std::wstring k = m.substr(0, p), v = p == std::wstring::npos ? L"" : m.substr(p + 1);
    static const struct { const wchar_t* ad; const wchar_t* hedef; } AC[] = {{L"guc", L"ms-settings:powersleep"}, {L"guncelleme", L"ms-settings:windowsupdate"}, {L"baslangic", L"ms-settings:startupapps"}, {L"wifi", L"ms-settings:network-wifi"}, {L"depolama", L"ms-settings:storagesense"}, {L"gorev", L"taskmgr.exe"}, {L"steamindir", L"steam://open/downloads"}, {L"hoi4", L"steam://rungameid/394360"}, {L"pil", L"ms-settings:batterysaver"}};
    if (k == L"hazir") { std::string s = dosyaOku(g_klasor + L"\\sonuclar.json", 4 << 20); yolla(Json().m("t", std::string("kayit")).m("veri", s).son()); calistir("sistem", sistemTara); bekciBaslat(yolla); }
    else if (k == L"sistem") calistir("sistem", sistemTara);
    else if (k == L"net") calistir("net", internetTesti);
    else if (k == L"oyun") calistir("oyun", oyunTesti);
    else if (k == L"kiyas") calistir("kiyas", kiyasTesti);
    else if (k == L"islemci") calistir("islemci", islemciTesti);
    else if (k == L"rpk") calistir("rpk", rpKontrol);
    else if (k == L"mod") { ModAyar a; a.guc = v.find(L"guc") != std::wstring::npos; a.oncelik = v.find(L"oncelik") != std::wstring::npos; a.onedrive = v.find(L"onedrive") != std::wstring::npos; a.izle = v.find(L"izle") != std::wstring::npos; bekciAyarla(a); }
    else if (k == L"grafik") { size_t e = v.find(L'='); if (e != std::wstring::npos) grafikYaz(u8(v.substr(0, e)), u8(v.substr(e + 1)), yolla); }
    else if (k == L"tek") tekAyar(u8(v), false, yolla);
    else if (k == L"tekgeri") tekAyar(u8(v), true, yolla);
    else if (k == L"kapat") { if (!g_kapat.exchange(true)) { std::string a = u8(v); std::thread([a] { programKapat(a, yolla); g_kapat = false; }).detach(); } }
    else if (k == L"grafikgeri") grafikGeri(yolla);
    else if (k == L"izleme") ShellExecuteW(g_h, L"open", (g_klasor + L"\\izleme").c_str(), 0, 0, SW_SHOWNORMAL);
    else if (k == L"ac") { for (auto& a : AC) if (v == a.ad) ShellExecuteW(g_h, L"open", a.hedef, 0, 0, SW_SHOWNORMAL); }
    else if (k == L"dur") g_dur = true;
    else if (k == L"kaydet") { std::wstring g = g_klasor + L"\\sonuclar.yeni"; if (dosyaYaz(g, u8(v))) MoveFileExW(g.c_str(), (g_klasor + L"\\sonuclar.json").c_str(), MOVEFILE_REPLACE_EXISTING); }
    else if (k == L"kopyala") panoyaKopyala(v);
    else if (k == L"dosya") dosyayaKaydet(u8(v));
}

static void boyutla() { if (g_k) { RECT r; GetClientRect(g_h, &r); g_k->put_Bounds(r); } }
static HRESULT webHazir(HRESULT hr, ICoreWebView2Controller* k) {
    if (FAILED(hr) || !k) { wchar_t b[160]; swprintf(b, 160, L"Pencere içeriği açılamadı (0x%08lX). Programı kapatıp yeniden dene.", (unsigned long)hr); olumcul(b); }
    g_k = k; k->AddRef(); k->get_CoreWebView2(&g_w);
    IID i2; IIDFromString(L"{c979903e-d4ca-4228-92eb-47ee3fa96eab}", &i2); ICoreWebView2Controller2* k2 = 0; if (SUCCEEDED(k->QueryInterface(i2, (void**)&k2)) && k2) { COREWEBVIEW2_COLOR c{255, 0, 0, 0}; k2->put_DefaultBackgroundColor(c); k2->Release(); }
    ICoreWebView2Settings* s = 0; if (SUCCEEDED(g_w->get_Settings(&s)) && s) { s->put_AreDevToolsEnabled(FALSE); s->put_AreDefaultContextMenusEnabled(FALSE); s->put_IsStatusBarEnabled(FALSE); s->put_IsZoomControlEnabled(FALSE); s->put_AreHostObjectsAllowed(FALSE);
        // F1-F7 sekmeleri açar; tarayıcının kendi kısayolları (F5 yenile, F3 bul) kapatılır.
        IID i3; IIDFromString(L"{fdb5ab74-af33-4854-84f0-0a631deb5eba}", &i3); ICoreWebView2Settings3* s3 = 0; if (SUCCEEDED(s->QueryInterface(i3, (void**)&s3)) && s3) { s3->put_AreBrowserAcceleratorKeysEnabled(FALSE); s3->Release(); }
        s->Release(); }
    EventRegistrationToken t;
    auto* mesaj = new Cb<ICoreWebView2WebMessageReceivedEventHandler, ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*>(L"{57213f19-00e6-49fa-8e07-898ea01ecbd2}", [](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* a) { LPWSTR m = 0; if (SUCCEEDED(a->TryGetWebMessageAsString(&m)) && m) komut(m); CoTaskMemFree(m); return S_OK; });
    g_w->add_WebMessageReceived(mesaj, &t); mesaj->Release();
    // Sayfa dışarı çıkmaz: yalnız gömülü arayüz yüklenir.
    auto* git = new Cb<ICoreWebView2NavigationStartingEventHandler, ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs*>(L"{9adbe429-f36d-432b-9ddc-f8881fbd76e3}", [](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs* a) { LPWSTR u = 0; a->get_Uri(&u); std::wstring y = u ? u : L""; CoTaskMemFree(u); if (y.rfind(L"data:", 0) != 0 && y.rfind(L"about:", 0) != 0) a->put_Cancel(TRUE); return S_OK; });
    g_w->add_NavigationStarting(git, &t); git->Release();
    boyutla(); g_w->NavigateToString(u16(kaynak(1)).c_str()); k->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC); return S_OK;
}
static void webAc() {
    std::wstring d = g_klasor + L"\\WebView2Loader.dll"; dosyaYaz(d, kaynak(2)); HMODULE m = LoadLibraryExW(d.c_str(), 0, LOAD_WITH_ALTERED_SEARCH_PATH);
    using Ac = HRESULT(STDAPICALLTYPE*)(PCWSTR, PCWSTR, ICoreWebView2EnvironmentOptions*, ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler*); auto ac = m ? (Ac)(void*)GetProcAddress(m, "CreateCoreWebView2EnvironmentWithOptions") : 0;
    if (!ac) olumcul(L"WebView2Loader.dll yüklenemedi. Güvenlik programın dosyayı engellemiş olabilir.");
    auto* h = new Cb<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, HRESULT, ICoreWebView2Environment*>(L"{4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d}", [](HRESULT hr, ICoreWebView2Environment* e) -> HRESULT {
        if (FAILED(hr) || !e) { olumcul(L"Microsoft Edge WebView2 bulunamadı ya da açılamadı.\n\nMicrosoft'un sitesinden \"WebView2 Runtime\" (Evergreen) kurup programı yeniden aç."); }
        auto* c = new Cb<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, HRESULT, ICoreWebView2Controller*>(L"{6c4819f3-c9b7-4260-8127-c9f5bde7f68c}", webHazir); HRESULT r = e->CreateCoreWebView2Controller(g_h, c); c->Release(); return r; });
    HRESULT hr = ac(0, (g_klasor + L"\\web").c_str(), 0, h); h->Release();
    if (FAILED(hr)) olumcul(L"Microsoft Edge WebView2 bulunamadı.\n\nMicrosoft'un sitesinden \"WebView2 Runtime\" (Evergreen) kurup programı yeniden aç.");
}
static LRESULT CALLBACK pencere(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_SIZE: if (g_k) g_k->put_IsVisible(w != SIZE_MINIMIZED); boyutla(); return 0;
    case WM_MOVE: if (g_k) g_k->NotifyParentWindowPositionChanged(); return 0;
    case WM_SETFOCUS: if (g_k) g_k->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC); return 0;
    case WM_DPICHANGED: { RECT* r = (RECT*)l; SetWindowPos(h, 0, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE); return 0; }
    case WM_GETMINMAXINFO: { UINT d = GetDpiForWindow(h); if (!d) d = 96; ((MINMAXINFO*)l)->ptMinTrackSize = {MulDiv(980, d, 96), MulDiv(660, d, 96)}; return 0; }
    case WM_JSON: { std::unique_ptr<std::string> p((std::string*)l); if (g_w) g_w->PostWebMessageAsJson(u16(*p).c_str()); if (p->find("Sonuc\"") != std::string::npos) { FLASHWINFO f{sizeof f, h, FLASHW_ALL | FLASHW_TIMERNOFG, 4, 0}; FlashWindowEx(&f); } return 0; }
    case WM_CLOSE: g_dur = true; ShowWindow(h, SW_HIDE); if (g_is.joinable()) g_is.join(); bekciBitir(); if (g_k) g_k->Close(); DestroyWindow(h); return 0;
    case WM_ENDSESSION: if (w) { g_dur = true; bekciBitir(); } return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    case WM_ERASEBKGND: { RECT r; GetClientRect(h, &r); FillRect((HDC)w, &r, (HBRUSH)GetStockObject(BLACK_BRUSH)); return 1; }
    }
    return DefWindowProcW(h, m, w, l);
}
int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    CreateMutexW(0, FALSE, L"AXG-Optimizasyon-tek"); if (GetLastError() == ERROR_ALREADY_EXISTS) { HWND e = FindWindowW(L"AxgOptimizasyon", 0); wchar_t b[64] = L""; if (e) GetWindowTextW(e, b, 64); if (e && wcscmp(b, PROGRAM L" " SURUM)) { MessageBoxW(0, (std::wstring(b) + L" açık. İkisi aynı ayarları yönettiği için birlikte çalışmaz. Önce onu kapat.").c_str(), PROGRAM, MB_ICONINFORMATION); return 0; } if (e) { ShowWindow(e, SW_RESTORE); SetForegroundWindow(e); } return 0; }
    CoInitializeEx(0, COINIT_APARTMENTTHREADED); WSADATA wd; WSAStartup(MAKEWORD(2, 2), &wd);
    PWSTR p = 0; if (FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, 0, &p))) olumcul(L"Kullanıcı klasörü bulunamadı."); g_klasor = std::wstring(p) + L"\\AXG Optimizasyon"; CoTaskMemFree(p); CreateDirectoryW(g_klasor.c_str(), 0);
    WNDCLASSEXW c{}; c.cbSize = sizeof c; c.lpfnWndProc = pencere; c.hInstance = hi; c.lpszClassName = L"AxgOptimizasyon"; c.hCursor = LoadCursorW(0, IDC_ARROW); c.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); c.hIconSm = c.hIcon; RegisterClassExW(&c);
    UINT d = GetDpiForSystem(); if (!d) d = 96; RECT is; SystemParametersInfoW(SPI_GETWORKAREA, 0, &is, 0); int en = std::min<int>(MulDiv(1120, d, 96), is.right - is.left), boy = std::min<int>(MulDiv(760, d, 96), is.bottom - is.top);
    g_h = CreateWindowExW(0, c.lpszClassName, PROGRAM L" " SURUM, WS_OVERLAPPEDWINDOW, is.left + (is.right - is.left - en) / 2, is.top + (is.bottom - is.top - boy) / 2, en, boy, 0, 0, hi, 0);
    BOOL koyu = TRUE; DwmSetWindowAttribute(g_h, 20, &koyu, sizeof koyu); ShowWindow(g_h, SW_SHOW); UpdateWindow(g_h); webAc();
    MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
