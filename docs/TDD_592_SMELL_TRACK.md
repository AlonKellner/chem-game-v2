# TDD 592: the smell track written down (Stage 592)

The user, 2026-12-19: "I want to plan a new feature of smell visualization in the game. My goal is to develop a
pipeline where given a parametric visualization function it trains a semantic and meaningful mapping from smell space
to the parametric visualization space." They approved the plan the same day. This stage writes the track into the
roadmap set (`docs/roadmap/SMELL.md`, `ROADMAP.md`'s T-SMELL, `REQUIREMENTS.md`'s R-SMELL-1 to R-SMELL-6 and source
U11). It is docs only: no code, data, digest, record or session moves.

## 1. The ask and the decisions

The ask: a cursor mode (the airborne compounds averaged around the cursor, shown on a panel) and an overlay mode (every
smell on the screen, over the picture) on one core mechanic: the mixture's place in smell space, a trained mapping to
a few parameters, an animated look made from them. Several looks and baselines, properly evaluated, the user choosing.

| # | Decision (`SMELL.md` §9) |
|---|---|
| 1 | Research first: candidates, a cross-validated ranking, a blind gallery; the game's modes after the verdict |
| 2 | The pipeline in `tools/smell/`, an environment of its own, outside every gate |
| 3 | A paid multimodal language model may judge, for evaluation only |
| 4 | True to the nose: strength by odour thresholds, no odour shows nothing, irritants as pungency |
| 5 | Any compound, also one not known yet: its smell predicted from its structure by a model |
| 6 | Intensity is the look's opacity; pleasantness an element of its own (a face, or a nose that wrinkles); both read easily |
| 7 | Few parameters, ideally five (three a colour), every look with a colour |

Decisions 5 and 6 were the user's corrections to the first plan, which had a curated table for the lab's inorganic
gases and folded pleasantness and intensity into the learned look.

## 2. How the plan was made

- **The code read** (read-only): how gas is held (the room one cell, a headspace, a plume over a mouth:
  `lab/cloud.hpp`), the species and their structures (`data/species.json`, `chem/smiles.hpp`), the estimators
  (`chemdata/estimate.hpp`), the screen's cursor, zoom, panels and draw list, the host's shaders, the tools and how
  data built ahead reaches the game. `SMELL.md` §1.
- **The paper the user named** read whole (arXiv 2602.04159): a language model to an image generator, judged in
  interviews; no parameters. `SMELL.md` §2.1.
- **Two surveys** of what is published: what people match to a smell (colour, shape, texture, motion), and the
  models, the data with their terms, the encoders and how such a mapping is evaluated. `SMELL.md` §2.
- **The findings that shaped the plan:**
  - Beyond a hue that follows the smell's source, people's matches rest on pleasantness and intensity. Shown by
    elements of their own, they leave the learned parameters to character.
  - A picture's encoder reads colour and round against spiky, abstract pictures weakly, motion hardly. So whether it
    carries any signal is asked first (E0), a mapping from the literature competes with the trained ones, and tempo
    is volatility's, not learned.
  - No public model handles a mixture of unequal concentrations. The rule (intensity by odour threshold, the
    strongest overshadowing) is an assumption, said as one.
  - The tables layer reads a structure in play and already estimates a value from what a species is made of, scored
    on rows held out. A smell from structure is one more estimator.
  - The best open model's labels are under terms the repository does not take (R-LIC-1). The research reads them; what
    ships is trained on rows whose terms allow it, its gap measured.
- **Not confirmed at their sources yet** (`SMELL.md`'s *(to confirm)*): Nagata's thresholds but hydrogen sulfide's,
  Dravnieks' counts, the terms of Keller's data and of VideoPrism, the pungency thresholds, Lapid et al.'s rule for a
  mixture's pleasantness. T-SMELL-1 and T-SMELL-2 confirm each before using it.

## 3. Phases

| Phase | What | State |
|---|---|---|
| 1 | The survey, the plan, the user's corrections and approval | done (2026-12-19) |
| 2 | `SMELL.md`; `ROADMAP.md` T-SMELL; `REQUIREMENTS.md` R-SMELL-1 to 6, U11; the roadmap's README; CHANGELOG | done |
| 3 | The commit gate (CI's, on 0064a6e74: ok); the user's sign-off (2026-12-19: "Approved, land and proceed"); the land | signed off |
