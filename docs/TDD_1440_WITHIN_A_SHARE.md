# TDD 1440: a check within a share of one or more fails

Tests only: no behaviour of the lab, no record moves, and no limit is loosened (two are mended to what they said).
QA's first pass (2026-12-25; the findings ledger's Q-1 and Q-2).

`testing_support::within(value, share, margin)` (`native/tests/support/approx.hpp`, Stage 128) is doctest's
`Approx(value).epsilon(share).scale(margin / share)`: a share of the value or a margin, whichever is wider. It took any
share, so a share and a margin that changed places passed everything:

| Where | As it was | What it held | Now |
|---|---|---|---|
| `test_shimmer.cpp`, methane's lower heating value | `within(802.3e3, 1.5e3, 0.0)` | a share of 1500 (150,000 %): 0 J/mol and -802 kJ/mol passed | `within(802.3e3, 1e-12, 1.5e3)`: 1.5 kJ/mol, as `test_gas_burner.cpp` holds the same heat to 300 J/mol |
| `test_shimmer.cpp`, a Bunsen's bend either side its mirror | `within(-c, 1e-3 * abs(b) + 1e-9, 0.0)` | a thousandth of the bend squared: 5 % at 50 px, under 0.1 % below a pixel | `within(-c, 1e-3, 1e-9)`: a thousandth |

| What | Where |
|---|---|
| `within` fails the check that asks for it where its share is not in (0, 1) or its margin is negative, and says why | `native/tests/support/approx.hpp` |
| Its self-test: the heat's own call, and a share of nought, each fail (doctest's `should_fail`: the case passes only where it fails) | `native/tests/test_approx.cpp` |
| The 17 other calls of `within` in the tests: every share a literal under one | (read, none changed) |
