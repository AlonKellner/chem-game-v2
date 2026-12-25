# Stage 1401: a layer about to go

Found by Year1 (2026-12-25): 500 g of water with 0.1 mol of mercury, poured onto 0.1 mol of dodecane over 500 g of water, stops the lab at the pour's second step: "T1: transform 30 settles a cell to less entropy, by 2.33e-08 J/K".

## 1. Why

The liquids of a cell are split into layers by a flash (Stage 99, GAME_SPEC §10): the layers' shares are Newton's steps down Michelsen's Q, a layer at no share kept there while Q would rise with it. At 309841 to 309843 quanta of
mercury (3.1e-7 mol, all that this water and dodecane dissolve of it) the mercury's layer stands at no share, its own slope says it would grow by a hair, and the step of the three layers together takes it down. The step was cut
to nothing by it, and a step of nothing was read as the end. The other two layers were left short of their least: dodecane's ln a -0.00029 where its neighbours have -0.00060, the cell's entropy 2.6e-4 J/K under theirs. A settle
from a mixture beside it into this one goes down.

## 2. The mend

`excess_nrtl.cpp`, `flash`: a layer at no share that the step of all takes under nought is held for that step, and the rest is solved again. One rule for any number of liquids; where no layer is at that edge the steps are as they
were, to the bit. No tolerance is changed.

## 3. Tests

- `test_layer_about_to_go.cpp`: the entropy a quantum of mercury at a time from 309700 to 310000. The most between neighbours was 2.6e-4 J/K and is 3.6e-10; the limit, 1e-8, was written before the run.
- `test_mercury_onto_dodecane.cpp`: Year1's bench, poured and left for 30 s with every check on.
