# TDD 659: a look from several starts, a description from every source, an edge that learns its softness (Stage 659)

T-SMELL-5c2 (`docs/roadmap/SMELL.md` §8, §9 decisions 21 to 26; R-SMELL-9, R-SMELL-1). Everything is in
`tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or session moves.

Three things the user decided on 2026-12-21 come before the game's stages, because each changes the rows the game
will read:

- **Every permitted source together** (decision 22): a compound's description from PubChem's statements, the
  fragrance labels (allowed since decision 21), Keller's descriptors and Dravnieks' profiles, weighted by trust,
  the agreement recorded a row.
- **Several starts and their L1 centroid** (decision 23): each look found from several random starts, so that a
  start gone astray is ignored. "Propose the plan by make ask KIND=question before you build, with the start count
  and the cost."
- **The edge's width as a number the finding learns** (asked with request 101's sign-off; then the user's own
  design in the session: two softnesses, one set before the morph and one laid on after it, decision 25), and
  **a pull to nothing on the form's numbers** (decision 26).

The stage has two halves. **The pilots** (sections 2 to 8, done) measure what each of these does on the lab's 43
looks, so the plan can say a start count and a cost. **The build** (section 9) follows the plan's answer (inbox
question 107).

## 1. What changed

| Part | Where | What |
|---|---|---|
| The edge's two softnesses | `procedural.SOFT_MOST`, `soft_of`, `edge(soft=, after=, plain=)`, `bands` (columns 9 and 10); `viz/bands.glsl` `u_soft`, `u_after`; `shader.DEFAULTS` | Two widths added to the pixel's: one in the field's own units (before the morph), one in an unbent band's (after it) |
| A look that learns them | `learned.Bands(side=, fixed=, edge=)`, `Found`, `look`, `numbers_of` | `edge="two"`: a row is sixteen numbers; `"sharp"`: found with the pixel's edge; none: the research's soft edge as before |
| The finder's handles | `learned.found_together(first=, rate=, pin=, l1=)`, `NOTHING`; `run.py found --edge --side --start --rate --pin --l1`; `make smell-found EDGE= SIDE= START= RATE= PIN= L1=` | A finding begun from a kept table's rows (a polish), numbers held for every row (an ablation), the picture's size, a price on the form's numbers by their distance from nothing |
| The knobs' panel | `review.KNOBS_SAID`, `knobs_data`, `knobs_write`; `viz/knobs.html`; `make smell-knobs TABLES= CHECK=1` | One local page: every number of a row a slider, any of them taken out, kept tables' rows to begin from, drawn live by the shader |
| Tests | `tests/test_edge.py` (five) | Below, section 10 |

## 2. The edge's two softnesses

Stage 658's edge is a pixel wide: with `f` the field less its level and `slope` its fall a pixel,
`m = smoothstep(0.5 + f / (1.5 slope))`. Now

    wide = 1.5 slope + before + after × slope / plain

- **before** (set before the morph) is in the field's own units. Where the morph stretches the bands the field
  falls slowly and the edge is wide; where it squeezes them the edge is narrow. So the width varies within one
  picture: by 2.5 to 5.4 times on the lab's looks.
- **after** (laid on after it) is in pixels of an unbent band: `plain = 2π × 0.5 × 2^(4 scale) / unit` is such a
  band's fall a pixel, so `after × slope / plain` is the same number of pixels everywhere. Measured at 448 pixels
  on the edge's own pixels: 1.00 to 1.03 times the same width over a picture on smooth looks; a first-order
  estimate, so 1.74 on pointed teeth and wherever the edge is wider than what it edges.
- Both are of the field, so they grow with the zoom as the bands do, and the edge is never under the pixel.
- **A knob's number to a width**: `soft_of(k) = SOFT_MOST × k^1.5`, `SOFT_MOST` 2.0. A knob near 0.4 is about the
  research's soft pictures (`sigmoid(10 f)`). A finding starts both at 0.03.
- **Added, not combined**: each does something whatever the other is (the user: "one is not gated behind the
  other ... so we always have a training signal"). The first form (a softness and its balance) gave the balance
  no signal at no softness; a sum in quadrature gave neither a signal at nothing. Both were dropped.

Checked: both at nothing is Stage 658's picture to the bit; before 0.5 moves a picture by 0.043 of its range,
after 0.5 by 0.125, both by 0.158; each has a slope at every setting of the other.

**Found by the tests**: `k^1.5` written as `k × √k` has no slope at exactly nothing (a NaN through the root):
`(k + 1e-12)^0.5`. And the offline shader kept a softness from one picture to the next (a uniform not named in a
frame was left as it was): both are now among `shader.DEFAULTS`.

**The shader against the Python** (128 pixels, twelve calm looks, each softness and both): a mean of 2.8 (before),
6.2 (after), 4.9 (both) of 255 at worst; 0.3%, 2.0%, 0.8% of pixels over 48. On busy looks (many teeth, much
curl and breakup) the two differ more, **with no softness too** (17 of 255 on the worst of six): what is too thin
to draw is faded by the slope, which the shader takes by its own derivatives and the Python by differences. Not
this stage's to change; **to be tightened before the game draws by it** (T-SMELL-7, 8).

## 3. How far two starts agree

Five findings of the lab's 43 from five random starts (today's finder, `TELL=8`, the direction held):

| | Colours | Knobs |
|---|---|---|
| Two starts' rows, correlation | 0.47 | 0.26 |

By knob: scale 0.51, rough 0.51, teeth 0.43, curl 0.41, breakup 0.14, wiggle 0.12, point 0.01, cover −0.05.

- A row is nearer its own row of another start than another smell's row in 0.80 of comparisons.
- One start is astray (over a spread from the others' middle) in 23% of numbers; all five are within half a
  spread in 15%.
- The finder already puts the lighter colour in front, so two starts need no aligning of exchanged colours; the
  direction is held, so no circular number is left.
- **What the middle of N starts holds of what the starts share** (colours, knobs): 1 start 0.69, 0.51; 3 starts
  0.80, 0.63; 5 starts 0.86, 0.73; 9 starts 0.92, 0.82.

## 4. The middle of several starts, scored

The quick scores (SigLIP 2, which took no part in the finding; each look drawn with a pixel's edge): D1 a look
recognised among the 43 (three sightings' mean), S1 a picture's own words against another's, D2 pairs of
different smells the same to the eye.

| Table | D1 | S1 | D2 pairs | D1 after a polish |
|---|---|---|---|---|
| One start (five of them) | 0.85 to 0.90 | 0.76 to 0.86 | 0 to 1 | 0.92 (one) |
| The median of 3 | 0.86 | 0.77 | | 0.88 |
| The median of 5 | 0.79 | 0.83 | | 0.81 |
| The mean of 5 | 0.77 | 0.82 | 1 | |
| **Each row from its most central start** (of 5) | **0.90** | 0.82 | | **0.95** |

- **The plain median loses recognition** and a polish does not bring it back: a number-by-number middle of
  several good looks is a look none of them found, and five rows drawn to their middles are more alike.
- **The row-wise medoid** is the same idea (the point of least summed L1 distance to the starts) held to the
  findings themselves: of a row's five findings, the one nearest the other four. An astray start is still
  ignored; the row is still a look a finding made.
- **A polish** (60 steps at rate 0.02 from the combined table, every row together) adds 0.03 to 0.05 whatever it
  begins from. Each polished figure is one run.

## 5. The picture's size and the edge, apart

Asked by the user ("separate the resolution from the edge"). Two starts each:

| Found | D1 | S1 |
|---|---|---|
| Soft edge at 112 pixels (today's) | 0.85 to 0.90 | 0.76 to 0.86 |
| Soft edge at 224 | 0.88, 0.88 | 0.84, 0.82 |
| A pixel's edge at 112 | 0.88, 0.88 | 0.85, 0.78 |
| A pixel's edge at 224 | 0.87, 0.83 | 0.77, 0.81 |
| Two softnesses learned at 112 | 0.86, 0.88 | 0.83, 0.86 |

Neither the size nor the edge moves the scores beyond what two starts differ by. What changes is the style: a
table that learns its softness has fewer teeth (median 2.8 against 5.1) and larger forms. (An earlier reading of
mine, that the larger forms came of the size, was wrong; the separation showed it.)

## 6. Each number taken out (the first pass)

A number set to the tables' middle for every row after the finding, five tables' mean; what D1 and S1 lose:

| Taken out | D1 loses | S1 loses |
|---|---|---|
| wiggle | 0.002 | 0.000 |
| breakup | 0.004 | 0.000 |
| point | −0.010 | 0.012 |
| scale | 0.020 | |
| teeth | 0.020 | 0.039 |
| rough | 0.018 | 0.033 |
| cover | 0.026 | |
| curl | 0.038 | 0.026 |
| both lightnesses | −0.043 | 0.016 |
| wiggle, point, breakup, cover together | 0.084 | |
| the two colours' hues | 0.115 | 0.048 |
| every colour | 0.210 | 0.157 (16.8 pairs the same to the eye) |
| every knob | 0.528 | 0.038 |

Singly, wiggle, breakup and point cost nothing measurable; together with cover they cost 0.08. The knobs carry
the recognition, the colours the words. **The user's decision** (25): "I really like the expressivity of all
parameters, including edge parameters, so I say we keep all of them by default." So the second pass (each number
held from the finding's start, `PIN=`) was stopped; the handle stays.

## 7. A price on the form's numbers (L1)

The user: "perhaps we should add L1 normalization on the parameter space, such that parameters are encouraged to
be zeroed out if they have no important role to play"; "Don't apply the normalization on colors, only on shape
knobs". `NOTHING`: curl, wiggle, breakup, rough and the two softnesses at 0; the price `l1 ×` the mean distance
from it, on the scale of the critics' own terms. Two starts each (`EDGE=two` at 224):

| Weight | D1 (start 0, start 1) | Two starts agree in the knobs |
|---|---|---|
| 0 | 0.87, 0.86 | 0.08 |
| 0.01 | 0.76, 0.90 | 0.11 |
| 0.03 | 0.84, 0.88 | 0.09 |
| 0.1 | 0.84, 0.91 | 0.10 |
| 0.3 | 0.81, 0.94 | 0.10 |
| 1 (one start) | 0.76 | |
| 3 (one start) | 0.79 | |

- Up to 0.3 nothing comes to rest at nothing (the four knobs' medians stay near 0.4 to 0.65; only the softnesses
  shrink), two starts agree no more than without it, and D1 moves within what two starts differ by.
- At 1 and 3 the softness goes first (near nothing in 91% to 100% of rows), then breakup and rough fall: the
  price removes what the user approved before it removes anything idle.
- **So it is left out** (the plan's proposal): the handle `L1=` stays, default 0.

## 8. What the sources cover

Of PubChem's 2,235 compounds with an odour statement, 682 are odourless and 1,553 smell. Words of experience
from: PubChem 860; the fragrance labels 498; Keller 193; Dravnieks 67. A compound has 0 sources (526), 1 (697),
2 (182), 3 (118) or 4 (30). 167 compounds gain words they had none of. 4,485 molecules are in the fragrance
labels alone (no lab or industrial chemical among PubChem's): not added by this stage's proposal.

**How well each foretells the others.** Each source's description of a compound as a weighted bag over the
table's words of experience (PubChem: the share of its statements saying a word; a fragrance label: 1; Keller and
Dravnieks: a rating over the compound's highest, those from half of it up; Keller's scales read as their families,
FRUIT as fruity). On the 317 compounds more than one source describes with such words, each source left out in
turn: is its bag nearer the others' bag of the same compound than of another compound (AUROC; chance 0.5)?

| Source | Foretells the others | 5% to 95% | Compounds |
|---|---|---|---|
| Dravnieks' profiles | 0.78 | 0.74 to 0.82 | 65 |
| PubChem's statements | 0.74 | 0.72 to 0.77 | 260 |
| The fragrance labels | 0.74 | 0.72 to 0.76 | 313 |
| Keller's descriptors | 0.59 | 0.57 to 0.61 | 173 |

Two by two: PubChem and the labels 0.76 (257 compounds), PubChem and Dravnieks 0.72, the labels and Dravnieks
0.76, Keller and Dravnieks 0.70, Keller and the labels 0.58, Keller and PubChem 0.54. Keller's fifty-five raters
were not trained and rated twenty scales; read by what is said of a compound more than of compounds in general
(a z-score) it is no better (0.53). **So three sources are trusted alike and Keller's about a third as much** (by
how far each is over chance: 1.15, 1, 1, 0.37). A word's weight in a row is then the sources' weighted say, and
the row's agreement number its sources' mean cosine with each other.

**One prompt of every source's words, or a weighting?** (The user, 2026-12-21: "Perhaps the right thing to do is
to have a single prompt with all descriptions from each of the sources at the same time.") On the compounds three
or more sources describe, one source held out and the others' description made each way, by the text side of the
encoder the looks are scored by: is it nearer the held-out source's prompt of the same compound than of another
(AUROC, over the four held-out sources), and how alike are two different compounds' descriptions (cosine)?

| The others' description | Foretells the held-out source | Two different compounds alike |
|---|---|---|
| One prompt, every word (as the sources come; or ordered by say) | 0.61 | 0.74 |
| One prompt, without Keller's words | 0.64 | 0.58 |
| One prompt, the six words most said (by weighted say) | 0.64 | 0.68 |
| Each source its own prompt, their weighted mean | 0.64 | 0.64 |
| Each source its own prompt, their plain mean | 0.63 | 0.70 |
| The most trusted source alone | 0.62 | 0.48 |

Every word in one prompt foretells least and makes different compounds' descriptions far more alike (a prompt
of up to 30 words, Keller's ten among them, says a little of everything): against the telling apart. One prompt
of the words the trusted sources say most does as well as a weighted mean of prompts, and is one readable list a
row. The differences of 0.03 are on 57 to 147 compounds; the likeness column's are the large ones.

**Further datasets** (the same public archive's, counted by PubChem compound number; ours: 1,564 numbers of
smelling compounds). They describe the compounds the four sources already describe: Arctander 327, FlavorDB 396,
SMILES-to-Smell 381, SuperScent 332, FragranceDB 281, Flavornet 180, Sigma's catalogue 194, AromaDb 146, IFRA's
glossary 114. **The hole is elsewhere**: 478 smelling compounds have no word of experience from any source, and of
those the further datasets reach few (OlfactionBase 47, FlavorDB 28, SuperScent 22; FooDB 86 and T3DB 177 by
molecule, their words not looked at). What their statements say is a comparison to a chemical ("amine-like" 35,
"ammonia" 24, "mercaptan-like" 21, sulfur, camphor, chlorine, ester, ether, chloroform, phenol) or nothing a word
can be taken from ("characteristic"). Mayhew 2022 (smells or not) reaches 876 of ours, 196 of the hole.

## 9. The build

**Decided** (the user, 2026-12-21; SMELL.md section 9, 27; then in the smell session, "Approved, proceed with your
recommendations"):

| | Decided |
|---|---|
| Starts | Five; each row from its most central start (the row-wise L1 medoid); a short polish; checked by two such tables from ten starts |
| The L1 price | Stays in, small (0.1) |
| A number at rest | "When values can be zeroed out without losing performance or changing a lot visually, I want to do it": a rule beside the price, by the strict reading (below) |
| The description | One prompt of the six words most said, each source by its trust |
| "X-like" | A compound compared to a chemical takes that chemical's own row's words, where no source says a word of experience |
| Further datasets | Not now; Mayhew 2022 (smells or not) as a check on the odourless rows |

### 9.1 A compound described by every source together (`smell/described.py`)

Each source's bag of words of experience (section 8's), a word's say its weights times its sources' trust
(`TRUST`: 1.15, 1, 1, 0.37), the prompt the six most said (`MOST`), words said as much in the order first said.
A row records its `sources` (each one's own words), their `agreement` (the mean cosine of two sources' bags) and
what it is `like`. `lab.wide` describes every compound so; `make smell-row` prints it beside what each source says
(a lab row's words are still settled by its author).

**Compared to a chemical** (`LIKE`, `likened`): 33 names a statement may compare a smell to, each to the lab's
rows whose words it takes: a compound to its own row ("ammonia", "chlorine", "chloroform"), a class to its members
among the lab's rows ("amine": triethylamine and trimethylamine; "mercaptan": the two thiols; "ester": the three
esters). Only where no source says a word of experience; never a thing (garlic, almonds); never a compound to
itself. One row's words come in that row's order, so with a table kept by words the compound has that row's look.

| The wide rows (the lab's 53 aside) | Stage 654 | Now |
|---|---|---|
| Described | 867 | 1,127 |
| ... of them by what they are compared to | | 145 (amines 38, ammonia 24, thiols 22, chlorine 13, esters 10, ether 9, chloroform 7, sulfur dioxide 5) |
| No word of experience | 478 | 333 ("characteristic", "slight", a thing alone) |
| Odourless | 677 | 677 (25 of them have words by another source: listed, not changed) |
| Distinct words (looks to find, the lab's with them) | 562 | 566 |
| Sources a described row | 1 | 0 (borrowed) 145, 1: 687, 2: 163, 3: 107, 4: 25 |

**The odourless rows checked** against Mayhew et al. 2022 ("Drawing the Borders of Olfactory Space": 1,924
molecules classed as having an odour or none), read from the public archive for this check alone (no file of it
is the pipeline's). 1,012 compounds are in both; 974 agree. Most of Mayhew's classes are PubChem's own statements
(the same source); where its class is from another (van Gemert's thresholds, Abraham, its own laboratory's test:
393 compounds) 8 disagree: we say odourless and it an odour for ethylene glycol, triethylene glycol and
4-nitrophenol; we say it smells and it not for glycerin, urea, stearic acid, squalene and
dichlorodifluoromethane. None is changed by rule; they are a list for a person. **Urea shows the borrowed rows'
risk**: its statement is "develops a slight ammonia odour", and the row takes ammonia's words; what a statement
says of when and how much is not read (its strength is the threshold's to say).

### 9.2 One table of several starts (`learned.middle_of`, `agree`; `make smell-middle`)

`middle_of(rows (starts, n, P))`: of a row's findings, the one with the least summed L1 distance to the others,
row by row; `median`: the plain middle, kept to be measured against. `agree(a, b)`: each number's correlation over
the rows by part, and how often a row is nearer its own row of the other table than another's.

The wide table: each of five starts finds the wide rows against **its own lab start** (frozen, as Stage 654); the
rows' medoid; the lab's own rows are the lab's polished table's (`OWN=`: final before the wide rows are found
against them, so no lab row moves when a wide one is added); the wide rows polished a part at a time, each from its
own numbers against every other row as it stands (`found_by_parts(polish=)`, `make smell-found WIDE=1 START=`).

### 9.3 A number at rest (`tell.at_rest`, `rested`, `changed`; `make smell-rest`)

A number of the form that has a nothing (`learned.NOTHING`: curl, wiggle, breakup, rough, the two softnesses) is
put at exactly it in a row when **the eye sees no change and the recognition holds**:

- **The eye** (`changed`): under 2% (`SEEN`) of the look's pixels differ by more than a just-noticeable step
  (`JND`, 0.02 in OKLab), at the same moments, both as the eye pools a glyph and close up (every pixel its own:
  the overlay zoomed in, where a softness is as wide as the bands make it). Numbers are tried from the one that
  changes least, each against the look as found, so several at rest together still change under 2% of it.
- **The recognition** (`rested`), row by row: a row's numbers go to rest only where its own switch loses no
  sighting of the lab's looks (three seeds of sightings; the other rows as found), decided by **the finder's own
  encoder** (`BY=clip_laion`), so the scoring encoder (SigLIP 2) still took no part. The table at rest is then
  scored on sightings it was not chosen by, and kept only where those fall by 0.01 (`REST`) at most.
- **Three readings of "the eye sees no change"**, measured beside each other in 9.4:
  - *strict*: every number pixel by pixel, as above;
  - *loose* (`KIND=1`, `same_kind`): the look stays the same in kind (D2's eye: its colours within a step, its
    form within what moving alone does). It cannot see an edge's softness, so alone it would put plainly soft
    edges at nothing;
  - *between* (`LOOSE='curl,wiggle,breakup,rough'`): a softness pixel by pixel, the form's four in kind. The
    pixel-judged numbers are tried first.

### 9.4 The lab's 43 from ten starts

Ten findings (`EDGE=two`, `L1=0.1`, `TELL=8`, the direction held; seeds 0 to 9), the quick scores (section 4's):

| Table | D1 | S1 |
|---|---|---|
| One start (ten of them) | 0.82 to 0.93, mean 0.876 | 0.81 to 0.86 |
| Five starts, each row from its most central start (seeds 0 to 4; 5 to 9) | 0.891; 0.924 | 0.847; 0.831 |
| ... polished (60 steps at 0.02) | **0.903**; 0.938 | 0.869; 0.844 |
| Five starts' plain median (seeds 0 to 4) | 0.837 | 0.814 |
| One start polished (seed 0: 0.835 as found) | 0.847 | 0.849 |

No pair of different smells the same to the eye in any of them. The table of seeds 0 to 4, polished (`lab_m5a_p`),
is the lab's; of its rows 4, 10, 12, 9 and 8 are of the five starts.

**The check asked with the plan** (two such tables from ten starts agree more than two single starts do): yes,
by a little. Each number's correlation over the rows, by part; 20 ways of dealing the ten starts in two fives:

| | Colours | Knobs | Softnesses | A row nearer its own row of the other table |
|---|---|---|---|---|
| Two single starts (45 pairs) | 0.52 | 0.23 | 0.44 | 0.82 |
| Two tables of five, each row from its most central start | 0.63 ± 0.05 | 0.33 ± 0.03 | 0.46 ± 0.08 | 0.88 |
| Two tables of five, the plain median | 0.77 ± 0.02 | 0.43 ± 0.04 | 0.76 ± 0.04 | 0.96 |

The plain median is found again far more closely and is recognised less (0.837 against 0.891): a middle of five
looks is a tamer look. What the game ships is one table, found once, and a compound added later is found against
it as it stands, so being recognised counts for more than being found again; the user's choice stands.

**Would three starts do?** (asked by the user for the wide table's time: a start of it is two hours of GPU
holds.) The ten starts dealt in threes, each row from its most central start, not polished: two such tables agree
0.58 in colours, 0.29 in knobs, a row nearer its own 0.86 (between one start's and five's, above); recognised by
SigLIP 2 on ten seeds of sightings: six tables of three 0.839 to 0.924, mean 0.881; the two of five 0.892 and
0.918; two single starts 0.837 and 0.907 (the ten by the quick score: mean 0.876). Three starts recognise as one
does; the gain shows at five. The user: "I prefer to keep the performance": five.

**A softness no eye sees still tells the encoder something.** The first form of the rule (every row the eye
passes, then the table's recognition) was refused at every strictness: with 28 to 31 rows' softnesses at nothing
(under 2% of their pixels changed, most of them none) the sightings recognised fell from 0.903 to 0.882. Measured
on ten seeds of sightings, paired: -0.013 ± 0.005 for the rows the eye passes, -0.023 ± 0.006 for every softness at
nothing; the softnesses moved by up to 0.02 either way (as unseen, no direction): -0.001, +0.004, -0.006, -0.001.
So the fall is small and real, and the rule decides **row by row**: a row's numbers go to rest only where its own
switch loses no sighting (`rested`), and the table at rest is then scored on sightings it was not chosen by.

**The three readings on the lab's table** (`lab_m5a_p`; decided by the finder's encoder on seeds 0 to 2, checked
by it on seeds 10 to 12, then scored by SigLIP 2, which decided nothing, on ten seeds of sightings, each against
the table as found, paired):

| Reading | Rows the eye passes / refused by the recognition | At rest, of 6 a row | Soft before, soft after | Breakup, wiggle, rough, curl | The finder's encoder | SigLIP 2 (0.894 as found) |
|---|---|---|---|---|---|---|
| Strict | 37 / 1 | 1.37 | 27, 30 | 0, 2, 0, 0 | 0.926 to 0.922 | 0.883: **-0.012 ± 0.005** |
| Between | 43 / 10 | 1.86 | 21, 23 | 22, 8, 4, 2 | 0.926 to 0.950 | 0.915: **+0.020 ± 0.005** |
| Loose | 43 / 14 | 2.16 | 29, 29 | 18, 9, 6, 2 | 0.926 to 0.948 | 0.919: **+0.024 ± 0.007** |

- The strict reading puts almost only softnesses at rest (curl, breakup and roughness change 30 to 65% of a
  look's pixels wherever they are not already nothing) and costs a little by the encoder that did not decide:
  the softness finding above, again. (A first run decided by SigLIP 2 itself read 0.870 to 0.878 for strict and
  0.870 to 0.924 for loose: the scorer had chosen, so those are not the stage's numbers.)
- Breakup, wiggle and roughness at rest where the look keeps its kind and its row loses no sighting **gain**
  recognition: a plainer form survives being cut, turned and faded.
- The loose reading also takes softnesses the eye plainly sees (ammonia's, ethyl acetate's, toluene's on the
  sheet); the reading between keeps them and gains as much within the spread. **The reading between is the
  rule** (the user, 2026-12-21, on these numbers; the strict one had been approved before them).
- The sheet: `build/smell/ablation659/4_several_starts_and_numbers_at_rest.png` (ten lab smells, as found and by
  each reading, the numbers at rest named under each).

### 9.5 The wide table (`wide16`, `lab16`)

Made by the plan's steps, on the GPU in holds of under fifteen minutes each (a short run waiting was let in between
any two; 2026-12-21, 15:15 to 21:49):

| Step | What | Holds |
|---|---|---|
| Five starts | each of the 578 distinct words' looks found against its own lab start (`lab_l1_0.1_0` to `_4`), `EDGE=two`, `L1=0.1` | 9 a start, about 8 minutes each |
| Their middle | each row from its most central start (`make smell-middle NAME=wide_m5`); the lab's rows are `lab_m5a_p` | none |
| A polish | 60 steps at 0.02, a part at a time against every other row as it stands (`wide_m5_p`) | 2 |
| Numbers at rest | the reading between (9.3), decided by the finder's encoder; kept as `wide16` and `lab16` | 1 |

The rows of each start in the middle: 99, 101, 122, 130 and 126 (none gone astray). Two starts agree 0.55 in
colours, 0.23 in knobs, 0.26 in softnesses, and a row is nearer its own row of the other start than another's 0.81
of the time: the lab's 43 said the same (section 3).

**At rest** (the reading between): the eye passes 570 of 578 rows; the recognition refuses 151 of them; a row has
2.02 of its 6 such numbers at nothing (soft after 304 rows, soft before 289, breakup 293, wiggle 138, rough 87, curl
57); the finder's encoder, on sightings it was not chosen by, 0.653 before and 0.732 after.

**Measured** (`make smell-tell MODEL=table:<name> RECORD=1`, `bench/smell/tell.json`; SigLIP 2, which took no part
in finding or resting; every distinct words' look):

| | Stage 654's (`wide`, 562 looks) | Polished, before rest (`wide_m5_p`, 578) | **`wide16`** (578) |
|---|---|---|---|
| D1 a sighting given to its own look (chance 0.002) | 0.562 | 0.556 | **0.624** |
| D2 pairs the same to the eye (of smells not alike) | 23 (20) | 6 (6) | **6 (5)** |
| D4 pairs the same: red-blind, green-blind, no hue | 46, 45, 182 | 30, 31, 179 | **16, 27, 147** |
| D4 recognised: red-blind, green-blind, no hue | 0.37, 0.38, 0.20 | 0.35, 0.38, 0.22 | **0.40, 0.43, 0.29** |
| S1 a lab picture's own words; form alone; colour alone | 0.826; 0.695; 0.732 | 0.850; 0.656; 0.742 | 0.844; 0.644; 0.735 |
| D3 looking apart tracks smelling apart (the lab's) | 0.155 | 0.220 | 0.206 |
| D5 a number's spread; directions filled | 0.18 to 0.31; 0.81 | 0.17 to 0.28; 0.73 | 0.17 to 0.34; 0.69 |
| S2 the nearest look of the user's own group (chance 0.32) | 0.76 | 0.60 | 0.52 |
| M1 a mixture's walk in order (the least pair); M2 its largest step at worst (even: 0.062) | 0.924 (0.38); 0.305 | 0.946 (0.74); 0.202 | 0.887 (0.43); 0.228 |
| P1 a pulse moves the colours: median; least (under one) | 2.71; 0.56 (23 of 553) | 2.72; 0.52 (35 of 564) | 2.72; 0.52 (35 of 564) |
| P2 D1 at a pulse's top | 0.07 | 0.05 | 0.07 |

And the lab's 43 (`lab16` against Stage 658's record of `lab`, the edge a pixel wide): D1 0.826 to **0.942**, S1
0.832 to 0.866, D3 0.195 to 0.329, D2 0 and 0, D4 recognised 0.73, 0.76, 0.59; M1 0.969 to 0.934.

What it says:

- **The look is told apart better**: a sighting finds its own look among 578 more often (0.62 against 0.56), the
  pairs the eye cannot tell apart are a quarter (6 against 23), and every eye that sees colours otherwise does
  better. The six pairs left are smells close in words ("ethereal" and "pungent, sweet, ethereal"; "acetic, sour"
  and "solvent" the farthest).
- **Most of the gain is the numbers at rest** (D1 0.556 to 0.624 on the same rows): a plainer form survives being
  cut, turned and faded, as on the lab's 43 (9.4).
- **What it costs: a mixture's walk is a little less in order** (M1 0.946 to 0.887 by the rest; the least pair 0.74
  to 0.43): a number at nothing in one part and not in the other jumps into the walk's middle. M2, the largest step,
  stays under Stage 654's. The game's mixture rule (step 5) blends a row's numbers before drawing, so this is a
  measure for that step to watch, not a failure (M1 has no bound).
- **S2 falls** (0.76 to 0.52 on 25 looks): the user's three groups are less each other's nearest. The plan allows
  alike smells to look alike and asks nothing of unlike groups beyond D2; on 25 looks one look is 0.04.
- The table, as numbers: 578 rows of 16 and the lab's 43, `made/learned/table_wide16.npz` (292 KB) and
  `table_lab16.npz`. What the game ships of it is Stage 684's (`data/smell/`).

## 10. Verification

- `tests/test_edge.py`: no softness is the pixel's picture, and each softness widens the edge by its own, with a
  slope at a finding's start; one set before the morph varies within a picture and one laid on after does not;
  the shader draws both (the limits above); a finding keeps its pins and pays only for the form's numbers that
  have a nothing; the knobs' panel holds every number of a row.
- `make smell-check`: 358 passed. `make smell-knobs CHECK=1`: the panel compiles its shader and draws in a
  headless browser.
- The wide table's and the lab's measures recorded (`bench/smell/tell.json`, `table:wide16`, `table:lab16`).
- `SKIP_GODOT=1 make gate`.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The pilots: starts, their middle, the size and the edge, each number taken out, the L1 price, the sources' cover | done |
| 2 | The edge's two softnesses in the look, the shader and the finder; the knobs' panel; tests | done |
| 3 | The plan asked of the inbox (question 107) and answered by the user | done |
| 4 | Descriptions from every source together; compared to a chemical | done |
| 5 | Looks from several starts: the lab's 43, then the wide table; numbers at rest | done |
| 6 | The measures against today's table (9.5); documents, gate | done |
| 7 | Sign-off | |
