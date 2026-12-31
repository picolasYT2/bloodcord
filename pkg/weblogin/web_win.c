// The login window: Edge's engine (WebView2) showing Discord's own page.
//
// Nothing is put into the page and nothing is read from it. The page signs in by itself, with
// whatever captcha Discord asks the person for, and then calls Discord's API; the Authorization
// it sends there is the login. The profile is private, in a folder of its own that goes away.
#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#define COBJMACROS
#include <windows.h>
#include <objbase.h>
#include <shellapi.h>
#include <string.h>
#include <wchar.h>
#include "WebView2.h"
#include "web.h"
#include <stdio.h>
#define T(...) do { fprintf(stderr, "[web %lu] ", GetTickCount()); fprintf(stderr, __VA_ARGS__); fprintf(stderr, "\n"); fflush(stderr); } while (0)

enum { TOKEN_CAP = 512, URL_CAP = 512, LOOK_MS = 100, LOOK_TIMER = 1 };

static volatile LONG g_close;
static volatile LONG g_quit;

typedef struct Login {
    wchar_t site[URL_CAP];
    wchar_t api[URL_CAP];
    wchar_t start[URL_CAP];
    wchar_t folder[MAX_PATH];
    HWND window;
    ICoreWebView2Environment *env;
    ICoreWebView2Controller *controller;
    ICoreWebView2 *view;
    UINT32 browser;
    char token[TOKEN_CAP];
    size_t token_len;
    int32_t status;
} Login;

// One window at a time; only its thread touches it after it starts.
static Login g;

static void finish(int32_t status) {
    g.status = status;
    if (g.window) DestroyWindow(g.window);
}

// Handlers live as long as the program: counting references has nothing to free.
static ULONG STDMETHODCALLTYPE keep(void *self) { (void)self; return 1; }

#define HANDLER_QUERY(Type) \
    static HRESULT STDMETHODCALLTYPE Type##_query(I##Type *self, REFIID iid, void **out) { \
        if (IsEqualIID(iid, &IID_IUnknown) || IsEqualIID(iid, &IID_I##Type)) { *out = self; return S_OK; } \
        *out = NULL; \
        return E_NOINTERFACE; \
    }
#define HANDLER(Type, name, invoke) \
    HANDLER_QUERY(Type) \
    static I##Type##Vtbl name##_table = {Type##_query, (ULONG(STDMETHODCALLTYPE *)(I##Type *))keep, \
                                         (ULONG(STDMETHODCALLTYPE *)(I##Type *))keep, invoke}; \
    static I##Type name = {&name##_table};

static BOOL starts_with(const wchar_t *text, const wchar_t *start) { return wcsncmp(text, start, wcslen(start)) == 0; }

// Is `url` a page of the site, and not of one whose name only begins like it?
static BOOL on_site(const wchar_t *url) {
    if (!starts_with(url, g.site)) return FALSE;
    wchar_t next = url[wcslen(g.site)];
    return next == L'/' || next == L'?' || next == L'#' || next == L'\0';
}

// A login: one line of plain characters, long enough to be one.
static BOOL take_token(const wchar_t *value) {
    size_t n = wcslen(value);
    if (n < 20 || n >= TOKEN_CAP) return FALSE;
    for (size_t i = 0; i < n; i++) if (value[i] <= L' ' || value[i] > L'~') return FALSE;
    for (size_t i = 0; i < n; i++) g.token[i] = (char)value[i];
    g.token_len = n;
    return TRUE;
}

static HRESULT STDMETHODCALLTYPE on_request(ICoreWebView2WebResourceRequestedEventHandler *self, ICoreWebView2 *view,
                                            ICoreWebView2WebResourceRequestedEventArgs *args) {
    (void)self; (void)view;
    T("request");
    if (g.token_len) return S_OK;
    ICoreWebView2WebResourceRequest *request = NULL;
    ICoreWebView2HttpRequestHeaders *headers = NULL;
    LPWSTR uri = NULL, value = NULL;
    BOOL has = FALSE;
    if (SUCCEEDED(ICoreWebView2WebResourceRequestedEventArgs_get_Request(args, &request)) && request &&
        SUCCEEDED(ICoreWebView2WebResourceRequest_get_Uri(request, &uri)) && uri && starts_with(uri, g.api) &&
        SUCCEEDED(ICoreWebView2WebResourceRequest_get_Headers(request, &headers)) && headers &&
        SUCCEEDED(ICoreWebView2HttpRequestHeaders_Contains(headers, L"Authorization", &has)) && has &&
        SUCCEEDED(ICoreWebView2HttpRequestHeaders_GetHeader(headers, L"Authorization", &value)) && value) {
        // (Closed from the message loop: the view can't go away inside its own call.)
        if (take_token(value)) PostMessageW(g.window, WM_CLOSE, 0, 0);
        SecureZeroMemory(value, wcslen(value) * sizeof(wchar_t));
    }
    CoTaskMemFree(value);
    CoTaskMemFree(uri);
    if (headers) ICoreWebView2HttpRequestHeaders_Release(headers);
    if (request) ICoreWebView2WebResourceRequest_Release(request);
    return S_OK;
}
HANDLER(CoreWebView2WebResourceRequestedEventHandler, request_handler, on_request)

// The window itself stays on the site. (A captcha is a frame inside the page: that is let be.)
static HRESULT STDMETHODCALLTYPE on_navigation(ICoreWebView2NavigationStartingEventHandler *self, ICoreWebView2 *view,
                                               ICoreWebView2NavigationStartingEventArgs *args) {
    (void)self; (void)view;
    LPWSTR uri = NULL;
    BOOL ok = SUCCEEDED(ICoreWebView2NavigationStartingEventArgs_get_Uri(args, &uri)) && uri && on_site(uri);
    T("navigation %ls ok=%d", uri, ok);
    if (!ok) ICoreWebView2NavigationStartingEventArgs_put_Cancel(args, TRUE);
    CoTaskMemFree(uri);
    return S_OK;
}
HANDLER(CoreWebView2NavigationStartingEventHandler, navigation_handler, on_navigation)

static HRESULT STDMETHODCALLTYPE on_new_window(ICoreWebView2NewWindowRequestedEventHandler *self, ICoreWebView2 *view,
                                               ICoreWebView2NewWindowRequestedEventArgs *args) {
    (void)self; (void)view;
    ICoreWebView2NewWindowRequestedEventArgs_put_Handled(args, TRUE);
    return S_OK;
}
HANDLER(CoreWebView2NewWindowRequestedEventHandler, new_window_handler, on_new_window)

static void fit(void) {
    if (!g.controller) return;
    RECT r;
    GetClientRect(g.window, &r);
    ICoreWebView2Controller_put_Bounds(g.controller, r);
}

static HRESULT STDMETHODCALLTYPE on_controller(ICoreWebView2CreateCoreWebView2ControllerCompletedHandler *self,
                                               HRESULT result, ICoreWebView2Controller *controller) {
    (void)self;
    T("controller %lx", result);
    if (FAILED(result) || !controller) { finish(WEB_FAILED); return S_OK; }
    ICoreWebView2Controller_AddRef(controller);
    g.controller = controller;
    if (FAILED(ICoreWebView2Controller_get_CoreWebView2(controller, &g.view)) || !g.view) { finish(WEB_FAILED); return S_OK; }
    ICoreWebView2_get_BrowserProcessId(g.view, &g.browser);
    ICoreWebView2Settings *settings = NULL;
    if (SUCCEEDED(ICoreWebView2_get_Settings(g.view, &settings)) && settings) {
        ICoreWebView2Settings_put_AreDevToolsEnabled(settings, FALSE);
        ICoreWebView2Settings_put_AreHostObjectsAllowed(settings, FALSE);
        ICoreWebView2Settings_put_IsWebMessageEnabled(settings, FALSE);
        ICoreWebView2Settings_Release(settings);
    }
    wchar_t filter[URL_CAP + 2];
    wcscpy_s(filter, URL_CAP + 2, g.api);
    wcscat_s(filter, URL_CAP + 2, L"*");
    EventRegistrationToken unused;
    HRESULT ok = ICoreWebView2_AddWebResourceRequestedFilter(g.view, filter, COREWEBVIEW2_WEB_RESOURCE_CONTEXT_ALL);
    if (SUCCEEDED(ok)) ok = ICoreWebView2_add_WebResourceRequested(g.view, &request_handler, &unused);
    if (SUCCEEDED(ok)) ok = ICoreWebView2_add_NavigationStarting(g.view, &navigation_handler, &unused);
    if (SUCCEEDED(ok)) ok = ICoreWebView2_add_NewWindowRequested(g.view, &new_window_handler, &unused);
    fit();
    if (SUCCEEDED(ok)) ok = ICoreWebView2_Navigate(g.view, g.start);
    if (FAILED(ok)) finish(WEB_FAILED);
    return S_OK;
}
HANDLER(CoreWebView2CreateCoreWebView2ControllerCompletedHandler, controller_handler, on_controller)

static HRESULT STDMETHODCALLTYPE on_environment(ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler *self,
                                                HRESULT result, ICoreWebView2Environment *env) {
    (void)self;
    T("environment %lx", result);
    if (FAILED(result) || !env) { finish(WEB_FAILED); return S_OK; }
    ICoreWebView2Environment_AddRef(env);
    g.env = env;
    // Private browsing, so that the login isn't written to the profile. No window without it.
    ICoreWebView2Environment10 *env10 = NULL;
    ICoreWebView2ControllerOptions *options = NULL;
    HRESULT ok = ICoreWebView2Environment_QueryInterface(env, &IID_ICoreWebView2Environment10, (void **)&env10);
    if (SUCCEEDED(ok)) ok = ICoreWebView2Environment10_CreateCoreWebView2ControllerOptions(env10, &options);
    if (SUCCEEDED(ok)) ok = ICoreWebView2ControllerOptions_put_IsInPrivateModeEnabled(options, TRUE);
    if (SUCCEEDED(ok)) ok = ICoreWebView2Environment10_CreateCoreWebView2ControllerWithOptions(env10, g.window, options, &controller_handler);
    if (options) ICoreWebView2ControllerOptions_Release(options);
    if (env10) ICoreWebView2Environment10_Release(env10);
    if (FAILED(ok)) finish(WEB_FAILED);
    return S_OK;
}
HANDLER(CoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, environment_handler, on_environment)

static LRESULT CALLBACK window_proc(HWND window, UINT message, WPARAM wp, LPARAM lp) {
    switch (message) {
        case WM_SIZE: fit(); return 0;
        case WM_SETFOCUS:
            if (g.controller) ICoreWebView2Controller_MoveFocus(g.controller, COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);
            return 0;
        case WM_DPICHANGED: {
            const RECT *r = (const RECT *)lp;
            SetWindowPos(window, NULL, r->left, r->top, r->right - r->left, r->bottom - r->top, SWP_NOZORDER | SWP_NOACTIVATE);
            return 0;
        }
        case WM_TIMER:
            if (g_close || g_quit) DestroyWindow(window);
            return 0;
        case WM_CLOSE: T("close"); DestroyWindow(window); return 0;
        case WM_DESTROY:
            T("destroy");
            KillTimer(window, LOOK_TIMER);
            if (g.controller) ICoreWebView2Controller_Close(g.controller);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(window, message, wp, lp);
}

// Deletes the profile once the browser has let go of it.
static void remove_profile(HANDLE browser) {
    if (!g.folder[0]) return;
    if (browser) WaitForSingleObject(browser, 5000);
    wchar_t from[MAX_PATH + 1] = {0};
    wcscpy_s(from, MAX_PATH, g.folder);
    SHFILEOPSTRUCTW op = {0};
    op.wFunc = FO_DELETE;
    op.pFrom = from;
    op.fFlags = FOF_NO_UI;
    for (int i = 0; i < 20 && GetFileAttributesW(g.folder) != INVALID_FILE_ATTRIBUTES; i++) {
        SHFileOperationW(&op);
        if (GetFileAttributesW(g.folder) == INVALID_FILE_ATTRIBUTES) return;
        Sleep(100);
    }
}

static BOOL make_profile(void) {
    wchar_t temp[MAX_PATH];
    DWORD n = GetTempPathW(MAX_PATH, temp);
    if (n == 0 || n > MAX_PATH - 64) return FALSE;
    GUID id;
    wchar_t name[40];
    if (FAILED(CoCreateGuid(&id)) || StringFromGUID2(&id, name, 40) == 0) return FALSE;
    wcscpy_s(g.folder, MAX_PATH, temp);
    wcscat_s(g.folder, MAX_PATH, L"BloodCord-");
    wcscat_s(g.folder, MAX_PATH, name);
    if (CreateDirectoryW(g.folder, NULL)) return TRUE;
    g.folder[0] = L'\0';
    return FALSE;
}

static DWORD WINAPI run(void *unused) {
    (void)unused;
    // A thread of its own: WebView2 needs one with a single-threaded apartment and messages.
    if (FAILED(CoInitializeEx(NULL, COINIT_APARTMENTTHREADED))) { g.status = WEB_FAILED; return 0; }
    if (!make_profile()) { g.status = WEB_FAILED; CoUninitialize(); return 0; }
    HINSTANCE self = GetModuleHandleW(NULL);
    WNDCLASSEXW cls = {0};
    cls.cbSize = sizeof cls;
    cls.lpfnWndProc = window_proc;
    cls.hInstance = self;
    cls.hCursor = LoadCursorW(NULL, (LPCWSTR)IDC_ARROW);
    cls.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    cls.lpszClassName = L"BloodCordWebLogin";
    RegisterClassExW(&cls);
    UINT dpi = GetDpiForSystem();
    g.window = CreateWindowExW(0, cls.lpszClassName, L"Entrar en Discord - BloodCord", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                               CW_USEDEFAULT, MulDiv(960, (int)dpi, 96), MulDiv(760, (int)dpi, 96), NULL, NULL, self, NULL);
    if (g.window) {
        ShowWindow(g.window, SW_SHOWNORMAL);
        SetForegroundWindow(g.window);
        SetTimer(g.window, LOOK_TIMER, LOOK_MS, NULL);
        HRESULT ok = CreateCoreWebView2EnvironmentWithOptions(NULL, g.folder, NULL, &environment_handler);
        if (FAILED(ok)) finish(ok == HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND) ? WEB_NO_RUNTIME : WEB_FAILED);
        MSG m;
        while (GetMessageW(&m, NULL, 0, 0) > 0) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
    } else {
        g.status = WEB_FAILED;
    }
    T("loop over");
    HANDLE browser = g.browser ? OpenProcess(SYNCHRONIZE, FALSE, g.browser) : NULL;
    if (g.view) ICoreWebView2_Release(g.view);
    if (g.controller) ICoreWebView2Controller_Release(g.controller);
    if (g.env) ICoreWebView2Environment_Release(g.env);
    remove_profile(browser);
    if (browser) CloseHandle(browser);
    T("cleaned");
    CoUninitialize();
    return 0;
}

// Copies UTF-8 to `out`; false if it doesn't fit.
static BOOL widen(const uint8_t *text, size_t len, wchar_t *out, int cap) {
    if (len == 0 || len >= URL_CAP / 2) return FALSE;
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, (const char *)text, (int)len, out, cap - 1);
    if (n <= 0) return FALSE;
    out[n] = L'\0';
    return TRUE;
}

int32_t bloodcord_web_login(const uint8_t *site, size_t site_len, const uint8_t *page, size_t page_len,
                            uint8_t *out, size_t out_cap, uint64_t *out_len) {
    *out_len = 0;
    static volatile LONG busy;
    if (InterlockedCompareExchange(&busy, 1, 0) != 0) return WEB_FAILED;
    InterlockedExchange(&g_close, 0);
    memset(&g, 0, sizeof g);
    g.status = WEB_CLOSED;
    wchar_t path[URL_CAP];
    int32_t result = WEB_FAILED;
    if (widen(site, site_len, g.site, URL_CAP) && widen(page, page_len, path, URL_CAP) &&
        wcslen(g.site) + wcslen(path) < URL_CAP - 8) {
        wcscpy_s(g.api, URL_CAP, g.site);
        wcscat_s(g.api, URL_CAP, L"/api/");
        wcscpy_s(g.start, URL_CAP, g.site);
        wcscat_s(g.start, URL_CAP, path);
        HANDLE thread = g_quit ? NULL : CreateThread(NULL, 0, run, NULL, 0, NULL);
        if (thread) {
            WaitForSingleObject(thread, INFINITE);
            CloseHandle(thread);
            result = g.status;
            if (g.token_len && g.token_len <= out_cap) {
                memcpy(out, g.token, g.token_len);
                *out_len = g.token_len;
                result = WEB_OK;
            }
        } else if (g_quit) {
            result = WEB_CLOSED;
        }
    }
    SecureZeroMemory(&g, sizeof g);
    InterlockedExchange(&busy, 0);
    return result;
}

void bloodcord_web_close(uint32_t for_good) {
    if (for_good) InterlockedExchange(&g_quit, 1);
    InterlockedExchange(&g_close, 1);
}
