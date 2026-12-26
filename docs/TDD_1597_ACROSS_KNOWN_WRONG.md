# TDD 1597: a known-wrong row, the carried bottle's frame 308

GAME_SPEC §18 O50. The user's word (q1699, through the Inbox, 2026-12-26): "Approved, mark frame 308 known-wrong
with Screen as owner." Main's `carry_record` fails on one line: `carry across: O50 does not hold in 1 frames of a
straight move` (frame 308: 9 of 92 sampled pixels holes, 9.8 % against 8 %). Six attempts to mend it (Artifact's
five: the panel's slide held, its edge, sub-pixel edges, whole-pixel snapping, a group shift; Screen's: the backdrop
through a carried body as "over another") left frame 308 as it was: the bench's ruling seen through the moving
glass stands at O50's line over frames 302 to 310. The mend stays Stage 1578's, owned by Screen.

## The row, and nothing wider

- `tools/carry_record.py`, `KNOWN_WRONG["across"]`, in the plays `carried` and `carried_gpu` (main's GPU hold at
  ad435623d failed on the same frame and clause: 10 of 92, 10.9 %): the holes clause, frames 302 to 310, at most 12 % a frame. A
  frame outside them, another clause (ghosts, the torn share), a share past 12 %, another mark: failed as before. A
  run whose frames are not all told (`o50_frames` shorter than `o50`) is let off nothing. The turned marks (pour,
  upright) keep their rule; every other check is unchanged.
- The study tells each frame O50 fails in: `TearMarks::Mark::o50_frames` (frame, clause, share), written in the
  record's row as `"o50_frames": [[308, "hole", 9.78]]` (only where `o50` > 0, so no kept record's row changes).
- `native/tests/known_wrongs.json`: the row `carry_across_o50_308`, owner Screen, the user's word, until Stage 1578.
  `tools/known_wrongs.py` reads a tool's own rows (`TOOL_SITES`: `carry_record.py`'s `KNOWN_WRONG`), so the
  registry and the ledger (`tools/errors.py`) hold it like a test's.

## Tests

- `carry_record.py --self-test`: across's holes at 308 (9.78 %) and at 302 and 310 let be; frame 311, 12.5 %, a
  ghost frame, one frame outside among them, frames not all told, another mark: each still fails.
- `known_wrongs.py --self-test`: a tool's rows found in its KNOWN_WRONG dict alone; `--check`: the row and its site.
- test_tear.cpp (Stage 578's record case): the row of a mark O50 failed in carries its frames.
- carry_record on the runners: passes with the row (only across's 308 was failing).

## Records

None moves: `carried.json` is not written; the study's record gains `o50_frames` only in a row O50 failed in.
