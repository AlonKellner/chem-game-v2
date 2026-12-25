# Stage 1328: citations, batch 4 (the four entries added since 1121)

After Stage 1121 four entries of `data/sources.json` came to main without `refs`. The check (`tools/references.py`) warns
of them until 2026-12-26 01:00 UTC and fails after it, which would stop every gate. No number in `data/` moves.

| Entry | From | Cites |
|---|---|---|
| `benches/effusion.json`, `tutorials/effusion.json` | 843 | `buckingham1920efflux` (the orifice, the departures from Graham), `prohaska2022atomic` (the molar masses) |
| `benches/oxygen_chlorate.json`, `tutorials/oxygen_chlorate.json` | 1091 | `cos2021chemistry`, `mhcc2005chlorate` (new), `prohaska2022atomic` |
| `puzzles/{one_burner,one_cup_short,pour_apart}.json` | 1174 | `iso1985beakers` (its cups' sizes) |
| `tutorials/pour_apart.json` | 1171 | none: it names no work |

The two new works were read on 2026-12-25 against what the entry takes from them:

- `cos2021chemistry`, College of the Sequoias' Chemistry 010 manual (adopted Summer 2021), p. 96: about 1.5 g of potassium
  chlorate, the cover slightly ajar, 8 minutes gently and 12 strongly, then 10 more.
- `mhcc2005chlorate`, Mt. Hood Community College's CH 104 sheet: 0.5 to 0.8 g of manganese dioxide, heated until two
  weighings are within 5 mg. The sheet has no date; the year is its file's (2005-08-23).

`tools/references.py` warns of no entry now; 557 stay on the todo list. Branches that bring entries of their own without
`refs` cite them before they land.
