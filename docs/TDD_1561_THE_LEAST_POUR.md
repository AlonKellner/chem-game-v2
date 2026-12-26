# Stage 1561: the least a hand's pour gives is one drop of that liquid off that lip

The user (2026-12-26, via the Inbox): "POURS (47 and in general): a hand pour is controlled only to the resolution of what it
is poured from or measured by, with a lower bound: nothing smaller than one pourable drop can be poured, and the drop's
size depends on the liquid (its surface tension and density at the lip, as Tate's law gives it)." The Inbox: go after 1412;
no exception for a puzzle: a puzzle that needs finer pours gets a dropper or pipette on its bench; turn it on, run the
records, list what moves. Puzzle: 47's premise ("the smallest pour is about 1 mL") then holds by physics.

## What changes

- **`cmd_pour`** (`lab_commands.cpp`): after an `"ml"`/`"about"` request is read, one under `lip_drop_m3(source)` becomes that
  drop (or all the source holds, if less) and `note(Warning, source, "the least a pour gives is one drop: 0.078 mL of this")`
  says so; `note` folds a repeat (14 pours are one line, "(14 times)"). Not refused: the user's rule is to warn, not
  refuse (Chem's objection to the first design, which refused). Over a drop it is poured as asked: **a floor, not whole
  drops** (0.1 mL of water is 0.1 mL though 1.3 drops). `"all"` and a held pour's `"rate"` are no request under a drop.
- **No new law, no new data**: the drop is Stage 174's (`drops::drop_cm3`, Tate with Harkins and Brown's correction as Lando
  and Oakley fitted it, from the liquid's own tension and density at its own temperature, GAME_SPEC §11 Drops), at a
  pouring lip's rim. Nothing in `data/` moves (no sources row, no gate test of its own: `test_drops.cpp` holds the law at its
  source's conditions).
- **Named, since the rule leans on it**: a pouring lip's rim is chosen (the liquid's capillary length), not measured: the spec
  says no source was read for a drop leaving a beaker's lip. A measurement would be a data row for Chem's review.
- **The drop at a bottle's lip** (the ammine bench's bottles, for Puzzle): water 20 C **0.078 mL** (the warning's own number;
  60 C 0.070 mL); ethanol 20 C 0.019 mL (60 C 0.015 mL): at a lip the rim is the liquid's own length, so a drop goes as
  (tension / density)^1.5, and ethanol against water is ((22.3 / 0.789) / (72.8 / 0.998))^1.5 = 0.24 by hand: 0.019 beside
  0.078 (Chem's check). A tip's own (a burette 0.05 mL, a pipette's) is `drops::drop_cm3` at its bore.
- **Where a spirit's drop goes** (Chem's catch): the first draft's test weighed the liquid in the FLASK and read 0.0055 mL for
  ethanol, 3.5 times under the law. The drop is right (0.019 mL, 0.0150 g left the bottle); of that 0.0043 g stays liquid in
  the flask and 0.0107 g (some 70 %) is ethanol vapour there (its vapour pressure, 5.9 kPa, in a 100 mL flask at 20 C), the
  whole conserved. A small spirit's pour is mostly gas by the time it is read: the tests hold the bottle's loss to the law,
  not the flask's liquid.
- **Not here**: the hand's own step (a vessel's `graduation_ml` for a pour bar) is the screen's, a second stage with Screen;
  puzzle 48's premise under the rule (thin the soda so a drop is a fifth of its 7 to 13 umol window) is its own stage.

## Tests

`test_pour_drop.cpp` (Chem's two, and more): a request under a drop gives one drop of water, the same for 0.001, 0.02 and
0.05 mL, near 0.078 mL (5 %); the least pour equals the drop the warning names (`lip_drop_m3`, within 5 %) for water and ethanol at
20 and 60 C (60 C is under ethanol's boiling point, 78.4 C), ethanol's against water's 0.24 by hand (10 %); 0.1 mL and 2 mL are poured as asked, and one drop's worth plus a hair is the drop;
14 pours of 0.05 mL are one warning and the water in the two glasses is conserved (1e-4); a vessel holding less than a
drop gives what it has under a small request, the totals the same; `"all"` of a bottle is told no warning. The tests were
written before the code, but the first run raced the edit, so the red run was not seen separately: the two floors are
what the edit put in (a 0.01 mL request poured 0.01 mL before, never a drop).
PZ1 (`test_puzzle_solutions`, 2 cases) passes with the floor on, with 45's and 48's 0.05 mL steps each now a drop.

## Records

Scripted pours under 0.08 mL, searched in `data/` (tutorials, benches, sessions), `bench/` and `native/tests/` (the tests): the
only ones are 45's four "from dropper" and 48's fourteen from `cup_1`, **all in `native/tests/data/puzzle_solutions.json`**
(PZ1); no digest record, tutorial, session or test pours under a drop. So no record is expected to move; the branch's
gate's golden comparison is the check. 48's amounts are 14 drops of 0.078 mL now (1.1 mL against 0.7 mL of soda drawn),
which PZ1 still solves: whether its narrow window holds a person is Puzzle's, the follow-up stage.

## Open rows (Puzzle's, for the ask)

- **48's premise**: its 14 steps now give 1.1 mL for the 0.7 mL asked (14 drops of 0.078 mL) and still solve (PZ1), so "a
  little at a time" is only as good as its 7 to 13 umol window: a follow-up stage thins the soda so one drop is about a
  fifth of the window (the numbers go to Puzzle for the walkthrough lines).
- **45's "dropper"** is a beaker item, so its 0.05 mL pours are lip drops (0.078 mL); a real pipette item (glassware.json
  has a pipette kind, its tip's drop smaller) is the better lesson: a follow-up, data.
- **47's hint**: "the least a pour gives is one drop" (Puzzle's, 47 is not built yet).
- **The hand's step**: a pour bar stepping by a vessel's `graduation_ml` (a cup with none: the drop alone) is the screen's, a
  second stage with Screen.
