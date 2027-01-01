#include "platform/window.hpp"
#include "ui/classic.hpp"
#include "ui/board.hpp"

using namespace host;
using Desktop = Window<bg::Classic>;

#include "../../tests/classic.hpp"

int main(int argc, char **argv) try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool test = argc == 2 && std::string_view(argv[1]) == "--smoke";
    Desktop win(L"Kumi Backgammon | Classic", 1216, 807);
    {
        Gpu gpu(win.handle, test);
        if (test)
            smoke(win, gpu);
        else
            while (!win.closing) {
                win.pump();
                if (win.closing)
                    break;
                if (win.repaint && !IsIconic(win.handle))
                    win.paint(gpu);
                else
                    WaitMessage();
            }
    }
    require(validationErrors == 0, "Vulkan validation errors");
    if (test)
        std::cout << "Classic passed, zero validation errors\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
