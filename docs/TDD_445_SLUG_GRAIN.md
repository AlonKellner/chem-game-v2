# TDD 445: a tube's slug's end drawn to a 16th of a pixel

Stage 445 (GAME_SPEC §12.3, "A pixel's history"; the 8 ms frame, the user's goal of 2026-12-08). After Stages 431, 434
and 440, the heaviest waiting marks left in the census's GPU group were thermometer's (10.2 to 10.8 ms governed, TDD
434), ammine's (about 10.3) and fizz's (9.1 to 10.0). This stage takes thermometer's.

## 1. Where thermometer's waiting work goes

`chem_tool study retrace --experiment thermometer --seconds 40` (every 8th pixel, the lean pass first, single
precision), on Stage 440's branch: the waiting mark, 3,205 frames, takes **1,088 corrections a frame**, traces 22.2
beams again (all for rows: some 8.7 rows changed) and starts 13.7 histories again.

A map of the corrections by pixel (a temporary readout in the study, not kept) puts nearly all of them on **88 sampled
pixels, 50 of which take 99 %**: two patches, the ice bath's (x 772 to 852, y 460 to 604) and the hot bath's (x 1020
to 1092, y 564 to 636), the thermometer stood in each in turn. Each of those pixels takes some 50 corrections at every
frame of the waiting, and its beam is traced again in 70 % of the frames.

The rows that change are the thermometer's: its tube's rings (bodies 2, 3, 29 to 31, its glass 7 pixels wide) change
their content in 1,237 of 1,603 frames, and the bands that carry their slugs' ends along the path (sets 2, 4, 20, 22,
24) with them. The thermometer's column is a tube's slug (Stage 96, Stage 100's liquid in glass), its end drawn to a
64th of a pixel along the path; it creeps in its bath some 1/128 of a pixel a frame, and so crosses a 64th every other
frame.

A tally of why those histories started again (a temporary counter in the source's step, CPU builds only), and one
pixel followed (820, 564) frame by frame:

- The pixel's beam parts (its rays do not all go one way: the beaker's water and its walls bend and reflect them), and
  in every frame the column's end moves, its beam is traced again and its rays come out moved: a branch of it meets
  the column's end. Its estimate came out the same, bit for bit; what its corrections found beyond it was some 3.5 on
  the eye metric.
- So Stage 377's rule (rays as they were) does not keep it, and Stage 440's halves it: 128 points to 64, every other
  frame. It never settles: every frame it asks its fresh points again (64), and their corrections.

(The tally's other half, histories "started again" with an estimate of nothing, was the lean pass's step that missed
and was thrown away: an artifact of counting in the step, not a cause.)

## 2. The change

`optics_scene.cpp`: a tube's slugs' ends are drawn to a **16th of a pixel** along the path, not a 64th. A front that
creeps is drawn anew a quarter as often; a front that moves fast (a pour along a tube) is drawn anew at every frame as
before. A drawn end is at most a 32nd of a pixel from where the lab has it: a pixel's coverage of the end off by a
32nd, which on the eye metric needs a contrast over 256 to be visible (8).

Nothing else changes: the vessel's grain (what lies in a vessel, Stage 33, a 64th) is not this one (a temporary
switch on it moved thermometer's work by under 1 %).

## 3. What it spares

### 3.1 On the CPU

The retrace study, thermometer, with the slugs' grain a temporary switch:

| the grain | waiting: corrections a frame | beams traced again | histories started again | acting: corrections |
|---|---|---|---|---|
| a 64th (as before) | 1,087.8 | 22.2 | 13.7 | 209.8 |
| **a 16th** | **392.9** | **7.6** | **1.0** | 191.7 |
| a 4th (not taken) | 121.8 | 2.4 | 0.2 | 187.4 |

At a 16th the thermometer's rings change in 420 of the waiting's frames, not 1,237.

(Every experiment, both grains, on the runners: §3.3.)

### 3.2 The pictures, and the truth

`chem_tool study pass --build single` on the thermometer's census play (three marks), a 16th against a 64th:

| mark | pixels not the same bits | over 1 | visible | the worst |
|---|---|---|---|---|
| the opening | 0 | 0 | 0 | 0 |
| acting | 35 | 6 | 2 | 97.4 at (1084, 564) |
| waiting | 277 | 22 | 0 | 5.6 at (1028, 564) |

Judged by the truth (`--truth`, each run against the other's dump, each grain's scene its own truth: the same
numbers both ways):

| mark | of those over 1, nearer a 16th's / a 64th's | from the truth: a 16th | a 64th |
|---|---|---|---|
| acting | 5 / 1 | 13.5 (0 visible) | 143.3 (2 visible) |
| waiting | 20 / 2 | 31.2 (0 visible) | 64.5 (0 visible) |

The two visible pixels are a 64th's: histories started again shortly before the mark's frame, not yet what the
truth is. The study's own plays with tubes (tubing, free) are the same bits: no slug creeps in them.

### 3.3 Every experiment

(to come: the runners' retrace study, both grains)

### 3.4 On the GPU

(to come)

## 4. Tests

- `test_rekey.cpp`, "rekey: a tube's slug's end is drawn to a 16th of a pixel ... (thermometer's, Stage 445)": the
  census's play to thermometer's waiting, 600 frames: the frames in which a section's slugs' ends changed are at most
  a third (299 of 599 before, on this Mac; 160 now: early in the waiting the column creeps faster), and some (it
  creeps).

## 5. Records

(to come: the gate's goldens)

## 6. Open

## 7. Phases

| Phase | What | State |
|---|---|---|
| 445.1 | Where thermometer's waiting corrections go (a map by pixel, the restarts' reasons, one pixel followed) | done (§1) |
| 445.2 | The slugs' grain by a temporary switch; the pictures against the truth; the test | done (§2, §3.1, §3.2, §4) |
| 445.3 | Every experiment on the runners; the GPU turn about; the gate; the look | in progress |
