# Stage 698: Stage 588's rows on main recorded as standing

**Stage:** 698 (2026-12-22). Records only: three rows of the SM1 ratchet (`bench/smooth/`) written as standing, with
their owner. No behaviour of the lab changes.

## 1. Why

Main's SM1 walk (`smooth.yml`) failed at 0931013f8 on rows new or worse than the records. The SM1 attribution walks
(Smooth, 2026-12-22, on the runners) found four of them first at Stage 588's merge (11301395a), judged against 588's own
records. 588's records were made on its branch without 591, 645, 650 and 649, so 588 together with what it met on main
gives them:

| Experiment | Step | Thing | Main | The record | What jumps |
|---|---|---|---|---|---|
| alum | 18 (Until it has run through) | crucible | 19.1 | 10.2 | while the wash stands in the filter crucible, its whole inside is drawn milky white to the brim; drained to what the cake keeps, a thin cake, one frame each way |
| quota | 6 (Until the green is gone) | beaker | 53.5 | 18.8 | the churned-up suspension over the dissolving malachite changes its look at once |
| specific_heat | 6 (Mixed in the cup) | cup | 11.3 | 5.2 | the poured water's level appears in the cup in one frame |
| iodine_clock | 12 (Run C: pour, start the clock) | c2 | 7.0 | (none) | the tube goes from clear to faint yellow at once as it is poured |

Pictures before and after: `~/Library/Caches/chem-game-v2/wip/sm1-588/`. The user, through the inbox (request 179,
2026-12-22): "all as recommended": recorded as standing now, owner Smooth, so main's SM1 walk is green again and a new
row stands out; all fixed forward in one stage of Smooth's right after Stage 679, before Controls/HUD (with Stage 691's
rows of Stage 647's held hand, inbox request 178).

## 2. What changes

Walked again on main at b192a16e7 (with Stage 666, the arriving layer): specific_heat 6 is gone (666 brings a poured
layer in over 0.3 s), so three rows are written: alum 18 (19.1, 2 frames), quota 6 (53.5, 2 frames) and iodine_clock
12 c2 (7.0, 3 tiles, new), each with `"owner"`. The walk held to them: iodine_clock, quota and specific_heat ok; alum's
steps 4 and 5 (the bath, 16.3 and 15) are new too, Stage 591's, recorded by their owner (Wall, inbox request 170).

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The four rows walked at each land since 588's base; the user's word (request 179) | done |
| 2 | Walked on main's tip; the three that stand written with their owner | done |
