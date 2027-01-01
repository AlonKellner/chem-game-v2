# Stage 1812: every part of a vessel, with its share, by resting on its title

The user, 2026-12-31/2027-01-01: the title names the largest part ("97 % water"); resting on it should open every part with its
everyday name and its percentage, largest first. A vessel in the hand keeps its tags and title. GAME_SPEC §13.26; the inbox, request 2193
(refused as asked too early: this is its remainder).

## What it does

1. **The parts card.** A pointer rested 0.5 s on a vessel's title (within 6 px of where it came to rest, as every card) opens a card under
   it of every part of the whole (layers and solids together, as the title counts them): "share  everyday name  formula", largest first,
   twelve at most, "N more not listed". A trace is "< 0.1 %", a mass the bench hides "? %", a vessel whose contents the bench hides has none.
   A compound's row opens its page (left press). It stays while the pointer is on the title, the card or between; it is not opened while a
   vessel is in the hand or the second card is open (the second card wins). One code (`share_rows`) writes the rows of this card and the second card.
2. **Tags and title stay on a vessel in hand** and travel with it (Stage 1812's first commit).

## Tests (each fails on main: no such card, no title on a carried vessel)

| test | what |
|---|---|
| a title rested on opens the whole list... | 0.15 s of rest: none; 0.6 s: the list; shares largest first, sum 100 within rounding, at least two parts; the pointer leaves: it goes |
| a vessel carried keeps its title in every frame... | take, carry 60 frames, set down: the title is there in every frame, steps without a jump of more than 30 px |
| Stage 527 (test_threaded.cpp) | one changed line: both screens rest 240 frames before their draws are compared, as the tags now ease with frames; no less is asked |

## Not built here

Stills of the built screen and the pace-hold/fail-first runs are the Judge's remaining asks; the second-card rows' edge cases (trace, hidden) are
checked by reading only.

passes on base: threaded: the pour panel's pour runs beside the frames: the panel away, the pour drawn as it goes, nothing waited for; a pointer and keys meanwhile done after it in their order, a second pour among them, as on a screen that waits (Stage 527): it is main's own test with one line changed (rest frames 240 before the two screens' draws are compared); it passes on main because main's tags do not ease with frames there; it is not a test of this stage.

## The slot_card gesture (Watch's finding on main, gestures_4.1)

By hand at a person's pace (`bar boundaries: at a person's pace, a slot rested on opens its compounds' card...`, Stage 1773) a player still reaches a compound
on the second card and its press opens the page: the way is whole. Only the script aimed at the bar's old place: Stage 1798 widened the hover bar's columns
by 24 px each, so the layers' column is 60 px right of the mL column's middle (`HOVER_LAYERS_DX`), not 36; the script's `+36,-40` fell on the mL
column, no second card opened, and the press went to the vessel. The script says `+60,-40` now; the gesture stays. The new gesture `parts_card` does the same for the parts card.
