# Stage 689: a guided step lets a hand clear what the lab names as in the way

GAME_SPEC §13.2 "What is in the way". Asked for by the inbox (2026-12-21), from a play of `buffer` by a model as the
beginner (Stage 688, inbox request 145).

## 1. The dead end

`buffer`'s step 6 says "Pick up the pipette and click a free square", and passed with the pipette still on the flask. At
step 9 the lab refuses to pour from that flask ("has "pipette" on it or under it: take it away first"), and the guided
tutorial refused to let the pipette be set down ("Not now"). Only turning "strict" off freed the player.

Three things were wrong: the guide refused what the lab asked for; the step did not check what its text asks; and nothing
looked for others of the kind.

## 2. The rule

The user's standing rule is to warn and let the player act. In a guided step:
- When the lab refuses a command of the step's own, the screen keeps the command and the reason (`InTheWay`).
- Until the step passes, a gesture the step does not ask for is taken if it clears that: tried on a copy of the lab, the
  kept command is no longer refused for the same reason. It may be an item set down on a free square, or a click that
  takes off, opens, shuts or lets go.
- The step is then said again: "Out of the way, as the lab asked. The tutorial asks: ...".
- What clears nothing is refused as before and changes nothing. Before the lab has refused anything, the step holds as it did.
- Where the thing in the way has something in its own way, that is cleared the same way (at most four deep).

No table says which thing is in the way of which: the lab's own answer decides, so a refusal added later is covered. It is
the trial a guided editor's "set" already made (`guided_commit`).

**What it costs at the click.** The trial runs only for a gesture the step does not ask for, after a refusal. It took 0.5
to 2.6 ms on the tutorials of §3, and 2 ms on the largest bench (`lab.json`, 50 items, three glasses out). `buffer`'s took
123 ms, some seven frames, as the copy poured its whole 25 mL: a command that runs the lab's time is now taken as
accepted at its first step, and it takes 3.4 ms (measured on this Mac, RelWithDebInfo, 2026-12-21).

**A refusal that named nothing.** A vessel dropped on a balance that already held one was answered by the screen, ""scale"
takes nothing", and never reached the lab. It does now, and the lab says ""beaker" stands on "scale": take it off first",
or for a well ""c0" is in "spectro"'s well: take it out first".

## 3. The search

`chem_tool skips` plays an experiment strict. At each gesture that takes an item off another, sets one down on the bench,
or opens, shuts, turns or lets go, a second screen plays the step without it. Where the step passes all the same, the play
goes on to its end or to where it is stuck; there the gesture left out is made at last.

All 95 tutorials (the 93, and Stage 673's two): 422 gestures left out, 20 steps passed without theirs, and **10 steps in 9
tutorials left the play stuck later**:

| Tutorial | Step | Left | Stuck at | With the rule alone |
|---|---|---|---|---|
| antacid | 5 | the pipette on the flask | 7 | freed |
| buffer | 6 | the pipette on the flask | 9 | freed |
| carbonate_curve | 3 | the pipette on the flask | 4 | freed |
| conductivity | 5 | the pipette on the flask | 6 | freed |
| extraction | 40, 48 | the pipette on the flask | 41, 49 | freed |
| quota | 5 | the beaker on the balance | 7 | freed |
| triiodide | 28 | the pipette on the flask | 29 | freed |
| vinegar | 4 | the pipette on the flask | 6 | **not**: the lab names nothing in the way (the pipette, never lifted, was not filled again) |
| yield | 6 | the beaker on the balance | 13 | **not**, until the lab was asked (§2) |

Each of the ten steps now has a check for it ("the pipette off the flask", "the beaker off the balance"), and
`standard`'s step 9 too, whose text and title ask the same though nothing later needs it. The other nine that pass
without a gesture end all the same (a flame shut before a burner is put away) and are left alone.

What the search does not see: a thing left by a gesture the tutorial never makes, two gestures left out together, and
items to be fetched rather than set aside.

## 4. A save that did not open

The search resumes a play at each step, and `nernst` (Stage 673) could not be resumed from its step 7: a salt bridge
taken off keeps its gel, and the kernel refused to set a gel in a tube taken off. A player who saved there lost the game.
`World::set_tube_gel` takes such a tube now.

## 5. Phases

| Phase | What | State |
|---|---|---|
| 1 | The rule, its tests (`test_in_the_way.cpp`: four kinds of thing in the way; `buffer` as it was, freed) | done |
| 2 | The search, the ten steps' checks, ctest `chem_tool_skips` over the seven quick ones | done |
| 3 | The save (`test_circuit_lab.cpp`) | done |
| 4 | Records: none moves (every changed tutorial's golden record the same, digest for digest) | done |
| 5 | Gate, sign-off | signed by the inbox, on the user's behalf (2026-12-21; request 150); the land waits for the gate |
