# Kumi Backgammon

Kumi Backgammon is a playable reference application for [Kumihimo](https://github.com/animu-sphere/kumihimo). Like [Kumi Klondike](https://github.com/snkmcb/kumi-klondike), we use real games to find ways to improve Kumihimo and [report what we learn](docs/development/integration.md#findings-and-upstream-feedback). The game pairs a procedurally drawn Vulkan and Slang board with a native Kumihimo interface.

Two players can [play on Windows](docs/development/checks.md#local-classic) and share a keyboard or mouse for one cubeless game. See the [controls](docs/design/hud.md#playing-classic). Press M to switch between Material and Classic and R to toggle reduced motion. The CPU opponent and scored matches are planned.

![Material showing Ivory choosing between two routes from 8 to 5](docs/images/material.png)

The C++20 core plays a single game from supplied dice rolls and moves. [Build and run the tests](docs/development/checks.md#headless-checks) to replay complete games without a GPU.

An optional [Windows composition experiment](docs/development/integration.md#reproduce-the-experiment) draws a board point with an interactive Kumihimo button on one Vulkan device.

## Explore the design

- Review the [rules and example positions](docs/design/rules.md#test-positions), including when a player must use the higher die.
- See how [controls](docs/design/hud.md), [board rendering](docs/design/rendering.md) and [Kumihimo integration](docs/development/integration.md) fit together.
- Browse the [documentation](docs/README.md), [roadmap](docs/planning/roadmap.md) and [backlog](docs/planning/backlog.md).

## Participate

Read the [contribution guide](CONTRIBUTING.md) and [Code of Conduct](CODE_OF_CONDUCT.md). See [Support](SUPPORT.md) for questions and bug reports. Please report suspected vulnerabilities through the [security policy](SECURITY.md).

## License

Kumi Backgammon is licensed under the [Apache License, Version 2.0](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for separately licensed material.
