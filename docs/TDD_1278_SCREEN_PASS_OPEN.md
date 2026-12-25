# TDD 1278: 120 Hz census, the next three, and the screen pass (open)

Speed's 120 Hz item, its second part (the inbox, q1252: A, the siphon screen pass looked into; then B, the census's
next worst, hydrogen_volume 25 %, dumas 19 %, molar_volume 18 % of frames over 8.3 ms, measured pass by pass). Docs
only: no behaviour, no record moves. Stage 1235 (`docs/TDD_1235_CORRECTIONS_ON_MOTION.md`) is the first part.

## Measured (2026-12-24, a tree of main of ~17:30; `tools/pass_times.py`, each pass ended and waited for, hidden)

60 s census plays (`census.play_of(id, 60)`); logs in `~/Library/Caches/chem-game-v2/evidence/census-1235/`. Median
frame by pass, ms; "not at rest": the screen's tiles (of 32,640) of bare wall the air's shimmer may move.

| mark | screen | lean | full | apart | sum | jobs | tiles at rest | not at rest |
|---|---|---|---|---|---|---|---|---|
| hydrogen_volume, acting | 2.13 | 0.59 | 0.30 | 0.17 | 4.25 | 7,025 | 32,334 | 25 |
| hydrogen_volume, waiting | 1.03 | 0.69 | 1.20 | 5.91 | 9.53 | 64,470 | 31,502 | 163 |
| dumas, acting | 3.55 | 0.73 | 0.31 | 0.17 | 5.84 | 5,587 | 31,053 | 1,243 |
| dumas, waiting | **11.46** | 2.83 | 4.69 | 8.96 | **31.63** | 25,620 | 23,215 | **8,466** |
| molar_volume, acting | 2.12 | 0.56 | 0.28 | 0.17 | 4.18 | 7,427 | 32,327 | 26 |
| molar_volume, waiting | 3.53 | 1.88 | 4.40 | 6.31 | 18.24 | 32,713 | 31,466 | 159 |

## Open, for a later attempt

1. **The air's shimmer keeps a quarter of the screen from rest (dumas, waiting).** While its bath is heated, 8,466
   tiles (26 % of the screen) are bare wall the shimmer may move: the screen pass re-draws them every frame, 11.5 ms of
   a 31.6 ms frame. Likely fix: a tile is the shimmer's only where the deflection the hot air gives it reaches a share
   of a pixel (far up a cooled plume it does not), measured against the plume's own field; pictures judged by eye.
   Owner to agree: the plumes' (Torch).
2. **The screen pass while a person acts.** In every experiment measured the screen pass costs 2 to 3.5 ms while a
   person acts and about 1 ms otherwise, the same tiles at rest (hydrogen_volume 2.13 acting, 1.03 waiting). In siphon
   (Stage 1235's table) it alternates: some 40 frames at 1.0 ms with 12 rectangles read by their own rays, then about
   130 at 2.9 ms with 3, rising over some ten frames (1.07, 1.20, 1.35, 1.69, 2.06, 2.69, 2.91) while nothing on the
   bench is changed or moved (PW: changed 0, moved 0). Not a hover's drawing (the shader draws none). Cause not found:
   the next look is a picture at a frame of each state (`pass_times.py --shots` on a play with shots there) and the
   screen pass's per-pixel work by tile.
3. **Corrections apart on motion** (hydrogen_volume 5.9 ms, molar_volume 6.3, dumas 9.0, waiting): Stage 1235's item.
