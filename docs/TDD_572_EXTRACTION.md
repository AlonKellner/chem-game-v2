# TDD 572: iodine extracted

T-SEP-13, part 3 (`docs/roadmap/SEPARATION.md`; T10 of `docs/CURRICULUM.md`; R-SEP-3, R-SEP-6). On Stage 569's funnel. The user's
choices (2026-12-17):

- **Iodine shared:** iodine dissolves in the oil as well as in the water, each by measured solubilities, so it divides between
  them at the measured ratio and the oil turns violet. The triiodide's experiment (iodide holding iodine in the water) and a law
  for any solute in any oil are not this stage.
- **Titrate it:** the year 1 experiment takes the iodine out of iodine water with cyclohexane once, and again in two halves, and
  titrates what each left in the water with thiosulfate, a little cyclohexane in the flask its end point (its violet goes).
- **Starch indicator** (2026-12-18, after §4's finding): the titration's end point is starch's blue, the textbook's; the oil is
  in the extraction only.

## Phases

| Phase | What | Status |
|---|---|---|
| 572.1 | Sources: iodine's fusion, its solubilities in water and in cyclohexane, its share between them, its colour in the oil | done |
| 572.2 | Spec: a solid melts into a mixture of liquids; a dissolved species crosses a boundary into its own liquid | done |
| 572.3 | Kernel: liquid iodine, its pair with cyclohexane and water, `I2(aq) -> I2(l)`; the crossing | done |
| 572.4 | The colour: iodine in an oil | done |
| 572.5 | The experiment, strict, by hand, free, by keys; starch, its indicator | done |
| 572.6 | Records, docs, the user's look | done (signed off 2026-12-18) |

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

`extraction` (year 1): 100 mL of iodine water at 1.00 mmol/kg in each of three 250 mL separating funnels; one shaken with 10 mL of
cyclohexane, run off into beaker A; one with 5 mL, its water run into beaker B, poured into the third and shaken with 5 mL more,
run off into beaker B again. 25 mL of each beaker titrated with 0.00200 M thiosulfate. Two portions leave less than one: 1/(1 +
60 x 10/100) = 14 % against (1/(1 + 60 x 5/100))^2 = 6 %.

- **The oil as its own indicator did not work** (the user's first choice, and mine). A stirred flask of 25 mL of the water and 1 mL
  of cyclohexane is two layers, not a cloud: the stirrer's 10 mW (a real stir bar's at 600 rpm) is capped by the swirl a small
  volume holds (`swirl_most`), some 1e-3 W/kg, where breaking cyclohexane into drops in water wants some 0.1 (Hinze; Stage 560:
  "a gentle stirrer disperses nothing"). The oil's iodine then comes back only across the still boundary, tens of hours for its
  last 0.4 %; the end point never came. A real lab stoppers and shakes near the end; with no thiosulfate in excess a shake leaves
  two thirds of the oil's iodine in the oil, so some nine rounds a flask. The user chose starch (2026-12-18).
- **Starch** (`starch_aq`, a segment of amylose that holds one I2; `starch_iodine_aq`, its blue complex; the equilibrium
  `starch_takes_iodine`): Khan 1970's constants (the free iodine at half saturation, 1.4 to 20.4 C) and Takahashi and Ono 1972's
  calorimetric heat, -16,800 cal a mole: K 3.74e5 at 25 C, each of Khan's held within 13 %, the blue fading as it warms (4.5e3 at
  80 C). Its colour is Baldwin 1943's band scaled to his potato amylose's 43,000 L/mol cm at 628 nm. A 1 % potato starch solution
  (22 % amylose), 1 mL of it in each flask: 1.7e-6 mol of segments, enough to hold most of the iodine. The end point is the blue's
  last trace, under 2e-9 mol of the complex in the flask (an absorbance under 0.02 across the flask's width): a ten-thousandth of
  what the flask held, so the titration reads the iodine to a drop.
- **A slider's end** (found on the way): a play's `panel:slider@1` named one pixel past the pour slider's track, so its click did
  nothing and a pour of "all of it" from more than 50 mL poured the panel's opening 50 mL by hand (beaker B's 100 mL into the third
  funnel). The track's last pixel is now all of it, and `slider@1` names it (`test_ui.cpp`). The keys' last stop pressed the same
  pixel past it, so the keys never reached all of it either (extraction by keys stopped at the third funnel); it presses the last
  pixel now (`ui_a11y.cpp`, a second case in `test_ui.cpp`). The keys player then stopped at 81 % of the slider: with instruments on, the panel says the share in
  whole millilitres by the vessel's marks, so a press of one real millilitre can say the same, and the player took one such press
  for the slider's end; it now presses on until three in a row say nothing new (`verify.cpp`). Calorimetry's and specific heat's
  plays now pour their cylinders once, not 50 mL and then the rest; the hand's next pours take other rolls of the seed, so their
  records move (the records' table).

## 5. Records

Every experiment checked against its golden record (the runners): 83 records moved by digest alone,
every reading within its resolution (the most by 3e-5 of one: redox titration, the emulsion, the separating funnel, the iodine
clock, iodide's electrolysis; the starch's two species in the table), made again. Two moved beyond it by the slider's fix, and
the user approved them (2026-12-18):

| Record | Readings moved | Most | Readings |
|---|---|---|---|
| calorimeter | 172 | 198x | cylinder water 25.93 -> 24.02 g; cup water 80.59 -> 78.61 g; cup pH 11.94 -> 12.46; cup 43,846 -> 52,046 uS/cm |
| specific_heat | 839 | 70x | cylinder water 46.20 -> 45.50 g; warm water 103.65 -> 104.36 g; cup water 97.84 -> 97.14 g |

The sessions `demo` and `pressure` moved by digest alone, no reading. `extraction`'s record is new.

## 6. Found by the branch's gate

- Two simplifications said `"about": "data"`, which the format does not have (the trust page, the schema, the times and
  shares pages refused the file): both are the model's now.
- Liquid iodine's freezing and boiling are generated as every liquid's are (Stage 563's families): the family test counts 15
  changes, not 13.
- "titr" now finds eleven experiments (extraction titrates): the list's test holds ten rows of matches, not all of them.
- A plume's fog: iodine's vapour, having a liquid now, became a plume's vapour, and a warm flask's plume made a mist of
  liquid iodine as it cooled, its field's foot jumping from the tint's taper to the fog's full width (Stage 382's sweep of
  the mouth's temperature, a step's share 0.07 against 0.03). A liquid whose solid melts above both the mouth and the room
  is frozen all along the plume's mixing line, where what condenses is crystals, which the plume does not make: its vapour
  is no plume vapour (`lab_views.cpp`), and iodine's plume is a tint as before. Water's (ice melts below every room) is
  unchanged.

## Open

- **Starch:** its amylopectin (some 78 % of potato starch; a red-violet complex, some twenty times less avid) is left out; it
  binds I2 whether iodide is there or not (really triiodide, more firmly); a strong iodine solution's blue is let go at once (in
  a lab it lets go slowly: starch is put in near the end point there); dried out, starch stays as it was dissolved (no solid of
  its own); it does not diffuse (neutral species do only by a measured coefficient: none for amylose).

- **Molten iodine as a liquid of its own:** its rows for convection and conduction are not known to the game (`solvent`: none);
  a pool of melted iodine conducts and stirs as none. Nothing in play melts iodine yet.
