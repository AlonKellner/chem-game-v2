# TDD 572: iodine extracted

T-SEP-13, part 3 (`docs/roadmap/SEPARATION.md`; T10 of `docs/CURRICULUM.md`; R-SEP-3, R-SEP-6). On Stage 569's funnel. The user's
choices (2026-12-17):

- **Iodine shared:** iodine dissolves in the oil as well as in the water, each by measured solubilities, so it divides between
  them at the measured ratio and the oil turns violet. The triiodide's experiment (iodide holding iodine in the water) and a law
  for any solute in any oil are not this stage.
- **Titrate it:** the year 1 experiment takes the iodine out of iodine water with cyclohexane once, and again in two halves, and
  titrates what each left in the water with thiosulfate, a little cyclohexane in the flask its end point (its violet goes).

## Phases

| Phase | What | Status |
|---|---|---|
| 572.1 | Sources: iodine's fusion, its solubilities in water and in cyclohexane, its share between them, its colour in the oil | |
| 572.2 | Spec: a solid melts into a mixture of liquids; a dissolved species crosses a boundary into its own liquid | |
| 572.3 | Kernel: liquid iodine, its pair with cyclohexane and water, `I2(aq) -> I2(l)`; the crossing | |
| 572.4 | The colour: iodine in an oil | |
| 572.5 | The experiment, strict, by hand, free, by keys | |
| 572.6 | Records, docs, the user's look | |

## 1. Iodine as a liquid

No reaction dissolved solid iodine in anything: `iodine_aq` came only from reactions (persulfate, and thiosulfate's reverse). The
general way in is the one ice and cyclohexane already take: a solid melts into a mixture of liquids as far as its liquid's activity
there lets it. A new species, `iodine_l` (I2, a liquid), has the table's `iodine` as its solid (one formula, no structure of
either: `same_substance`), so its freezing, and so its dissolving, is generated (`add_phase_changes`), with the vapour's.

- **Its thermodynamics** put the melt where it is: JANAF (Chase 1998, NIST WebBook) melts iodine at 386.75 K with 15.52 kJ/mol and
  gives the liquid 80.67 J/mol K. Taken with the table's solid (hf 0, s0 116.142, cp 54.436), the liquid at 25 C is hf 13.1957
  kJ/mol, s0 149.4457 J/mol K, so its ideal solubility (the solid's activity over the liquid's) is x = 0.2678 at 25 C, 0.347 at
  40 C, 0.477 at 60 C.
- **In cyclohexane,** 2.72 g in 100 g of solution at 25 C (CRC 69th, B-96, and chemister.ru's 2.79 g per 100 g of solvent: x =
  0.00918) needs gamma 29.17 there. Hildebrand's regular solutions, iodine's own theory, give 32 from the two solubility
  parameters; the pair's NRTL is fitted to the regular solution's shape (V 64.1 and 108.75 cm3/mol) with the measured point held:
  tau 3.9040 (iodine to cyclohexane) and 2.2496, alpha 0.3; gamma 31.8 dilute, 29.17 at saturation. The pair's tau does not
  change with temperature (every pair's, Stage 108): a warmer oil dissolves more by the ideal part alone (§20).
- **In water** iodine is `iodine_aq`. Its table's numbers (NBS: hf 22.6, s0 137.2) already make 1.382e-3 mol/kg its solubility
  against the solid at 25 C; three sources give 1.34e-3 (3 %). The new reaction `I2(aq) -> I2(l)`, an equilibrium, links the two:
  a_l = 193.7 m at 25 C. The liquid's own pair with water is kept so far from mixing that iodine in water stays the aqueous species:
  the liquid's own form there a hundred-millionth of it (gamma 1.1e12, a design), not a second iodine beside the first.
- **Its share** between the two liquids follows: 60 (mol/L over mol/L) at 1 mmol/kg and 25 C, the solubilities' own ratio at saturation. The
  measurements: 66 (McDowell, J. Chem. Educ. 77, 1213, 2000, as Yue et al. 2021 quote it); 77 to 80 against 1 M sulfate solutions
  (Van de Steeg 1968), which salt iodine out of the water. The gate holds the model to 66 within a fifth.

## 2. Across a boundary

While shaken, the two liquids are one cell (Stage 560), and the cell's own solve shares iodine between them at once. Once they part,
nothing dissolved crossed a boundary (Stage 99's Open: "its partition between two liquids: iodine's extraction"). A liquid crosses
by its activity (`liquids_cross`); a dissolved species now crosses to its own liquid on the other side by the same law: where an
equilibrium of one aqueous species to one liquid one (`I2(aq) -> I2(l)`) holds, each layer's activity of the liquid is the
liquid's own among its liquids or, where its water holds it, K times the aqueous one's, and what crosses is the aqueous species
from a layer whose water holds it, or the liquid to one whose water takes it. Its scale is each side's concentration per activity:
the water's rho_w / K, the oil's C / gamma; the smaller sets the flow, so a still funnel shares its iodine in hours, as one left
unshaken does: a beaker of iodine water under 10 mL of cyclohexane gives the oil 2 % of its iodine in an hour (shaken, 60 to 1
at once).

## 3. Two older things it met

- **A vapour over its liquid's pressure condenses** as that liquid: every liquid's change to its gas is an equilibrium (Stage 532),
  and iodine now has a liquid. Iodine's vapour at twelve times the crystals' pressure, with no crystal to grow on, stayed (Stage
  382's test); now it falls to the liquid's pressure (3.4 times the crystals' at 25 C) as a mist of liquid iodine held under its
  melting point, which freezes in its time. A liquid's droplets need no nucleus in the game, a crystal does (§20).
- **A solve that makes a cell's first dissolving liquid** (dew from the air into an oil) planned what could be there from what was:
  nothing could dissolve in that water in the same solve, and the cell stood off its balance at the step's end (P1: iodine in an oil
  with no iodine in its trace of water). Such a solve is solved again, what the new liquid dissolves awake. The crystals' test
  failed without it.

## 4. The experiment

## Open

- **Molten iodine as a liquid of its own:** its rows for convection and conduction are not known to the game (`solvent`: none);
  a pool of melted iodine conducts and stirs as none. Nothing in play melts iodine yet.
