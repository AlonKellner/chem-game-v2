# TDD 1603: the GPU's carry record for across, as Stage 779 left it

A record stage (no behaviour changes). Main's GPU carry hold failed at ad435623d (the inbox's alarm q1706): besides
frame 308's O50 (Stage 1597's known-wrong row), `carry across: hole_most 10, 6 recorded: WORSE` and `jump_share 3.99,
2.96 recorded: WORSE`. The CPU's record was put back by Stage 1579; the GPU's never had been zeroed and held Stage
679's 12-22 figures.

## The cause (GPU A/B, `make carry-gpu`, nobody playing)

| | 439f886321 (before 779) | 7af6dcbaf7 (779's merge) | main b1360bd8f8 |
|---|---|---|---|
| hole_most | 6 | 10 | 10 |
| jump_share | 2.95 | 3.68 | 4.01 |
| share_worst | 16.67 | 17.95 | 17.95 |
| share | 2.82 | 2.28 | 2.56 |
| O50 frames | 0 | 0 | 1 (308) |

Stage 779 (the mockup) made the cabinet's jars painted tiles: the across move begins over fewer bodies, and other
pixels change and wait their turn. The rise to 4.01 and frame 308 came after it, with Stage 1326's panels. The holds'
log agrees: carried_gpu passed at ba9059038 and first failed on the run after 1544, 1549 and 779 landed.

## The player's frame (governed, `make pass-times PLAY=data/plays/carried.json GOVERNED=1`, turn about)

- 779 against the commit before it: every mark's mean frame within 4 % (across 3.88 to 3.90 ms), ranges overlapping.
- main against 779: every mark within 1 % (across 4.80 to 4.78 ms).
- Every mark 3.6 to 4.8 ms, its worst under 10 ms. The ungoverned study's own frame (73 to 87 ms) is not the player's.

## The user's word

q1706 (2026-12-26, through the inbox): A if the player's governed frame stays within ~5 %, else B. It did, so the row is
made again as main measures it. Only `across` moves; every other mark's row stands. `carry_record.py check` of main's
run against it: only frame 308's O50 line, which Stage 1597's row lets be (its frames are told from 1597 on).

## Records

`bench/carry/carried_gpu.json`, the `across` row, beyond its resolution by the user's word (q1706). No digest moves.
