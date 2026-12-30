# Stage 1745: faint pour bars before the press (GAME_SPEC §13.26)

**Why (the user, approved "A"):** a held vessel over another showed a grey card; the pour's bars came only at the press, so a hand aiming
had to press first and aim after. Now the POURING vessel's pair of bars stands faintly in place of the card as soon as the held vessel is
over a target it can pour into; the target's pair comes at the press.

## Rules (Judge's, as built)
1. Held over a pourable target with no choices pinned: the pouring vessel's pair stands faintly (FAINT_ALPHA 0.62), the card is gone.
2. A press on the pair chooses a height anywhere in its rectangle between the bars' top and foot (the words included: left of the centre
   line is the mL side); it pours down to it, with line, words and snap as after the press. At or below the foot, and on the target: all, as today.
3. A press off the pair works as today. At the press the bars become whole, at the same x/y (no frame jumps, SM1).
4. The cup stays over its target while the pointer is on the pair's rectangle (`pair_zone()` joined with main's zone); leaving by place alone
   lets card and bars go, eased. No rails in the faint state. The held vessel's own label fades with it (as in a running pour).
5. The round of choices stays; "cancel", Escape and setting down are as today. A press on a choice is that choice, never a height.
6. The "pour it all (hold: by hand)" button held uses the same bars. Pairs with no pour bars (burner, dropper) keep their card.

Mended on the way: `chips_rest_frame` re-anchored the pair mid-pour (a rest re-fire moved it 63 px about 0.2 s after the press): now only when not pouring.
The height is read after the side (layers column or mL column) is set.

## What is lost
While the pair is faint the slider and the "about N mL, by hand" reading of an instruments bench are not drawn (the card is gone); the pair's
words say the amounts. The keyboard / screen-reader way is unchanged and held by the cases using `panel:slider@` and `panel:amount`
(test_ui.cpp, test_a11y_gaps.cpp, test_text_player.cpp, others), which pin the choices first (rule 11a: the card goes only with none pinned).

## Tests (`test_faint_bars.cpp`, 22 cases; main's cases run first and none is changed)
Faint pair held, no card, leaving eases out; a press off the bars as today, bars whole at the same place; a press on a height pours to it
(monotone sweep, mL and layers columns, at the layers' boundary the whole upper layer: 29.49 mL, the mL column there 0.01); glide, leaving,
carried-past sweep (150 px/s shows the pair, 400 and 1200 never); the words; each layer's own colour; no rails; label fade; Escape/cancel;
the 40 % reading (the print scale: 166 printed = 154 true; source says "100 mL left", target's words against the true volume);
the "100" word; the hold-by-hand button.
**Not tested:** test 6 (a neighbour under the pair's rectangle): puzzle 2's neighbours stand 170 px under the pair's foot, so the case counted
zero; dropped (Judge allowed it) rather than left passing on nothing. Test 10 (puzzles won by a hand taking 2 s to aim) is carried by the
sweep and the still-press cases above and is not a separate play.

passes on base: faint pour bars: a press off the rest point and a tremor of 1 to 3 px pours all of it, as on main (Stage 1745): it holds main's pour-all for a tremor, which the stage's aim (bar_follow's shake guard) must keep; the review's blocker was that the stage could break it, and this case is what proves the mend.
passes on base: faint pour bars: the words stand where the press leaves them (Stage 1745): it holds the words as main's press leaves them, which the stage must keep; before the press main shows no pair, and its words after the press are the same
passes on base: faint pour bars: leaving the pair and letting go at once sets the vessel down where the pointer is (Stage 1745): it holds main's setting-down, which the stage must keep; on main there is no pair to leave
passes on base: faint pour bars: Escape puts the vessel back as today, and a press on the choice 'cancel' is that choice, never a height (Stage 1745): it holds main's Escape and main's cancel (choices closed, vessel still in hand, nothing poured, both amounts kept), which the stage must keep. "cancel" IS on the screen while the pair is faint (an earlier note said it was not: untrue, mended by Judge's request 1974); the case presses it and checks the choices close, the pair goes, the vessel stays in hand and no pour begins in 120 frames. Run with the chips' handler turned off on purpose (ui_press.cpp: `chips_press` never taken): the case FAILS ("the pair is gone after cancel"), so it sees the fault it is for; the handler is back.
passes on base: faint pour bars: the faint pair has no rails (Stage 1745): on main no pair stands before the press, so no rails are drawn there either; it fails only if the stage's faint pair were to draw rails
passes on base: faint pour bars: the height sweep on the layers column and on the mL column pours less the higher it is pressed (Stage 1745): it holds the pour's heights after the press, as main has them (a hold then aim); the stage must give the same answers from one still press, and the boundary case above fails on base
passes on base: faint pour bars: the 'pour it all (hold: by hand)' button held brings the same bars (Stage 1745): main's held button already shows the bars; it holds that this stays so beside the faint pair

## Review of 636fc47d0 (Opus), mended
- Blocker: the shake guard measured from the pair's anchor; it now measures from the press (`bar_press_y`). Test: a press off the rest point then 1 and 3 px of tremor pours all.
- A press let go between two frames cleared nothing; `stop_pouring` now clears the kept pair and the aim, and every press resets the aim. Test: a tap on a height, then a press on the target pours all.
- The faint pair's line and words stay whole through the press, its rails ease in from nothing (no frame jumps).
- `faint_last` is dropped if its item index now names another item or none (a rollback).
- Dead `keep` and `faint_hold` removed. The cup stays over its target only while the pointer is on the pair's rectangle (not on the way to it): rule 4 says so.
- GAME_SPEC §13 now has the rule; the CHANGELOG entry stands under its title. The bare-bench case checks the beaker's place.

## Review of e3dad6247, mended

- Blocker: the shake guard's `bar_press_y` is the pointer's own height (`pointer_screen_y`), not the cup's (`py` carries `hold_oy`, easing off over ~0.15 s after the pair); case: rest on the bars, return, press within 2 frames, then a 1-3 px tremor, still pours all.
- Comment on the hold now says "the pair's rectangle". The cancel case is added (above).
- Snap wedges: on main they appear with the pair at the press, eased with it (the pair is new then). With 1745 the pair is already there, so they would have shown at 62 % at once: a new situation, mended: they ease in from nothing like the rails (`bar_wedge_cmds`). The spill warning's triangle belongs to the TARGET's pair, which is new at the press on main and here alike, drawn whole after its ease on both: main's reading, left to the smoothness stage. The line/words/rails ease has no test of its own beyond the frame-jump case.

passes on base: faint pour bars: a press soon after leaving the bars and a tremor still pours all of it (Stage 1745): it holds main's pour-all for a tremor after a visit to the bars, which the stage's aim must keep; main has no pair to visit, so it passes there, and it fails only with the shake guard measured from the cup's height (the review's blocker).
passes on base: tap held: at a person's pace, a hand's 1 to 3 px tremor at the press chooses no line, a real move does, also after a pour at another height (Stage 1745): on a 250 mL beaker the line's snap to the held volume hides the stale press height's drift, so no fill differs on main; the case holds the outcome, begin_bar_press the cause

## Review of 041e9fc22, mended (the third blocked round)

- **Blocker: the water tap's fill never set `bar_press_y`.** `bar_follow` serves a pour's bar and a tap's fill alike, but only `hand_frame` set the press's own height. Now one function, `Ui::Impl::begin_bar_press()`, begins a bar's press and sets together what `bar_follow` reads (`bar_press_y` = the pointer's own height, `bar_armed`, `bar_still_s`, `bar_aim_held`); `hand_frame` and `begin_tap_fill` both call it, and nothing else writes `bar_press_y`. A new kind of start cannot miss it.
- **The tap case** (`test_ui_tap_held.cpp`, "a hand's 1 to 3 px tremor at the press chooses no line…"): a fill pressed, a 1 and a 3 px upward tremor, nothing is chosen; a real move then sets the line; run also straight after a hand's pour at another height. **It passes on 041e9fc22 too** (run with the tap's start on the old three lines: 8 of 8 pass). The review's reading, taken: the drift of a pixel or three is hidden on this 250 mL beaker by `bar_line`'s snap to the held volume (up to 6 px), not by `BAR_NEAR_ML` (which this text said first, wrongly). A case that shows the stale height needs a vessel whose marks are about 3 px apart (a 100 mL measuring cylinder): owed, and the cause is held by the single start in the meantime.
  passes on base: the tap tremor case.
- **The line's leap after a hold (review, major, b56d1e044):** right: `hold_oy` is this stage's own (non-zero only through the faint pair), so `bar_y = sy(py)` in `begin_tap_fill` brought a fault in: a tap pressed within a few tenths of a second of leaving the pair carried the leftover offset into `tap_bar_target`. Mended: `bar_y = pointer_screen_y`, the pointer's own height, which is what `sy(py)` is on main. No case shows it yet (it needs a tap reached within ~0.3 s of the pair, which the person's pace of the tap cases does not do): owed beside the cylinder case.
- **Minor: the wedges' (and the word "all"'s) alpha across the press** is now read off the draw list from the press, frame by frame (`faint pour bars: the wedges and the word 'all' ease with the press, no frame jumps`). With the wedge ease removed on purpose (`bar_wedge_cmds` empty) the strongest one-frame jump is 158 and the case fails; with it, 17.

## Review of e53c0bc08, mended (the fourth round) and the two sweeps (Judge, 2026-12-29)

The fourth review found one blocker, one major and two minors; Judge ruled them mended, and that four rounds each finding one more edge of
the same thing (a press that does something other than the bars showed) be held by two sweeps instead of by cases.

- **Blocker (the hidden slider by keys).** While the pair stands the header is not drawn and a pointer's press there is the pair's, but
  `locate` and `names_now` still offer `panel:slider@`. A key's press is a pointer's at its place (`kb_pressing`); `chip_at` now covers the
  header for it, so a key on the slider pins the choices and moves it, as on main (GAME_SPEC §13.18, "Every slider by the arrows").
- **Major (the 8 px band above the top).** `faint_rect` reaches 8 px above the bars' top but the height was read only below it; a press in the band
  poured all. A press above the top is now the top (`bar_target` clamps it, as it does in a running pour); at or under the foot is all.
- **Minors.** GAME_SPEC §13.3 carries the faint pair's note; the cancel case checks `held:beaker`.
- **Sweep A, by pointer** (`sweep A by pointer ...`: two cases, the layers bench and puzzle `pour_apart`, each in 48 parts that run beside each other, `// ctest: parts 48`; it ends after three lines that fail):
  every point of the pair's rectangle (240 x 316 px) and 12 px round it on a 4 px grid, and each pixel within 3 px of an edge, pressed and
  held 10 frames. A pour begins exactly inside the rectangle; the higher the press the more is left in each line (the layers column's
  "% of the layer" starts again once, at the layers' boundary); above the top is the top's, at or under the foot is all of it. One probe is 0.08 s
  (the lab put back from its resume point, the vessel carried over the target, the press). Run against the unmended band it fails
  ("above the bars' top the press is the top's: 0 against 78").
- **Sweep B, by keys** (`sweep B by keys ...`): each of the 27 elements the tree offers, pressed by Enter and the four arrows from the same standing:
  an element has a place on the screen; only pour and gentle pour (Enter) change what the vessel holds; the slider's keys pin the choices and keep the
  vessel in hand. Run against the unmended header it fails (held 0, slider 0).
- **What main says of them.** Sweep A has no answer from main on the runners: the fail-first shard was ended after about 42 s (exit 143, four runs, GitHub 52661072048, 52661691249, 52667369640, 52669147851). The cause was found afterwards, locally, with main's `native/game/src` under the stage's tests: the test's own grid loop. On main the pair's columns are not found, `k.foot` is garbage, and `grid()` stepped a float that no longer grew (`t += 4` at 1e8), pushing without end (12 GB in 20 s under `/usr/bin/time -l`): not the game's memory. `grid()` now refuses a layout that is not a screen's, and the sweep begins with one press at the pair's middle; on main it ends there, `FATAL ERROR: REQUIRE( ...isfinite... )`. The runs were not made again on GitHub (Judge). Both mutations stand as the proof: the band reverted fails sweep A ("above the bars' top the press is the top's: 0 against 78"); `|| kb_pressing` taken out fails sweep B ("panel:slider@0.5 by key N: pins the choices ... (held 0, slider 0)").
- What the sweeps found: no fault of the game beyond the four review items. The faults were the oracle's own: the rectangle's left edge (x 670, 14 px under the mL column, not 13), the choices' buttons that cover the pair where they meet it, and a pixel exactly on an edge, which the float round trip decides (one pixel either side is held).

## Round 5 (a30b6d0bb), mended: one rule, `pair_takes` (Judge, 2026-12-30) (its `kb_pressing` lines replaced by Round 6)

The fifth review's two blockers had one root: the pair asked about keys in one place (`chip_at`) and in no other. Now **a key's press is never the pair's**:
`Impl::pair_takes(x, y)` = `faint_bars() && !kb_pressing && faint_rect().has(x, y)`, and nothing else asks `faint_rect()` at a press. Every use in the press and hover paths, with what a pointer does there and what a key does:

| place | pointer | key |
| --- | --- | --- |
| `chip_at` header (ui_controls.cpp) | the header is not drawn while the pair stands: its press is the pair's | the header stays a press (`|| kb_pressing`): the slider pins the choices as on main |
| `pair_takes` at the target (ui_press.cpp, the carry's press) | a press on the pair's rectangle is on the vessel it stands for, over a neighbour too | as on main: `item_at` |
| `pair_takes` at `at_height` (ui_press.cpp) | a press on the columns picks that height (above the top is the top) | no height: as on main, the pour takes the aim of its own |
| `faint_kept` (ui_press.cpp) | the pair stays where it stands, eased to whole | false: the pair eases in as on main |
| `zone_has`/`pair_zone` (hover hold, ui_controls.cpp) | the hover is held anywhere in the pair's rectangle | the same (hover, not a press: the keys' hover is the vessel's own) |
| `on` of the cup's hold (ui_controls.cpp:1030) | the cup stays over its target while the pointer is on the rectangle | the same (it moves the picture, no press) |
| `faint_bars()` in ui_flat, ui_labels, ui_paint, ui_readout | what is drawn (colours, the held label, the header): the same for both | the same |

The journal: a key's press was recorded as a plain pointer event, and a replay read it as a pointer's. It now carries `MOD_KEYS` (32) in the event's mods beside `MOD_SCREEN`, set where the event is recorded from `kb_pressing`, and `Ui::pointer` turns it back into a key's press in a replay. An older journal has no such bit and replays as before. **Replaced by Round 6 below:** the replay does not set `kb_pressing` (which goes with `kb_focus`, not journaled) but its own `replay_keys`, read by the faint pair's rule alone; the claim that a replay of a key's press cannot go another way than the play is withdrawn (`names_press` still skips a badge over a focused square in play and not in a replay, as on main).

Tests: sweep B presses 100 squares under, beside and at the edge of the pair with the vessel held: on an empty one inside the pair nothing pours (beside it a vessel's own reach is main's) and the vessel is put down; `a key's press on the hidden slider is the keys' in a journal, and replays to the same bench` plays the slider pinned by a key, takes the journal, replays it to every record and finds the choices pinned and the vessel in hand (with `MOD_KEYS` not recorded it fails: the replay puts the vessel down). Sweep A has no wall clock: its probes are its grid's count, which it prints. Not shown: the reviewer's own path (a vessel held over the target by keys, an empty square under the pair, Enter) does not pour or pick a height here with `!kb_pressing` taken out of `pair_takes`, so sweep B's squares do not fail with it out; the rule stands by the table above. No journal golden moved.

passes on base: faint pour bars: a key's press on the hidden slider is the keys' in a journal, and replays to the same bench (Stage 1745): on main the slider is never hidden, so a key's press always pins the choices and a replay of it is the same bench; the case guards what the stage adds (the faint pair hides the slider, `pair_takes` keeps the keys out of the pair, `MOD_KEYS` keeps the keys' press a key's in the journal). It was shown failing by the mutation on the stage: with `MOD_KEYS` not recorded, the replay puts the vessel down and `verify()` is false.

## Round 6 (dd26dc549), mended: two flags, not one

The sixth review found that the round-5 mend, a replay setting `kb_pressing`, broke what stood: `kb_pressing` goes with `kb_focus`, which a journal does not
keep, so in a replay every name, badge and card (`names_press`, ui_name_cards.cpp) was skipped, an Enter on `element:Cu` opened no page and an Enter on a reaction badge
took up the vessel under it. (The Judge's own order, "turned back into kb_pressing in the replay", asked for it; he withdrew it.) There are now **two**: `kb_pressing`
(played: a key's press, with the keys' focus, read by names, cards, the drawer and the tap, unchanged) and `replay_keys` (a replay of a press with bit 32, MOD_KEYS), and
`press_by_keys()` is their either; the faint pair's rule (`pair_takes`, `chip_at`'s header, `faint_kept`) reads `press_by_keys()`, everything else `kb_pressing` as on main,
which a replay leaves false as it always did.

- **Replays held against main** (play, then replay; the same bench and the same panel or page): the element's page by Enter (`name cards: Enter on a focused element
  name opens its page, and a journal of it replays ...`), the reaction badge's panel by Enter (`reaction signs: Enter on a focused badge pins its panel ...`), the slider
  pinned by keys (the round-5 case). The first two pass on main, guards; each fails with the replay setting `kb_pressing` (round 5's mend), shown by that mutation.
- **The squares of sweep B:** on each empty square inside the pair, a key's Enter puts the vessel down (it is out of the hand and stands over that square: a put-down
  falls to the bench's face, so x is read) and pours nothing; counted inside the pair only, at least one. Shown failing with the flag taken out of `pair_takes`: the
  vessel stays in hand on each (the press and its release come in one call, so the volume could never show it, as the review said).

passes on base: name cards: Enter on a focused element name opens its page, and a journal of it replays to the same page (Stage 1745): a guard, main's own behaviour.

passes on base: reaction signs: Enter on a focused badge pins its panel, and a journal of it replays to the same panel (Stage 1745): a guard, main's own behaviour.

Not done, said: the seventh review's minor asks Shift+Enter on a vessel standing under the pair, its choices checked to be that vessel's; the vessel-under-the-pair path is main's own `item_at` and sweep B presses those squares, but checks nothing of them. Left to the Judge's ruling.
