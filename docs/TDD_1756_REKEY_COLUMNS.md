# Stage 1756: a kept beam keeps the columns its rays passed

**Parked (the Judge, 2026-12-30).** A change's frames are not cheaper on the GPU: in the close view the sum went from 40.51
to 40.27 ms, which is noise; the apart pass rose 1.3 ms while 14 % fewer pixels were listed. The next steps, in order, are
in inbox/evidence/rekey_columns/paper_1756.md (the ledger, 2027-01-05). rekey.2 stays main's named failure.

TDD 1350 owed "B": in Le Chatelier's bath seen close, one tube's change on its own traces more pixels again than rekey.2's
8 % ceiling allows. It passed only because its average was taken together with the bath's cheap changes. The cause was the
rows: a kept beam kept only the rows of the screen its rays passed, so a change on a tube's rows traced again every pixel of
the bath on those rows, across the whole view. This stage keeps the columns as well (GAME_SPEC §12.3, the Stage 248 clause).

## The rule

- A beam's kept span is a `vec4`: rows (low, high) and columns (low, high). Each is taken at the crossings within the core
  of a body that something lies in (`span_through`). The rows come from `trace_level`, as before, and the columns from
  `trace_column`, in the same frame.
- A change's zone is also a `vec4`. A listed body's changed rows (lie 32/33) come with the columns of its rectangle on the
  screen, widened by 1 px on each side. The refractor's behind zone (lie 36/37) is packed on the CPU (`span_packed`), with
  the columns of the bodies whose zones changed.
- A beam is held when its content tag matches and it is apart from the zone, by rows or by columns, with the margins Stage
  248 already used: 1 px + 0.25 × the spread (`span_apart`). Each of a pixel's kept beams is held apart on its own
  (`beams_apart`); with the union of their boxes instead, the counts were identical.
- **Packing.** The record has no free lane, so a span keeps its two floats. Each float is `row16 × 256 + cell`:
  - `row16` is the row in 1/16 px from row −1024, clamped to 0..65535;
  - `cell` is the column in 8 px cells, clamped to 0..255.
  - The low edge is rounded down and the high edge up, so a packed span always contains the true one.
  - Packing is monotone and idempotent: pack(unpack(pack(s))) == pack(s), exactly in floats. The GPU's finishing pass and
    the CPU's parts union therefore agree bit for bit.
- **Width.** The pass is the screen's 1,920 × 1,080 layout at the pass scale, which is clamped to at most 1
  (`Ui::set_pass_scale`). A window 3,840 wide shows the same pass, scaled up. So 256 cells of 8 px (2,048 px) always cover
  it. A test holds this.
- **At a pan, zoom or carry.** A record stands only where its shape key, its pixel and where its rays flew are unchanged
  (Stage 518), that is, where its rays are as they were. Its columns are therefore as true as its rows. The carried bath's
  test holds O12 through this.

## What it gives (rekey.2, the C++ host)

| | main (with 1752) | Stage 1756 |
|---|---|---|
| one tube's change, traced again | 845 to 1,210 | 585 to 1,030 (before the guard's) |
| the dearest change alone (span and guard) | | 1,170 of 8,562 read, 13.7 % |
| one tube alone | | 9.4 % to 11.5 % |
| two tubes in one frame | | 10.9 % to 13.7 % |
| the bath's or the guard's changes | 0.2 % to 2.6 % | the same |
| the average over the run | | 17,402 of 231,174, 7.5 % (limit 8 %) |

rekey.2 keeps main's frames, limit and average check. It also prints each change alone, so the average is not taken for the
whole result. The count is the same on every machine: it comes from the C++ host, where each pixel is decided by its own
record whatever order the threads take them in, on the play's own frame clock (Stage 253), not on wall time. GitHub's
Linux runners give the same figures (the gate's rekey entry).

**Still owed** (the ledger, 2027-01-05, Artifact's): a single change still traces 8.8 % to 13.7 % of the pixels; 8 % is
wanted. A beam's box covers its rays' crossings across the whole bath. Rays seen through the bath cross its water from side
to side (rows 610 to 1,500), so a tube's change falls inside the box even when those rays never reach the tube. In the first
change, 404 of 585 traced pixels had boxes more than 300 px wide. The first step, before any record is widened: count on the
host the pixels whose rays truly cross the changed tube. That count is the least any span could trace. My estimate of 4.3 %
was made on paper and turned out wrong.

## Tests

- `rekey: at a change of what lies in a tube of Le Chatelier's bath seen close ... (Stage 248)` (`test_rekey.cpp`). Its
  checks are as on main, with each change printed alone. Its check that every traced pixel meets the zone now needs
  columns as well as rows.
- `rekey: a kept span's columns are said in 8 px cells, 256 of them, and the pass is never wider than the 1,920 px they
  hold, whatever the window (Stage 1756)`.
- `kept: Le Chatelier's bath carried sideways with its tubes and set down: at each change of what lies in a tube after,
  each kept beam is the beam traced afresh (O12) (Stage 1756)` (`test_kept.cpp`). Six changes after the carry: 898 traced
  again of 5,328 read, with O12 bit for bit at each.
- Every `rekey*` case (20) and every case in `test_kept.cpp` (10) passes.

## GPU

make pass-times, tubes play, 3 turns each, game closed; main 941b02a2b in a worktree of its own, then this branch. Settled 5.21 to
5.24 ms; close 40.51 to 40.27 (sum), 48.17 to 48.41 (mean), apart pass 14.85 to 16.12; carried 18.24 to 21.95 mean (not settled).

## Records

No picture moves: O12 holds bit for bit. The shader changed, so `make budgets` is run again.
