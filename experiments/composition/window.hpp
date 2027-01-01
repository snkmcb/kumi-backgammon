#pragma once

#include "gpu.hpp"
#include <windowsx.h>

namespace probe {
struct Window {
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
            try { return self->event(msg, w, l); }
            catch (...) {
                self->failure = std::current_exception();
                self->closing = true;
                return 0;
            }
        }
        return DefWindowProcW(hwnd, msg, w, l);
    }

    Window() {
        WNDCLASSW wc{};
        wc.lpfnWndProc = route;
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.lpszClassName = L"KumiComposition";
        require(RegisterClassW(&wc), "register window");
        handle = CreateWindowW(wc.lpszClassName, L"Kumi Backgammon | Composition",
            WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 720, 480,
            nullptr, nullptr, wc.hInstance, nullptr);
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
        case WM_CLOSE: closing = true; break;
        case WM_PAINT: ValidateRect(handle, nullptr); break;
        case WM_SIZE: interrupt(); resized = true; break;
        case WM_DPICHANGED: {
            auto r = reinterpret_cast<RECT*>(l);
            interrupt();
            resized = true;
            SetWindowPos(handle, nullptr, r->left, r->top, r->right-r->left, r->bottom-r->top,
                         SWP_NOZORDER | SWP_NOACTIVATE);
            break;
        }
        case WM_KILLFOCUS: case WM_CANCELMODE: interrupt(); break;
        case WM_CAPTURECHANGED: scene.cancel(); break;
        case WM_LBUTTONDOWN:
            if (!resized) {
                scene.down(p);
                if (scene.owner != Scene::Owner::none) SetCapture(handle);
            }
            break;
        case WM_MOUSEMOVE: scene.move(p); break;
        case WM_LBUTTONUP: scene.up(p); interrupt(); break;
        case WM_KEYDOWN:
            if (w == VK_ESCAPE) {
                if (scene.owner == Scene::Owner::none) closing = true;
                else interrupt();
            }
            if (w == VK_F1 && !(l & (1 << 30))) {
                interrupt();
                require(DialogBoxParamW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(101), handle,
                                                controls, reinterpret_cast<LPARAM>(this)) != -1, "controls dialog");
                SetFocus(handle);
            }
            break;
        default: return DefWindowProcW(handle, msg, w, l);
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
} // namespace probe
