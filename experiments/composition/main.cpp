#include "scene.hpp"
#include "platform/window.hpp"

using namespace probe;

void smoke(Window<Scene>& win, Gpu& gpu) {
    win.pump();
    win.paint(gpu, true);
    auto& scene = win.scene;
    auto pointer = [&](UINT message, float y) {
        SendMessageW(win.handle, message, 0, MAKELPARAM(gpu.extent.width / 2, int(gpu.extent.height * y)));
        if (win.failure) std::rethrow_exception(win.failure);
    };
    auto drag = [&](float from, float to) {
        pointer(WM_LBUTTONDOWN, from);
        pointer(WM_MOUSEMOVE, to);
        pointer(WM_LBUTTONUP, to);
        require(scene.owner == Scene::Owner::none, "release");
    };
    drag(.2f, .5f);
    require(!scene.drops && !scene.clicks, "board capture");
    drag(.5f, .2f);
    require(!scene.drops && !scene.clicks, "button capture");
    drag(.2f, .2f);
    require(scene.drops == 1 && !scene.clicks, "point activation");
    for (auto message : {WM_CAPTURECHANGED, WM_CANCELMODE, WM_KILLFOCUS}) {
        pointer(WM_LBUTTONDOWN, .5f);
        SendMessageW(win.handle, message, 0, 0);
        pointer(WM_LBUTTONUP, .5f);
        require(!scene.clicks, "interrupted click");
    }
    pointer(WM_LBUTTONDOWN, .5f);
    win.testDialog = true;
    SendMessageW(win.handle, WM_KEYDOWN, VK_F1, 0);
    win.testDialog = false;
    require(win.sawDialog && GetFocus() == win.handle && !GetCapture(), "modal focus and capture");
    pointer(WM_LBUTTONUP, .5f);
    require(!scene.clicks, "modal cancellation");
    drag(.5f, .5f);
    require(scene.clicks == 1, "button activation");
    win.paint(gpu);
    for (int i = 0; i < 8; ++i) {
        pointer(WM_LBUTTONDOWN, .5f);
        SetWindowPos(win.handle, nullptr, 0, 0, 520 + i * 32, 380 + i * 20, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        win.pump();
        win.paint(gpu, false, i % 2 ? 1.5f : 1.f);
        pointer(WM_LBUTTONUP, .5f);
        require(scene.clicks == 1 + 2 * i, "resize cancellation");
        drag(.8f, .8f);
        require(scene.drops == 2 + i, "scaled point");
        drag(.5f, .5f);
        drag(.5f, .5f);
        require(scene.clicks == 3 + 2 * i, "scaled button");
    }
    ShowWindow(win.handle, SW_MINIMIZE);
    win.pump();
    require(IsIconic(win.handle), "minimize");
    ShowWindow(win.handle, SW_RESTORE);
    win.pump();
    win.paint(gpu);
    require(!IsIconic(win.handle), "restore");
    SendMessageW(win.handle, WM_CLOSE, 0, 0);
    require(win.closing, "close");
    std::cout << "Rendered " << gpu.frame << " frames\n";
}

int main(int argc, char** argv) try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool test = argc == 2 && std::string_view(argv[1]) == "--smoke";
    Window<Scene> win;
    if (test) {
        {
            Gpu gpu(win.handle, true);
            smoke(win, gpu);
        }
        require(validationErrors == 0, "Vulkan validation errors");
        std::cout << "Smoke passed, zero validation errors\n";
        return 0;
    }
    Gpu gpu(win.handle, false);
    while (!win.closing) {
        win.pump();
        if (win.closing) break;
        if (win.repaint && !IsIconic(win.handle))
            win.paint(gpu);
        else
            WaitMessage();
    }
    return 0;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
