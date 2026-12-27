# TDD 1633: the acid in a reaction sign is written as the species table writes it

GAME_SPEC §13.24 ("A compound spelt as the table spells it"), §18 RS3. Follow-up of Stage 1541's "Left out"
(`docs/TDD_1541_SIGNS_PAST_THE_FIRST_SECONDS.md`) and Stage 1542's note (`docs/TDD_1542_SIGNS_ALONG_THE_STEPS.md`), which
took the spelling to be retired. Session Year1.

## Does the spelling still reach the screen?

Yes. Stage 1542's note ("weak acetic acid (H+ a thousandth of its acetate) is in ions, which retires the `HCH3COO` spelling")
is wrong for a vessel of chalk in acetic acid, the very bench of 1541: on main 5dee0d5bc0, `chalk_in("acetic_acid_aq", "0.1",
"6")` read at 0.5 s tells `CaCO3(s) + 2 HCH3COO(aq) -> CO2(g) + Ca(CH3COO)2(aq) + H2O(l)` (the run's own output of that test;
also `... -> CO2(aq) + ...` in the scan's readings). The acid is paired with the acetate the vessel holds. The new scan, a flask of water with sodium acetate,
hydrochloric or acetic acid at three amounts and 0.5 g or 6 g of chalk, read at 0.5, 2, 6 and 20 s (48 readings), found
it in seven readings (the run below); `CH3COONa(s) + HCl(aq) -> NaCl(aq) + CH3COOH(aq)` there was already as the table has it
(a reaction that makes the acid names the species).

## The rule

One rule for every pairing of two ions (`lab::pairing_text`, `native/game/src/lab_signs.cpp`): the pairing's masters (the
master ions of each ion by its basis, counted by how many are paired) are looked up among the table's neutral dissolved
species made of ions, a retired formula unit (by its ions) or an acid (by its basis); one with those masters and the
pairing's own atoms gives its formula (`HCH3COO` -> `CH3COOH`). Where there is none, the pairing's spelling stands
(`Ca(CH3COO)2`, `H2CO3`: the table's carbonic acid is `CO2`, other atoms). A spelling the table has is never changed, and no
spelling is made by a case for acetic acid. The spellings are made once for a table, keyed by `SpeciesTable::serial()` as
`reaction_log.cpp`'s and `sign_cards.cpp`'s caches are (the review of a74d16910 found the first version keyed by the table's
address and its species count: a table freed and another of as many species loaded at that address would be spelt from the
first).

**Isomers.** The first version took equal atoms for the same compound. Crystal violet's ion with hydroxide has the atoms of
`crystal_violet_carbinol` (C25H31N3O), a covalent product. The rule now matches on the ions (the masters): the carbinol is
made of none, so it is never a candidate, and that pairing is written `C25H30N3OH` (`sign truth: a pairing is spelt by the ions
...`). RS3's term lookup (`lab::spelt_as_table`) knows a text and no ions: it holds a term to the table's ionic species of its
atoms (a formula the table has stands). Its limit, stated in GAME_SPEC §13.24: a table with two ionic species of one set of
atoms and different ions would have the first named by RS3 for either; the shipped table has none.

## What the rule respells (the table's pairings, all of them)

Run over every cation and anion of the table (`sign truth: a pairing is spelt by the ions ...` prints each pairing it writes as a
table species' formula; this list is those the rule changes, from the same rule read over `data/species.json`):

| pairing | was | is |
|---|---|---|
| H+ with acetate | `HCH3COO` | `CH3COOH` |
| Na+ with acetate | `NaCH3COO` | `CH3COONa` |
| K+ with hydrogen phthalate | `KC8H5O4` | `KHC8H4O4` |
| H+ with phthalate, hydrogen phthalate | `H2C8H4O4`, `HC8H5O4` | `C8H6O4` |
| H+ with phenolphthalein's dianion and ion | `H2C20H12O4`, `HC20H13O4` | `C20H14O4` |
| H+ with methyl red's ion | `HC15H14N3O2` | `C15H15N3O2` |
| H+ with methyl orange's ion | `HC14H14N3O3S` | `C14H15N3O3S` |
| H+ with EDTA's four ions (H4Y to HY) | `H4C10H12N2O8` ... `HC10H15N2O8` | `C10H16N2O8` |
| PbCl+ with chloride | `PbClCl` | `PbCl2` |

Every other pairing is written as before (`HCl`, `H2CO3`, `Ca(CH3COO)2`). The indicators and EDTA are in the table, so a
sign of a bench using them (titrations, the indicator experiments) reads as the table does: the changes are right, and only
spellings. A text read by no digest moves a record: none.

## RS3, extended

`check_RS3` holds every term of a sign's `equation` and `ionic` (ions left out) to the same lookup: a formula the table does
not spell as written, where it has a neutral species of the same atoms, is a failure (`RS3: ... spells HCH3COO as the table
does not (CH3COOH)`). Its self-test (`sign truth: RS3 fires on an acid spelt H-first ...`) puts an `HCH3COO` and an
`NaCH3COO` into a sign and checks that `Ca(CH3COO)2` and the table's own spellings pass. Every puzzle's first seconds and every
solution's steps (1531's and 1542's scans) are read by it as well.

## Tests

- `sign truth: RS3 fires on an acid spelt H-first where the table has it (Stage 1633)`: the self-test.
- `sign truth: no sign of an acetate bench writes an acid the table spells otherwise ...`: the 48-reading scan.
- `sign truth: chalk in acetic acid writes the acid as the table does ...`: the 1541 bench, now `CaCO3(s) + 2 CH3COOH(aq) -> `.
- (the review's round) `sign truth: a pairing is spelt by the ions of the table's species ...`: the named respellings, the spellings that
  stay, the isomer (crystal violet's ion with hydroxide is `C25H30N3OH`), and over every pair of the table's ions that what is
  written is a fixed point of RS3's lookup; `sign truth: the spellings are made by a table's serial ...`: a table copied into
  the place of a freed one, of as many species, is spelt from its own (`lab::spelling_builds`); `the reaction log: a row an
  older file spelt H-first ...`.

Failed first, on main 5dee0d5bc0 with the new tests alone (remote run 52093154619, `make remote-check LTC="sign truth*"`):
the self-test (the `HCH3COO` and `NaCH3COO` not caught) and the scan (the spelling in seven of 48 readings); the third test
was added after that run, from the run's own output of the 1541 bench.

The review's round (a74d16910, four minors): the log test failed on a74d16910's code (remote run 52096690829, `LTC="the reaction log*"`,
`REQUIRE( log.rows.size() == 3 )`: the old row kept beside the new). The other new tests call `lab::pairing_text`,
`spelt_as_table` and `spelling_builds`, which that code does not have: they fail there by not compiling, which proves nothing,
so they are held by the fix batch alone.

The RS3 self-test's "own spelling stands" case is the crystal violet pairing (`C25H30N3OH(aq) + HCl(aq) -> ...`). Shown failing
with the ion requirement of the candidates removed (so the carbinol, made of no ions, names the pairing): remote run 52104637860,
`LTC="sign truth*"` on a snapshot, 2 test cases failed (the self-test's case and the pairing test's isomer check).

## What did not move

No record: a sign's text is read by the notebook and the screen's badge, not by a digest (the puzzle solutions' tests read the
signs' RS3, not their words). The texts that moved are those of the table above, wherever one is told.

## An old progress file's log

The notebook's log identifies a reaction by its equation text, so an older file's row `CaCO3(s) + 2 HCH3COO(aq) -> ...` would
have stayed and gained a second row when the reaction was seen again. `log_from_json` now reads each row's equation through
`lab::respelt_equation` (each term's formula by `spelt_as_table`, ions and phases left as they are), and two rows that come
to one equation are one row: the first seen, with the less kept from view (GAME_SPEC §13.29). Test: `the reaction log: a row an
older file spelt H-first is read as the table spells it ...` (on a74d16910's code it read four rows, the old spelling kept: the
failing run above, at the review's round).
Limit: a loaded row is respelt by the built-in table (`log_from_json` has no lab), a sign by its lab's own table, so a lab of
another table set may log a row that a loaded file's spelt otherwise as a second row; nothing goes wrong today: a model (data/experiments.json lists the dev model; the models panel opens the bench on its own loaded table set) patches only numbers and so keeps every formula
(GAME_SPEC §13.29 says so, and a comment at the call).

## Compendium's owed read (a doc edit from the Inbox, 2026-12-27)

`docs/roadmap/COMPENDIUM_VIEWS.md` (stage C's row, the note under the table, stage D's "Needs first") and
`docs/TDD_1622_MIXTURES_DATA.md` named Critic's read of stage C's air and limewater sources as owed before stage D shows a
name. The Inbox's word (request 1775 follow-up): the owed read is made by stage D's own science review (Fable), on two
conditions: (1) the review is asked to check the two sources by name, CIPM-2007 for air and NIST SRM 2193b for limewater,
each held to its row in `data/mixtures.json`, with the 2.4 % limewater shortfall and the brine reading; (2) stage D's TDD says
the owed read was made there, with the review's SHA. A fault found is mended in stage D before any name shows.

## Left out

- Salts the table has no species for keep the pairing's order (cation first: `Ca(CH3COO)2`).
- Other terms of a sign (single species) are the table's formulas already.
