# Stage 1476: a dissolved gas is held as closely as its ions count

Chem, 2026-12-25. Owed by Stage 1364: `qualitative` at 100x took 92 steps where its record is 84, 14 of them in one frame where it is 12 (the inbox, question 1444, A).

## 1. Why

A gas's dissolved form may change by 1 % of itself a step, any other solute by 2 % (Stage 256): what a mouth's exchange brings in is read at the step's start's difference, and a long step lags it. It was calibrated on the
conductivity of water in the room's carbon dioxide, where the gas's ions are all the ions there are. In an acid it makes next to none, and no reading follows it, yet it was held as closely. Since 1364 an open bottle of
hydrochloric acid gives off its gas, and its carbon dioxide, held at 1 %, set all 14 steps of `qualitative`'s dearest frame.

## 2. The rule

`Simulation::guide_after`, `dissolved_limit`. A dissolved gas X is held at

  1 % x ([H+] + [OH-]) / made, never below 1 % nor above 2 % (any solute's),

`made` the ions its fast equilibria have made of it: of each, its scarcest ion; of them all, the most. No new number: the 1 % is Stage 256's, on what it was measured for. In water carbon dioxide's ions are all but all, and
nothing changes; in 0.1 mol/kg acid they are a millionth. Where a rated reaction that could run there reads X, or a fast one that makes no ion, X keeps its 1 % (Stage 890's needs, asked of those alone).

The water's own two and not all the ions: beside much salt a gas's ions are little of a conductivity and all of a pH.

## 3. Test

`test_dissolved_oxygen.cpp`, "a dissolved gas is held as closely as the ions it makes count": carbon dioxide going into water and into 0.1 mol/kg hydrochloric acid, the step's share against the rule reckoned from the cell's own amounts, to 1e-6.
Three setups of the test were wrong before it held (a dry gas, whose water's evaporation set the step; ions made from nothing in the step; an expected 1 % where the rule says 1.00001 %); the rule and the limit stayed as first written.

## 4. What it saves (this Mac, on 890's 693389d28 with 1364's larger memory in both)

| experiment, at 100x | dearest frame, before | with it | steps, before | with it |
|---|---|---|---|---|
| qualitative | 0.174 G | 0.153 G | 92 / 14 | 84 / 12 |
| antacid | 0.592 G | 0.480 G | 910 / 94 | 868 / 68 |
| sulfate | 1.259 G | 1.260 G | 5387 / 186 | 5387 / 186 |
| lechatelier | 0.737 G | 0.738 G | 160 / 44 | 160 / 44 |
| rates | 0.423 G | 0.424 G | 848 / 50 | 848 / 50 |
