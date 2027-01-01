# Rendering

Start with a fixed, near-overhead view. Preserve the triangle tips, bar, checker counts and both off trays at a glance. Generate board artwork without external textures or required model files. Fonts and UI assets have separate packaging requirements.

## Modes

| Mode | Purpose |
| --- | --- |
| Classic | Flat, high-contrast shapes and minimal animation. Use as the layout reference. |
| Material | Default visual target with warm walnut grain, ivory-colored and ink-colored pieces, brass accents and soft shadows. |
| Studio | Later experiments with themes, lights, materials and GPU timings. |

Keep reduced motion independent of mode. Shorten or skip movement and dice spins, then display the same final state. A theme change must preserve the identity of both sides.

## Shared layout

Compute point polygons, bar slots, trays and checker centers once in logical units. Apply the same orientation and DPI transform to draw positions and its inverse to pointer input. Compress tall stacks and label their counts. Check a stack of 15, a single blot and a full bar at the smallest supported size. Shadows and bevels do not change hit targets.

## Windows implementation

The [board view](../../src/ui/board.hpp) emits a single Kumihimo draw list. Gradients, rounded rectangles, inset shadows and deterministic grain marks form the Material board. Both modes place checker centers and labels in the same loop. Material dice spin in the HUD plane for 320 ms using a local transform per die. Pips come directly from the expanded roll on every frame. Ties and automatic passes use the existing text feedback. Switching modes, enabling reduced motion or starting a pointer gesture settles the dice immediately. Resize preserves the landing time.

## Proposed Vulkan passes

These are options for future depth and lighting work. The current implementation uses the existing primitive shaders.

1. **Board** draws 24 analytical triangles, bar, trays, wood grain and destination outlines. Start with signed distance functions for flat shapes.
2. **Checkers** instance rounded cylinders or analytical discs with concentric detail. Vary roughness and normals procedurally. Keep rings and count labels unobscured.
3. **Dice** rotate rounded meshes with inset pips. Choose a final orientation for each CPU-supplied value before motion starts. Skipping lands on the same faces.
4. **Optional effects** add contact shadows, ambient occlusion or subtle highlights where measured costs allow.
5. **UI** composites Kumihimo text and panels after game effects. Keep text sharp when the board uses an intermediate image.

Use generated meshes for depth and evaluate local ray marching only against a measured baseline. Share Slang shape, noise, lighting and material functions under `shaders/common/`. Group pass-specific code under `board/`, `checker/`, `dice/` and `effects/` within `shaders/`.

## Shader contract

For each pipeline record entry points, descriptor bindings, host and shader field offsets, alignment, units and color space. Verify layouts against compiled output. Report the failing module, entry point and compiler diagnostics. Prefer shipping compiled shaders. If development reload is added, replace a working pipeline only after successful compilation and creation, then retire the old resources after GPU completion.

Resolve device and submission ownership in the [integration experiment](../development/integration.md#first-experiment). Compare modes with the [same recorded game](../development/checks.md#performance).
