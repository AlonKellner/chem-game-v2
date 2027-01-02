# Stage 1978: the vessel the keys point at is found once a frame

Main's sanitizers cut `verify_keys.demo` (the demo played to its end by the keyboard) at their hour twice (runs 53228192199 and 53283561989), and on
main's full runs it took 680 to 885 s of its 900; until 2027-01-01 20:58Z it took 265 to 272 s, and 2,035 to 2,163 s under the sanitizers.

**The cause** (a profile of `activity_series` played by keys). Since Stage 1838 a vessel's reaction signs stand only while it is pointed at, and
`follow_signs` asked `hovered_item()` for each vessel in each frame. With the keys on a square that is dear: `kb_square_point` also seeks the point at
which a press takes the vessel, through the name of every place on the screen, and the signs need the vessel alone. A player who works by the keyboard
paid it in every frame as well.

| What | Was | Is |
|---|---|---|
| `follow_signs` | the vessel pointed at is found once for each vessel | once a frame |
| `keys_item`, which vessel the keys are on | with the point of a press on it | the vessel alone (`kb_square_point`'s `item_alone`) |

The same vessel is found as before, so nothing drawn and nothing said changes.

## Tests

`test_keys_cost_1978.cpp`: with the keys on a vessel, 30 frames seek no more names on a bench of sixteen vessels than on a bench of one
(`Ui::names_sought`, a count, no clock).

With the fault put back it fails: 630 names sought with sixteen vessels against 180 with one (run 53321842383). With the fix, 60 and 60 (run 53322221613).

## Measured

One run each on GitHub's runners, whose speeds differ, so each run's ratio to the same experiment played by mouse at a person's pace on the same runner
stands beside its seconds.

| Played by keys | Before Stage 1838 | Main, e0fb405a1 (run 53318566292) | This stage (run 53321839224) |
|---|---|---|---|
| `activity_series` | 126 s, 4.4 times the mouse's | 207 s, 7.3 times | 70 s, 3.5 times |
| `demo` | 314 s, 5.1 times | 625 s, 12.7 times | 285 s, 5.4 times |
