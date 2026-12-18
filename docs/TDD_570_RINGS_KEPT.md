# TDD 570: a vessel's rings kept, not cut every frame

Stage 570 (GAME_SPEC §19; R-GPU-5, T-GPU-5). Boiling points of mixtures missed 30 % of a 120 Hz display's refreshes
while it boiled, from 2 to 5 % the day before: what slowed it. The processor's half is mended here, the same to the bit;
the GPU's half is found and left Open, for the next stage.

| Phase | What | Status |
|---|---|---|
| 570.1 | The stage that slowed it, by halves (§1) | Done |
| 570.2 | The processor's part, sampled in the game (§2) | Done |
| 570.3 | A shape's rings cut once and kept (§3) | Built, timed |
| 570.4 | The GPU's part: what a growing coat costs (§4) | Found, Open |
| 570.5 | The user's look and sign-off | Signed off (2026-12-18) |

## 1. Stage 441

TDD 559 §6 left it open: with the display waited for (`make census PACED=1`), mixtures missed 30 % of its refreshes
while it boiled. Played on main before Stage 441 (17d848f9c) and after it (732e99b90), two turns each:

| Mixtures, waiting on the lab | Before 441 | After 441 |
|---|---|---|
| Refreshes missed | 4.63 %, 2.42 % | 32.04 %, 28.90 % |
| Half seconds that stutter | 13, 8 of 73 | 54, 49 of 73 |
| A frame | 8.74 ms | 12.26 ms |
| Composing a frame (the processor) | 2.64 ms | 5.33 ms |

The rest of a frame on the processor did not move (the game 0.09 ms, sent 0.05, painted 0.38). Stage 441 draws a
vessel's dew as a texture on each face of its glass (`lab/coat.hpp`); a boiling mixture's tubes carry dew inside and out.

## 2. The processor's part

`chem_tool study compose` plays a person's play and stops at its last gesture, before the boil. So the game itself was
sampled while it boiled: the paced census play in a quiet Godot, macOS's `sample` on the Godot process for 20 s, 85 s into
the play. Of the frames' time on the main thread (5,246 samples in `Ui::optics`):

| | Samples | Share |
|---|---|---|
| `walls::rings_of` (a vessel's wall cut into rings, from its shape) | 2,263 | 43 % |
| `cloud::make` (the steam over each boiling tube) | 1,300 | 25 % |
| `read_probes` (the colour reader's point, traced on the processor) | 942 | 18 % |
| `optics_compose`, `contents::lying`, `coat::of` and the rest | 741 | 14 % |

Every frame, for each species and each face, the coat was handed `walls::rings_of(*g)`, as was `print::deposit` (a coat
drawn as strokes): it integrates the shape over every ring at 16 slices (`radius_on`, `s_at`). The clouds are Stage 559's
(it landed with a tenth to a quarter less); the colour reader's point is older than 441, read within its own millisecond
until it settles, and what it looks through changes at every step of a boil.

## 3. The rings kept

`walls::rings_kept(vessel)` cuts a shape's rings once and keeps them for the thread, keyed by the shape: `glass::find`'s
shapes live as long as the program. Composing reads it for a coat and a deposit, and the optics scene's own copy
(`rings_cut`, kept the same way since Stage 53) is now the same table. The rings are the same numbers, so nothing drawn
moves: the class A gate (`pass_digest`) and every session's digest stand.

Test: `walls: a shape's rings are cut once and kept, the same as cut again, for every shape (Stage 570)`.

Mixtures while it boils, main (732e99b90) against the stage on it, two turns each, the display waited for:

| | Main | The stage |
|---|---|---|
| Composing a frame | 5.43, 5.35 ms | 2.81, 2.84 ms |
| Frames whose processor's part is over 8.33 ms | 592, 579 of 4,350 | 240, 243 |
| A frame | 12.14, 11.75 ms | 11.87, 11.80 ms |
| Refreshes missed | 31.36 %, 29.08 % | 29.78 %, 29.38 % |

The processor's part is back where it was before 441, and the frame is not: since 441 the GPU's part alone is over the
budget (§4).

## 4. The GPU's part: a coat that grows

Each run below is one paced play of mixtures with a temporary switch in composing (none of it kept):

| While it boils | Refreshes missed | A frame |
|---|---|---|
| As it is | 32.77 % | 12.40 ms |
| No coat drawn | 3.85 % | 8.67 ms |
| Each coat as it was first drawn, all of it | 4.31 % | 8.71 ms |
| Each coat's rings as they were first drawn, the rest as it is | 3.18 % | |
| Each coat's liquid's edge as it was, the rest as it is | 29.00 % | |
| A mist's rings (drops under half a pixel) held whatever their light | 31.18 % | |
| A coat's rings taken up at most every 17 frames or so | 28.11 % | |

So it is the rings that grow, not the coat drawn: drawing it costs nothing (Stage 441's `coat_seen` stubbed out of the
pass, 0.11 to 0.19 ms), and its head (index, angle, the share it may cover) never changed in 4,870 frames. Counted in the
game: each of the six coats had a ring told apart from what it was (Stage 518's hold: a drop's radius by 1 % and a 16th of
a pixel, a share by 1 %, a mist by the cube root of its light by 1/200) on some 300 of 4,470 frames; 2,600 changes in the
boil, each a zone of some 40 rows (`coat::changed`, by Stage 553's rule). 380,000 of 460,000 rings compared were mist.

The passes, the governor off and the host's budget of rays (`make pass-times --with LAB_TEMP_COAT=3`, one turn):

| Waiting, ms a frame | screen | corners | lean | full | apart | meter | sum | pixels listed |
|---|---|---|---|---|---|---|---|---|
| As it is | 3.71 | 0.21 | 3.61 | 3.01 | 9.65 | 0.47 | 17.50 | 2,188 |
| The rings as first drawn | 1.87 | 0.21 | 0.85 | 0.39 | 1.14 | 0.49 | 7.36 | 587 |

The tubes stand in a bath: a pixel whose rays cross a changed ring is traced again through its group, read in parts
apart, the dearest tracing there is. A ring changing somewhere every third frame keeps some 1,600 pixels a frame in that.
Fewer changes did not help (a mist held, a coat taken up less often): only a coat that stands brings the frame back.

## 5. Open

- **A growing coat traces again what crosses it (§4), the next stage.** (Stage 577: on main with Stage 568, mixtures misses 8 to
  10 % while it boils, and a coat taken up together gained nothing more: TDD 577.) Two ways, both the renderer's: a mist's change
  (its drops under half a pixel turn no ray: `coat_drops` gives no `tx`, `ty`) re-coloured where its rays are kept, not
  traced again; and a coat's growth taken up by the screen in turns, as Stage 564 takes up a slight move.
- The colour reader's point traced on the processor every time it reads (18 % of the boil's composing).
- The rays' budget and the level of detail held together (TDD 559 §5, §6).
- Dew and the cold finger are not in the census (no person run in `data/times.json`): not timed here.
