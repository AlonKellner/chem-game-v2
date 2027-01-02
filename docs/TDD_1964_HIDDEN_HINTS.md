# TDD 1964: a hidden element's place hints at it

The user, 2027-01-02T10:09:31Z, of the periodic table's three drawings: "Colour the whole tile, and yes to the hidden element hints." The
colours are Stage 1944's; the hints are this stage. Their wording is the Judge's of the same day, from five tiles written out.

**What is said, and from what.** Everything is worked out from the elements the player has found (`ptable::hint`): nothing is looked up for the
hidden one but its place, which the table shows anyway, and whether any substance of the game has it. So a hint is an inference the player could make,
as Mendeleev did, and it can miss. Nickel's does: "likely 58.9 to 63.5 (cobalt, copper)", and it is 58.7. That is kept, and once nickel is
found its tile says why, as cobalt's does from the other side (`order_told`, by the rule for any two neighbours).

**How sure.** Two found that agree: "likely". One alone: "perhaps". Two that differ: "could be either". A line names the nearest one or
two it rests on, so the player can check it.

**Where it keeps silent.** Hydrogen is over the alkali metals and is no reason for them, nor they for it. In groups 3 to 12 the column does not
settle the ion; the row's found ones do, where most of them have more than one oxidation state ("several are usual here"). In the carbon group the column
turns from nonmetal to metal, so it tells of no ion either: lead's 2+ would have been offered for silicon.

**A word changed by PT1.** The last line was to read "No experiment here leads to it yet": PT1 fired, for "leads" has lead in it, and a player who
looks for names would read it so too. It says "reaches".

**Left out.** In a body too low for the card (Stage 1944) the hints are only in the accessibility tree. The card's text at rest is unchanged, and does
not mention the hints.

**Data.** `data/element_kinds.json`, 30 rows from PubChem's periodic table (`docs/DATA_SOURCES.md`). It is a file of its own because
`data/elements.json` is the kernel's and the flame fields', and what is made from that file would have been made again for words on a card.

Tests, `test_periodic_hints_1964.cpp`: the data against its source; the five tiles' words; the silent cases; order told for nickel and cobalt alone; PT1 over every
place with each element hidden in turn, alone and with all after it; the places an experiment leads to against the game's own benches; and, by a hand
at a person's pace, six hidden tiles read in the card, each line whole on it, gone a little each frame.
