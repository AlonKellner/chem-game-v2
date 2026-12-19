# TDD 598: the smell's looks, and what an encoder sees of them (Stage 598)

T-SMELL-2 of `docs/roadmap/SMELL.md` (R-SMELL-3, R-SMELL-4, both partly): the candidate looks a smell could be shown
by, the marks for its pleasantness, a page that shows them all, and the first question the plan asks of the user's
training idea: does a picture-and-text encoder carry any signal for a smell's words (E0, the go or no-go)?
Everything is in `tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session
moves.

The user (2026-12-19): "the visualization parameters should be minimal ... ideally as low as 5 dimensions (3 for
color, 2 for other elements)"; intensity is "to dictate the opacity of the visualization", with "an extra
visualization element for the pleasentness, perhaps a smiley icon which could be on a continuous scale of
happy/joyed to neutral to sad/disgusted, or a nose which is wrinkled"; and "the rest of the visualization to help
them to identify the smell characteristics and descriptors visually". The training idea asked of here: prompts such
as "An abstract representation of a smell. <descriptors>." against a CLIP-like encoder of the rendered look.

## 1. What was built

| Part | Where | What |
|---|---|---|
| The contract | `tools/smell/viz/common.glsl`, `frame.glsl`, `tests/test_looks.py` | One function a look: `vec4 smell_look(vec2 p, float phase, float presence, float params[8])`, over the plane, so the cursor's glyph (a disc of it) and the overlay (a field of it, the parameters varying across the screen) are the same code (§2) |
| Eight looks | `viz/v0_swatch.glsl` to `v7_ripples.glsl`, `viz/looks.json` | A flat swatch (the floor), lines, wisps, a blob, motes, a flow of two colours, strokes, ripples: 3 parameters, 5, or 8 (§3) |
| The marks | `viz/marks.glsl` | Pleasantness as a face (H1), a nose (H2) or a face whose nose wrinkles (H3), each a continuous function of one number; a ring gauge for intensity (D1) beside opacity alone (D0) |
| The renderer | `smell/render.py` (moderngl) | Frames offline from the same GLSL: a look alone, a glyph over a ground, a field; a look's cost over a screen |
| The page | `smell/page.py`, `make smell-page` | Every look side by side in WebGL 2 from the same source, with sliders for intensity, pleasantness and the canonical channels: what the user looks at |
| The encoders | `smell/encoders.py`, `sources.json` | SigLIP 2 (base, patch 16, 224) and LAION's CLIP (ViT-B/32), read from the cache as safetensors, offline, on the CPU |
| E0 | `smell/e0.py`, `known_answers.json`, `make smell-e0`, `bench/smell/e0.json` | The published smell-to-colour and smell-to-shape pairs asked of each encoder (§4) |
| The axes | `smell/axes.py`, `make smell-axes`, `bench/smell/axes.json`, `axes_clip_laion.json` | Each look's parameters as the encoder and the eye's stand-in see them (§5) |
| The cost | `make smell-cost`, `bench/smell/cost.json` | Milliseconds a frame over 1920x1080 as a field, on this machine's GPU (§5) |

## 2. The contract a look keeps

So that one function serves the cursor's glyph and the overlay alike, and a mapping's output can vary across the
screen without tearing:

- GLSL ES 3.00 (WebGL 2), no texture, every loop bounded; `glslangValidator` passes each look as written
  (`test_looks.py`).
- **The animation takes a phase**, integrated by the caller, never `speed * t`: a tempo that changes does not jump.
- **A parameter that sets a spatial frequency blends octaves** (`octave_weights`) and never scales the coordinate:
  where it varies across a field nothing shears.
- **`presence` is the opacity and nothing else** (the user's intensity channel): the look's colour and shape at
  presence 0.2 are those at 1.
- **The first three parameters are the colour**, OKLab; the rest are named for the canonical channel each is
  (`harshness`, `fineness`, a second colour), with its sense, in `looks.json`. A mapping made from the literature
  ("pungent is harsh") therefore applies to every look alike.
- A look reads its own `P` parameters and no more.

**The colour spans the screen's own gamut (changed in this stage by what §5 measured).** At first the chroma
parameters were OKLab's a and b, each from -0.25 to 0.25, and a colour the screen cannot show was drawn in to the
gamut. Measured, a quarter of each axis then changed nothing: the first two of eight steps towards green and the
last two towards yellow moved the picture by a twentieth of the others (0.003 against 0.06). A mapping trained there
has no gradient. Now the two parameters say a direction and a share of the chroma the screen shows at that lightness
and hue (nine halvings in the shader), so the square's edge is the gamut's edge everywhere and grey is its middle.
What it costs: the two halves of an axis are not alike (pale, the screen shows more yellow than blue), so a step is
larger on the side the gamut reaches further. `test_no_stretch_of_a_colour_axis_is_flat`,
`test_grey_is_the_middle_and_the_square_s_edge_is_the_screen_s_own`.

## 3. The candidates

| Id | Look | Parameters beyond the colour | P |
|---|---|---|---|
| V0 | A flat swatch: what colour alone buys, the floor | none | 3 |
| V1 | Three rising wavy lines, the comic strip's smell | amplitude (fineness, reversed), sine to zigzag (harshness) | 5 |
| V2 | Wisps: a plume of warped noise | turbulence (harshness), grain (fineness) | 5 |
| V3 | A blob, round to spiky | spikiness (harshness), lobes (fineness) | 5 |
| V4 | Drifting motes | round to shard (harshness), small size (fineness) | 5 |
| V5 | A flow of two colours | a second colour, narrow bands (fineness), hard edges (harshness) | 8 |
| V6 | Brush strokes along a field of directions | curved to zigzag (harshness), stroke length (fineness, reversed) | 5 |
| V7 | Ripples: rings spreading from a source | close rings (fineness), irregularity (harshness) | 5 |

The marks: H1 a face (the mouth's curve and the eyes' openness follow `h` from 1, delighted, through 0 to -1,
disgusted), H2 a nose (at rest, flaring, then wrinkled and turned away), H3 the face with a nose that wrinkles, H0
none. Each is drawn from `h` alone (`test_a_mark_follows_pleasantness_and_nothing_else`). Which the game takes is the user's
choice at the verdict (T-SMELL-4).

## 4. E0: does an encoder carry any signal?

**The question and its rule, decided before it was run** (`smell/e0.py`'s head). `known_answers.json` holds what
people are published to match to a smell's words (SMELL.md §2.1): eight pairs of words and a colour's region, five of
words and round or spiky, each with where it is published. A pair is scored as the chance that a picture inside the
expected region outscores one outside it (an AUROC: 0.5 is nothing). The words go in three templates, the user's
own first ("An abstract representation of a smell. {}."), their embeddings averaged; both sides are centred (the
pictures on the grid's mean, the words on "a smell" in the same templates), which removes the gap between the two
modalities and the pull every picture shares.

- **Colour** passes where the pairs' mean is at least 0.65 and no more than 1 in 100 dealings of the pairs' words to
  other pairs' regions does as well. The pictures: the swatch over a grid of 486 colours.
- **Shape** passes on a look where the mean is at least 0.65 and every pair is on its published side of 0.5. The
  pictures: each look's harshness by its fineness at four plain colours, two frames each.
- Colour is the go or no-go for training a mapping against the encoder.

**What was found** (`bench/smell/e0.json`, both encoders):

| Words | Expected | SigLIP 2 | CLIP (LAION) |
|---|---|---|---|
| lemon, citrus | yellow | 0.99 | 1.00 |
| mint, spearmint | green to turquoise | 0.98 | 0.99 |
| fresh, green, grassy | green to turquoise | 0.92 | 0.92 |
| strawberry, berry | pink to red | 0.98 | 0.97 |
| caramel | brown | 0.96 | 0.97 |
| musty, earthy | brown | 0.98 | 0.98 |
| roasted, burnt | dark | 0.85 | 0.80 |
| putrid, rotten | dark | 0.76 | 0.80 |
| **Mean** | | **0.93** | **0.93** |
| The words dealt to other regions | | 0.47 | 0.44 |
| p | | 0.0008 | 0.0008 |

**Colour: a go, on both.** A smell's source colour is carried nearly whole; darkness for the foul and the burnt is
the weakest.

| Look | SigLIP 2: mean (pungent, sour, spicy, juicy, sweet) | | CLIP: mean (the same five) | |
|---|---|---|---|---|
| V1 lines | 0.78 (0.96, 0.80, 0.73, 0.47, 0.92) | fails | 0.80 (1.00, 0.99, 0.52, 0.96, 0.54) | passes |
| V2 wisps | 0.61 (0.51, 0.76, 0.61, 0.54, 0.61) | fails | 0.48 | fails |
| V3 blob | 0.56 (0.56, 0.13, 0.64, 0.80, 0.66) | fails | 0.61 | fails |
| V4 motes | 0.68 (0.91, 0.23, 0.78, 0.77, 0.70) | fails | 0.55 | fails |
| V5 flow | 0.49 | fails | 0.43 | fails |
| V6 strokes | 0.56 | fails | 0.64 | fails |
| V7 ripples | 0.59 | fails | 0.36 | fails |

**Shape: no go.** One look passes on one encoder. "Pungent, sharp" finds the zigzag and the shard (the word "sharp"
is nearly the picture's own name), but "sour, acidic" prefers the round blob and the round motes, against what
people do, and the two encoders disagree with each other look by look. So an encoder is not asked what is harsh:
**harshness comes from the literature's table** (M2, and M5's prior), and a mapping trained end to end against an
encoder (M3, M4) is expected to place colour well and shape by chance. T-SMELL-3 measures that and does not assume it.
This is what SMELL.md §2.2 expected of the published work, with one difference: the kiki and bouba effect reported
for CLIP did not carry over to smell words on these looks.

## 5. Each look's parameters, measured

`make smell-axes`, 256 random parameter points a look and each axis walked in eight steps from four base points, two
frames a picture; `make smell-cost` for the last column.

- **Apart**: the mean cosine distance of two random points' pictures: how much of the encoder's space a look reaches.
- **Share**: the part of the embedding's variance one parameter explains by itself (between six bins, less what six
  bins of noise would show).
- **Most alike**: the two parameters whose directions in the embedding are nearest (1: the encoder cannot tell which
  moved).
- **The eye's length** of an axis: the summed colour difference (OKLab, the frames blurred four by four) over its
  eight steps; the **largest step over the smallest** says how even the axis is.

| Look | Apart (SigLIP 2, CLIP) | Each parameter's share of the embedding (SigLIP 2; CLIP) | Most alike | ms a frame |
|---|---|---|---|---|
| V0 swatch | 0.065, 0.127 | lightness 0.14; 0.15, green to red 0.22; 0.16, blue to yellow 0.23; 0.20 | blue to yellow and lightness: 0.26 | 0.8 |
| V1 lines | 0.073, 0.117 | lightness 0.08; 0.10, green to red 0.13; 0.12, blue to yellow 0.11; 0.10, amplitude 0.10; 0.17, sine to zigzag 0.17; 0.09 | amplitude and lightness: 0.18 | 0.9 |
| V2 wisps | 0.086, 0.146 | lightness 0.09; 0.12, green to red 0.12; 0.11, blue to yellow 0.10; 0.08, turbulence 0.08; 0.06, grain 0.14; 0.09 | grain and turbulence: 0.53 | 2.3 |
| V3 blob | 0.095, 0.155 | lightness 0.06; 0.05, green to red 0.10; 0.08, blue to yellow 0.09; 0.08, spikiness 0.12; 0.15, lobes 0.18; 0.17 | lobes and spikiness: 0.50 | 0.7 |
| V4 motes | 0.093, 0.168 | lightness 0.06; 0.07, green to red 0.09; 0.07, blue to yellow 0.08; 0.05, round to shard 0.24; 0.18, small size 0.09; 0.10 | blue to yellow and lightness: 0.13 | 2.1 |
| V5 flow | 0.108, 0.199 | lightness 0.03; 0.02, green to red 0.05; 0.05, blue to yellow 0.04; 0.04, lightness B 0.04; 0.03, green to red B 0.06; 0.05, blue to yellow B 0.04; 0.04, narrow bands 0.11; 0.14, hard edges 0.09; 0.09 | blue to yellow B and blue to yellow: 0.93 | 1.9 |
| V6 strokes | 0.082, 0.151 | lightness 0.09; 0.12, green to red 0.11; 0.10, blue to yellow 0.10; 0.08, curved to zigzag 0.15; 0.11, stroke length 0.08; 0.07 | stroke length and curved to zigzag: 0.24 | 7.2 |
| V7 ripples | 0.085, 0.143 | lightness 0.08; 0.10, green to red 0.10; 0.08, blue to yellow 0.09; 0.07, close rings 0.16; 0.17, irregularity 0.15; 0.13 | irregularity and close rings: 0.17 | 7.4 |

| Look | The eye's largest step over its smallest: the colour's axes | the others | The encoders' (SigLIP 2, CLIP), the worst axis |
|---|---|---|---|
| V0 | 1.0, 1.6, 1.3 | none | lightness: 13, 32 |
| V1 | 1.2, 3.3, 1.6 | amplitude 1.2, sine to zigzag 1.0 | sine to zigzag: 15, 15 |
| V2 | 1.1, 3.0, 1.5 | turbulence 1.1, grain 2.1 | lightness: 7, 15 |
| V3 | 1.1, 2.4, 1.6 | spikiness 1.5, lobes 1.1 | lobes: 14, 20 |
| V4 | 1.2, 3.9, 1.8 | round to shard 3.2, small size 1.1 | round to shard: 13, 10 |
| V5 | 1.2, 2.6, 2.0, 1.0, 1.9, 1.7 | narrow bands 2.8, hard edges 1.3 | hard edges: 23, 46 |
| V6 | 1.1, 2.9, 1.5 | curved to zigzag 1.2, stroke length 2.2 | lightness: 12, 15 |
| V7 | 1.2, 3.6, 1.8 | close rings 1.1, irregularity 1.0 | blue to yellow: 10, 16 |

(Each parameter's every step is in the records. Before the colour was re-made over the gamut, the colour axes'
largest step was 20 to 140 times their smallest to the eye, and thousands of times to an encoder: steps that changed
nothing.)

What it says:

- **Most looks reach further than the swatch**, the flow by a half and more, the blob and the motes by a third to
  a half; the lines hardly (and on CLIP a little less than the swatch: thin lines leave most of the picture to the
  ground). Shape adds to what colour tells the encoder, though §4 says not in the direction people's matches run.
- **A shape parameter is seen about as well as a colour axis** on every look of five (0.06 to 0.24 of the
  embedding's variance against 0.05 to 0.13): none is wasted on the encoder.
- **The axes are even to the eye's stand-in within a few times** (at most 3.9, green to red, where the gamut reaches
  further on one side). To an encoder a step is 4 to 46 times another along the same axis: its distances are not
  the eye's, one more reason E3 scores nearness on rendered frames by a measure that is not the encoder trained
  against.
- **V5's second colour buys little**: its two colours' directions are nearly one to the encoder, which cannot say
  which of the two is which. Eight parameters for the reach of five.
- **The strokes and the ripples are dear**: over 7 ms a frame at 1920x1080 as written, against 0.7 to 2.3 for the
  others. An overlay at 120 frames a second has 8.3 ms for everything; they would be drawn at half size or made
  cheaper before the game takes one (T-SMELL-8).
- **The eye's stand-in is colour difference alone**, which a thin line's change of shape hardly moves; it measures
  evenness along an axis, not how visible a shape is. A learned perceptual distance is T-SMELL-3's (E3).

## 6. What differs from the plan

| The plan | As built | Why |
|---|---|---|
| "Each axis re-scaled so equal steps look equal" | The colour's two chroma axes re-made over the gamut (§2); the others left as written, their steps measured | The chroma axes were the ones with flat stretches. The others' largest step is within a few times their smallest; a monotone re-scaling of one axis does not change what a mapping can reach, and E3 scores distances on rendered frames |
| The eye by DreamSim | Colour difference in OKLab, blurred | DreamSim's weights are published as pickles, which this pipeline does not read (safetensors only). Deferred to T-SMELL-3 with its own source's check |
| One video model as the motion ablation | Not in this stage | E0's frames are two phases, averaged; the motion ablation is T-SMELL-3's, where a mapping could use it |
| Offline frames held to the page's, pixel for pixel | The page embeds the same source text (`test_the_page_holds_every_look`), each look validated as WebGL's GLSL; the page was looked at in a browser by hand | A browser is not in the pipeline's environment |
| Shape's null by dealing | Every pair on its published side of 0.5 (1 chance in 32), and a mean of 0.65 | Five pairs of two regions cannot be dealt apart many ways |

## 7. Tests

`make smell-check`: 202 cases, of which `test_looks.py` (the declarations against the sources; each look
valid GLSL ES 3.00; the swatch is the reference's colour; presence is opacity alone; a look reads only its own
parameters; the phase is smooth; a field meets each side; a mark follows pleasantness alone; no stretch of a colour
axis is flat; the page holds every look) and `test_e0.py` (every pair names a region and a source; each region is
some of the grid and not most; the colour a region reads is the colour shown; the rule passes a planted match, fails
noise and fails the right words on the wrong regions; a planted encoder that sees one parameter is found by the
axes' measure; the record holds the rule it was judged by).

## 8. Phases

| Phase | What | State |
|---|---|---|
| 1 | The contract, the eight looks, the marks; the offline renderer; the page | done |
| 2 | The encoders in the ledger and read offline; E0's pairs, rule and tests | done |
| 3 | E0 run on both encoders: a go for colour, not for shape | done |
| 4 | The axes measured; the colour re-made over the gamut; all run again | done |
| 5 | The documents; the commit gate (CI's, on 02757107b: ok; `make smell-check` 202 passed; the machine was full for the local one) | done |
| 6 | The sign-off asked of the inbox (Stage 599), with the page to look at; the land (after Stage 593's, which it is built on) | signed off by the inbox, on the user's behalf (2026-12-19; inbox request 5) |
