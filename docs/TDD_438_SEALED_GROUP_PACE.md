# TDD 438: a sealed group settles in its eight rounds

GAME_SPEC §6 ("Cells sealed together", T1), §19 (the pace, R-CORE-1: 100x in every experiment); the roadmap's
T-CORE speed. Stage 132's pace floors named alum and bell_jar as the experiments furthest from 100x. The user chose
bell_jar's "one-pass group settle" (2026-12-12). Alum's floor is a different cause (§5).

## 1. Why bell_jar's boiling was slow

Bell_jar boils warm water under a pumped bell jar. The beaker sits under the jar's cap, so the two are a sealed
group (Stage 28): rigid cells with no gas path to an elastic cell. `Simulation::settle_cells` settles each group in
eight rounds, deepest cell first. Each round projects the cell's equilibria and then equalizes its gas with the cell
above (`equalize`: halve the share run until the two pressures meet).

Two costs:

- **Equalize's halvings.** Each equalize halved its share sixty times and measured both pressures at each halving:
  120 equilibrium solves. The quanta it runs stop changing after a few dozen halvings.
- **The rounds never converged.** The beaker's water steams as its gas leaves, so each round's equalize moved some
  2.8 % less gas than the last: about 36 rounds an e-fold, 300 to 1000 rounds to converge. Eight rounds left the
  beaker above the jar's pressure as every step ended. So its boiling ran at the rounds' rate (eight rounds times
  steps a second), and the guide held the step short to follow it.

## 2. The change

**Equalize's cut (bit-exact, committed first: 7ef022ef).** The halving stops once both ends of the bracket run the
same quanta: share(f) is monotone in whole quanta, so no halving after that can change the run. A share whose quanta
equal an end's is not measured. The same quanta as the sixty halvings, at a few dozen pressures where it measured
120. Every digest stayed the same (sessions checked on the runners). Bell_jar's strict run went 10.1 to 4.9 s, and its
boiling 7.4 to 12.7 lab s a CPU s.

**A secant step in the rounds.** `settle_cells` keeps each sealed cell's last run (quanta, signed) and the gap
`g = p_cell − p_up` that run began from. From the second round on, where the gap kept its sign and the last run went
its way:

    slope  = (gap before the last run − gap now) / quanta it ran     (Pa a quantum closes)
    wanted = gap now / slope                                         (the quanta that close the rest)

`equalize(cell, up, edge, wanted, &moved)` runs the share that equalizes the two alone (as before). Where `wanted`
asks more, it scales that share up to `wanted`, at most all the giver's gas. A round's projections between runs
(steam made as the gas leaves) are in the slope, which is why one secant step closes what plain rounds closed by
2.8 % each. The step converges within the eight rounds in 98 % of bell_jar's settles.

Scratch switches used to measure it (`AITKEN438`, `ROUNDS438`, `TIGHT438`, `PROBE438`) are removed.

## 3. Records

| What | Before | After |
|---|---|---|
| bell_jar, the third step's steps (`chem_tool pace bell_jar --part 3`) | 709 | 381 |
| bell_jar's boiling, lab s a CPU s | 12.7 | 33.7 |
| bell_jar's strict run (`chem_tool verify bell_jar`) | 4.9 s | 3.1 s |

Readings (`make records APPROVED=1`, the user's approval of 2026-12-12: "Re-make them").

Bell_jar, step 3 ("It boils, and cools"). The readings that moved by a twentieth of their resolution or more:

| Reading | Before | After | Resolution | Moved (resolutions) |
|---|---|---|---|---|
| beaker kPa | 4.189 | 4.267 | 0.1 | 0.78 |
| jar kPa | 4.156 | 4.267 | 0.1 | 1.11 |
| beaker celsius | 29.78 | 29.63 | 0.1 | 1.45 |
| jar celsius | 28.94 | 29.42 | 0.1 | 4.84 |
| beaker pH | 6.909 | 6.842 | 0.01 | 6.72 |
| jar pH (its dew) | 6.828 | 6.801 | 0.01 | 2.78 |
| beaker uS/cm | 0.0713 | 0.0768 | 0.005 | 1.10 |
| jar uS/cm | 0.0766 | 0.0809 | 0.005 | 0.84 |
| beaker water l g | 29.50 | 29.49 | 0.01 | 0.79 |
| jar water l g | 0.140 | 0.143 | 0.01 | 0.38 |
| jar steam g g | 0.0788 | 0.0810 | 0.01 | 0.21 |
| report: the jar's pressure truth | 4.156 | 4.267 | 0.5 | 0.22 |
| report: the water's temperature truth | 29.78 | 29.63 | 1.0 | 0.14 |

Before, the beaker ended the step 33 Pa above its jar (4.189 against 4.156 kPa). Now the two read 4.267. The beaker's
pH follows the carbon dioxide it kept: its gas left more slowly through the rounds, which did not converge. The
report's answers are the same. Torricelli's readings moved by under a twentieth of their resolutions. Alum's points
(`alum.points.jsonl`) were taken again on the tree with main merged (Stage 428's records), and its parts' steps
recorded (11124, 5057, 4260, 6643); its readings are as they were. Its points are placed by the CPU's time (a part a
quarter of it), so they move with any change of pace, and with them which part holds the second wash's slow steps.
`data/pace.json` was re-made by `make records`. Bell_jar's shares are named in `bench/verify/shares_pending.txt`,
measured again on main after the land (Stage 416).

Only bell_jar's readings moved past their resolution. The rounds' old answer was short of one pressure, so the new
numbers are the closer to T1. Two converged runs (the secant and 2000 plain rounds) still differ at the third step
(the jar 29.42 against 28.98 °C, 4.27 against 4.17 kPa): §6.

## 4. Tests

`test_pressure.cpp`, "warm water sealed under a cool jar steams into it, and the two stand at one pressure as every
step ends … (Stage 438)":

- a 3 L jar of nitrogen at 5 kPa and 20 °C, cooled by the room;
- under it, a 50 mL beaker with 30 g of water at 40 °C;
- 30 s at 60 steps a second;
- the two pressures equal within 1e-7, steam in the jar, and the beaker cooler than it started.

With the secant step the pair ends 3e-9 apart. Without it the pair ends 2e-6 apart and the test fails. A single step
cannot be the test: each round moves at most the beaker's headspace, so the test is the quasi-steady boil.

## 5. Alum (not changed)

Alum's steps 17 to 19 (the second ethanol wash) sit at the floor because of Stage 125's held rule (`lab_step.cpp`,
`follow_guide`). In the crucible, `potassium_sulfate_crystallization` asks some 189k quanta and takes some 47k.
Alum's fast dissolution refills the pool each step, so a shorter step never helps. Fixing it needs a design (a
reactant refilled by a fast equilibrium from a solid behind it). That is a behaviour change, and it is left to a
stage of its own.

## 5a. TDD 411 corrected

TDD 411 §6 said that no experiment reached the Nusselt join's Ra 1e9. Stage 433, dropped, showed that hot baths do
reach it (six golden records moved). The Open item is corrected there.

## 6. Open

- Bell_jar's step is held by the jar's nitrogen (the guide's gas share), not the boil, now.
- The jar's gas temperature at the third step is sensitive: two converged settles differ by 0.44 K. Two answers
  equally at one pressure, reached by different paths through the rounds' projections, keep different heat in the
  gas. What fixes the path (a closure of the group in one solve) is the larger design.
- Alum's held rule (§5).

## 7. Phases

| Phase | What | State |
|---|---|---|
| P1 | Equalize's cut, bit-exact; sessions on the runners | done |
| P2 | The secant step; the scratch switches out; the test | done |
| P3 | Records re-made with the user's approval | done |
| P4 | Docs: GAME_SPEC §6, CHANGELOG, ARCHITECTURE, TDD 411 §6 | done |
| P5 | The user's look and sign-off | waiting |
