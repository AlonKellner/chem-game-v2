# Stage 779: the screen as the approved mockup

GAME_SPEC §13.1. Roadmap T-UI-1b. The screen's own drawing changes; no lab behaviour moves.

## 1. Why

On 2026-12-22 the user looked at Stage 679 and said: "It looks better than before, but it doesn't look like the mockup,
which was way more pretty." Then: "If they want to match the mockup at a later stage, that's fine. But the look is not as
good as I expect it to be." 679 landed as it stood. This stage matches the mockup the user approved: inbox q154 size A,
q167's outline, and "the panel of B with the focus of A". The bar is the mockup's prettiness.

## 2. The differences, and the decisions (inbox q335, answered on the user's behalf: the mockup's choice in each)

Mockup and 679 side by side: `~/Library/Caches/chem-game-v2/wip/screen/m779/differences.md`.

| # | Mockup | 679 | Decision |
|---|---|---|---|
| 1 | No bar. A goals pill at the top left, a clock pill at the top right | The old 64 px bar | The pills. The bar's other controls go in a small menu from the clock's pill (q335 a) |
| 2 | Narrow rounded tabs, their names upright and bold | 112 x 47 square blocks | The tabs |
| 3 | Supplies: a floating rounded card, 4 columns of light tiles with simple icons | Full-height flush panel, the rendered glassware | The card. Icons in the contents' own colour, as the optics give it (q335 b) |
| 4 | Focus: a floating card beside the element with a leader line (gauge, big reading), and a knob card for the burner | Full-height details panel of text | The cards. The full list is kept in the debug view (q335 c) |
| 5 | The outline of the focused complex | Not seen in 679's capture | Checked and drawn on any focus |
| 6 | The bench at the screen's foot | A tall bench band and an empty band below it | No empty band |
| 7 | A heavier sans, high contrast | The regular face, grey | Bold for titles, chips and readings |
| 8 | Dark cards with soft shadows, one green accent | Flat blocks | Cards |
| 9 | Even margins | Flush to the edges | Margins |

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The draw list's cards and bold or turned text. A Rect's `width` from 2 up is its corners' radius and `count` its soft shadow. A Text's `width` is its style. Same ABI; the Godot host draws them by `StyleBoxFlat` and a `FontVariation` | written |
| 2 | Rounded buttons; the booknotes as narrow upright tabs; Supplies, Storage and the details as dark floating cards | written |
| 3 | No bar: the wall above the room. The clock's pill (running or paused, the time, the speed) is a booknote: its menu, a card in a sixth space (`Drawer::Menu`, `MENU_CARD`), holds the experiments, pause, reset, the notebook, the speed, check every step, lights, debug and notices. The goals' pill shows each game goal ticked once met | written |
| 4 | Supplies' tiles | |
| 5 | The focus card and the burner's knob card | |
| 6 | The bench at the screen's foot | |
