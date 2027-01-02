# TDD 1918: the top of the screen in look B (row style1)

White cards with look B's corner in place of the dark pills: the clock and its menu, the room's air, the person's four bars, a puzzle's help,
"fit" and "whole" with the scale, the spoilt bench's card (its heading a red bar). `look_b_from` (Stage 1865) turns what is painted with the dark
look's colours; the pill, the bars and the gear read `look_b.hpp` themselves.

- **A bar**: the pH icon's green, orange under `warn_share`, the red of bad words under `danger_share`; its words beside it in the quiet ink.
- **Gear**: worn, white on the open tab's blue; there and not worn, black; not on this bench, the mass icon's grey (3.1 to 1 on white). (Stage 1957: every piece can be worn on every bench, so none is grey.)
- **The clock's menu** is 24 px narrower, its left edge where it was. Its right edge lay under the side tabs, 16 px of "debug" and "notices" with it; now no tab and no
  menu cover each other, so a click is never another's. Its buttons are painted by several panels, so the menu is turned at the end, by place.
  "save the situation for a report (F5)" (Stage 1870, met when main was merged) is 288 wide like its neighbours.
- "whole" and its scale were light words on the light wall.

Left: the vessels' titles, the pour's actions and bars (row style2, Screen's); the details' panel.

Tests: `test_look_b_bars_1918.cpp`: within each of these no colour outside look B's set and every word at 4.5 to 1 on what it stands on (4 on the
user's own blue), by a hand at a person's pace. `test_help_fold.cpp` finds the help's card by its fill, which is look B's white now. `test_booknotes.cpp`'s
reader of a chosen thing's white outline leaves out the strip of the top's cards, as it leaves out the tabs (Stage 1875).

Found by the gate: moved 24 px left instead, the menu lay over "event" in the notices' panel, and a press there with no glide before it was the
menu's (`test_notices.cpp`). So its left edge stays.
