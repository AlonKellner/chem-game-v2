# TDD 674: the licences (Stage 674)

T-LIC-1; R-LIC-1. GAME_SPEC §4.1 ("Where a value comes from"), §13.7. The user, 2026-12-21: the code is MIT, the game's own data CC BY 4.0,
and the smell table a part of its own under CC BY-NC 4.0.

**In short:** the game says what it is given under, everywhere it is given: in the repository, in every package, on every trust
page. Every source is credited. The 32 entries whose terms nobody had read are read. Five sets of values turned out to be under
terms that forbid passing them on: they are marked, and replaced next. No number changes.

## 1. What is given under what

| What | Terms | Where it says so |
|---|---|---|
| The game's code | MIT | `LICENSE` |
| The code it takes from others | each its own | `THIRD_PARTY.md`, the notices in full |
| The game's own data | CC BY 4.0 | `data/LICENSE.md` |
| A value taken from a source | that source's | `data/sources.json` (`licence`), `data/CREDITS.md` |
| The CIE's observer and D65 | CC BY-SA 4.0 | the two files' own heads, `data/LICENSE.md` |
| The smell table, `data/smell/` (T-SMELL) | CC BY-NC 4.0 | its own licence file, when it lands |

- `data/CREDITS.md` is written from `data/sources.json` (`tools/credits.py --write`; ctest `credits_drift`).
- A trust page's "The data behind it" ends with the game's own licences (`sources.json`'s `given`).
- A package carries `LICENSE.txt`, `THIRD_PARTY.md`, `DATA_LICENSE.md`, `DATA_CREDITS.md` and Godot's own `COPYRIGHT.txt`. The Mac's
  disk image is made again with them beside the app.
- **Found:** fdlibm's notice, which its terms ask to be kept, was missing from `native/core/src/math.cpp`. It is there now.

## 2. The 32 entries nobody had read

Read 2026-12-21. This records what the pages say. **It is no legal advice.** The pages, their words and what could not be read:
`docs/DATA_SOURCES.md`, "The terms of the sources".

| What was found | Entries | What was done |
|---|---|---|
| Terms that forbid passing it on | 5 | marked `restricted`, each saying why, and named in `data/LICENSE.md` as not under CC BY 4.0 (held by `credits_drift`); replaced next (§3) |
| An open copy of the same numbers | 4 | cited from it, every value compared equal: ice's index from refractiveindex.info (CC0; two entries, 56 rows), Joback and Reid's groups from the library `thermo` (MIT, 24 groups), Fuller's diffusion volumes from Gu, Cheng and Tang 2018 (CC BY 4.0, 19 constants, which had been read in a manual that may not be copied) |
| Open, with a condition | 4 | the condition kept: the CIE's files stay CC BY-SA 4.0; PHREEQC's notice goes with its numbers (two entries); mercury's index is CC0 |
| The United States government's | 2 | `us_gov` |
| Nothing said of the numbers | 17 | kept, credited, and marked so (`unsaid`): 11 state no terms, 6 are of journals that ask permission for their articles or tables in general |

## 3. Under terms that forbid passing it on

| Values | Read in | Its terms | An open source |
|---|---|---|---|
| Permanganate's spectrum | McBeath et al. 2020, accepted manuscript | CC BY-NC-ND 4.0 | to be found; a CC BY paper of 2020 (doi 10.1039/d0cp04033a) is not opened yet |
| Triiodide's and iodine's in water | Pursell and Pursell 2016, supporting information | CC BY-NC 4.0 | Pai, Li and Stephens 2024 (CC BY), from 400 nm |
| C₂* against CH*, 12 points | a thesis's reprint of Kojima et al. 2005 | no part of it passed on | none of the same measurement found |
| Water's property rows | Lienhard's textbook, Table A.3 | personal use and non-profit teaching | computed from the IAPWS releases |
| Air's property rows | the same, Table A.6 | the same | NBS Circular 564 (US government) |

The inbox's answer (question 122, 2026-12-21): this stage lands with the five marked. Two stages replace them, before T-FND-4:
water's and air's rows first, then the spectra, whose colours the user sees beside today's before the land. C₂*/CH* is agreed with
the burners' track first. A value is not replaced by a worse one for its licence alone without saying so.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 674.1 | `LICENSE`, `data/LICENSE.md`, `THIRD_PARTY.md`, the credits and their check | Done |
| 674.2 | The trust page, the packages | Done |
| 674.3 | The 32 entries' terms read and recorded | Done |
| 674.4 | The commit gate | Done: 1,537 entries, the Godot host's 27 |
| 674.5 | The sign-off | Done: the inbox, on the user's behalf (2026-12-21, request 124). To check at the next release run: the packages carry the licences |

## Open

- **674.a The five restricted sets of values** (§3).
- **674.b The smell track's research files** (`tools/smell/`, `bench/smell/`, `TDD_593`) hold some 220 labels of others' and are
  covered by neither licence: README and `THIRD_PARTY.md` say so. The smell track strips the labels in its next stage.
- **674.c The pages that could not be read** (`docs/DATA_SOURCES.md`): a review by someone qualified comes before a release.
