# TDD 1167: a wet solid keeps its liquid when poured off

T-PUZ-6 (the puzzles' track): puzzle 9, sand rinsed of its salt. The inbox's choice on the user's behalf (question 1091,
2026-12-24): A, one capillary law for every bed, pouring off first; the filter paper and the crucible's fixed half in a
second stage, asked again before it changes the experiments that filter.

## 1. The law

What lies on a vessel's floor keeps the liquid of its pores when the rest runs off (`flocs::drained_share`): full to
`0.275 σ cos θ / (ρ g √K)`, and over that a film `(K ρ g / σ cos θ)^−0.264 / 86.3` of the pores, joined by the bed's height
(Brownell and Katz, in Gala and Chiang's review). `K` is Kozeny and Carman's of the lab's heap (half solid), at its
grains' size by surface.

`Lab::Impl::bed_keeps_m3` asks it of a vessel; a script's pour and a hand's both leave that much. A lump has no pores,
what is held up none, a frozen block its own rule, and a liquid that wets nothing leaves nothing.

## 2. Held to

Nothing was fitted. Six sands' film (Haugen and others) and two sands' height (Hernandez-Perez and others):
`docs/DATA_SOURCES.md` "A wet solid (Stage 1167)", with where they disagree.

## 3. Tests

- `measured: a drained bed keeps the film ... (Stage 1167)` (`test_flocs.cpp`).
- `wet solid: fine sand poured off keeps its pores full ... (Stage 1167)`, `wet solid: sand is rinsed of its salt by many
  small waters ... (Stage 1167)` (`test_wet_solid.cpp`).

The first test expected 3 mm gravel to drop most of its water, by guess. The law keeps 6.3 of 7.5 mL, for that bed is 1.2 cm deep and water stands
1.3 cm between such grains; the test now asks 10 mm pebbles, and the law is as it was. A vessel tipped steeply stands its bed higher than that, which
the law does not read (GAME_SPEC §20 `wet_bed_keeps`).

**Found by the records' first check (2026-12-24)**: with the bed keeping its liquid, a solid still tipped bone dry left that liquid behind in an empty beaker (`alum`:
3.75 mL). A solid tipped now takes its share of what its bed keeps (`wet_with`), except off a filter's paper or frit, whose cakes are the second stage's.

**Found by the commit gate (2026-12-24, told by Watch)**: the demo stopped for good at "Pour off the liquor", which waited for an empty flask: 4.1 mL stays
in the crystals. The lab's goal asks them 99.9 % pure, so pouring alone cannot do it. The inbox, on the user's behalf (question 1103): A, the demo filters
them, the goal as it was. A filter funnel (the last of the lab's supplies) stands on the waste beaker, takes the liquor and the crystals, drains, and gives
the crystals back; the paper still drains its cake dry, so the demo's end changes again with the second stage. The search of every lesson's checks found no
other that waits for an emptied vessel over a solid. Played through (strict, a person's pace, free): the crystals are 65 % of
what the flask holds once the liquor is poured off, and all of it, 9.441 g, once filtered; `copper_cycle`, `separate`, `quota` and `yield` pass too. The same gate found a pour with no bed leaving 7.7e-9 mL: the bed's limit now bounds only a pour that
has a bed.

**Found by the second full records check**: `ammine`'s step 14 took a minute longer. Its crystals dissolve while the beaker is tipped, so their bed keeps a
trace less at each step and the pour never ended before its limit (a minute past its time). A pour over a bed is now done at the last drop
(`lip_drop_m3`: its own liquid's, off a wet lip). `heating_curve`'s empty ice jar warms sooner (5.57 °C for 4.21): the last 0.2 mg of its melt goes out with
the ice.

## 4. Records

Against main at `0ecdef63be`: 68 of 112,156 readings beyond their resolution, in five experiments that pour a liquid off a solid; 15 more of a vessel that was dry
and now keeps a drop, or the other way. What a player notices: a beaker poured onto a filter keeps a little liquid with its solid, until the solid is tipped after it.

| experiment | the most moved | from | to |
|---|---|---|---|
| copper_cycle | the emptied beaker beside the dish, steps 15 and 16 | 44.4 °C | 55.0 °C; 0.054 g stays in it at step 10 |
| alum | water melted in the bath, step 19 | 437.42 g | 437.81 g; its last two warnings 11 s later |
| separate | water in the funnel, step 5 | 37.75 g | 37.55 g |
| heating_curve | the jar the cubes came from, step 4 | 4.21 °C | 5.57 °C; its last 0.2 mg of melt goes with the ice |
| gravimetric | water in the crucible, step 12 | 20.69 g | 20.62 g; 0.070 g stays in the beaker |

(Stage 1475, 2026-12-25: copper_cycle's 55.0 °C did not land; main's record reads the emptied beaker at 42.30 °C at steps 15 and 16, `bench/verify/copper_cycle.readings.jsonl`.)

(Added by Stage 1364) `copper_cycle` also loses its fourth warning, "funnel's glass is strained: 59 %". It was a false one: the funnel's glass stood at 23, 52 and 54 °C with its contents at 60.5 °C, a strain of 4 %, and read 59 %
only 0.02 s after it was tipped empty with 3 mg left in it.

`ammine` moves by 0.8 of a resolution at most, `sulfate` by 0.04; `iodine_clock`, `quota` and `yield` not at all.

**copper_cycle's warmer beaker** is an older rule's doing (Stages 111 and 548): a vessel that holds a liquid trades its air by diffusion alone, and by buoyancy only once its liquid is
under a millionth of its vapour. Before, the pour took the beaker's last trace, salts and all, so it flushed with the room's air. Now a real drop stays and leaves with the
copper but for 0.03 mg, whose acid and salts keep 0.6 µg of it wet: the beaker stays on the slow rule and cools at about half the pace. The water is right; the rule's edge is
what a vessel damp with a salt never crosses. It ends with the evaporation rated at its surface: Stage 1219, Chem's (Wall's 1192 does not reach it). The dish that is weighed is as it was (20.5 °C, the same mass).

**The recorded session `demo`** (`data/sessions/demo.json`, not the lesson) pours its crystals off and submits them with no filter: it handed in 100.000 % crystals and now hands in 64.9 %, wet with 4.18 g
of water and its copper sulfate and acid. Its commands are left as they are: that is what those moves give.

**demo**: 42 commands for 38, its last seven new, so its record is another play's and is not compared reading for reading; up to step 35 it is as it was.

## The speed it costs, and what is owed (the inbox, question 1126, 2026-12-24)

- **demo**: its work over the lesson at the 100x step is 13.25 G instructions where the record was 10.19 G, 1.30 of it: the lesson is four steps longer, for the filter. Accepted; the record raised.
- **separate**: the sample after "Pour it through" is 0.90 G at the 100x step where the record is 0.40 G (0.95 against 0.59 at 10x), and the lesson 2.89 G against 2.09 G. Timed side by side with main, the game
  holds 35x there where it held 119x, short of the 100x it met. The powder keeps 0.15 mL, and the last 0.08 mg of crystals dissolves in it over 89 short steps, 2 % of itself each. **A debt, not accepted**: its
  ceiling stays, the cost beside it, and Stage 1205 owes the mend (a crystal too small to read is measured by its cell).
  (**demo**'s steps go with its work: 6014 to 6436 in all, 2966 to 3264 at the 100x step, in 76 samples where there were 72.)
  **As it stands (2026-12-25)**: 6433 in all, within the margin over main's 6011, and 3261 at the 100x step, 2 over the margin on 2963; the same count on this Mac and on GitHub's x86 runner.
  The ceiling stays at 2963 and 3261 is owed beside it, with no margin (Stage 1344's form; the inbox, q1389), to Speed's steps work.
  Its steps are the same debt: 878 in all and 145 at the most (787 and 88), 548 and 141 at the 100x step (451 and 72). A step's record has no `owed` beside it, so these were raised, with `steps_why`; 1205 puts them back.
  **Paid (2026-12-25)**: with Stage 1205 in, separate reads 3.90 G where the record is 4.23, and 1.90 G at the 100x step where it is 2.09; its steps are 751 in all and 88 at the
  most, 377 and 67 at the 100x step. Its `owed` is out and its step ceilings are main's again (787, 88, 451 and 72). Nothing of separate is owed.
- **Tests changed with it.** Two bounds made after their numbers were seen were refused by the inbox (request 1153) and written again before a run:
  - the recorded session `demo` was held to 0 g of water in its poured-off crystals; now to what the gaps of its bed keep by the law, worked out in the test from its crystals, within 5 %: 4.188 mL kept, 4.189 by the law;
  - the bench's vessels are held to a tenth over their mark; one with no mark, on a bench or not, to its name less the most `marks_error` of `data/glassware.json` (a tenth). Of the two benches' vessels only the new funnel has no mark.

## Beside Stage 693: a pour of "all" off a bed (2026-12-24)

Stage 693 gives a pour of "all" its last step whole, so that nothing is left; this stage leaves what a bed's pores keep.
The two are one loop in `cmd_pour`: "all" is all that can run, the liquid less `bed_keeps_m3`, and its last step is whole.
693's first test poured 40 g of water off 30 g of blue crystals and wanted no liquid left. With both, 28.80 g of crystals
are left, 12.60 mL of them, and 13.0 g of their liquor, the 12.6 mL of their pores. The test now wants what is left within
one drop (0.05 mL) of the pores' volume, worked out in the test from the crystals left (the user's choice, question 1249;
the drop was chosen after the reading was seen, for the last drop a hand is done at). The fault 693 mended left 0.58 g too
much, and would fail it. Its second test, with no bed, still wants exactly none, and passes.
Stage 773 (Pack) builds on `bed_keeps_m3`: filter papers, strata's own packing, and the view's figure.
On the runners: 12.634 mL left, 12.598 mL of pores.

**The records on the main that has 693 and 1205 (2026-12-25)**: 74 of 112,454 readings are past their resolution, none of them a report's (the most any of those moves is
0.011 of its resolution); 54 traces are gone. copper_cycle 26 (the emptied beaker beside the dish, 44.3 to 54.9 °C as measured then; it did not land so: main's record reads 42.30 °C at steps 15 and 16, Stage 1475's correction), ammine 30 (its ice bath, 1.3 of its resolution, 0.01 g of
170), heating_curve 8 (the jar the cubes came from, 4.21 to 5.57 °C), gravimetric 4 (59.17 to 59.10 g of water), separate 4 (37.75 to 37.55 g), alum 2 (18.14 to 18.10 g). demo has
four steps more and is not compared. ammine's nine resolutions of the day before went with Stage 1205.
