# TDD 602: a smell mapped to a look, and the mappings ranked (Stage 602)

T-SMELL-3 of `docs/roadmap/SMELL.md` (R-SMELL-3, partly): the mappings from a smell point to a look's parameters,
each by every look, fitted and scored by cross-validation over molecules, and a first ranking of the candidates
before the user's own. Everything is in `tools/smell/`, outside every gate; the game reads nothing of it and no
digest, record or session moves.

The user (2026-12-19): "a pipeline which given a parametric visualization function ... trains a semantic and
meaningful mapping from smell space to the parametric visualization space"; "implement multiple options and
baselines, and then select the best one myself"; "a proper evaluation for the pipeline, such that we know it works
well using cross validation ... an initial ranking of the visualization baselines before I get to rank them with my
final verdicts". The user's own training idea (prompts "An abstract representation of a smell. <descriptors>."
against a CLIP-like encoder, a smell joined to the parameters through the descriptors' embedding) is M3 here, and
its end-to-end form M4.

## 1. What was built

| Part | Where | What |
|---|---|---|
| The render tables | `smell/tables.py`, `make smell-tables` | Each look's 2,048 parameter points (a scrambled Sobol sequence) and each one's picture as an encoder's vector, two frames averaged, by both encoders; on the GPU (SigLIP 2 at 70 pictures a second, CLIP at 200; the CPU's answers to 2e-7 of a cosine), kept in chunks |
| The smells | `smell/space.py` | The 5,691 molecules with a description: the smell point as the rows say it and as the student (Stage 593) reads it from the structure, held out; the descriptors, the irritancy, the fold, the prompt; each prompt's vector by both encoders |
| The surrogate | `smell/surrogate.py` | A look as an encoder sees it: a small network from parameters to the picture's centred vector, fitted to the table, its fidelity measured on rows held out (§3) |
| The literature's table | `tools/smell/priors.json`, `smell/priors.py` | Each of the vocabulary's 211 words: the colour of what it names, how harsh, how fine; a smell's words read back from its point (a ridge fitted on smells); the canonical channels to each look's own parameters |
| The mappings | `smell/mappings.py` | Two nulls, the space's own components, the literature, the user's two steps, end to end, both (§2) |
| The ranking | `smell/rank.py`, `make smell-rank`, `bench/smell/leaderboard.json` | Five grouped folds, eight measures with their zeros, the mean rank and its spread (§4, §5) |
| The frames' check | `make smell-rendered`, `bench/smell/rendered.json` | The best combinations' held-out smells truly rendered and scored again (§6) |
| The spaces | `make smell-rank SPACE=`, `bench/smell/spaces_S*.json` | The same on OpenPOM's embedding (S1) and on the 138 descriptors (S2), on the molecules all three hold (§7) |
| The page | `smell/report.py`, `make smell-report` | The leaderboard as a table to read |

## 2. The mappings

What a mapping reads of a smell: its point on the training smells' first 32 principal components, and its
irritancy. What it gives: the look's parameters, each in 0 to 1. Each is fitted on four folds' smells **as the rows
say them** and asked of the fifth.

| Id | Mapping | Fitted |
|---|---|---|
| M0r | A random smooth map (a random matrix through a sigmoid) | nothing: the zero no meaning reaches |
| M0s | M4 with the smells' prompts dealt to other smells | the zero of a trained mapping |
| M1 | The smell space's own components laid on the parameters, each spread evenly | the components |
| M2 | **The literature:** the smell's words read back from its point, each word's source colour, harshness and fineness from the table, the irritancy added to the harshness | the words' read-back (on smells; no encoder) |
| M3 | **The user's two steps:** a ridge from the smell to its prompt's vector; then the parameters whose pictures lie nearest that vector in the render table (the eight nearest, weighted) | the ridge |
| M4 | **End to end:** a network (33 inputs, 128 hidden, P outputs through a sigmoid) trained so that a smell's picture, through the surrogate, is the one its prompt picks among 256, and the prompt the one the picture picks (a contrast both ways, temperature 0.07, 500 steps); a quarter of each batch are half-and-half mixtures | the network |
| M5 | **Both:** M2's answer plus a learned remainder (added before the sigmoid, starting at nothing) under M4's loss, the remainder kept small and near smells kept near (the correlation of distances) | the remainder |

A mapping is trained against SigLIP 2 and scored by LAION's CLIP, so a mapping that learned one encoder's quirks
does not score by them. Both sides are centred (the pictures on the look's table, the prompts on the training
smells' mean), as E0 did.

## 3. The surrogates

A rendered picture's vector against what the surrogate says of its parameters, on 307 table rows held out (the
cosine of the centred vectors; how often the true row is the nearest of the 307):

| Look | SigLIP 2 | CLIP |
|---|---|---|
| V0 swatch | 0.93, 73 % | 0.92, 75 % |
| V1 lines | 0.87, 87 % | 0.89, 91 % |
| V2 wisps | 0.81, 67 % | 0.81, 75 % |
| V3 blob | 0.80, 70 % | 0.82, 77 % |
| V4 motes | 0.83, 75 % | 0.81, 78 % |
| V5 flow | 0.77, 79 % | 0.78, 81 % |
| V6 strokes | 0.80, 80 % | 0.80, 84 % |
| V7 ripples | 0.81, 71 % | 0.82, 82 % |

Good enough to train through and to rank by, not to take a number from: §6 scores the best on frames truly rendered.

## 4. The measures

Each on the held-out fold's smells, mapped twice: **as the rows say them** (what the mapping can do) and **as read
from the structure** (what a compound never seen gets: the game's case, and the one the ranking reads).

| Measure | The question (SMELL.md §7) | What it is | Nothing |
|---|---|---|---|
| Words | E2: do held-out smells look like their words? | A smell's picture against every held-out smell's prompt: the share of the others' its own beats | 0.5 |
| Labels | E2 | Each descriptor's AUROC: pictures of smells that have it above those that do not; the mean over descriptors with 15 smells or more | 0.5 |
| Near | E3: do near smells look near? | Over pairs of smells, the rank correlation of how unlike their descriptors are (Jaccard) with how unlike their pictures are | 0 (M0r: 0.13) |
| Apart | E4: can smells be told apart? | The chance that two smells with no descriptor in common look less alike than two that share half or more | 0.5 (M0r: 0.67) |
| Between | E5: is it smooth? | A half-and-half mixture's parameters: how far from the middle of its parts', as a share of their distance | 0 is straight between |
| Steady | E5, and the whole pipeline's noise | How far the structure's reading moves the parameters from the rows', as a share of the distance between two smells | 0; 1 is as far as another smell |
| Colour | E7: does it agree with people? | The published pairs (`known_answers.json`): the chance that a smell whose words a pair names is shown nearer the pair's colour than a smell without | 0.5 |
| Shape | E7 | The AUROC of the look's harshness: smells with spiky words (pungent, sharp, sour, spicy) above smells with round ones (sweet, creamy, juicy) | 0.5 (a look with no harshness: 0.5) |
| Dims | E4 | The share of the look's parameters in use (the participation ratio over P); said, not ranked | |

A smooth map of the smell space already keeps unlike smells apart (M0r's 0.67), since the space itself does; the
nulls' rows say where each measure's zero lies. The order is the **mean rank** over the eight measures (Words,
Labels, Near, Apart, Colour and Shape from the structure; Between; Steady), with its spread from fold to fold (each
fold ranked by itself).

**Colour was first counted as "inside the pair's region" and changed to nearness before the full run.** A smell has
some four words and its colour is all of theirs: by the first count even the table's own colours for a smell's true
words scored 0.55 of 1, so the measure could not tell candidates apart. Changed on one look's trial, for that
reason, before any other look was scored.

**The measures are tested on themselves** (`tests/test_mappings.py`): a picture that is its smell's own prompt
scores the most on every one and the same pictures dealt to other smells score nothing; a planted mapping (a made-up
encoder whose truth is known) is recovered on held-out smells by M3 and M4 (cosine over 0.8) and not by the nulls
(under 0.2).

## 5. The ranking

56 combinations, five folds, 5,691 smells (`bench/smell/leaderboard.json`; `make smell-report` for all rows).

**By mapping** (the mean over the eight looks; Shape over the seven with a harshness):

| Mapping | Words: rows | structure | Labels | Near | Apart | Between | Steady | Colour | Shape | Dims | Mean rank |
|---|---|---|---|---|---|---|---|---|---|---|---|
| M0r random | 0.49 | 0.49 | 0.50 | 0.13 | 0.67 | 0.14 | 0.70 | 0.54 | 0.56 | 0.80 | 36.9 |
| M0s dealt | 0.51 | 0.50 | 0.50 | 0.16 | 0.65 | 0.21 | 0.71 | 0.47 | 0.52 | 0.59 | 41.7 |
| M1 components | 0.51 | 0.50 | 0.49 | 0.16 | 0.72 | 0.10 | 0.63 | 0.56 | 0.51 | 0.92 | 29.5 |
| **M2 the literature** | 0.62 | 0.54 | 0.53 | **0.25** | **0.73** | 0.23 | **0.62** | **0.64** | **0.76** | 0.61 | **17.6** |
| M3 two steps | 0.79 | **0.64** | 0.56 | 0.17 | 0.68 | 0.45 | 0.76 | 0.59 | 0.56 | 0.78 | 30.7 |
| **M4 end to end** | **0.82** | **0.64** | **0.57** | 0.20 | 0.71 | 0.19 | 0.64 | 0.57 | 0.56 | 0.71 | 20.2 |
| M5 both | 0.80 | 0.61 | 0.56 | 0.19 | 0.69 | 0.23 | 0.66 | 0.62 | 0.64 | 0.82 | 23.0 |

**The first fourteen** (the mean rank and its spread from fold to fold):

| # | Look, mapping | Mean rank | | # | Look, mapping | Mean rank |
|---|---|---|---|---|---|---|
| 1 | V3 blob, M4 | 13.2 ± 1.8 | | 8 | V2 wisps, M2 | 16.9 ± 1.1 |
| 2 | V7 ripples, M2 | 14.4 ± 1.1 | | 9 | V5 flow, M4 | 17.6 ± 1.2 |
| 3 | V3 blob, M2 | 14.4 ± 0.6 | | 10 | V1 lines, M4 | 17.9 ± 2.0 |
| 4 | V1 lines, M2 | 14.7 ± 0.6 | | 11 | V3 blob, M5 | 18.1 ± 1.4 |
| 5 | V4 motes, M2 | 15.2 ± 1.0 | | 12 | V4 motes, M4 | 18.1 ± 1.5 |
| 6 | V7 ripples, M4 | 16.2 ± 2.1 | | 13 | V5 flow, M2 | 18.2 ± 1.1 |
| 7 | V6 strokes, M2 | 16.6 ± 0.9 | | 14 | V5 flow, M5 | 19.4 ± 2.8 |

**By look** (the mean over M2, M4 and M5):

| Look | Words: rows | structure | Labels | Near | Apart | Colour | Shape | Mean rank | Its best |
|---|---|---|---|---|---|---|---|---|---|
| V0 swatch | 0.74 | 0.59 | 0.57 | 0.14 | 0.66 | 0.63 | (none) | 29.4 | M1, 28.2 |
| V1 lines | 0.76 | 0.60 | 0.55 | 0.21 | 0.70 | 0.64 | 0.67 | 18.1 | M2, 14.7 |
| V2 wisps | 0.73 | 0.59 | 0.54 | 0.21 | 0.70 | 0.59 | 0.71 | 21.4 | M2, 16.9 |
| **V3 blob** | 0.77 | 0.60 | 0.57 | 0.22 | 0.72 | 0.63 | 0.69 | **15.2** | M4, 13.2 |
| V4 motes | 0.73 | 0.58 | 0.55 | 0.24 | 0.74 | 0.60 | 0.59 | 19.0 | M2, 15.2 |
| V5 flow | 0.77 | 0.62 | 0.58 | 0.24 | 0.72 | 0.60 | 0.64 | 18.4 | M4, 17.6 |
| V6 strokes | 0.75 | 0.60 | 0.54 | 0.21 | 0.70 | 0.59 | 0.61 | 23.9 | M2, 16.6 |
| V7 ripples | 0.75 | 0.59 | 0.54 | 0.26 | 0.74 | 0.57 | 0.66 | 16.7 | M2, 14.4 |

What it says:

- **The pipeline works, and the nulls say so.** Every null is in the last nineteen rows; a trained mapping's
  picture of a held-out smell beats four fifths of the other smells' descriptions (0.82) where a null's beats half,
  scored by an encoder it was not trained against.
- **Two mappings lead, for opposite reasons.** M4 (end to end) is the best at a smell's words (0.82; 0.64 from the
  structure) and smooth (a mixture 0.19 off the middle). M2 (the literature) is the best at what people are
  published to match (colour 0.64, shape 0.76 from the structure), at near smells looking near and at steadiness,
  and the worst of the meaningful ones at the words (0.54). Their mean ranks are within each other's spread: **the
  measures do not choose between them; the user's eye does** (T-SMELL-4).
- **The user's two steps (M3) find the words as well as M4 and are not smooth:** a half-and-half mixture lies 0.45 of
  its parts' distance off their middle (M4: 0.19), and the structure's reading moves the picture three quarters as
  far as another smell would. Reading the nearest pictures from a table jumps; M4 is the same idea made continuous.
- **M5 (both) was expected to do best and does not.** It lies between its parts on nearly every measure: the
  learned remainder buys words (0.54 to 0.61 from the structure) and pays in shape (0.76 to 0.64). A weaker remainder is
  M2, a stronger one M4; no setting of one knob beats both ends on these measures.
- **Shape comes only from the table**, as E0 said it would (Stage 598): M4's harshness follows people at 0.56
  (nothing: 0.5), M2's at 0.76.
- **Every look with a shape beats the swatch** (mean rank 15 to 24 against 29): the two parameters beyond colour
  carry something. Among them the blob leads and the strokes trail, by less than the mappings differ. The flow's
  eight parameters buy the best words (0.62) and use the least of what they have (0.59).
- **The structure is the weak link.** Words fall from 0.82 to 0.64 when the smell is read from the structure and
  not from the rows, and the picture moves 0.62 to 0.66 of the way to another smell's (Steady). What a compound
  never seen is shown is a blurred version of its smell: a better student moves every row.

## 6. On frames truly rendered

The funnel's second step: 400 held-out smells a fold of each combination below rendered and embedded by the scoring
encoder, each measure by the surrogate and by the frames on the same smells (`bench/smell/rendered.json`).

| Combination | Words: surrogate, frames | Labels | Near | Apart |
|---|---|---|---|---|
| V3 blob, M4 | 0.64, 0.62 | 0.59, 0.56 | 0.19, 0.16 | 0.72, 0.68 |
| V7 ripples, M2 | 0.52, 0.51 | 0.51, 0.51 | 0.26, 0.22 | 0.76, 0.73 |
| V3 blob, M2 | 0.55, 0.54 | 0.56, 0.54 | 0.26, 0.21 | 0.75, 0.71 |
| V1 lines, M2 | 0.55, 0.53 | 0.54, 0.52 | 0.25, 0.19 | 0.74, 0.70 |
| V4 motes, M2 | 0.51, 0.52 | 0.53, 0.52 | 0.28, 0.23 | 0.77, 0.72 |
| V7 ripples, M4 | 0.65, 0.61 | 0.56, 0.54 | 0.26, 0.18 | 0.76, 0.69 |
| V5 flow, M4 | 0.66, 0.64 | 0.60, 0.59 | 0.23, 0.20 | 0.75, 0.73 |
| V1 lines, M4 | 0.63, 0.62 | 0.58, 0.57 | 0.18, 0.13 | 0.71, 0.68 |
| V3 blob, M5 | 0.61, 0.61 | 0.59, 0.57 | 0.20, 0.16 | 0.71, 0.68 |
| V4 motes, M4 | 0.64, 0.61 | 0.59, 0.56 | 0.25, 0.15 | 0.76, 0.69 |
| V2 wisps, M2 | 0.54, 0.53 | 0.52, 0.53 | 0.24, 0.25 | 0.73, 0.71 |
| V5 flow, M5 | 0.64, 0.63 | 0.59, 0.56 | 0.24, 0.23 | 0.73, 0.73 |
| V0 swatch, M2 | 0.55, 0.54 | 0.58, 0.55 | 0.17, 0.13 | 0.68, 0.66 |
| V0 swatch, M4 | 0.63, 0.62 | 0.60, 0.58 | 0.12, 0.11 | 0.68, 0.66 |
| V3 blob, M0r | 0.49, 0.49 | 0.49, 0.49 | 0.13, 0.11 | 0.68, 0.66 |
| V3 blob, M0s | 0.50, 0.51 | 0.50, 0.51 | 0.17, 0.13 | 0.68, 0.63 |

Over the 16 combinations the frames' order follows the surrogate's (rank correlation: words 0.91, labels 0.94, near 0.77, apart 0.79), each measure a little lower on frames (words by 0.011, labels 0.015, near 0.040, apart 0.035 in the mean): the surrogate flatters a mapping slightly and keeps the order, closely for the words and the labels and less so for near and apart.

## 7. The three smell spaces

The same on the molecules all three spaces hold, on the blob (`bench/smell/spaces_S*.json`; rows, then structure):

(4793 smells.)

| Space | Mapping | Words | Labels | Near | Apart | Steady | Colour | Shape |
|---|---|---|---|---|---|---|---|---|
| S3 | M0r | 0.50, 0.49 | 0.48, 0.48 | 0.16, 0.16 | 0.84, 0.66 | 0.70 | 0.50, 0.49 | 0.39, 0.45 |
| S3 | M2 | 0.68, 0.56 | 0.58, 0.54 | 0.42, 0.26 | 0.92, 0.73 | 0.61 | 0.77, 0.64 | 0.95, 0.73 |
| S3 | M4 | 0.85, 0.62 | 0.64, 0.58 | 0.27, 0.19 | 0.90, 0.73 | 0.66 | 0.70, 0.62 | 0.61, 0.56 |
| S1 | M0r | 0.50, 0.51 | 0.50, 0.51 | 0.10, 0.09 | 0.67, 0.66 | 0.43 | 0.51, 0.50 | 0.46, 0.50 |
| S1 | M2 | 0.62, 0.58 | 0.57, 0.55 | 0.35, 0.27 | 0.84, 0.77 | 0.36 | 0.71, 0.67 | 0.85, 0.76 |
| S1 | M4 | 0.74, 0.67 | 0.61, 0.60 | 0.23, 0.20 | 0.81, 0.77 | 0.38 | 0.67, 0.64 | 0.59, 0.56 |
| S2 | M0r | 0.47, 0.49 | 0.53, 0.51 | 0.21, 0.11 | 0.87, 0.68 | 0.68 | 0.42, 0.43 | 0.74, 0.57 |
| S2 | M2 | 0.70, 0.58 | 0.59, 0.55 | 0.44, 0.24 | 0.94, 0.74 | 0.60 | 0.80, 0.65 | 0.95, 0.74 |
| S2 | M4 | 0.84, 0.65 | 0.65, 0.59 | 0.30, 0.16 | 0.93, 0.74 | 0.62 | 0.72, 0.63 | 0.67, 0.57 |

- **Read from the structure, OpenPOM's embedding (S1) is the best space**: the words at 0.67 against 0.62 and 0.65,
  and far the steadiest (the structure's reading moves the picture 0.36 to 0.38 of the way to another smell,
  against 0.60 to 0.66). The student reads that embedding from a structure better than it reads descriptions (Stage 593: a
  cosine of 0.76), because the embedding is itself a function of the structure.
- **As the rows say them, S3 and S2 are better** (0.85 and 0.84 against 0.74): a description is the smell, and
  OpenPOM's embedding of a molecule is its guess at one.
- So the space is a choice between a compound that is known (S3, its measured description) and one that is not
  (S1), and it carries a licence: S1 is fitted to Leffingwell's and GoodScents' labels (non-commercial, a scrape),
  open since Stage 592 for the verdict. The leaderboard above is S3's.

## 8. What differs from the plan

| The plan | As built | Why |
|---|---|---|
| Every look's table "sized after timing 1,000 clips" | 2,048 points a look, two frames | Timed on the GPU: ten minutes for both encoders; the surrogates' fidelity on held-out rows is §3 |
| M2's table "asked of a language model, checked against the published norms" | Written for the stage from the three published rules, held to the published pairs by a test | A table a person can read and correct, with no model's answers in a training signal (the user: a paid model is for evaluation only) |
| E3 by DreamSim and CIEDE2000 | The scoring encoder's distance | DreamSim's weights are pickles (Stage 598); a colour-only distance says nothing of shape. The frames' own check is §6 |
| "A whole family of odours left out", "every inorganic and small molecule left out" | The grouped folds alone | The smells with a description are fragrance molecules nearly all; the small and inorganic ones are the lab panel's, shown in T-SMELL-4's gallery |
| The ablations (pleasantness given to the mapping; a learned tempo; a video encoder) | Not run | Each needs the first ranking to say whether it is worth its cost; E0 already says the encoder reads little beyond colour |
| "M5 expected to do best" | It does not (§5) | Measured |
| S1, S2, S3 compared in cross-validation | Compared on one look and three mappings (§7) | The order of the mappings is the same in all three; the full grid by three is left for the space the user chooses |

## 9. Tests

`make smell-check`: 225 cases; `tests/test_mappings.py` (23): the colour's parameters found again from a
colour; a colour past the screen is the nearest the parameters reach; the table says the published pairs and holds
only values in range; each look's parameters and the canonical channels are each other's; a smell's channels are
its words'; the read-back finds a smell's words; a planted mapping is recovered by M3 and M4 and by no null; the
components spread each parameter evenly; the measures tell a true picture from a dealt one; a look with no
harshness shows no shape; the ranking orders by the mean rank, each measure its own way, and says its spread.

## 10. Phases

| Phase | What | State |
|---|---|---|
| 1 | The render tables on the GPU; the smells and their prompts; the surrogate | done |
| 2 | The literature's table; the six mappings; planted answers | done |
| 3 | The measures, tested on themselves; one look's trial; the colour measure changed | done |
| 4 | The full grid; the order's spread; the frames' check; the three spaces | done |
| 5 | The documents; the commit gate (`SKIP_GODOT=1 make gate` on 1e1f17724: ok; `make smell-check` 225 passed) | done |
| 6 | The sign-off asked of the inbox; the land (after Stages 593 and 598, which it is built on) | signed off by the inbox, on the user's behalf (2026-12-19; inbox request 6) |
