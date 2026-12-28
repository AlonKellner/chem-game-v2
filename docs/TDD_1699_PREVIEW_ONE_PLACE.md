# TDD 1699: a preview's place matches one entry

Session Year1, S4 (the hover wiring) part A: the two minors Stage 1691's review left. GAME_SPEC §13.28 ("A page's preview"), §18 NC1.
Part B (the hover wiring itself) is not in this stage: the existing name card shows a different head and its replacement would change tests that
exist (44 test files touch name cards, hover or focus); it waits on the Inbox's answer (question 1869). No kernel or lab behaviour changes and no
record moves: nothing calls `show_preview` yet.

## What is built

1. **One entry for a place (A1).** `Ui::show_preview(species, x, y)` matched the first entry of the species within 0.5 px of the place asked, and
   shut the shown entries that did not match it. Two entries of one species 0.8 px apart (one fading, one shown) asked for between them (0.4 px
   from both) both matched: the fading one was turned back on and the shown one kept, so two cards stayed shown. The place is now matched to ONE
   entry: of those within 0.5 px, the one shown, else the nearest; every other shown entry is shut and fades out from the share it has.
2. **The anchor rule (A2).** `ui.hpp`'s comment says what only TDD 1691 did: the place is the card's identity, so the caller gives the same place each
   frame, fixed while the word stays (the word's own rectangle, never the pointer). A place moving 0.5 px or more a frame starts a new card from
   nothing every frame, so the preview never becomes visible and leaves faint cards; a name's card allows its word `FOLLOW_PX` (2 px). The
   future caller obeys it.

## Tests (`native/tests/game/test_compendium_preview.cpp`, name ends `(Stage 1699)`)

- `preview: two entries of one species within half a pixel of the place asked (one fading, one shown): exactly one stays shown, NC1 held`: entries
  at 300.0 (fading) and 300.8 (shown), asked at 300.4; for 30 frames at most one card is whole, at most two are drawn, the end has exactly one card,
  the species' strongest share steps no more than NC1 allows (a pairwise step: `cards::check_NC1` takes the first share as moving from 0), and shut,
  the card is gone.

## Runs

- On main's code (the test alone, locally before the fix): failed, 23 frames of `whole <= 1` (two whole cards) and `cards == 1` (two at the end).
  After the fix `make check LTC='preview*'`: 4261 assertions, none failed. `make fail-first` on the runners: see the notes below.
