# TDD 570: a vessel's rings kept, not cut every frame

Stage 570 (GAME_SPEC §19; R-GPU-5, T-GPU-5). Boiling points of mixtures missed 30 % of a 120 Hz display's refreshes
while it boiled, from 2 to 5 % the day before: what slowed it, and the fix, the same to the bit.

| Phase | What | Status |
|---|---|---|
| 570.1 | The stage that slowed it, by halves (§1) | Done |
| 570.2 | Where the time went, sampled in the game (§2) | Done |
| 570.3 | A shape's rings cut once and kept (§3) | Built |
| 570.4 | Timed in the game (§4) | Done |
| 570.5 | The user's look and sign-off | Awaiting |

## 1. Stage 441

TDD 559 §6 left it open: with the display waited for (`make census PACED=1`), mixtures missed 30 % of its refreshes
while it boiled. Played on main before Stage 441 (17d848f9c) and after it (732e99b90), two turns each:

| Mixtures, waiting on the lab | Before 441 | After 441 |
|---|---|---|
| Refreshes missed | 4.63 %, 2.42 % | 32.04 %, 28.90 % |
| Half seconds that stutter | 13, 8 of 73 | 54, 49 of 73 |
| Composing a frame (the processor) | 2.64 ms | 5.33 ms |

The rest of a frame on the processor did not move (the game 0.09 ms, sent 0.05, painted 0.38). Nor did the GPU's: Stage
441's drawn beads (`coat_seen`) stubbed out of the pass saved 0.11 to 0.19 ms of 6.4 (`make pass-times STUB=coat_seen`).
The frame is the processor's part and the passes one after the other, so 2.7 ms more composing took it from about 9 ms
to about 11.6.

## 2. Where it went

`chem_tool study compose` plays a person's play and stops at its last gesture, before the boil. So the game itself was
sampled while it boiled: the paced census play in a quiet Godot, macOS's `sample` on its process for 20 s, 85 s into the
play. Of the frames' time on the main thread (5,246 samples in `Ui::optics`):

| | Samples | Share |
|---|---|---|
| `walls::rings_of` (a vessel's wall cut into rings, from its shape) | 2,263 | 43 % |
| `cloud::make` (the steam over each boiling tube) | 1,300 | 25 % |
| `read_probes` (the colour reader's point, traced on the processor) | 942 | 18 % |
| `optics_compose`, `contents::lying`, `coat::of` and the rest | 741 | 14 % |

Stage 441 draws dew as a texture on each face of a vessel that holds any (`lab/coat.hpp`): every frame, for each species and
each face, `coat::of` is handed the vessel's rings, and `print::deposit` (a coat drawn as strokes) too. Both were handed
`walls::rings_of(*g)`, which integrates the shape over every ring at 16 slices (`radius_on`, `s_at`). A boiling mixture's
tubes all carry dew, inside and out.

The clouds are Stage 559's (landed with it: a tenth to a quarter less); the colour reader's point is older than 441.

## 3. The rings kept

`walls::rings_kept(vessel)` cuts a shape's rings once and keeps them for the thread, keyed by the shape: `glass::find`'s
shapes live as long as the program. Composing reads it for a coat and a deposit, and the optics scene's own copy
(`rings_cut`, kept the same way since Stage 53) is now the same table. The rings are the same numbers, so nothing drawn
moves: the class A gate (`pass_digest`) and every session's digest stand.

Test: `walls: a shape's rings are cut once and kept, the same as cut again, for every shape (Stage 570)`.

## 4. Timed

<!-- filled from build/ab570's runs -->

## 5. Open

- The colour reader's point traced on the processor every time it reads (18 % of the boil's composing).
- The rays' budget and the level of detail held together (TDD 559 §5, §6): the next stage.
