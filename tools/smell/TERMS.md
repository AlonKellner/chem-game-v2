# Terms of what `tools/smell/` and `bench/smell/` hold

These two directories are **research**: the smell pipeline's code and the records of its runs. They are not the
game's data, and nothing of them is in a build of the game. The pipeline's code is the repository's code (MIT).
**Words that other people's datasets say of a smell stay under those datasets' own terms wherever a file here
quotes them**: the repository's licence for its code and for `data/` does not extend to them. Each source's
address and terms as read are in `sources.json`.

No dataset is committed: every fetched file stays in a cache outside the repository (`README.md`, "Nothing
fetched is committed"), and neither does the wide table's text (each compound's composed description): what is
committed of a table is its numbers and its scores.

## What is quoted, file by file (audited 2026-12-21, Stage 659; against the cached datasets)

The fragrance labels (GS-LF: Leffingwell's set, CC BY-NC 4.0, zenodo.org/record/4085098, merged with a scrape of
The Good Scents Company's pages, which states no terms; 4,983 molecules by 138 descriptors):

| File | What it holds of them |
|---|---|
| `bench/smell/panel.json` (Stage 593) | 17 lab-panel molecules' label lists in full (72 labels), in each member's `said` |
| `bench/smell/dream.json` (Stage 619) | 25 molecules' label lists without their source words (150 of the 179 words asked), in each study's `asked` |
| `docs/TDD_593_SMELL_FROM_STRUCTURE.md` | a few of the same lists in its tables of examples |
| `experience.json`, `priors.json` | the 138 descriptors themselves (a list of words), each with this project's own judgement or design value beside it; no molecule |
| `lab_smells.json` | no label list and no quotation of them. Its rows' words were settled by hand from the sources each row quotes (`said`: PubChem's hazard databank 104 times, Friedman and Miller 1971 twice, Leffingwell's own pages on chirality four times, 109 characters in all, for the two limonenes and the two carvones). The labels were on screen for reference when a row was settled (`make smell-row`): 17 single words in 12 rows are also that molecule's labels and are in none of the row's quoted sources (sweet, sour, sharp, fruity, sulfurous and the like) |
| `bench/smell/rows.json` | the same rows' words (`asked`) |

That is under 1% of the labelled molecules. Dravnieks 1985 (an ASTM publication digitised by academics; no
licence stated): no profile, number or descriptor list of it is in any committed file. Keller 2016 (data under
a public domain dedication) and PubChem (a U.S. government database) are quoted freely.

Scores, counts and fitted numbers in the records (`e1.json`, `spaces_*.json`, `leaderboard.json`, `learned.json`,
`relatives.json`, `s1.json`, `tell.json`) come from models fitted to those labels among other sources; the audit
found no label list in them.

## From Stage 659 on

The user allowed the fragrance labels and Dravnieks' profiles into the rows and the finding (2026-12-21: fair
use, and the game is not sold; selling it reopens the question). The shipped table is `data/smell/`, a part of
its own under CC BY-NC 4.0 with its own credits, loaded beside the game and never compiled into it
(`docs/roadmap/SMELL.md`, decision 29). A record made from then on may name a compound's composed words where a
measure needs them shown; it does so under these terms.
