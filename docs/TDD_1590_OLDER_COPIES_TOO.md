# Stage 1590: the older copies of the slots tool keep to the play guard too

Watch, 2026-12-26. Follows Stage 1586 (`docs/TDD_1586_WHILE_A_PERSON_PLAYS.md`).

## Found

Each worktree runs its own `tools/slots.py`. On the day 1586 landed 334 of 337 worktrees had a copy from before it, which knows
nothing of a person's game: ten slots and the GPU, as when the Mac hung at 15:52. Until each branch merges main, the guard held
for the conductor and main's own runs alone.

A hold made by hand covered them, but 1586 counted its six slots against the four that may run, so nothing on main's tools
started, the trains' builds among them.

## Built

1. `slots.py play-hold` (`play_hold`): a process that, while a person plays (`playing.py`), holds the slots past `PLAY_SLOTS` and
   the GPU's lock, each as it comes free, and lets all go within 3 s of the game's end. Every copy heeds the locks: an older one
   starts on the four left, or goes to GitHub's runners, and its GPU runs wait.
2. A copy from here on does not count the hold's slots against the four (`Slots.room`, `play_held`).
3. The user's own GPU run (`SLOTS_USER`) has the GPU from it at once (`gpu_user.json`).
4. One runs on a machine (`play_hold.lock`). The conductor starts it as it starts; its own file changed, it starts again on the new
   one; past 2 GB it ends itself and starts again (1586).

## Tests

`slots.py --self-test` (`self_test_1590`), with real processes: with five slots in use the hold takes the other five, then a
sixth as they end, and no more; a second one ends; a run of five starts on four; the user's GPU run goes; the game closed, or the
hold ended, all is free. By hand, a copy from before 1586 against it: a run of five started on four, and a GPU run waited until
the game was closed.

## Left out

The memory rules of 1586 (the pause under 20 % free, the caps) are not in the older copies until they merge main. A process
outside the slots is still only reported. Which script grew to 363 GB on 2026-12-23 is not known: of 591 sessions' records
from then on, none names its process.
