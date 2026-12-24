# TDD 1187: a cell dried by its solve is never left at less entropy than it stood

GAME_SPEC §8 (the solve) and §18 (invariant T1). Fixes main's sanitizer failure `chem_tests.residue_dries.3` (Stage 944's
"a gram of alum and 15 mg of its acid liquor heated to 447 C dry"), which aborted in Debug builds at step 26:
"T1: step 26: transform 2 settles a cell to less entropy, by 9.501e-05 J/K" (main's run 51555596949, the same figure on
fcdecab54, 270342ee3 and Stage 693's tip).

## The cause

Not an infinite affinity: the start's `A_vap inf` and `p* nan` are the test's own report reading the right limit with no
steam (p(H2O) = 0), which the kernel already handles. The fault is Stage 562's dried shortcut in `open_from`: where every
liquid's step falls by more than e^5, the cell is solved without its liquid and that answer taken if it converges and no
pure liquid would form at activity 1. A film that holds what is dissolved stands at a lower water activity, and its last
solvent never leaves. Here burnt alum took all 4.13e6 quanta of water as alum; the 0.77 umol of HSO4-, H+ and K+ was
forced into KHSO4 against 19.4 kJ/mol (undersaturated) and 0.5 umol of Al2(SO4)3 appeared: 9.501e-5 J/K below the cell
(the unrounded answer 9.502e-5 below: no rounding's).

## The rule

`below_cell` (`native/core/src/equilibrium.cpp`): the answer without the liquid is taken only where it stands at no less
entropy than the cell as it is, as the whole amounts and the cell's energy hold it, past settle's and T1's own bound (a nJ/K
and a part in 1e16 of each). The cell is itself a state the rounds can reach, so an answer below it is none; the wet
rounds go on as before. General: it reads no species. No limit, check or test changed; nothing new from libm.

| Test | Result |
|---|---|
| `make remote-check TC="*Stage 944*,*invariant*" ASAN=1` | 85 cases, 0 failed, among them `residue_dries.3`, its neighbours and T1's self-test (a cell settled to less entropy is detected) |
| `make remote CMD='make verify-check'` | no reading of any experiment moved; 10 records the same digest for digest (alum among them) |

The alum case's film now stays at the edge of its ionic strength range (some 90 ug of water at 60 s) and is dry by 900 s.
The rule reaches only cells whose liquid with solutes dries out (crystallizing films, evaporations to dryness).
