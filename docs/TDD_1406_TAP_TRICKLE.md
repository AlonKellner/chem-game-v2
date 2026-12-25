# Stage 1406: the tap's trickle case put back

Stage 1378 (the tap track's T2, a fill to a volume) held its 5 mL a second case: a tap open 2 to 5 % over a dry beaker
failed the second-law check (T2) at its first step, the main's 90 L cell's temperature rounding. Session Chem took it as
Stage 1384, on main since a01ebe8a8 (its trial: failing at 2 % before its mend, passing after, the tolerance unchanged).

## What changes

- `test_tap_fill.cpp`: "tap fill: at a trickle it fills as close, slower" runs at 10 and 5 mL a second (`rate` 0.1 and
  0.05), each to 40 mL in the 1000 mL beaker, within 1 % and never over 40.2 mL, the tap shut: the 10 mL a second case's
  limits, set before either ran. Both pass on the Mac.

No code changes, no behaviour, no record.
