# Stage 1463: a membrane's solutes each with its own sign, carried by Spiegler and Kedem's law

Found by Critic (2026-12-25, the review ledger's C-6); the design agreed with Chem.

## 1. What was seen

Kedem and Katchalsky: J_v = L_p (Δp − Σσ_i ΔΠ_i), each solute's osmotic difference with its own sign and its own
reflection. A tube split by a membrane, 25 mL a side: sucrose held whole (σ 1) at 10 mol/m³ in the right, hydrogen
peroxide at σ 0.1 in the left. The water drawn into the right in one step, over what the sucrose alone draws:

| peroxide in the left, mol/m³ | the law | the model (main 1ac6406ff7) |
|---|---|---|
| 10 | 0.9 | 0.0005 |
| 20 | 0.8 | −0.40 (the wrong way) |
| 60 | 0.4 | −1.14 (the wrong way) |

## 2. Why

- **One share for both sides.** `membrane::driving` gave the water one number, Σσ_i |Δc_i| / Σ|Δc_i|, and multiplied
  the whole difference of ln a_w by it. The sizes of the differences were kept and their signs lost: a leaky solute
  opposite a held one pulled the share down on both, and the net difference of ln a_w (set by the stronger side,
  whatever its reflection) gave the direction.
- **Carried at the mean, always.** `membrane::drag` carried (1 − σ) c̄ J_v with c̄ the two sides' arithmetic mean.
  Kedem and Katchalsky's c̄ is the logarithmic mean, for a small difference; with it the entropy made is
  J_v (Δp − σΔΠ) = L_p (Δp − σΔΠ)² ≥ 0. With any c̄ it is J_v [Δp − ΔΠ + (1 − σ)(c̄ / c̄_ln) ΔΠ], below nought where
  (1 − σ) c̄ / c̄_ln > 1: sucrose at Visking's σ 0.163 across a tenfold difference, 0.837 × 1.407 = 1.18. The water,
  running to the strong side, carried the weak side's sucrose up its difference at 5.5 times that side's own strength.
- **Only a membrane with a list carried anything.** One with a reflection under 1 and a cut-off drove its water to
  what it held, against a crossing salt, and carried none of the salt.

## 3. The mend

- **A share a side** (`membrane::Driving`, `membrane::driving`): s_k = Σσ_i n_i,k / Σn_i,k over the side's dissolved
  moles, and the drive L_p (Δp + (RT / V̄_w)(s_from ln a_from − s_to ln a_to)) (`membrane_drive`). Each side's osmotic
  pressure is then its own solutes', each at its own reflection: Σσ_i ΔΠ_i with its signs. Alike on both sides: nought.
  The stiffness takes each side's own share. The knob M13 off: both shares nought, as before.
- **Spiegler and Kedem's law** (`membrane::upstream_share`, `membrane::drag`): the local law (1 − σ) c J_v − P dc/dx,
  carried across the membrane's thickness, gives N = (1 − σ) J_v (c_from e^Pe − c_to) / (e^Pe − 1), Pe = (1 − σ) J_v / P.
  It is the solute's own crossing P Δc (already moved: a listed solute's `own_solutes`, an unlisted one's diffusion
  through the slab) and (1 − σ) J_v (w c_from + (1 − w) c_to), w = 1 / (1 − e^−Pe) − 1 / Pe: a half at Pe nought (the
  mean), 1 where P is nought (the upstream side's). P is the list's, else D over the slab (thickness by formation).
  The same form as a mouth's flow against diffusion (C-2's design): one law for mouths and membranes.
- **Entropy**: with the upstream side's strength, for any solutes, entropy made / J_v > Σ (1 − σ_i) ΔΠ_i (r_i − 1) ≥ 0,
  r_i the upstream strength over the logarithmic mean (each term's two factors have one sign).
- **Every crossing solute is carried**, listed or not (the `solutes.empty()` test is gone). No membrane in
  `data/walls.json` is touched by that: `bw30` holds all (σ 1), `visking` has its list.

## 4. Tests

Limits written with the tests, before the mend was run:

- `test_membrane_solutes.cpp`, "each by its own difference across, with its sign": the table of §1, to 2 %, every
  invariant on the step. Before: 0.0005, −0.40, −1.14 (run 0c29dae26 on the runners). After: the three hold to 2 % (the file's and the link's 18 cases: 17 pass on 4f2584863e, the eighteenth Stage 900's pin, §5).
- the same file, "carried at the upstream side's strength": sucrose at σ 0.163 and no permeability, tenfold across:
  the sucrose carried to the water carried is 0.837 of the upstream side's own, to 2 % (the sucrose's own volume,
  0.2 %). By hand before: 5.5 times that.
- the same file, "the world's entropy never falls": sucrose twice, ten, a hundred and a thousand times stronger on
  one side; every invariant on each of 20 steps, and the 200 s together fall by no more than T2's own floor, 1e-9 J/K.
- `test_membrane_link.cpp`, the share itself: 1/2 at nought, 0.5819767 at 1, 0.9000454 at 10, 1 without end; it only
  rises.

## 5. Records

**No experiment's record moved** (the branch's gate, run 51852447447 on 4f2584863e: every shard reached and finished
the golden comparison and held; the run's one failure was the pin below).

**One pin moved, a golden of the tests' own** (`test_membrane_solutes.cpp`, "a membrane's crossing, pinned", Stage 900:
three split tubes' every quantum after 400 steps, folded to one number each). It was written to hold the crossing's
bits while Stage 900 moved the code; this stage changes the crossing's law, so two of the three move. Read with a probe
on main's kernel and on this stage's (the Mac; the same three numbers on Linux's runners):

| Tube | Membrane | Before | After | What moved |
|---|---|---|---|---|
| a | holds all (no list, σ 1) | 7955602694360152168 | the same | nothing: what is held is not carried, and one side's share is 1 as before |
| b | Visking, sucrose σ 0.163, P 9.7e-7 m/s | 1300218545333918446 | 13157156174101071333 | the right's sucrose 3.490197e-5 → 3.641895e-5 mol (1.5e-6 mol more crossed, 4.3 %); the right's water 0.800108966 → 0.805188995 mol (0.0051 mol, 0.092 mL, less drawn to the strong side) |
| c | no list, σ 0, 1 nm | 14121148713665144103 | 2690774666373104573 | the right's sucrose 2.201962e-4 → 2.202170e-4 mol (2.1e-8 mol, 0.009 %); water 1.2e-7 mol |

Why b moves so: its water runs from the weak side to the strong, against the sugar's own crossing. The old drag carried
the sugar back at the two sides' mean strength, several times the weak (upstream) side's own (§2, the entropy's
failure); Spiegler and Kedem's law carries it at nearly the upstream side's. Less sugar is carried back, more stays
crossed, the difference across is smaller and less water is drawn. Why c moves: a membrane without a list carried
nothing before (§2's third point); its water barely runs (σ 0), so the carried sugar is a ten-thousandth.

The new pins are a golden: written with this stage's number beside them, and asked of the user through the Inbox.
