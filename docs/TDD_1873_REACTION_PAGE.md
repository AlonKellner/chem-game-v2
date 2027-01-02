# TDD 1873: a page for each reaction

GAME_SPEC §13.28 "A reaction's page". The user, 2027-01-01: a page for each reaction, its simple name, equation, heat, what it does
to the volume, mass, temperature and pH, its substances as links, its sources; and how fast it goes.

## What opens it

A row of the notebook's reactions, or a reaction on a substance's page. The one call is `Ui::Impl::open_page("reaction:" + id)`, the id
`ReactionSign::main` (Stage 1867). Screen's reaction rows will use the same call.

## Decisions

- **Only a reaction seen has a page**, as only a mixture met has one.
- **It hides what the log hides.** One function decides, `reaction_shown_as`: the least hidden of the rows that have the reaction.
  With the products hidden the page keeps back all that would tell them: heat, effects, reason, facts, sources.
- **How fast is the sign's.** The mass used up is the sum of what the sign takes, by molar mass; the moles are the equation's as
  written there; the watts are the sign's. Nothing is solved again. The line's words change each second, its place never.
- **What it does to an open vessel** is in words from the equation: condensed volumes, gases' mass, heat, H+ and OH-. How much each
  sign moves a bar a second needs the vessel's buffering for the pH and is a stage of its own, with Screen's rows.
- **Found by looking at its still, by no test:** a log's row whose second line wraps ran into the next; "volume: it grows" of carbon
  dioxide dissolving, its 24 L of gas left out; "compounds" lit over a reaction. The first two have a test now.
- A log's file gains `reaction` and `backward` in a row that has them; an older row is written as it was.

## Tests

`test_reaction_page_1873.cpp`: every reaction of the tables has a page, its facts sourced; the words for three known ones; the units;
a row pressed opens it and "back" closes it; products hidden name none; a secret bench opens none; the log's file both ways.
