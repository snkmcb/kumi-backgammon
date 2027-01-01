# Kumi Backgammon

Kumi Backgammon is a desktop game in development. The design pairs traditional backgammon with a procedurally drawn Vulkan and Slang board and a native [Kumihimo](https://github.com/animu-sphere/kumihimo) interface.

Two players can [run Classic on Windows](docs/development.md#local-classic) and share a keyboard or mouse for one cubeless game. See the [controls](docs/hud.md#playing-classic). The CPU opponent and scored matches are planned.

![Classic showing Ivory choosing between two routes from 8 to 5](docs/classic.png)

The C++20 core plays a single game from supplied dice rolls and moves. [Build and run the tests](docs/development.md#headless-checks) to replay complete games without a GPU.

An optional [Windows composition experiment](docs/integration.md#reproduce-the-experiment) draws a board point with an interactive Kumihimo button on one Vulkan device.

## Explore the design

- Review the [rules and example positions](docs/rules.md#test-positions), including when a player must use the higher die.
- See how [controls](docs/hud.md), [board rendering](docs/rendering.md) and [Kumihimo integration](docs/integration.md) fit together.
- Browse the [documentation](docs/README.md), [roadmap](docs/roadmap.md) and [backlog](docs/backlog.md).

## Participate

Read the [contribution guide](CONTRIBUTING.md) and [Code of Conduct](CODE_OF_CONDUCT.md). See [Support](SUPPORT.md) for questions and bug reports. Please report suspected vulnerabilities through the [security policy](SECURITY.md).

## License

Kumi Backgammon is licensed under the [Apache License, Version 2.0](LICENSE). See [third-party notices](THIRD_PARTY_NOTICES.md) for separately licensed material.
