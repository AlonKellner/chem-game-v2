# TDD 1922: the audit of Stage 1393, measured

The audit of 2026-12-27 named five majors in Stage 1393 (a species' own slope in the cell's equilibrium solve). Three are
about the solver's rounds and were looked for here in made-up cells, with a counter put into
`native/core/src/equilibrium.cpp` for the scan and taken out again. No code is changed by this document.

The scans: 60,000 cells of water, ethanol and cyclohexane with their vapours and nitrogen, 285 to 355 K (run twice: all
sealed, then three in four open); 40,000 open cells of one salt of six in water, 1 to 26 mol/kg, 285 to 370 K.

| finding | what was measured | reading |
|---|---|---|
| a species shared by strata keeps the slope it last read | met in 4 cells of 60,000, then in 3; the slope kept at most 1.031; with it put back to 1, the same answer to 2 quanta in each | in the code, harmless in these cells. Two lines, for the next change of the solver |
| a held cell's rest is judged on the damped step | 559 cells solved at the range's edge: solved again from their answer, none moved by more than 2.5e-5 of its water (free cells: 7.8e-6) | no false rest seen. A second solve that gave no answer was not counted |
| the slope has no upper bound | 10,833 cells of 40,000 came to no rest in 64 rounds; 911 of them read a slope over 100. With the slope capped at 100, 10, 3 and 1, 1, 31, 97 and 129 of them are solved | the bound is not why they do not rest: no cap is proposed |

The cells that come to no rest are mostly strong: 7,528 over 12 mol/kg, 2,992 from 6 to 12, 313 under 6; copper sulfate
4,028, magnesium sulfate 3,675, copper chloride 1,953. They are left to the step's own settling, as before Stage 1393's
slope. `settle_by_slopes` (Stage 1589, for T-CORE-6) solves 1,283 of the 10,833. Whether the lessons meet such cells was
not counted.

## The freeze of `layers_boil_line.2` on Linux

Counted in the store of CI's results (`ci_failures`), by run, up to 2027-01-02 07:45Z:

- Since Stage 1393 landed (2026-12-26 12:33Z): listed as run in 751 runs, 11 of them under ASan. One failed, and in that one 2,927 of
  3,241 entries failed with it (05fb5def6, a broken branch). The freeze has not been seen again.
- Before: 185 runs, two failures. One is the freeze (a4d2d8841, run 51843597335). The other, eight hours earlier, was not known to 1393: on
  Stage 1280's branch (061ef2755, run 51787922486), which has none of 1393's change, the same test alone stopped with a segmentation fault, twice,
  before its second assertion: while the save was being opened.

So the slope is not the only thing that made this test fail on Linux that day. A test that crashes on one branch and freezes on another, and
passes once it prints more, looks like a fault of memory; that is a reading and not a proof, and no cause was found. Stage 1393's guess (an
unfloored slope) is neither shown nor refuted.

Not looked at: ammine's conductivity, 931.43 to 931.11 uS/cm in Stage 1393. It stays open.
