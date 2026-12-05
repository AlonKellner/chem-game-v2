# TDD 225: every search a soft match (Stage 225)

The user, 2026-12-05: "Some search capabilities in this game are exact match. I want all search capabilities in this
game to be a fuzzy soft partial match, which will help with small changes and mistakes in spelling."
GAME_SPEC §13.1 (Search), §13.7 (the experiments' list). **No digest, record or session moves**: a search filters what
the screen shows; no session, play, tutorial or experiment types into one (`grep -r "search:" data/`: none).

## The searches

Every search of the game goes through one function, `lab::search::matches` (`lab/search.hpp`):

| Search | Where | Keywords |
|---|---|---|
| Supplies (`search:supplies`) | `Ui::Impl::composed` (`ui_notebook.cpp`) | `search::keywords(item)` |
| Storage (`search:storage`) | `Ui::Impl::shown_slots` (`ui_editor.cpp`) | the item's and its goal's |
| The experiments' list (`experiments:search`) | `Ui::Impl::menu_filter` (`ui_menu.cpp`) | the entry's id, title, summary, `keywords` |
| The author's palette (Stage 220, unlanded) | the cabinet's search | as Supplies' |

Until this stage a typed word matched a keyword only by starting it (Stage 61). The other prefix checks in the screen
(`allowed_text`, `done_in_editor`) are the tutorial's gestures, not searches, and stay exact.

## The match

A query's words, any order, any case, each matching one keyword of the item (every word, of one item, as before). A
typed word matches a keyword when:

1. it starts it (Stage 61);
2. three characters or more, from a letter, it lies within it: "sulf" in "bisulfate", "so4" in "h2so4";
3. its first letter the keyword's, it is within `slips_allowed(word)` edits of one of the keyword's starts: a letter
   put in, taken out or changed, two neighbours swapped (the optimal string alignment distance, to the nearest prefix:
   `edits_to_a_start`, three rows of the table, a band of `most` either side, given up once a row's least passes it).

`slips_allowed`: none under five characters or with a digit in it; one from five to seven; two from eight.

- **Five, not four.** With a slip at four letters, the list's "titr" met "litres" (molar volume), "nitrate" (five
  experiments), "nitride" and "tetrammine": ten more rows than the word spelt right. From five, the catalogue's
  queries in the tests leave what they left before, and a misspelt word what its right spelling leaves and at most a
  row or two more ("titraton curv": the titration curve, and the vinegar and carbonate curves, whose summaries say
  "titrated", two slips from "titraton").
- **The first letter as typed.** A slip there met words unrelated but for their ending ("titr": "litres"); a person's
  slips are rarely their first letter.
- **No slips with a digit; no part from a digit.** "250ml" is not "200ml", "h2so3" not "h2so4"; "50ml" lies within
  "250ml" but means another beaker.

## The list's order

The user, 2026-12-05: "yes, rank exact matches first in the experiments list". Supplies and Storage keep their order
(the cabinet's boxes keep their places as a word is typed); the experiments' list (`Ui::Impl::menu_filter`) sorts the
rows left by `search::rank`, stably (the catalogue's order among equals), so Enter opens the nearest.

`word_rank(word, keyword)`: the keyword itself 0, one the word starts 1, one it lies within 2, one a slip from its
start 3, two slips 4, none -1. `rank(query, keywords)`: each word's nearest over the keywords, summed; -1 when a word
matches none. The probe over the catalogue: of thirteen everyday words ("vinegar", "titration", "copper", "acid",
"mercury", "iron", "salt", "flame", "cell", "magnesium", "hydrogen", "carbonate", "vinegr"), only "cell" changes its
first row (Torricelli's barometer, first in the catalogue, has it within its name: now after the galvanic cell and
the battery); the rest already led with a row the word names.

## Cost

`composed` asks every supply's keywords and matches them each frame while a query is typed. Measured (a scratch case,
not kept), the demo's bench, 50 supplies: matching 36-76 µs a frame ("beaker" 44, "conicl" 76, a word nothing
matches 36), building the keywords 1.9 ms (unchanged). The exact start is tried first over every keyword; the parts
and slips only if none starts.

## Tests

- `test_supplies.cpp`: "search: a typed word matches a keyword it starts, a part within it, or one a slip or two of
  spelling from its start; a word with a digit as typed (Stage 225)": the distance, the slips allowed, each way to
  match and each refused.
- `test_supplies.cpp`: "search: Supplies found with a word misspelt or in part, what it finds as the word spelt right
  (Stage 225)": "beakr", "BAEKER", "conicl flaks", "malachyte", "sulphuric", "aluminum", "phenolpthalein", "camra",
  "chlorde", "loride"; "250 beaker", "hot", "flsk", "flask malachite" as before.
- `test_experiments_ui.cpp`: "experiments' list: a word misspelt as a person might type it leaves the rows it would
  spelt right, and Enter opens the first (Stage 225)": typed a character at a time, "titraton curv", "mercury miror",
  "vinegr" and Enter.
- `test_experiments_ui.cpp`: "experiments' list: the rows a query leaves, the nearest first ... (Stage 225)": "cell"
  typed, the rows in sight top to bottom those of `rank`'s order, the galvanic cell first, the battery before
  Torricelli; Enter opens the galvanic cell. `word_rank` and `rank` in the first case above.
- Stage 61's and Stage 78's search tests unchanged and passing.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `word_matches`, `slips_allowed`, `edits_to_a_start`; `matches` through them; tests | done |
| 2 | GAME_SPEC §13.1, §13.7; ARCHITECTURE; CHANGELOG | done |
| 3 | The experiments' list ranked, the nearest first (the user's ask) | done |
| 4 | The commit gate; the user's sign-off (2026-12-05: passed) | done |
