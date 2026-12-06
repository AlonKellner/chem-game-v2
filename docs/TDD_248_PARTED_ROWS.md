# TDD 248: What re-keys the close-up, and the rows a parted beam passes (Stage 248)

GAME_SPEC §12.3 (A kept beam whose rays part keeps the rows they pass), §18 (O12). The roadmap's T-GPU-4 (Le
Chatelier's bath seen close: its re-keyed frames, left by Stage 221). The user, 2026-12-06: "Proceed with your
recommendation" (the re-keyed frames, profiled first); after §3, "Trace beams across lanes (Recommended)": a stage of
its own, after this one.

**The picture does not move**: a beam held where it was traced before is taken as traced (§2), and the picture with
beams kept is, value for value, the picture with none kept (`test_kept.cpp`, as before). Every digest, record and
session as it was.

## 1. What re-keys the bath seen close

At the close mark (`data/plays/tubes.json`; the bath zoomed 1.25⁸; GPU, M3 Pro, ungoverned at the floor's budget), 40
of 360 frames cost some 62 ms: the lean pass leaves some 25,600 pixels and the full pass traces their beams again
(41 ms). `test_rekey.cpp` (`LAB_REKEY_STUDY`) makes the scene frame by frame through the same play:

- **No shape tag moves.** A content tag moves in 39 of 360 frames: the levels of the bath and of its three tubes
  falling by a hair (the surface's own lie by 4.5 µm, under a tenth of a screen row at that zoom; its row, a 64th
  of a pixel, every few such steps), each changing what lies there on some 13 rows (the meniscus).
- **But the pixels traced again lie on every row of the bath** (`LAB_REKEY_PIXELS=4`: 1,607 of 9,676 sampled, a sixth,
  spread evenly). Each was traced because a change was on rows its rays pass (`OPTICS_KEEP_HOOK`, the study's), and
  each such record said its rays passed **every row**: a beam whose rays part was kept with the rows ±10³⁰ (Stages
  29 to 33), since what its corrections found came by other ways than its corner rays.

## 2. The rows a parted beam passes

- **A correction's ray says the rows it passed** (`correction_span`, a per-thread global: `beam_correction` takes each
  ray's in). After a beam's moving read they are taken into its record's rows (vec4 22's x and y): inline, the beam's
  record (`beam_record`: read, or kept now); put apart (Stage 221), the parts pass writes each correction's rows into
  its job (`v5.xy`) and the finishing pass takes them into the record; on the CPU, `parts_finished`.
- **A beam whose rays part is kept with its corner rays' rows** (`keep_beam`: `b.span` for every beam, as one whose
  rays go one way). A record traced over while it held (with nothing read from it: the same beam) keeps the rows it
  had gathered (`record_held`).
- **Held through a change of what lies elsewhere, it is taken as traced** (`parted_moved`): its history starts again
  and its first corrections wait (`beam_deferred`), as when it was traced: the same picture, value for value; only its
  tracing is spared. (Its history could be kept: a change of the picture, for another stage and the user's approval.)

**O12** now holds the rows kept to contain the rows the beam's rays pass now (everything else value for value), and
fires where a record's rows are said narrower than its rays' (`corrupt_walls` 2).

## 3. Measured

CPU (`test_rekey.cpp`, every 8th pixel over the bath's rectangles, 40 frames past the close mark): at the frames a level
changed, 275 of 7,206 pixels read were traced again (3.8%; some 17% before). Every one was traced for a change on rows
its rays pass.

GPU (`wip/stage-248/ab.sh`: main and this branch back to back, ms a frame at the close mark):

| | pixels listed (with groups) | full pass | the frame's passes | the mark's frame |
|---|---|---|---|---|
| main, the re-keyed frames (40) | 25,620 | 41.4 | 62.5 | |
| this stage, the re-keyed frames | 8,010 | 36.7 | 55.9 | |
| main, every frame | | 11.7 | 29.7 | 41.2 |
| this stage, every frame | | 10.9 | 26.6 | 38.0 |

Two thirds fewer pixels traced, a ninth off the pass: as Stage 221 found for the reading, a small full pass costs
what its slowest pixels cost, each traced by one lane alone. The traced pixels' time is spread, not a few pixels'
(on a CPU core: the slowest 251 µs, the 10th 205, the 100th 108). Hence the next stage: a beam's tracing across
lanes.

## 4. Invariants and tests

- **O12** (`check_O12`, `kept_fresh`): the rows kept contain the rows traced; the rest value for value. Self-test: a
  record's rows narrowed to a row past its rays' (`test_kept.cpp`).
- `test_kept.cpp`'s picture with beams kept against none kept, value for value: as before (it caught a record traced
  over while it held losing its rows: `record_held`).
- `test_rekey.cpp`: at a change of what lies in a tube of the bath seen close, at most 8% of the pixels read are
  traced again (3.8%), and each for a change on rows its rays pass.
- O37 and O36 as they were; the shader's budget written again (§5).

## 5. The shader's budget

`tools/shader_budget.json`: code lines 6,628 → 6,658, per-thread globals 35 → 36 (`correction_span`), `step_pixel`
written out 292,656 → 292,688.

## 6. Open

- **A beam's tracing across lanes**: the next stage (the user's choice).
- **The rows are one range for all the bodies a ray meets**: a ray through the bath that passes the rows of a tube's
  meniscus outside the tube is traced again at the tube's change (the rows that remain beside the tubes' surfaces).
- **A parted beam's history kept** where it is held (it is valid: nothing its rays passed changed): fewer restarts, a
  change of the picture.

## 7. Phases

| Phase | What | State |
|---|---|---|
| 1 | The study: what re-keys the close-up (`test_rekey.cpp`, `OPTICS_KEEP_HOOK`) | done |
| 2 | A parted beam's rows, its corrections' taken in; held as traced; O12 and its self-test | done |
| 3 | Measured on the CPU and the GPU | done |
| 4 | The user's sign-off | done (2026-12-06) |
