# Smell

The user, 2026-12-19: "I want to plan a new feature of smell visualization in the game. My goal is to develop a
pipeline where given a parametric visualization function it trains a semantic and meaningful mapping from smell space
to the parametric visualization space." In the game it has two modes that share one core mechanic:

- **Cursor mode:** the airborne compounds around the cursor are averaged (a radius of 1/20 to 1/25 of the screen's
  diagonal, scaled by the zoom) and the smell is shown on a side panel.
- **Overlay mode:** over the fully rendered picture, every smell on the screen.

**Approved as a track on 2026-12-19** (Stage 592, `docs/TDD_592_SMELL_TRACK.md`). The roadmap's track is T-SMELL
(`ROADMAP.md`), its requirements R-SMELL-1 to R-SMELL-9 (`REQUIREMENTS.md`, source U11). The user's decisions are §9.
The research came first (§2 to §7, Stages 592 to 619). **The second plan (the user, 2026-12-20) is the game's:** the
bands are the look, the game ships a table of smell rows made at build time and looks them up, smells are told apart
first, a mixture is one blended look (§8, §9). Where §3 to §7 say a model predicts every smell in the game or that a
gallery's verdict chooses the look, §9 now says otherwise. Each stage's scope is still the user's when it is taken.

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

## 8. The stages

The research (approved 2026-12-19), done:

| Label | Scope |
|---|---|
| T-SMELL-0 | This document, the roadmap's rows. **Done: Stage 592** |
| T-SMELL-1 | **Smell from structure:** `tools/smell/` and its environment, the rows and their terms, the vocabulary, the lab panel, the thresholds, the teacher and the student, the mixture's rule, S1 to S3 and E1 scored. **Done: Stage 593** |
| T-SMELL-2 | **The looks:** the GLSL contract, V0 to V7 and H0 to H3, rendered offline and on a page from one source, each parameter measured; **E0**. **Done: Stage 598** |
| T-SMELL-3 | **Mappings and ranking:** the rendered tables, M0 to M5, the cross-validation, the record and its report (Stages 602, 607); pictures drawn by gradient and **the bands**, the look the user chose (Stage 619). **Done: Stages 602, 607, 619** |
| T-SMELL-4 | **The judge and the verdict:** the gallery, the verdict's ranking and the judge built (Stage 603). The judge was never sent; **the gallery's verdict is replaced by the user's choice of the bands and their review of the lab's table** (T-SMELL-5c). **Done: Stage 603** |

The game (the second plan, approved 2026-12-20: §9):

| Label | Scope |
|---|---|
| T-SMELL-5a | **The lab's smell rows and the procedure that adds one** (Stage 637, `docs/TDD_637_SMELL_ROWS.md`): `tools/smell/lab_smells.json`, 53 compounds settled by hand; `make smell-row`, `make smell-table`; every airborne species of the game has a row. **Done: Stage 637** |
| T-SMELL-5b | **Smells told apart** (Stage 639, `docs/TDD_639_SMELL_TOLD_APART.md`): the measures D1 to D5, M1, M2, F1 to F3, P1, P2, S1, S2 (§9) in `smell/tell.py`; a mapping to the bands with a term so that looks spread as smells do; **a table of looks found with no mapping** (the user's question during the stage: each row's own numbers by gradient through the encoder, all rows together; a row added later found against the table as it stands), which tells the lab's smells apart far better than a mapping (recognised 0.81 against 0.53) and keeps the families with the term at 8: **recommended, the user's to choose** (§11); the bands' direction held; the motion in the look; pleasantness as a slow tint (a pulse every few seconds, lighter and bluer where pleasant, darker and more orange where not, by the magnitude), a face in the same colours for the cursor and their scale for the overlay; **how relatives' smells differ**, learned from the data, for a compound with no row. **Done: Stage 639** |
| T-SMELL-5b2 | **The wide table found, and a compound with no row** (Stage 654, `docs/TDD_654_SMELL_WIDE_TABLE.md`): the table kept by words (a look is its words': 519 distinct words for the 824 compounds the sources describe), found a part at a time against the rows found before it (562 looks for 867 compounds, an hour of the GPU); a sighting recognised among the 562 at 0.56, a picture its own words at 0.83, 23 pairs the same to the eye (drafts worded apart). A compound with no row: its nearest relative's own look altered by dice of its structure (0.3 of the spread; a sign of its kin, not a forecast: relatives' own looks are as far apart as strangers'), its five relatives' pleasantness and threshold. The user's choices during it: the bands grow with the zoom, sharp at every level; the motion by the host's time (§9, 18 and 19). **Done: Stage 654** |
| T-SMELL-5c | **The review page** (Stage 658, `docs/TDD_658_SMELL_REVIEW_PAGE.md`): one self-contained page, every look drawn live by **the bands as a shader** (`viz/bands.glsl`, held to the Python pictures: the first text of the game's own), its edge a pixel wide at any zoom and what is too thin to draw left out (a sighting recognised 0.88 of the time among the lab's 43 drawn so, 0.81 with the soft edge); the lab's rows with what their sources say, the wide table's 562 looks, the pairs the same to the eye, mixtures at any share, the lab's rows as if they had none, the tint's pulse and its face with their design values as sliders, a look over the game's bench at any zoom, two plumes at three standard levels; a verdict and a note a row, nothing forced, the answers saved to a file. The smell store held to its most (12 GB). **Its sign-off is the user's review:** the rows to correct, the standard level, the go for the game. **Done: Stage 658** |
| T-SMELL-5c2 | **Several starts, every source, an edge that learns its softness** (Stage 659, `docs/TDD_659_SMELL_STARTS_AND_SOURCES.md`; decisions 21 to 26): the pilots on the lab's 43 (two starts agree 0.47 in colours, 0.26 in knobs; the plain median of five loses recognition, each row from its most central start keeps it; the size and the edge move no score; an L1 price brings nothing to rest); the edge's two softnesses, a row sixteen numbers; the knobs' panel (`make smell-knobs`). Then, by the plan asked of the inbox (question 107): every row described by every permitted source and found from five starts, each row from its most central start, polished, numbers at rest by the reading between: the wide table `wide16` (578 looks: D1 0.624 against 0.562, 6 pairs the same to the eye against 23; mixtures' walks a little less in order, 0.887) and the lab's `lab16` (D1 0.942). **Done: Stage 659** |
| T-SMELL-5d | **The data and the reader** (Stage 684, `docs/TDD_684_SMELL_TABLE.md`): `data/smell/table.json`, a file beside the game under CC BY-NC 4.0 and not in the binary (decisions 29, 33); the composed words of every described compound; its numbers by column under their sources in `data/sources.json`; `lab/smells.hpp` reads it strictly, `chem_tool smell` shows it; ctest `smell_rows`: a species that can be in the air without a row fails with the command to run. The copied labels taken out of the records. **Done: Stage 684** |
| T-SMELL-5e | **A look for a compound with no row, worked out in the game** (after T-PACK-1: a pack's species are what has none; below, "What T-SMELL-5e takes"). Until it lands such a species says it has no smell row and shows no smell. **Open** |
| T-SMELL-6 | **The smell at a point** (waits for the plumes' reader: decision 32)**:** each gas's mole fraction at a bench position and over a disc (the room's cell, the plumes), the mixture's rule, the mapping, the strength shown; `lab/smell.hpp`; the invariants (a neutral room untouched, a mixture without a jump, the rule kept). **Done (Stage 813**, `docs/TDD_813_SMELL_AT_A_POINT.md`: the plumes' reader `lab/gas_share.hpp` built here, with q395's A in all three: a weak mouth's gas spread in a still room's eddies, a pool counted, the gas at the mouth's height; the rule ported with a parity test; `SM-R1`, `SM-N1`, `SM-M1` to `SM-M3`)** |
| T-SMELL-7 | **Cursor mode:** the disc under the cursor, a side panel with the bands' glyph under its pleasantness' tint, the face in the scale's colour, **its top words written beside the glyph itself** (decision 31), its level in words; a guess or a borrowed smell said as one; the screen reader and the keyboard; a still version. **In progress: Stage 1495** (session Torch, `docs/TDD_1495_SMELL_CURSOR.md`) |
| T-SMELL-8 | **Overlay mode:** the bands as a field over the picture, a shader of the host's with a flat fallback, sharp at any zoom (an edge a pixel wide by the field's slope; decision 18) and moving by the host's time (19); opacity nothing to a half by the strength shown; the pleasantness' tint pulsing over it and the scale with its faces as the legend; with nothing to show, nothing drawn. **Open** |

**What T-SMELL-5e takes** (written for a session that did not do this track). The rule is chosen, scored and written in
Python; the stage is its twin in the tables layer (`native/tables`, beside the estimators), worked out when a table set is
made and never in a step.

1. *The structure's features*: `tools/smell/smell/features.py`. A heavy-atom graph (`graph.py`: what
   `chemdata::Molecule` holds); `atom_marks`, then `neighbourhoods` to the shape's radius, each hashed by `fnv` (64-bit
   FNV-1a over integers) into buckets of counts. Integers only, so C++ gives the same to the bit.
2. *How alike*: `relatives.likeness`: each bucket's lesser count summed, over each bucket's greater summed.
3. *Whether it has a relative*: its nearest row is `FLOOR` = 0.45 alike or more (decision 20); under that, no smell row.
4. *Its look*: the nearest row's own sixteen numbers, before their sigmoid and over the rows' spread (`units`), plus 0.3
   (`ALTERED`) of the spread learned at that likeness (`fit(k=1, shift=False)`: six bins of likeness, `EDGES`, a straight
   line between their middles; the numbers to ship are its `spread`, bins by sixteen, and the rows' mean and spread),
   times `dice(key_of(smiles), 16)`: a 64-bit mix seeded by the structure's spelling. A number at rest in the relative
   stays at rest (`shipped.relatives_look`).
5. *Its pleasantness and threshold*: its five nearest rows', weighted by likeness to the power 4, no dice (a threshold in
   the logarithm).
6. *Its words*: none; it says "like" its nearest row.
7. *Held to the Python* by a parity test: some twenty structures with their features, nearest row, likeness, dice and look
   written by `tools/smell` into the test's data, equal to the bit for 1 to 3 and to 1e-6 for 4 and 5 (`chem::portable`
   for the sigmoid and the logarithm). The hashing already has fixed values in `tools/smell/tests/`.
8. *What it needs shipped beside the table*: every row's hashed neighbourhoods, or their making at load from its `smiles`
   (the file carries every row's, for this).

**Where the track stands, for the next session** (2026-12-22; the smell session closed after Stages 659 and 684).

- *Next*, in order: T-SMELL-6 (the smell at a point; waits for the plumes' reader, decision 32), T-SMELL-7 (cursor
  mode, its words beside the glyph, decision 31; the card's place on the new screen agreed with the screen session),
  T-SMELL-8 (overlay mode); T-SMELL-5e after T-PACK-1. The plan they follow: §8 and the decisions below (§9).
- *The research environment*: `make smell-env` (the virtualenv), `make smell-fetch` (the sources, held to their
  hashes), `make smell-check` (the pipeline's tests). Everything outside the tree is under
  `~/Library/Caches/chem-game-v2/smell/`: `data/` (5.9 GB, the fetched sources and weights: fetched again by `make
  smell-fetch`), `made/` (1.4 GB, what the pipeline made), `venv/` (1.1 GB, made again by `make smell-env`).
- *Keep*: `made/learned/table_wide16.npz` and `table_lab16.npz`, the tables `data/smell/table.json` is baked from (about
  six hours of the GPU: a row added later is found against them as they stand), and `table_lab_m5a_p.npz` (the lab's
  before its numbers were put at rest).
- *May be deleted*: every other kept table under `made/learned/` (the starts `wide_s0` to `wide_s4`, their middle and
  polish, the pilots' `lab_*`); `made/embedded`, `e1`, `inputs`, `texts`, `rank`, `dream`, `openpom`, `surrogate`
  (each made again by its command, from the fetched data); `build/smell/` in any worktree (sheets and pages).
- *Lists for a person*, not changed by any rule: the eight compounds on which Mayhew's classes disagree, the 25 called
  odourless by PubChem with words elsewhere (TDD 659, 9.1).
- *To tighten before the game draws*: the shader's edge against the Python picture (`viz/bands.glsl`, the tolerance in
  `tests/test_edge.py`).

## 9. The user's decisions

Of 2026-12-19, standing:

1. **The pipeline lives in `tools/smell/`,** with an environment of its own, outside every gate. Only what is made
   by it enters `data/`, with its entries in `data/sources.json`.
2. **A paid multimodal language model may judge, for evaluation only,** never as a training signal; its cost is said
   before it runs. (Not sent, and not planned now.)
3. **True to the nose:** strength by measured odour thresholds; a gas with no odour shows nothing; an irritant shows
   as pungency.
4. **Intensity and pleasantness are read easily:** the intensity is the look's opacity; the pleasantness has an
   element of its own. "The user should easily tell the intensity and the pleasantness, and then have the rest of
   the visualization to help them to identify the smell characteristics and descriptors visually."
5. **Few parameters,** a colour among them.

Of 2026-12-20 (the second plan), which replace "research first, then a verdict from a gallery" and "a model predicts
every smell":

6. **The bands are the look** (Stage 619: "I really like these! I think this might be the winner!"). No comparison
   gallery; the user reviews the lab's table of looks.
7. **Cheap at run time:** "a solution which will run efficiently and quickly on a consumer computer (potentially web
   with wasm) without taking too much compute. The goal here is to make sure smells for the vast majority of
   resonable lab cases is visualized." So **the game ships a table, not a model**: every documented compound's row
   is made at build time and looked up. A curated table is the first source, where it was "a test set and a
   measured value above the estimate" before.
8. **Telling smells apart comes first:** "The most important thing is for the player to be able to distinguish
   different smells, it's less important to be able to predict the descriptors from the visuals, but I still want
   to take our best shot at that." Alike smells may look alike: looks follow the smell, nothing is pushed apart.
9. **Mixtures are one blended look,** by the mixture's rule (§3).
10. **The smells that must be there:** hydrogen sulfide, thiols, amines (triethylamine, pyridine, cadaverine),
    butyric acid, ammonia; acetic acid, chlorine, bromine, acetone, diethyl ether, formaldehyde; the esters (isoamyl
    acetate, ethyl acetate, methyl salicylate), benzaldehyde, hydrogen cyanide, limonene and carvone, whose mirror
    images smell differently.
11. **A neutral room shows nothing:** "the intensity is 0 and the opacity should be 0 as well, making the smell
    layer fully transparent, changing nothing about the lab visuals."
12. **Smells are always as they are:** the nose giving out is not simulated. The strength shown is "like the frame
    brightness, normalized to the max value if it's above a standard room smell threshold".
13. **A compound with no row takes its relatives' smell, altered:** "a noisy alteration of the similar molecule,
    sharing some of the parameters, but different on others, so the resemblence is obvious, but they are not the
    same. Learn the ways in which similar molecules vary in smells from the data."
14. **Adding a compound's smell is one standard procedure:** "the process of adding it should be streamlined to be
    very obvious, even if it might require research and finding smell info resources which might not exist"
    (Stage 637: `docs/WORKFLOW.md`, "A compound's smell").
15. **Pleasantness is a slow tint, a face and a scale** (the user, 2026-12-20, Stage 639, in place of an icon in
    the look, a flower or a fly, which was built and which the user dropped): "a slow blinking every couple of
    seconds opacity ... tint ... and an emoji with the same color is displayed in the cursor mode, and in screen
    mode it's a scale of the colors correlated to the emojis ... This way things look good, but occasionally we get
    a visual reminder of the pleasentness"; the two colours "any couple ... make sure the brightness is also a part
    of it": a burnt orange where unpleasant (the user's "bright brown (dark orange)") and a light sky blue where
    pleasant, darker against lighter, so every eye reads which way a pulse goes. "In the peak of the tint flash, I
    want the icon to flash as well, coming from invisible to visible and back again, reaching full opacity for a
    moment": the face, over the look. In addition to the motion (16).
    The first plan's faces and noses in the look, H1 to H3, stay dropped.
16. **The look moves, simply:** "shifting the bands in their two directions".
17. **The table of looks is found directly, with no mapping** (the user, 2026-12-21, at Stage 639's sign-off): each
    row's fifteen numbers found through the encoder, the spreading term at 8, the bands' direction held.
18. **The look is sharp at any zoom** (the user, 2026-12-21): "currently the animation is rendered with pixels at a
    very specific scale. In game on the full screen mode it should support any zoom scale, and have anti-aliasing
    or something to make sure it's not pixelated. Perhaps signed distance fields is the correct solution here?"
    The bands are a formula of the place, a field cut at a level, which is what a distance field is without a
    texture of one: the shader makes an edge one pixel wide by the field's own slope on the screen, at any zoom;
    where a band would be under two pixels wide the pattern fades to its mean colour (no shimmer far out). The
    pattern is held to the bench (it does not swim under a pan) and, **the user's choice of two shown on a strip
    (Stage 654, 2026-12-21): "I like the second option, of bands growing with the zoom, sharp at every level"**:
    the bands grow and shrink with the zoom as everything on the bench does. Not taken: their size on the screen
    kept by the doubling nearest the zoom (the same character at every zoom), and the two doublings mixed (a third
    pattern between doublings). The cursor's glyph is drawn at its panel's own size whatever the zoom.
19. **The smell's motion goes by the host's time** (the user, 2026-12-21): "smell animations should always fit the
    host time, and not be affected by the speedup or slowdown of the lab, they are independent from the rest of
    the animations." The bands' drift, the tint's pulse and the face's flash, and the easing of the strength shown,
    go by the host's seconds: a lab run a hundred times as fast does not strobe, and a paused one still shows its
    smells moving. The lab reads no clock: the host hands its seconds in (a test its own), and the smell's layer is
    in no record's digest.
20. **A compound with no row, by the rule Stage 654 measured** (the user, 2026-12-21, through the inbox, after the
    look given, its own and its relative's were explained: "I approved of the smells logics, proceed with
    recommendations"): its nearest relative's own look, altered by **0.3** of the spread between relatives'
    looks; no relative under a likeness of **0.45** (it then goes by its groups); its pleasantness and its
    threshold its five nearest relatives', **with no dice** (in place of the plan's "with the learned spread").
21. **The fragrance data is allowed** (the user, 2026-12-21, through the inbox): "I approve of using the
    non-commercial fragrance data. It falls under fair use, and we're not selling this game anyway." GoodScents'
    and Leffingwell's labels (OpenPOM's merged set: 4,983 molecules, 138 labels) and Dravnieks' profiles may go
    into rows and into training, not only be shown for reference. The terms as they stand (`docs/DATA_SOURCES.md`):
    Leffingwell CC BY-NC, GoodScents and Dravnieks with none stated. The reason is the game's not being sold:
    selling it reopens the decision. A row says which source each of its words came from.
22. **A compound is described by every permitted source together** (the user, 2026-12-21, through the inbox: "go
    with your recommendation"). The words came mostly from PubChem's hazard and food statements, which say little
    of the experience (618 of the 824 wide rows have no word of experience, and the pairs the eye cannot tell
    apart are alike smells worded apart). The next stage: PubChem's statements, the fragrance labels, Keller's 19
    descriptors and Dravnieks' profiles together, each weighted by how far it can be trusted; a look found against
    all of a compound's descriptions at once, not one wording; where sources agree a row says so. Measured against
    today's table: recognition, the words read, the pairs the same to the eye, kin.
23. **A look is found from several random starts, and is their L1 centroid** (the user's design, 2026-12-21,
    through the inbox): each table found from several starts at once, a row's numbers the point that minimises
    the summed L1 distance to the starts' (the coordinate-wise median), so that a start gone astray is ignored.
    To handle: circular parameters and parts that can be exchanged are aligned between starts first; the median
    of several optima need not be one, so it is scored again and polished from there where it scores worse; the
    cost said in hours. The number of starts by what the spread between starts says. The plan is asked of the
    inbox before it is built.
24. **The review page approved, its defaults taken** (the user, 2026-12-21, inbox request 101: "The defaults are
    good, approved the review page."): the standard room smell level 0.33; the pulse and the drift as designed;
    the edge a pixel wide; the go for the game stages (T-SMELL-5d to 8). No row called wrong. Asked with it: a
    small test of the edge's width as a number the finding learns (a pixel today), taken only if the gain is
    clear.
25. **Every number of the look is kept, the edge's two with them** (the user, 2026-12-21, in the smell session,
    after the sheets and the knobs' panel of Stage 659: "I really like the expressivity of all parameters,
    including edge parameters, so I say we keep all of them by default, but if you have any new information that
    might change my decision let me know"; after the sheet of a table that learned them: "I approve of the
    learned soft edge parameters"). So a row is sixteen numbers: the two colours (six), the eight free knobs (the
    direction held) and **the edge's two softnesses**, each a width added to the pixel's, in the field's own
    units (so they grow with the bands and the edge is never under the pixel): one **set before the morph**
    (wider where the bands are stretched: the user's idea, "before the morph could mean that after the morph the
    edge width is variable in a single image") and one **laid on after it** (as wide everywhere). Two knobs that
    each do something whatever the other is, not a softness and its balance (the user: "one is not gated behind
    the other ... so we always have a training signal"). The ablation (Stage 659) is reported, and decides
    nothing by itself.
26. **A number with no part to play comes to rest at nothing** (the user, 2026-12-21: "perhaps we should add L1
    normalization on the parameter space, such that parameters are encouraged to be zeroed out if they have no
    important role to play"): the finding pays for each number of the form that has a nothing by how far
    it is from it (a swirl, a swing, a breakup, a roughness, a softness of none); the colours pay nothing (the
    user: "Don't apply the normalization on colors, only on shape knobs"). Its weight by measure
    (Stage 659): what it costs the telling apart, how many numbers it brings to nothing, and whether starts then
    agree.
    **Measured** (Stage 659's TDD, section 7; two starts a weight): up to 0.3 it brings no number to nothing,
    two starts agree no more than without it, and recognition moves within what two starts differ by; at 1 and 3
    it removes the softness first (decision 25's). Proposed to the inbox with the stage's plan: left out, the
    handle (`L1=`) kept.
27. **Stage 659's plan answered** (the user, 2026-12-21, inbox question 107): **five starts, each row from its
    most central start** (the row-wise L1 medoid: the point of least summed L1 distance held to what a finding
    made; the plain median measured worse), **a short polish of all rows together, checked by two such tables
    from ten starts**. **The L1 price stays in**, small, and with it a rule: "When values can be zeroed out
    without losing performance or changing a lot visually, I want to do it. We can also try a simple rule of
    zeroing if the visual change and performance change are small enough." So a number of the form is put at
    exactly its nothing in a row where the look changes by less than a stated just-noticeable amount and the
    recognition by less than a stated margin, measured per number and reported (`make smell-rest`). One prompt of
    every source's words against a weighting: between the user and the smell session (measured: TDD 659 section
    8). **Not decided**: reading an "X-like" comparison by X's own row, and further fragrance datasets (asked of
    the user before either is used).
28. **The description's form, and what fills the hole** (the user, 2026-12-21, in the smell session: "Perhaps the
    right thing to do is to have a single prompt with all descriptions from each of the sources at the same
    time"; then, of the recommendations measured from it, "Approved, proceed with your recommendations"): **one
    prompt of the six words most said, each source by its trust** (every word in one prompt measured worse and
    made different smells alike); **a compound compared to a chemical** ("amine-like", "odour of chlorine")
    **takes that chemical's own row's words** where no source says a word of experience, and says so; no further
    fragrance datasets now (they describe what is described already), Mayhew 2022 (smells or not) as a check on
    the odourless rows; the zeroing rule by its strict reading (a number at rest where under 2% of the look's
    pixels change noticeably); the L1 price at 0.1. **The zeroing rule's reading, changed the same day on what
    was measured** (the user, in the smell session, of the recommendation: "Approved, proceed with your
    recommendations"): decided row by row by the finder's own encoder and scored by SigLIP 2 on ten seeds of
    sightings, the strict reading costs recognition (-0.012 ± 0.005: a softness no eye sees still tells an
    encoder something) and putting the form's numbers at rest where the look stays the same in kind gains it
    (+0.020 ± 0.005). So: **a softness goes to nothing only where under 2% of the pixels change; curl, wiggle,
    breakup and roughness where the look stays the same in kind; a row's switch kept only where it loses no
    sighting** (`make smell-rest LOOSE='curl,wiggle,breakup,rough'`; the stage's TDD, 9.3 and 9.4).
29. **The shipped smell table's licence** (the user, 2026-12-21, relayed by the inbox): the code is MIT, the
    game's data CC BY 4.0, and **the smell table ships as its own part under CC BY-NC 4.0**, because its labels
    come from Leffingwell's CC BY-NC set. So the table lives in files of its own, apart from the CC BY data (a
    directory of its own with its licence and its credits; not rows inside a CC BY file), and step 4's reader
    takes it as a part that can be left out. The licence stage is the packs session's; it asks where the table
    lives. Nothing of the finding or of the research cache changes.
    **Decided by the inbox the same day** (on the user's behalf): the table is `data/smell/`, with its own
    licence file and credits, and it is **not compiled into the binary**: loaded as a file beside the game
    (as Stage 478's tables are loaded in play), a part that can be left out; a build without it shows no smell,
    as a neutral room does. That keeps the CC BY-NC part apart from the MIT program and fits its becoming a
    pack at T-PACK-1. The credits say plainly that GoodScents and Dravnieks state no terms, so CC BY-NC covers
    only what can be licensed. (The second plan's step 4 said "embedded as `data/colour_names.json` is": this
    replaces it.)
30. **What the research records quote** (the inbox, 2026-12-21, on the audit in `tools/smell/TERMS.md`): the
    terms are marked now; **the next smell stage strips the label lists** from `bench/smell/panel.json` (`said`),
    `bench/smell/dream.json` (`asked`) and `docs/TDD_593_SMELL_FROM_STRUCTURE.md`'s examples, keeping the scores
    and saying in each record what was removed and how it is made again from the cache. History stays as it is
    (rewriting it would be the user's own decision). In the same stage: the terms of Leffingwell's chirality
    pages read, and the four quotations in `lab_smells.json` cited without quoting if they do not allow it; and
    the 17 single words in 12 rows that no quoted source says each given a source, or marked as the author's
    judgement informed by the labels.
31. **Cursor mode says the smell in words, beside the look** (the user, 2026-12-21, through the inbox; "more" read
    as "mode"): "A smell visualization should have the top descriptor words written beside the visualization in
    cursor more, to give more info to the player about the smell itself. Also, this should be considered in terms
    of accessibility." So in T-SMELL-7 the top words are part of the visualization, beside the glyph, not only in
    a panel. For accessibility: a readable size and contrast over any background; the same words to the screen
    reader and reachable by keyboard; nothing said by colour or by movement alone (a still version for a player
    who turns motion off). A borrowed smell ("like X": `described.likened`) says so in its words. The words shown
    come from `data/smell/`, under its own licence (decision 29). Where the words stand on the screen is agreed
    with the session redoing the screen and the HUD; the plumes step 6 reads are the burners session's design.
    **Where it stands, proposed by that session (2026-12-21) and not settled until the user picks a layout from
    its mock-ups**: a card that follows the cursor (the glyph, the words, the strength), flipped to the cursor's
    other side near an edge; a docked corner as the still, keyboard-reached form; the one text style and backing
    all words over the scene will use; eased in and out; the words in the semantic tree. T-SMELL-7's sketch
    waits for that choice.
32. **The concentration at a point is read, not derived** (agreed with the burners session, 2026-12-21): the
    plume design brings one reader, the share of a mouth's gas at a bench point (and its mean over a disc), each
    gas there the room's fraction plus that share of the mouth's excess, for every gas whether it is seen or
    not. T-SMELL-6 reads it and derives nothing from `cloud::Rise`, which would go wrong: `rise_of` counts only
    gases that condense or absorb light (a colourless smelly gas has no plume), a sinking plume is not drawn,
    `share_at` is the axis's share of the mixture with a heater's burnt gas, and `radius_at` is the speed's
    radius, not the gas's. Asked of it: the mean plume (no puffs: a reading does not flicker); plumes that
    overlap add their excesses, kept within 0 and 1; continuous in place and time; exactly the room's where no
    mouth reaches (N1); portable arithmetic, no allocation, cheap on the overlay's coarse grid.

33. **The composed words ship for every described compound** (the user, 2026-12-21, through the inbox, of whether words
    that rest on the fragrance labels may be in a public repository: "Publish them"): up to six words a row, chosen by
    this project from every source together; the raw sets and any source's own list stay out; the credits name each
    source and say plainly that GoodScents and Dravnieks state no terms. Where a compound has no words the cursor says
    so. **The relatives' rule in the game is split off** as T-SMELL-5e, after T-PACK-1. **Haz-Map is left out** (its terms
    could not be read): no number of its ships.
34. **This track pauses after Stage 684** (the user, 2026-12-21, through the inbox: ten sessions to seven). T-SMELL-6 waits
    for the plumes' reader (decision 32), T-SMELL-7 for the user's pick of the screen's layout (31), T-SMELL-5e for
    T-PACK-1.

**What "works" means (the second plan's measures),** scored on held-out smells by an encoder that took no part in
training, and on the lab's rows as a set: D1 each lab smell recognised among the others; D2 no two different smells
under a just-noticeable distance; D3 looking different tracks smelling different; D4 the same under simulated
colour-blindness; D5 the look's range in use; M1 a mixture between its parts; M2 without a jump; M3 the rule kept
(an odourless gas changes nothing); N1 a neutral room untouched to the bit; N2 the strength shown as the brightness
is; F1 a relative's look resembles the truth; F2 it is altered as relatives really differ; F3 the same every time;
P1 pleasantness read at a glance; P2 the tint and the motion cost no telling apart; S1 pictures say their words
(second); S2 the user's three groups separate; C1 the cost (the table under 300 KB, the native work under 0.3 ms a
frame).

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

- **A table found with no mapping** (Stage 639; decided by the user at that stage's sign-off, 2026-12-21, inbox
  request 77: the table ships, the term at 8, the bands' direction held). The game holds fifteen numbers a row and
  no weights, nothing is trained when a compound is added, and a mixture's numbers are its parts' blended. Under
  it (Stage 654): the wide table is found, kept by words; a compound with no row takes its nearest relative's own
  look, altered (a sign of its kin: on a table found this way relatives' looks are no nearer than strangers').
  The strength of the alteration (0.3), the likeness under which a compound has no relative (0.45) and no dice on
  a threshold are the user's (§9, 20). Open, for the user's review: the wide rows' drafted words (no person has
  read them: what a draft says wrongly its look says too), and with them the pairs the eye cannot tell apart.
- **The standard room smell level** is 0.33 (the user's review, §9, 24); the gain's time constants are design
  values, set with the overlay.
- **What ships.** The rows' sources that may ship (PubChem's hazard statements, measured thresholds as facts) are
  the table's, and since the user's decision of 2026-12-21 (§9, 21) the fragrance labels and Dravnieks' profiles
  with them, while the game is not sold. The question of numbers trained with those labels is closed by it.
- **Smells the simulation never puts in the air.** Most of the user's list are not species of the game yet
  (hydrogen sulfide, chlorine, the esters): their rows wait for their species. Those are the kernel's work, outside
  this track.
- **A closed vessel under the cursor:** whether its headspace is smelled is T-SMELL-7's question.
- **A share of people cannot smell hydrogen cyanide:** a note in its row; no per-player setting is planned.
- **Irritation without odour** (carbon dioxide, very strong): no row carries it yet.
