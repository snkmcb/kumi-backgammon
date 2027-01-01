# Development checks

The core builds independently. The Windows desktop targets are optional. Packaging and benchmarks are planned.

## Headless checks

Use CMake 3.20 or newer and a C++20 compiler. From the repository root run

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For single-configuration generators such as Ninja, add `-DCMAKE_BUILD_TYPE=Release` to the configure command. Use `ctest --test-dir build -C Release -V` to see the replay summary. The [CI workflow](../.github/workflows/core.yml) runs on pushes and pull requests for Windows and Linux. Neither target searches for graphics libraries.

Local verification for BG-001 through BG-003 used Windows x64, MSVC 19.51 and CMake 4.4.3. Debug and Release passed the board checks, all ten rule fixtures in both orientations and all 21 starting rolls. Seeds 0 through 15 produced 16 games and 60 automatic passes. The test replays actual dice and steps and compares every committed snapshot. Hosted CI and Linux were not verified locally.

### Coverage goals

- Exercise the [test positions](rules.md#test-positions), opening ties, both directions, exact and excess bear-off, loss of home eligibility after a hit, four uses of doubles and the winning move.
- Assert [position invariants](architecture.md#position-and-invariants) after each command. Check that invalid inputs leave state unchanged. Compare undo followed by reapplication with the original result.
- Run seeded automatic games using legal paths only. Log seed, actual rolls and commands on failure. Check deterministic replay, save and restore, corrupt data and stale CPU responses.
- With matches enabled, check all multipliers, cube ownership, acceptance and rejection, one Crawford game, dead cubes and numeric limits.

## Local Classic

Use the [Windows experiment prerequisites](integration.md#reproduce-the-experiment), including the Vulkan SDK and pinned Kumihimo checkout or network fetch. Run these commands from the repository root in PowerShell.

```powershell
$env:VULKAN_SDK = 'C:/VulkanSDK/1.4.350.0'
$env:PATH = "$env:VULKAN_SDK/Bin;$env:PATH"
cmake -S . -B build/composition -DBG_COMPOSITION=ON
cmake --build build/composition --config Release --target classic
./build/composition/experiments/composition/Release/classic.exe
```

See [Playing Classic](hud.md#playing-classic). Keep the shaders beside the executable. To run the [desktop test](../tests/classic.hpp) in a desktop session, use the following commands. It overwrites `classic.bmp` in the working directory.

```powershell
Push-Location build/composition
try {
    ./experiments/composition/Release/classic.exe --smoke
    if ($LASTEXITCODE) { throw "Classic smoke failed" }
} finally {
    Pop-Location
}
```

BG-005 passed locally on Windows x64 build 26300, MSVC 19.51, Vulkan SDK 1.4.350.0 and NVIDIA RTX A5000 with the offline Kumihimo v0.12.3 pin. Release passed all three headless suites. Simulated Win32 keys completed 137 individual moves and clicks alternating with drags on the flipped board completed 229. Ink won both games. Three rolls passed automatically. The test renders selected states including passes and wins. It also exercises a tie, two routes from 8 to 5, undo, repeated input, invalid drops, focus and capture loss, modal focus and resize. Both Classic and the 11-frame composition check finished with zero Vulkan validation errors.

The [route screenshot](classic.png) shows a 1200 × 768 client at 1.2 pixels per logical unit. Classic fits a 1000 × 640 layout to the client and uses English placeholder text. Very small windows shrink the text. Physical input, mixed-DPI monitors, other GPUs, localization and responsive reflow remain unverified.

## Desktop checks

The [Windows composition experiment](integration.md#reproduce-the-experiment) shares the opt-in build and has its own smoke command. The checks below include planned features.

Run interaction tests with the same authored views as the game. Separate simulated events from physical keyboard, controller and mixed-DPI checks. Record unavailable hardware explicitly.

| Scenario | Pass condition |
| --- | --- |
| Click, drag, double-click and repeated Confirm | Each intended action applies once. Invalid drops leave dice and pieces unchanged. |
| Lose focus, open a modal or resize during capture | No stuck drag or accidental button activation. Focus returns visibly. |
| Undo during movement or replace a game while the CPU thinks | The latest snapshot wins. No old animation or response changes the new board. |
| Flip the board, change DPI and toggle rendering modes | Points, bar, trays, counts and pointer targets agree. |
| Keyboard-only game, Japanese and English, narrow window | All actions remain reachable and text is legible without missing glyphs. |
| Skip dice and disable effects | Faces, legal destinations and final result match normal playback. |
| Resize, minimize, restore and exit under Vulkan synchronization validation | No validation errors or premature resource releases. |
| Break a shader during development reload, if supported | Diagnostics identify the error and the previous pipeline continues drawing. |

## Performance

Treat 1920×1080 at 60 fps as a provisional target. Record the build revision, OS, CPU, GPU, driver, resolution, presentation settings and mode. Warm up, repeat a fixed replay and measure an idle board separately. Include rolls, hits and dense stacks. Report sample counts, CPU and GPU frame times at p50 and p95, draw calls, memory and idle utilization. Check redundant redraws while stationary. Keep unmeasured claims out of the README.

## Release review

Use [Klondike's packaging checks](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/development.md#package-for-windows) as a reference.

- Confirm the product name and trademark review. Include the [Apache 2.0 license](../LICENSE) in the package. Check redistribution terms for dependencies, SDK components, fonts and artwork. Update [third-party notices](../THIRD_PARTY_NOTICES.md) and include required license texts.
- Inspect the archive for the executable, compiled shaders, UI files, fonts and required runtime dependencies. Extract into a clean directory and launch from another working directory without relying on the source tree or development SDK.
- Play through a game, restart and verify any supported persistence. Record tested OS and GPU requirements, package revision, logs and outstanding gaps.
- Update the [README](../README.md) with real screenshots, supported modes and limitations, controls, rules, build and launch steps, platform requirements, Kumihimo integration and licenses. Refresh screenshots after visible changes.
