# TDD 607: a smell's mapping trained on the whole still picture, by a larger encoder (Stage 607)

T-SMELL-3 again (`docs/roadmap/SMELL.md`; R-SMELL-3, partly): the mappings of Stage 602 trained and scored on what
a picture-and-words encoder sees of **one still picture of the look, its shape with its colour**, by an encoder
larger than Stage 602's, and the ranking made again. Everything is in `tools/smell/`, outside every gate; the game
reads nothing of it and no digest, record or session moves.

The user (2026-12-20): "Let's try to just use a simple visual word embedder which does not take animation into
account. Your animations are almost unchanged anyway, it's mostly color and shape which could be solved with more
reliable image text embedders, like CLIP or more modern alternatives"; "In general, I want the training to follow
the full rendered image with the shape, not just the colors"; and, of a mapping that had a term of its own for the
shape: "Why do separate mappings for shape and color? My design was for the visualization function to be a block
box, parameters come in, an image comes out. Then the mapping is learned directly from the embedded image word
space to the parameter space."

## 1. What changed

| Part | Where | What |
|---|---|---|
| The encoders | `tools/smell/sources.json`, `smell/encoders.py` | Three more, each file pinned by its SHA-256 and read as safetensors: OpenAI's CLIP ViT-L/14 (`clip_l14`), LAION's CLIP ViT-H/14 (`clip_h14`), SigLIP 2 SO400M at 384 pixels (`siglip2_so400m`); `make smell-e0 DEVICE=mps` asks each on the GPU |
| One still picture | `smell/tables.py` (`PHASES = (0.0,)`) | A table's row is one frame's vector, not two frames' mean: no animation in what is trained on or scored |
| The shape asked alone | `tables.shape_table`, `rank.plain`, `rank.shape_words`, `surrogate.shape_fidelity` | Every measure of "do its pictures say its words" is also taken with every picture given **one plain colour** (four colours, the mean), so only the shape can answer, and with the shape held at its middle, so only the colour can (§4) |
| The user's two steps, learned | `mappings.TwoStepsLearned` (M3n) | The second step as a network from a prompt's vector to the parameters, fitted on the render table (§2) |
| Trained on one encoder, scored by another | `rank.TRAINED_ON, SCORED_BY = "clip_h14", "siglip2"`; `make smell-rank ON= BY=` | Stage 602 trained on SigLIP 2 and scored by LAION's small CLIP |
| Two encoders' mappings compared | `rank.agreement`, `make smell-agree A= B= [RECORD=1]`, `bench/smell/agreement.json` | The same mapping trained against two encoders: how alike the parameters are, the colour's and the shape's apart (§6) |
| The records | `bench/smell/e0.json`, `leaderboard.json` (format 3), `rendered.json`, `agreement.json` | Made again |

## 2. The look is a black box

A mapping that is trained (M3, M3n, M4, M5's remainder) knows nothing of which parameter is a colour and which a
shape: parameters go in, a picture's vector comes out (the surrogate, fitted on the render table), and one network
gives every parameter at once under one loss. Only the literature's table (M2, and M5's start) names channels: it
is the baseline that is no training at all.

Two things were tried and are **not** in the code:

- **A term for the shape alone (M6).** The contrast taken a second time on pictures with their colour removed. On
  a planted encoder whose colour is ten times as loud as its shape, M6 found the planted shape worse (0.60) than M4
  itself (0.96); with the colour's part projected out it only matched M4. M4's own loss already follows the shape
  where the encoder holds any. Removed, and by the user's design it had no place: it took the look apart.
- **The second step as a network (M3n) is kept, as a candidate, but ranks below the table it replaces** (§5): a
  prompt's vector lies off the pictures' own cloud (the gap between the two kinds of vector), where a network
  fitted on pictures answers no better than the nearest pictures do.

| Id | Mapping | Fitted |
|---|---|---|
| M0r, M0s | The zeros: a random smooth map; M4 with the prompts dealt to other smells | — |
| M1 | The smell space's own components on the parameters | the components |
| M2 | The literature's table (source colour, harshness, fineness) | the words' read-back; no encoder |
| M3 | **The user's two steps:** a ridge from the smell to its prompt's vector, then the parameters of the render table's nearest pictures | the ridge |
| M3n | The same, the second step a network from a vector to the parameters (128 hidden, noise on its input) | the ridge, the network |
| M4 | **End to end:** one network, smell to parameters, a contrast both ways through the surrogate | the network |
| M5 | M2's answer plus a learned remainder under M4's loss | the remainder |

## 3. The encoders asked (E0 again)

Stage 598's check, on the GPU: the literature's eight colour pairs (lemon: yellow ...) as an AUROC against a null
of dealt labels, and the shape pairs (pungent: spiky, sweet: round ...) on each of the seven looks with a shape.

| Encoder | Colour, AUROC | Looks whose shape pairs pass, of 7 |
|---|---|---|
| SigLIP 2 base, 224 px (`siglip2`) | 0.928 | 0 |
| CLIP ViT-B/32, LAION (`clip_laion`) | 0.929 | 1 (V1) |
| CLIP ViT-L/14, OpenAI (`clip_l14`) | 0.830 | 0 |
| CLIP ViT-H/14, LAION (`clip_h14`) | 0.885 | 1 (V3) |
| SigLIP 2 SO400M, 384 px (`siglip2_so400m`) | 0.914 | 1 (V1) |

**What this says and what it does not.** Every encoder sees the shape: Stage 598 measured the shape's parameters
to take as large a share of a picture's vector as the colour's, and §4's surrogates follow a shape with no colour
to 0.7 to 0.85 of a cosine. What fails is narrower: the encoders do not agree with **the published pairs of a word
and a shape** (every one prefers round motes for "sour, acidic"). A larger encoder is no better at that, and
somewhat worse at the colour pairs. So a larger encoder was not expected to repair the shape by itself, and §5 says
what it did do.

The render tables were made for `siglip2` and `clip_h14` (2,048 points a look and E0's shape grid in four plain
colours). SO400M's were not: it did no better on the check and its tables are an hour of the GPU; the
inbox agreed. ViT-L/14's stopped partway at the GPU hold's 40 minutes and were left, the weakest on colour.

## 4. The surrogates, the shape alone

A rendered picture's vector against the surrogate's, on rows held out (cosine of the centred vectors, and how often
the true row is the nearest), on the whole table and **on pictures all of one plain colour**:

| Look | H/14, whole | H/14, shape alone | SigLIP 2, whole | SigLIP 2, shape alone |
|---|---|---|---|---|
| V1 lines | 0.86, 88 % | 0.82, 74 % | 0.86, 86 % | 0.84, 67 % |
| V2 wisps | 0.79, 76 % | 0.72, 57 % | 0.79, 70 % | 0.70, 44 % |
| V3 blob | 0.77, 69 % | 0.69, 50 % | 0.78, 65 % | 0.71, 36 % |
| V4 motes | 0.80, 79 % | 0.81, 89 % | 0.82, 74 % | 0.85, 83 % |
| V5 flow | 0.76, 87 % | 0.70, 53 % | 0.76, 80 % | 0.67, 33 % |
| V6 strokes | 0.78, 78 % | 0.73, 67 % | 0.77, 74 % | 0.69, 52 % |
| V7 ripples | 0.81, 79 % | 0.76, 66 % | 0.80, 72 % | 0.74, 48 % |

The surrogate carries the shape: a gradient through it can move a shape's parameter for the picture's sake.

## 5. The ranking made again

5,691 smells, five grouped folds, each mapping fitted on four folds' smells as the rows say them and asked of the
fifth **from the structure alone** (the `_read` measures below), trained against CLIP ViT-H/14 and scored by
SigLIP 2. Nine measures rank (Stage 602's eight and the words by the shape alone), 64 candidates, the mean rank:

| # | Look, mapping | Mean rank | Words | By shape alone | By colour alone | Near smells look near |
|---|---|---|---|---|---|---|
| 1 | V7 ripples, M4 | 11.6 | 0.679 | 0.609 | 0.634 | 0.22 |
| 2 | V7 ripples, M5 | 14.3 | 0.651 | 0.585 | 0.618 | 0.25 |
| 3 | V4 motes, M4 | 14.4 | 0.678 | 0.623 | 0.603 | 0.19 |
| 4 | V2 wisps, M2 | 15.7 | 0.560 | 0.557 | 0.540 | 0.25 |
| 5 | V3 blob, M2 | 16.8 | 0.556 | 0.541 | 0.544 | 0.27 |
| 6 | V3 blob, M4 | 17.2 | 0.644 | 0.550 | 0.623 | 0.24 |
| 7 | V1 lines, M4 | 17.7 | 0.632 | 0.530 | 0.630 | 0.23 |
| 10 | V6 strokes, M4 | 19.1 | 0.659 | 0.604 | 0.617 | 0.19 |
| 11 | V5 flow, M4 | 19.2 | 0.694 | 0.546 | 0.679 | 0.23 |
| 22 | V4 motes, M3 (the best two steps) | 27.0 | 0.670 | 0.619 | 0.597 | 0.15 |
| 29 | V3 blob, M3n (the best learned second step) | 32.8 | 0.609 | 0.548 | 0.597 | 0.14 |
| 50, 59 | V7 ripples, the zeros (M0r, M0s) | 41.8, 47.0 | 0.50 | 0.49 to 0.52 | 0.50 | 0.14 to 0.16 |

("Words": the chance that a held-out smell's picture lies nearer its own prompt than another smell's, by the
scoring encoder; 0.5 is no meaning.)

What it says:

- **The shape now carries meaning the scoring encoder reads, on three looks.** With every picture one plain
  colour, V4 motes (0.62), V7 ripples (0.61) and V6 strokes (0.60) still say their smell's words well above the
  zeros (0.49 to 0.55); V3's blob, V1's lines, V5's flow and V2's wisps hardly do (0.50 to 0.55). An encoder that
  took no part in the training reads it, so it is not one encoder's quirk.
- **The trained mappings lead the literature's table where the words are asked** (0.63 to 0.69 against 0.55 to
  0.56) and the table leads on "near smells look near" and on the published pairs, which it was written from. The
  literature's shape alone is **below chance** on V4 and V6 (0.44): what people say of round and sharp is not what
  an encoder reads there.
- **End to end leads the two steps overall**, not on the words (V4 M3 0.670 against V4 M4 0.678; V7 M3 0.671
  against 0.679): the two steps' pictures say the words as well but near smells do not look near (0.15 against
  0.19 to 0.22) and fewer smells are told apart.
- **Stage 602's leader moved.** It was V3 blob M4 (13.3), then the literature on V7, V3, V1; it is V7 ripples M4,
  with V4 motes M4 third. The two rankings' order over the 56 candidates both have: Spearman 0.91, Kendall 0.74.

On pictures truly rendered (`bench/smell/rendered.json`; the surrogate's score, then the frames'):

| Look, mapping | Words | By shape alone | By colour alone |
|---|---|---|---|
| V7 M4 | 0.678, 0.652 | 0.613, 0.574 | 0.629, 0.622 |
| V4 M4 | 0.678, 0.659 | 0.623, 0.612 | 0.602, 0.608 |
| V6 M4 | 0.654, 0.619 | 0.603, 0.546 | 0.613, 0.597 |
| V3 M4 | 0.638, 0.623 | 0.550, 0.522 | 0.617, 0.620 |
| V7 M3 | 0.674, 0.671 | 0.612, 0.583 | 0.645, 0.643 |
| V3 M2 | 0.553, 0.532 | 0.541, 0.528 | 0.544, 0.537 |
| V7 M0s | 0.497, 0.506 | 0.506, 0.498 | 0.498, 0.505 |

The frames keep the order. A trained mapping loses two to four hundredths going from the surrogate to the frames
(V6's shape six), the two steps least (their parameters are the table's own pictures'); V4's shape holds best,
as §4's fidelity said it would.

## 6. Two encoders' mappings compared

The same mapping fitted on every fold twice, once against CLIP ViT-H/14 and once against SigLIP 2, and the
parameters the two give the held-out smells compared (`make smell-agree`, `bench/smell/agreement.json`): the
correlation over smells, the colour's parameters and the shape's apart. M0s (the prompts dealt to other smells) is
the floor: its two networks start from the same numbers, so they agree somewhat with no meaning in either.

| Look | Colour: M4 | Colour: M3 | Colour: floor | Shape: M4 | Shape: M3 | Shape: floor |
|---|---|---|---|---|---|---|
| V0 swatch | 0.78 | 0.74 | 0.35 | — | — | — |
| V1 lines | 0.81 | 0.69 | 0.62 | 0.36 | 0.08 | 0.14 |
| V2 wisps | 0.74 | 0.72 | 0.49 | 0.09 | 0.12 | 0.21 |
| V3 blob | 0.81 | 0.70 | 0.50 | 0.14 | 0.34 | 0.43 |
| V4 motes | 0.72 | 0.65 | 0.45 | 0.41 | 0.42 | 0.16 |
| V5 flow | 0.78 | 0.63 | 0.52 | 0.28 | 0.34 | 0.19 |
| V6 strokes | 0.52 | 0.64 | 0.37 | 0.72 | 0.30 | 0.27 |
| V7 ripples | 0.70 | 0.74 | 0.46 | 0.66 | 0.66 | 0.60 |

- **The colour a smell gets does not depend much on the encoder** (0.7 to 0.8 on every look but V6, the floor 0.35
  to 0.6).
- **The shape a smell gets is the encoder's own on most looks.** Two encoders give a smell the same shape on V6
  strokes (0.72 against a floor of 0.27) and partly on V4 motes and V1 lines (0.41 and 0.36 against 0.15); on V7
  ripples the agreement (0.66) is hardly above the floor (0.60), and on the blob and the wisps there is none. So
  §5's "by the shape alone" scores say the scoring encoder reads the training encoder's shapes somewhat (they are
  not one encoder's quirk), yet which shape goes with which smell is far less settled than which colour: a second
  reason, beside E0's, to hold the shape's meaning as weak evidence until people judge it (Stage 611's gallery).

## 7. What follows

- The gallery (Stage 611) shows the new leaders: V7, V4 and V6 by M4 and M3, a literature baseline and the zeros.
- The shape's meaning is real but small (0.60 to 0.62 where the colour gives 0.60 to 0.68 and both 0.66 to 0.68),
  and four of seven looks' shapes carry none. Stage 619 asks what a picture would be if nothing held it but the
  encoder (a picture optimised by gradient for a smell's words), to build a look from what those have in common.

## 8. Verification

- `make smell-check`: 243 passed. New: a planted encoder whose colour is ten times as loud as its shape, on which
  M4 and M3n find the planted shape; `plain` leaves a look's shape parameters and sets its colour; the words by the
  shape and by the colour apart on a planted mapping; `alike` (1 for the same parameters, near 0 for dealt ones).
- `SKIP_GODOT=1 make gate`: the game untouched.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | Three encoders pinned and asked (E0 on the GPU) | done |
| 2 | Tables of one still picture; the shape's grid; the surrogate's shape fidelity | done |
| 3 | The shape-alone and colour-alone measures; M3n; M6 tried and removed | done |
| 4 | The ranking, the rendered check, the agreement, the records | done |
| 5 | Documents, gate, sign-off | done |
