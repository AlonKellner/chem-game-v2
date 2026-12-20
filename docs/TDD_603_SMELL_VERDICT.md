# TDD 603: the blind gallery, the verdict's ranking and the judge (Stage 603)

T-SMELL-4 of `docs/roadmap/SMELL.md` (R-SMELL-3, R-SMELL-4): what the user chooses from, how their choices are
ranked, and an independent judge of the same questions. Everything is in `tools/smell/`, outside every gate; the game
reads nothing of it and no digest, record or session moves.

The user (2026-12-19): "I want you to implement multiple options and baselines, and then select the best one
myself"; "The user should easily tell the intensity and the pleasentness, and then have the rest of the
visualization to help them to identify the smell characteristics and descriptors visually"; a paid multimodal
language model as a judge "for evaluation only".

**What this stage does not hold: the user's verdict and the judge's answers.** Both are the user's to give (the
verdict by eye, the judge by their go on its cost and a key in their environment). The stage builds what each needs
and tests it on answers whose truth is known; the verdict's and the judge's records (`bench/smell/verdict.json`,
`bench/smell/judge.json`) are written when they are given (§7).

## 1. What was built

| Part | Where | What |
|---|---|---|
| The finalists | `smell/final.py` | Nine candidates (§2), each mapping fitted on **every** smell (the ranking's folds are over; this is what the game would take), and what each shows of the lab panel: from the smell's measured description, and from its structure alone; six steps of eight mixtures |
| The gallery | `smell/gallery.py`, `make smell-gallery` | One page (`build/smell/gallery.html`, 160 KB, no file beside it), the finalists' own GLSL in WebGL 2, their names behind letters dealt by the page's seed; five parts (§3); the choices kept in the browser and saved as a file |
| The verdict | `smell/verdict.py`, `make smell-verdict FILE=` | The saved choices ranked (§4) |
| The judge | `smell/judge.py`, `make smell-judge STEP=` | Claude shown two pictures and asked to choose; its trials, their cost without a network, one batch, its answers scored (§5) |

## 2. The finalists

From the leaderboard (`bench/smell/leaderboard.json`, Stage 602): the leading look by each leading mapping, the next
looks by the mapping that ranked best on each, and the two floors.

| Candidate | Why it is shown |
|---|---|
| V3 blob, M4 | first of 56 (mean rank 13.2); the mapping trained end to end against the encoder |
| V3 blob, M2 | third (14.4); the literature's table, no training |
| V3 blob, M5 | eleventh (18.1); both together: whether the eye sees what the measures did not |
| V7 ripples, M2; V1 lines, M2 | second and fourth: a second and third look under the table |
| V5 flow, M4; V4 motes, M4 | ninth and twelfth: the two-colour look (the widest apart to an encoder, Stage 598) and the motes, under the trained mapping |
| V0 swatch, M2 | the floor: what colour alone buys |
| V3 blob, M0r | the null: a random map; a candidate that does not beat it shows nothing |

The plan's funnel said "the best four and the baselines to the user"; nine are shown, since a comparison costs the
user a click and the two mappings lead for opposite reasons (M4 by a smell's words, M2 by people's published
pairs): which of those the eye prefers is the question the measures could not answer.

**The panel's smells** (`tools/smell/panel.json`, never trained on as a set): 41 of the 42 have a row (hydrogen
has none); 5 are odourless by their rows (water, nitrogen, oxygen, mercury, carbon monoxide) and show nothing, their
mark too; 35 have a measured description and are what parts 1 and 2 ask about. A panel smell's point is its measured
description's (a measured row stands above an estimate, SMELL.md §4); the page's switch shows the student's reading
of the structure instead.

**What the mark shows** (`final.pleasantness_of`): the measured pleasantness where there is one (14 smells; Keller's
means, times 1.4: they lie between -0.79 and 0.70 of a scale of -1 to 1); else what the measured description says
outright (5: hydrogen sulfide's "of rotten eggs" is 0.7 of the way to disgust); else the student's two readings in
equal parts (22). The student's pleasantness alone lies between -0.33 and 0.07 for nearly every molecule (Stage 593:
r 0.48 on molecules held out): every face would be neutral.

**Found on the panel, before any choice:**

- **Methane is shown with a smell.** No row says it has none, and the student reads one from its structure. It is the
  panel's one visible miss of the odourless flag, and what "a compound never seen" can get.
- **A smell read from its structure lands some two thirds of the panel's spread away from its measured
  description's picture** (the mean distance in parameters over the panel's mean between two smells: V3 M4 0.66, V3
  M2 0.70, V5 M4 0.78, V0 M2 0.87). The student carries a smell's family, not its picture: the page's switch shows
  it side by side.
- **M2 uses a third of the look's range, M4 most of it** (the mean distance between two panel smells: M2 0.34 on
  every look, M5 0.61, M4 0.68 to 0.84, the random map 0.92). The table's pictures are quieter and nearer each other;
  whether that reads as calm or as indistinct is the gallery's part 1.

## 3. The gallery's five parts

| Part | The question | What it measures |
|---|---|---|
| 1 Which fits? | A smell's name and words; one candidate's picture of it and its picture of another smell | How readable a candidate is: the share told (a half is chance; the random map's share is the zero) |
| 2 Which is better? | A smell; its picture by two candidates | The candidates' order by eye |
| 3 At a glance | Which of two is stronger (by opacity alone, and with the gauge); which is more pleasant (by a face, a nose, a face whose nose wrinkles, and by no mark: the look's lightness) | R-SMELL-4: the share told at each step (0.1 to 0.3 of the opacity; 0.2 to 0.6 of the pleasantness's range of 2) |
| 4 The lab panel | Every panel smell by every candidate, a mark of the user's choosing, the bench light or dark, from the rows or from the structure | Looked at, and a column picked |
| 5 Strips | A smell growing stronger in five steps, then mixing into another in six | Looked at, and a row picked: whether a look changes evenly |

Parts 1 to 3 deal a new question after each choice, from the page's seed (kept with the choices). The pictures are
animated (still under the system's reduced-motion setting). One hidden WebGL canvas draws every tile and each tile
is a 2D canvas it is copied to: a page of 369 tiles (part 4) needs one context, not 369.

**Differs from the plan:** part 4 is drawn over the bench's colour (light or dark), not over a screenshot of the
game: the page stays one file a browser opens from the disk, and E8 (legibility over the real picture) is the
overlay's own question (T-SMELL-8).

## 4. The verdict's ranking

`make smell-verdict FILE=<the saved file>` (`RECORD` by `run.py verdict --record bench/smell/verdict.json`):

- **part 1:** each candidate's share told, with Wilson's 95 % interval;
- **part 2:** each candidate's strength by Bradley and Terry's model (the chance one is chosen over another is its
  strength over their sum; their mean 1), half a win each way added between every two, so a candidate never beaten
  is strong and not without bound;
- **part 3:** the share told by mark and by gauge, with intervals;
- **parts 4 and 5:** the picks counted;
- **the measures against the eye:** Kendall's tau between part 2's order and the leaderboard's mean rank, from ten
  choices on: how far the measures can be trusted the next time (SMELL.md §7).

The saved file holds which letter was which candidate; the page never shows it.

## 5. The judge

Claude Opus 5.5 (`claude-opus-5-5`, effort medium), asked through the Message Batches API (half price; an answer
within the day is soon enough), the answer held to one letter by a schema. Seven candidates: the leaderboard's six
among the finalists, and the random map.

| Kind | Trials | The question |
|---|---|---|
| fits | 7 candidates x 35 smells x 2 other smells x 2 orders = 980 | part 1's: the smell's name and words, two sheets of four frames |
| better | 21 pairs x 12 smells x 2 orders = 504 | part 2's |
| stronger | 2 (without and with the gauge) x 20 x 2 orders = 80 | part 3's, one frame of the cursor's glyph each |
| pleasant | 4 marks x 20 x 2 orders = 160 | part 3's |

**Every question is asked twice, its two pictures swapped:** a judge that favours a place scores a half on `fits`
and on the glances, and gives every candidate the same strength (tested). The share of first pictures chosen is
reported beside the answers.

**A request carries** the two pictures, a smell's name and its words, and a short instruction; no candidate's name
(tested), nothing of the user or the project. **The key** is the environment's (`ant auth login`, or
`ANTHROPIC_API_KEY`), never a file's. **Nothing is sent without the user's go:** `STEP=send` refuses without
`YES=1`, and `STEP=estimate` needs no network.

**The cost, said before it runs** (`make smell-judge`): 1,724 requests, 1.21 million tokens in (a picture counted
at a token a 28 x 28 patch: 225 a sheet, 276 a glyph), and an answer with its thinking guessed at 150, 500 or 1,200
tokens: **5, 11 or 23 dollars** as a batch (at 4 and 20 dollars a million tokens, halved). `ONLY=n` sends the first
n of each kind: a trial of a few cents that says what an answer does cost, before the whole.

**For evaluation only** (the user's decision): no answer of the judge reaches a mapping's fitting; the judged
candidates are already fitted when it is asked.

## 6. Tests

`make smell-check`: 238 cases. `tests/test_verdict.py` (6): planted strengths are found in their order and near
their ratios; one never beaten is strong and bounded; nothing chosen is every candidate alike; each part is counted
its own way; Wilson's interval holds the share and narrows; the order's agreement with the leaderboard is said.
`tests/test_judge.py` (7): every trial is asked twice with its pictures swapped and its right answer with them; the
trials are the same from a seed and ask of no odourless smell; a glance's right picture is the stronger or the more
pleasant; the estimate is the pictures and the answers at the batch's price; a request carries two pictures, a
question and nothing else; a judge that sees scores 1 and one that favours a place a half; answers not given are
not counted.

`make smell-gallery CHECK=1`: a headless Chrome opens the page and the page walks itself (four choices in each of
parts 1 to 3, a pick in 4 and in 5); what it chose is read by the verdict. As run: six programs compiled, each part's
first tile drawn in 85 to 133 colours, 369 tiles in part 4 and 99 in part 5, 14 choices read, nine letters dealt.
The browser is ended after a minute at most.

## 7. What is the user's

| | How |
|---|---|
| The verdict | `open build/smell/gallery.html` (after `make smell-gallery`); the page's Save; `make smell-verdict FILE=~/Downloads/smell-verdict.json` |
| The judge's go | Its cost is §5's; with a key in the environment: `make smell-judge STEP=send YES=1 ONLY=5` (a trial), `make smell-judge STEP=take`, then the whole |
| Which look, which mark, which mapping the game takes | After the verdict; T-SMELL-5 to T-SMELL-8 are planned from it |
| Whether OpenPOM's space (S1: the best read from structure, Stage 602) may be used | Its labels' terms (SMELL.md §11) |

## 8. Phases

| Phase | What | State |
|---|---|---|
| 1 | The finalists fitted on every smell and mapped onto the panel; the mark's pleasantness | done |
| 2 | The gallery's page, its five parts; the page's own walk | done |
| 3 | The verdict's ranking, tested on planted choices | done |
| 4 | The judge: trials, estimate, batch, scoring; tested without a network; sample pictures looked at | done |
| 5 | The documents; the commit gate | done |
| 6 | The sign-off asked of the inbox (request 7: signed, on the user's behalf, 2026-12-19; the verdict and the judge's go stay the user's); the land (after Stages 593, 598 and 602, which it is built on) | signed; lands after them |
| 7 | The user's verdict and the judge's answers, recorded (a stage of their own when they are given) | the user's |
