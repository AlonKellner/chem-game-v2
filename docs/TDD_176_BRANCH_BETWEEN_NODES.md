# TDD 176: A kept beam's later branch read between its nodes (Stage 176)

GAME_SPEC §12.3, §18 (O7). A fix of main after Stage 169 (`docs/TDD_169_BRANCH_GEOMETRY.md`): main's verification of
2f82c59a9 fails `lab_tests.layers.8` and `lab_tests.rays.4`, both O7 (a uniform wall through layers stays as it is).

## 1. What was wrong

Stage 169 keeps a beam's later branch as geometry at its four nodes (`bshare`, `bown`, `bpass`, `bchord`, `bbeyond`),
read between them by the cubic's weights (`beam_shade`), and coloured there (`branch_light`). Two faults, both in the
reading between the nodes; each node's own reading was exact:

- **The share and the light were read apart.** A node whose ray had no later branch keeps nought for every one of
  them, so between it and one that has a branch the share and what it brings were each thinned, and their product
  twice. Before Stage 169 the node kept the light times the share (`mlit`), read as one number.
- **A share a little under nought was left out.** The cubic's weights are under nought beside the stretch's middle
  (−0.05 at the first node here); where only the last node has a branch, the share read between them is a little under
  nought (−0.003). The mirror's share (`mshare`, which counts the branch's) read it so; the branch's light was added
  only for a share over nought. Light by share then came to 0.637 of a wall of 0.6.

Through two layers a band read 0.6047 of 0.6; through six, 0.5621.

## 2. The fix

- Each node keeps the branch's geometry times its share (`beam_took`); its share as before.
- `beam_shade` reads the share by the cubic's weights, as the mirror's share is read (a little under nought where that
  is), and the light is linear in it (`branch_light` gives nought only for a share of nought); the geometry is the mean of
  the nodes' by the weights that are not under nought (by their size where none of those has a branch).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 176.1 | The cause: `beam_shade` at the failing pixel, node by node | done (§1) |
| 176.2 | The branch's geometry kept by share at the nodes; its light linear in the share read between them | done |

## Verified

- `lab_tests.layers.8` and `lab_tests.rays.4` (O7) pass; they fail on main (2f82c59a9).
- The optics' entries of the long tier (`LAB_SPARSE=3`).
- The commit gate (core, the fast tier, the Godot suite, goldens unchanged).

## Open

- None.
