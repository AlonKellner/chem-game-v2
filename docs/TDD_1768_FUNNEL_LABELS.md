# Stage 1768 — a funnel standing on a vessel wears its labels

Year1's finding (2026-12-30): in every puzzle with a filter, a funnel put on a flask lost its labels, the goal's label and tick
among them (only_red 62b; who_goes_first 63a, where the player writes a name on that label). `ui_labels.cpp` placed labels only
for a vessel whose place is "bench" or "under"; a funnel on a mouth has place "on". The funnel's own "label" button in its
details still worked.

## Behaviour

- A vessel whose place is "on" (a funnel on a flask's mouth) wears its labels like any other, above its own mouth (GAME_SPEC §13.10).
  One word in `ui_labels.cpp`; the placing, stacking and the leader lines are the unchanged ones.

## Tests

- `test_funnel_labels.cpp`: in every puzzle, each funnel is put on a flask of the puzzle (a script's attach) and frames of 1/60 s
  are run (a person's pace); a funnel on a mouth that declares labels wears at least that many. 44 funnels over the puzzles, 2 with
  declared labels (swap's funnel_a, funnel_b).

fails on base (a funnel on a mouth wears none): funnel labels: in every puzzle a funnel standing on a vessel wears its declared labels, at a person's pace: frames of 1/60 s (Stage 1768)

No record moves (labels are not digested).
