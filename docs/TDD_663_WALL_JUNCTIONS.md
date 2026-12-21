# TDD 663: a wall's junctions continuous where its means meet (Stage 663)

A fix-forward of Stage 591 (docs/TDD_591_WALL_PROFILES.md), found by Stage 653 (docs/TDD_653_WALL_PROFILE_COST.md §2):
a warm test tube stood in ice water had its floor flicker from second to second. The inbox, on the user's behalf
(2026-12-21, request 106): "Make the conductance continuous where the two means meet, with no special case. Add a test
that a cooling tube's floor never jumps ... and keep Stage 411's limit unchanged. Then bring the two Simpson parts back
once they hold. Its moved readings land first and are listed."

**Status: built** (records: §4).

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
`G` of `G d = q` and `G = g` weighted by `(q / g)^2`, nought at least:

    G = max(0, (q d + λ g) / (d^2 + λ)),   λ = (q / g)^2

`q` the steady heat through the junction, `d` the steady means' difference, `g` the glass's own admittance at the
junction (`Profile::admittance_w_k`): what a kelvin there drives into the glass on each side of it, `K A m` on a stretch
longer than its decay length and `K A / L` on one shorter, summed over the pieces that meet there (at the foot, the wet
wall's first; at the split, the wet's last and the dry's first). In `u = d g / q`, `G = g (u + 1) / (u^2 + 1)`:

- where the ratio is the glass's own (`q / d = g`, u = 1) `G` is the ratio exactly; far from the pole it tends to the
  ratio (u large) as `g/u`;
- at the pole (`d` nought) `G` is `g`, the glass's own, bounded (at most 1.21 g);
- where heat and difference disagree it falls to nought at `u = -1` and stays there: heat never runs up between two
  means (591 §3).

Continuous in `q` and `d` everywhere (where both are nought at once, `g`); no special case, and `g` depends on no
temperature. In the tube the floor's junction now reads 0.067 where the ratio is 0.077, 0.049 where it is 0.056; its
split 0.084 for 0.073, 0.107 at 0.40 (the pole), 0.061 just past it, nought where the two disagree (591: the plain link,
0.0013).

## 3. Tests

- **New:** "walls: a warm tube cooling in ice water: its floor and walls cool smoothly, never a step's change past its
  neighbours' (Stage 663)": the same tube over 300 s, each cell's second difference from second to second past the
  first 20 s under 0.05 K. On main 3.46 K (the wet wall at 60 s); here 0.0215 K (the dry wall at 20 s, the tail of its
  first cooling).
- **Stage 411's**, its limit 1e-6 K as it was: the two labs part by 1.6e-8 K with four Simpson parts, 4.0e-8 with two.
- **Two Simpson parts** to a decay length (653 §2), back: every WP1, WP3 and wall-profile test passes with them.

## 4. Records

(to be written from `make records`)

## 5. What it costs

(to be written from `make demo-bench`)

## 6. Open

- The steady ratio and the glass's admittance are of one scale wherever measured here (the tube's floor 0.067 against
  0.077); a wall where they part by much would read its junction nearer the glass's own than 591 did.
