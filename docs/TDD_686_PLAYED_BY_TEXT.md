# TDD 686: the game played by text (Stage 686)

**In short:** `chem_tool play EXPERIMENT` plays the game by lines of text: a line in for what a hand does, what the screen
then shows out, by the names on the screen. A session can try its own feature so today; a model that plays as a beginner
(the next stage) will use the same program.

**Bit:** no lab behaviour moves; every digest, session record and golden record stays as it was; no picture changes. One
thing a screen reader says changes: an item's reading (section 4).

Asked by the user on 2026-12-21: "give the game to a weak AI agent (i.e, Sonnet or Haiku) and see if they run into issues",
and that sessions test their own features by playing. The design is inbox question 133; this is its first stage, levels 1
(typed by hand) and 2 (by a program) in one. No model has played.

## 1. What a play is

GAME_SPEC §13.21 has the rules. The choices behind them:

- **A player's hand, not the tests'.** `lab::Pupil` (`verify.hpp`) finds what is out of sight for its caller: it scrolls,
  changes tabs, chooses a burner before turning it. Here none of that is done, since finding a thing is part of what is
  being tried. `TextPlayer` shares nothing with it but the screen's own pointer and keys.
- **Only names on the screen.** `Ui::locate` answers for more than the tree holds, so each name is looked up in the tree
  first. Two kinds are taken beside it, as a player sees them without a name: a bench square, and a slider at a setting.
- **Hidden things** (the inbox's fourth addition): a closed panel's button, a tab and the cabinet's list are elements, so a
  player opens, presses or wheels them by name; a readout that follows the pointer is had by `hover` and `read`.
- **`read` beside `look`.** The readout, a panel's lines and the notices are drawn text and no elements. `read` gives the
  words as painted, without those under a panel.
- **"Could not" apart from "did not understand"** (the inbox's second addition): `report stuck:` and `report confused:`.
- **The journal** is the screen's own (Stage 186), begun where the experiment opens, so a report's frame opens in the replay.

## 2. Kept between shell calls

A session's shell call ends, and the game with it. `tools/play.py` starts a small process that owns one `chem_tool play`
and answers on a unix socket; it ends at `close`, or after 30 minutes with nothing asked. A click takes some 30 ms and
opening an experiment 1.7 s (titration, on this Mac, with other sessions' work running).

## 3. How it is held

- D35: `fizz` played to its end by the names of the screen alone; its journal replayed through a screen, every lab record
  reproduced, and the replay sought to the frame of a report.
- Twenty lines that are wrong, off the screen or only look: no action counted, no frame passed, the lab's digest the same.
- The limits: a play over at its last action; a wait cut at its longest.
- `titration`'s first step: a label read by pointing, a pour refused, typed and made, a tap opened.
- `tools/play.py --self-test` (ctest `play_self_test`): two games at once, one name used twice, one closed, one left alone.

## 4. What playing by hand found

Four faults of the screen, met in the first two steps of `titration`. All are fixed here:

- **An item chosen read as a button's word**: "base, vessel, stir". Its value is the first line under the readout's title,
  and since the readout has the item's own controls there, that line was the first control's. The readout now says where its
  readings begin (`readings_y`).
- **A bottle's label was not in the tree**: the step says "Pick up the sodium hydroxide", and the bottle was "base, vessel"
  wherever one looked. A sighted player points at it and reads the label in the readout. Its value now begins with it.
- **An unseen "stir" lay under the word "tap"**: a burette or a pipette chosen has its tap's slider where another vessel has
  its stirring, and a click on the slider's caption stirred the burette (in the free lab; a tutorial refused it).
- **Buttons of the pour menu were listed that were not drawn**: "pour" for a powder, "to the mark" for a flask with none,
  "upside down" where the step does not ask for it. The first two could be pressed by name or by keys. Each is now found only
  where it is drawn.

## 5. Not here

- A model that plays, and its report on how it went (the next stage; on the user's plan, by hand, one experiment first).
- Pictures and a mouse (level 3), a browser (level 4).
- A thing out of sight is not named by `look`; the player has to think of the wheel. Whether a beginner does is for the
  next stage to find.

**An empty vessel's "pour"** (found by the branch's gate on GitHub, 2026-12-21). `calorimeter`'s second step says "pour it all
again" and `gravimetric`'s fourteenth "pour it all first if any liquid is left": with none left the menu draws no "pour", and still
takes the press, which sets the vessel back (Stage 256). Found only where drawn, the button was gone for both and their
tutorials stopped. It is found where it is drawn or where the step asks for it. The ten tutorials played here before the
sign-off held neither, and the local gate had left both to main's verification, by its budget.

So a player by text or by a screen reader may press there a button that a player at the screen cannot see. It gives them nothing:
both steps pass by what is drawn alone (played so on 2026-12-21, on the build that found the button only where drawn). In
`calorimeter` the first pour drains the cylinder; the second menu shows no "pour", "cancel" closes it, and the temperature
recorded ends the step. In `gravimetric` the menu shows "tip in the solid", which ends it.

## Phases

| Phase | State |
|---|---|
| `TextPlayer`, its tests | done |
| `chem_tool play`, `tools/play.py` | done |
| GAME_SPEC §13.21, D35; WORKFLOW, "Playing by text"; ARCHITECTURE, CHANGELOG | done |
| Titration played by hand, a line at a time (`tools/play.py`) | to step 3 of 11, not to its end: it found the screen's faults above; `fizz` is played to its end by a test |
| Ten tutorials by keys and by pointer (`chem_tool verify`: `fizz`, `titration`, `standard`, `buffer`, `vinegar`, `prepare`, `ammine`, `partial_molar_volume`, `extraction`, `demo`) | all pass, 2026-12-21 |
| The gate | ok, 2026-12-21: 1,397 entries run, 122 s |
