# Kumihimo integration notes

No dependency revision or public API has been verified for this game. The proposed host shares one Vulkan device between board and UI. Choose a composition path after checking the selected [Kumihimo](https://github.com/animu-sphere/kumihimo) headers, examples and documentation.

## Reference implementation

[Kumi Klondike's architecture](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/architecture.md) separates standalone rules, logical table interaction and the Windows host. Its [integration notes](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/integration.md) describe pointer ownership and Vulkan experiments. Repeat relevant scenarios with backgammon gestures and the selected pin. Check licensing and API compatibility before reusing code.

## First experiment

1. Record the exact dependency commit, compiler, SDK, Slang version, GPU and driver. Build the smallest host with a procedural point and an overlapping Kumihimo button.
2. Draw both on one device through documented interfaces. Inspect the overlap, alpha and color conversion. Record public symbols and the command submission order. Leave external surface support open until verified.
3. Move the pointer from board to button while held, then reverse direction. Check release, capture loss and modal focus against the [input contract](hud.md#input-ownership).
4. Resize repeatedly with frames in flight, minimize, restore, change DPI and close. Collect validation logs and a capture. Confirm the visible point and its hit region still agree.
5. Pin the tested revision and repeat from a clean build. Record any fallback, its costs and unresolved limitations. Repeat the affected checks on each upgrade.

## Ownership to verify

| Boundary | Question to answer with the prototype |
| --- | --- |
| Device and queue | Who creates the device, records each pass, serializes submission and presents? |
| Images | Who transitions layouts, owns intermediate images and chooses format, alpha and color space? |
| Synchronization | Which barriers and completion signals protect shared images, descriptors and frame-local buffers? |
| Resize and shutdown | Who stops submission, retires old swapchain resources and releases the surface before window destruction? |
| Input and UI | Who converts coordinates, captures each pointer, restores focus and publishes semantic actions? |

## Findings and upstream feedback

For each finding record the player action, tested revision and APIs, environment, smallest reproduction, expected and observed behavior, logs, host workaround, regression check and remaining gap. Track issue or PR links, status and the revision that resolves the problem. Retest before removing workarounds.

First isolate the issue from rules and board art. A button firing after a checker drag may reduce to two input regions and a single press. Check public examples and [existing issues](https://github.com/animu-sphere/kumihimo/issues) before drafting a report. Keep game-specific behavior here. For a reusable gap, describe the responsible layer, alternatives and acceptance test in English. Publish only when authorized.
