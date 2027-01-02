# TDD 1881: the trust page tells sand's colour and the pink salt's as they are (repair of F49 to F53)

Words and classes only, from the review after landing of Stages 1805 and 1811. No number of the model or of a picture moves, and no record.

| Finding | Was | Is |
|---|---|---|
| F49 | `sand_inert` (the "How far to trust it" page, GAME_SPEC §20): drawn as a dune sand, tan by an iron stain | drawn as the USGS library's Ottawa quartz sand (Stage 1811), pale; what it leaves out: the coat and the darker colour of a beach's sand |
| F50 | `optics/pink_rock_salt.csv` classed measured | estimated, method `scaled`: no pink salt's spectrum was read; its error says so, and that the grains' factor of 4 is the least (at 8 the blue is 0.62, not 0.70) |
| F51 | GAME_SPEC §4's `quartz` and `docs/DATA_SOURCES.md` "Sand": a dune sand's tan | the Ottawa quartz sand's |
| F52 | 0.437 at 550 nm; channels 50 nm apart | 0.442 (the table's 0.44178); 2 to 3 nm |
| F53 | `pink_salt_one_grain` about the model | about the picture, as the other drawing rows |

- Tests: no case is added. `tools/check_sources.py` holds an estimated entry to a method and an error, `tools/simplifications.py` holds §20 to the data; the trust
  page's and the sources' cases are run by name.
