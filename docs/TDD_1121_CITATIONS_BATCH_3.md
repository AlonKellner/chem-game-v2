# Stage 1121: citations, batch 3 (the entries added since 1040)

When 1040, 1046 and 1052 landed, main had 40 `data/sources.json` entries without `refs`. Other stages had added them
after 1040's branch was made. They warn until 2026-12-26 01:00 UTC and fail after it, which would stop every gate. This
stage cites them all before then, rather than asking each of their nine stages' owners.

## Count

- 40 entries cited: 31 cite works by id, 9 name none. They come from these stages: 827 (20), 800 (8), 880 (3), 914, 951
  and 76 (2 each), and 978, 1011 and 1014 (1 each).
- The registry grows from 230 works to 262 (32 new, 13 with a Crossref-checked DOI).
- No entry warns any more; 564 stay on the todo list.

## How

As batches 1 and 2, but the subagent was told that a work it cannot make findable must be held back, never given a
placeholder. None needed to be.

I read the topic-query matches against the repository's text:
- Shock and Helgeson 1988, and Shock, Helgeson and Sverjensky 1989 (both Geochim. Cosmochim. Acta);
- Shock et al. 1997;
- Fuller, Schettler and Giddings 1966 (the paper, not its erratum);
- Fish and Durham 1971;
- von Ende 1901;
- Masse and Guitel 1980.

All are the works the entries name. Bajul et al. 2017 (J. Cryst. Growth 472, 54), on carboxymethylcellulose and potassium
bitartrate, is the volume and page the entry cites.

Notes for the entries' owners:
- Lichty 1903 is pp. 469-474 by Crossref, against 467 in `docs/evaluation/cases.json`.
- Undated databases (NIST SRD 46's `minteq.v4.dat`, ThermoChimie's `sit.dat`) carry the year they were read, with
  their access dates.

No number in data/ changes, no behaviour of the lab, no record moves.
