# TDD 1873: a page for each reaction

GAME_SPEC §13.28 "A reaction's page". The user, 2027-01-01: a page for each reaction, its simple name, equation, heat, what it does
to the volume, mass, temperature and pH, its substances as links, its sources; and how fast it goes.

## What opens it

A row of the notebook's reactions, or a reaction on a substance's page. The one call is `Ui::Impl::open_row(n)`, the log's row
(`open_page("reaction:<id>@<n>")`, the id `ReactionSign::main` of Stage 1867). Screen's reaction rows will use the same call.

## Decisions

- **Only a reaction seen has a page**, as only a mixture met has one.
- **It hides what the log hides.** The row it is opened from decides, by `shown_as`, as in the log.
  With the products hidden the page keeps back all that would tell them: heat, effects, reason, facts, sources.
- **One equation (the Judge, 2027-01-02).** The row's own comes first, as the sign wrote it; the same in ions is under it, in grey.
  The log keeps the sign's `ionic` for that, and the page is worked out from it, term by term: the step that names a row may be a part
  of it (chalk to bicarbonate, in a row that makes the gas), and then said "mass: as it was" of a reaction that fizzes. A row that ran
  backward has its page that way round. An older file's row has no `ionic`: its page shows the step that names it, and says so.
- **One heat (the Judge).** The row's, which is the sign's number, always as a row of the table. It was missing wherever a term is H+:
  its heat of formation is nought by every table's convention, which `data/sources.json` files as a choice, so the page took the whole
  heat for unsourced. No work was missing. Such a nought is now passed over (`by_convention`), and a salt made from its heat of
  dissolving, or a melt's from its heat of melting, is traced to that. Counted: 169 of 309 reactions had no heat row; 11 are left, each
  said to be "estimated", with no source's marker: two dyes' changes, the pink salt, and the frozen propane, butane, methanol and
  isopropanol, whose heat of melting the build estimates. PG1 is unchanged.
- **Back is to the reactions (the Judge)**, whose tab is lit, from wherever the page was opened. That list begins with "reactions you
  have met (n)", each a press to its page; then every reaction the lab knows, as before. A puzzle has no "reactions" tab: there, back
  shows those met alone, and no other list's button is lit meanwhile.
- **The other way's name is a name (the Judge).** All were read: 48 of `data/reaction_names.json`'s changed ("Malachite forming").
- **How fast is the sign's.** The mass used up is the sum of what the sign takes, by molar mass; the moles are the equation's as
  written there; the watts are the sign's. Nothing is solved again. The line's words change each second, its place never.
- **What it does to an open vessel** is in words from the equation: condensed volumes, gases' mass, heat, H+ and OH-. How much each
  sign moves a bar a second needs the vessel's buffering for the pH and is a stage of its own, with Screen's rows.
- **Found by looking at its still, by no test:** a log's row whose second line wraps ran into the next; "volume: it grows" of carbon
  dioxide dissolving, its 24 L of gas left out; "compounds" lit over a reaction. The first two have a test now.
- A log's file gains `reaction`, `backward` and `ionic` in a row that has them; an older row is written as it was.

## Tests

`test_reaction_page_1873.cpp`: every reaction of the tables has a page, its facts sourced; the words for three known ones; the units;
a row pressed opens it with the row's equation and heat, and "back" goes to the reactions met, where a press opens it again; which
heats have no source; a row's page is of every term of the row, the way it ran; products hidden name none; a secret bench opens none; the log's file both ways.

On look B's white card (Stages 1875 and 1878, merged): the last case reads every word of a reaction's page, and of the reactions met it goes back to, against what it
stands on, at least 4.5 to 1. A row that opens a substance's page was a dark slab there still: its
two colours (`INSET_FILL`, `INSET_EDGE`) are look B's now, on every page with such rows. `ui_aids.cpp` was the one file both changed: two includes, both kept.

**The atoms' colours on a white card.** A reaction seen with a substance stands on the same two colours, so on the lighter row its letters
(Stage 1846: light inks, for a dark card) were turned to the plain ink with every other light word, and the gate's `atom_tints_1846.6`
said so. On white those inks read at 1.5 to 3.1 to 1. Each has a twin there (`LEFT_ON_WHITE`, `RIGHT_ON_WHITE`, design): its hue, 4.5 to 1
or more on the card and its rows, apart by Stage 1846's own measures to an eye of each kind. They were found by a search over those
rules. The letter is blended from look B's ink to its twin where it is painted (`Glow::white`): turned afterwards, it would jump as
the blend passed from light to dark. Three uses of the inks in Stage 1846's person-paced test name the twins for the page; the log's stay.

## Left for later

- "Why it happens" has one text a reaction, told of it as the table has it: the page of crystals dissolving tells mostly how they grow. A text
  for each way is written by hand.
- Each sign's share of its vessel's volume, mass, temperature and pH a second, with Screen's rows.

**The box under a structure stays dark (after Stage 1875's mend, e708b28ae).** 1875 gives a drawn line of ink its colour by what it stands on, and a structure's
bonds are light because their box is dark. That box was `INSET_FILL`, which this stage turns light for its rows, so the bonds went dark and main's
`structure_cards.3` failed. The picture's box has a colour of its own now (`PICTURE_FILL`, a step of blue away) that `look_b_from` leaves alone. Main's test is as it was.
