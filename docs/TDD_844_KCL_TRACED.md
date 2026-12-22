# Stage 844: the KCl-into-water validation case traced to its stand-in, not mended

Docs only: no behaviour of the lab, no record, run or frozen entry moves. (The inbox, 2026-12-22, after Pack's trace:
"(a) and (b) as one small docs stage".)

## What

Pack traced validation case potassium-chloride-into-water-0.111-molal (E +5.31): the engine's heat of dissolving is right
(17.48 kJ/mol, E about −0.2); the run's open 1000 mL stand-in beaker, read with the paper's own 1732 J/K, takes part with
about 1490 J/K (64 % of its glass dry) and is not drift-corrected. The fix (the run calibrating its own energy equivalent,
a blank for drift) changes the setup and the bench, which EVALUATION.md §4 bars after a reading (Stage 831 widened it for
a reading's working alone). The inbox first went on provisionally, then withdrew: a widening is the user's word alone.

- (a) `docs/evaluation/VALIDATION.md`: the case stays frozen, its E stands; its row names the stand-in, a note gives the
  trace; Stage 829's link of it to T-CORE-16 is dropped.
- (b) `docs/EVALUATION.md` §1, "Writing a case's run": a calorimeter calibrates its own energy equivalent in the run's
  bench and corrects its drift, as the papers did; an amount weighed in is taken from the bench (Stage 831's lesson).

## Phases

| # | Phase | State |
|---|-------|-------|
| 1 | VALIDATION.md and EVALUATION.md; `evaluate.py check`: 36 runs, 0 refused | done |
| 2 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 451) |
