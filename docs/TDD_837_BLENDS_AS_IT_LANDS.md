# TDD 837: what lands clouds as it blends in

**Draft: the design, nothing built.** Inbox requests 442, 443 (A: the pour's own mixing, a prototype first, no tuning; a nucleation
delay for gypsum alone, where an open measurement gives it).

## 1. What happens today (measured)

Stage 828's barium sulfate tube, 2 mL of 0.1 M barium chloride, its reagent poured at full tilt and read every 1/60 s: the reagent
lands in drops of 0.077 g. The tube is one liquid cell. In the step the first drop lands it is mixed through all of it, and the
solid it makes (7.67 µmol, 1.8 mg) stands through 2 mL at once: clear, then 0.9 g/L, in one step. Then the solid grows drop by drop.

- Stage 697's blend law does not reach it: it acts where a vessel is stirred, between layers.
- A layer of its own for what lands was tried there (TDD 697 §3) and merges at once: its fall pays for the mixing in energy.
  How long the mixing takes is asked nowhere.

## 2. The design

A profile in the cell, no new cell (the user's rule: a gradient is one cell with a profile, never many):

- The cell holds all its matter, as now. Beside it, a share of its liquid is **fresh**: what has landed and not yet met the rest,
  with its own composition (a part of the cell's amounts, never added to them: conservation is untouched).
- The cell's fast equilibria are settled for the blended part alone; the fresh part keeps its own balance.
- Each step 1 - exp(-dt / tau) of the fresh part blends in, and its solid forms then. At tau = 0 it is today's law, bit for bit.
- Its cost in the state: one sparse list of amounts a cell, empty where nothing has landed lately.

## 3. To be settled before building

| Question | Known so far |
|---|---|
| tau's law | Read on the page (SRNL-STI-2008-00417, Table 2, p. 16). Best range: Fox and Gex 1956, f h^0.5 D / ((U0 d0)^(4/6) g^(1/6)), 270 < Re < 155,000, its f(Re) not in the table and still to be found; Lane and Rice 1982, 200 < Re < 100,000, its two constants likewise. Grenville and Tilton 1996, 3.0 (L/d0)² (d0/U0), is whole but for 50,000 < Re < 300,000. All are submerged jets in tanks: a pour into a test tube is outside them in size, whichever is taken, and is to be said so |
| Invariant P1 (every cell at its fast equilibria) | must be said of the blended part, with a self-test |
| Readings (pH, a probe) | of the whole, as Stage 697 answered (A) |
| Does the jump go? | unknown: a real barium sulfate tube clouds within the pour. If it stays, back to the inbox with the trace, nothing tuned |

Gypsum (read on the page): *Materials* 2023, 16, 6516: 55 min to the conductivity's fall at SI 2.3 (0.05 mol/dm³ over a solubility of 0.023),
25 ± 1 °C, a 100 mL beaker with a magnetic stirrer; its Table 7 quotes others', 8 to 63 min at SI 2.2 to 2.7 (the two ends read through a
helper). The authors put it down to nucleation on foreign particles, so it goes with the water's dust. No still-solution value found.

## 4. The report owed

All nine tubes of Stage 828, by the click's own path (`pour`, `all`), before and after.

## The mixing time's source (read 2026-12-23)

Fox and Gex 1956, quoted second hand by M. Nordkvist, PhD thesis, DTU, eq. 1.23, p. 23 (the page read as a picture; the
1956 paper itself not opened): t = A T H^0.50 / ((u d)^0.67 g^0.17), SI units, with A = 7.8e5 / Re^1.33 for
250 < Re < 2000 and A = 120 / Re^0.17 for 2000 < Re < 1.6e5.

What it does not cover, to be said in `simplifications.json`:

- its jets were single, inclined and entered at the side, under the liquid; a pour falls from above;
- its tanks were 0.30, 1.52 and 4.27 m across; a test tube is 0.016 m, so the size is extrapolated some twenty times;
- under Re 250 (a drip) it says nothing; no open source found for a pour from above or a vessel under a litre;
- the thesis does not say how nearly mixed "mixed" is, so turning t into the exponential's tau needs a source or a
  stated assumption, chosen before any tube is replayed.

A scratch estimate, not a result: a 16 mm tube with 5 cm of liquid, poured into at 1 to 10 mL/s from 2 to 10 cm, takes
2.7 to 21 s.
