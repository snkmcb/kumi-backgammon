#include "check.hpp"
#include "ui/board.hpp"
#include <kumihimo/default_fonts/japanese_fonts.hpp>
#include <kumihimo/render/glyph_atlas.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>

using namespace bg;
namespace fonts = kumihimo::default_fonts;

std::vector<std::byte> readFont(const std::filesystem::path& dir, fonts::JapaneseFont face) {
    auto& record = fonts::japanese_font(face);
    std::ifstream file(dir / record.file, std::ios::binary);
    std::vector<std::byte> bytes(record.bytes);
    CHECK(file.read(reinterpret_cast<char*>(bytes.data()), bytes.size()));
    return bytes;
}

void fallback(const std::filesystem::path& dir) {
    auto regular = readFont(dir, fonts::JapaneseFont::noto_sans_jp_regular);
    auto bold = readFont(dir, fonts::JapaneseFont::noto_sans_jp_bold);
    Classic scene;
    const std::string label = "Inkの手番";
    auto missing = scene.font.shape(label, TextStyle{.size = 18});
    CHECK(missing && missing.diagnostics.size() == 1 && missing.diagnostics.front().code == "missing_glyph");
    CHECK(fonts::register_japanese_fonts(scene.font, {regular, bold}).empty());
    for (uint16_t weight : {400, 600}) {
        auto latin = checked(scene.font.shape("Ink", TextStyle{.size = 18, .weight = weight}));
        auto result = scene.font.shape(label, TextStyle{.size = 18, .weight = weight});
        CHECK(result && result.diagnostics.empty());
        auto& run = *result.value;
        CHECK(run.glyphs.size() == 6 && run.metrics.size.width <= 188);
        auto jp = fonts::JapaneseFontIds{}.first_face.value + (weight == 600);
        for (size_t i = 0; i < run.glyphs.size(); ++i) {
            auto glyph = run.glyphs[i];
            CHECK(glyph.id && glyph.font.value == (i < 3 ? latin.glyphs.at(i).font.value : jp));
        }
        UiDrawList list;
        list.commands.emplace_back(DrawGlyphRun{{788, 90}, run, {1, 1, 1, 1}});
        CHECK(!checked(prepare_glyph_atlas(list, scene.glyphs, 2, {1}, {512, 16})).pages.empty());
    }
}

void checkFrame(Classic& scene) {
    auto list = scene.frame();
    auto grid = scene.layout();
    auto focus = grid.slot(grid.mover, scene.play.focus);
    int outlines = 0, labels = 0;
    for (auto& command : list.commands) {
        if (auto* stroke = std::get_if<DrawStroke>(&command); stroke && stroke->dash_length > 0) {
            CHECK(stroke->rect == focus && stroke->width * scene.scale >= 1 && stroke->color.a > 0);
            ++outlines;
        }
        if (auto* text = std::get_if<DrawGlyphRun>(&command)) {
            auto [x, y] = text->origin;
            auto [w, h] = text->run.metrics.size;
            CHECK(x >= 0 && y >= 0 && x + w <= 1000 && y + h <= 640);
            for (auto& glyph : text->run.glyphs) CHECK(glyph.id && glyph.font.value);
            ++labels;
        }
    }
    CHECK(outlines == 1 && labels >= 24);
    CHECK(!checked(prepare_glyph_atlas(list, scene.glyphs, scene.scale, {1}, {512, 16})).pages.empty());
}

void layoutChecks() {
    Classic scene;
    scene.key('R');
    for (bool material : {true, false}) {
        scene.rng.seed(1);
        CHECK(scene.material == material);
        scene.key('N');
        CHECK(scene.reducedMotion);
        do {
            scene.key(VK_SPACE);
            CHECK(!scene.spinning);
        } while (scene.play.game.snapshot().phase == Phase::opening_roll);
        auto rolled = scene.play.game.snapshot();
        for (auto [width, height] : {std::pair{640, 800}, {1250, 800}, {2200, 1280}}) {
            scene.resize(width, height, scene.deviceScale(2, width, height));
            checkFrame(scene);
            auto previous = scene.play.focus;
            scene.key(VK_TAB);
            CHECK(scene.play.focus != previous);
            checkFrame(scene);
            scene.key(VK_RETURN);
            CHECK(scene.play.selected >= 0 && scene.play.target(scene.play.focus));
            checkFrame(scene);
            scene.key(VK_ESCAPE);
            auto grid = scene.layout();
            auto source = scene.play.focus;
            auto [origin, size] = grid.slot(grid.mover, source);
            auto pointer = [&](float coordinate) { return std::round(coordinate * scene.scale) / scene.scale; };
            Point point{pointer(scene.offset.x + origin.x + size.width / 2),
                        pointer(scene.offset.y + origin.y + size.height / 2)};
            scene.down(point);
            scene.up(point);
            CHECK(scene.play.selected == source);
            scene.key(VK_ESCAPE);
            scene.key('F');
            CHECK(scene.play.game.snapshot() == rolled);
        }
        scene.key('M');
    }
}

int main(int argc, char** argv) try {
    CHECK(argc == 2);
    fallback(argv[1]);
    layoutChecks();
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
