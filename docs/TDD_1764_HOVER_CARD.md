# Stage 1764: the outline at once, the card after a rest (GAME_SPEC §13)

**The user (2026-12-30T16:21:09Z):** "When the cursor is over an object, the outline should appear immediately, and the hover card should appear after hovering for a few moments. ... scanning the screen with the cursor should make outlines come and go quickly, but hover cards requires some stability".

The Judge's four points (approved) are the rules below. The wait was main's 0.2 s HOVER_SWITCH_S for every change of card; it is now 0.5 s of rest for a card to come.

## Rules
1. **Outline:** the thing under the pointer is outlined that frame (`outline_over`, read by `outlined_item()`); the ring eases in `FOCUS_FADE_S` = 0.15 s (two thirds of the way at 0.1 s, plainly visible; it is held equal to the cards' own fade by a static_assert, so it cannot change alone). Several rings may fade at once in a sweep. A held or chosen vessel's outline is as on main.
2. **Card:** shown after `CARD_REST_S` = 0.5 s of rest on the same thing. A rest is broken when the thing under the pointer changes, or the pointer strays more than `CARD_STRAY_PX` = 6 screen px from where it came to rest. There is no speed test.
3. **The old card goes in the frame the pointer is on another thing** (it goes whole that frame (cards have no fade); nothing in it catches the pointer). Leaving to nothing keeps main's 0.2 s grace (`HOVER_SWITCH_S`), so a hand crossing a gap to its card's bar does not lose it.
4. **A neighbour under a card wins the pointer** over the card's body. A card's own controls are the exception: a bar (and 28 px of approach to it) and a burner's knobs (within `KNOB_REACH` of a dial) are reached through whatever lies under them, else a card covering a neighbour could never be used.
5. A key that puts the pointer on a thing (`kb_move_to`) shows its card at once and holds it as the pointer moves on to its knob.

## Parts
| part | what | test |
|---|---|---|
| 1 | outline within 7 frames; card at 30..33 frames, not before | `hover card: the outline stands within 0.1 s...` |
| 2 | a straight sweep along jar, flask, beaker, waste: each outlined, no card | `hover card: a straight sweep along the shelf...` |
| 3 | a 3 px tremor keeps the rest; a 12 px wander restarts it; to the flask: the beaker's card gone that frame, the flask's after 0.5 s | `hover card: a shake of 6 px at rest...` |
| 4 | the card steady, shown every frame to its going, neighbours under it won't flicker it | `card hand: a vessel of two layers hovered...` (its path goes round the neighbour under the card) |

## Main's waits that moved (for the inbox's ruling: a changed waiting time is the user's words, not a no_less)
| test | main waited | now | what it guards |
|---|---|---|---|
| `balloon.10` (step 15 of the demo lesson) | 15 frames | 33 | the balloon's card after the hand rests |
| `booknotes.18..22` (focus card readings; burner knobs; layers on a card's bar; the vessel's card back after leaving) | 15 frames each (9 places) | 33 in eight; the pointer low on the same vessel's liquid, its card already up, stays 15 (Judge) | each card's text once the pointer rests |
| `booknotes` (keys' burner card, Stage 1749) | 20 frames after `focus()` | 20 (a key shows its card at once, rule 5) | the knob pressed before the hover's wait |
| `card_hand.1` | pause 0.5 s | 0.7 s; two waypoints round the neighbour, main's way back across kept letter for letter (0.8 s), after two moves of mine along the card's top and down its edge nearest the vessel; the card holds; rule 4 now watched by `hover card: from a card's body onto a neighbour it covers` | the card steady, no flicker |
| `dropper.11` / `dropper.664` (one test: HandPlayer `move` ends 4 frames after arriving; a person then waits) | the answer to `move` (card at once on main's 0.2 s) | `move`, then `wait 0.6` | the dropper's reading at the mark; ruling wanted in the ask, `move` unchanged; the by-hand help and GAME_SPEC "By hand" now say a card needs a rest |
| `hover_outline.4` | 20 frames | 33 | a chosen vessel keeps its full outline with a card up |
| `puzzle_next_1670.15` | 30 frames | 36 | the next puzzle's name card |
| `reference_body.14` | 15 frames | 33 | the reference tab's card |
| `ui.4` (Stage 22, nothing of the lab over the optical pass) | the pointer left where it was | the first pass with the pointer off the bench; a second with it left on the beaker, its ring on it | nothing else crosses what stands, before the card's rest |

## Fail-first
fails on base: hover card: the outline stands within 0.1 s of the pointer coming onto a vessel, its card not before 0.5 s of rest; hover card: a straight sweep along the shelf outlines each vessel as it passes and shows no card; hover card: a shake of 6 px at rest does not restart the wait, a stray past it does; hover card: from a card's body onto a neighbour it covers: the neighbour is outlined within 7 frames, the first card gone, the neighbour's own after its rest
passes on base: card hand: a vessel of two layers hovered, its card steady in place and size from the first frame it shows to the last; the pointer on its bar's top layer and then its bottom tells each, never back; passing over the vessel and off it, no flicker (Stage 779): the hand's way is kept round the neighbour and within the 0.2 s grace; on main the card holds anywhere, so it passes there too; rule 4 is watched by `hover card: from a card's body onto a neighbour it covers`
passes on base: hover card: a card is left with the pointer still moving over the empty bench: it goes within 0.2 s of leaving, not while the hand moves (Stage 1764): it guards main's own 0.2 s grace on leaving, which the stray rule must not lengthen; main passes it
passes on base: balloon: after step 15 of the demo lesson, with the balloon handed in and the burner's card up, a pointer move compares no balloon shape (Stage 1647): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: booknotes: the focus card's readings are its own vessel's, told at its level; the pointer on its liquid tells what is in it, never the air over it (Stage 779): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: booknotes: a burner chosen is turned by its card's knobs: pressed, the pointer carried round the knob's centre, gas and air follow it (Stage 779): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: booknotes: the pointer over a thing shows its card with nothing chosen, kept while over the card, gone away from both; a hovered burner's knobs turn (Stage 779): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: booknotes: the pointer down a card's bar tells each layer's own, top then bottom, and the card at its level off them (Stage 779): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: hover outline: a chosen vessel keeps its full outline with the pointer gone, and no card; the pointer back on it brings the card (Stage 1749): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: puzzle next: on a zoomed view a vessel carried over its place is dropped where the pointer is, not at the raw screen point (Stage 1670): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: reference body: the tab covers the room: a burner card's knob and the tree's items under it are not the room's (Stage 1649): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
passes on base: ui: nothing of the lab is drawn over the optical pass: on the bench only names, outlines and highlights cross what stands there (Stage 22): main's test with a longer wait or the pointer moved off; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case
fails on base: dropper: at a person's pace: standing at its mark by instruments, its readout gives its spread "(+-0.10)" and no class (Stage 1664): main's test with a longer wait; it guards what it did; the review's run shows it fails on main (there `move` already tells the card), so it is here as a fails-on-base case

## Open (named, not built)
Rule 4 asked that a card be placed so it covers no neighbour where there is room. Not built: the bench's cards (about 570 px wide) cover a neighbour on the tightest shipped benches whichever side they stand; the controls exception above is what keeps them reachable. The Judge to say whether a placement stage is wanted.

What a player may meet (Judge, 2026-12-31; no code): a hand that goes straight back across a card's own body loses the card where a vessel lies hidden under it, since the neighbour under the pointer wins (rule 4: a card must not make its neighbour unreachable). The card hand case found it: its first calm route crossed the card's middle and the card went at frame 370; along the card's top, down its edge and across at the vessel's height it holds. Screen's compact card (S3) is much smaller; Judge looks again there at whether it still happens.
