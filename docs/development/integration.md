# Kumihimo integration notes

The [Windows experiment](../../experiments/composition) draws one procedural point and an overlapping button on the same Vulkan device. The [Classic prototype](checks.md#local-classic) shares the host and renders the full board through the same draw list. A separate Slang board pass and external surfaces remain open.

## Reproduce the experiment

Use Windows x64, CMake 3.23 or newer, Git, MSVC with Windows SDK and a Vulkan SDK including Vulkan-Hpp, Slang and the Khronos validation layer. These PowerShell commands use the tested SDK and a Visual Studio generator.

```powershell
$env:VULKAN_SDK = 'C:/VulkanSDK/1.4.350.0'
$env:PATH = "$env:VULKAN_SDK/Bin;$env:PATH"
cmake -S . -B build/composition -DBG_COMPOSITION=ON
cmake --build build/composition --config Release --target composition
Push-Location build/composition
try {
    ./experiments/composition/Release/composition.exe --smoke 2>&1 | Tee-Object validation.log
    if ($LASTEXITCODE) { throw "Composition smoke failed" }
} finally {
    Pop-Location
}
```

The first configure fetches [Kumihimo v0.12.3](https://github.com/animu-sphere/kumihimo/tree/2a354a5d019c81770132a2d6f0960b43a7f0bbd4). For an offline build, check out that commit in a clean clone and append `-DFETCHCONTENT_SOURCE_DIR_KUMIHIMO=C:/path/to/kumihimo` to the configure command. This override bypasses the pin, so verify `git rev-parse HEAD` first. Use a new build directory when changing SDKs or revisions. The default project configuration skips this experiment entirely.

Run the executable without arguments to interact. Click the triangle to recolor it, click **Flip point** to reverse it, press F1 for a modal or Escape to cancel a press or exit. The smoke run requires a desktop session. It overwrites `composition.bmp` in the working directory with a readback of the first swapchain image. Keep the generated shaders beside the executable in the `shaders` directory.

## Local results

![The translucent Flip point button overlaps an orange triangle on the Vulkan surface](../images/composition.png)

BG-004 passed on Windows x64 build 26300, MSVC 19.51.36256, CMake 4.4.3, Vulkan SDK 1.4.350.0, Slang 2026.8 and NVIDIA RTX A5000 driver 597.16. The Release build used an empty build directory and a clean local clone at `2a354a5d019c81770132a2d6f0960b43a7f0bbd4` through the offline override. The network fetch was not exercised.

The smoke run rendered 11 frames with zero Vulkan validation errors including synchronization validation. It checked both drag directions, rejected drops over the control, button activation, simulated capture and focus loss, modal focus transfer and return, resize cancellation, scaled hits, minimize, restore and close. The test sends Win32 messages and uses a real owned dialog. Physical input, moving between monitors with different DPI, other drivers and multiple concurrent frames remain unverified.

The 704 × 441 capture showed the triangle edges behind the translucent button. At x = 352 the background at y = 10 read RGB (29, 66, 73), the point at y = 100 read (255, 161, 87) and the overlap at y = 205 read (126, 89, 71). The result agrees with blending the 80% opaque button color #183542 over the point in linear light and encoding to sRGB. Output alpha was 255 at all three samples.

## Composition and lifetime

- [Scene](../../experiments/composition/scene.hpp) mounts a view through `authoring::Runtime::load_view` and `mount`. It inserts a `DrawPath` before the commands from `Runtime::frame()`. Both shapes use the same logical coordinates. The button uses the same embedded Inter font as the game. The point and its hit test share the same triangle.
- [Gpu](../../src/platform/gpu.hpp) owns the Vulkan instance, Win32 surface, physical device selection, device, graphics/present queue, swapchain and render pass. It supplies borrowed objects and Slang-compiled primitive shaders through `VulkanContext`. One subpass clears the opaque BGRA8 sRGB image. `VulkanRenderer::set_target` and `submit` record both shapes into the host command buffer. The renderer owns its pipelines, descriptors and draw data.
- The host waits for acquisition at color attachment output, submits once and presents on the same queue using a semaphore per swapchain image. The render pass transitions from undefined to present. Capture adds a transfer-source transition, copy to coherent memory and transition back before presentation. There is no offscreen composition image.
- One submission can remain outstanding while events arrive. Before reusing the pool or acquisition semaphore the host waits on the fence and calls `retire`. Resize drains the device before replacing framebuffers, views, per-image semaphores and the swapchain. Minimized windows skip rendering. Close defers HWND destruction until the device is idle, the renderer has retired its work and the surface has been destroyed. This conservative path limits concurrency.
- [Window](../../src/platform/window.hpp) divides client pixels by the rendering scale. `Runtime::dispatch` gets first refusal on press. The host captures the mouse and keeps the owner through release. Board drops over the inspected button bounds are rejected. Focus loss, capture loss, resizing and modal entry cancel the gesture. A native dialog owns focus until dismissal.

### Game icon

The [window class](../../src/platform/window.hpp) loads both system icon sizes from one resource. The HUD draws the two opposing points and checkers beside the title with paths and rounded rectangles. The existing drawing API covers the emblem without another texture binding. Both board modes passed validation and the [package checks](checks.md#windows-icon-and-social-preview) confirmed the native icons. No upstream change is needed.

### Embedded text

[Surface](../../src/platform/surface.hpp) registers the pinned default fonts with one builtin shaper per scene. The authored buttons and board labels share its Inter alias. Board labels use measured advances for centering and shrink to their available width. The system controls dialog still uses Segoe UI. The headless targets have no font dependency.

Before the render pass, the host prepares a glyph atlas at the current scene scale. Each [GPU page](../../src/platform/glyph_page.hpp) stores 512 × 512 bytes of coverage. The image view maps red to alpha and supplies white RGB. The host reuses staging buffers and image bindings after fence completion and retirement, uploading fresh coverage for each used page. The renderer is destroyed before the pages. Multiple frames in flight would require separate resources per outstanding frame.

The game and composition smoke tests passed with zero Vulkan validation errors on Windows x64 build 26300 and RTX A5000. Kumihimo v0.12.3 already exposes shaping, atlas preparation and image binding, so this integration needs no upstream change.

The [HUD test](../../tests/hud.cpp) first checks for a missing Japanese glyph diagnostic with the embedded fonts alone. It then calls `register_japanese_fonts` with the two Noto Sans JP files from the pinned checkout. The same shaper keeps Latin text in Inter and selects regular and bold Japanese faces at HUD weights 400 and 600. Atlas preparation passes at 2×. Registering the pack before drawing is sufficient, so no upstream change is needed. The game and ZIP still use English labels and the default fonts.

### Fractional scale

At 150% a rounded-up float quotient caused `extent_mismatch` during resize. The backend checks `ceil(double(logical_size) * device_scale)` against the image extent. The host moves the logical dimension one float toward zero only when its scaled value exceeds the pixel count. The smoke test alternates 100% and 150% through eight resizes. This correction belongs to the host. No upstream change is needed.

## Classic input and rendering

BG-005 fits the authored view and board to a common centered viewport. The host passes the fitted scale to the renderer on every frame, including frames after resize. The view subtracts the same letterbox offset before dispatching pointers. Button bounds lie outside all board slots. The scene keeps drag previews separate from committed moves and sends a cancellation to the runtime on interrupted button presses. The [desktop check](checks.md#local-classic) covers these host decisions. No new upstream issue was identified.

## Material board

BG-006 uses the same submission and input path as Classic. Kumihimo v0.12.3 supports the required gradients, shadows and nested transforms. The host schedules redraws until the final transform reaches identity. Benchmark timestamps surround the host render pass and draw counts come from `VulkanRenderer::submission_stats()`. The [comparison](checks.md#performance) and desktop smoke test found no new upstream issue. Timing and hit testing remain host responsibilities.

## Reference implementation

[Kumi Klondike's architecture](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/architecture.md) separates standalone rules, logical table interaction and the Windows host. Its [integration notes](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/integration.md) describe pointer ownership and Vulkan experiments. Repeat relevant scenarios with backgammon gestures and the selected pin. Check licensing and API compatibility before reusing code.

## First experiment

1. Record the exact dependency commit, compiler, SDK, Slang version, GPU and driver. Build the smallest host with a procedural point and an overlapping Kumihimo button.
2. Draw both on one device through documented interfaces. Inspect the overlap, alpha and color conversion. Record public symbols and the command submission order. Leave external surface support open until verified.
3. Move the pointer from board to button while held, then reverse direction. Check release, capture loss and modal focus against the [input contract](../design/hud.md#input-ownership).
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

Search both open and closed issues. Add new evidence to an existing discussion when it covers the finding. For proposals, check Kumihimo's [current work](https://github.com/animu-sphere/kumihimo/blob/main/docs/roadmap/current.md) and [backlog](https://github.com/animu-sphere/kumihimo/blob/main/docs/roadmap/backlog.md). Choose the smallest useful change, which may be a guide or an example. After an upstream change, repeat the original check against the new revision and record the result here.

### Embedding checked views

Reported as [Kumihimo #767](https://github.com/animu-sphere/kumihimo/issues/767), a request for a CMake example. Follow-up verification is pending.

The [Classic controls](../../src/ui/classic.kumihimo) and [composition probe](../../experiments/composition/probe.kumihimo) each live in a standalone view. The [desktop build](../../experiments/composition/CMakeLists.txt) tracks each source with `CMAKE_CONFIGURE_DEPENDS` and generates a C++ header. Each host passes the embedded text and original filename to `Runtime::load_view`. Only the shaders need to ship alongside the executable.

On Kumihimo v0.12.3 (`2a354a5d`), Windows x64 Release, MSVC and RTX A5000, the [Classic smoke test](checks.md#local-classic) completed 137 keyboard moves and 229 pointer moves. The [probe](#reproduce-the-experiment) rendered 11 frames. Both passed with zero Vulkan validation errors.

Our template relies on a fixed raw string delimiter and checks view syntax at startup. Kumihimo's [document tooling](https://github.com/animu-sphere/kumihimo/blob/2a354a5d/docs/guides/development.md#install-checked-documents) checks views and imports at build time and stages files for installation. We asked how to embed that checked output while keeping source paths for diagnostics. To verify a future example, load a view away from the source tree, edit an imported style, introduce an error and then remove the import. Check that the build updates the embedded data, locates the error and drops the unused file. Neither current view exercises imports.
