# Development direction

Our primary goal is to strengthen Kumihimo. Like [Kumi Klondike](https://github.com/snkmcb/kumi-klondike), Kumi Backgammon is a playable reference application. A complete local game gives us repeatable situations that exercise the UI, from dragging a checker across a button to choosing between two routes and undoing a move.

Prioritize correct turns, responsive controls and readable graphics, in that order. When choosing between features with similar value to players, favor the one that tests a Kumihimo interaction other applications can reuse. A tested example of how to use an existing API is a useful result.

## Design principles

- Keep the [rules](../design/rules.md) independent of time, input devices and graphics. Every highlighted move must belong to a legal turn.
- Give people control over ambiguous routes. Let them shorten animation without changing dice, targets or results.
- Generate the board, checkers and dice in code. Use the same layout for drawing and input.
- Keep backgammon decisions here. Bring reusable questions about focus, composition, text or resource ownership to [Kumihimo](../development/integration.md).
- Follow [Kumi Klondike's development workflow](https://github.com/snkmcb/kumi-klondike/blob/92f817ca8babe0e1fa0a1b26041384c2765cd524/docs/direction.md). Write repository documentation and upstream reports in English.

## Scope

Start with local two-player games, then add a CPU opponent. Defer match play until single games are reliable. Online play, accounts, rankings and trained AI are outside the initial scope. Exclude wagering, payments tied to play and cash redemption.

## Task lifecycle

1. Give each [backlog](backlog.md) item a permanent `BG-NNN` ID, priority, intended outcome, prerequisites and acceptance checks. Never recycle an ID.
2. Move the whole entry to [current tasks](current.md) when work starts. Keep one primary task and explain any independent work running alongside it.
3. Track progress, remaining steps and evidence there. Return paused work to the backlog with the reason and a restart point.
4. Remove completed entries after review against the criteria below. Keep history in Git, issues and pull requests. Preserve reusable observations in the [integration notes](../development/integration.md).

### Completion criteria

Check the intended outcome against the [development checks](../development/checks.md). Record the environment, results and any unverified cases. For each Kumihimo integration change, record the [feedback decision](../development/integration.md#findings-and-upstream-feedback) with the evidence. Link the upstream discussion or explain how the existing API or a host change covered the case. For investigations, document the evidence and decision so the next task can use them.

## Original work

Use traditional rules and an original implementation, board design, shaders, icons, explanatory text and sounds. Treat [BoardGameGeek's entry](https://boardgamegeek.com/boardgame/2397/backgammon) and [public domain listing](https://boardgamegeek.com/boardgamepublisher/171/public-domain) as background only. Do not copy product artwork, software or rulebook illustrations and prose.

Original work is licensed under the [Apache License, Version 2.0](../../LICENSE). Record third-party terms in [third-party notices](../../THIRD_PARTY_NOTICES.md) and verify them during the [release review](../development/checks.md#release-review).
