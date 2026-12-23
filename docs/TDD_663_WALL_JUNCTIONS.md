# TDD 663: a wall's junctions continuous where its means meet (Stage 663)

A fix-forward of Stage 591 (docs/TDD_591_WALL_PROFILES.md), found by Stage 653 (docs/TDD_653_WALL_PROFILE_COST.md §2):
a warm test tube stood in ice water had its floor flicker from second to second. The inbox, on the user's behalf
(2026-12-21, request 106): "Make the conductance continuous where the two means meet, with no special case. Add a test
that a cooling tube's floor never jumps ... and keep Stage 411's limit unchanged. Then bring the two Simpson parts back
once they hold. Its moved readings land first and are listed."

**Status: built** (records: §4, 11 and the demo's session listed for the user).

| Phase | What | Status |
|---|---|---|
| 663.1 | The junctions' conductance continuous in the steady heat and the means' difference (lab, `lab_vessels.cpp`; `Profile::admittance_w_k`) | Done (§2) |
| 663.2 | The test: a cooling tube's cells never bend from second to second (`test_walls.cpp`) | Done (§3) |
| 663.3 | Two Simpson parts to a decay length (Stage 653's, held back for this) | Done (§3) |
| 663.4 | Records, cost | §4, §5 |

## 1. What flickered

591 lets heat cross between a wall's cells only through the kernel's `conduct`, each junction an edge whose conductance
the lab sets every step: the steady profile's heat through the junction over the difference of the two cells' steady
means, `G = q / (T̄_a − T̄_b)`; where the two disagreed in sign, the glass's plain link between the rings' middles. That
has a pole: where the steady means meet while the steady profile still carries heat through the junction (the wet wall
exchanging with what it touches, its mean pulled past the floor's while the foot still feeds it), `G` runs to infinity,
then on the other side of the pole to the plain link, a tenth or less of what it was.

The tube of Stage 411's test (3 g of water at 60 C, stood in 100 g of water and 80 g of ice): over 4 s the floor's
junction climbed 0.07, 0.08, 0.09, 0.13, 0.23 W/K as the floor came within 0.12 K of its wet wall's steady mean, then
fell to 0.03. The conductance, found from the steady means a tenth of a kelvin apart, is applied to the cells' own means
3 K apart: 0.7 W into a floor the steady profile gives 0.03. The floor went 12.35, 13.22, 11.84, 12.38, 10.61, 12.03,
11.42, 9.73 C over steps 53 to 61. On main; Stage 411's test passed by its two labs parting by 2.6e-8 K, 653's two
Simpson parts by 7.75e-6 (its limit 1e-6).

## 2. The junction, continuous

The conductance that best reads the steady ratio and, where the ratio says nothing, the glass's own: the least-squares
`G` of `G d = q` and `G = g`, the second weighted by a quarter of `(q / g)^2`, nought at least:

    G = max(0, (q d + λ g) / (d^2 + λ)),   λ = (q / g)^2 / 4

`q` the steady heat through the junction, `d` the steady means' difference, `g` the glass's own admittance at the
junction (`Profile::admittance_w_k`): what a kelvin there drives into the glass on each side of it, `K A m` on a stretch
longer than its decay length and `K A / L` on one shorter, summed over the pieces that meet there (at the foot, the wet
wall's first; at the split, the wet's last and the dry's first). In `u = d g / q`, `G = g (u + 1/4) / (u^2 + 1/4)`:

- where the ratio is the glass's own (`q / d = g`, u = 1) `G` is the ratio exactly; far from the pole it tends to the
  ratio (u large) as `g / u`;
- at the pole (`d` nought) `G` is `g`, the glass's own, and nowhere past 1.62 g (at u = 0.31);
- where heat and difference disagree it falls to nought at `u = -1/4` and stays there: heat never runs up between two
  means (591 §3).

Continuous in `q` and `d` everywhere (where both are nought at once, `g`); no special case, and `g` depends on no
temperature. The weight, measured (§2.1): at a full weight (a cap of 1.21 g) a burner-heated crucible's junction read
well under 591's ratio, and its magnesium burned a little less than its test holds (5.3 % left, the test's 5 %); at a
tenth, the supply lab's run broke J3 (§6). A quarter holds every test.

### 2.1 What did not do

**The prior at a full weight** (`λ = (q / g)^2`, built first, its records made and withdrawn): the flicker gone, but
on the branch's gate a crucible over a burner burned its magnesium short of its test (`crucible_lab.1`: 5.3 % left,
its limit 5 %), the supply lab's thin layers broke T1 by a millikelvin with two Simpson parts (`supply_lab.21`), and
quota's frames took more steps (`verify_golden.quota`: 204, its record's 184 and a tenth). **At a tenth**: J3 broke
in the same supply-lab run.

**A cap at twice the glass's own, 591's ratio kept under it** (built and measured, not kept): the ratio itself wherever
`q / d` is under `2 g`, toward `2 g` by a smoothstep as the means meet (its slope the ratio's where they join), from
there to nought where the two disagree. Continuous, and identical to 591 wherever its ratio was under the cap, so
moving fewer records. It fails the new test: the floor still bends 2.04 K from second to second at 69 s, and Stage
411's two labs part by 5.9e-6 K. Continuity is not enough: a conductance three times the glass's own, read from the
steady means a tenth of a kelvin apart and given to cells three kelvins apart, each step's from the temperatures the
step before made, still swings the floor. What holds is a junction on the glass's own scale, as the least squares keep
it (never past 1.62 g at a quarter's weight; 1.21 g at a full one).

## 3. Tests

- **New:** "walls: a warm tube cooling in ice water: its floor and walls cool smoothly, never a step's change past its
  neighbours' (Stage 663)": the same tube over 300 s, each cell's second difference from second to second past the
  first 20 s under 0.05 K. On main 3.46 K (the wet wall at 60 s); here 0.0209 K (the dry wall at 20 s, the tail of its
  first cooling).
- **Stage 411's**, its limit 1e-6 K as it was: the two labs part by 1.6e-8 K (two Simpson parts).
- **Two Simpson parts** to a decay length (653 §2), back: every WP1, WP3 and wall-profile test passes with them.

## 4. Records

Every record and session made again (`make records`, `make sessions`), with the two Simpson parts, against main's and
Stage 653's. Eleven records and the demo's session moved a reading beyond its resolution, listed for the user (`make approvals`; Stage 597, land first, approve after). At a full
weight there were nineteen, the most by 134 resolutions.

| record | its largest move | from | to | resolutions |
| --- | --- | --- | --- | --- |
| alum | the ice bath's water (its ice the same, up) | 430.405 g | 430.022 g | 38.3 |
| ammine | the ice bath's water (its ice, up) | 160.529 g | 160.394 g | 13.5 |
| freezing_point | the ice bath's water (its ice, up) | 63.528 g | 63.435 g | 9.26 |
| magnesium_oxide | the crucible over the burner | 1199.12 C | 1200.04 C | 9.19 |
| demo | the flask's water | 7.180 g | 7.267 g | 8.67 |
| freezing_ideal | the tube's ice | 1.511 g | 1.441 g | 6.97 |
| charles | the cold bath's water | 162.197 g | 162.168 g | 2.92 |
| heating_curve | the ice's temperature | 5.151 C | 4.894 C | 2.57 |
| quota | the beaker's temperature | 41.243 C | 40.988 C | 2.56 |
| copper_cycle | the funnel's temperature | 59.698 C | 59.805 C | 1.07 |
| mixtures | the bath's water | 138.979 g | 138.989 g | 1.01 |

The answers the reports ask for stay within their resolution (freezing_point's cryoscopic constant 1.936 to 1.953, 0.06
of its own).

Four ice baths (alum, ammine, freezing_point, charles) melt less. Why is inferred, not isolated: an ice bath's beaker
stands on the bench, its floor warmed by it and its wet wall held near 0 C by its ice water, where 591's ratio can run
past the glass's own; read nearer the glass's own, the floor's junction would pass the bath a little less of the
bench's heat.

## 5. What it costs

`make demo-bench` (the demo, this machine): 6.25 M instructions a step with the two parts back (Stage 653's 6.54 M;
591 6.94 M; main before 591 5.40 M: +15.8 % over it). The junction itself is two products and a division where 591 had
one, and the admittance a piece's `K A m`, read; not measured apart.

**Pace.** Quota, which a full weight took past its record, stays within it, the record not made again, and narrowly:

| quota, the most steps in a sample | the record's | its limit (a tenth over) | Stage 653 | here |
| --- | --- | --- | --- | --- |
| at the normal cap | 194 | 213.4 | 206 | 212 |
| at 100x's | 184 | 202.4 | 199 | 200 |

`data/pace.json` moves only in where alum's and solubility's parts start (their golden records' points); no
experiment's whole record moved. 591's loss of pace (hydrate, carbonate, solution_heat) is not this stage's.

## 6. Open

- **The supply lab's thin layers on an edge** (mended by Stage 1016: a current's heat unseen by the heat solve; for the kernel's
  owner; the inbox, 663): "supply lab: potassium iodide
  split at 0.3 A for three minutes holds every invariant" (`test_supply_lab.cpp`, Stage 155) breaks an invariant under
  small changes of a wall's conductances that move nothing else measured: T1 (conduction leaves cell 28 at 298.28195 K,
  its network's 298.149904 to 298.280862 K as the heat began, step 497) with the junction at full weight and two
  Simpson parts; J3 (a segment's current not its potential's fall less its diffusion potential over its resistance, step
  777) at a tenth. Reproduce: in this branch, `lab_vessels.cpp`'s `lambda` at `1.0 *` (and `wall_profile.cpp`'s quad at
  two parts, as it is) or at `0.1 *`, then `make check LTC="supply lab: potassium iodide split at 0.3 A*"`.

- The steady ratio and the glass's admittance are of one scale wherever measured here (the tube's floor 0.067 against
  0.077); a wall where they part by much would read its junction nearer the glass's own than 591 did.
