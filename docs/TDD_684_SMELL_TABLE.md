# TDD 684: the table of smells in the game's data, and its reader (Stage 684)

T-SMELL-5d (`docs/roadmap/SMELL.md` §8, the plan's step 4; R-SMELL-1, R-SMELL-8). The table the research found
(Stages 637 to 659) enters `data/`, and the game can read it. **Nothing shows a smell yet:** the smell at a point, the
cursor and the overlay are T-SMELL-6 to 8. No digest, record or session moves.

| Phase | What | State |
|---|---|---|
| 1 | What others wrote taken out of the records and rows | done |
| 2 | The table baked (`tools/smell/smell/shipped.py`, `make smell-bake`) | done |
| 3 | Its check (`tools/smell_rows.py`, ctests `smell_rows`, `smell_rows_self_test`) | done |
| 4 | Its reader (`lab/smells.hpp`), `chem_tool smell` | done |
| 5 | Its sources and licence (`data/sources.json`, `data/smell/LICENSE.md`, `CREDITS.md`), what a package carries | done |
| 6 | The final bake, from Stage 659's table | done |

## 1. What the user decided (2026-12-21, some through the inbox)

- **The composed words ship for every described compound** ("Publish them"): up to six a row, chosen by this project
  from every source together. No source's own list, text or dataset ships.
- **The table is a part of its own under CC BY-NC 4.0**: a file beside the game and **not in the binary**; a copy
  without it is whole, and nothing smells in it. The credits say plainly that GoodScents and Dravnieks state no terms.
- **Copied labels leave the repository's files** (section 5); its history stays.
- **The relatives' rule in the game is a stage of its own** (T-SMELL-5e, after T-PACK-1). Until then a species with no
  row says so and does not fail.

## 2. The file

`data/smell/table.json` (`chem-smells-1`): 1,171 described compounds, 1,170 of them with words, and 685
odourless ones; 373 KB (82 KB compressed; the plan's budget was 300 KB, and the whole file is over it by the
compounds the sources added since). A line a row, so a change reads as what changed.

| Part | What |
|---|---|
| `rows` | `id`, `smiles`, the game's `species` it is, `words`; `by` (`hand`: settled by a person; `relatives`; none said: by the procedure alone, read by no one); `of` (the sources of its words; none said: PubChem's alone); `like` (the rows its words, or its look, are borrowed from) |
| `looks`, `look_of` | 579 looks of sixteen numbers (two colours, eight knobs, the edge's two softnesses), and each row's |
| `thresholds` | ppm by volume, **each under the source it is of**: Abraham 183, the hazard data 172, Nagata 9, the OECD 1, an estimate from the structure 806 |
| `pleasantness` | -1 to 1: Keller's raters 122, the author's 5, from the words 1,044 |
| `irritants`, `odourless` | the 312 rows that irritate; what sources say has no smell |

The numbers stand by column under their source, so ten entries of `data/sources.json` say where all of them come from,
and a number of a new source matches none until it is entered.

**Words by source** (a row may have several): PubChem's statements 1,013, the fragrance labels 389, Keller's descriptors 164, Dravnieks' profiles 57; PubChem's alone 773, the fragrance labels alone 96; 146 rows take their words from the chemical they are compared to (`like`).

## 3. The check, and adding a compound

`tools/smell_rows.py` uses Python's own library alone, so the gate needs no research environment. It fails when a gas or
vapour of `data/species.json` has neither a row nor a place among the odourless, **and says the command to run**
(`make smell-row ID=`); when a settled row was changed and not baked again; when a number is missing, given twice or out
of its range; when the folder lacks its licence or credits. Each failure is shown to fire. The procedure is one:
`make smell-row`, settle the row, `make smell-table`, `make smell-found ... ADD=`, `make smell-bake NAME=`.

## 4. The reader

`lab::Smells::read` takes the file's text and gives the table, or nothing and why: a table is right or absent.
`of_species`, `named`, `odourless`, `without` (the airborne species of a species table with no row). A `Smell` says its
words, or "like butane" where it is known only by a relative, or "no words for it"; its threshold as a fraction of the
air, and whether that is an estimate. The library reads no file: a host hands it the text. `chem_tool smell` does so:

```
$ chem_tool smell ammonia "butyric acid" "(R)-carvone" steam xenon
ammonia: ammoniacal, pungent, sharp, suffocating, irritating; found in air from 1.5 ppm; pleasantness -0.69; irritates
  look 0.9334 0.5105 0.5523 0.0325 0.5911 0.3402 0.1811 0.2569 0.2918 0.278 0.3394 0.6217 0.3195 0.7836 0.1488 0.021
butyric acid: rancid butter, rancid, sour, cheesy, sweaty, penetrating; found in air from 0.000563 ppm; pleasantness -0.81; irritates
  look ...
(R)-carvone: spearmint, minty, sweet, fresh, herbal; found in air from 0.013 ppm (an estimate from its structure); pleasantness +0.80
  look ...
steam: odourless
xenon: no smell row: it shows no smell
```

## 5. What was taken out

- `bench/smell/panel.json`, `bench/smell/dream.json`, `docs/TDD_593_SMELL_FROM_STRUCTURE.md`: the labels copied from
  Leffingwell's and GoodScents' lists. The scores stay; each file says what was removed and how to make it again.
- `tools/smell/lab_smells.json`: four sentences of Leffingwell's pages, now said in our own words. Those pages could
  not be reached to read their terms, so they are cited and not quoted.
- **Haz-Map's numbers.** Its terms could not be read, so no number of its ships: seven settled thresholds were made
  again from the Hazardous Substances Data Bank alone.
- Each settled row now names the words that no source of its says (`judged`): the author's judgement, held to be
  exactly those.

## 6. What a copy without it does

The folder may be deleted. `smell_rows` passes and says there is nothing to hold, `data_sources` does not call the
part's entries stale (`PARTS`), the reader's tests pass on planted tables, and `chem_tool smell` says "nothing smells".
A package copies `data/` into the game (`make godot-data`), the table with it where the copy has it, and carries the
part's licence and credits beside the game as `SMELL_LICENSE.md` and `SMELL_CREDITS.md` (`tools/package.py`,
`PART_NOTICES`); a copy without the folder carries neither. The package's self-test holds both ways.

## 7. Left

- T-SMELL-5e: a look for a compound with no row, worked out in the game from its relatives (`docs/roadmap/SMELL.md`).
- The words of the rows no person has read (1,127 of 1,171) are a rule's. The eight compounds on which Mayhew's
  ratings disagree, and the 25 called odourless by PubChem with words elsewhere, are lists for a person.
