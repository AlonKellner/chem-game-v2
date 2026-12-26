# TDD 1597: a known-wrong row, the carried bottle's frame 308

GAME_SPEC §18 O50. The user's word (q1699, through the Inbox, 2026-12-26): "Approved, mark frame 308 known-wrong
with Screen as owner." Main's `carry_record` fails on one line: `carry across: O50 does not hold in 1 frames of a
straight move` (frame 308: 9 of 92 sampled pixels holes, 9.8 % against 8 %). Six attempts to mend it (Artifact's
five: the panel's slide held, its edge, sub-pixel edges, whole-pixel snapping, a group shift; Screen's: the backdrop
through a carried body as "over another") left frame 308 as it was: the bench's ruling seen through the moving
glass stands at O50's line over frames 302 to 310. The mend stays Stage 1578's, owned by Screen.

## The row, and nothing wider

- `tools/carry_record.py`, `KNOWN_WRONG["across"]`, in the plays `carried` and `carried_gpu`: frame 308 alone (the
  user's word, "mark frame 308"), the holes clause alone, at most 12 % (9 of 92 on the CPU, 10 of 92 on the GPU). A
  frame that breaks another clause as well, any other frame, a share past 12 %, another mark or play: failed as
  before. A run whose frames are not all told (`o50_frames` shorter than `o50`) is let off nothing.
- **The O50 line only.** Every figure of the row is held against its record as before. On the GPU that leaves two
  lines failing that the user's word does not cover: `across: hole_most 10, 6 recorded` and `jump_share 3.99, 2.96
  recorded` (main's GPU hold, q1706). They go to the user as their own question (the lead: Stage 779's scene); the
  self-test holds both, from copies of the across rows as they stood at the user's decision, so this row is never read as letting the GPU's record pass.
- The study tells each frame O50 fails in: `TearMarks::Mark::o50_frames` (frame, EVERY clause it breaks joined by
  "+", the holes' share where they are one), written in the record's row as `"o50_frames": [[308, "hole", 9.78]]`
  (only where `o50` > 0, so no kept record's row changes).
- `native/tests/known_wrongs.json`: the row `carry_across_o50_308`, owner Screen, the user's word, until Stage 1578.
  `tools/known_wrongs.py` reads a tool's own rows (`TOOL_SITES`), and its ctest reads `tools/carry_record.py`
  (label), so a row added there is checked anew.
- Review (Opus 5.6, dfe3d1b84) mended: the GPU claim made exact, the self-test on copies of the across rows as they stood at the user's decision, the ctest label,
  frame 308 alone (it read 302 to 310), every clause recorded.

## Tests

- `carry_record.py --self-test`: across's holes at 308 (9.78 %) let be; frame 307, 12.5 %, a ghost frame, holes and
  the torn share together, one frame outside among them, frames not all told, another mark or play: each still fails;
  on copies of the across rows as they stood at the user's decision, the CPU's run passes, the GPU's O50 line is let be and its hole_most and jump_share still fail.
- `known_wrongs.py --self-test`: a tool's rows found in its KNOWN_WRONG dict alone; `--check`: the row and its site.
- test_tear.cpp (Stage 578's record case): the row of a mark O50 failed in carries its frames; and Stage 1597's own
  case: a frame of holes alone is told "hole", holes with the torn share "hole+share", ghosts with holes
  "ghost+hole", each with the holes' share.
- carry_record on the runners: passes with the row (only across's 308 was failing).

## Records

None moves: `carried.json` is not written; the study's record gains `o50_frames` only in a row O50 failed in.
