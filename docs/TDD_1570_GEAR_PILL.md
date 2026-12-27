# TDD 1570: the person's pill, each bar beside its gear

GAME_SPEC §13.24 "The person's pill". The user's q1664 A (2026-12-26, through the inbox): one HUD pill, each of
the person's bars paired with its gear, a click to wear or take off, worn solid with a tick and not worn outlined,
no glow; the room's bar apart; a bench without a piece shows it greyed. Built on Stage 1550 (Mishap's gear and the
four bars), whose commands and view it uses and does not change.

## What is built

- `Ui::Impl::GEAR`: goggles/eyes, lab_coat/body, gloves/hands, gas_mask/lungs, with each bar's word and the tree's.
- The layout: `SAFETY_PILL` (two columns of two, left of the clock's), `gear_rect(k)`, `person_bar(k)`; `ROOM_PILL`
  left of it, `safety_bar(true)` its bar. `safety_bar(false)` stays the lungs' bar (Stage 1220's callers).
- `paint_gear`: a flat icon per piece (lenses on a strap, a coat, a glove, a mask), solid on the "on" fill with a
  green tick when worn, an outline when not, greyed (0x5c5c5c) when the bench does not put it out.
- The recorder's bar (end step, stop, discard) moves left of the room's pill (`recorder_button`), where the pills
  stood over it: a step may record a piece worn (the gate's recorder.3 and .5 found a press on "end step" taken by
  the room's bar). The icons are drawn as filled shapes, not lines (view.9 holds the top bar free of the bench's lines).
- `gear_press`: before the clock's buttons; a piece offered sends `wear` or `take_off`, a refusal shown as the
  message; one not offered takes the press and does nothing.
- `Ui::locate` and the tree: `gear:<piece>` (label "goggles", "lab coat" ...; value "worn", "not worn", "not on
  this bench") and `safety:eyes|body|hands|lungs|room` (label "your eyes' health" ...; value as Stage 1220's).

## Tests (`native/tests/game/test_gear_pill.cpp`, failing before the build: no `gear:` element existed)

1. A person-paced walk (24 frames to each piece, then a click): each piece worn, said "worn", taken off again; the
   five bars told whose they are, at 100 %.
2. A bench putting out only the mask: the goggles are "not on this bench", a click on them leaves the lab's digest
   as it was; the mask is worn by a click; a bench with no gear puts none out.
3. Every piece and bar inside the top band (10 to 62 px), none overlapping another, all left of the clock's pill.

## Left out

- What harms the eyes, body and hands: Stages 1551 (burns) and the spill stage. Until then those bars stay full.
- Three of the four pieces do nothing yet: only the mask spares the person (the lungs' bar in bad air, Stage 1550).
  The gloves bite with Stage 1551's burn table (which reads this stage's `in_hand`, 1559, with the worn gloves), the
  goggles and coat with the spill stage. The pill shows all four, as the inbox signed 1550 to have them.
- No screenshot or Godot look while the user plays (the inbox's hold on this machine); the look is asked of the user.

## Records

None moves: the lab is untouched, and no record holds the top bar's pixels.
