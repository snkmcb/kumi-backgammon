#pragma once

void smoke(Desktop& win, Gpu& gpu) {
    using namespace bg;
    win.pump();
    require(GetClassLongPtrW(win.handle, GCLP_HICON) && GetClassLongPtrW(win.handle, GCLP_HICONSM),
            "window class icons");
    win.paint(gpu);
    auto& scene = win.scene;
    require(!gpu.glyphPages.empty(), "HUD glyph atlas");
    auto opening = scene.frame();
    for (const auto& command : opening.commands) {
        if (auto* label = std::get_if<DrawGlyphRun>(&command)) {
            for (const auto& glyph : label->run.glyphs) require(glyph.id && glyph.font.value, "missing HUD glyph");
            require(label->origin.x >= 0 && label->origin.x + label->run.metrics.size.width <= 1000,
                    "HUD text overflow");
        }
    }
    auto& play = scene.play;
    auto snapshot = [&] { return play.game.snapshot(); };
    auto send = [&](UINT msg, WPARAM w = 0, LPARAM l = 0) {
        SendMessageW(win.handle, msg, w, l);
        if (win.failure) std::rethrow_exception(win.failure);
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
        for (const auto& node : scene.runtime.inspection().elements)
            if (node.id == id && node.geometry) return center(node.geometry->border_box);
        throw std::runtime_error("missing control");
    };
    auto drag = [&](LPARAM a, LPARAM b) {
        send(WM_LBUTTONDOWN, 0, a);
        send(WM_MOUSEMOVE, 0, b);
        send(WM_LBUTTONUP, 0, b);
        require(!GetCapture(), "release capture");
    };
    auto click = [&](LPARAM a) { drag(a, a); };
    // Render extreme stacks without injecting a test position into the rules engine.
    struct StackPreview : Classic {
        UiDrawList frame() {
            Snapshot s;
            s.board = {};
            s.board.points[0] = 15;
            s.board.tray(Side::negative).bar = 15;
            require(s.board.valid(), "stack fixture");
            return Classic::frame(s);
        }
    } stacks;
    stacks.captureFile = "stacks.bmp";
    stacks.resize(gpu.extent.width, gpu.extent.height, scene.scale);
    gpu.draw(stacks, scene.scale, true);
    scene.rng.seed(1);
    do {
        key(VK_SPACE);
    } while (snapshot().phase == Phase::opening_roll);
    auto rolled = snapshot();
    require(scene.spinning && scene.spin(scene.land) == 0, "material roll");
    win.paint(gpu);
    SetWindowPos(win.handle, nullptr, 0, 0, 1080, 720, SWP_NOMOVE | SWP_NOZORDER);
    win.pump();
    // Sample mid-spin even on a slow validation device.
    scene.land = Classic::Clock::now() + std::chrono::milliseconds(160);
    scene.spinning = true;
    win.paint(gpu);
    require(snapshot() == rolled, "resize changed roll");
    key('R');
    win.paint(gpu);
    require(!scene.spinning && snapshot() == rolled, "skip changed faces");
    key('R');
    key('N');
    SetWindowPos(win.handle, nullptr, 0, 0, 1216, 807, SWP_NOMOVE | SWP_NOZORDER);
    win.pump();
    win.paint(gpu);
    play.roll({3, 3});
    require(snapshot().phase == Phase::opening_roll, "tie");
    win.paint(gpu);
    play.roll({2, 1});
    click(slot(8));
    click(slot(5));
    require(play.alternatives.size() == 2, "two opening routes");
    auto selected = snapshot();
    scene.captureFile = "material.bmp";
    win.paint(gpu, true);
    key('M');
    scene.captureFile = "classic.bmp";
    win.paint(gpu, true);
    require(!scene.material && selected == snapshot() && play.alternatives.size() == 2, "switch during choice");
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
    std::vector<Snapshot> replay;
    for (int run = 0; run < 3; ++run) {
        bool pointer = run != 0;
        if (run == 2) key('M');
        size_t frame = 0;
        if (pointer)
            click(button("again"));
        else
            key('N');
        require(snapshot() == Snapshot{}, "restart");
        scene.rng.seed(pointer ? 7 : 1);
        std::mt19937 choice(42);
        int moves = 0;
        if (run == 1) click(button("flip"));
        require(scene.flipped == pointer, "orientation");
        while (!snapshot().winner) {
            auto s = snapshot();
            if (run == 1) replay.push_back(s);
            if (run == 2) require(s == replay.at(frame++), "material replay mismatch");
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
                        while (play.focus != p && attempts--) key(VK_RIGHT);
                        require(play.focus == p, "keyboard navigation");
                        key(VK_RETURN);
                    }
                }
                if (!play.alternatives.empty()) {
                    for (int i = 0;
                         i < int(play.alternatives.size()) && play.alternatives[play.route] != bg::Path{next}; ++i) {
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
                require(snapshot().revision == s.revision + 1 && snapshot().pending.back() == next, "move once");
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
                    require(play.game.history().back().steps.empty() && snapshot().active != s.active, "pass");
                    ++passes;
                    win.paint(gpu);
                }
            }
        }
        win.paint(gpu);
        if (run == 1) replay.push_back(snapshot());
        if (run == 2) require(frame + 1 == replay.size() && replay.back() == snapshot(), "final replay");
        require(snapshot().board.tray(*snapshot().winner).off == 15, "victory");
        std::cout << (pointer ? "Pointer" : "Keyboard") << " moves " << moves << ", winner " << name(*snapshot().winner)
                  << '\n';
    }
    require(passes > 0, "no forced pass exercised");
    std::cout << passes << " passes\n";
    key('N');
    key('C');
    scene.rng.seed(8);
    for (int n = 0; !snapshot().winner; ++n) {
        require(n < 3000 && snapshot().active != Side::negative, "CPU handoff");
        if (snapshot().phase == Phase::moving || snapshot().phase == Phase::await_commit)
            key(VK_RETURN);
        else
            key(VK_SPACE);
        if (n == 10) {
            key('C');
            require(scene.cpuInk, "CPU changed midgame");
            win.paint(gpu);
        }
    }
    win.paint(gpu);
    std::cout << "CPU game turns " << play.game.history().size() << '\n';
    key('N');
    require(scene.cpuInk && snapshot() == Snapshot{}, "CPU restart");
    key('C');
    require(!scene.cpuInk, "local mode");
}

void benchmark(Desktop& win, Gpu& gpu) {
    using namespace bg;
    require(gpu.timestampBits > 0, "queue lacks timestamp support");
    gpu.timestamps = ra::QueryPool(gpu.device, vk::QueryPoolCreateInfo({}, vk::QueryType::eTimestamp, 2));
    auto mask = UINT64_MAX >> (64 - gpu.timestampBits);
    auto period = gpu.physical.getProperties().limits.timestampPeriod;
    auto& scene = win.scene;
    auto& play = scene.play;
    RECT bounds{0, 0, 1920, 1080};
    AdjustWindowRectExForDpi(&bounds, WS_OVERLAPPEDWINDOW, FALSE, 0, GetDpiForWindow(win.handle));
    SetWindowPos(win.handle, nullptr, 0, 0, bounds.right - bounds.left, bounds.bottom - bounds.top,
                 SWP_NOMOVE | SWP_NOZORDER);
    win.pump();
    win.paint(gpu);
    std::cout << gpu.extent.width << "x" << gpu.extent.height << " FIFO\n";
    for (bool material : {false, true}) {
        scene.material = material;
        scene.key('N');
        for (int i = 0; i < 30; ++i) win.paint(gpu);
        gpu.complete();
        // Use the same event-driven paint condition as the interactive loop.
        auto initial = gpu.frame;
        auto until = Classic::Clock::now() + std::chrono::seconds(2);
        while (Classic::Clock::now() < until) {
            MsgWaitForMultipleObjects(0, nullptr, FALSE, 50, QS_ALLINPUT);
            win.pump();
            if ((win.repaint || scene.spinning) && !IsIconic(win.handle)) win.paint(gpu);
        }
        std::cout << "Idle redraws in 2s: " << gpu.frame - initial << std::endl;
        for (bool idle : {true, false}) {
            std::vector<double> cpu, device;
            std::vector<uint64_t> draws, uploads;
            auto sample = [&] {
                win.pump();
                require(!win.closing && !IsIconic(win.handle), "benchmark interrupted");
                auto start = Classic::Clock::now();
                win.paint(gpu);
                auto elapsed = Classic::Clock::now() - start;
                require(gpu.pending, "no benchmark submission");
                auto stats = gpu.renderer->submission_stats();
                draws.push_back(stats.draw_calls);
                uploads.push_back(stats.upload_bytes);
                gpu.complete();
                uint64_t ticks[2];
                require(vkGetQueryPoolResults(*gpu.device, *gpu.timestamps, 0, 2, sizeof ticks, ticks, sizeof(uint64_t),
                                              VK_QUERY_RESULT_64_BIT) == VK_SUCCESS,
                        "timestamps unavailable");
                cpu.push_back(std::chrono::duration<double, std::milli>(elapsed).count());
                device.push_back(((ticks[1] - ticks[0]) & mask) * double(period) * 1e-6);
            };
            if (idle) {
                for (int i = 0; i < 120; ++i) sample();
            } else
                for (int repeat = 0; repeat < 2; ++repeat) {
                    scene.key('N');
                    scene.rng.seed(7);
                    std::mt19937 choice(42);
                    while (!play.game.snapshot().winner) {
                        auto s = play.game.snapshot();
                        if (s.phase == Phase::moving) {
                            auto steps = play.game.choices();
                            require(play.game.move(s.revision, *s.active, steps[choice() % steps.size()]),
                                    "benchmark move");
                            play.refresh();
                            scene.spinning = false;
                        } else if (s.phase == Phase::await_commit)
                            play.confirm();
                        else
                            scene.key(VK_SPACE);
                        sample();
                    }
                }
            auto report = [](auto& times) {
                std::sort(times.begin(), times.end());
                std::cout << times[(times.size() - 1) / 2] << "/" << times[(times.size() * 95 - 1) / 100];
            };
            std::cout << (material ? "Material" : "Classic") << (idle ? " idle" : " replay") << " n=" << cpu.size()
                      << " CPU ms ";
            report(cpu);
            std::cout << " GPU ms ";
            report(device);
            std::cout << " draws ";
            report(draws);
            std::cout << " upload bytes ";
            report(uploads);
            std::cout << std::endl;
        }
    }
}
