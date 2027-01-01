#include <exception>
#include <iostream>
#include <string_view>

void board_tests();
void turn_tests();
void game_tests();
void cpu_tests();

int main(int argc, char** argv) try {
    const std::string_view suite = argc > 1 ? argv[1] : "all";
    if (suite == "board" || suite == "all") board_tests();
    if (suite == "turn" || suite == "all") turn_tests();
    if (suite == "game" || suite == "all") game_tests();
    if (suite == "cpu" || suite == "all") cpu_tests();
    if (suite != "cpu" && suite != "board" && suite != "turn" && suite != "game" && suite != "all") return 2;
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
