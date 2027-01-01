#include "platform/window.hpp"
#include "ui/classic.hpp"
#include "ui/board.hpp"

using namespace host;
using Desktop = Window<bg::Classic>;

#include "../../tests/classic.hpp"

int main(int argc, char **argv) try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    bool validate = argc == 2 && std::string_view(argv[1]) == "--smoke";
    bool test = validate || (argc == 2 && std::string_view(argv[1]) == "--package-smoke");
    bool bench = argc == 2 && std::string_view(argv[1]) == "--benchmark";
    Desktop win(L"Kumi Backgammon - Local single game (no matches)", 1216, 807);
    {
        Gpu gpu(win.handle, validate);
        if (test)
            smoke(win, gpu);
        else if (bench)
            benchmark(win, gpu);
        else
            while (!win.closing) {
                win.pump();
                if (win.closing)
                    break;
                if ((win.repaint || win.scene.spinning) && !IsIconic(win.handle))
                    win.paint(gpu);
                else
                    WaitMessage();
            }
    }
    require(validationErrors == 0, "Vulkan validation errors");
    if (validate)
        std::cout << "Classic and Material passed, zero validation errors\n";
    else if (test)
        std::cout << "Classic and Material passed without validation layers\n";
    return 0;
} catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
}
