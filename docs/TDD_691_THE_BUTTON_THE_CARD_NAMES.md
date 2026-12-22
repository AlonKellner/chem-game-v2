# Stage 691: a right click opens the pour menu wherever the vessel stands; the tests press the button the card names

GAME_SPEC §13.2 "The button the card names", §13.3 "Gestures". Asked for by the inbox (2026-12-21), from Dev's plays of
`gravimetric` 8, `separate` 5 and `yield` 10.

## 1. The fault

With a vessel in hand, a right click on a crucible or a funnel standing in a flask's neck did nothing. The screen's
`Ui::Impl::pours_into` (`ui_controls.cpp`) took only a target standing on the bench, so the right press fell through to
"put down", which a right press never does. A left click got to the menu through `drop`'s last branch, so a player got
past only by chance. The cards say "right-click the crucible".

The tests missed it because the pupil asked the same rule (`lab::carried_onto_vessel`, a copy of it) which button to
press. The rule said "not a pour", so the pupil pressed left, and the left click happened to open the menu.

## 2. One rule

`lab::pours_into(carried, target)` (`lab/play.hpp`) is now the only rule, for both buttons, for the screen, for the
players that test the tutorials (`carried_onto_vessel`), for the recorder, and for `test_ui.cpp`'s own pupil. The
carried thing is a vessel that pours: not a burette or a pipette, which deliver by their tip, but a drained funnel's
residue is scraped out. The target is any vessel but a condenser that stands within reach. `lab::in_reach` names where
that is: on the bench, on another (a crucible in a flask's neck, a beaker on a balance's pan), under one, in one (a tube
in a bath), or in a circuit. The same function decides what `item_at` finds, so no list of places is kept twice.

Neither button's meaning changes (GAME_SPEC §13.3's table). The right button opens the menu over every such vessel.
The left button pours by hand while held. In a guided step it says "Not now", because the tutorial pours by the menu.
Before this stage, the left button over a vessel standing in another opened the menu instead (`drop`'s last branch).
Smooth was told (its Controls design may change both buttons).

## 3. The button the card names

`TutorialGesture::button` is read from the step's text when the tutorial opens (`name_buttons`, `tutorial.cpp`). For
each item carried onto another, it is the first "right-click …" or "click …" after the "pick up …" that names it. Where
a step carries several things, the one whose words match the thing's id, label or glassware is used. "Pick it up again"
goes on to the next one. Where a step carries the same thing on, the next click that names where it goes is used. A
click on a button's words in quotes, or on a control ("10x"), is not one. Where the text names no button ("Drag …",
"Pour … into …", "the same into tube 2"), the shared rule decides.

Every player presses it: strict and free (`lab::perform`, `Pupil::play`), at a person's pace (`Pupil::person`), and by
keys (`Pupil::keys`: Shift+Enter for the right button). A card and the screen that part now stop the run that tests
them, as they stop a person.

Over the 95 tutorials, 522 items are carried onto another. The cards name the right button for 164, the left button for
169, and none for 189.

## 4. What it found in the 95

Every tutorial played strict with the named button (the person and keys runs are the gate's, `verify_golden.ID` and
`verify_keys.ID`):

| Tutorial | Step | The card said | Now |
|---|---|---|---|
| density_column | 1, 9 | "click the cylinder" (a pour, a tip) | "right-click the cylinder" |
| settle_or_spin | 1, 2 | "click tube A", "click tube B" (a pour) | "right-click tube A", "right-click tube B" |
| size_by_settling | 4 | "click the cuvette" (a tip) | "right-click the cuvette" |

In each, the step's play went through `drop`'s menu after a left press. A person following the card does that too, so
they were never stuck, but the card disagreed with GAME_SPEC §13.3's table and with the right-click every other pour
card asks for. Steps 9 and 2 have the same wording as the steps that failed. Strict runs stop at the first fault, so they
were changed together.

**The steps that ask for a right click onto a vessel standing in another**: 35 carries in 31 steps of 9 tutorials. Each
carries onto a crucible or a funnel standing in a flask, and each now presses the right button where it pressed the left.

| Tutorial | Steps |
|---|---|
| alum | 11, 13, 15, 17 |
| ammine | 12, 14, 16, 18, 20 |
| copper_cycle | 10, 11 |
| gravimetric | 8, 10, 12, 14, 16, 18 |
| ksp | 2, 4 |
| quota | 12, 13 |
| separate | 5, 6 |
| sulfate | 8, 10, 12, 14, 16, 18 |
| yield | 10, 11 |

The cards name the right button for 31 of the 35. The other four are step 14's second carry in `alum` 13, `ammine` 14,
`gravimetric` 14 and `sulfate` 14 ("or 'pour it all' first if any liquid is left"), which the shared rule gives the
right button.

## 5. Records

Every golden record the same, digest for digest: the 94 played strict here against `bench/verify`. `solubility`, which
passes the local time limit, carries only a burner, and is left to the gate. The menu opens by the right button now,
the hand held over the crucible's mouth while it asks (Stage 647). So the person-paced plays of the nine tutorials of §4
move the hand differently. Their SM1 rows are walked on the runners (`make smooth-check`), and only theirs: no other
tutorial's hand changed.

The walk of the nine (run 50916686488) found 29 rows new or worse. The same nine walked on 691's base (689's tip
a60de674a, only this stage's files apart; run 50949839107) tell them apart:

| Rows | Whose |
|---|---|
| `alum` 4, 5 (the bath), 18 (worse); `ammine` 5, 6 (the bath); `quota` 6 (worse) | main's: on the base too (Stage 664 lists them as main's) |
| `gravimetric` and `sulfate` 17, 19, the screen's own | a jump the record holds at 16 and 18, now 2.4 lab-seconds later, so counted a step later |
| `alum` 14, 16; `ammine` 13, 14, 15 (19 on that walk, not on the last); `copper_cycle` 11; `gravimetric` 17, 19 (the crucible); `ksp` 3, 5; `quota` 13, 14; `separate` 6, 7; `sulfate` 17, 19 (the crucible); `yield` 11, 12 | 691's: 18 on the last walk |

Their cause, from the walk's pictures and `separate` step 6 traced a frame at a time: the cards say right-click, so the
person now takes Stage 647's held hand. The beaker is held with its foot just over the funnel's (or crucible's) mouth
while the panel asks, and the funnel under it is drawn empty though it holds 37.8 mL; the frame the panel acts (a tip or
a pour), the beaker eases back smoothly but the funnel is drawn full at once, and a tipped solid arrives at once (Stage
664's open family). The base reached the same tip by a left click, the beaker in front of the funnel, which hid it: these
rows are what a person following the cards has met all along.

The user, through the inbox (question 178, 2026-12-22): "all as recommended": 691 lands with its rows recorded (asked as 21: the sulfate screen's own two were miscounted as its own, and `ammine` 19 is not on the last walk),
their owner Smooth, who fixes them forward in the controls work (a vessel under a hand held over its mouth drawn as it
is; a tip's or a pour's arrival over time). Main's six rows are left as the record had them.

The last walk, on the final commit (dd332447b, with Stage 664 merged; run_stage-691_7bf659778), made the record: the 18
rows with Smooth as their owner (`bench/smooth/*.json`, `owner`), the four a step later, `alum` 19 (the bath) gone. Held
to it, the nine find only main's six.

## 6. Phases

| Phase | What | State |
|---|---|---|
| 1 | The shared rule (`lab::pours_into`, `lab::in_reach`), the screen's and the players' | done |
| 2 | The card's button (`TutorialGesture::button`, `name_buttons`), pressed by every player | done |
| 3 | The 95 played strict: three cards' words (§4); the count of §4 | done |
| 4 | Tests: `test_pour_reach.cpp` (both buttons over five stands, in a step and out; the reader; a card that names the wrong button stops the pupil) | done |
| 5 | Records, the nine's smooth walk (its 18 rows recorded: question 178), gate (run 51015718810), sign-off (inbox request 204) | done |
