# TDD 593: a smell from a structure (Stage 593)

T-SMELL-1 of `docs/roadmap/SMELL.md` (R-SMELL-1, R-SMELL-2): the research pipeline's ground, the rows, the models that
predict a compound's smell from its structure, the mixture's rule, and E1, the measure of how well a smell is
predicted. Everything is in `tools/smell/`, outside every gate; the game reads nothing of it and no digest, record or
session moves.

The user (2026-12-19): "I want a mechanism which would work for any chemical compound, even future ones which we
don't know yet. This means we need a model which predicts the smell from some formalized structured representation
of the molecules." And: "I want it to measure intensity and pleasentness directly if possible."

## 1. What was built

| Part | Where | What |
|---|---|---|
| The environment | `make smell-env`, `tools/smell/requirements.txt` | An interpreter of its own (uv, Python 3.12) in the cache every worktree shares; pinned; wheels only |
| The ledger | `tools/smell/sources.json`, `smell/cache.py`, `make smell-fetch` | Each source's address, terms, whether what derives from it may ship, and each file's SHA-256 as first read. Nothing fetched is committed. Downloads use the machine's own Python and a generic client name |
| The rows | `smell/datasets.py`, `smell/pubchem.py`, `smell/inputs.py` | Five sets joined on a canonical structure (stereo dropped): 6,747 molecules (§2) |
| The student's features | `smell/graph.py`, `smell/features.py` | What the tables layer can count from a `chemdata::Molecule`: 26 counts and 768 hashed neighbourhoods (radius 0 to 2), by integer arithmetic (FNV-1a) |
| The models | `smell/models.py` | The null, forests, a multi-task network, a network with trees, a network taught by trees (§3) |
| E1 | `smell/e1.py`, `smell/folds.py`, `make smell-e1`, `bench/smell/e1.json` | Each model on each split (§4) |
| The lab panel | `tools/smell/panel.json`, `smell/panel.py`, `bench/smell/panel.json` | The game's 13 gases and 29 smells a laboratory knows, each read by a model that never saw any of them (§5) |
| The words | `smell/words.py` | The rows' own vocabulary (210 phrases at least three molecules share), each a point of the character's space |
| The mixture's rule | `smell/mixture.py`, `smell/psycho_fit.py` | A mixture's smell point; intensity's growth fitted (§6) |
| Mixtures rated alike | `smell/mixtures.py`, `smell/predict.py`, `bench/smell/mixtures.json` | Snitz 2013's pairs against each smell space (§7) |
| The runners | `tools/smell/remote.sh`, `make smell-remote`, `make smell-take` | A run of over five minutes goes to GitHub's runners; its folds' predictions come back, held to the same rows and folds (§8) |
| OpenPOM | `tools/smell/openpom_remote.sh`, `openpom_embed.py`, `make smell-openpom` | The published ensemble asked on a runner (§9) |
| Tests | `tools/smell/tests/`, `make smell-check` | 142: the mixture rule's invariants, the features against hand-counted molecules, the hazard statements' reading, the rows |

## 2. The rows

| Set | Molecules | What is read | Terms; may what derives from it ship? |
|---|---|---|---|
| GS-LF (OpenPOM's file) | 4,983 | 138 descriptors, 0 or 1 | Leffingwell CC BY-NC, a scrape of GoodScents: **no** |
| Keller & Vosshall 2016 | 476 | Intensity, pleasantness, familiarity, 19 descriptors, "I smell something", each the mean of 55 people at two dilutions | Article CC BY 4.0, data CC0: yes |
| Dravnieks 1985 | 138 | 146 descriptors' applicability | None stated: **no** until read |
| Abraham et al. 2012 | 266 | Detection thresholds, ppm (193 of them Nagata's) | Facts; none stated |
| PubChem, "Odor" | 2,167 | The Hazardous Substances Data Bank's statements: words, "odourless", irritant words | US National Library of Medicine |
| PubChem, "Odor Threshold" | 452 | Thresholds in air, parsed to ppm | The same |
| Snitz et al. 2013 | 86 | 360 rated pairs of mixtures | CC BY |

- **Why the hazard data.** A student fitted on the fragrance rows alone, asked about the lab's gases, said sulfur
  dioxide is "ethereal, sweet, fruity" and gave carbon dioxide a smell: no row of its training was inorganic and none
  said "no odour". The plan had NIOSH's guide for this, some 600 rows each reviewed by hand. PubChem's annotations
  hold the databank that cites NIOSH among others, 2,167 molecules, so they are read by rules instead
  (`smell/pubchem.py`, 31 tests), and the reading's agreement is measured: over the 155 thresholds shared with
  Abraham's, r 0.71, the hazard data 0.93 log units higher in the mean. So the two threshold scales are two targets,
  not one.
- **Targets**, one row a molecule, empty where a molecule has none: `labels` (138), `flags` (odourless, irritant),
  `scalars` (pleasantness in [-1, 1]; log threshold, Abraham's; log threshold, the hazard data's; the sign the hazard
  words give), `character` (below).
- **The character is what the smell is like.** A molecule's description (GS-LF's labels joined, the hazard
  statements cleaned) is embedded by a fixed sentence model (all-MiniLM-L6-v2, Apache-2.0, pinned by hash): 384
  numbers, 5,691 molecules described. The words for how strong ("faint", "powerful") and how pleasant ("unpleasant",
  "agreeable") are taken out first: those are channels of their own (`SMELL.md` §3), and left in they were the
  nearest words of every inorganic gas. This is S3 of `SMELL.md` §4.
- **Confirmed at their sources** (`SMELL.md` §2.4, rewritten): Nagata's thresholds for the panel's gases, Lapid et
  al.'s rule for a mixture's pleasantness, Keller's terms and counts, the pungency thresholds' distance above the
  odour thresholds, Abraham's units and fit. Dravnieks' counts rest on a secondary source (ASTM's page refuses
  reading).

## 3. The models

- **`null`**: each target's training mean.
- **`forest`** (the clean teacher): random forests on RDKit's 217 descriptors and Morgan counts, which the game does
  not compute.
- **`student`**: a multi-task network (256, 128; 254,000 weights) on the student's features: one trunk, a head a
  target, each row teaching whatever targets it has.
- **`student_trees`**: the same network for the words and the character, forests on the same features for the flags
  and scalars.
- **`student_taught`**: the network alone; a row with no flag or scalar takes the forests' reading of it.
- **`student_small`** (128), **`formula`**, **`formula_trees`**: a smaller network; the tier for a species with no
  structure, on what a formula gives (19 counts).

**The finding that set the student's design.** The network alone trailed the teacher on the targets few rows have
(odourless AUROC 0.88 against 0.96; threshold error 1.21 log units against 0.95). The teacher's features were not
the reason: forests on the student's own features reach 0.95 and 1.03. So the student takes trees for those targets.
A tree is comparisons alone, which the tables layer runs with no libm.

**Tried and dropped**, each measured on the grouped and the small split:

| Tried | Result |
|---|---|
| Electronegativity features (a bond's polarity, the mean, a noble gas) for the small molecules | Within the seeds' spread (odourless 0.765 to 0.772; pleasantness worse) |
| RDKit's physical descriptors added to the network (29: TPSA, logP, refractivity, connectivity, charges) | Odourless 0.88 to 0.90, threshold error 1.21 to 1.16: a tenth of the gap to the forests |
| Pleasantness read from a description's words as a weaker label for the 5,000 molecules never rated | The words predict the rating (r 0.54 held out) but the student gained nothing clear (r 0.58 to 0.61 at one weight, 0.57 at another) |
| A separate network on RDKit's features as a second teacher | Under the forests on every target; left out |

## 4. E1: is a smell predicted from a structure?

`bench/smell/e1.json`, each model on each split, every fitted part fitted on the training rows alone. AUROC is
macro over the descriptors with at least five of each kind among the test rows; a threshold's error is the root mean
square in log10 units (1.0 is a factor of ten); "in the nearest tenth" is how often a molecule's own description is
among the tenth of the test rows' descriptions nearest its predicted character (chance 0.10).

**Grouped folds** (five; near copies of a molecule in one fold: Butina clusters at Tanimoto 0.6). The honest split.
Mean ± the folds' spread. A fold tests some 1,330 molecules for odourless, 1,140 descriptions, 95 pleasantness
ratings, 53 thresholds.

| Model | Words, AUROC | Odourless, AUROC | Irritant, AUROC | Pleasantness, r | Hedonic sign, AUROC | Threshold, r | Threshold, error | Hazard threshold, error | Description in the nearest tenth |
|---|---|---|---|---|---|---|---|---|---|
| `null` | 0.50 ± 0.00 | 0.50 ± 0.00 | 0.50 ± 0.00 | — | 0.50 ± 0.00 | — | 1.58 ± 0.11 | 1.64 ± 0.12 | 0.10 ± 0.00 |
| `student` | 0.80 ± 0.01 | 0.89 ± 0.01 | 0.75 ± 0.05 | 0.57 ± 0.04 | 0.74 ± 0.05 | 0.68 ± 0.07 | 1.16 ± 0.15 | 1.69 ± 0.07 | 0.58 ± 0.02 |
| `student_trees` | 0.80 ± 0.01 | 0.95 ± 0.00 | 0.78 ± 0.03 | 0.61 ± 0.06 | 0.79 ± 0.07 | 0.78 ± 0.03 | 1.02 ± 0.11 | 1.46 ± 0.11 | 0.58 ± 0.02 |
| `student_taught` | 0.81 ± 0.01 | 0.89 ± 0.02 | 0.76 ± 0.06 | 0.62 ± 0.06 | 0.78 ± 0.07 | 0.79 ± 0.03 | 1.03 ± 0.11 | 1.46 ± 0.09 | 0.59 ± 0.02 |
| `student_small` | 0.80 ± 0.01 | 0.89 ± 0.01 | 0.75 ± 0.05 | 0.50 ± 0.03 | 0.72 ± 0.06 | 0.64 ± 0.04 | 1.27 ± 0.11 | 1.86 ± 0.10 | 0.57 ± 0.02 |
| `formula` | 0.78 ± 0.01 | 0.93 ± 0.01 | 0.76 ± 0.03 | 0.48 ± 0.06 | 0.78 ± 0.08 | 0.66 ± 0.07 | 1.19 ± 0.11 | 1.44 ± 0.12 | 0.42 ± 0.03 |
| `formula_trees` | 0.78 ± 0.01 | 0.94 ± 0.01 | 0.75 ± 0.03 | 0.42 ± 0.08 | 0.77 ± 0.05 | 0.62 ± 0.09 | 1.24 ± 0.13 | 1.47 ± 0.10 | 0.42 ± 0.03 |
| `forest` | 0.85 ± 0.01 | 0.96 ± 0.00 | 0.78 ± 0.03 | 0.61 ± 0.07 | 0.80 ± 0.06 | 0.81 ± 0.02 | 0.95 ± 0.09 | 1.43 ± 0.09 | 0.62 ± 0.02 |

**Small or inorganic** (every molecule with no carbon or at most four heavy atoms held out at once, some 440 of them:
what a compound unlike a fragrance gets). One fit; 13 pleasantness ratings and 39 thresholds, so those two columns
are rough.

| Model | Words, AUROC | Odourless, AUROC | Irritant, AUROC | Pleasantness, r | Hedonic sign, AUROC | Threshold, r | Threshold, error | Hazard threshold, error | Description in the nearest tenth |
|---|---|---|---|---|---|---|---|---|---|
| `null` | 0.50 | 0.50 | 0.50 | — | 0.50 | — | 2.08 | 1.87 | 0.10 |
| `student` | 0.89 | 0.73 | 0.62 | 0.15 | 0.70 | 0.73 | 1.44 | 1.96 | 0.29 |
| `student_trees` | 0.89 | 0.86 | 0.65 | 0.31 | 0.59 | 0.82 | 1.31 | 1.50 | 0.29 |
| `student_taught` | 0.86 | 0.71 | 0.62 | 0.53 | 0.64 | 0.77 | 1.32 | 1.55 | 0.27 |
| `student_small` | 0.88 | 0.77 | 0.63 | 0.38 | 0.64 | 0.65 | 1.53 | 2.15 | 0.27 |
| `formula` | 0.91 | 0.84 | 0.64 | 0.12 | 0.71 | 0.70 | 1.44 | 1.74 | 0.35 |
| `formula_trees` | 0.91 | 0.87 | 0.60 | -0.20 | 0.69 | 0.66 | 1.59 | 1.57 | 0.35 |
| `forest` | 0.88 | 0.86 | 0.73 | 0.55 | 0.43 | 0.84 | 1.14 | 1.51 | 0.22 |

**Random folds** (only to set beside published numbers, which are made this way): `student_trees` words 0.83,
odourless 0.96, pleasantness r 0.63, threshold error 1.02; `forest` 0.86, 0.96, 0.65, 0.93. The whole table is in
the record.

What it says:

- **The student with trees is within the teacher's reach on everything but the words:** odourless 0.95 against
  0.96, pleasantness 0.61 against 0.61, threshold error 1.02 against 0.95; the words 0.80 against 0.85.
- **Against what is published:** OpenPOM reports 0.89 for the words on a random split of GS-LF (the forests here
  0.86, the student 0.83); Abraham's own equation fits its thresholds to 0.82 log units, in
  sample (here 0.93 to 1.02 held out); pleasantness from structure reaches r of 0.5 to 0.7 in the literature (here
  0.61).
- **A formula alone** finds "no odour" nearly as well (0.94) and the threshold within 1.2, and loses on the words
  (0.78) and on pleasantness (0.4 to 0.5): a species with no structure still gets its two direct channels' worth.
- **Small and inorganic molecules** are found odourless with 0.86 where the grouped folds give 0.95, their
  thresholds within 1.3 where the null is off by 2.1, and their own description is among the nearest tenth for 29 in
  a hundred (58 in the grouped folds). The estimate there is better than nothing and worse than a row.
- **`student_taught`** matches the trees on the scalars and not on odourless (0.89): nearly every row already has
  that flag, so there is nothing for the trees to fill in. `student_trees` goes on.
- The Linux runner's forests give the Mac's numbers to the last digit printed; the networks differ in the third.

## 5. The lab panel

`tools/smell/panel.json`: the game's 13 gases and 29 smells a laboratory knows. `student_trees` is fitted on every
row but the panel's (three seeds, their mean) and asked about each: `bench/smell/panel.json`. Hydrogen is in no set.

Over the 41: odourless AUROC **0.85**, irritant 0.71, pleasantness r
0.79 (14 rated), threshold r 0.69 and error 1.16 log units
(19), its own description among the nearest tenth for 43 in a hundred of the 35
described.

| Molecule | Odourless: rows / predicted | Log threshold, ppm: rows / predicted | Nearest words predicted | The rows say |
|---|---|---|---|---|
| nitrogen | 1.00 / 0.14 | — / 0.78 | ethereal, ether, amine | (no odour) |
| oxygen | 1.00 / 0.23 | — / -0.33 | sweet, sweetish, sharp penetrating | (no odour) |
| carbon dioxide | 0.50 / 0.18 | — / 0.03 | sharp penetrating, sharp, penetrating | pungent |
| water | 1.00 / 0.32 | — / 0.67 | ammonia-like, ammonia, solvent | (no odour) |
| mercury | 1.00 / 0.95 | — / -0.09 | sweet, clean, burnt | (no odour) |
| ammonia | 0.00 / 0.40 | 0.18 / 0.15 | sharp penetrating, sharp, penetrating | sharp, cloying; pungent, suffocating ; sharp, irritating ; p |
| iodine | 0.00 / 0.25 | -0.28 / -0.38 | pungent, ammonia-like, ammonia | sharp ; irritating |
| ethanol | 0.00 / 0.02 | 0.36 / -0.31 | ether-like, ammonia-like, gasoline-like | alcoholic, ethereal, medicinal, sweet; fragrant ; alcohol, e |
| acetone | 0.00 / 0.02 | 0.61 / -0.51 | pungent, sweet pungent, aromatic | apple, ethereal, pear, solvent; fruity |
| hydrogen sulfide | 0.00 / 0.24 | -3.39 / -2.60 | sulfur, sulfur dioxide, hydrogen sulfide | of rotten eggs |
| chlorine | 0.00 / 0.17 | -0.51 / 0.17 | pungent, sweet pungent, chlorine-like | suffocating ; pungent, irritating; like concentrated bleach; |
| sulfur dioxide | 0.00 / 0.25 | -0.06 / -2.32 | pungent, sharp penetrating, penetrating | suffocating, irritating, pungent |
| acetic acid | 0.00 / 0.02 | -2.25 / -0.78 | acetic acid, solvent, ammonia-like | pungent, sharp, sour; pungent; sour, vinegar-like |
| butyric acid | 0.00 / 0.01 | -3.25 / -3.12 | sulfur-like, sulfurous, pungent | buttery, cheesy, dairy, fruity, sharp, sour; rancid ; penetr |
| isoamyl acetate | 0.00 / 0.00 | 0.30 / -1.06 | fruity, fruit-like, pear | banana, fruity, pear, ripe, solvent, sweet; pear-like ; frui |
| trimethylamine | 0.00 / 0.01 | -3.48 / 0.95 | fishy, meaty, fish-like | fishy, fruity, oily, pungent, sweaty; pungent, fishy, ammoni |
| benzene | 0.00 / 0.01 | 0.43 / -0.39 | aromatic, benzene-like, solvent | aromatic ; gasoline-like ; aromatic . threshold = 4.68 ppm |
| methanethiol | 0.00 / 0.16 | -4.16 / -3.30 | sulfur-like, acrid, onion | alliaceous, cabbage, creamy, garlic, oily, savory, sulfurous |

- **Organic molecules read well:** isoamyl acetate "fruity, pear", trimethylamine "fishy", benzene "aromatic",
  butyric acid and methanethiol with thresholds within a log unit of the measured. Not all: trimethylamine's
  threshold is missed by four orders.
- **The lab's small gases do not.** Nitrogen and oxygen are given 0.14 and 0.23 of having no odour, water 0.32, and
  chlorine's and sulfur dioxide's thresholds are off by a factor of five and of two hundred. With the whole panel
  held out no row is left that looks like them.
- **So the order of trust is not a nicety:** a species the rows describe takes the rows' value (these gases all
  have one), and the estimate is for a compound no source describes, shown as an estimate (`SMELL.md` §4). T-SMELL-5
  carries the lab's gases as measured rows.

## 6. The mixture's rule

`smell/mixture.py`, as `SMELL.md` §3 has it, pure and without state: what `lab/smell.hpp` would compute, term for
term. Its invariants are tests: nothing airborne, no smell; intensity rises with the amount; a gas with no odour
changes no bit of the result (the sums run over the compounds that smell); a mixture's pleasantness lies between its
parts'; more of anything never smells weaker; a small change of amount is a small change of smell; the order of
the compounds does not matter.

- **Fitted: intensity's growth.** Keller's two dilutions are a hundredfold apart, and over a dilute solution the
  vapour follows the liquid, so the Hill exponent needs no threshold: `n = (logit I_high - logit I_low) / (2 ln 10)`.
  Its median over the 253 molecules rated mid-scale at both is **0.30** (quartiles 0.19 to 0.40); the design value
  was 0.5. A test holds the constant to the fit.
- **Still design values**, which no public set can fit: the odour activity value at half intensity (1,000; Keller's
  stimuli give no vapour concentration), the detection curve's steepness (2; the share of "I smell something" has a
  guessing floor of a fifth), the overshadowing power (1.5) and the intensity norm (3): no public mixture set has
  parts of unequal intensity (`SMELL.md` §2.3).
- **Irritancy** has the flag (the hazard words: irritating, pungent, suffocating) but no thresholds yet. The
  pungency thresholds (44 compounds; one to four orders above the odour threshold) are confirmed and not read as a
  file: T-SMELL-3 needs `G` and takes them, or a design distance above the odour threshold, said as one.

## 7. Mixtures rated alike

`bench/smell/mixtures.json`. Snitz et al. 2013: 312 rated pairs of different stimuli, mixtures of 1 to 43 of
86 molecules, each part diluted to equal intensity. A mixture's point is the plain mean of its parts'
(the rule at equal weights); the cosine of two points is set beside the rating. Nothing is fitted to the ratings.

| Space | r, all pairs [95 %] | Two single molecules | A mixture among them |
|---|---|---|---|
| structure (the student's counts) | 0.02 [-0.12, 0.15] | 0.36 | -0.10 |
| S2 words, predicted | 0.38 [0.28, 0.47] | 0.42 | 0.40 |
| S3 character, predicted | 0.38 [0.29, 0.47] | 0.35 | 0.44 |
| S2 words, as the rows say | 0.34 [0.24, 0.43] | 0.37 | 0.38 |
| S3 character, as the rows say | 0.32 [0.23, 0.42] | 0.29 | 0.43 |

Over the 305 pairs whose every molecule OpenPOM placed: S1 OpenPOM's embedding, as fitted 0.40; S2 words, predicted 0.38; S3 character, predicted 0.38.

- The three spaces do alike, their intervals one on another, and weakly: the paper's own model, fitted to these
  ratings, reaches 0.85. Structure alone gives nothing.
- A molecule read by a model that never saw it serves as well as what the rows say of it.
- **This check does not choose a space.** The choice is by what a space can hold (§9), and T-SMELL-3 compares the
  spaces again as the mapping's input.

## 8. Runs on the runners

The machine's rule (no local run over five minutes) refused E1 whole. `make smell-remote WHAT='e1 ...'` runs a
command of the pipeline on a GitHub runner: the interpreter made from the same pinned requirements, the sources
fetched and held to the ledger's hashes. The runner's rows and folds are this Mac's bit for bit (`run.py sums`: the
hashes of the molecules, the targets, the descriptions and the three splits agree), so `make smell-take` brings its
folds' predictions into this machine's cache and refuses a run whose sums differ. `bench/smell/e1.json` is written
here from them. It is a research record: no gate reads it.

## 9. OpenPOM

`bench/smell/s1.json`. OpenPOM's published ensemble (ten networks, commit 5434c4b) was asked about every molecule
on a GitHub runner: DGL has no wheel for this Mac, and its own wheel host no longer resolves, so the run takes DGL's
last PyPI release (2.1.0) with torch 2.2.1. Two runs failed on the install before the third read the rows.

- **It places 6665 of 6747 molecules.** Its graph needs a bond between two heavy atoms, so a
  molecule of one heavy atom has no point: of the panel water, ammonia, mercury, methane, hydrogen sulfide, hydrogen chloride, phosphine.
- Its labels on GS-LF, which it was fitted on: AUROC 0.95 (not a hold-out). Its
  "odorless" on the 1575 molecules outside GS-LF, against the hazard data:
  0.68 (the student with trees, which has those rows, 0.95).
- **The student can read the embedding from a structure:** on the grouped folds its predicted embedding has a
  cosine of 0.76 with OpenPOM's about the mean, and the right one is among
  the nearest tenth for 99 in a hundred (a description: 58).
  The embedding is a smooth function of structure; a description is what people wrote.

**S1, S2 and S3 as they stand:**

| Space | Places | Its points are | For the game |
|---|---|---|---|
| S1 OpenPOM's embedding (256) | Any molecule with two heavy atoms; through the student, any | What a network fitted on fragrance labels made of them | The student's reading of it; the weights' labels are non-commercial, so research only until the terms are settled |
| S2 the 138 words | The same as the student | Probabilities of GS-LF's descriptors | The same terms' question (GS-LF's labels) |
| S3 the description's meaning (384) | Any molecule; any word, also outside the 138 | A sentence embedding of what the rows say, strength and pleasantness taken out | The embedding model is Apache-2.0; the descriptions are GS-LF's and the hazard data's |

S3 stays the primary space for what the others cannot hold (the hazard data's 700 further molecules, words such
as "rotten eggs" and "bleach", a screen reader's nearest words); S1 and S2 go to T-SMELL-3 as its alternatives.
What may ship is decided at the verdict with the measured gap of a model fitted without the non-commercial rows
(`SMELL.md` §11).

## 10. What differs from the plan

| The plan | What was done | Why |
|---|---|---|
| NIOSH's guide, some 600 rows each reviewed | PubChem's hazard annotations, 2,167 molecules read by tested rules, the reading's agreement measured | Four times the rows, the same sources behind them; a hand review of 2,000 statements would not be repeatable |
| A network as the student | A network with trees | §3's finding |
| The student taught by the teacher's outputs | Taught by forests on its own features (`student_taught`), and that form beaten by `student_trees` | The teacher's lead was the model's kind, not its features |
| Folds by fingerprint clusters joined with descriptor-profile clusters | Fingerprint clusters alone (Butina, Tanimoto 0.6) | A fold made from the labels would leak what is predicted |
| A whole odour family left out | Not done | The small and inorganic split and the panel ask the harder question; a family's split is T-SMELL-3's, on the mapping |
| S1 to S3 compared on mixtures | Done, and the check does not separate them (§7); compared by what each holds (§9) | |
| The mixture's constants fitted | One of five fitted | §6 |

## 11. Phases

| Phase | What | State |
|---|---|---|
| 1 | The environment, the ledger, the mixture rule and its invariants | done |
| 2 | The student's features, held to hand-counted molecules | done |
| 3 | The rows as tables that join; the hazard data read by rules | done |
| 4 | The models; E1's harness, splits and measures | done |
| 5 | The lab panel, the words, intensity's growth fitted, Snitz's pairs | done |
| 6 | E1 whole on the runners, the record; OpenPOM asked | done |
| 7 | The commit gate (`SKIP_GODOT=1 make gate` on 5854d28ad: 119 entries, ok; no digest, record or session moved; after merging Stage 599 the machine was full and CI's commit gate takes the commit); the sign-off asked of the inbox (Stage 599); the land | gate passed; signed off by the inbox, on the user's behalf (2026-12-19; inbox request 1) |
