# Development checks

This is a verification plan. No build targets, CI workflows, package or benchmark results exist yet. Add reproducible configure, build, test and launch commands here as each target becomes available.

## Headless checks

Configure the proposed C++20 core with CMake on a machine without a graphics SDK. Run its tests through CTest on pushes and pull requests. Keep the desktop build optional so dependency discovery cannot prevent rule tests.

- Exercise the [test positions](rules.md#test-positions), opening ties, both directions, exact and excess bear-off, loss of home eligibility after a hit, four uses of doubles and the winning move.
- Assert [position invariants](architecture.md#position-and-invariants) after each command. Check that invalid inputs leave state unchanged. Compare undo followed by reapplication with the original result.
- Run seeded automatic games using legal paths only. Log seed, actual rolls and commands on failure. Check deterministic replay, save and restore, corrupt data and stale CPU responses.
- With matches enabled, check all multipliers, cube ownership, acceptance and rejection, one Crawford game, dead cubes and numeric limits.

## Desktop checks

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
