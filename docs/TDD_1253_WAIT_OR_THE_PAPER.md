# Stage 1253: puzzles 6, 8 and 10, wait or stop it on the paper

Puzzle content: `docs/roadmap/PUZZLE_WALKTHROUGHS.md`, iteration 3, the section "Wait, or stop it on the paper". The
inbox's answer to q1199. Stacked on Stage 1250 (the catalogue it adds to).

## What it does

- `data/puzzles/wait_pour.json`, puzzle 6 (R): 3 g of salt and 1 g of chalk in one pile, 40 mL of water, an empty cup,
  no paper. The goal: all the chalk kept, with no salt left in it (at most 2 mmol of the salt's 51 in what stays).
- `data/puzzles/swap.json`, puzzle 8 (T): 3 g of salt lying in strong acid (40 g of water, 0.48 mol), 1 g of chalk lying
  in water, two funnels with paper, each over its flask. Goals: the chalk dissolved in flask A (the acid's), the salt in
  flask B (the water's).
- `data/puzzles/wrong_kept.json`, puzzle 10 (R): two jars of 3 g of salt and 0.2 g of iodine, water, oil, a funnel over
  a flask. The goal: 2.9 g of salt on the paper with no iodine and no water.
- The section in `data/puzzles.json`, after "What water takes", with the walkthroughs' summary; its own entry in
  `data/sources.json`. The benches stand on R11's 56 by 30 grid, the funnels a row higher than R11's (a 100 mL funnel
  is 3 by 7 squares now, and met its flask's corner).

**Left out:**
- Puzzle 7, "The cloud that never settles": the bench's clay starts lying on the bottom (suspended 0), so a hand pour
  after a wait carries none of it, and the riddle is lost. Chem (Stage 1166's owner) measured a held pour carrying 91 %
  of it ten minutes after stirring. The puzzle needs a bench that starts cloudy, next stage. A typed "ml" pour decants
  and carries no solid of any kind, by design; Chem raises that with the inbox as its own stage.
- Puzzle 9: Chem's wet sand (Stage 1167).

## Tests

`native/tests/game/test_puzzles.cpp`, each as R11 ran it:
- 6: stirred, two minutes waited, a two-second pour by hand: no chalk over, 0.12 mL left, met. Poured at once, 0.99 g
  of chalk goes over (the walkthrough: 0.98 g).
- 8: both filtered, the salt into the water's flask and the chalk into the acid's: both gone. Stirred in their own
  liquids ten minutes, neither goes.
- 10: in oil the iodine dissolves and the salt is filtered off clean: met. In water, 0 g of salt and 0.18 g of iodine on
  the paper.
- Stage 1174's catalogue test took the sections by value twice (two copies' begin and end): one copy now.

## Records

No record moves.
