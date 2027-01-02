# Stage 1930: the sink after another pour, and by keys

The review after landing of Stage 1844 (findings F83 to F89, 2027-01-02). Each fault was played on main first.

## What was wrong, and what changes

- **F83.** Let go over a beaker and pressed again over the sink while the glass was still on its way back, it poured on
  into the beaker: 67 mL there became 150, the sink got none. `pour_next` knew vessels alone; now a tap's sink too, and
  the hand comes back and pours there (Stage 1338's own way).
- **F84.** By keys nothing could be poured away: Enter stood the vessel under the tap, the menu key did nothing. The menu
  key (Shift+Enter) over the sink now holds the pour, and the bars show: the arrows move the line of what stays, Enter,
  Escape or moving on lets go.
- **The bars, not a menu (the user, 2027-01-02).** This stage first asked for an amount in a panel over the sink. The user
  saw it: "Pouring from the tap or into the sink should have the same pouring bars as always for the vessel, not a new type
  of menu." The panel is gone. Over the sink the vessel shows the faint pair it shows over a beaker, and the right button
  or a press on the pair pours by it, at the height pressed (`begin_sink_pour`; `pour_bar`, `faint_bars`: the code of every
  pour). The tap fills by the same painted bar (`paint_bar`, Stage 1844).
- **F86.** A tap put down with the clock standing had no sink until its first step, and refused the pour with "a vessel made
  as glassware pours, into a vessel". A pour that asks for it makes it (`make_sink`).
- **F89.** A vessel straight from Storage is poured there, as it is into a beaker.
- **F88, in part.** The notices and the spoken line say "the sink"; the report's procedure still writes
  the tap's own name: its entries do not hold what kind a thing is, and a field for it changes a saved format. Owed.
- **F87.** The drain takes liquid alone, and GAME_SPEC §13 says now that solid poured away stays in the sink.
- **F85.** The bar's line is held by a test, and an empty beaker's press. Not held: a vessel with an outlet, a tutorial's step.

## Tests

`test_sink_pour.cpp`, each pointer at a person's pace. Seen failing on main (cab219a371), before the bars took the panel's place: the
press on the way back, the pour by keys, the tap with no step run. The bar's line and the empty beaker held on main already and are guards:
passes on base: sink: the bar's line is kept: dragged up to a quarter of the bar, what is under the line stays in the beaker (Stage 1930): no fault of main's; the review (F85) found that Stage 1844 held the bar's line over a sink by no test, and this stage changes the code that pours there
passes on base: sink: an empty beaker held there pours nothing: it is stood under the tap (Stage 1930): no fault of main's; the review (F85) found no test of an empty vessel over a sink, and this stage changes what a press there begins

## Escape

A pour the keys hold over the sink takes Escape before anything under it, so it stands in the list of what does (`Impl::escape_takers`, "pour held by keys"), with its opener in
`test_tables_round3.cpp`: its first Escape lets the pour go and nothing else, the next puts the beaker back. The first whole gate (run 53292666408) found it left out; nothing else failed
there. Main's line changed: the places in `ui_a11y.cpp` that name Escape, 2, now 3.

That opener, run by name (run 53300822070), failed: its hand tells the screen of the mouse at every frame, as a mouse does that lies still, and a mouse told of with its button up let go of the pour the keys held. A mouse at
rest (within 4 pixels of where it was when the keys took the pour) now lets go of nothing; moved or pressed, it has the hand, as before. This stage's own case by keys had no mouse in it; one with a mouse at rest, shaken by 3 pixels, and moved
by 60 stands beside it.
