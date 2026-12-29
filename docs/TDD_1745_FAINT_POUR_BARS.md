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

## Tests (`test_faint_bars.cpp`, 18 cases; main's cases run first and none is changed)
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
passes on base: faint pour bars: Escape puts the vessel back as today (Stage 1745): it holds main's Escape, which the stage must keep. ("cancel" is not on the screen while the pair is faint, nothing being pinned; test_actions.cpp holds it.)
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
