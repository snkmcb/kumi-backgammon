# Backlog

Start at the top of P0. Move each entry to [current tasks](current.md) when it starts. Follow the [task lifecycle](direction.md#task-lifecycle).

## P0

### BG-004 — Windows composition experiment

Once the core builds independently, draw a point and a Kumihimo control on one Vulkan device. Complete the [integration experiment](integration.md#first-experiment), record the tested pin and resource owners, and reproduce the build from a clean checkout.

### BG-005 — Local Classic game

Connect the single game to the verified host. Finish a game using only the keyboard and another with clicks and dragging. Verify [HUD behavior](hud.md), including ambiguous moves, interrupted gestures, pass and victory.

### BG-006 — Material board and dice

Use the Classic game as the reference. Compare both modes with one replay, exercise resize during a roll and verify final faces, readable stacks, identical hit targets and clean GPU validation. Record [frame measurements](development.md#performance).

### BG-007 — First standalone package

After both board modes work, run the [release review](development.md#release-review) on an extracted Windows build. Document the verified environment, controls and single-game scope.

## P1

### BG-008 — CPU opponent

Start from complete legal turns. Compare a random baseline with a lightweight evaluator in seeded games. Check cancellation, outdated responses and hidden future rolls against the [CPU contract](architecture.md#cpu-player).

### BG-009 — Preferences and replay

Use the committed game log. Round-trip settings and versioned replays across launches. Compare every restored turn, reject corrupt input without changing live state and keep history read-only.

### BG-010 — Accessible HUD

With the local game running, test English and Japanese, font fallback, narrow layouts, focus visibility and high DPI. Persist reduced motion with preferences and verify both modes with effects disabled.

## P2

### BG-011 — Cube and match play

Extend the single-game state machine and HUD. Verify [match scoring](rules.md#match-play), take and pass, ownership, dead cubes, checked arithmetic and a match that continues beyond its Crawford game.

### BG-012 — Gamepad play

Map navigation and actions to the keyboard interaction model. Complete a game on a physical controller and test disconnect, reconnect and dialog focus.

### BG-013 — Studio comparisons

After Material measurements are repeatable, expose lighting and theme controls. Compare the same replay and idle board across settings with CPU and GPU timings.
