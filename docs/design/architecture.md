# Architecture

The game core owns the position. The controller translates player intent into commands. A frame may show a checker in flight while the core already has it on the destination point.

## Implementation boundaries

The [core](../../src/core/game.hpp) and [tests](../../tests/game.cpp) implement single games. Start with `Game::contest` and supply both players' dice in positive, negative order. Read a fresh `snapshot()` after each accepted command. Pass its revision and active side to the next roll, move, undo or confirmation. Choose a step from `choices()` using mover-relative numbers, with 25 for bar and 0 for off. A blocked roll commits an empty turn immediately.

The [local controller](../../src/app/local.hpp) uses `Game::routes(from)` to list consecutive moves of one checker along surviving legal paths. A destination can match several routes. Selection leaves the snapshot untouched until the player picks one. The controller applies it one die at a time, so Undo can restore an intermediate position. The [Classic view](../../src/ui/classic.hpp) and [drawing code](../../src/ui/board.hpp) share [slot geometry](../../src/presentation/layout.hpp). Persistence and dedicated board passes remain planned.

`contests()` includes ties and the decisive roll. The first entry of `history()` uses that decisive roll, so replay its steps without rolling again. Later entries supply both the roll and steps. Revisions track live commands including undo. A replay of committed moves omits undone actions and can have different revision numbers.

| Location | Responsibility |
| --- | --- |
| `src/core/` | Board, legal paths, phases, committed turns, results and later match state |
| `src/ai/` | Choose a complete legal turn from public information |
| `src/app/` | Coordinate commands, revisions, CPU jobs, replay and persistence |
| `src/presentation/` | Board layout, hit testing, selections and animation |
| `src/renderer/` and `shaders/` | Vulkan board passes, generated geometry, materials and GPU resources |
| `src/ui/` and `ui/` | Kumihimo adapter, authored views, styles and action bindings |
| `src/platform/` | Window, native events, device, presentation and storage access |
| `tests/` | Standalone core, replay and integration checks |

Build the core with C++20 and CMake in isolation. Supply rolls as data. Keep platform handles, UI types, clocks and GPU dependencies outside this target. Keep native types out of authored views as well.

## Position and invariants

The board uses 24 signed counts at fixed indices 0 through 23. A positive count belongs to one side, a negative count to the other. Map player point `p` to `p - 1` for the positive side and `24 - p` for the negative side. Flipping the view changes only the layout.

Store bar and off counts per side, active player, phase, rolled and remaining dice and the pending path. Add score, target, cube value, ownership and Crawford state for matches. Validate after every step, undo and restore.

- Each side has exactly 15 checkers across points, bar and off. A point has at most one owner.
- Consumed and remaining dice reconstruct the expanded roll. The pending path is a prefix of a [legal turn](rules.md#a-complete-turn) from the turn's starting position.
- A committed turn has no pending steps. No command may move a checker after victory.

## Turn flow

| Phase | Accepted event | Next phase |
| --- | --- | --- |
| OpeningRoll | Tie or decisive contest | OpeningRoll on a tie, otherwise Moving with the two original dice |
| AwaitRoll | Roll, or later a legal double | Moving or CubeOffer |
| CubeOffer | Take or reject | AwaitRoll for the proposer or GameOver |
| Moving | Apply one legal step | Moving while a continuation exists, otherwise AwaitCommit |
| Moving | No legal first step | Record one forced pass and hand off to AwaitRoll |
| Moving or AwaitCommit | Undo a pending step | Moving with the restored die |
| AwaitCommit | Confirm | AwaitRoll for the opponent or GameOver |
| GameOver | Evaluate match score if applicable | MatchOver or OpeningRoll for a new game |

## From command to frame

1. Route a gesture through the [input owner](hud.md#input-ownership). Translate its target into a point, bar or off tray using the same transform as the renderer.
2. Check the state revision, actor and phase. For a move, match source, destination and die against the surviving paths. Rejected commands leave the position intact.
3. Publish an immutable snapshot and ordered events such as a hit and a checker landing. Advance the revision on state changes, including undo and restore. Invalidate stale selections and jobs.
4. Draw the board and HUD from the same snapshot. Use events for interpolation. On interruption, reconcile with the latest snapshot. Animation callbacks cannot commit moves.

## Replay and persistence

Resolve dice on the CPU before animation. Separate the normal dice generator, seeded test input and cosmetic randomness. Record the schema version, rules configuration, initial position, actual opening rolls including ties, later rolls and committed commands including passes and cube responses. A seed alone cannot reconstruct games across RNG changes.

Rebuild into temporary state through the same command checks. Reject unsupported schemas, invalid dice, broken invariants and impossible sequences before replacing a live game. Keep committed history read-only. Compare snapshots at every turn during replay tests.

## CPU player

The [CPU](../../src/ai/cpu.cpp) ranks complete legal paths by the difference in strength between the two sides after the turn. Each side earns six points per checker off and three per made point, losing one per pip, four per blot and eight per checker on the bar. Victory always takes priority. Equal scores keep the first path. A pip count sums remaining distances, counting each bar checker as 25 and each off checker as zero.

The host supplies only the public snapshot, complete paths and a cancellation token for the current game. A separate generator picks random paths in baseline tests. The dice generator stays in the host. The controller checks the token, revision, side, phase and entire path before moving and confirming. Restart cancels the token even if the next game repeats the same opening. Evaluation runs synchronously. Reserve a worker and time budget for deeper search.
