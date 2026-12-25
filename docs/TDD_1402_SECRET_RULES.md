# Stage 1402: what a secret bench keeps is its own data's

**Why** (Playtest, through the Inbox, main a01ebe8a8, urgent): Stage 1362 made puzzle 18 (Heavier for its size)
unsolvable. A lump's grams were told in its substance's line, which secrecy hides; there is no balance on the bench or in
the cabinet, and the walk-through says "Every lump's weight is shown, as everything's is". Meanwhile the details still
told each lump's room ("5.00 mL solids and liquids"), the one thing the player is meant to find with the glass. A hand
player made 50 actions and never found what was wanted. The Inbox: make the secrecy general and from the puzzle's data,
not one switch; guard it by playing every secret puzzle by its walk-through.

**What changes**
- `limits.secret` (chem-bench/2 and every file's limits) is `true`, a rule `{"items": [...], "hides": [...]}`, or a list
  of rules. A rule covers the vessels it names (none: all) and keeps any of `contents`, `mass`, `volume`, `ph`,
  `pressure`, `conductivity` (none named: `contents`, `mass`, `ph`, `pressure`, `conductivity`, which is `true`'s, so
  1362's seven other benches are as they were). A vessel keeps what any covering rule keeps. `Limits::hides(item, what)`;
  the strictest of a bench's, its tutorial's and its entry's joins their rules (a bare `true`, one rule of all).
- `ui_readout.cpp`: a vessel's details ask it per vessel: its pressure, pH, conductivity, spectrum, what it holds and
  where its numbers come from, and (new) its room ("mL solids and liquids") where kept; where what it holds is kept and its
  mass is not, its weight is told ("27.00 g in it"). `ui_reports.cpp`'s record buttons alike. Once solved, all is told.
- Puzzle 18: `[{"hides": ["contents", "ph", "pressure", "conductivity"]}, {"items": [the five lumps], "hides":
  ["volume"]}]`: each lump tells its weight and keeps its room; the glass tells its level, and not what was tipped in.

**The other seven** (27, 37, 38, 41, 44, 45, 52), checked against their walk-throughs: each reads only what stays told,
a crust left on the dish (its room after boiling dry, and the picture), fizz ("bubbles of gas rise through it"), colour
(the "colour:" line); none reads a mass, what a vessel holds or an unmeasured pH.

**Tests** (`native/tests/game/test_secret_walkthroughs.cpp`, failing first on main):
- 18 by what the screen tells: a hand that reads only details (the right button) weighs each lump, tips it into the glass
  ("Tip the solid": the screen takes the first solid, as its chip does), reads the rise, sorts it to the tray by g/mL;
  every lump's room is not told; the goals are met.
- the rules read, written back, joined as the strictest; a rule naming something unknown refused.

**Records**: none moves.
