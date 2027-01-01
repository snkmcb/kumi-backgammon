# HUD and controls

The player should always be able to tell whose turn it is, which dice remain and what action is available. Project the [current snapshot](architecture.md#from-command-to-frame) into Kumihimo views. Send actions back through the controller.

## Playing Classic

The game starts in Material mode. Both modes share the controls below. Board and motion settings last until the application exits.

Press C during the opening contest to switch between two local players and CPU Ink. New games keep this choice. In CPU mode you play Ivory. Ink takes the opening dice if it wins the contest, then rolls and plays automatically after each Ivory turn or forced pass.

Ivory rolls first in the opening contest. Ink rolls second. One press rolls both dice. Point numbers follow the mover, from 24 toward 1. Gold dots mark sources, a gold outline marks selection, mint dots mark destinations and a dashed outline shows focus. Dim dice have been used. The sidebar shows the last committed turn and pending steps.

| Action | Keyboard | Mouse |
| --- | --- | --- |
| Switch between Material and Classic | M | Keyboard only |
| Toggle CPU Ink during the opening contest | C | Keyboard only |
| Toggle reduced motion | R | Keyboard only |
| Roll or reroll a tie | Space | Roll |
| Move | Arrows or Tab cycle legal choices. Enter selects each endpoint. | Click both endpoints or drag from source to destination. |
| Choose between routes | Arrows or Tab, then Enter | Next route, then Apply / Confirm |
| Cancel | Esc | Drop outside the board or click the board to dismiss a route choice. |
| Undo one die | U | Undo |
| Commit the completed turn | Enter | Apply / Confirm |
| Reverse the view | F | Flip board |
| Replace the game immediately | N | New game |

F1 opens the controls dialog. A blocked roll passes automatically. Confirm the final bear-off to see the winner.

## Layout

A provisional layout from the bottom player's perspective follows. The bar divides each row into two groups of six.

```text
 KUMI BACKGAMMON                     New game    Settings
 Opponent · Pip 167                              Turn
 13 14 15 16 17 18 | BAR | 19 20 21 22 23 24     Dice
                   |     |                       Moves
      Dice         |     |           Off trays   History
                   |     |
 12 11 10  9  8  7 |     |  6  5  4  3  2  1     Undo
 Player · Pip 167                                Confirm turn
 Contextual hint
```

Collapse history first at narrow widths. Keep remaining dice and the primary action visible. Add score, cube ownership and the double response dialog with match play. Label the initial mode as a single game.

## Actions

| Situation | Player feedback and action |
| --- | --- |
| Opening | Identify both rolls and the starter. Explain a tie and reroll. |
| Before a normal roll | Enable Roll for the active human. |
| Checker on the bar | Focus the bar and outline only legal entries. |
| Moving | Mark source, legal destinations and consumed dice separately. Support drag or select then select destination. |
| Multiple paths | Show intermediate points and dice. Let the player choose, for example 8→7→5 or 8→6→5. |
| No move | Explain why the turn passes. Do not leave Roll enabled for the blocked player. |
| Path complete | Enable Confirm turn and allow Undo until confirmation. |
| CPU thinking or dice in motion | Identify the pending action. Keep settings and history available where safe. Allow skipping long rolls. |
| Game over | Announce the winner and offer a new game. Keep the move list readable. |

## Input ownership

Give an open modal exclusive input. Otherwise let the HUD claim a press first. Keep the same owner through motion and release, even across panel boundaries. Dropping a checker over Undo must neither move the checker nor activate Undo. Cancel capture and reset the preview on an invalid drop, Escape, focus loss, resize or modal opening. Restore visible focus when a dialog closes.

Provide keyboard navigation among points, bar, trays and controls, with selection, die choice, cancel, undo and confirm. Show actual bindings in settings and hints once assigned. Later map directional input, accept and cancel to a controller.

## Readability

Use distinct focus outlines, selection rings and destination shapes. Expose point number, owner, count and available actions as semantic information where supported. Check English and Japanese text, long labels, fallback glyphs and scaling. Keep the board playable with high contrast and reduced motion independently enabled.
