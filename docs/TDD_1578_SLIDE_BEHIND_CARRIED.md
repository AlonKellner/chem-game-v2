# Stage 1578: a panel shutting waits while what is carried lies over it (O50, after Stage 1326)

## The request

Main's carry check (run 51955733474; Screen, 2026-12-26) fails O50 at frame 308 of "across" (carried.json, step 6): 9 of
92 pixels a hole. Screen's bisect: the merge of Stage 1326 (ca7038eaad); 2e369d779c holds. Frame 307 is the first of the
Supplies panel's slide shut (drawn share 0.958); the panel's rect in the scene table (vec 6) moves x 60 to 57.1, then 48.7
at 308; its right edge, near 572, runs under the carried dichromate bottle. The pass carries the bottle's picture (Stage
578), but the panel's ruling the bottle bends has moved beneath it. Watch holds trains from about 11:00 UTC on 12-27;
the land's owner fixes forward.

## Tried (Screen)

Carrying only while the panels' vectors (6, 7) stand: worse (5 holes and 16 lagging of 92; 22.8 % against 20 %), the
panels being in every square's signature, the whole screen went in turns. Not kept.

## The change

At the source: `Impl::panels_slide` holds a panel that is shutting (Supplies, Storage) while `Impl::carried_over` finds
what the hand carries (`hand_has`, as `drawn`) over the panel's drawn rect, 64 px round it (glass bends rays sideways: the
bottle sees the panel's edge from beside it, Screen's caution). Once what is carried has left it, the panel slides on
from where it stood. Sliding shut it is shut (`hit_open` empty), so nothing a hand can press changes; a jump's
`panels_slide(1e300)` settles at once as before. Nothing comes at once (SM1): the slide only waits.

## Tests

| Test | What it holds |
|---|---|
| `tear: a bottle carried while the Supplies panel slides shut behind it: O50 holds through the slide ... (Stage 1578)` (test_tear.cpp, Screen's) | O50 at every frame of "across", six or more of them while the panel slides; fails on Screen's 44fe700e2 (run cited at the ask) |
| ctest `carry_record` (CPU, the runners) | O50 at frame 308 of "across" and every mark no worse than its row |

## Records

None move (carried.json left as it is, Watch's q1644).
