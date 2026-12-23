# Stage 933: a vessel whose liquid froze through is not drawn emptied, and nothing eases in before a first frame

GAME_SPEC §13 (SM1, the screen's eases). A fix forward of Stage 764. Watch, 2026-12-23: since 764 landed
(3abc4bf63), main fails `lab_tests.freezing_lab.4` ("a block tipped turns with its vessel", Stage 554, test_freezing_lab.cpp:189).
The test is unchanged.

## 1. Why

Two causes, found one after the other. The first change alone did not mend .4 (its runner run still failed); a print
at the test's first frame found the second.

1. Stage 764 draws a vessel that loses all its liquid at once as emptying: from its last view, over ARRIVE_S
   (`Flowing::Change`, `liquid_ml`). The test for "all its liquid at once" was the liquid's volume going from some to
   none between two notes. A wait that freezes a vessel through (the cyclohexane tube's 420 s in its bath) does that,
   yet nothing left the vessel.
2. The test gives its commands before the screen draws any frame. The screen's first note of the tube was the empty
   tube it opened with, so its next note (the block, after the wait) was "solids came": the block eased in from
   nothing over 0.3 s, drawn as no block (the print: comes 1, changes 1, arriving 1, tint_u 0, block 1). The scene's
   lie 19 mark was not drawn, and the test's first frame found none. Watch measured .4 passing on 764's own build and
   failing once 837 was with it: 837 counts solids that came as "seen" where clouds() holds, which a frozen block does.

## 2. The change

| Where | What |
|---|---|
| `ui_compose.cpp` `note_flows` | (1) the liquid counts as gone at once only if its mass went with it: the condensed mass (`total_g`, what 764 already weighs) fell by at least half of the liquid's mass at the last note. Frozen where it is (a block, ice), it is the vessel's own, as Stage 666 says of a liquid |
| `ui_compose.cpp` `note_flows`, `ui_impl.hpp` `Flowing::framed` | (2) a vessel eases from its last view only if a frame showed that view: what a screen noted before its first frame was never seen, so what follows it is drawn as it is. A screen that has drawn frames is unchanged: 764's and 837's eases stand |

## 3. Tests

| Test | Result |
|---|---|
| freezing_lab (all, test_freezing_lab.cpp; .4 is Stage 554's block tipped) | passed (runners, run/stage-933/2d71cf3c4, 65 entries) |
| smooth_screen, everything, over_brim, flocs_lab (764's and 837's eases) | passed (the same run) |

No record moves. The sessions have no screen, and the experiments' digests are the lab's.
