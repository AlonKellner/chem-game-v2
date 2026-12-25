# TDD 1230: the text player says which side panel lies over a thing (Stage 1230)

A beginner on puzzle 2, by name (2026-12-24), pressed the storage booknote to read the goals. That pins the panel open, over cups A and B.
Then `hover item:cup_b` answered "There is no "item:cup_b" on the screen now. `look` lists what is there", and `look` listed it. The player tried
both views and gave up without moving any liquid.

Stage 1151 gave the notices, the notebook and the other regions their word; the booknotes' panels go another way (`Ui::locate` finds nothing under
them), and were missed. `Ui::covered` now names them too, by `Impl::panel_over`, which `under_panel` is now made of.

| | Before | Now |
|---|---|---|
| a thing under a pinned side panel, by name | "There is no ... on the screen now" | "... is under the open storage panel: a press there would meet the storage panel. Shut or move away what lies over it first." |

`hover` and `wheel` also stopped short where `click` did not: with a panel only looked at (hovered, not pinned), the pointer was never taken off it, and
the thing under it was refused. They go as a click goes now (`TextPlayer::reach`): off the panel first.

The puzzles' help card (Stage 1171) hides what is behind it from `Ui::locate` in the same way: it is named too ("puzzle help").

Not changed: a panel opened by hovering shuts as the pointer leaves for the thing; the tree still has what a pinned panel covers, since the keyboard's
focus on it brings it out. Test: `test_text_player.cpp`, that player's own gestures.
