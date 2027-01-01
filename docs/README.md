# Kumi Backgammon

Like [Kumi Klondike](https://github.com/snkmcb/kumi-klondike), this game exists to improve [Kumihimo](https://github.com/animu-sphere/kumihimo) through real use. We turn interactions at the board into reproducible tests and [share findings with Kumihimo](integration.md#findings-and-upstream-feedback).

The [Windows prototype](development.md#local-classic) supports two local players. The [headless tests](development.md#headless-checks) play and reproduce complete single games. Material and Classic share one board layout. CPU play and matches are planned.

| Question | Read |
| --- | --- |
| What belongs in this project? | [Development direction](direction.md) |
| What should ship first? | [Roadmap](roadmap.md) |
| What can I pick up? | [Backlog](backlog.md) and [current tasks](current.md) |
| Which moves may a player make? | [Rules and test positions](rules.md) |
| Who owns the state and how does a turn replay? | [Architecture](architecture.md) |
| How does the player choose a move? | [HUD and controls](hud.md) |
| How do we draw the board? | [Rendering](rendering.md) |
| How do the board and Kumihimo share input and graphics? | [Integration notes](integration.md) |
| What evidence do we need before shipping? | [Development checks](development.md) |
