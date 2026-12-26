# TDD 1531: a sign tells one true reaction

GAME_SPEC §13.24, §18 RS3. Fix-forward of Stage 1165 (`docs/TDD_1165_REACTION_SIGNS.md`) and 1367's panel, reported by
Playtest (reproduced from a fresh start) and judged by Chem (ledger Y-1). The signs wrote false equations.

## What was false

1. Puzzle 22 untouched: over the salt cup `NaCl(s) + HHCO3(aq) -> NaHCO3(aq) + HCl(aq)` (42 W), over the saltpetre
   `KNO3(s) + HHCO3(aq) -> KHCO3(aq) + HNO3(aq)`. What happens is dissolving. The formula-unit writing paired each ion
   with the most plentiful ion of the other charge no process of the sign changed: the trace of carbonic acid from the
   air's CO2 (HCO3-, H+) was the only one, so Na+ became NaHCO3, Cl- became HCl, and the spectators one side had more of
   were paired with each other (H+ with HCO3-: `HHCO3`, the cation's H written beside the anion's own H).
2. Puzzles 4 and 34: sums of two or three reactions as one, the moment's ratios as coefficients (`73 CO2(g) + 3 CO3 2-(aq)
   + 10 CaCO3(s) + 13 H2O(l) + 60 OH-(aq) -> 86 HCO3-(aq) + 10 Ca2+(aq)`), changing every few seconds.
3. Plain salt water (puzzle 27): `9 CO2(g) + H2O(l) + NaCl(aq) -> NaHCO3(aq) + 8 CO2(aq) + HCl(aq)`: the same two faults, and
   at nanomoles a second, under any instrument there.

## The rule (Chem's)

A sum is one process only where its parts keep a fixed ratio because one makes what the other uses up. Where the thing
between them builds up, they are two. So:

- **Joining** (`lab_signs.cpp`): two reactions are joined by a species other than a hub (H2O, H+, OH-) where it is made by
  some and used up by others and builds up by no more than `ReactionSign::BUILD_UP_SHARE` = 1/2 of what passes through
  it (|made - used| <= 1/2 max(made, used)). A species only made, only used, or made much faster than used joins nothing.
  Why a half (a quarter first, then widened: chalk in acid split in the transient of its first seconds, and its badge's identity jumped, RS2): the intermediates of chalk in acid (CO3 2-, HCO3-) pass nearly all they receive on; the CO2 the chalk
  makes is about 12 % still in the water; a gas going in and reacting in the water (salt water: 8 of 9 stays as CO2(aq))
  builds up most of what passes. A half keeps what mostly passes through as one and splits what mostly stays. The hub joining is as before.
- **Dissolving** (a solid going to its ions, with or without water, nothing else changing) is its own equation, written
  in ions (`NaCl(s) -> Na+(aq) + Cl-(aq)`): no spectator is borrowed (a spectator only writes a neutral formula and is never
  left in the sign).
- **A spectator is bulk**: an ion no process of the sign changes writes a formula only where the vessel holds at least a
  `TOLD_SHARE` (a fiftieth) of the vessel's ions of its charge (water's ions left out); a trace of the air's carbonic acid
  does not. The first
  run on the runners found it: salt crystallizing in `cold_back` and `salt_fire` read `NaHCO3(aq) + HCl(aq) -> NaCl(s) +
  H2CO3(aq)`; now `Na+(aq) + Cl-(aq) -> NaCl(s)`.
- **H+ and OH- are never spectators** (the hubs): they wrote an acid or a base the vessel did not hold (`cold_back`:
  `KHCO3(aq) + HNO3(aq) -> KNO3(s) + H2CO3(aq)`; now `K+(aq) + NO3-(aq) -> KNO3(s)`).
- **Spectator pairing** counts an acid's hydrogens once (`salt_text`: H+ with HCO3- is H2CO3; two H+ with HPO4 2- is
  H3PO4).
- **No coefficient over 12** (`MOST_COEFFICIENT`) once divided by the greatest common divisor: `least_whole` refuses a
  denominator that gives more; the shares then written as they are are scaled so the largest is 12.
- **A least to tell** (`TOLD_SHARE` = 1/50, `LEAST_MOL_MINUTE` a micromole a lab minute): a sign whose largest term turns
  under a micromole a lab minute lies under any instrument the bench gives in a minute's watching and reads as a
  chemistry that is not there ("hydrochloric acid forming"); one under a fiftieth of the largest sign of its vessel in both its amount and its heat is
  noise beside it (the same fiftieth as `SHOWN_SHARE`, the panel's names). The micromole is the number Stage 1165's
  "running" already used. Such a sign is not in `ItemView::reactions`; its changes are in `ItemView::untold` (and
  `Lab::Kept::untold`), which RS1 adds back, so the signs still add up to what the reactions did.

- **The badge follows the part that carries most** (`ui_signs.cpp`): badges are given to signs by the most reactions
  shared, the largest overlap first over every pair of a vessel's signs and badges (before, each sign in view's order took
  the best badge left, so a small sign read first took the big one's). Chalk in acid ends in about a lab second (the acid is
  gone: Stage 1367's tests had been held to a sign that ran for minutes by the old one-sum of what was left: the carbon
  dioxide leaving, the bicarbonate settling); what is left is now its own signs, and the chalk's badge passes to the one
  sharing most of its reactions, its fade unbroken (RS2), no limit widened. Played at a person's pace in
  `test_reaction_signs_screen.cpp` (two lab seconds, frame by frame, the hand moving in the view).
- **`reactions_w` is exact** (`ItemView::untold_w`): the vessel's total watts are the told signs' watts plus the untold signs'
  watts, to 1e-9 (the tolerance of 1e-5 first put in the test was loosening, and is reversed).

- **`secret_log` (Stage 1514's test, with Stage 1528's ice bath)**: puzzle 41 (`four_clear_cups`) logged three rows on the
  merged main (the seeded chalk row, the bath's water freezing, and a third of the bath) and logs two with 1531: the third
  was the bath's steam condensing (`H2O(g) -> H2O(l)`, 4.7e-7 mol/s, measured on the runners, beside two traces of
  carbon dioxide at 1e-9), under a fiftieth of the freezing's amount and heat: the kind a sign no longer tells; the freezing is still told. Its expected
  count is 2; every row's no-name check is as before.

## Open

Chalk in acetic acid shows, in one sign, H+ consumed and OH- formed together (`3 CaCO3(s) + 4 H+(aq) -> 3 CO2(g) + 3
Ca2+(aq) + H2O(l) + 2 OH-(aq)`): the hub reaction (H+ + OH- -> H2O) is shared among the signs by weight and a sign that both
takes H+ and makes OH- is left with both. Not touched here; its own stage.

## Tests (`test_sign_truth.cpp`, lab_tests)

| What | Test |
|---|---|
| puzzle 22: salt and saltpetre dissolving are `NaCl(s) -> ...` and `KNO3(s) -> ...`, no HCO3, HCl, HNO3 | first test |
| puzzles 4, 34, 27: RS1 and RS3 hold at 0.5, 2 and 6 s; no coefficient over 12; no HCl or HNO3 made where the bench has none | second |
| salt water: no HHCO3, no NaHCO3, no HCl | third |
| RS3 fires on a spectator on both sides, a 73, an HHCO3 | fourth |
| every puzzle's first six lab seconds (64 benches, three readings each) | fifth |

RS3 (`lab::check_RS3`) is read by tests, not asserted as each view is made: an assert in every view would abort a game on
a sign nobody has seen; a violation found is a test failing, and the sign is mended at its cause.

## Records

No save, digest or export holds a sign (as 1165). `bench/` sessions, verify records and the reaction log (Stage 1173) were
read: the log keeps running whole signs by their equation, so a log made with false equations is not a golden;
`test_reaction_signs.cpp` and `test_reaction_log.cpp` read signs live. No golden is made now; any that moves is listed
below.

Puzzle goals: none of `data/puzzles/*.json`'s `goals` reads a reaction, a sign or the log (searched for "reaction", "sign", "log"),
so `test_puzzle_solutions` is not owed by this stage.

Moved goldens: none found by reading (the gate on the tip decides).

The calculator's whole-run processes (`Lab::kept`) are all told: it reports slow ones as slow (Stage 1391's zinc in iron(II)
sulfate is under a micromole a minute and is the answer).
