#pragma once

#include "gpu.hpp"
#include "resources/resource.h"
#include <windowsx.h>

namespace host {
template<class Scene> struct Window {
    Scene scene;
    HWND handle{};
    bool resized = true, closing = false, repaint = true;
    std::exception_ptr failure;
    bool testDialog = false, sawDialog = false;

    static INT_PTR CALLBACK controls(HWND dialog, UINT msg, WPARAM w, LPARAM l) {
        if (msg == WM_INITDIALOG) {
            auto& win = *reinterpret_cast<Window*>(l);
            HWND ok = GetDlgItem(dialog, IDOK);
            SetFocus(ok);
            if (win.testDialog) {
                win.sawDialog = !IsWindowEnabled(win.handle) && GetFocus() == ok;
                PostMessageW(dialog, WM_COMMAND, IDOK, 0);
            }
            return FALSE;
        }
        if (msg == WM_COMMAND && (LOWORD(w) == IDOK || LOWORD(w) == IDCANCEL)) {
            EndDialog(dialog, LOWORD(w));
            return TRUE;
        }
        return FALSE;
    }

    static LRESULT CALLBACK route(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
        auto self = reinterpret_cast<Window*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (self) {
            try {
                return self->event(msg, w, l);
            } catch (...) {
                self->failure = std::current_exception();
                self->closing = true;
                return 0;
            }
        }
        return DefWindowProcW(hwnd, msg, w, l);
    }

    Window(const wchar_t* title = L"Kumi Backgammon | Composition", int width = 720, int height = 480) {
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = route;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"KumiComposition";
        auto icon = [&](int x, int y) {
            return static_cast<HICON>(LoadImageW(wc.hInstance, MAKEINTRESOURCEW(IDI_BACKGAMMON), IMAGE_ICON,
                                                 GetSystemMetrics(x), GetSystemMetrics(y), LR_SHARED));
        };
        wc.hIcon = icon(SM_CXICON, SM_CYICON);
        wc.hIconSm = icon(SM_CXSMICON, SM_CYSMICON);
        require(wc.hIcon && wc.hIconSm, "load game icons");
        require(RegisterClassExW(&wc), "register window");
        handle = CreateWindowW(wc.lpszClassName, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, width,
                               height, nullptr, nullptr, wc.hInstance, nullptr);
        require(handle != nullptr, "create window");
        SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        ShowWindow(handle, SW_SHOWNOACTIVATE);
    }
    ~Window() {
        SetWindowLongPtrW(handle, GWLP_USERDATA, 0);
        DestroyWindow(handle);
    }
    void interrupt() {
        scene.cancel();
        if (GetCapture() == handle) ReleaseCapture();
    }
    LRESULT event(UINT msg, WPARAM w, LPARAM l) {
        Point p{GET_X_LPARAM(l) / scene.scale, GET_Y_LPARAM(l) / scene.scale};
        switch (msg) {
            case WM_CLOSE:
                closing = true;
                break;
            case WM_PAINT:
                ValidateRect(handle, nullptr);
                break;
            case WM_SIZE:
                interrupt();
                resized = true;
                break;
            case WM_DPICHANGED: {
                auto r = reinterpret_cast<RECT*>(l);
                interrupt();
                resized = true;
                SetWindowPos(handle, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                             SWP_NOZORDER | SWP_NOACTIVATE);
                break;
            }
            case WM_KILLFOCUS:
            case WM_CANCELMODE:
                interrupt();
                break;
            case WM_CAPTURECHANGED:
                scene.cancel();
                break;
            case WM_LBUTTONDOWN:
                if (!resized) {
                    scene.down(p);
                    if (scene.owner != Scene::Owner::none) SetCapture(handle);
                }
                break;
            case WM_MOUSEMOVE:
                scene.move(p);
                break;
            case WM_LBUTTONUP:
                scene.up(p);
                interrupt();
                break;
            case WM_KEYDOWN:
                if (l & (1 << 30)) break;
                if (w == VK_F1) {
                    interrupt();
                    require(DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), handle, controls,
                                            reinterpret_cast<LPARAM>(this)) != -1,
                            "controls dialog");
                    SetFocus(handle);
                } else if (scene.owner != Scene::Owner::none) {
                    if (w == VK_ESCAPE) interrupt();
                } else if (scene.key(unsigned(w)))
                    closing = true;
                break;
            default:
                return DefWindowProcW(handle, msg, w, l);
        }
        repaint = true;
        return 0;
    }
    void pump() {
        MSG msg;
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        if (failure) std::rethrow_exception(failure);
    }
    void paint(Gpu& gpu, bool capture = false, float scale = 0) {
        if (IsIconic(handle)) return;
        gpu.dirty |= resized;
        gpu.draw(scene, scale ? scale : GetDpiForWindow(handle) / 96.f, capture);
        resized = repaint = gpu.dirty;
    }
};
} // namespace host
