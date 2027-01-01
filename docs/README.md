# Kumi Backgammon documentation

Play a cubeless game on Windows against another local player or CPU Ink. Start with the [controls](design/hud.md#playing-classic) or [build the game](development/checks.md#local-classic). For a GPU-free introduction, [replay complete games in the core tests](development/checks.md#headless-checks).

## Planning

- [Direction](planning/direction.md) explains how the project helps Kumihimo and how to take a task through review.
- [Roadmap](planning/roadmap.md) defines the milestones and release scope.
- Check [current tasks](planning/current.md) before choosing work from the [backlog](planning/backlog.md).

## Game design and architecture

- [Rules and test positions](design/rules.md) cover legal turns and edge cases.
- [Architecture](design/architecture.md) traces a command from the game state to the screen.
- [HUD and controls](design/hud.md) describe how players choose moves and routes.
- [Rendering](design/rendering.md) covers the shared board layout and both visual modes. Compare [Classic](images/classic.png) and [Material](images/material.png).

## Development

- [Development checks](development/checks.md) cover builds, desktop tests, performance and release review.
- [Windows icon and social preview](development/checks.md#windows-icon-and-social-preview) covers artwork sources and regeneration.
- [Windows packaging](development/checks.md#windows-package) explains how to create and test the ZIP. It includes the [player guide](development/PLAY.txt).
- [Kumihimo integration](development/integration.md) documents the [composition experiment](images/composition.png), input handling and upstream reports.
