# Contributing to Kumi Backgammon

You can help now by checking a [rule example](docs/design/rules.md#test-positions), identifying an ambiguous interaction or improving the documentation. Please follow the [Code of Conduct](CODE_OF_CONDUCT.md).

## Choose a change

Check the [roadmap](docs/planning/roadmap.md), [current tasks](docs/planning/current.md) and [open issues](https://github.com/snkmcb/kumi-backgammon/issues). Small corrections can go straight to a pull request. For larger changes, describe the player experience and how to test it in a [feature request](https://github.com/snkmcb/kumi-backgammon/issues/new?template=feature_request.yml).

For planned work, follow the [task lifecycle](docs/planning/direction.md#task-lifecycle). Keep the same task ID when moving an entry from the [backlog](docs/planning/backlog.md) to current tasks.

## Prepare a pull request

1. Fork the repository if needed and create a branch from `main`. Keep the change focused.
2. Write documentation in English. Check relative links, examples and consistency with the [architecture](docs/design/architecture.md). Distinguish planned behavior from tested behavior.
3. For a rules change, include the position, player to move, dice and expected legal paths. Explain why any apparently valid first step must be excluded.
4. Run the relevant [development checks](docs/development/checks.md), including [format-check](docs/development/checks.md#format-c) for C++ changes. Include tests for new behavior and update the build instructions when they change.
5. Summarize the result, link related issues and list checks performed or skipped. For visual changes, include a screenshot, window dimensions and display scale when available.

If an interaction exposes a reusable Kumihimo problem, record the dependency revision, smallest reproduction and workaround in the [integration notes](docs/development/integration.md). Follow the [security policy](SECURITY.md) for sensitive findings.

## Licensing

Submit original contributions under the [Apache License, Version 2.0](LICENSE). For third-party material, identify the source, version and license, include required license texts and update [third-party notices](THIRD_PARTY_NOTICES.md).
