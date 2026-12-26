# TDD 1538: sulfate's owed pace figure, as it was accepted

`data/pace.json`, `sulfate`, `owed.work_most`: 3.047 G back to **3.25 G** instructions, and `owed.x100` back: 1.59 G for
its dearest sample, 40.9 G in all. No behaviour, no record, no other row.

- **What was accepted.** The inbox's answer to question 1427 (2026-12-25, A): Stage 1364's dearest sample of `sulfate` is
  owed beside the old ceiling, "the largest of Mac, ARM and x86". That is the x86 runner's 3.25 G; Stage 1364 recorded it.
- **What lowered it.** As 1364 landed (main 28de42f223), the train made `sulfate`'s records again on the Mac, whose own
  count is 3.05 G. `check_pace.py`'s `lowered_row` keeps the smaller of a debt and a new run (`min(had, was)`), so the
  runner's figure went, while the row's words still say "the x86 runner's".
- **At 100x.** Question 1444 (A) accepted 1.59 G, the runner's, for step 22. Stage 1364 then took it out as paid by its
  larger memory, on the Mac's count alone (1.22 G, inside the 1.44 G allowed). On the runner main still counts 1.54 G. That
  was this session's mistake, told to the inbox as paid; the accepted figure is put back.
- **What it does.** 3.047 G and its 5 % allow 3.20 G; main itself counts 3.22 G on the runner (Stage 1280's gate, run
  51885010804), so every gate there that plays `sulfate` is red on main's own debt.
- **Not mended here.** The rule itself: one machine's lower count still lowers a debt recorded as the largest of three. The
  gates' owner (Watch) has it. The debt is still Stage 1393's (Speed) to pay.
