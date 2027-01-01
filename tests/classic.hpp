#pragma once

void smoke(Desktop &win, Gpu &gpu) {
    using namespace bg;
    win.pump();
    win.paint(gpu);
    auto &scene = win.scene;
    auto &play = scene.play;
    auto snapshot = [&] { return play.game.snapshot(); };
    auto send = [&](UINT msg, WPARAM w = 0, LPARAM l = 0) {
        SendMessageW(win.handle, msg, w, l);
        if (win.failure)
            std::rethrow_exception(win.failure);
    };
    auto key = [&](unsigned code) { send(WM_KEYDOWN, code); };
    auto center = [&](Rect r) {
        return MAKELPARAM(std::lround((r.origin.x + r.size.width / 2 + scene.offset.x) * scene.scale),
                          std::lround((r.origin.y + r.size.height / 2 + scene.offset.y) * scene.scale));
    };
    auto slot = [&](int p) {
        auto grid = scene.layout();
        return center(grid.slot(grid.mover, p));
    };
    auto button = [&](std::string_view id) {
        for (const auto &node : scene.runtime.inspection().elements)
            if (node.id == id && node.geometry)
                return center(node.geometry->border_box);
        throw std::runtime_error("missing control");
    };
    auto drag = [&](LPARAM a, LPARAM b) {
        send(WM_LBUTTONDOWN, 0, a);
        send(WM_MOUSEMOVE, 0, b);
        send(WM_LBUTTONUP, 0, b);
        require(!GetCapture(), "release capture");
    };
    auto click = [&](LPARAM a) { drag(a, a); };
    play.roll({3, 3});
    require(snapshot().phase == Phase::opening_roll, "tie");
    win.paint(gpu);
    play.roll({2, 1});
    click(slot(8));
    click(slot(5));
    require(play.alternatives.size() == 2, "two opening routes");
    win.paint(gpu, true);
    click(button("next"));
    require(play.route == 1, "change route");
    auto route = play.alternatives[1];
    click(button("accept"));
    require(snapshot().pending == route, "selected route");
    click(button("undo"));
    auto before = snapshot();
    click(button("accept"));
    click(button("accept"));
    require(snapshot() == before, "inactive confirm");
    click(slot(route.front().to));
    click(slot(route.front().to));
    require(snapshot() == before, "double click");
    key(VK_ESCAPE);
    require(before.pending.size() == 1, "undo one die");
    auto step = play.game.choices().front();
    drag(slot(step.from), button("undo"));
    drag(button("undo"), slot(step.to));
    drag(slot(step.from), slot(0));
    require(snapshot() == before, "invalid drops");
    for (auto msg : {WM_KILLFOCUS, WM_CANCELMODE, WM_CAPTURECHANGED, WM_KEYDOWN}) {
        send(WM_LBUTTONDOWN, 0, slot(step.from));
        send(WM_MOUSEMOVE, 0, slot(step.to));
        require(scene.dragging, "drag preview");
        send(msg, VK_ESCAPE);
        send(WM_LBUTTONUP, 0, slot(step.to));
        require(snapshot() == before && !scene.dragging, "interrupt drag");
    }
    send(WM_LBUTTONDOWN, 0, slot(step.from));
    win.testDialog = true;
    key(VK_F1);
    require(win.sawDialog && GetFocus() == win.handle && !GetCapture(), "modal focus");
    send(WM_LBUTTONUP, 0, slot(step.to));
    send(WM_LBUTTONDOWN, 0, slot(step.from));
    SetWindowPos(win.handle, nullptr, 0, 0, 1040, 740, SWP_NOMOVE | SWP_NOZORDER);
    win.pump();
    win.paint(gpu);
    send(WM_LBUTTONUP, 0, slot(step.to));
    require(snapshot() == before && !scene.dragging, "modal and resize cancellation");

    int passes = 0;
    for (bool pointer : {false, true}) {
        if (pointer)
            click(button("again"));
        else
            key('N');
        require(snapshot() == Snapshot{}, "restart");
        scene.rng.seed(pointer ? 7 : 1);
        std::mt19937 choice(42);
        int moves = 0;
        if (pointer)
            click(button("flip"));
        require(scene.flipped == pointer, "orientation");
        while (!snapshot().winner) {
            auto s = snapshot();
            require(s.revision < 3000, "game did not terminate");
            if (s.phase == Phase::moving) {
                auto steps = play.game.choices();
                auto next = steps[choice() % steps.size()];
                if (pointer) {
                    if (moves % 2)
                        drag(slot(next.from), slot(next.to));
                    else {
                        click(slot(next.from));
                        click(slot(next.to));
                    }
                } else {
                    for (int p : {next.from, next.to}) {
                        int attempts = 26;
                        while (play.focus != p && attempts--)
                            key(VK_RIGHT);
                        require(play.focus == p, "keyboard navigation");
                        key(VK_RETURN);
                    }
                }
                if (!play.alternatives.empty()) {
                    for (int i = 0; i < int(play.alternatives.size()) &&
                                    play.alternatives[play.route] != bg::Path{next};
                         ++i) {
                        if (pointer)
                            click(button("next"));
                        else
                            key(VK_TAB);
                    }
                    if (pointer)
                        click(button("accept"));
                    else
                        key(VK_RETURN);
                }
                require(snapshot().revision == s.revision + 1 && snapshot().pending.back() == next,
                        "move once");
                ++moves;
            } else if (s.phase == Phase::await_commit) {
                if (pointer)
                    click(button("accept"));
                else {
                    key(VK_RETURN);
                    send(WM_KEYDOWN, VK_RETURN, 1 << 30);
                }
                require(snapshot().revision == s.revision + 1, "confirm once");
            } else {
                if (pointer)
                    click(button("roll"));
                else
                    key(VK_SPACE);
                require(snapshot().revision == s.revision + 1, "roll once");
                if (snapshot().phase == Phase::await_roll) {
                    require(play.game.history().back().steps.empty() && snapshot().active != s.active,
                            "pass");
                    ++passes;
                    win.paint(gpu);
                }
            }
        }
        win.paint(gpu);
        require(snapshot().board.tray(*snapshot().winner).off == 15, "victory");
        std::cout << (pointer ? "Pointer" : "Keyboard") << " moves " << moves << ", winner "
                  << name(*snapshot().winner) << '\n';
    }
    require(passes > 0, "no forced pass exercised");
    std::cout << passes << " passes\n";
}
