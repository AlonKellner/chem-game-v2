# tools/smell: the smell pipeline

The research and training pipeline of the smell track (`docs/roadmap/SMELL.md`, T-SMELL): a compound's smell
predicted from its structure, a mixture's smell point, candidate looks, mappings from smell space to a look's
parameters, and their cross-validated ranking. It has an environment of its own and is outside every gate; the game
reads nothing here.

```bash
make smell-env      # the pipeline's interpreter (uv, Python 3.12) in ~/Library/Caches/chem-game-v2/smell/venv
make smell-fetch    # every source of sources.json downloaded into the cache, each held to its SHA-256
make smell-check    # the pipeline's own tests (K='mixture': one filter)
make smell-e1       # E1: each model on each split (MODELS=, SPLITS= some alone; RECORD=1 writes bench/smell/e1.json)
make smell-remote WHAT='e1 --jobs 4'   # a command of run.py on GitHub's runners: what would take this machine over 5 min
make smell-take DIR=<the run's out directory>   # its folds' predictions into this cache, held to the same rows and folds
make smell-openpom  # OpenPOM's published ensemble asked about every molecule, on a runner
make smell-page     # (Stage 598) every candidate look on one page, its own GLSL in WebGL 2: build/smell/looks.html
make smell-e0       # E0, the go or no-go: does a picture's encoder carry a smell's words? (RECORD=1: bench/smell/e0.json)
make smell-axes     # each look's parameters as the encoder and the eye's stand-in see them (LOOKS=V2,V3; ENCODER=clip_laion)
make smell-cost     # each look's milliseconds a frame over a whole screen, on this machine's GPU (held)
make smell-tables   # (Stage 602) each look's render table and every smell's prompt by both encoders, on the GPU (held)
make smell-rank     # the mappings by the looks, cross-validated (LOOKS=, MAPPINGS=, J=2; RECORD=1: bench/smell/leaderboard.json)
make smell-rendered COMBOS=V3:M5,V2:M2   # those combinations' held-out smells truly rendered and scored, on the GPU
make smell-report   # the leaderboard as a page: build/smell/leaderboard.html
make smell-rank ON=clip_h14 BY=siglip2   # (Stage 607) the encoder a mapping is trained against and the one that scores it (the defaults)
make smell-agree A=clip_h14 B=siglip2    # the same mapping trained against two encoders: how alike its parameters (RECORD=1: bench/smell/agreement.json)
make smell-e0 DEVICE=mps                 # E0 of every encoder of sources.json, on the GPU (held)
make smell-gallery  # (Stage 603) the blind gallery, the finalists on the lab panel: build/smell/gallery.html (CHECK=1: walked)
make smell-verdict FILE=<the gallery's saved file>   # the choices ranked
make smell-judge    # the judge's cost, no network (STEP=sheet: sample pictures; STEP=send YES=1 [ONLY=n]: paid; STEP=take)
make smell-texts    # (Stage 619) every smell's prompt (its words of experience) by each encoder's text side, kept in the cache
make smell-dream    # pictures optimised by gradient for a smell's words, on the GPU (CUT= EDGE= REPEAT= PLAIN=1 COUNT=; RECORD=1: bench/smell/dream.json)
make smell-procedural   # the bands fitted to that study's masks (KNOBS=1: what each knob does; SCREEN=a,b,c: over a screen three ways)
make smell-speak    # the bands' knobs and colours found for each smell's words, on the GPU
make smell-learned KIND=bands   # the mapping trained through the look's own pictures, four folds, the fifth scored (SPACE=S1|S3 LINEAR=1 WARM=384 STEPS=)
make smell-learned KIND=bands SPEND=600 MOST=900   # the same in short holds of the GPU: it stops at its time and the same command goes on
make smell-told SPACE=S1,S3 AGAIN=96   # what a smell's point tells of parameters found smell by smell, under a second finding's ceiling
```

`python -I tools/smell/run.py panel | mixtures | psycho | rows | sums` (with the pipeline's interpreter): the lab
panel, Snitz's rated mixtures, intensity's fitted growth, the rows' counts, the hashes two machines compare.

- **Nothing fetched is committed.** `sources.json` names each file's address, its terms and its hash as first read;
  the files live under the cache (`smell/cache.py`). A source whose `ships` is false is research only: nothing
  derived from it enters `data/` (R-LIC-1).
- **`run.py`** is the one entry, run with `-I`; **`smell/`** the package; **`tests/`** its tests (pytest).
- **`smell/mixture.py`**: a mixture's smell point from the airborne amounts (SMELL.md §3), with its invariants.
- **`smell/features.py`**: what the student reads of a molecule, countable by the game's tables layer.
- **`smell/inputs.py`**: every molecule's inputs and targets; **`smell/models.py`**: the models; **`smell/e1.py`**:
  how well each predicts a smell from a structure, by split.
- **`panel.json`**: the lab panel, never trained on.
- **`viz/`**: the candidate looks, a GLSL file each, with `common.glsl` (colour, noise), `marks.glsl` (the
  pleasantness marks, the gauge), `frame.glsl` (a look alone, the cursor's glyph, a field) and `looks.json` (each
  look's parameters and the canonical channel each is). **A look keeps the contract** (SMELL.md §3): one function
  `smell_look(p, phase, presence, params)`, WebGL 2's GLSL, no texture, bounded loops, the phase integrated, a
  frequency blended between octaves, the colour OKLab over the screen's own gamut. `tests/test_looks.py` holds each.
- **`smell/render.py`** draws them offline (moderngl), **`smell/page.py`** on a page, from the same source.
- **`smell/mappings.py`**: the mappings from a smell point to a look's parameters (two nulls, the space's own
  components, the literature's table `priors.json`, the two steps through an encoder, end to end, both), each fitted
  on four folds of molecules and asked of the fifth by **`smell/rank.py`**, through each look's **`surrogate.py`**
  fitted to its render table (**`tables.py`**). Trained against one encoder, scored by the other.
- **`smell/encoders.py`**, **`e0.py`** with **`known_answers.json`**, **`axes.py`**: what a picture's encoder sees
  of a look, asked before any mapping is trained against it. The encoders are read from the cache, offline.
- **`experience.json`**: each descriptor and word as a family, a quality or a thing; a smell is asked of an encoder
  by its families and qualities alone (`Space.asked`).
- **`smell/dream.py`**: pictures by gradient, and what they are like (a mask's boundary length, its elements, any
  lettering). **`smell/procedural.py`**: **the bands**, the look the user chose: nine knobs and two colours, as a
  glyph and as a field over a screen. **`smell/learned.py`**: a mapping trained end to end through a look's own
  pictures (no surrogate), its scores, its map of the smell space and its walks.
- Stage by stage: `docs/TDD_593_SMELL_FROM_STRUCTURE.md` onward.
