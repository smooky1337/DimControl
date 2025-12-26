#include <Windows.h>
#include <CommCtrl.h>
#include <shellapi.h>

#pragma comment(lib, "Comctl32.lib")

BYTE g_opacity = 50;
HWND g_hwndOverlay = nullptr;
HWND g_hwndSlider = nullptr;


void UpdateOverlayOpacity(BYTE opacity) {
    SetLayeredWindowAttributes(g_hwndOverlay, 0, (opacity * 230) / 90, LWA_ALPHA);
}


LRESULT CALLBACK SliderWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_HSCROLL:
        if (g_hwndSlider) {
            int pos = SendMessage(g_hwndSlider, TBM_GETPOS, 0, 0);
            UpdateOverlayOpacity((BYTE)pos);
        }
        break;

    case WM_ACTIVATE:
        if (LOWORD(wParam) == WA_INACTIVE)
            DestroyWindow(hwnd);
        break;

    case WM_DESTROY:
        if (g_hwndSlider)
            g_opacity = (BYTE)SendMessage(g_hwndSlider, TBM_GETPOS, 0, 0);
        g_hwndSlider = nullptr;
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}


HWND CreateSliderWindow() {
    HWND hwndSliderWnd = CreateWindowEx(
        WS_EX_TOOLWINDOW | WS_EX_TOPMOST,
        L"STATIC", nullptr,
        WS_POPUP, 0, 0, 220, 60,
        nullptr, nullptr, nullptr, nullptr
    );

    g_hwndSlider = CreateWindowEx(
        0, TRACKBAR_CLASS, nullptr,
        WS_CHILD | WS_VISIBLE | TBS_AUTOTICKS | TBS_TOOLTIPS,
        10, 15, 200, 30,
        hwndSliderWnd, nullptr, nullptr, nullptr
    );

    SendMessage(g_hwndSlider, TBM_SETRANGE, TRUE, MAKELPARAM(0, 90));
    SendMessage(g_hwndSlider, TBM_SETPOS, TRUE, g_opacity);
    SendMessage(g_hwndSlider, TBM_SETTICFREQ, 0, 0);

    POINT pt;
    GetCursorPos(&pt);
    SetWindowPos(hwndSliderWnd, HWND_TOPMOST, pt.x - 110, pt.y - 70, 220, 60, SWP_SHOWWINDOW);

    SetWindowLongPtr(hwndSliderWnd, GWLP_WNDPROC, (LONG_PTR)SliderWndProc);
    return hwndSliderWnd;
}


void ShowAboutWindow() {
    MessageBoxW(nullptr,
        L"Author: smooky1337\nGitHub: https://github.com/smooky1337\n\n"
        L"Dim Overlay is an open-source project written in C++.\n"
        L"It allows you to adjust your screen brightness beyond standard limits,\n"
        L"providing a customizable overlay for better visual comfort.\n\n"
        L"Feel free to explore, contribute, or report issues on GitHub!",
        L"About Dim Overlay",
        MB_OK | MB_ICONINFORMATION
    );
}


void ShowContextMenu(HWND hwnd) {
    POINT pt;
    GetCursorPos(&pt);

    HMENU hMenu = CreatePopupMenu();
    AppendMenu(hMenu, MF_STRING, 1, L"Adjust Brightness");
    AppendMenu(hMenu, MF_SEPARATOR, 0, nullptr);
    AppendMenu(hMenu, MF_STRING, 3, L"About");
    AppendMenu(hMenu, MF_STRING, 2, L"Exit");

    SetForegroundWindow(hwnd);
    TrackPopupMenu(hMenu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(hMenu);
}


LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    case WM_USER + 1:
        if (lParam == WM_RBUTTONUP || lParam == WM_LBUTTONUP)
            ShowContextMenu(hwnd);
        break;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case 1:
            if (!g_hwndSlider)
                CreateSliderWindow();
            else
                ShowWindow(g_hwndSlider, SW_SHOW);
            break;
        case 2:
            PostQuitMessage(0);
            break;
        case 3:
            ShowAboutWindow();
            break;
        }
        break;

    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}


int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int) {
    InitCommonControls();

    const wchar_t CLASS_NAME[] = L"DimOverlay";
    WNDCLASSEX wc = { sizeof(WNDCLASSEX), CS_HREDRAW | CS_VREDRAW, WndProc, 0, 0,
                      hInstance, nullptr, nullptr, (HBRUSH)GetStockObject(BLACK_BRUSH),
                      nullptr, CLASS_NAME, nullptr };
    RegisterClassEx(&wc);

    int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    int screenHeight = GetSystemMetrics(SM_CYSCREEN);

    g_hwndOverlay = CreateWindowEx(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        CLASS_NAME, L"Overlay",
        WS_POPUP, 0, 0, screenWidth, screenHeight,
        nullptr, nullptr, hInstance, nullptr
    );

    UpdateOverlayOpacity(g_opacity);
    ShowWindow(g_hwndOverlay, SW_SHOW);
    UpdateWindow(g_hwndOverlay);


    HICON hIcon;
    ExtractIconEx(L"C:\\Windows\\System32\\shell32.dll", 15, &hIcon, nullptr, 1);

    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = g_hwndOverlay;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_USER + 1;
    nid.hIcon = hIcon;
    wcscpy_s(nid.szTip, L"Dim Overlay");
    Shell_NotifyIcon(NIM_ADD, &nid);

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    Shell_NotifyIcon(NIM_DELETE, &nid);
    return 0;
}
