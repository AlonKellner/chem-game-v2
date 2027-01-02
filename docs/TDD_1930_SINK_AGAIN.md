# Stage 1930: the sink after another pour, and by keys

The review after landing of Stage 1844 (findings F83 to F89, 2027-01-02). Each fault was played on main first.

## What was wrong, and what changes

- **F83.** Let go over a beaker and pressed again over the sink while the glass was still on its way back, it poured on
  into the beaker: 67 mL there became 150, the sink got none. `pour_next` knew vessels alone; now a tap's sink too, and
  the hand comes back and pours there (Stage 1338's own way).
- **F84.** By keys nothing could be poured away: Enter stood the vessel under the tap, the menu key did nothing. The menu
  (Shift+Enter, the menu key, the right button) over the sink asks for an amount, with "pour" and "cancel". Nothing is laid
  gently on a sink and nothing stands in it, so it has no other chip.
  The menu and the vessel stand at the sink, not about what hangs of the tap, and it says "into the sink" alone: with the
  vessel's name before it, as over a beaker, the amount's box covered the words (it still does for a long name over a beaker).
- **F86.** A tap put down with the clock standing had no sink until its first step, and refused the pour with "a vessel made
  as glassware pours, into a vessel". A pour that asks for it makes it (`make_sink`).
- **F89.** A vessel straight from Storage is poured there, as it is into a beaker.
- **F88, in part.** The notices, the spoken line and the menu's header say "the sink"; the report's procedure still writes
  the tap's own name: its entries do not hold what kind a thing is, and a field for it changes a saved format. Owed.
- **F87.** The drain takes liquid alone, and GAME_SPEC §13 says now that solid poured away stays in the sink.
- **F85.** The bar's line is held by a test, and an empty beaker's press. Not held: a vessel with an outlet, a tutorial's step.

## Tests

`test_sink_pour.cpp`, seven new cases, each pointer at a person's pace. Seen failing on main (cab219a371): the press on the way back, the
menu by keys, the tap with no step run. The bar's line and the empty beaker held on main already and are guards:
passes on base: sink: the bar's line is kept: dragged up to a quarter of the bar, what is under the line stays in the beaker (Stage 1930): no fault of main's; the review (F85) found that Stage 1844 held the bar's line over a sink by no test, and this stage changes the code that pours there
passes on base: sink: an empty beaker held there pours nothing: it is stood under the tap (Stage 1930): no fault of main's; the review (F85) found no test of an empty vessel over a sink, and this stage changes what a press there begins
