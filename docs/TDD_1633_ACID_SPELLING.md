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

One rule for every pairing of two ions (`salt_text`, `native/game/src/lab_signs.cpp`): the formula the pairing writes is
looked up by its atoms among the table's neutral species (`chemdata::parse_formula`, the table's retired formula units
included); where the table has a species of that very formula it stands, where it has one of the same atoms the table's
formula is written (`HCH3COO` -> `CH3COOH`, `NaCH3COO` -> `CH3COONa`), and where it has none the pairing's spelling
stands (`Ca(CH3COO)2`, `H2CO3`: the table's carbonic acid is `CO2`, other atoms). So a spelling the table has is never
changed, and no spelling is made by a case for acetic acid. The atoms are read once for a table (per thread).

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

Failed first, on main 5dee0d5bc0 with the new tests alone (remote run 52093154619, `make remote-check LTC="sign truth*"`):
the self-test (the `HCH3COO` and `NaCH3COO` not caught) and the scan (the spelling in seven of 48 readings); the third test
was added after that run, from the run's own output of the 1541 bench.

## What did not move

No record: a sign's text is read by the notebook and the screen's badge, not by a digest (the puzzle solutions' tests read the
signs' RS3, not their words). Where a text did move, it is the acid's spelling in signs of acetic acid's reaction.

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
