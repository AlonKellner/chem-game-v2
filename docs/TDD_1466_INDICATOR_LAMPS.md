# Stage 1466: indicator lamps, a named SM1 exception

Dilution's walk (Stage 1396's pictures, run 51844864863): step 6, monitor1's alarm lamp lights at once when its goal is
met (113.9 at 42.633 s of the screen, the lab's clock standing). The user's rule (SM1): "There could be exceptions, like a
light switch turning on, but they should be rare and explicitly excluded". Asked through the inbox, with two options
(A: indicator lamps named beside displays; B: a fade the optics has no emitter strength for); the user, 2026-12-25:
"Recommendations approved" (A). The inbox asked that it stay narrow, to indicator lamps alone.

## What changed

- `data/smooth.json`: `indicator_lamps`, with what it is (a part's alarm lamp, a pump's run lamp), why (a real indicator
  LED rises faster than a tick of the lab's clock) and the user's words.
- `lab::smooth_known_causes` knows it; the schema's words take it.
- It is the measure's, as `displays` is: `SmoothMeasure::lamps` false where it is declared, and then the pixels of a body
  whose signature is an indicator lamp's ("<item>/lamp", as ui_compose draws a part's and a pump's lamp) are not judged,
  counted (`on_lamps`, in each walk's report). Nothing else of the frame is let through: a change beside the lamp in the
  same frame is still found.
- `SmoothTimeline::things()` gives the items drawn (SmoothScreen: the lab's view's ids), so the walk knows each lamp's
  signature, a part taken out since included.

## Tests

- `test_smooth.cpp`, "an indicator lamp lit at once is excluded by name, its pixels alone, and a change beside it is still
  found": not declared, a violation; declared, none and `on_lamps` counted; declared, with the beaker's colour changed at
  once in the same frame, still a violation. Fails on the commit that names the cause without judging by it.
- The known causes' list and data/smooth.json held to each other (Stage 526's test).

No record moves here; dilution's row goes when its walk is made again on main.
