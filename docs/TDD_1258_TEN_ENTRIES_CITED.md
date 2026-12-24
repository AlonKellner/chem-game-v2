# TDD 1258: ten entries of the sources registry cite their works

Since Stage 1040 every entry of `data/sources.json` names the works it rests on by id (`refs`; `[]` where it names none). Stages under
way when the check came were warned until 2026-12-26 01:00 UTC; after that the `references` test fails on them, and with it
every gate and train. On 2026-12-24 ten entries were left on main, and no branch cited them.

| Entry (stage) | Cites |
|---|---|
| the gases' viscosities (780) | `nist2026webbook` |
| helium's thermodynamics (780) | `chase1998janaf` |
| pinholes No. 28 and 31 (780) | `buckingham1920efflux`, new |
| potassium perchlorate's thermodynamics (1037) | `wagman1982nbs` |
| its density (1037) | `gottfried1932perchlorat`, new |
| potassium chlorate alone: its activation (1037) | `freeman1967oxides`, new |
| its prefactor and order (1037) | `freeman1968catalysis`, new, and `freeman1967oxides`, whose 51 kcal/mol carries it |
| the perchlorate's look (1037), the clock's speed for sounds (1182), two puzzles' benches (1174) | none: designs |

The new works' titles were taken from the records themselves on 2026-12-24: the Crystallography Open Database's 1010611, archive.org's
items of the two reports, Crossref for the Bureau of Standards' paper (Crossref dates its volume 1919; the paper is cited as 1920, as Stage 780
read it). No number in `data/` moves, and `data/CREDITS.md` gains the four works.

Test: `references` (ctest), with no warning left.
