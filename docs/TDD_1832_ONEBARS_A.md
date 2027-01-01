# TDD 1832: one bar, stage A (one call, one place for a bar's asks)

Behaviour: none moves, but the hover bar stands at the vessel SEEN. Spec: `docs/TDD_1831_ONEBARS_TABLE.md` (the table and its settlements, request 2240).

- `paint_bar` no longer reads three member flags the callers set and reset (`bar_hides_mL`, `bar_tagged`, `faint_paint`): what a call asks of the
  bar is a `BarOpts` value of the call (`hides_mL`, `tagged`, `faint`); the bar adds its own item's secret-bench reason itself. The hover bar,
  the faint pair and the pour's target (the source's reason) pass it; the pour, the fill and the stand pass nothing.
- The bar's outline colours stand together (`BAR_FRAME_HOVER`, `BAR_FRAME_POUR`), the values unchanged; stage B makes them one, the dark.
- Owed from 1812, O1: the carry test holds that the vessel seen MOVED more than 100 px; the unused `dy0` is gone.
- Owed from 1812, O2: the hover bar's place is `seen_now(i)`, as tags, title and labels are: it follows a vessel on its way back.
- No still was made of O2 (stage B's stills are old and new first). Tests: `test_bar_boundaries.cpp` 81 of 81 (28.6 min here; the branch gate is remote).
