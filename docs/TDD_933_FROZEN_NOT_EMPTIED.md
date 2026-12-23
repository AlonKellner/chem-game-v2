# Stage 933: a vessel whose liquid froze through is not drawn emptied

GAME_SPEC §13 (SM1, the screen's eases). A fix forward of Stage 764. Watch, 2026-12-23: since 764 landed
(3abc4bf63), main fails `lab_tests.freezing_lab.4` ("a block tipped turns with its vessel", Stage 554, test_freezing_lab.cpp:189).
The test is unchanged.

## 1. Why

Stage 764 draws a vessel that loses all its liquid at once as emptying: from its last view, going over ARRIVE_S
(`Flowing::Change`, `liquid_ml`). The test for "all its liquid at once" was the liquid's volume going from some to none
between two notes. A wait that freezes a vessel through (the cyclohexane tube's 420 s in its bath) does exactly that, yet
nothing left the vessel. So for 0.3 s of screen time after the wait, the tube was drawn as the liquid it held before. Its
block, the scene's lie 19 mark, was not drawn, and the test's first frame found none.

## 2. The change

| Where | What |
|---|---|
| `ui_compose.cpp` `note_flows` | the liquid counts as gone at once only if its mass went with it: the condensed mass (`total_g`, what 764 already weighs) fell by at least half of the liquid's mass at the last note. Frozen where it is (a block, ice), it is the vessel's own, as Stage 666 says of a liquid that freezes or melts |

## 3. Tests

| Test | Result |
|---|---|
| freezing_lab (all, test_freezing_lab.cpp; .4 is Stage 554's block tipped) | RESULT |
| smooth_screen, everything (Stage 764's emptying tests) | RESULT |

No record moves. The sessions have no screen, and the experiments' digests are the lab's.
