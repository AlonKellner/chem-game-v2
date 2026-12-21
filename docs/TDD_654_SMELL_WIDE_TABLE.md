# TDD 654: the wide table of looks found, and a compound with no row on the rows' own numbers (Stage 654)

T-SMELL-5b2 (`docs/roadmap/SMELL.md` §8; R-SMELL-9, R-SMELL-1 partly). Everything is in `tools/smell/`, outside every
gate; the game reads nothing of it and no digest, record or session moves.

The user, 2026-12-21, at Stage 639's sign-off (inbox request 77): the game ships **the table of looks found directly,
with no mapping** (the spreading term at 8, the bands' direction held). Stage 639 found the lab's 43 looks that way
and left two things a table needs before the user's review of it (the plan's step 3):

- **the wide table**: a look for every compound the sources that may ship describe (`lab.wide`: PubChem's
  hazard-databank odour text, drafted by Stage 637's procedure, 824 compounds described), more rows than one
  finding draws;
- **a compound with no row**: "a noisy alteration of the similar molecule, sharing some of the parameters, but
  different on others, so the resemblence is obvious, but they are not the same. Learn the ways in which similar
  molecules vary in smells from the data" (the user, 2026-12-20). Stage 639 learned that in the smell space, where
  a mapping turned a smell's point into a look; a table has no such step, so the rule is learned here on the rows'
  own numbers.

And said during the stage (the user, 2026-12-21), for the game's stages (§6): the look sharp at any zoom, and its
motion by the host's time.

## 1. What changed

| Part | Where | What |
|---|---|---|
| A table kept by words | `tell.wide_doc`, `tell.keys`, `tell.of_words`; `Found` with `config["by"] == "words"` | A look is its words': a row finds its look by what it says, and rows of the same words have one look (§2) |
| Found a part at a time | `learned.found_by_parts`; `found_together(scales=)`, its dealing of the frozen rows; `make smell-found WIDE=1` | Each part against every row found before it, none of them moving; kept after each part, taken up again where it stopped (§3) |
| The measures on hundreds of looks | `tell.measure(smells=)`, `heaps(most=)`, `as_seen` a few at a time; `tell.words_sheet` | D1 to D5, M1, M2, P1, P2, S1 over every distinct words' look; a sheet with alike words side by side (§4) |
| Relatives on the rows' own numbers | `relatives.units`, `rows_of`, `of_rows`, `fit(shift=)`, `altered(still=)`, `score(still=, shift=)`; `tell.of_table`, `nearer`, `no_row_sheet`, `ALTERED`, `FLOOR`; `make smell-relatives TABLE=wide` | Every compound in turn held out by fold and given its nearest relative's look, altered; its pleasantness and threshold its five relatives', with no dice (§5) |
| Records | `bench/smell/tell.json` (the run `table:wide`), `bench/smell/relatives_rows.json` | The wide table's measures; the rule's score on its rows |

## 2. A look is its words'

Of the 824 compounds the sources describe beside the lab's rows, **519 distinct words** (and 273 distinct prompts:
74 rows say "aromatic" and nothing else, 50 "pungent", 25 "sweet"). Found row by row, two compounds of the same
words would be given two looks that differ by the finding's dice alone (Stage 639: two findings of one table agree
at 0.60 in their colours and 0.27 in their knobs): a difference that says nothing, between smells the sources call
the same. So **the table is kept by words**: one look for each distinct words, and every row that says them has
it, to the bit. It is the user's "alike smells may look alike" at its end: the same words, the same look.

What follows from it:

- 867 described compounds (the lab's 43 and the 824) are 562 looks; the lab's 43 words are each one row's.
- A row whose words are corrected finds its look by its new words: found if no row said them before (one row
  against the table as it stands, as Stage 639's added rows), there already if one did.
- Rows that differ in a word differ in their looks as their smells do (the term: §3), so "sweet" and "sweet;
  chloroform-like" are alike and not the same.
- The wide rows' words are the procedure's drafts, read by no person ("odorless or aromatic", "2100 mg cu m sweet;
  chloroform-like" are among them): what a draft says wrongly its look says too. Corrections are the review's
  (the plan's step 3) and Stage 637's procedure's.

## 3. Found a part at a time

`found_together` draws at most 96 pictures a step (the GPU's memory and a step's time), so 519 looks are found in
**parts of 64, each against every row found before it**, as a compound added later is found against the table as
it stands (Stage 639): the rows found are drawn at every step, take part in both terms and are not changed.

- **The lab's own table is where it begins** (`FROM=lab_d8`, the one the user chose): none of its 43 looks moves.
- **The frozen rows dealt to a step**: where they do not all fit beside a part (from the second part on), half of
  a step's are dealt from those whose smells are nearest the part's (each new row's eight nearest), half from
  all. A new look has to lie beside its like and apart from the rest; dealt evenly from hundreds, its like would
  come up once in many steps.
- **One set of the term's scales** for every part (`scales`: how far apart two random looks and two smells are),
  measured once over every row and kept with the table, so no part is held to its own.
- **The order** is dealt once by the seed, so a finding stopped and taken up again goes on as it would have; the
  table is kept after each part (`make smell-found WIDE=1 NAME=wide SPEND=860`: no part begun that would end
  after the hold), a hold of fifteen minutes finds two parts.

Found: nine parts (eight of 64 and one of 7), 240 steps each, 1.6 s a step with 96 pictures: 6.5 minutes a part,
**an hour of the GPU in five holds**, each under fifteen minutes. Every part ended about where the others did
(the loss 4.45 to 4.69 a part; the lab's own table 3.5, with 43 pictures a step and so fewer to tell apart). The
table is `made/learned/table_wide.npz`: 562 rows of 14 numbers and their words, 60 KB.

## 4. The wide table measured

`make smell-tell MODEL=table:wide RECORD=1`: every distinct words' look (562), scored by SigLIP 2, which took no
part in the finding. Beside it the lab's own table (Stage 639, its 43 among themselves):

| | The wide table (562 looks) | The lab's (43) |
|---|---|---|
| D1 a sighting given to its own look (chance) | **0.562** (0.002) | 0.814 (0.023) |
| D4 recognised: red-blind, green-blind, no hue | 0.37, 0.38, 0.20 | 0.66, 0.69, 0.48 |
| S1 a picture's own words among the others'; by form alone; by colour alone | **0.826**; 0.695; 0.732 | 0.860; 0.693; 0.711 |
| D2 pairs the same to the eye, of 157,641 (of smells over 0.2 apart) | 23 (20) | 0 |
| D2 as other eyes see: red-blind, green-blind, no hue | 46, 45, 182 | 0, 0, 1 |
| The eye: colour to the nearest other look (a just-noticeable difference 0.02); form | 0.032; 0.154 | 0.050; 0.199 |
| D3 looking apart tracks smelling apart, over every pair | 0.155 | 0.403 |
| D5 a number's spread (dealt evenly: 0.29); directions filled | 0.18 to 0.31; 0.81 | 0.67 filled |
| M1 a mixture's walk in order; M2 its largest step at worst (even: 0.062) | 0.924; 0.305 | 0.963; 0.224 |
| P1 a pulse moves the colours, in just-noticeable differences: median; least | 2.7; 0.56 (23 of 553 under one) | 3.1; 0.79 |
| P1 which way a pulse goes, read by every eye | all | all |
| P2 D1 at a pulse's top, the face over the look | 0.07 | 0.17 |

What it says:

- **A look is recognised among 562 more than half the time** from a part of it, turned, at half opacity over
  the wall or the bench (chance: one in 562), and a picture says its own words as well as the lab's did (0.83).
  Thirteen times the looks, and the range is in use (every number spread, four fifths of the directions filled).
- **The pairs the eye cannot tell apart are alike smells whose drafts are worded apart.** 23 pairs of 157,641;
  20 are counted as smells not alike, and the twelve farthest of those each share their leading word of experience
  ("ether-like; ethereal" beside "in concentration of less than 20% ... ethereal and sweetish"; "phenolic; sweet,
  tarry" beside "phenolic; pungent"): a draft's other words move its vector, and the look goes by what the two
  share. These go when a person settles the drafts' words (the review, §7).
- **With no hue the table is crowded**: 182 pairs the same, one sighting in five recognised. Among 43 looks form
  alone told them apart; among 562 it does not, and a player who sees no hue at all reads the cursor's words. Red-
  and green-blind eyes: 46 and 45 pairs, a sighting recognised 0.37 and 0.38.
- **Looking apart tracks smelling apart less over every pair** (0.155 against the lab's 0.403): most pairs of 562
  smells are simply unlike (a vector's distance near 1 either way), and a new look meets 32 of the rows found
  before it at a step where the lab's 43 met each other at every step. Near smells are kept near as well as in
  the lab's table: a look's nearest smell's look lies at the 0.31 quantile of its distances to all looks in their
  numbers, the lab's 43 among themselves at 0.32 (a half: no nearer than any); pairs of smells under 0.1 apart
  have looks 3.7 apart in their numbers, pairs of strangers 5.2. On the sheet (`build/smell/table_wide_words.png`,
  alike words side by side) the families read: the sweet ones' pink and brown swirls, the fishy and ammoniacal
  ones' broken cyan, the pungent and acrid ones' purple zigzags, the ethereal ones pale and soft.
- **A mixture's walk** is in order (0.92) with its worst step a third of the way (the lab's 0.22; a pair of long
  drafts).

## 5. A compound with no row, on the rows' own numbers

The rule is Stage 639's (`smell/relatives.py`: the likeness of two structures, the shift a difference of structure
tells, the spread left at each likeness, dice of the compound's own structure), learned on **what the table
holds**: each row's fourteen numbers before their sigmoid, to unit spread (`units`). Every compound in turn is held
out by fold (five), the rule learned on the other folds' rows, and the compound given a look from its relatives'
numbers (`of_rows`); the given look is then drawn and compared with the look its own words were found, and with
its relative's (`tell.of_table`). The rule as Stage 639 had it (five relatives' mean, the shift, half the spread)
was scored first, and remade from what the score said (below).

- **What else a row says** (its pleasantness, its threshold's logarithm) a compound with no row takes from its
  relatives too, **with no dice**: an alteration is there so that a relative's look is not the same look; a
  threshold thrown by dice would only be a wrong strength. (The plan said "with the learned spread": the spread
  is reported as how sure the number is, and not drawn from. For the user's review.)
- **The labels this is learned on are the table's own rows**, from the sources that may ship: the fragrance
  labels take no part (Stage 639's rule in the smell space was learned on them, which left a licence question;
  on the rows' own numbers there is none of that kind).

**What the wide table says of relatives** (867 compounds, each held out by fold; `make smell-relatives TABLE=wide
BY=siglip2 RECORD=1`, `bench/smell/relatives_rows.json`):

| What five relatives tell of a compound's, by how alike its nearest is (the share of the variance; 0: the mean of all) | 0 to 0.3 | 0.3 to 0.45 | 0.45 to 0.6 | 0.6 to 0.75 | 0.75 to 0.9 |
|---|---|---|---|---|---|
| Its look's numbers | -0.17 | -0.15 | -0.20 | -0.19 | -0.29 |
| Its pleasantness | 0.12 | 0.15 | 0.26 | 0.11 | 0.27 |
| Its threshold | -0.20 | 0.20 | 0.33 | 0.64 | 0.43 |

- **A look's numbers carry no family resemblance.** Relatives' own looks are as far apart as strangers': 6.7
  just-noticeable differences of colour against 7.3, 0.92 by SigLIP 2 against 1.01, and in their numbers every one
  of the fourteen wanders between near relatives as between strangers (none is shared more than another). Two
  reasons, both measured: in these rows relatives' *smells* are little alike to begin with (five relatives tell
  none of the variance of a compound's words' vector at any likeness; the nearest relative's smell is nearer the
  true one than another's 0.64 of the time, 0.75 over a likeness of 0.75; the drafts are noisy, and Stage 639's
  fragrance rows told 0.2 to 0.4), and alike smells' looks are alike only loosely (§4).
- **So the look a compound with no row is given is a sign of its kin, not a forecast of its smell.** F1, the given
  look nearer its own row's true look than another row's (a half: nothing told): 0.59 by SigLIP 2, 0.53 by the
  eye's colour, 0.51 by its form; the nearest relative's own look 0.60, 0.54, 0.52; another row's 0.51, 0.50,
  0.51. What the user asked is the resemblance to "the similar molecule", and that is by construction.
- **One relative, not five.** Five relatives' numbers' mean is no one's look: before any alteration it is 4 just-
  noticeable differences of colour from the nearest relative's. The look given is **the nearest relative's own,
  altered** by dice of the compound's own structure, each number by the spread learned between a compound and its
  nearest relative at that likeness, times a strength.
- **No shift.** What a difference of structure says of a difference of numbers is nothing (F1 in the numbers from
  five relatives 0.578, with the shift 0.576; pleasantness worse with it), and a ridge fitted on the rows made the
  spread look smaller than it is on rows it has not seen. `fit(shift=False)`: with it the spread given in full is
  exactly as far from the relative as true relatives are (F2: 1.00).
- **The strength is a design value: 0.3** (`tell.ALTERED`). At 0.3 the given look is 2.4 just-noticeable
  differences of colour from its relative's (a true relative's 6.7, a stranger's 7.3), its form 0.28 from it (0.40,
  0.42), 0.30 by SigLIP 2 (0.92, 1.01): plainly its relative's, and not the same (one in twelve within one just-
  noticeable difference of colour, its form then differing). In full it is a stranger. The review page shows two
  strengths (§7).
- **Pleasantness and the threshold are the five relatives'** (weighted by likeness, no dice): pleasantness goes
  with the true at r 0.53, off by 0.21 of the scale (the mean for all: 0.23); the threshold at r 0.53, off by 0.67
  of a decade (0.89). The threshold is where a relative tells most.
- **The floor is a design value: 0.45** (`tell.FLOOR`). A floor is where relatives begin to tell; of a look's
  numbers they tell nothing at any likeness, so none is learned from them. 0.45 is where one relative begins to
  tell a threshold here and the floor Stage 639 learned in the smell space; 46% of the compounds have a relative
  that alike. Under it a compound goes by its groups (tier 3, the data stage).
- F3: the same compound is given the same look to the bit when asked again; two compounds of the same relative
  are given two.

The lab's rows as if they had none, each as three looks (its own, the one given, its relative's own; greyed where
no relative is 0.45 alike): `build/smell/table_wide_no_row.png`. The mirror images take each other's look,
altered ((R)- and (S)-carvone, the limonenes: alike 1.00); cadaverine takes hexamethylene diamine's (0.88), ethyl
acetate n-propyl acetate's, isoamyl acetate isobutyl acetate's.

## 6. Said during the stage, for the game's stages

The user, 2026-12-21: "currently the animation is rendered with pixels at a very specific scale. In game on the
full screen mode it should support any zoom scale, and have anti-aliasing or something to make sure it's not
pixelated. Perhaps signed distance fields is the correct solution here? Also, it smell animations should always fit
the host time, and not be affected by the speedup or slowdown of the lab, they are independent from the rest of the
animations."

Written into `docs/roadmap/SMELL.md` §9 (decisions 18 and 19) and T-SMELL-8's row. What was answered:

- The bands are a formula of the place (a field cut at a level), which is what a distance field is without a
  texture of one; the research's pictures are 128 pixels with one fixed softness of edge, and that is the
  pixelation. In the shader an edge is one pixel wide by the field's own slope on the screen, at any zoom; where a
  band would be under two pixels the pattern fades to its mean colour; a baked texture of distances would round
  the teeth at its own resolution and still shimmer far out.
- The one choice was shown on a strip (two looks at eight zooms, from a quarter to eight times; a scratch drawing,
  `build/smell/zoom_strip.png`, not kept in the pipeline): a picture of the look enlarged (blurred from 1.3 times,
  blocks by 4); drawn at the zoom with **the bands growing with it** (sharp at every zoom; a few large shapes at 8
  times, a fine texture at a quarter); drawn at the zoom with the bands' size on the screen kept by the doubling
  nearest the zoom (sharp, the same character throughout, a band between 0.7 and 1.4 of its width); and the two
  doublings about the zoom mixed (between doublings a busier pattern that is neither). Recommended: the size
  kept. **The user: "I like the second option, of bands growing with the zoom, sharp at every level."** So the
  pattern is the bench's: held to it, growing and shrinking with the zoom, an edge a pixel wide at every level.
  The cursor's glyph is its panel's size at any zoom, so a smell's look as the table has it is always at hand.
- The drift, the tint's pulse, the face's flash and the easing of the strength shown go by the host's seconds,
  handed in by the host (the lab reads no clock; a test hands its own); the smell's layer is in no record's digest.

## 7. What follows

- **The review page** (the plan's step 3, T-SMELL-5c): the lab's looks, the wide table's sheet, mixtures, rows as
  if they had none beside their true looks (at two strengths), the tint and its faces, the motion, one look at
  several zooms both ways (§6), three standard levels. Its sign-off is the user's review; the wide rows' words
  corrected there are found again.
- Tier 3 (no relative near enough: functional-group rules) and whether a compound smells at all (its relatives'
  answer, with the wide table's 677 odourless rows): with the data stage (T-SMELL-5d).
- The paid judge (Stage 603) is not adapted to these tables and nothing was sent; it waits for its estimate and
  the user's own go, as before.

## 8. Verification

- `make smell-check`: 339 passed. New: a wide table found a part at a time and taken up where it stopped
  (rows found before a part unmoved, the order kept, the nearest frozen rows dealt where they do not all fit, a
  table kept by words asked by words); the rule on a table's own rows on planted families (a held-out row nearer
  its own, altered and not a copy, what is no part of the look given with no dice, the numbers back through
  `units`, which numbers wander); a compound as if it had no row under a made-up table (never its own relative,
  its relative's look altered, the same again, the sheet drawn).
- `make smell-found WIDE=1 NAME=wide` (five GPU holds), `make smell-tell MODEL=table:wide RECORD=1`, `make
  smell-relatives TABLE=wide BY=siglip2 RECORD=1`: the records above.
- `SKIP_GODOT=1 make gate`: ok (core, ctest 432 entries, goldens), with main merged. No digest, record or session of the game moves: nothing of it reads
  `tools/smell/`.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | A table kept by words, found a part at a time (planted test) | done |
| 2 | The rule on a table's own rows, scored by fold in numbers and by pictures (planted test) | done |
| 3 | The wide table found (nine parts, GPU holds of fifteen minutes at most) | done |
| 4 | Measured: the wide table's looks told apart; the rule's score on its rows; the rule remade from what it said (one relative, no shift) | done |
| 5 | Documents, gate, sign-off | signed off by the inbox, on the user's behalf (2026-12-21; inbox request 100): the design values (the alteration's strength, the likeness under which a compound has no relative, no dice on a threshold) left for the user at the review page |
