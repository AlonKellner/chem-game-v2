# TDD 1256: The rounds of a solve that circle its rest (Stage 1256)

Findings, before any code. GAME_SPEC §8 (the solve). From Stage 830's test of a drying film (2026-12-24).

## 1. The fault

A gram of alum and some 13 mg of its acid liquor, heated toward 447 C. On main 144 to 154 solves of its film, from 57 to
122 C, are given up: "no rest in 64 rounds of the same phases" (`diag`: nine cases, three amounts of liquor by nitrogen,
air and oxygen). Before Stage 1187 the dry shortcut hid them: it took an answer of less entropy than the cell.

`CHEM_EQ_TRACE` shows why. The rounds' slope is an ideal mixture's. At the range's edge the coefficients turn faster
than it says, a full step overshoots, and from round 7 on the rounds go round their rest, 3e5 to 3e6 quanta a step. The
swing Stage 297 mends is of one step against the last; these turn over some six rounds.

## 2. The dry state is the right one

A film's cell was dried by hand, atom for atom (its aluminium to Al2(SO4)3, its potassium to KHSO4, its acid with burnt
alum to both, its water to steam), and the two states' entropies compared at the same matter and energy (liquor 0.7, in
nitrogen). At each of the ten points read from 39 to 126 C on main the dry state has more: 2.1e-5 J/K at 39 C, 2.1e-4 at 126. So the film
is a rest that is not the best one, and main's drying at 341 to 360 s comes late, not early.

## 3. Why no solve finds it

- The fast solve has no crystal for the film's ions: the crystallizations are rated. Its dry answer is refused ("what was
  dissolved has no solid to be").
- The dry solve (Stage 563) has the crystals and no gas: its only dry answer pushes the water into hydrates, 5e-5 to
  9e-5 J/K below the cell. Stage 1187 rightly refuses it.
- `boiled_out` has both, one salt at a time, and leaves out a film the gas outnumbers ten thousand to one: this film.
- Where the fast solve gives up, neither of the other two is asked.

## 4. Tried, in prototypes, and not taken (solves given up; on main 144 to 154 in nitrogen, with 830 44 to 107 in air and oxygen)

| Change | Result |
|---|---|
| at most half a step where the rounds circle for 8 rounds | 10 to 171; it rests in the wrong state, the film there to 240 C |
| the dry start by least free energy (a linear programme) in the fast solve | the same to the digit: no crystal in it |
| `boiled_out` for this film too | 166 to 201 |
| and after a solve given up | 154 to 749, three films never dry in 900 s |

## 5. The design

One dry answer from the vapour and the crystals together: a solver of the fast equilibria and the rated crystallizations,
begun from the least free energy set of solids and gases that holds the cell's matter (the linear programme above, which
is written), and taken only where it has more entropy than the film (Stage 1187's measure). It is asked where a film
stands at the range's edge or its solve gives up. Then `boiled_out` and its exception may have nothing left to do, and go.

To hold: the nine films give up no solve; none dries later than now; every record's readings within their resolution, or
listed. What it costs is measured before it is built in: a solve more for each step a film stands at the edge.
