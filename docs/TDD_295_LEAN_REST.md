# TDD 295: the rest of L4, measured and not built

GAME_SPEC §12.3; the roadmap's T-REN-LEAN-4, its second and last part (R-GPU-5). **Findings only: no code changes.**
Every digest, record, session and budget is as it was.

Stage 287 left two items of L4 for after Stage 281:

- **A pixel's path once a frame**, not once in each pass that reads the pixel.
- **One "what a body does at a wavelength"** in place of four (`shade_layer`, `body_does`, `slot_does`,
  `relay_through`).

Both were measured first. Neither has anything to gain, so neither is built. This document records why, so neither is
tried again without new evidence.

## 1. A pixel's path once a frame

**Where the path is found more than once.** `path_of` reads what a pixel looks through: the bodies of its square of
the screen, each one's layer, its key. On the GPU it runs:

- once per pixel in the screen's, lean and full passes;
- once per corner in the corners' pass (at the corner's own point, not a pixel's);
- **once per part in the parts' pass** (`OPTICS_CORRECTION_PASS`, `optics_compute.cpp`). A part carries only its
  pixel's place (`v3`), so each part finds its pixel's path again.

The parts' pass is the one where this repeats most. At the stood tubes seen close, about 85,000 parts a frame come
from some 46,600 listed pixels (Stage 287 measured 250,000 before Stage 290's fitted view). The CPU's frames already
keep each part's whole path (`PartApart::q`, `optics_pixel_host.inc`). The GPU could do the same: each pending
pixel's path stored once beside its parts (about 14 vec4s a pixel, some 15 MB for 65,536 pending pixels), read by
its parts in place of `path_of`.

**How it was measured.** The per-pixel source was given a `path_of` that finds the path twice in the parts' and
corners' passes, against main's source, turn about through one extension (`make pass-times PLAY=data/plays/tubes.json
BASE=HEAD`, three turns each, waited, the governor off). What the second finding costs is what finding it once would
save, at most.

The first run kept the first result behind a select, which a compiler may turn into a branch and so drop the unused
call (Stage 253's "twice" bits share this weakness). The second run folded every field the path always sets into the
kept result's backdrop, by a term always far under it, so neither call can be dropped. Compiled off the GPU, the parts'
and corners' passes were then each some 8,000 instructions larger written out: both calls were there.

**Results**, the tubes close (ms a frame, a mark's median; GPU, M3 Pro):

| Run | Pass | Main's source | Path twice |
|---|---|---|---|
| 1 (select) | parts' pass | 14.69 | 14.59 |
| 1 (select) | corners | 0.55 | 0.56 |
| 2 (both kept) | parts' pass | 14.29 | 14.40 |
| 2 (both kept) | corners | 0.53 | 0.54 |
| 2 (both kept) | all passes | 47.69 (47.67 to 49.04) | 49.05 (47.48 to 49.61), the turns overlap |

Every other mark of the play overlaps too: settled, zoom, whole, carried, set down, restart.

**One `path_of` per part costs about 0.1 ms of a 48 ms frame.** Storing the path would save at most that. Reading
14 vec4s back per part (85,000 parts, 19 MB a frame) costs something of its own. Not built.

The frame is its rays: at this mark the full pass is about 24 ms and the parts' pass 14, nearly all of it tracing
(Stage 272: tracing is 55 to 90 % of a heavy mark's passes). Stage 253 found the same for the full pass (`LAB_TWICE`
bit 8, `path_of` twice: nothing measurable).

## 2. One "what a body does at a wavelength"

**What the four are.**

- `body_does`: the formula itself. What one body does to the light behind it, `a` times it plus `b`: its liquid,
  haze, solid, glow and wall; its surfaces' pass; the room shown by what they turn away; its mirror; its emission by
  heat.
- `slot_does`: a traced ray's body; it already calls `body_does`.
- The beam's own reading of its bodies (`beam_shade`'s loop): it already calls `body_does`.
- `shade_layer`: a flat pixel's layer. It wrote the same formula out again, without the surfaces' terms.
- `relay_through`: a sensor's display. It needs only what passes (`a`), multiplied in another order.

So there are not four copies of the same work, but two of one formula. They are called in different places for
different pixels, and none repeats another's work.

**Built and measured, not kept.** `shade_layer` was made to call `body_does` (its surfaces passing all the light, no
mirror, no glass taking any in). The wall's `exp` was moved into the branch that still needs it, so it is not
computed twice.

- `make pass-ab BASE=HEAD`: **the same bits** at all 228 marks of the study's 13 plays, in double and in single
  precision. The CPU's work was 1.0000 of main's. A first cut that kept the wall's `exp` outside was 1.002 overall
  and 1.015 in the room's view.
- Compiled off the GPU (`tools/pass_compile.py --print`): every pass is about 50 instructions smaller. Written out as
  the device meets it, though, the screen's pass grows 0.8 % (435,923 to 439,315). The pixel's step grows by 144
  (539,950 to 540,094) and the relay's by 48. `shade_layer` is written out at four places, and `body_does` brings
  its surfaces', mirror's and room's terms, zero here, to each.

One formula in place of two, for a compiled pass slightly larger and no frame gained (Stage 272: what a frame
runs is what it pays for, and these run the same operations). The user chose to keep the source as it is
(2026-12-08). The patch is not in the repository; it is a dozen lines and can be written again from this section.

`relay_through` was not merged: it multiplies its layers' transmissions in another order than `body_does`, so
merging it would change the relay filter's bits (class B of the track) for nothing.

## 3. What is left of T-REN-LEAN

**L4 is complete.** Its first part (Stage 287) found a layer's place once for the bands read there, and gave the
parts' lists the room a frame asks. This second part finds nothing more to do once.

The heavy marks are their rays, and what would shorten them changes what is traced:

- fewer meetings per ray (TDD 33: 32 against 12 is a quarter of a frame);
- inner reflections deferred while a pixel moves.

Both are class C of the track (the picture changes): the user's to open. L5 (passes and variants, decided by the
numbers) is still open.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 295.1 | A pixel's path twice in the parts' and corners' passes, against main, on the GPU (two runs, the second with both calls kept) | measured (§1): 0.1 ms of 48 |
| 295.2 | `shade_layer` through `body_does`: the same bits and work on the CPU, the passes' compiled sizes | measured (§2), not kept |
| 295.3 | The roadmap's row and this document: L4 complete | done |
| 295.4 | The user's sign-off | signed off by the user (2026-12-08, "Sign off and land 295") |

## 5. Tests

None added: nothing in the source changes.

- Read on the way: the CPU's parts begin as the GPU's do. In the fresh mode (Stage 242) each part calls its pixel's
  `path_of` (`at(x, y)`), so it reads the same wall table and range as the GPU's parts pass. Taken out for a moment,
  the existing O37 case fails at 1x (`test_apart.cpp`, its first case), so it holds this already.
- `make pass-ab`, `tools/pass_compile.py` and `tools/check_shader_budget.py` were run on the change of §2 before it
  was dropped.
