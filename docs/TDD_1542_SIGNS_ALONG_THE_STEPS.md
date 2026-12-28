# TDD 1542: the signs along the steps

GAME_SPEC §13.24, §18 RS3. Follow-up of Stages 1531 and 1541 (`docs/TDD_1531_TRUTHFUL_SIGNS.md`,
`docs/TDD_1541_SIGNS_PAST_THE_FIRST_SECONDS.md`). Found by Playtest on main 321491292e, and by Watch's train run 51927593112.

## What was false (before, main 321491292e)

1. **Two reactions summed, with decimal coefficients.** Puzzle 4 (`no_room`), all 20 mL of the acid poured into cup A over
   the chalk under its water, read 0.5 s later: `0.644 HCO3-(aq) + 5.68 CaCO3(s) + 12 H+(aq) -> 6.32 CO2(g) + 5.68 Ca2+(aq) +
   6.32 H2O(l)` (reproduced by the test's own `pour ... "all": true`; Playtest's 0.358 / 5.82 at 3 s came by the slider's pour,
   which I did not reproduce: with the whole acid poured at once the chalk's sign is gone by 1 s). The first fifth of a second
   was whole (`CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)`).
2. **A reagent the vessel does not hold.** Puzzles 4 and 34 opened (0.5, 2, 6 s) with `2 H2CO3(aq) + Ca(OH)2(aq) -> 2 H2O(l) +
   Ca(HCO3)2(aq)`, ionic `H+(aq) + OH-(aq) -> H2O(l)`: the water's own ions meeting (a trace of each), written by pairing H+
   with the vessel's most plentiful anion and OH- with its most plentiful cation. No calcium hydroxide was put there.
3. **Along the solutions** (Playtest's suggestion): 65 solutions of `puzzle_solutions.json`, 1442 steps, 16273 vessel readings
   (see After). With only the whole-coefficient clause added to main's code, the readings that failed were
   `2.9 Na+(aq) + 1 Cl-(aq) + 1.9 KCl(s) -> 1.9 K+(aq) + 2.9 NaCl(s)` (puzzle `both_alone`, two crystallisations and a trace of
   hydrogen chloride joined through Cl-), `7.36 CaCO3(s) + 6.36 H2O(l) -> 1 CO3 2-(aq) + 6.36 HCO3-(aq) + 7.36 Ca2+(aq) + 6.36
   OH-(aq)` (`acid_or_water`, `acid_water_base`), and `6.3 CO2(aq) + 5.3 H2O(l) + 1 OH-(aq) -> 6.3 CO3 2-(aq) + 11.6 H+(aq)`
   (`too_much`: H+ and OH- opposite as well). (These were read on my first version of the rule plus the new clause, not on
   an unmodified main; the case of puzzle 4 and the Ca(OH)2 were read on unmodified main.)
4. **A flicker** (Watch, from Year1): puzzle 41's ice bath told `H2O(g) -> H2O(l)` (4.9e-7 mol/s, 0.022 W) from 3 s to 6 s. Its
   freezing, 3.66 W at 1 s, turns to melting through 0.41 W (3 s), 0.35 W (4 s), 0.73 W (5 s), 1.03 W (6 s): a fiftieth of
   the instant's largest is 0.008 to 0.02 W, so the steam crossed the line for four seconds and left it at 7 s (1.36 W). A
   hand opening the notebook then saw a third row in the log.

## The cause

Reactions are joined by a species where one makes what the others use up and it builds up by no more than `BUILD_UP_SHARE` of
what passes (1531). Chalk's carbonate chain (CaCO3 -> CO3 2- -> HCO3- -> CO2) is joined through the carbonate and the
bicarbonate; beside it the water's own bicarbonate goes the same way. Through HCO3- more passes out (3.81e-6 mol/s in the
`too_much`-like case of the debugging, 6.32 against 5.68 in puzzle 4) than chalk's chain makes: the species is drawn down by
10 %, under the half, so the join holds and the sign's terms are the sum of chalk's process and the bicarbonate's, in the
ratio of the moment: 5.68 : 0.644. Nothing in 1531 or 1541 asked of a joined sign that its numbers be whole beyond the 5 % fit
that falls back to shares.

The Ca(OH)2: `molecular_of` pairs an ion with the most plentiful spectator of the other charge; for the hub ions (H+, OH-) in the
water-ions sign, the "spectator" is a stranger to the ion's source.

The flicker: the 1/50 share (`TOLD_SHARE`) is measured against the vessel's largest sign of the instant.

## The rules (general; no species named in the code)

- **A joined sign's numbers are whole, or it is two processes.** `signs_of` joins as before; where a group's terms fit no
  whole numbers (`least_whole` within 5 %, none over 12) it is cut: of the species the group's reactions pass (both made and
  used, by two or more of them, joined by the half rule), the one made and used the most unlike (|made - used| / larger) is
  taken out of the joining for those reactions, and the groups are made again, until every group fits. Where the cut leaves
  the species' two sides as two groups, one making it (m) and one using it up (u), the larger (u, here HCO3- used 6.32 against
  5.68 made) is joined to the smaller as to m/u of itself: the smaller's sign is then the whole process through the species
  (chalk to carbon dioxide), and the rest (1 - m/u) of the larger is its own sign (the bicarbonate's: `HCO3-(aq) + H+(aq) ->
  CO2(g) + H2O(l)`). Where nothing is left to cut, each of the group's reactions is told alone and takes no share of the
  water's ions. The cut is tried only for a group that does not fit, so no sign that was whole moves.
- **An acid or a base taken up is a compound the vessel holds.** H+ or OH- consumed is paired with the counter-ion into a
  formula (HCl, H2CO3, Ca(OH)2) only where the vessel holds the ion at least `TOLD_SHARE` of the counter-ion's amount, or
  turns a tenth (`TURNED_SHARE`) of it over the seconds read (an acid eaten as it is read; the calculator's end state, where
  the acid is gone). Puzzle 4's water at 1.75 s: H+ held 7e-12 mol, turned 1.4e-7 mol beside 5.6e-6 mol of the counter-ion
  (2.6 %): in ions, so `H+(aq) + OH-(aq) -> H2O(l)`. Its OH- is held, 5.1e-6 mol beside 8.0e-6 of calcium (the chalk's own
  lime water): the pairing of one ion does not make a sign's formula where the other is not held. A turn of 2 % was first
  taken as held: it brought the `Ca(OH)2` back at 2 s and 6 s, the failing case that fixed the tenth. Else the sign is in
  ions, the same discipline as 1541's rule 3 for H+ or OH- made. Chalk in hydrochloric acid still reads `CaCO3(s) + 2 HCl(aq)`
  while there is acid; weak acetic acid (H+ a thousandth of its acetate) is in ions, which was taken to retire the `HCH3COO` spelling (it did not: Stage 1633, `docs/TDD_1633_ACID_SPELLING.md`) 1541
  left out. The cut above is not made for the calculator's whole run (`tell_all`): its intermediates summed over a run are not
  a bench's moment, and `test_predict.cpp`'s CP1 (the calculator's net processes are the bench's, 10 % allowed) held the
  bench's sign at 86 % of the prediction's 100 % when it was cut.
- **A sign judged too small is told again only after it has grown by 2** (`TOLD_GROWTH`): `Lab::Impl::sign_untold`, by the
  vessel's first cell and the reactions the sign joins, keeps what it turned (mol/s) when it was too small; until it has
  turned twice that it stays untold; told, it is forgotten. Not chosen: the vessel's largest over the run or a decaying
  peak (a lab minute): it hid the tail of chalk in acid (its carbon dioxide leaving, the bicarbonate settling, under a
  fiftieth of the chalk's peak), which 1531's screen case holds told (`chalk in acid for two lab seconds`: the badge handed
  on across the split; it failed with that rule, 97 frames of 100 and a badge gone at once); and a window of seconds is a
  time, not a rule.
- **RS3 gains one clause** (`lab::check_RS3`): no coefficient that is not a whole number.

## After

| case | before | after |
|---|---|---|
| puzzle 4, acid on chalk, 0.5 s | `0.644 HCO3-(aq) + 5.68 CaCO3(s) + 12 H+(aq) -> 6.32 CO2(g) + 5.68 Ca2+(aq) + 6.32 H2O(l)` | `CaCO3(s) + 2 HCl(aq) -> CO2(g) + CaCl2(aq) + H2O(l)` [`CaCO3(s) + 2 H+(aq) -> CO2(g) + Ca2+(aq) + H2O(l)`] and `Ca(HCO3)2(aq) + 2 HCl(aq) -> 2 CO2(g) + 2 H2O(l) + CaCl2(aq)` [`HCO3-(aq) + H+(aq) -> CO2(g) + H2O(l)`] |
| puzzles 4, 34 opening | `2 H2CO3(aq) + Ca(OH)2(aq) -> 2 H2O(l) + Ca(HCO3)2(aq)` | `H+(aq) + OH-(aq) -> H2O(l)` |
| `both_alone` | `2.9 Na+(aq) + 1 Cl-(aq) + 1.9 KCl(s) -> 1.9 K+(aq) + 2.9 NaCl(s)` | whole signs |
| puzzle 41's bath, 3 to 6 s | freezing/melting and `H2O(g) -> H2O(l)` | the freezing, then the melting, alone |

The sweep along every solution: 65 solutions, 1442 steps (3 refused: a step a capped wait left impossible), 16273 readings:
RS1, RS3 and the whole-coefficient clause hold in all. Ten cases of it (each about 25 s native): the first step of a
solution is read at 0.5, 2, 6, 10 and 20 s, each later step at one of 0.5, 2, 6, 10 s in turn, a wait played to 10 s at most
(the test's budget; reading every step at all five times took 205 s).

## Tests

`test_sign_truth.cpp`:

| What | Test |
|---|---|
| puzzle 4's pour: chalk's sign whole and apart from the bicarbonate's, no decimal | 1 |
| puzzles 4 and 34 take up no Ca(OH)2, H2CO3 or HHCO3 | 2 |
| RS3 fires on `0.358 HCO3-` | 3 |
| the ice bath at each second 1 to 20: one sign, no steam, one reaction | 4 |
| every solution's steps read as above | 5 to 14 |

"Failing first" rests on: the puzzle 4 and Ca(OH)2 cases were run on main's `lab_signs.cpp` (the first printed
`0.644 HCO3-(aq) + ...`, the second the `2 H2CO3(aq) + Ca(OH)2(aq)` lines, all failing); the bath's steam was printed on main's code
(told at 3 to 6 s) before the rule; RS3's clause did not exist on main.

`test_secret_log.cpp`: the log at each second 1 to 20 (no hand, no tab, no button): the chalk's row and the bath's freezing, the
melting row from 15 s (when the melting is told), never the steam; 2 rows to 10 s. 1531's and 1541's cases, the screen case of RS2
(`chalk in acid for two lab seconds`), `test_predict.cpp`, `test_reaction_log.cpp` are as they were.

## Left out

- Playtest's 3 s and 13 s readings by the slider's pour were not reproduced (see above); the same fault, at 0.5 s, is.
- `Ca(HCO3)2(aq) + 2 HCl(aq)` for the bicarbonate's process pairs a spectator calcium with the water's own bicarbonate: true,
  written by the 1531 rule for what is consumed; only H+ and OH- are held to the vessel here.
- A group no cut helps is told as its single reactions; the sweep found that for the carbonate chain beside the water's ions.

## Records

No save, digest or export holds a sign. Goldens moved: none found by reading; the gate decides.
