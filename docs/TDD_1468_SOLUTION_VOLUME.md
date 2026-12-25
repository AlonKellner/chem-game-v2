# Stage 1468: a liquid measured in mL is its whole solution

Found by Critic (2026-12-25, the review ledger's C-1); Flow met the same in Stage 1465's brine.

## 1. What was seen

- "pour 50 ml" of 8 mol/kg potassium iodide moved 68 mL of it.
- A 26 % brine (26.58 g of water, 0.15975 mol of salt; 35.92 g, 30.0 mL by the CRC's 1.1972 g/mL): "pour 10 ml" moved
  9.98 g of water and 3.51 g of salt, 13.49 g, where 10 mL of it weigh 11.97 g (`review/critic/t31.py`, main
  1ac6406ff7).
- Its `liquid_ml` read 26.6 (Flow, `data/puzzles/bead_hangs.json`), and a beaker's marks with it, while the picture
  drew it to 30.0 and the bead floated by the right density.

## 2. Why

Two measures of a liquid's volume stood side by side:

- **The solution's**: its liquids, what is dissolved in them (each at its apparent volume) and their mixing's. The
  kernel's column, a spill's excess (Stage 27), the picture's level, the pipette and the volumetric flask
  (`draw::solution_m3`, Stage 427).
- **The liquids' alone**: `Lab::Impl::liquid_m3` (66 readers: a pour's volume, a stream's, a tap's fill, puddles, wetted
  walls, the sink) and the kernel's drain (`sim.cpp`: its rate's volume against the upper cell's liquids alone). So a
  drain of so many mL a second carried so many of solvent, and its solutes besides.

A view's `liquid_ml` is the liquids' alone by its own definition (`solution_ml()` adds the solutes); a beaker's marks
read that field.

## 3. The mend

One measure, the solution's:

- `Lab::Impl::liquid_m3` returns `draw::solution_m3` (nought where the cell holds no liquid of its own, as before).
  `liquids_alone_m3` keeps the old measure for the two places that define a layer's `liquid_ml`.
- The kernel's drain counts what is dissolved and the whole mixing volume in what runs (`sim.cpp`, by the drain's
  rate and by the room below).
- The lab's stream (`made_of`) and the instant pour read the same measure.
- A beaker's marks read the solution's level (its `liquid_ml`, its dissolved rows and their mixing's). A measuring
  cylinder and a burette already read the condensed level.

## 4. Tests

Limits written with the tests, before the mend was run:

- `test_solution_volume.cpp`, "pour so many mL of a brine": 10 mL of the 26 % brine asked: what goes over weighs
  11.972 g to 1 % (the kernel's density of it against the CRC's, and the pour's last drop). Before: 13.49 g.
- the same file, "a beaker's marks": 179.6 g of it in a 250 mL beaker read 150.0 mL to 5 % (a beaker's marks, ISO
  3819). Before: 133.

After: listed here once run.

## 5. Records

Listed here once the gate has run them. Every experiment that pours, drains or streams a solution moves, by its
solutes' share of its volume.
