# Stage 1066: titration's free run stops at the end point, and free mode is checked

| Phase | Topic | Status |
|---|---|---|
| 1 | The fault reproduced, the cause proven on the runners | Done |
| 2 | The fix: titration's clock at 10x from "Open the tap" | Done |
| 3 | ctest `lab_verify_free.ID` and its self-test | Done |
| 4 | titration's records and time | Done |
| 5 | Sign-off | |

## The fault

Watch played all 101 experiments free on main 57937796d (run 51432566761): 100 pass. titration's "the base run in"
read 2.775 mmol against a truth of 2.593 (tolerance 0.05). Strict and person passed.

## The cause, proven

A free screen does not hold the clock as a step passes. The play was at 60x from "Open the tap" on with the tap fully
open: a third of a second's frame is 20 s of the lab's, some 10 mL of base. The base ran past the end point between
the flask's pH passing 2.2 and the tap being shut.

- First try (the reading of Stage 203's standardise): 10x clicked at "Drop by drop". Free read 2.775 still, the same to
  the digit (run 51437169783): the overshoot is before that step.
- With the clock at 10x from "Open the tap", strict, person and free pass; the old tutorial, byte for byte
  origin/main's (sha256 29c917ec880e...), fails free with 2.775 (run 51438525778).

## The fix

`data/tutorials/titration.json`, "Open the tap": the card and the play say 10x, not 60x, and the card says why. "Drop
by drop" is as it was. Tolerances and truths are unchanged.

## The records

`bench/verify/titration.jsonl` and `.readings.jsonl` made again on the runners (run 51443750970): 257 readings moved,
23 lines beyond their resolution, listed for the user (`make approvals`, Stage 597). The largest: the flask's pH at the
end, 7.13 to 8.67 (154 resolutions), past the end point by a little more of a drop; the burette's and the flask's water
by 0.035 g (3.5 resolutions). The strict run's report passes. `data/times.json`, titration alone (run 51446103594): on
the screen 92.8 to 111.6 s, reading 189.5 to 200.0 s, still about 5 minutes. The pace record and its points are the Mac's
and are not made here.

## The check

No gate, record or schedule ran free mode. `native/CMakeLists.txt` adds `lab_verify_free.ID`
(`chem_tool verify ID --modes free`) for every experiment whose bench has a burette or a separating funnel and whose
tutorial has a report row with an `answer`, found from the data: antacid, carbonate_curve, conductivity, glassware,
hardness, separating_funnel, standardise, titration, titration_curve, vinegar.

`lab_verify_free_fires` plays titration with its clock set back to 60x (made at configure time) and passes only where
the run says "the base run in" is off.

Run 51441421474: all 11 pass, 3 to 27 s each (hardness the longest), 89 s of runner CPU in all, 37 s of wall.

Every experiment in free mode in main's six-hourly run would not be a change to `tools/verify_main.py`: that run is
`verify-main.yml`'s `long (full)` job, which takes the entries of `tools/ci/main_only.txt`. It would need the tap and
answer condition dropped here (or a second set of entries) and a line in that file.
