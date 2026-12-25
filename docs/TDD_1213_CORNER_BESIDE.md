# Stage 1213: a lattice corner kept by the pixel's rule (ledger kept.1)

## What failed

`kept.1` (the Stage 33 test: through the play, every kept beam is the beam traced afresh, O12; the picture with
beams kept is the picture with none) failed on Stage 946's branch, and so held 946, 924 and Torch's 1179.
Mishap's probe (branch `probe-kept-946`, never merged) found the cause at frame 1908 of the play: dew on the flask
changed rows 955.75 to 983.30 in the same frame as Stage 564's slight move of the liquid's index (the shape tag waiting).
963 of 4,941 lattice corners differed from the corners traced afresh. Corner 894,984, for one: its ray passed rows 984 to
987.2, kept by the corner's rule (`passed.x - 0.05 > zone.y`: 983.95 > 983.30), while the pixels it serves were traced
again by theirs (a row and a quarter of their rays' spread: `beside`), and read it as it was.

## The rule

What lies on a row is read a row beside it (the profiles are joined across rows), and a pixel's kept beams leave
`beside = 1 + 0.25 * spread` between the rows they passed and the rows that changed (Stage 248's account). A corner is
a ray of the same kind, so it keeps the same margin: `corner_step` spares it only where its own rows are `beside` (of its
own ray's spread) from the change. A corner now traced where it was spared costs rays in the frames where dew or a level
changes rows near it; the pixels around it were traced again in those frames already.

## Tests

- Fail first: `kept.*` on Stage 946's branch fails (Mishap's probe, ledger kept.1); the same branch with this commit
  (`s1213-946`, scratch) passes.
- main: `kept.*`, `next_body`, the O-series on the runners.

## The shader's budget

`tools/shader_budget.json` written: 10,417 lines of code (one more), `corner_step` written out 53,279 (one more).
