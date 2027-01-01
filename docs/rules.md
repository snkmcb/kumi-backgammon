# Rules

The first playable version covers one game without a doubling cube. All point numbers below are from the moving player's perspective. Both players move from 24 toward 1. Your point `p` is the opponent's `25 - p`.

## Start and finish

Each side starts with two checkers on 24, five on 13, three on 8 and five on 6. Both bars and off trays are empty. Each player rolls one six-sided die. Repeat ties. The higher roller plays **both opening dice** immediately. On subsequent turns the active player rolls both dice.

The first player to bear off all 15 wins. Stop play on the winning move, even if dice remain. Show the result after confirmation.

## One die

- Move one checker by the full die value. A destination with two or more opposing checkers is blocked. Landing on a lone opponent (a blot) sends it to the bar. Friendly checkers can stack freely.
- With any checkers on the bar, enter one at `25 - die` before moving any checker on the board. Repeat while the bar is occupied. Entry can hit a blot.
- Bear off only when every checker still in play is on points 1 through 6. A matching die removes a checker from its point. A larger die can remove a checker only from the highest occupied friendly point. Ordinary moves inside the home board remain possible.
- Recheck eligibility after each step. A hit suspends bearing off until the checker returns home.

## A complete turn

1. Expand doubles into four uses of the same value. For distinct dice explore both orders.
2. For each remaining value, try every legal single step on a copy of the position, then recurse with that die removed. End a path when no step remains or the player wins.
3. Keep paths using the most dice. If distinct dice permit only one use and either value works, retain only the higher value.
4. Offer the next steps of surviving paths that match the moves already made. Preserve intermediate points and consumed dice even when paths lead to identical boards.

An empty path means a forced pass. Show the reason and advance once, automatically or after acknowledgement. Never offer a voluntary pass. Undo restores a step and its die before confirmation. It cannot reroll or reopen a committed turn.

## Test positions

Use mover-relative numbers for both sides. Each listed point holds one checker unless marked `×N`. Unlisted checkers are already off. These are small rule fixtures, independent of how a game reached them.

| Mover | Opponent | Dice | Expected result |
| --- | --- | --- | --- |
| 8 | 6×2 | 1, 2 | Only 8→7→5 uses both dice. |
| 8 | 5×2 | 1, 2 | Either die works alone. Require 8→6 with 2. |
| 8 | 6×2, 5×2 | 1, 2 | Only 8→7 works. Keep the smaller die. |
| 8 | 24 | 1, 2 | Keep both routes to 5 via 7 and 6. |
| Bar, 6 | 24×2, 23×2 | 1, 2 | Pass even though the checker on 6 could move. |
| Bar, 6 | 24, 23×2 | 1, 2 | Enter on 24 and hit. The remaining 2 can move 24→22 or 6→4. |
| 10 | 4×2 | 2, 2 | Play 10→8→6 and stop after two uses. |
| 5, 2 | 24 | 6, 1 | If 6 is used first, remove 5 only. |
| 7, 2 | 24 | 1, 2 | Bearing off 2 becomes possible after 7→6. |
| 1 | 24 | 2, 5 | Use 5 to bear off the last checker and win. |

## Match play

This extension adds a target score. Start each game with a centered cube worth 1. Before rolling on a normal turn, the player may offer a double if the cube is centered or theirs and doubling is enabled. Suspend rolling until the opponent responds.

- **Take** doubles the value and gives ownership to the accepting player. The proposer still rolls.
- **Pass** ends the game and awards the proposer the value before the offer.
- **Bear off** awards the current cube value times the multiplier below.

| Loser's position at the finish | Result | Multiplier |
| --- | --- | --- |
| At least one checker off | Single | 1 |
| None off, at least one on the bar or in the winner's home board | Backgammon | 3 |
| None off, neither condition above | Gammon | 2 |

End the match when a score reaches or exceeds the target. Check doubling, multiplication and score addition for overflow. Suppress offers when the current cube already suffices for either side to win the match regardless of who wins the game (dead cube).

Disable doubling for the first game immediately after a player reaches one point from victory. Track Crawford use across games. For example, in a five-point match at 4–2 the next game is Crawford if the leader just reached 4. If the trailer wins a single, doubling returns at 4–3. Exclude Jacoby, beavers and automatic doubles.

## References

The plan draws on the USBGF [basics](https://usbgf.org/backgammon-basics-how-to-play/), [beginner's guide](https://usbgf.org/beginners-guide-to-backgammon/) and [in-person rules](https://usbgf.org/tournament-rules/rules-for-in-person-play/). Physical dice procedures are outside this digital design. Tournament compliance is unverified.
