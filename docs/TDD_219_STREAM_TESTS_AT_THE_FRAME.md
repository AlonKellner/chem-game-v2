# TDD 219: The stream tests read the frame's clock (Stage 219)

A fix to main (`docs/WORKFLOW.md`: "fix it on a branch and land the fix"). Main at 74d7dc89f (Stage 208 merged) failed
three `lab_tests` entries of `test_stream.cpp` deterministically, on main alone (0a and fe found it at their
pre-lands, Stages 214 and 218). **No code changes**: the tests alone; every digest, record and picture as it was.

## 1. The evidence

| Entry | Check | On main |
|---|---|---|
| `stream.1` (Stage 172: a held vessel's stream comes down onto the liquid under it) | its drawn end within 1 px of the flask's surface's row | 1.17 px |
| `stream.4` (Stage 174: a burette's drop, under its tip by its fall) | a drop that has left, `g t² / 2` under the tip within 1.5 px, `t` its time aloft | 1.66 to 6.07 px, growing with `t` |
| `stream.5` (Stage 174: a hand's weak stream breaks; a strong one runs whole) | a whole stream's end within 2.5 px of the beaker's surface | 2.78 px at 11.8 mL/s |

- **The cause: Stage 208 draws what is in the air at the frame's clock** (`ui_compose.cpp`, `ahead`: the lab's own
  clock plus what the frame owes it), so that what falls moves as smoothly as the hand over it. The lab takes its
  steps whole (Stage 117), and where its last step ran over the frame's time the frame's clock is behind the lab's:
  3.4 ms in these tests. The three tests read the lab's clock (`Aloft::began_s`) or took the stream as landed
  after a fixed count of frames.
- **The screen is right, the tests were not.** In `stream.5`'s failing case the stream's front is 0.47 cm over the
  surface (2.78 px); falling 12 cm it moves at some 150 cm/s, and 3.4 ms of that is 0.5 cm: at the frame's time it
  has not landed yet (the lab lands it at its next step). `stream.4`'s drop is behind `g t² / 2` by its speed times
  the same 3.4 ms (6 px at the drop's fastest). `stream.1`'s stream, 20 frames after its pour began, has 2 mm left
  to fall.

## 2. What was done

- `ahead_s(ui)` (`test_stream.cpp`): the frame's clock less the lab's, from `Ui::frame_debt()` (`owed`, at the speed
  it was owed at; nothing while paused), the rule `ui_compose.cpp` draws by.
- `stream.1`: after its 20 frames, frames on (30 at most) until the stream's front has come to its path's end
  (`Fall::landed`); then within 1 px, as before.
- `stream.4`: the drop's fall by the frame's clock, `began_s + ahead_s`; within 1.5 px, as before.
- `stream.5`: a whole stream's end within 2.5 px of the surface, and, while its front still comes down, short of it by
  what it falls in the time the frame's clock is behind (`sqrt(2 g h)` times that, `h` how far it has come).

## 3. What was measured

- `test_stream.cpp`'s eight cases pass, twice over (the same results: the frames are fixed, 1/60 s); `ctest -R
  lab_tests.stream.` 9 of 9; the commit gate (40 s).

## Open

- **How Stage 208's land missed them.** Its pre-land's fast tier passed (104 s). A gate runs within its budget what
  a change reaches and leaves the rest to main's verification (this stage's: 382 run, 255 left, 1077 unchanged since
  they passed at the commit level): whether these three were left, or passed from the branch's own runs before main
  was merged in, is not known. Main's verification on CI would have found them after the land.
