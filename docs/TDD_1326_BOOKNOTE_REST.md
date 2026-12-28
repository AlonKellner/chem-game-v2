# TDD 1326: A booknote rested on, a panel slid in (Stage 1326)

GAME_SPEC §13.1 "A booknote rested on, a panel slid in"; invariant `SM1` (nothing on the bench changes at once).
Built on Stage 779 (`origin/stage-779`), which reworks the booknotes.

## The request

Main's smooth walk (run 51756889526, main 7317ed816) had 49 rows of the screen's own at a step's start, in a few sizes
(131.6, 106.2, 155.3, 78, 89.2, 72.4), in 23 experiments (Watch's group A: antacid, battery, buffer, calorimeter,
carbonate, carbonate_curve, conductivity, copper_cycle, demo, gravimetric, hydrate, hydrogen_volume, molar_volume,
quota, redox_titration, separate, separating_funnel, standardise, sulfate, titration, titration_curve, vinegar, yield).
Screen's pictures of the 131.6, 155.3 and 106.2 kind showed the cabinet:

- **A brush** (carbonate_curve, demo, quota): the Supplies opened at once as the tutorial's hand crossed its booknote
  on its way elsewhere, and shut about 70 ms later.
- **A reach** (oxygen_chlorate steps 4 and 7): Storage opened at once over the balance as the hand went to a solid in
  it, and stayed open: one frame, no pair.

The inbox (2026-12-25): "The mend is the panel itself: a brushed tab should not snap open. Use a fade in and out, or a
short rest before opening, as the booknotes' hover intent wants. Changing the hand's path so it avoids tabs may come too,
but never instead: a real person's pointer brushes tabs. Keep at least one person-paced test whose path does brush a tab
and shows no jump."

## The rules

1. **A rest opens a booknote.** The pointer over a booknote opens its panel once it has rested there
   `lab::BOOKNOTE_REST_S` (0.15 s). The rest is timed by the screen's own clock (`notes_clock`), stepped at the top of
   every frame, a frame kept for the lab's batch or run beside it too. While the pointer rests on another side's
   booknote, the panel open on that side stays. The keys' focus on a booknote or a name in its panel, and a press on a
   booknote, open at once: they are no brush, and leave the panels where they put them at once (no slide: a press's frame is
   the hand's act, which the walk looks at afresh).
2. **A panel slides.** Supplies and Storage slide in from their edge of the screen over
   `lab::PANEL_SLIDE_S` (0.2 s, eased by smoothstep) and slide back as they shut. What they cover of the bench moves with
   them: the pass's panels (`room.panels`), their ruled glass, the panels' own bodies and drawing (`onto_screen`). As the walker halves its frame, the change of a tile at the panel's edge
   halves too: no row.
3. **A press means what is drawn** (Screen's review). While a panel slides in, a press, the panel's names and what lies
   under it go by where it is drawn (`hit_open`, `hit_shift`); once it settles, by where the hand has it. Sliding shut it
   is shut: its card and what it covers drawn going, its words gone at once, nothing of it pressed or named (a shut panel's
   elements are not in the tree, §13.1; D28: nothing painted the tree does not tell. SM1 reads the pass, not the words).
4. **A jump rests without time.** A play or a test that jumps (no frames between its moves: `lab::bring_into_sight`,
   `way_by_note`'s glide, `scroll_to`, the tests' `reach::locate`) rests by `Ui::hand_rests(seconds)`: the rest passes
   with the lab's time standing, and the panels are drawn where they settle. It is journaled as an input (`in.h`) and a
   screen replay rests there too. A person-paced hand (`verify`'s person, the text player) rests through frames, then
   waits out the slide before it goes on into the panel.
5. **What does not slide.** The details (opened for a thing chosen, its readout: every control of an item's, opened as it is
   chosen, would have waited a fifth of a second to be pressed; the walks' rows were the cabinet's), the clock's menu (Stage 779: a card under its pill, the screen's own, outside SM1's bench)
   and an opened circuit (opened by a press, beside the cabinet) open and shut as before.

The hand's path is unchanged: a person's pointer brushes tabs, and the screen does not open for it.

## Tests

`native/tests/game/test_booknotes.cpp`, all at a person's pace, frame by frame:

| Test | Holds |
|---|---|
| a hand that brushes a booknote ... opens no panel at any frame; one that rests there opens it | a 67 ms crossing of the Supplies' tab, four frames over it, opens nothing; a rest opens it at 0.15 s, within a frame. Failed first on 779 (a frame over the tab: open) |
| a panel opened slides in from its edge over frames ... and slides back as it shuts | the pass's own rectangle of the Supplies: no step past a fifth of its travel, at least 10 frames each way |
| while a panel slides in, a press where it is not yet drawn is the bench's | 0.1 s into the slide the search box's settled place is not the search box; settled, it is |
| the keys' focus on a booknote opens its panel within a frame | no rest for the keys, no slide |
| a hand that comes to a booknote and presses it at once ... opens its panel within a frame | the control of the look: open by a press, no rest, no slide |
| a beaker dragged onto the Storage booknote and let go at once ends as it does let go there after a rest | Stage 1248's carry: a drop before the rest goes where one after it does |

The host's own (`engines/godot/tests/test_host_smoke.gd`): the wheel over Supplies rests on its booknote first; the
friend's replay plays a recorded take from the Supplies as recorded (its rest journaled).

## Records

- **No digest moves.** The person-paced plays' screen time does (`data/times.json`: a rest and a slide at each panel a
  person reaches): made again, listed below.
- **Smooth walk**: group A's experiments walked on the branch; no row recorded (made smooth, never recorded).

| Record | Moved |
|---|---|
| `data/times.json` | made again on the runners (`records_fan.py times`, every experiment's person run): 120 lines, each a few seconds of screen time more (a rest and a slide at each panel a person reaches); minutes the same where the gate held them (boiling_point 4, divider 2, kc 4, manometer 1, mountain 2, salts_ph 4, spectra 3) |

**Walks.** Group A's 23 experiments and oxygen_chlorate walked on the branch (at 36fb2e707, where the details slid too):
nearly all of the 49 rows gone (antacid 5/15, battery 7, buffer, carbonate_curve, copper_cycle 13, demo, quota,
redox_titration, separate and the rest). Seven stood with every panel sliding, so not a panel's: gravimetric and sulfate
17/19 (78: body 37 mid-bench), hydrogen_volume and molar_volume 4 (72.4), battery 5 (131.6: a wire lead gone at once as the
resistor goes in): given back to Watch's list. buffer, redox_titration, antacid and separate walked again on the narrowed
branch (the details not sliding): no row of the screen's own, so none of group A was the details.

**A quick click on a tab (the merge with 1341 and 1349).** Their hand-player tests move to the supplies tab and click at
once. Sliding in, the cabinet is drawn over its own tab for the middle of its slide (its left edge at `60 - (1 - e) 572`),
and a press is taken by a panel (`to_panel`) before a booknote (`booknote_press`): the click went to the cabinet and pinned
nothing (the second click, the slide settled, pinned it: the pin read inverted). Now a sliding panel does not take a point
of a booknote's own rect (`Impl::on_booknote`, in `to_panel` and `panel_over`); a settled one is as before (the clock's
menu still covers the details' tab where it does). The two tests, unchanged, are the fail-first.

**Gate.** faecce675d: every entry of the stage's own passes, the host's suite too; next_body.10, rekey.2 and
verify_keys.effusion fail on Stage 779's own gate as well (Screen's).

## Open

- The user's look: the rest changes how the tabs feel (Screen's review). A person-paced control test opens by rest and
  by press (above).
