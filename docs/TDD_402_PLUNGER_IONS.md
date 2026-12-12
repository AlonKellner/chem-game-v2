# TDD 402: a frictionless plunger, conductivity at Kohlrausch's limit (Stage 402)

The roadmap's T-KNOB-2, part 4 (R-KNOB-1; `docs/roadmap/FEATURE_KNOBS.md` W1 and S5, `docs/roadmap/research/R5_knobs.md`
§3.W and §3.S). Two knobs left in the design's catalogue, the user's choice (2026-12-10) after Stage 386, before I1
(the readings' own knobs) and V2 (incompressible liquids).

**Bit:** a lab with neither knob set is as it was. Every digest, golden record and session is unchanged. The
textbook, reversible mechanics and ideal solution presets gain knobs, so each experiment's shares are measured again.

| Phase | What | Status |
|---|---|---|
| 402.1 | The core: `Ideal::Kohlrausch`, read by a circuit's conductivities | Done |
| 402.2 | The lab: W1 and S5 in the catalogue and the presets; the plunger fit by W1, again where it changes; the meter's and the report's reading by S5; `lab_tests.knobs_w1_s5` | Done |
| 402.3 | Shares measured again on the runners (all 85; hydrogen volume's now measured, W1 moving it); the user's look (signed off 2026-12-10) | Done |

## 1. W1, `piston.losses`: a frictionless plunger

A gas syringe's plunger has friction (0.3 N, `data/glassware.json`) and drag (20 N s/m). A hand's push takes more than
the gas's work, the rest heat in the barrel, and a plunger let go stops anywhere within its friction's band, some
400 Pa about the room's pressure (W1 of §18 books it: `F dx = (P_atm - P) dV + (c v + f)|dx|`).

Off, `fit_piston` gives the plunger no friction and a thousandth of its drag:

- **Why not no drag.** `World::set_piston` refuses a drag of none, and rightly: an unheld plunger's speed is its
  force over its drag, and the closure (`src/closure.cpp`) solves a sealed syringe's volume by Newton on that speed.
  A thousandth keeps it solvable. At a hand's pace (0.3 m/s) it is 6 mN against some 80 N of a gas's push, a few
  parts in 1e4 of the work.
- **Not isothermal.** R5 proposed a slower hand too, for Boyle's law. A hand's pace is the player's, so W1 stays a
  mechanical ideal: reversible, not isothermal. With H6 (the isothermal preset, a bath at the room's temperature)
  too, a compression is Boyle's; the "reversible mechanics" preset's note says so.
- **When it changes.** The plunger is fit when a hand takes it, lets it go or locks it. A knob set between those is
  taken by `set_knobs`: each step it runs, a syringe whose piston's friction is not what its knob says is fit again
  (its hand and its lock as they stand). On again, the same.
- W1 of §18 and T2 hold: less is lost, and what is lost is still heat in the cell.

Measured (`test_knobs_w1_s5.cpp`): a capped syringe of 100 mL of air pushed to 60 mL, held a minute, let go and left
a minute. With friction it stands at 99.65 mL and 101.69 kPa; frictionless, at 100.00 mL (its stop) and 101.33 kPa. The
hand's push on its way in takes 49.7 N, frictionless 42.5 N.

## 2. S5, `conductivity.onsager`: Kohlrausch's limit

`ion_terms` (thermo.cpp) gives each ion's term with the ionic atmosphere's relaxation and electrophoresis
(Debye-Hückel-Onsager, §10), and Kohlrausch's limit beside it: the sum of each ion's `c λ0`.

R5 called S5 an observation knob, read only by the conductivity meter and Q1. Since Stage 110 a circuit's
conductivities read the same terms: a cell's resistance, so its current. The meter and the circuit must agree, or
the knob would show one liquid and run another. So S5 is a vessel's process knob, a cell's ideal limit
(`Ideal::Kohlrausch`, the eighth bit, §4.7), read in three places:

- `circuit.cpp`: the liquid's conductivity is the limit where its cell's bit is set (the transport numbers were the
  limiting terms' shares already, so nothing else moves);
- the conductivity meter's reading (`lab_views.cpp`) and the report's `us_cm` (`lab_report.cpp`), by the vessel's cell.

Q1 holds at its bound exactly. It is in the model's group by its letter (S), a vessel's (an item's and an area's), not
the bench's alone: no state means anything else under it.

Measured (`test_knobs_w1_s5.cpp`): the plating bench (0.5 mol/kg copper sulfate and sulfuric acid). Its conductivity
146 mS/cm, at Kohlrausch's limit 290 (a 2:2 salt's atmosphere is strong). 1 V across two copper rods drives 222 mA,
at the limit 278.

## 3. The presets

- "reversible mechanics": W2 and W1 (its note: with the isothermal preset too, Boyle's law);
- "textbook ideal": W1 joins it (R5's list);
- "ideal solution": S5 joins S1-S3 and K6 (an electrolyte with no atmosphere at all).

## Tests

`native/tests/game/test_knobs_w1_s5.cpp`: the catalogue and the presets; W1 let go (above); W1 set on the syringe
mid-run and back, saved and loaded across with equal digests; S5 in the plating beaker (above). `test_knobs.cpp`: a
code S or V is the model's group, and the model's kind where it acts on the world. `test_model_knobs.cpp`: the ideal
solution's five knobs.

## Open

- The readings' own knobs (I1) and V2, the rest of T-KNOB-2.
