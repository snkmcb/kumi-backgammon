# Development checks

The core builds independently. The Windows desktop targets and ZIP package are optional.

## Format C++

Use [clang-format 23.1.1](../../.clang-format-version) with the shared [style](../../.clang-format). If CMake finds clang-format during configuration, it adds two targets for `.cpp` and `.hpp` files under `src/`, `tests/` and `experiments/`. The desktop build is optional.

```sh
cmake -S . -B build
cmake --build build --config Release --target format
cmake --build build --config Release --target format-check
```

`format` rewrites the files. `format-check` reports differences without editing them. Reconfigure after installing clang-format.

## Headless checks

Use CMake 3.20 or newer and a C++20 compiler. From the repository root run

```sh
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

For single-configuration generators such as Ninja, add `-DCMAKE_BUILD_TYPE=Release` to the configure command. Use `ctest --test-dir build -C Release -V` to see the replay summary. The [CI workflow](../../.github/workflows/core.yml) runs on pushes and pull requests for Windows and Linux. Neither target searches for graphics libraries.

Local verification for BG-001 through BG-003 used Windows x64, MSVC 19.51 and CMake 4.4.3. Debug and Release passed the board checks, all ten rule fixtures in both orientations and all 21 starting rolls. Seeds 0 through 15 produced 16 games and 60 automatic passes. The test replays actual dice and steps and compares every committed snapshot. Hosted CI and Linux were not verified locally.

### Coverage goals

- Exercise the [test positions](../design/rules.md#test-positions), opening ties, both directions, exact and excess bear-off, loss of home eligibility after a hit, four uses of doubles and the winning move.
- Assert [position invariants](../design/architecture.md#position-and-invariants) after each command. Check that invalid inputs leave state unchanged. Compare undo followed by reapplication with the original result.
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

See [Playing Classic](../design/hud.md#playing-classic). Keep the shaders beside the executable. To run the [desktop test](../../tests/classic.hpp) in a desktop session, use the following commands. It overwrites `classic.bmp`, `material.bmp` and `stacks.bmp` in the working directory.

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

The [route screenshot](../images/classic.png) shows a 1200 × 768 client at 1.2 pixels per logical unit. Classic fits a 1000 × 640 layout to the client and uses English placeholder text. Very small windows shrink the text. Physical input, mixed-DPI monitors, other GPUs, localization and responsive reflow remain unverified.

BG-006 uses the same executable. The desktop check renders a stack of 15 opposite a full bar, resizes during a Material spin, skips to the rolled faces and switches boards during route selection. The flipped pointer game runs twice with the same dice and choice seeds. The second run compares every command snapshot and the final result against Classic. On the Windows configuration below, both runs finished in 229 moves with Ink winning. The keyboard game took 137 moves. All three core suites passed and the desktop check reported zero validation errors. The 1200 x 768 captures show both counts of 15 and the opening 2-1 roll. Smaller displays and physical input remain unverified.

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

### BG-006 baseline

Run `./build/composition/experiments/composition/Release/classic.exe --benchmark` in the same desktop environment. This uses a timestamp-capable graphics queue with validation disabled. Each mode warms up for 30 frames, waits for input for two seconds, forces 120 opening-board redraws and plays two games with dice seed 7 and choice seed 42. Each command contributes one frame, so the test samples rolls without waiting for spins to finish.

Local Release build based on `a5a085c` with BG-006 changes, Windows x64 build 26300, Ryzen 9 7950X, RTX A5000 driver 597.16, Vulkan SDK 1.4.350.0, Kumihimo `2a354a5d`, 1920 x 1080 windowed FIFO, one submission in flight. Values are p50 / p95. CPU wall time includes acquisition and presentation waits. GPU timestamps bracket the render pass. Neither includes the following host fence wait.

| Mode and workload | Frames | CPU ms | GPU ms | Draw calls |
| --- | ---: | ---: | ---: | ---: |
| Classic stationary | 120 | 16.51 / 16.57 | 1.01 / 2.77 | 384 / 384 |
| Classic replay | 858 | 16.50 / 16.55 | 1.35 / 4.25 | 415 / 438 |
| Material stationary | 120 | 16.51 / 16.56 | 1.72 / 3.35 | 617 / 617 |
| Material replay | 858 | 16.50 / 16.55 | 1.75 / 3.44 | 652 / 679 |

Both modes submitted zero frames during the two-second idle observation. Renderer upload volume was 8,640 bytes at both percentiles for all four runs. Resident memory and idle CPU/GPU utilization percentages were not measured. The 15-checker stress position is a separate visual check.

## Windows package

Use the [desktop prerequisites](integration.md#reproduce-the-experiment) and a Visual Studio x64 generator. In a desktop PowerShell session from the repository root, run each step only if the previous one succeeded.

```powershell
$env:VULKAN_SDK = 'C:/VulkanSDK/1.4.350.0'
$env:PATH = "$env:VULKAN_SDK/Bin;$env:PATH"
cmake -S . -B build/package -A x64 -DBG_COMPOSITION=ON -DBG_PACKAGE=ON
cmake --build build/package --config Release --target classic core_tests
ctest --test-dir build/package -C Release --output-on-failure
cpack --config build/package/CPackConfig.cmake -C Release -B build/package
./tests/package.ps1 -Archive build/package/KumiBackgammon-Windows-x64.zip
```

The [package test](../../tests/package.ps1) checks the file list and launches the extracted executable from a separate temporary directory with a system-only PATH and Vulkan environment overrides removed. It keeps the ZIP contents, smoke log and three captures under the printed temporary path. Use only a trusted local build. The `--package-smoke` option runs the same simulated games and restart checks as `--smoke` with Vulkan validation disabled.

### Tagged Windows releases

Run [Windows application](../../.github/workflows/windows.yml) manually to build a candidate without publishing. The Windows job checks the Vulkan SDK installer hash, builds Release x64, runs CTest and checks all 11 extracted files with `-ContentsOnly`. Download the `windows-x64` artifact and run the full package test on a Vulkan desktop using the inner game ZIP. Hosted CI skips GPU playback.

Complete the [release review](#release-review) before pushing a tag. A push of a three-part numeric tag such as `v1.2.3` triggers the same build and publishes its ZIP as `KumiBackgammon-v1.2.3-Windows-x64.zip` with generated GitHub release notes. Only the publishing job receives write permission. It checks that the tag still resolves to the tested commit. Branch pushes, tag deletions, prerelease suffixes and manual runs do not publish.

### BG-008 CPU package review

Windows x64 build 26300, MSVC 19.51, RTX A5000 and the local Kumihimo pin. All four Release suites and format checks passed. The evaluator won 32 of 32 games against random complete paths across seeds 0 through 15 with sides swapped. This is a regression sample. The response tests cover cancellation, undo, repeated openings, wrong sides and incomplete paths.

The extracted ZIP and Vulkan validation runs each completed three local games, five passes and a 54-turn CPU game. The validation run reported zero errors. The host uses the existing command and drawing interfaces, so no Kumihimo change is needed. Hosted Actions, publication and a machine without developer tools remain unverified.

### BG-007 local review

Release based on `6ef7d77` with BG-007 changes, Windows x64 build 26300, NVIDIA RTX A5000 driver 597.16, MSVC 19.51, CMake 4.4.3, Vulkan SDK 1.4.350.0 and Kumihimo `2a354a5d`. The local ZIP had SHA-256 `C68CD806E3DA5FEC5EE661EC127DE8D0B7C5DDDFE366C9C4C47710BAFC9D45FB`.

All three core suites passed. The extracted package contained 11 files, including the embedded-view executable, five shaders, player guide and license material. Direct DLL imports were USER32, KERNEL32 and vulkan-1. The extracted run and the validation run each logged 137 keyboard moves, two 229-move pointer games, three Ink wins and five passes. Restart checks passed. All three BMPs matched byte for byte across runs. The validation run reported zero errors.

This host had the SDK installed. A machine without developer tools, other drivers and physical input remain unverified. No settings or game state persist across launches. Public distribution still needs product name and trademark review and confirmation of redistribution terms.

## Release review

Use [Klondike's packaging checks](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/development.md#package-for-windows) as a reference.

- Confirm the product name and trademark review. Include the [Apache 2.0 license](../../LICENSE) in the package. Check redistribution terms for dependencies, SDK components, fonts and artwork. Update [third-party notices](../../THIRD_PARTY_NOTICES.md) and include required license texts.
- Inspect the archive for the executable, compiled shaders, UI files, fonts and required runtime dependencies. Extract into a clean directory and launch from another working directory without relying on the source tree or development SDK.
- Play through a game, restart and verify any supported persistence. Record tested OS and GPU requirements, package revision, logs and outstanding gaps.
- Update the [README](../../README.md) with real screenshots, supported modes and limitations, controls, rules, build and launch steps, platform requirements, Kumihimo integration and licenses. Refresh screenshots after visible changes.
