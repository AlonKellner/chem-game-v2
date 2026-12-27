# Stage 1412: the tap's own experiment, and the user's tap bench from before the sink

The inbox (q1460, 2026-12-25): "Build a shipped 'tap' experiment (data, not the user's app_userdata) with the tap and
its sink and a 1000 mL beaker, so the verify keys walk reaches the tap's bars (T4 held and T5 hands-free) at a
person's pace. In the same stage, load the user's own authored/tap/bench.json, made before the sink, and show what it
gets: the tap with its sink at load, as old saves got the vent (q1429), with a test on a copy of a pre-1373 tap bench."
Agreed after (2026-12-25): the walk takes the hands-free fill (the 500 mark from its bar, by pointer and by keys); the
held gesture (Stage 1398) stays with its four person-paced tests, since a key press is a press and a let-go at once.

## What changes

- **Data**: `data/benches/tap.json` (the user's grid and room; the tap hung over its sink at [20, 12], a 1000 mL beaker
  standing under it, a 250 mL beaker beside), `data/tutorials/tap.json` (two steps: the big beaker to its 500 mark from
  its bar; then it moved aside, the small one set in its place and filled to 150), its `data/experiments.json` entry
  ("Filling from the tap", last) and its `data/sources.json` design row.
- **A play's click on `fill:<id>@<mL>`** (`locate`): the standing vessel's bar at that mark, by its marks (the mL a
  person reads, over `print_scale`). `lab::tap` and the person's pupil rest on the vessel first (the bar shows after the
  pair chips' 0.3 s rest), then press there. The keys' pupil reaches the vessel's square, Tabs to its stop `fill:<id>`,
  Up a mark at a time until its value's "to be held" reaches the mark, and Enter (Stage 1400's keys).
- **A strict tutorial**: the bar shows for a vessel whose step asks for its `fill:<id>@` click, no other; and the
  guided clock, which stands while a step's gesture is owed, runs while a tap fills to the height pressed (as a
  plunger's handle, Stage 79: what a hand set going takes the lab's time).
- **The user's tap bench from before the sink** (`test_tap_bench_before`, a copy of their `authored/tap/bench.json`):
  its tap, at its foot's square with no `hangs`, keeps its spout over the 250 mL beaker (Stage 1386); its sink is made
  at its first step on the bench (Stage 1373's `drain_sink`, as an old save's vent); the beaker taken away, the tap's
  water goes into the sink and down its drain, none on the floor, every millilitre the main lost counted; the bench
  written back as the user made it (no `hangs`).

## Tests

- `test_tap_experiment.cpp`: followed strict (the big beaker at its 500 mark, the small at its 150, by their marks,
  within 1 %), played as a person plays it, followed free, played by keys alone (no pointer pressed).
- `test_ui_tap_stand.cpp`: a play's click on `fill:beaker@175` fills to 175 by its marks, said once; by the keys, a
  beaker taken up while its fill runs and carried away gets no more than its line (on the 250 mL bench and on the
  experiment's).

## What a reading means

The marks are each vessel's own: the 1000 mL beaker's `print_scale` is 0.963 (its 500 mark holds 519 mL), the 250 mL's
1.014 (its 150, 148 mL). The tutorial's checks are on the true volume, just under each mark's (518 and 147 mL): a check
met while the tap still eased in let the next step's hand take the beaker before its line (the pointer walk read 485 g,
the keys 518).
These are the glass's own modelled error, not a fault: a beaker's marks are within ±5 % of true (`marks_error` 0.05 in
`data/glassware.json`, GAME_SPEC §12.3 A vessel's print), each vessel's drawn once from the bench's seed. 0.963 and 1.014 are
inside it, so nothing is mended.
- `test_tap_bench_before.cpp`: the user's bench, as above.

## Records

The experiment is new: its digest record (`bench/verify/tap.jsonl`, the runners'), its pace and times (the Mac's) are
new records, listed for the user (records land first, approved after).
- Digest: made on the runners (run 51839925249).
- Time (`data/times.json`): about 1 min, 26 s on the screen and 61 s reading.
- Pace (`data/pace.json`, one survey on the Mac): 140 steps in 2 samples, its worst 428.8 lab seconds a CPU second (711.7 at
  100x): far past the 10x floor.
