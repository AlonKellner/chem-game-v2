# Stage 702: the meniscus stripe

A coloured liquid seen close showed a stripe of yellow at its surface: 3 to 4 rows of it at 2.4x, in dichromate, at
rest and moving alike. Stage 649 found its cause (`docs/TDD_649_THE_STRIPE.md` §5) and the user gave it a stage of its
own (request 90). GAME_SPEC §12.3, "The limits the picture is drawn with".

## 1. The cause

Seen from a little below, the liquid's surface turns the rays under it back whole (total internal reflection). The
game's limits on a ray (Stage 465, the user's choice of 2026-12-14) allow it no turn back (`LAB_TRACE_TURNS=0`) and
four meetings of a body (`LAB_TRACE_MOST=4`). A ray cut by either "goes on as it is": it keeps only the chord it has
crossed, the thin layer from the glass to the surface, so it comes out the colour of thin dichromate, yellow. The truth
turns it back down through the liquid, and it comes out orange, its edge pink.

## 2. The choice (inbox question 189)

A) Allow one turn: it costs nothing measurable (the whole room 2.97 -> 2.99 ms, the beaker held close 2.69 -> 2.72 ms;
`make pass-times`, three turns each), but only half mends it: a thinner stripe, still yellow, with dark specks. B) Finish
a ray cut at the limit: take the turn and the chord after it through the liquid, then end. C) Both. The inbox, on the
user's behalf: **B**, held to the picture with no limit at the surface; the limits the user chose stay.

## 3. What changes (`native/game/shader/optics_pixel.glsl`, `trace_one` and `trace_group`)

- **A ray turned back once more than allowed** (each of the four `turned > TRACE_TURNS` places) takes the turn and is
  marked cut; the ray's way when cut is kept.
- **A ray that has met all the surfaces allowed while it is in the liquid** (the loop's head; in a group, any member's
  medium the liquid) is marked cut and given one more meeting.
- **A cut ray ends at the next place it meets** (each `r.meetings` step), the chord to it counted in its passage through
  the liquid (`r.chord`, what the liquid's colour is read by); from there it goes on **as it was when cut**, toward the
  wall, as the old rule sent it. (Ended on its turned way it went toward the eye and found nothing: black specks.)
- The loops take one step more (`+ 1`), so the cut ray's last chord is never refused by the loop's count.

**Only under the truth's limits** (`TRACE_CUTS`: fewer than four turns or sixteen meetings, the game's). At the truth's
own (the CPU's frames, `make run FULL=1`, O4) a ray at a limit goes on as it is, as the truth's does (`optics_trace.cpp`,
`MEETINGS_MOST`, `TURNS_MOST`). The first gate (run 51058062711) failed O9 there: with the cut at every limit the pass's
rays went another way than the truth's (reflection.2 and .14, stream.1, .6 and .7, next_body.8, ui.44, surface_optics.2,
tubing.8; 147 of 4,416 rays in one). Giving the truth the cut too was tried and left tubing worse (its tubes are traced
by the truth's group, the pass's by `trace_passage`, which has no cut); the cut is a mend of the game's limits, so it is
theirs alone, and at the truth's limits nothing of the pass moves.

## 4. Measured

The beaker of dichromate held 2.4x closer (`data/plays/meniscus.json`, from `carried.json`), on the GPU (M3 Pro):
`build/s702/stripe_main_702_truth.png`, left main under the game's limits, middle 702, right the picture with no limit.
The stripe is gone; the surface is a thin pink and orange edge, as the truth's.

One column (x 880), rows 507 to 512, linear RGB, the CPU's frames (`chem_tool study pass --limits`):

| Row | no limit | main, the game's limits | 702, the game's limits |
|---|---|---|---|
| 508 | 0.74, 0.47, 0.19 | 0.58, 0.58, 0.43 | 0.64, 0.32, 0.26 |
| 509 | 0.76, 0.36, 0.29 | 0.47, 0.45, 0.17 | 0.48, 0.16, 0.13 |
| 510 | 0.79, 0.19, 0.20 | 0.76, 0.63, 0.04 | 0.74, 0.11, 0.05 |
| 511 | 0.67, 0.13, 0.06 | 0.82, 0.57, 0.01 | 0.71, 0.10, 0.05 |
| 512 | 0.72, 0.07, 0.02 | 0.90, 0.44, 0.00 | 0.64, 0.06, 0.01 |

The surface's ten rows (2000 pixels): visibly off the frames with none, main 660, 702 414 (the whole close mark: 1051
and 806; the picture with none itself is 47 and 510 off the truth). Of 702's, the turns and meetings alone leave 206 and
the other three limits 226: what is left is brightness (row 509 darker), not hue. Yellower than the frames with none
(green over red by more than 0.25): **main 601, 702 36**.

Cost (`make pass-times`, the meniscus play, plain, three turns): the whole room 2.97 -> 2.94 ms, the beaker held close
2.69 -> 2.63 ms: none measured. The shader: 42 lines of code, step_pixel written out 394,408 -> 394,792 lines
(`tools/shader_budget.json`).

## 5. Verification

- ctest `meniscus_stripe` (`tools/test_meniscus_stripe.sh`, 3 s): the play's close mark, the surface's rows, under
  `--level 0` (the game's five) and with none; at most 100 pixels yellower. 36 on 702; 601 with main's shader (fails).
- `shader_budget` written, `shader_compiles`, `shader_words`, `lab_no_libm`, `data_sources` pass.
- GitHub's commit gate on the branch: the first (run 51058062711) failed O9 at the truth's limits (§3); after the gate
  on the limits, the nine entries pass here (`lab_tests -sf` of the five files, ui.44), `meniscus_stripe` still 36.

## Phases

| Phase | What | State |
|---|---|---|
| 702.1 | The stripe pictured and timed under the game's limits, one turn, none | done |
| 702.2 | The question (189): B | done |
| 702.3 | B: the turn cut, then the meetings cut in the liquid; the cut ray's way kept | done |
| 702.4 | ctest `meniscus_stripe`; the budget | done |
| 702.5 | The ask (request 219, signed); the gate, which the land waits for | signed |
| 702.6 | The gate's O9 failure: the cut only under the truth's limits (`TRACE_CUTS`) | done |

## Open

- **Row 509 is darker than the truth** under the game's limits (0.48 against 0.76 of red): the turned ray's light from
  the surface's own reflections is not walked (limit 1, the branch). Not a stripe; not measured further.
