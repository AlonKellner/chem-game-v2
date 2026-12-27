# Stage 1651 note: puzzle 35's GPU milliseconds by action

Method: `make pass-times PLAY=data/plays/balloon_35.json` on this Mac's GPU, nobody playing (`slots.py free`: yes),
one turn, tree at 06c020ef2d. Governor off, each pass waited for: ms a frame, a mark's median (the waited rate,
so the figures compare marks and passes, not a player's frame). Not made: BASE= turns at the commits before 1429 and 1616.

| mark | sum ms | full pass | apart | corners | rays (study) |
|---|---|---|---|---|---|
| settled | 4.90 | 0.32 | 0.18 | 0.20 | 2,480 |
| move acid | 8.25 | 2.21 | 1.39 | 0.70 | 3,440 |
| place acid | 5.08 | 1.12 | 0.72 | 0.25 | 2,650 |
| move balloon | 7.75 | 2.24 | 1.19 | 0.85 | 2,100 |
| join balloon | 5.10 | 0.36 | 0.82 | 0.23 | 3,400 |
| chalk lands | 5.69 | 0.38 | 0.83 | 0.22 | 2,700 |
| move flask+balloon | 8.44 | 2.17 | 0.95 | 1.07 | 4,710 |
| set down | 6.75 | 1.48 | 1.28 | 0.26 | 3,900 |

Reading: milliseconds track MOVEMENT (the full pass: 0.3 ms at rest, 2.2 ms while a vessel moves), not rays: moving the
balloon (2,100 rays) costs as much as moving the joined pair (4,710). Joining (3,400 rays) costs the settled frame.
So the slowness is a per-moving-frame cost of about 3 ms (full pass + apart + corners), whatever is carried.

A test that would hold: a ratio, not ms: the full pass's (or `listed`) work a moving mark to a settled one, bounded;
or the count `walls` (pass study) per moving frame against its rest value, since walls is the part that moves 10x.

Walls: `OpticsFrames::walls()` is "the walls under fixed estimates' steps found, not read from kept beams"
(Stage 201). 19,164 against 1,807 at rest means a carried vessel's pixels lose their kept wall estimate and the walls are
found again by stepping. Cheap-mend lead (not built): carry the kept wall estimates with the vessel's rigid shift
(`walls_fresh` / `kept_fresh`, optics_reference.cpp) as the carry already does for the picture, so only the newly
uncovered pixels step.
