# TDD 1835 (part 1): a press again in the let-go's way back reads within a tenth of a plain press (ui.81)

Behaviour: a press again while the bottle is on its way back from a let-go keeps the turn's and the hand's peaks at 0.92 of a plain press's own, and
takes at most `POUR_AGAIN_SECONDS` = 0.66 s (was 1.05 of the peaks, 0.68 s). Main's red `ui.81` (since Stage 1754) is mended; nothing else is changed.

- Why 0.92: the turn's and the hand's peaks stand at the press together, so the test's joint read (second difference of the hand's step, and of the
  angle, at most 1.1 x a plain press) is about a tenth over the curve's own, one peak at a time. Read at after = 21, 60 a second: (6.6, -34) before the
  press, (-55, -52) at it; hypot 76.6 against 68.2 plain. With 1.05 the joint read was 76.55 against the limit 75.03; the limit (1.1 x plain) is untouched.
- What it does to the pour's length: a press again stretches its ease a little longer for a gentler peak, so it is 0.66 s at most of ease (0.68 before):
  the pour after a press again begins within 45 frames at 45 and at 60 a second (`ui.81`: `r.pours <= 45`, the Judge's 2026-12-29 word; at 0.68 one
  case was 46). The pour's own plan is not touched: it begins at the press with the same 0.5 s aim and 1.5 s bell (user: 0.5 wait, 1 pouring).
- Tests (fail first: `ui.81` red on main, green now): `test_ui.cpp` whole file, 82 cases: all pass but `ui.33` (line 2324, `lab_s >= 5.5`, a main red
  since 1754, Stage 1835's next part); `test_tear.cpp` whole file, 11 cases: all pass but `tear.9` (line 706, by 0.0009; the next part).
  The 1.5 s at small and large amounts, by name: see the runs listed in the ask.
- A try that was left out: the let-go carrying the plan's flow (`evidence/designs/1835_letgo_flow_try.*`): it moved no carry row and made two tear checks red.
- No record moves; no digest moves.
