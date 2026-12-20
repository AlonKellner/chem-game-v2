# Smell

The user, 2026-12-19: "I want to plan a new feature of smell visualization in the game. My goal is to develop a
pipeline where given a parametric visualization function it trains a semantic and meaningful mapping from smell space
to the parametric visualization space." In the game it has two modes that share one core mechanic:

- **Cursor mode:** the airborne compounds around the cursor are averaged (a radius of 1/20 to 1/25 of the screen's
  diagonal, scaled by the zoom) and the smell is shown on a side panel.
- **Overlay mode:** over the fully rendered picture, every smell on the screen.

**Approved as a track on 2026-12-19** (Stage 592, `docs/TDD_592_SMELL_TRACK.md`). The roadmap's track is T-SMELL
(`ROADMAP.md`), its requirements R-SMELL-1 to R-SMELL-6 (`REQUIREMENTS.md`, source U11). The user's decisions are §9.
The research comes first: the game's two modes are built only after the user's verdict on the candidates, under a plan
of their own. Each stage's scope is still the user's when it is taken.

Figures marked *(to confirm)* were read from a summary or a search result, not from the source's own page. Every one
is confirmed at its source before it is used, and what enters `data/` is sourced and held by a gate test
(`data/sources.json`, `docs/DATA_SOURCES.md`).

## 1. What the game has

- **No smell.** No requirement, stage or code names one; `data/reactions.json` has "giving off ammonia (its smell)" as
  prose.
- **The air has little shape.** The room's air is one well-mixed cell (`LabView::air_mol`, `lab/lab.hpp`); each
  vessel's headspace is its own top cell; the one gas with a shape is the plume over an open mouth
  (`ItemView::cloud`, a `cloud::Source` with each leaving gas's mole fraction at the mouth and in the room;
  `cloud::rise_of` gives its share, radius and speed by height, `lab/cloud.hpp`). So the gas at a point is the room's,
  plus each plume's Gaussian there. Nothing answers "which gases are at this point" today.
- **Thirteen gas species, about six that smell:** ammonia, ethanol, acetone, cyclohexane, dodecane and iodine vapours.
  Carbon dioxide, steam, nitrogen, oxygen, hydrogen, methane and mercury vapour have no odour. Hydrogen sulfide and
  chlorine are not species; acetic acid has no vapour.
- **The set of gases is open.** A liquid with no vapour of its own is given one when a table is made
  (`native/tables/src/phases.cpp`, Stage 532), and a pack adds liquids. A smell looked up in a list would miss them.
- **A structure is read in play.** A species' optional `smiles` is parsed into atoms and bonds when a table set is
  made, at build and for a pack (`chem/smiles.hpp`, `chemdata::Molecule`; Stage 470). Eleven species have one today;
  ammonia, iodine and the other inorganic gases do not.
- **Estimators exist** (`chemdata/estimate.hpp`, Stage 519): a value the data lacks, from what a species is made of
  (Joback's groups among the methods), each method scored on rows held out (`bench/estimates/holdout.json`, ctest
  `estimates_holdout`), a measured value always above an estimate.
- **The screen:** 1920x1080 logical, so the cursor's radius is some 88 to 110 pixels at no zoom. The cursor's place,
  the view's zoom and the screen's own clock are the `Ui`'s (`ui_impl.hpp`); pointer moves are journaled. Panels and
  overlays are a draw list of flat primitives over the optical pass (`lab::DrawList`, `chem_api.h`); its images have
  no alpha and are kept for ever, so an animated look needs primitives or a shader of the host's. The host has no
  canvas shader yet, and its GDScript budget is full (300 of 300 lines).
- **The tools are Python's standard library alone.** A training pipeline brings its own environment.

## 2. What is known

### 2.1 What people match to a smell

The paper the user named, Yu et al. 2026, "Paint by Odor" (arXiv 2602.04159), is a pipeline from a language model's
description of an odour to a generated image, judged by 28 people. It gives no parameters. Its interviews say: colour
is what people speak of most (37 % of 1,076 coded remarks, texture 19 %); green with fresh, sour, minty; black and
brown with roasted, burnt; sharp lines with pungent and spicy; curves with juicy and smooth; saturation with
strength (a suggestion, not tested). Figurative pictures matched their odours better than abstract ones.

The psychophysics it rests on, mostly as reviewed by Spence 2020 (Cogn. Research 5:52,
doi:10.1186/s41235-020-00246-1):

| Odour's side | Look's side | Direction | Evidence | Source |
|---|---|---|---|---|
| The smell's source or quality | Hue | Its source's colour: citrus yellow, mint green to turquoise, berry pink and red, caramel and musty brown, putrid dark brown to black | Strong for familiar odours; by language and culture (13 of 16 odours alike in Britain and France; 14 of 16 unlike across France, Lebanon and Taiwan) | Gilbert, Martin & Kemp 1996; Demattè, Sanabria & Spence 2006; Levitan et al. 2014; Jacquot et al. 2016; Nehmé et al. 2016; de Valk et al. 2017 |
| Intensity | Lightness | Stronger, darker | Moderate (3 of 5 odorants); Stevenson et al. 2012 found the opposite | Kemp & Gilbert 1997 |
| Pleasantness | Lightness, chroma | More pleasant, lighter and more saturated | Moderate; gone where the odour is identified | Maric & Jacquot 2013; Schifferstein & Tanudjaja 2004; Goubet et al. 2018 |
| Unpleasant and intense; sour, pungent, sharp | Angular against round | Harsher, spikier | Moderate, replicated; learned, not innate | Hanson-Vaux, Crisinel & Spence 2013; Ward, Wuerger & Marshall 2022; Speed et al. 2021 |
| Pleasantness | Smooth against rough | More pleasant, smoother | Moderate (one laboratory, and touch) | Ward et al. 2022; Demattè et al. 2006 |
| Fruity and floral against musky and roasted | A sound's pitch; by transfer, fine against coarse | Fruity, higher | Moderate for sound; untested in vision | Belkin et al. 1997; Crisinel & Spence 2012 |
| Intensity or arousal | Speed | Stronger, faster? | Weak and contradictory | Woods et al. 2013; Tsushima et al. 2021 |
| Volatility | Drift, fading | More volatile, faster | A perfumer's convention (top, middle and base notes), not psychophysics | — |

What it comes to: beyond a hue that follows the smell's source, most of what people match rests on two variables,
pleasantness and intensity. With those two shown by elements of their own (§9), the learned parameters are free for
the smell's character: a colour (three), a harshness, a fineness.

Smell itself has few strong dimensions: pleasantness is the first principal component of how odours are described and
is partly predictable from structure (Khan et al. 2007, r some 0.5 on molecules held out); Castro et al. 2013 find
ten categories (fragrant, woody, fruity, chemical, minty, sweet, popcorn, lemon, pungent, decayed).

Earlier systems: Ward et al. 2022 (Heliyon 8:e09284) regressed an electronic nose onto people's matches (r 0.71
angularity, 0.82 smoothness, 0.59 lightness, some 0.43 hue, 0.20 pleasantness); McLean 2014 draws a city's smells as
dots at their sources with contours by intensity. None that learns a mapping from odour descriptors to a parametric
animated look was found.

### 2.2 What a picture's encoder can tell

The user's idea trains against an image-and-text encoder (CLIP's family), with animation-aware ones for 16 frames.

- **Colour and round against spiky: yes.** Alper & Averbuch-Elor 2023 (arXiv 2310.16781) find the kiki and bouba
  effect in CLIP. A language model's colour ratings for concepts follow people's (Mukherjee, Rogers & Schloss 2024,
  arXiv 2406.17781).
- **Abstract pictures: weakly.** On abstract art's emotions CLIP is a little above chance (some 29 % zero-shot; arXiv
  2405.06319), and its colour-and-emotion associations are stronger than people's: stereotyped.
- **Motion: hardly.** Video-and-text models fail before against after (Bagad et al. 2023, arXiv 2301.02074), barely
  pass chance on temporal aspects (VITATECS, arXiv 2311.17404) and ground no better than image models (ViLMA, arXiv
  2311.07022). A video encoder behaves much as its frames' mean.
- **How it fails:** similarities among abstract pictures lie in a narrow range (compare ranks, not scores); the
  picture's and the text's embeddings lie apart (Liang et al. 2022, arXiv 2203.02053); the prompt's wording moves the
  answer; a picture optimised against the score alone is nonsense without augmentations (CLIPDraw, arXiv 2106.14843).
- **Candidates:** SigLIP2-B/16 with the frames' mean (Apache-2.0); X-CLIP (MIT; trained on action labels, so a
  smell's prompt is far from its training); VideoPrism-LvT-B (16 frames; licence *(to confirm)*).
- **A language model as a judge** agrees with people far better in pairs than by scores (arXiv 2402.04788).

So the plan asks first whether an encoder carries any signal at all (E0, §7), and mappings made from the literature
alone compete with the trained ones.

**As measured (Stage 598,** `docs/TDD_598_SMELL_LOOKS.md` §4, `bench/smell/e0.json`**):** colour is carried, shape is
not. On eight published pairs of a smell's words and a colour, SigLIP 2 and LAION's CLIP both score 0.93 (AUROC;
0.47 and 0.44 with the words dealt to other colours). On five pairs of words and round or spiky, one look of seven
passes on one encoder, and "sour" prefers the round on both. The kiki and bouba effect reported for CLIP did not
carry to smell words on these looks. **A go for colour; harshness comes from §2.1's table.**

### 2.3 A molecule's smell, and a mixture's

- **OpenPOM** (github.com/BioMachineLearning/openpom; code MIT): an open copy of Lee et al. 2023's principal odour
  map (Science 381:999), a graph network over 4,983 molecules and 138 descriptors, AUROC 0.89, a 256-wide embedding.
  Its install is Linux's (DGL has no current wheel for macOS on arm64). Its labels are Leffingwell's (CC BY-NC) and a
  scrape of The Good Scents Company (no licence stated).
- **A clean alternative:** RDKit or Mordred descriptors into boosted trees, as the DREAM olfaction challenge's
  winners (Keller et al. 2017), trained on rows whose terms allow it.
- **Mixtures:** POMMix (Tom et al. 2025, arXiv 2501.16271; MIT) and the DREAM mixtures challenge predict how alike two
  mixtures smell from 743 mixtures whose parts were balanced in intensity; POMMix "does not explicitly account for
  intensity or concentration". **No public model handles unequal concentrations.** What is defensible: each part's
  perceived intensity a compressive function of its concentration over its detection threshold (its odour activity
  value), the mixture's character its parts' weighted by it, its intensity near its strongest part's (intensity adds
  to less than the sum), its pleasantness its parts' weighted by intensity (Lapid, Harel & Sobel 2008, Chem. Senses
  33:599: a binary mixture's pleasantness "from the pleasantness of their separated constituents weighted by their
  respective perceived intensities"; 84 people, five mixtures). This ignores masking and synergy (Thomas-Danguin et al. 2014); it is an assumption, said as one.

### 2.4 The data

| Rows | What | Terms |
|---|---|---|
| GS-LF (OpenPOM's file) | 4,983 molecules, 138 descriptors | Leffingwell CC BY-NC; GoodScents scraped, none stated |
| Dravnieks 1985 | 160 samples (144 single compounds, oils and mixtures besides; 138 molecules in pyrfume-data's copy), 146 descriptors by a panel (the counts as Zarzo 2011 gives them, Sensors 11:3667; ASTM's page refuses reading) | An ASTM atlas digitised; none stated |
| Keller & Vosshall 2016 | 480 molecules (476 distinct structures in pyrfume-data's files), 55 people analysed of 61, two dilutions a hundredfold apart (1/1,000 and 1/100,000 in paraffin oil for most): intensity, pleasantness, familiarity, 19 descriptors | The article CC BY 4.0, its data under the CC0 waiver (read at the article's page, Stage 593) |
| Nagata 2003 | 223 detection thresholds, inorganic gases among them (read from its Table 2, Stage 593, ppm by volume: hydrogen sulfide 0.00041, ammonia 1.5, sulfur dioxide 0.87, chlorine 0.049, nitrogen dioxide 0.12, ozone 0.0032; no row for hydrogen chloride, bromine, hydrogen cyanide or phosphine). Not read as a file: 193 of its rows arrive through Abraham's | Japan's Ministry of the Environment, a PDF; facts |
| Abraham et al. 2012 | 353 thresholds as log(1/ODT), ODT in ppm by volume, and an equation for them (R² 0.759, SD 0.818 log units); 193 are Nagata's own, the rest put on his scale. pyrfume-data's copy holds 268 rows (266 molecules) | In pyrfume-data; none stated |
| Cometto-Muñiz, Cain & Abraham | Nasal pungency thresholds: 44 compounds (Abraham et al. 1998, Arch. Toxicol. 72:227); a pungency threshold "lies above the odor threshold by as little as one or as many as four orders of magnitude" (Exp. Brain Res. 118:180, 1998). Not read as a file yet | Articles; the values facts |
| PubChem's odour annotations (Stage 593, in place of NIOSH's guide alone) | The Hazardous Substances Data Bank's "Odor" and "Odor Threshold" statements, which cite NIOSH among others: 2,356 compounds' statements, 2,167 molecules with a structure (682 said to have no odour), 452 thresholds in air | US National Library of Medicine; each statement names its own reference |
| Snitz 2013, Bushdid 2014, Ravia 2020 | Mixtures' similarity (POMMix's combined file). Stage 593 reads Snitz 2013 alone (pyrfume-data): 360 rated pairs of 86 molecules | Academic; the file MIT; Snitz 2013 CC BY |

Most load through `pyrfume-data` (github.com/pyrfume/pyrfume-data), each archive under its source's terms.

## 3. The core mechanic

What every candidate shares, in the research and later in the game:

1. **A species' smell row,** predicted from its structure (§4): a character vector `q`, a pleasantness `h`, an odour
   detection threshold, an irritation threshold.
2. **A mixture's smell point** `(q, h, I, G)` from the airborne amounts: each species' perceived intensity
   `I_i = hill(C_i / ODT_i)`; the character `q = Σ I_i^g q_i / Σ I_i^g` (`g` above 1 lets the strongest overshadow);
   the pleasantness `h` the intensity-weighted mean; the intensity `I` near the strongest part's; the irritancy `G`
   from the irritation thresholds. A species with no odour weighs nothing.
3. **Three channels that are not learned:** `I` is the look's **opacity**; `h` drives the **pleasantness mark**;
   volatility sets the tempo (a learned tempo is an ablation).
4. **The mapping** `g`: the character and the irritancy to `P` parameters in [0, 1], a small network or a table.
5. **The look:** one GLSL function per candidate,
   `vec4 smell_look(vec2 p, float phase, float presence, float params[P])`, a stationary procedural texture over the
   plane. The cursor's mode windows it with a disc beside the mark; the overlay feeds it parameters that vary over the
   screen, a mark at each local peak.

**Rules a look keeps,** so one function serves both modes and later the game: GLSL ES 3.00's subset, no textures,
bounded loops; its animation reads an integrated `phase`, never a speed times the time (a change of tempo never
jumps); a parameter that sets a spatial frequency blends two octaves, never scales the coordinate (a parameter that
varies over the screen never shears); its colour is OKLab's L, a, b clipped to sRGB.

## 4. Smell from structure

The user: "I want a mechanism which would work for any chemical compound, even future ones which we don't know yet."
So a species' smell row is a model's prediction from its structure, as an estimator's value is (§1).

- **The teacher,** offline, the best accuracy to be had: OpenPOM's ensemble on a Linux runner, and the clean model of
  §2.3.
- **The student,** what the game computes by itself: features the tables layer can count from a `chemdata::Molecule`
  (elements, bonds, rings, charges, Joback's groups, hashed neighbourhoods of each atom) into a small network, with
  no libm. It is trained on the rows and on the teacher's outputs. In the research it is Python's; when it is ported
  a parity test holds the two together. A second tier reads a formula alone (a row with no `smiles`), scored apart.
- **The order of trust** is the estimators': a measured value (a published threshold, a documented description)
  stands above the estimate. A species the student can say nothing of has no odour, with a warning.
- **Rows beyond fragrance:** the fragrance sets hold few small or inorganic molecules, so NIOSH's odour descriptions
  are turned into labels (each reviewed) and added, and the folds of §7 score inorganics apart.

**As measured (Stage 593, `docs/TDD_593_SMELL_FROM_STRUCTURE.md`; the records `bench/smell/`):**

- The rows beyond fragrance are PubChem's hazard annotations (2,167 molecules, read by tested rules), which hold the
  databank that cites NIOSH; with them the model has "no odour" and "irritant" as outputs of their own.
- **The student is a network with trees:** a network for the words and the character, random forests on the same
  counted features for the targets few rows have (odourless, irritant, pleasantness, threshold). The teacher's lead
  over a network alone was the model's kind, not its features: forests on the student's own features nearly reach
  it. A tree is comparisons alone.
- **How well** (grouped folds, the student): the words' AUROC 0.80, odourless 0.95, pleasantness r 0.61, the
  threshold within 1.0 log units (the null 1.58; Abraham's own equation 0.82). Small and inorganic molecules read
  worse (odourless 0.86, threshold 1.3): for the lab's known gases the measured row must stand above the estimate.
- **The character is S3,** a description's sentence embedding with the words for strength and pleasantness taken
  out. On Snitz 2013's rated mixtures S1, S2 and S3 do alike and weakly (r 0.32 to 0.40); S3 is kept for what the
  others cannot do (a word outside the 138, 700 more molecules described, a molecule of one heavy atom, which
  OpenPOM cannot place). The student reads OpenPOM's embedding from a structure well (cosine 0.76 held out), so S1
  stays an alternative for T-SMELL-3.
- **Intensity's growth is fitted** (a Hill exponent of 0.30, Keller's two dilutions); the mixture's other constants
  stay design values.

**The character's space,** three compared:

- **S1** OpenPOM's embedding (256 wide, its principal components kept), the user's proposal.
- **S2** the descriptors' profile (138 probabilities, their components).
- **S3** the descriptors' meaning: `q = Σ w_d E(d)`, `E` a fixed text embedding of each descriptor's word, 16 to 32
  components kept. A word outside the 138 ("chlorine", "acrid", "rotten eggs") is a point of the same space, so
  NIOSH's rows train it with no label of their own, a mixture stays a weighted mean, and a smell's nearest words can
  be said by a screen reader. Expected to serve best.

**The lab panel,** a test set that is never trained on and never an override: the game's odorous gases and some
twenty smells a laboratory knows (hydrogen sulfide, chlorine, sulfur dioxide, hydrogen chloride, nitrogen dioxide,
acetic acid, ethyl acetate and others), each with its sourced descriptors, threshold and, where published,
pleasantness.

## 5. The candidates

**The character's look** (its learned parameters; each takes the opacity and the phase besides):

| Id | Look | Learned parameters | P |
|---|---|---|---|
| V0 | A flat swatch: what colour alone buys, the floor | Colour | 3 |
| V1 | Three rising wavy lines, the comic strip's smell | Colour, amplitude, sine to zigzag | 5 |
| V2 | Wisps: a plume of warped noise | Colour, turbulence, grain | 5 |
| V3 | A blob, round to spiky | Colour, spikiness, lobes | 5 |
| V4 | Drifting motes | Colour, round to shard, size | 5 |
| V5 | A flow of two colours | Colour A, colour B, the bands' scale, their edges | 8 |
| V6 | Brush strokes along a curl field | Colour, curved to zigzag, a stroke's length | 5 |
| V7 | Ripples: diffusion's rings | Colour, spacing, irregularity | 5 |

Each says which canonical channel a parameter is (colour, harshness, fineness, second colour, regularity), so a
mapping made from the literature applies to all alike.

**The pleasantness mark** (one input, `h`):

| Id | Mark |
|---|---|
| H1 | A face: its mouth and eyes from delighted through neutral to disgusted |
| H2 | A nose: at rest, flaring, then wrinkled and turned away |
| H3 | A face whose nose wrinkles |
| H0 | None: pleasantness in the look's lightness, the floor |

**Intensity** is the look's opacity (D0), or the opacity with a small gauge on the cursor's panel (D1) if opacity
alone proves hard to read as an amount.

Before any training each look is measured: what each parameter moves in the encoder's embedding and to the eye (each
axis then scaled so that equal steps look equal), which parameters do the same thing, the cost of a pixel.

**As measured (Stage 598,** `docs/TDD_598_SMELL_LOOKS.md` §5, `bench/smell/axes.json`, `cost.json`**):** written as
`tools/smell/viz/` (`make smell-page` shows all). Most looks reach further in an encoder's space than the swatch (the lines hardly),
and a shape parameter is seen about as well as a colour axis; V5's second colour is nearly one with its first to an
encoder; V6 and V7 cost over 7 ms a frame at 1920x1080, the others 0.7 to 2.3. The colour's two chroma parameters
were re-made as a share of the screen's gamut at each lightness and hue: clipped to it, a quarter of each axis
changed nothing.

## 6. The mappings

Character to parameters, each crossed with the looks:

| Id | Mapping |
|---|---|
| M0 | **Null:** shuffled labels, and a random smooth map. Every measure's zero |
| M1 | **Shape alone:** the smell space's principal components (or a parametric scaling) laid on the calibrated axes. No meaning |
| M2 | **The literature:** hue from a table of each descriptor's source colour (asked of a language model, checked against the published norms), harshness from pungent, sour and sharp and from the irritancy, fineness from fruity against musky |
| M3 | **The user's two steps:** random parameters rendered and embedded; prompts ("An abstract representation of a smell. fruity, sweet, tangy.") embedded as text; text to parameters by an inverse map; smell to text; the two joined |
| M4 | **End to end:** `g` trained by a contrastive loss over a batch of smells, through a surrogate network from parameters to embedding fitted on the rendered table. Contrast, not score: it takes out the gap between pictures and text and the one picture that suits every smell. Centred embeddings, several prompts, a neutral prompt subtracted, mixtures among the training points |
| M5 | **Both:** M2 as a prior, a learned remainder under M4's loss kept near it, and a term that keeps near smells near. Expected to do best |

**As measured (Stage 602,** `docs/TDD_602_SMELL_MAPPINGS.md`, `bench/smell/leaderboard.json`**):** every null ranks
last; M4 is the best at a smell's words (a held-out smell's picture beats 0.82 of the others' descriptions, 0.64
from the structure) and smooth; M2 the best at the published matches (colour 0.64, shape 0.76) and the steadiest,
and weakest at the words (0.54); M3 finds the words as M4 does and jumps (a mixture 0.45 off its parts' middle); M5
lies between M2 and M4 and beats neither. The blob (V3) leads the looks; every look with a shape beats the swatch.
Read from the structure, S1 is the best of the three spaces (words 0.67, steadiness 0.38 against 0.62 to 0.66).

The frames are rendered at full opacity with no mark, so a mapping learns character alone; an ablation gives it the
pleasantness too. SigLIP2 with the frames' mean is the encoder trained against; a video encoder is the ablation for
motion, with its frames shuffled to see whether it reads motion at all.

## 7. The evaluation

**Cross-validation:** five folds over molecules, grouped so that near copies share a fold (clusters by structure
joined with clusters by descriptors); every fitted part is fitted on the training folds alone. Two harder splits: a
whole family of odours left out, and every inorganic and small molecule left out (what a compound unlike the
training rows gets). The lab panel is scored apart.

| Id | The question | The measure |
|---|---|---|
| E0 | Does the encoder carry any signal? Go or no-go, asked first | Pairs the literature answers (lemon yellow, mint green-blue, smoky dark brown, pungent spiky) against a shuffled null |
| E1 | Is a smell predicted from a structure? | By target, teacher and student, each split: descriptors' AUROC, pleasantness's r, the threshold's error in log units, beside the published ones; the student's loss to the teacher; the formula's tier |
| E2 | Do smells held out look like their words? | Structure to smell to parameters to frames, embedded by an encoder other than the one trained against: recall, mean rank, each descriptor's AUROC |
| E3 | Do near smells look near? | Rank correlation and a Mantel test of smells' distances against the frames' (DreamSim, CIEDE2000); trustworthiness and continuity |
| E4 | Can smells be told apart? | Pairs under a just-noticeable distance; the dimensions used; the lab panel's confusions, also as a colour-blind eye sees them |
| E5 | Is it smooth and monotone? | The change by a step of log concentration; a half-and-half mixture between its parts; opacity rising with the amount; a field whose parameters vary showing no shear and no pop |
| E6 | Are intensity and pleasantness read at a glance? | From one frame: which of two is stronger, which more pleasant, and each on five steps; the mark's steps even to the eye; both still read over every look |
| E7 | Does it agree with people? | Signs and sizes against §2.1's table (measured for a learned mapping, not imposed) |
| E8 | Is it legible in the game? | Contrast over real screenshots (the pale wall, the dark bench), at low opacity too |
| E9 | What does it cost? | Parameters; milliseconds a frame at 1920x1080 |
| E10 | An independent judge | A multimodal language model choosing between two, the order swapped; its cost said before it runs |
| E11 | The user's verdict | The blind gallery |

**A funnel:** every combination by E2 to E5 through the surrogate; the best dozen and the baselines on frames truly
rendered; the best six to the judge; the best four and the baselines to the user. Each measure is given between its
null (M0) and its ceiling, with intervals over the folds; the ranking is the mean rank.

**The evaluation is tested itself:** a planted mapping (a made-up encoder whose truth is known) is recovered, and a
shuffled one scores the null. After the verdict, the rank correlation between the measures' order and the user's says
how far the measures can be trusted the next time.

**The blind gallery:** one page, the candidates' own GLSL, their names hidden. (1) Words or a named smell and two
animations: which fits? (2) One smell by two candidates: which evokes it better? (3) At a glance: which is stronger,
which more pleasant, by mark and by gauge. (4) The lab panel side by side over a screenshot of the game. (5) A strip:
a smell growing stronger, one smell mixing into another. The choices are saved and ranked.

**As built (Stage 603,** `docs/TDD_603_SMELL_VERDICT.md`**):** the gallery shows nine finalists (the leaderboard's
best by each leading mapping, the next looks, the swatch and a random map) on the lab panel, over the bench's colour
and not a screenshot (one file a browser opens); the judge asks parts 1 to 3 of seven candidates, every question
twice with its pictures swapped, as one batch whose cost is said first (1,724 requests, 5 to 23 dollars) and which
is sent only on the user's go. The five-step scales of E6 are not asked: which of two, at steps of known size,
says the same and is scored without a scale's anchors. The verdict and the judge's answers are the user's to give.

**Trained on the whole still picture (Stage 607,** `docs/TDD_607_SMELL_STILL_PICTURES.md`**; the user, 2026-12-20):**
no animation in what a mapping is trained on or scored by (one frame), a larger encoder to train against (LAION's
CLIP ViT-H/14; SigLIP 2 scores), and every "do its pictures say its words" measure taken also by the shape alone
(every picture one plain colour). The look stays a black box to every trained mapping. V7 ripples and V4 motes by
the end-to-end mapping lead; their shape alone says a held-out smell's words at 0.61 to 0.62 (the zeros near 0.5),
four of the seven shapes hardly at all. The gallery of Stage 603 was shown to the user, who asked for one that
forces no choice and shows more smells and more about each (Stage 611) before a verdict.

**Drawn by gradient, and the bands (Stage 619,** `docs/TDD_619_SMELL_DRAWN_BY_GRADIENT.md`**; the user, 2026-12-20):**
pictures optimised for a smell's words of experience (its things left out, here and across the pipeline) say them
far better than any candidate look, by their shape alone too; what they have in common (swirls, grain, spikes,
zigzag, plumes, dots, stains, straight edges) is made a look of nine knobs and two colours, **the bands**, which
the user chose. Over a whole screen it is a field made for it, its opacity from nothing to a half by the smell's
strength. A mapping trained end to end to the bands says a held-out smell's words at 0.78 from its description's
vector and 0.69 from OpenPOM's embedding, nearly all by colour: the knobs hardly move between smells. **The second
plan follows (approved 2026-12-20): no gallery (Stage 611 dropped); the game ships a table of smell rows made at
build time, the lab's compounds first, and mixes them into one look; a compound with no row takes its relatives'
smell, altered; telling smells apart comes before reading their words.** §8's T-SMELL-5 to 8 and §9 are rewritten
by that plan's first stage.

## 8. The stages (approved 2026-12-19)

| Label | Scope |
|---|---|
| T-SMELL-0 | This document, the roadmap's rows (Stage 592) |
| T-SMELL-1 | **Smell from structure:** `tools/smell/` and its environment, the rows and their terms, the vocabulary, the lab panel, the thresholds, the teacher and the student, the mixture's rule, S1 to S3 and E1 scored |
| T-SMELL-2 | **The looks:** the GLSL contract, V0 to V7 and H0 to H3, rendered offline and on a page from one source, each parameter measured; **E0**. Where no encoder passes, M3 and M4 are reported as failed and the ranking is among M1, M2 and M5's structure term |
| T-SMELL-3 | **Mappings and ranking:** the rendered tables, M0 to M5, the cross-validation, the record (`bench/smell/`) and its report |
| T-SMELL-4 | **The judge and the verdict:** E6 and E10, the gallery, the user's ranking, the findings |
| T-SMELL-5 | *(after the verdict, a plan of its own)* **The game predicts a smell:** the student as an estimator in the tables layer, its hold-out a record and a ctest; a `smiles` on every volatile species' row |
| T-SMELL-6 | *(after the verdict)* **The smell at a point:** the gases at a bench position and in a disc (the room, the plumes), the mixture's smell point, the mapping; `lab/smell.hpp`; invariants |
| T-SMELL-7 | *(after the verdict)* **Cursor mode:** the panel, its look, mark and words; a level's limit; the screen reader |
| T-SMELL-8 | *(after the verdict)* **Overlay mode:** the look over the picture, a shader of the host's with a flat fallback |

## 9. The user's decisions (2026-12-19)

1. **Research first:** several candidate looks and baselines, a cross-validated ranking, a blind gallery. "I want you
   to implement multiple options and baselines, and then select the best one myself." The game's modes follow the
   verdict.
2. **The pipeline lives in `tools/smell/`,** with an environment of its own, outside every gate. Only what is trained
   enters `data/`, with its entries in `data/sources.json`.
3. **A paid multimodal language model may judge, for evaluation only,** never as a training signal; its cost is said
   before it runs.
4. **True to the nose:** strength by measured odour thresholds; a gas with no odour shows nothing; an irritant shows
   as pungency.
5. **Any compound, also one not known yet:** "we need a model which predicts the smell from some formalized
   structured representation of the molecules." A curated table is a test set and a measured value above the
   estimate, not the mechanism.
6. **Intensity and pleasantness are measured directly and read easily:** the intensity is the look's opacity; the
   pleasantness has an element of its own, "a smiley icon which could be on a continuous scale of happy/joyed to
   neutral to sad/disgusted, or a nose which is wrinkled". "The user should easily tell the intensity and the
   pleasantness, and then have the rest of the visualization to help them to identify the smell characteristics and
   descriptors visually."
7. **Few parameters:** "ideally as low as 5 dimensions (3 for color, 2 for other elements)", every look with a colour
   among its inputs; a trade between expressiveness and robustness.

## 10. What every stage keeps

- The research stages change no behaviour of the game: no digest, record or session moves.
- No dataset and no downloaded weight is committed: they are cached outside the tree, each source with its terms in
  a ledger. What ships is derived from data whose terms allow it (R-LIC-1).
- Every fitted part is fitted on training folds alone; a result is given beside its null and its interval.
- A measure that ranks candidates has a self-test: it recovers what was planted and scores a shuffle as nothing.
- A fetched value is documented and, once the game reads it, held by a gate test at its source's conditions.
- A long run goes to the runners or holds the GPU through `make gpu-study`; no session waits over five minutes for
  this machine's processors.
- In the game: what is computed ahead is computed when a table is made, never in a step; a violation is warned of,
  never refused; nothing on the screen changes at once.

## 11. Open

- **What ships.** By R-LIC-1 the shipped student is trained on rows whose terms allow it. The research may read every
  set, and reports the clean model's gap to the one trained on all of them; at the verdict the user decides whether a
  model from restricted labels is offered at all (as an optional download at most).
- **How good a prediction can be.** Pleasantness from structure reaches r of some 0.5 to 0.7 in the literature and a
  threshold a factor of about 7. E1 says what is reached here, on inorganics too, before the game shows any of it.
- **Smells the simulation never puts in the air.** Vinegar's acetic acid has no vapour, and hydrogen sulfide and
  chlorine are not species: the smell layer shows what is airborne. Those gases are the kernel's work, outside this
  track.
- **A closed vessel under the cursor:** whether its headspace is smelled is T-SMELL-6's question.
- **The judge** needs a key for its service in the environment, never in the tree.
