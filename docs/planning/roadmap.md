# Roadmap

Advance by observable results. See the [backlog](backlog.md) for individual checks and [current tasks](current.md) for work underway.

| Stage | What we can demonstrate |
| --- | --- |
| 1. Headless game | A fixed roll sequence drives legal turns from the opening contest through the fifteenth checker off. CI repeats the game without graphics dependencies. |
| 2. Local play | Two people finish a cubeless game on the Classic board. They can see available moves, choose a route, undo, confirm and recognize a forced pass or win. |
| 3. Material board | Generated checkers, materials and animated dice share the display with the HUD. Resizing preserves alignment and Vulkan validation stays clean. |
| 4. Everyday play | A CPU opponent, saved preferences, history, replay, English and Japanese UI and reduced motion make repeated play practical. |
| 5. Extensions | Test cube decisions and Crawford games, gamepad navigation and Studio comparisons independently. |

## Release scope

Aim for a first public build after stages 2 and 3 pass the [release review](../development/checks.md#release-review). Identify single-game play and the absence of matches in the game and README. Stage 4 is the first major product goal. Keep the extensions off the critical path.

## Decisions to revisit

- During the host experiment, choose the Kumihimo revision, composition path and shader build process.
- Before packaging, establish supported Windows versions and GPU requirements from actual runs. Keep the game core portable.
- After testing CPU play, decide whether stronger search is worth the wait. Revisit match scope based on single-game quality.
