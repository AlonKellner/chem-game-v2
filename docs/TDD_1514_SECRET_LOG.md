# TDD 1514: the reactions tab keeps a bench's secret

An urgent small fix for session Year1, built on `stage-1367` (754e80321c, which holds Stage 1173's reaction log and Stage
1367's reaction signs). GAME_SPEC §13.29 (the log), R-LESSON-2 (a secret bench names no substance).

## What leaked, and from when

Stage 1173's reaction log logs every running reaction sign of a vessel on the bench, on any bench, and the notebook's
"reactions" tab writes each one's equation in full, in its runs and in the tree. Stage 1367 taught the sign itself to keep
a bench's secret: on a secret bench not yet solved (Stage 1170) its panel and the tree say `signs::SECRET_WORDS`, "a
process runs here: to find out", and on a bench with `"products_hidden": true` it shows "?" for what forms. The log was
not taught the same. So on a secret puzzle, chalk tipped into one of the clear cups is logged at once, and the tab
says `CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)`. That names the acid the puzzle asks the player to find.

When this stage began (main at 50db5b5a19, 2026-12-25) neither 1173 nor 1367 was on main: 1173's log reaches main
inside 1367's branch, which landed while this stage was built (main 4f6552a25, merged here).
**Main leaks from 1367's land until this stage lands.** Found by Stage 1488 (the reactions seen on a substance's page),
which had the fix mixed into its larger change. This stage takes out only the tab's part, so it can land first.

## Which puzzles were affected

Every puzzle whose bench hides anything. Today that is eight puzzles, all secret. No puzzle bench has `products_hidden`
yet: only Stage 1367's test bench does.

| No. | Puzzle | Id | What runs there that the tab named |
|---|---|---|---|
| 18 | Heavier for its size | `heavier_for_size` | nothing: secret by rules (Stage 1402); a lump tipped into the water logs nothing |
| 27 | Which ones hold salt? | `hold_salt` | a salt cup poured into another logs `... + NaCl(aq) -> NaHCO3(aq) + ... + HCl(aq)` (the cup's air): the salt named |
| 37 | Acid or water? | `acid_or_water` | chalk in a cup of acid: `CaCO3(s) + 2 HCl(aq) -> ...`, the acid named |
| 38 | Acid, water or base | `acid_water_base` | chalk in a cup of acid, the same |
| 41 | Four clear cups | `four_clear_cups` | chalk in the acid cup, the same |
| 44 | Two dyes, six cups | `two_dyes` | a base cup poured into an acid cup: `HCl(aq) + NaOH(aq) -> H2O(l) + NaCl(aq)`, both named |
| 45 | One dye, and a little base | `one_dye_a_little_base` | the dropper's base into an acid cup, the same |
| 52 | Sharp, or deep? | `sharp_or_deep` | chalk in either acid: which acid is which |

(1488's TDD counted seven. It left out puzzle 18, whose `secret` is a list of rules (Stage 1402) rather than `true`; `LabView::secret` holds for it all the same.) What each logs is from this stage's live case
(its remote run's messages, 2026-12-25). In every puzzle but 18 the tab gave the answer away. In 37, 38, 41 and 52 chalk
fizzing is the puzzle's own test, and the tab named the acid. In 44 and 45 mixing two cups named the acid and the base.
In 27 it named the salt. Water evaporating (`H2O(l) -> H2O(g)`) and carbon dioxide leaving (`CO2(aq) -> CO2(g)`) are
logged on most of them too.

## The rule

The names are 1488's, so 1488 can sit on top unchanged where it can (`lab/reaction_log.hpp`):

- `lab::Hidden` { None, Products, All }. `LoggedReaction::hidden` is what its bench kept from view when the row was
  seen: All on a secret bench not yet solved (`LabView::secret`), Products on one with `products_hidden`, else None.
- `ReactionLog::see` sets it when it logs a row. When the same equation is seen again on a bench that keeps less, the
  row's `hidden` is lowered to that. This covers an open bench, or the same bench once it is solved. Where and when the row
  was first seen do not change. A row lowered this way does not count as added.
- Kept with progress as `"hidden": "all" | "products"`, written only when it applies. So an older file, which has no
  rows with it, is written back exactly as it was. Any other word is refused, and the reason names `"hidden"`.
- `lab::shown_as(row, done)` is what a row shows now: its `hidden`, or None once its bench's id is in progress's `"done"`.
  The free lab's bench `""` never counts as solved. A secret bench opened outside the catalogue keeps its rows hidden until
  they are seen on an open bench.
- The tab (`ui_log.cpp`: `log_row_runs`, and the new `log_row_words` for the tree):
  - a row shown All is `SECRET_WORDS`, with its heat and where and when it was seen (the vessel's label as the bench
    showed it);
  - a row shown Products is its left side and "?" (`signs::equation_runs`, products_hidden). In words: "<left> -> ?".

Left to 1488: the row's `takes` and `makes` lists (only the page needs them), `species_in`, `seen_with`, PG2 and the
page. 1488's `see` fills the lists in the same loop. Its aggregate initialisers put them before `hidden`, so its header
wins that one line.

## Tests (`native/tests/game/test_secret_log.cpp`, lab_tests)

- `secret log: a row's "hidden" is kept with progress only where it applies, ...`: a round trip of None, All and
  Products rows; an older file read as None and written back as it was, through `log_json` and through the screen's
  progress; `"hidden": "some"` refused; `shown_as` for done and for the free lab.
- At a person's pace (the notebook and its "reactions" tab opened by a hand carried a frame at a time, `reach::locate`;
  the rows read from the tree and from the text drawn in each row's box):
  - `... on each puzzle that hides anything, the reactions tab names nothing ... until the puzzle is done, then names it
    whole`: every puzzle of `data/puzzles.json` whose bench is secret or hides its products (found from the data, eight
    today), chosen from the catalogue. A row of that puzzle's is given in progress. The tab says `SECRET_WORDS` and its
    heat. Neither the tree nor the picture holds a formula piece of the equation ("CaCO", "HCl", "(aq)" ...) or a name
    of its substances. With the puzzle in `"done"`, the same row is said and drawn whole.
  - `... chalk tipped into acid on a secret puzzle is logged as hidden, ...`: the live path. Puzzles 37, 38, 41 and 52
    get chalk tipped into an acid cup. Puzzles 44, 45 and 27 get a mix of their own cups, and 18 a lump tipped into its
    water (which logs nothing). Each row is logged with the puzzle's id and `"hidden": "all"`. The tab draws no formula piece of any logged
    equation. Neither the tree nor the picture says a name of the species a still-running sign's panel would name
    (`signs::species_of`), except names the bench's own labels already say ("caustic soda, by the drop"). Once the
    puzzle is done the tab names them.
  - `... the free lab's secret bench is never done, ...`: 1367's chalk bench made secret. Its row stays secret with every
    puzzle and `""` in `"done"`. The same progress on the open bench, where the chalk runs, lowers the row: `"hidden"` is
    gone, the bench stays `""`, and the tab shows the equation.
  - `... a bench hiding its products shows what a reaction takes and "?" ...`: 1367's chalk bench with
    `products_hidden`. The row is logged with "products". The tab says "<left> -> ?" and draws "?" and the chalk. It
    draws no formula piece only the products have, and the tree names no product. On the open bench the row is whole.

Stage 1173's `test_reaction_log.cpp` and Stage 1367's `test_reaction_signs.cpp` and `test_reaction_signs_screen.cpp`
run again with them, in one remote run.

## SM1

Nothing new moves at once. A row's words change only when its bench is solved or the same reaction is seen on a more open
bench, and the tab is usually closed then. If it is open, a row's height may change between the secret words and the
equation, and the rows under it move in that frame. This is not eased here: it is 1488's to ease if it wants to.

## Records

None expected, and none moved. Progress is the host's: no save, digest, export or record holds it, and its new field
is written only where it applies. The lab is only read (`see` reads the view), so no verify digest moves. Checked
2026-12-25: nothing under `bench/` (carry, estimates, o4, sessions, smell, smooth, states, verify) names any of the
eight puzzles, `tab:reactions`, `notebook:reaction`, progress's `"reactions"` or `products_hidden`.

## Docs

GAME_SPEC §13.29's "What a row keeps from view" bullet, version 0.1521.2; CHANGELOG; ARCHITECTURE's 1514 line (no new
header: `lab/reaction_log.hpp` grows).
