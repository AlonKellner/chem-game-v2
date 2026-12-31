# Stage 1764: the outline at once, the card after a rest (GAME_SPEC §13)

**The user (2026-12-30T16:21:09Z):** "When the cursor is over an object, the outline should appear immediately, and the hover card should appear after hovering for a few moments. ... scanning the screen with the cursor should make outlines come and go quickly, but hover cards requires some stability".

The Judge's four points (approved) are the rules below. The wait was main's 0.2 s HOVER_SWITCH_S for every change of card; it is now 0.5 s of rest for a card to come.

## Rules
1. **Outline:** the thing under the pointer is outlined that frame (`outline_over`, read by `outlined_item()`); the ring eases in `FOCUS_FADE_S` = 0.15 s (two thirds of the way at 0.1 s, plainly visible; it is held equal to the cards' own fade by a static_assert, so it cannot change alone). Several rings may fade at once in a sweep. A held or chosen vessel's outline is as on main.
2. **Card:** shown after `CARD_REST_S` = 0.5 s of rest on the same thing. A rest is broken when the thing under the pointer changes, or the pointer strays more than `CARD_STRAY_PX` = 6 screen px from where it came to rest. There is no speed test.
3. **The old card goes in the frame the pointer is on another thing** (it starts to fade that frame; nothing in it catches the pointer). Leaving to nothing keeps main's 0.2 s grace (`HOVER_SWITCH_S`), so a hand crossing a gap to its card's bar does not lose it.
4. **A neighbour under a card wins the pointer** over the card's body. A card's own controls are the exception: a bar (and 28 px of approach to it) and a burner's knobs (within `KNOB_REACH` of a dial) are reached through whatever lies under them, else a card covering a neighbour could never be used.
5. A key that puts the pointer on a thing (`kb_move_to`) shows its card at once and holds it as the pointer moves on to its knob.

## Parts
| part | what | test |
|---|---|---|
| 1 | outline within 7 frames; card at 30..33 frames, not before | `hovercard: the outline is at once...` |
| 2 | a straight sweep along jar, flask, beaker, waste: each outlined, no card | `hovercard: a sweep...` |
| 3 | a 3 px tremor keeps the rest; a 12 px wander restarts it; to the flask: the beaker's card gone that frame, the flask's after 0.5 s | `hovercard: a rest, a shake, a move to the neighbour` |
| 4 | the card steady, shown every frame to its going, neighbours under it won't flicker it | `card hand: a vessel of two layers hovered...` (its path goes round the neighbour under the card) |

## Main's waits that moved (for the inbox's ruling: a changed waiting time is the user's words, not a no_less)
| test | main waited | now | what it guards |
|---|---|---|---|
| `balloon.10` (step 15 of the demo lesson) | 15 frames | 33 | the balloon's card after the hand rests |
| `booknotes.18..22` (focus card readings; burner knobs; layers on a card's bar; the vessel's card back after leaving) | 15 frames each (7 places) | 33 | each card's text once the pointer rests |
| `booknotes` (keys' burner card, Stage 1749) | 20 frames after `focus()` | 20 (a key shows its card at once, rule 5) | the knob pressed before the hover's wait |
| `card_hand.1` | pause 0.5 s | 0.7 s; two waypoints round the neighbour | the card steady, no flicker |
| `dropper.11` | none (card at once on main's 0.2 s) | `wait 0.6` after the move | the card's reading at the mark |
| `hover_outline.4` | 20 frames | 33 | a chosen vessel keeps its full outline with a card up |
| `puzzle_next_1670.15` | 30 frames | 36 | the next puzzle's name card |
| `reference_body.14` | 15 frames | 33 | the reference tab's card |
| `ui.4` (Stage 22, nothing of the lab over the optical pass) | the pointer left where it was | moved off the bench: a ring is drawn at once now | no lab ring over the optical pass |

## Fail-first
fails on base: the three `hovercard` cases (the outline waits 0.2 s, the card is at once at 0.2 s).
passes on base: none of the new cases.
Main's tests changed above pass on base with their old waits and fail on this branch until patched (they are the table's rows).

## Open (named, not built)
Rule 4 asked that a card be placed so it covers no neighbour where there is room. Not built: the bench's cards (about 570 px wide) cover a neighbour on the tightest shipped benches whichever side they stand; the controls exception above is what keeps them reachable. The Judge to say whether a placement stage is wanted.
