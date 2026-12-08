# TDD 297: Potassium sulfate and its acid salt (Stage 297)

GAME_SPEC §9 (salts), §8 ("A solution dried out"). Stage 256's Open item, which the user asked for on 2026-12-08 ("go
ahead with the alum film as the next stage"). The sources and their reading are in `docs/DATA_SOURCES.md`,
"Potassium sulfate and potassium hydrogen sulfate (Stage 297)".

**A behaviour change**: two new solids in the tables, and a change to the equilibrium solve's rounds. Where a digest
moves, the record's readings judge it; the readings beyond their resolution are listed in §5 for the user's approval.

## 1. What was wrong

In the humid room (Stage 256), alum's play ran slower per step than before (`docs/TDD_256_ROOM_HUMIDITY.md` §2e):

- After the liquor is poured off, the beaker keeps 3.4 µg of water holding 49 nmol of potassium, 19 of sulfate and
  11 of hydrogen sulfate, some 24 mol/kg. A probe in this stage read it from the play's own cell (cell 21).
- With dry air, the film's water left. At 45 % its water stays, and the film stood at the activity model's range
  (`MOST_IONIC_STRENGTH`, 20).
- §2b's dry-out crystallizes what a film at the edge can give, but the tables held no potassium sulfate or hydrogen
  sulfate solid. So the film was solved three times a step at the edge for the rest of the play.
- On main (0.293.1) the play takes 42,434 steps. Its slowest sample runs at 2.2 lab seconds a CPU second (pace floor
  3.0), and the equilibria take 59 % of the whole play's cost.

## 2. The design

### 2a. Potassium sulfate, K₂SO₄(s)

- NBS 1982's ΔfH° and Cp, its S° calibrated to Akerlof and Turck's solubility at 25 °C (+3.90 J/(mol K)), the cell's
  density. Its saturation index is within 0.04 of Linke's from 10 to 50 °C, and within 0.07 at 0 °C (metastable).
- `potassium_sulfate_crystallization`: 2 K⁺ + SO₄²⁻ → K₂SO₄(s), with ammonium sulfate's growth and nucleation as a
  stand-in (design).
- The film is in its field: its acid is a quarter of its potassium sulfate, against the 1.03 of D'Ans's K₂SO₄ +
  K₃H(SO₄)₂ point. It crystallizes at the first step, 20.4 of 24.4 nmol.

### 2b. Potassium hydrogen sulfate, KHSO₄(s)

- Potassium sulfate alone was not enough. What stays is the acid salt's solution. In 45 % air it dries on, takes
  some potassium sulfate back, and was at the edge again by step 2,700 of the kernel test, with nothing it could
  crystallize.
- The real next solid is K₃H(SO₄)₂ (that solution's acid is 1.2 times its potassium sulfate: its field), then Ky,
  then KHSO₄. No standard ΔfH° or S° was found for K₃H(SO₄)₂ or Ky.
- KHSO₄ stands for the acid salts: NBS's ΔfH°, its S° calibrated at D'Ans's Ky + KHSO₄ point (+9.97), Cp from Tahoon
  et al.'s flash measurement (136 J/(mol K), low confidence; Neumann–Kopp gives 135.2), the cell's density.
- `potassium_bisulfate_crystallization`: K⁺ + HSO₄⁻ → KHSO₄(s), the same stand-in kinetics.
- At D'Ans's two points each salt stands in its own field: the other is under saturation.

### 2c. The solve's swing (`equilibrium.cpp`)

- At the edge the dry solve found KHSO₄ and came to rest. As the salt crystallized, the film's ions fell, and the
  rounds swung between two states, ever wider (some 4 % a round), until the 64 rounds ran out: "no rest". So nothing
  crystallized.
- The cause: the rounds' slope is an ideal mixture's. At an ionic strength of 20, the acid salt's activity
  coefficients turn faster than that slope assumes, and each full step overshoots by more than it gains.
- Since Stage 158 the rounds have taken a series. Where two full steps in a row lie along each other, the second a
  share r of the first (0.05 < r < 0.9), the round takes the second over 1 − r: what the series has left.
- The same sum holds for a series that turns back each round (−4 < r < −0.05). Then 1/(1 − r) is under one, a part
  of the step, and it lands where the swing turns. The guards are as before: the steps must lie along each other
  (cos² > 0.9), a solid's amount must stay above nought, and no amount changes by more than half a power of e.
- It is general. A solve that already converged without swinging is untouched; one that swung and converged slowly
  now converges sooner, which may move a digest by its last quanta (§5).

## 3. Phases

| Phase | What | Tests |
|-------|------|-------|
| 1 | The film read from the play; the sources (NBS, JANAF, Linke after D'Ans, COD, Tahoon) | — |
| 2 | Potassium sulfate | `measured: potassium sulfate saturates water at Linke's 6.9 to 14.2 % ... (Stage 297)`, `measured: potassium sulfate's and potassium hydrogen sulfate's densities ... (Stage 297)` |
| 3 | Potassium hydrogen sulfate; the two salts' fields in the acid | `measured: in sulfuric acid at 25 C potassium sulfate saturates at D'Ans's ... (Stage 297)` |
| 4 | The solve's swing; the film dries | `a solution dried out: the film alum's liquor leaves on its beaker ... (Stage 297)` |
| 5 | The records, the pace | ctest `verify_golden.*`, sessions, `pace_alum` |

## 4. Tests that changed

- `invariants: P1 takes a direction with no more left than its slack as spent: a film at the activity model's edge
  (Stage 175)`: alum's dish film, as its play left it in Stage 175, stood at the edge. With the new salts it
  crystallizes off it. The test is of the P1 check at an edge, so it now runs on the tables without the two new
  crystallizations.

## 5. Records

(pending: the full ctest run on the runners, the sessions and golden records, alum's pace)

## 6. Open

- **The acid salts K₃H(SO₄)₂ and Ky** are not in the tables; KHSO₄ stands for them. A film between their fields gives
  KHSO₄ and K₂SO₄ where it would give the double salt.
- **Potassium sulfate in strong acid**: +0.30 at D'Ans's K₂SO₄ + K₃H(SO₄)₂ point (ionic strength 5). The activity
  model holds no mixing terms (Pitzer's θ and ψ); a solution of potassium sulfate in sulfuric acid crystallizes it a
  little early.
- **Potassium sulfate's monohydrate**, stable below 9.7 °C (Linke), is not in the tables: the anhydrous salt's
  metastable solubility stands for it at 0 °C (7.20 % against 6.9).
- **The salts' growth and nucleation** are stand-ins (design), as ammonium sulfate's.
