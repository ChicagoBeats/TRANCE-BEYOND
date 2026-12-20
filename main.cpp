// Trance Standalone: hosts the full Trance HTML synth in a native window (Microsoft Edge WebView2).
#include <windows.h>
#include <shellapi.h>
#include <wrl.h>
#include <string>
#include "WebView2.h"
#include "WebView2EnvironmentOptions.h"
using namespace Microsoft::WRL;

static HWND g_hwnd;
static ComPtr<ICoreWebView2Controller> g_ctrl;
static ComPtr<ICoreWebView2> g_wv;
static std::wstring g_dir;

static void Fallback() {
  MessageBoxW(g_hwnd, L"The WebView2 runtime was not found, so Trance will open in your web browser instead.\n"
    L"For the built-in window, install the Microsoft Edge WebView2 Runtime (version 109 is the last for Windows 7/8).",
    L"Trance", MB_OK);
  ShellExecuteW(nullptr, L"open", (g_dir + L"\\Trance.html").c_str(), nullptr, nullptr, SW_SHOWNORMAL);
  PostQuitMessage(0);
}

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  switch (m) {
    case WM_SIZE: if (g_ctrl) { RECT r; GetClientRect(h, &r); g_ctrl->put_Bounds(r); } break;
    case WM_DESTROY: PostQuitMessage(0); break;
  }
  return DefWindowProcW(h, m, w, l);
}

int WINAPI WinMain(HINSTANCE hi, HINSTANCE, LPSTR, int) {
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH);
  g_dir = p; g_dir = g_dir.substr(0, g_dir.find_last_of(L'\\'));
  WNDCLASSW wc{}; wc.lpfnWndProc = WndProc; wc.hInstance = hi; wc.lpszClassName = L"TranceWnd";
  wc.hCursor = LoadCursor(nullptr, IDC_ARROW); wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
  RegisterClassW(&wc);
  g_hwnd = CreateWindowW(L"TranceWnd", L"Trance", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, 1280, 720, nullptr, nullptr, hi, nullptr);

  auto opts = Make<CoreWebView2EnvironmentOptions>();
  opts->put_AdditionalBrowserArguments(L"--autoplay-policy=no-user-gesture-required");
  wchar_t la[MAX_PATH]; GetEnvironmentVariableW(L"LOCALAPPDATA", la, MAX_PATH);
  std::wstring ud = std::wstring(la) + L"\\Trance\\WebView2";

  HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(nullptr, ud.c_str(), opts.Get(),
    Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
      [](HRESULT r, ICoreWebView2Environment* env) -> HRESULT {
        if (FAILED(r) || !env) { Fallback(); return S_OK; }
        env->CreateCoreWebView2Controller(g_hwnd,
          Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
            [](HRESULT r2, ICoreWebView2Controller* c) -> HRESULT {
              if (FAILED(r2) || !c) { Fallback(); return S_OK; }
              g_ctrl = c; g_ctrl->get_CoreWebView2(&g_wv);
              RECT rc; GetClientRect(g_hwnd, &rc); g_ctrl->put_Bounds(rc);
              EventRegistrationToken tk;
              g_wv->add_PermissionRequested(Callback<ICoreWebView2PermissionRequestedEventHandler>(
                [](ICoreWebView2*, ICoreWebView2PermissionRequestedEventArgs* a) -> HRESULT {
                  a->put_State(COREWEBVIEW2_PERMISSION_STATE_ALLOW); return S_OK; }).Get(), &tk);
              std::wstring u;
              for (wchar_t ch : g_dir) { if (ch == L'\\') u += L'/'; else if (ch == L' ') u += L"%20"; else u += ch; }
              u = L"file:///" + u + L"/Trance.html";
              g_wv->Navigate(u.c_str());
              return S_OK; }).Get());
        return S_OK; }).Get());
  if (FAILED(hr)) Fallback();

  MSG m;
  while (GetMessageW(&m, nullptr, 0, 0)) { TranslateMessage(&m); DispatchMessageW(&m); }
  return 0;
}
