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
- Stage by stage: `docs/TDD_593_SMELL_FROM_STRUCTURE.md` onward.
