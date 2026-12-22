# tools/smell: the smell pipeline

The research and training pipeline of the smell track (`docs/roadmap/SMELL.md`, T-SMELL): a compound's smell
predicted from its structure, a mixture's smell point, candidate looks, mappings from smell space to a look's
parameters, and their cross-validated ranking. It has an environment of its own and is outside every gate; the game
reads nothing here. What the game reads is baked from it (Stage 684): `data/smell/table.json`, a part under CC BY-NC
4.0 with its own licence and credits, checked by `tools/smell_rows.py` (Python's own library alone) and read by
`lab/smells.hpp`.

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
make smell-learned KIND=bands TELL=2 LINEAR=1   # (Stage 639) with the term that spreads looks as smells do (SEVEN=1: direction and cover held; FOLD=-1: fitted on every smell)
make smell-found NAME=lab   # (Stage 639) the lab's looks found together with no mapping, on the GPU: a table (TELL= STEPS= SEED=; HOLD=direction: that knob held; WITHOUT=a,b: found without those rows; ADD=a,b: those found against the kept table, no row of it moving)
make smell-tell MODEL=<kept name>   # (Stage 639) whether smells are told apart by a kept mapping's looks (MODEL=table:lab: a found table's), on the GPU (a short hold; BY=none: here); its sheet build/smell/<name>_lab.png
make smell-relatives  # (Stage 639) how relatives' smells differ, learned on four folds and scored on the fifth: what a compound with no row is given
make smell-found WIDE=1 NAME=wide SPEND=860   # (Stage 654) the wide table: a look for each distinct words (the lab's rows and every compound the sources describe), a part of 64 at a time against the rows found before it, from the lab's own table (FROM=lab_d8); kept after each part: run it again to go on
make smell-tell MODEL=table:wide   # (Stage 654) a table kept by words: every distinct words' look measured; its sheet build/smell/table_wide_words.png (alike words side by side)
make smell-review CHECK=1   # (Stage 658) the review page: build/smell/review.html, every look drawn live by the bands' shader; CHECK=1 has a headless Chrome check it; BACKDROP=<picture> BOX=l,t,r,b the bench behind; FILE=<saved answers> says what they hold
make smell-store            # (Stage 658) the store's size by its parts; it is held to its most (MOST_GB=, SMELL_STORE_MOST_GB, else 12) after every command
make smell-found NAME=<name> EDGE=two SIDE=224   # (Stage 659) a table whose looks learn the edge's two softnesses (sixteen numbers a row; EDGE=sharp: found with a pixel's edge); START=<kept table> RATE=0.02 STEPS=60: a polish from its rows; PIN='wiggle=0.5,soft+after=0': numbers held for every row; L1=0.1: a price on the form's numbers by their distance from nothing
make smell-middle NAME=lab_m5 OF=lab_s0,lab_s1,lab_s2,lab_s3,lab_s4   # (Stage 659) one table of several starts': each row from its most central start (AGAINST=<table>: how far the two agree; OWN=<lab table>: a wide table takes the lab's final rows from it)
make smell-rest NAME=lab_m5_p KEEP=lab16 SEEN=0.02,0.05,0.1   # (Stage 659) numbers put at their nothing where the eye sees no change (under SEEN of the pixels) and the recognition holds (MARGIN=0.01); KIND=1: the looser reading, measured beside
make smell-knobs TABLES='lab_d8=today;lab_r_bal112_0=softness learned' CHECK=1   # (Stage 659) the knobs' panel: build/smell/knobs.html, every number of a row a slider (any taken out), drawn live by the shader
make smell-relatives TABLE=wide BY=siglip2   # (Stage 654) a compound with no row, on the table's own numbers: every row held out by fold and given its relatives' look; the lab's rows as if they had none: build/smell/table_wide_no_row.png
make smell-told SPACE=S1,S3 AGAIN=96   # what a smell's point tells of parameters found smell by smell, under a second finding's ceiling
make smell-row ID=<compound or species id>   # (Stage 637) a compound's smell: what every source says of it, and its row drafted (below)
make smell-table    # the settled rows as a table: refused while a row is not settled (RECORD=1: bench/smell/rows.json)
```

## A compound's smell

The game ships a table of smells, looked up, not a model (the user, 2026-12-20). A compound's smell is a **row** of
`lab_smells.json`, settled by a person from what sources say. Adding one is always these four steps:

1. **Find out that one is missing.** `make smell-check` fails with the line `<species>: the game's species can be
   in the air and has no settled row: make smell-row ID=<species>` for every gas or vapour of `data/species.json`
   without one. A compound the game does not hold yet can be given a row ahead of its species.
2. **`make smell-row ID=<name or species id>`** (`SMILES='...'` for a compound the game does not hold, with its
   stereo marks where mirror images smell differently; `CID=` where PubChem has several compounds of the
   constitution; `GROUP=`; `DRY=1` writes nothing). It prints what every source in the cache says: each statement
   of how it smells with its reference and address, each odour threshold in air with the amounts read from it,
   Abraham's measured threshold, Keller's measured pleasantness and how strongly its raters smelled it, the
   fragrance labels, and (Stage 659) **every source together**: the six words most said, each source by its trust
   (`smell/described.py`), with how far the sources agree, or the lab's row it is compared to where no source says
   a word of experience ("amine-like"). Where the cache is silent it lists where else to look, in
   order. It writes the row as a **draft**.
3. **Settle the row** in `lab_smells.json`, as one of three:
   - `"decision": "described"`: `words` (how it smells: things, families and qualities; at least one must be a
     family or a quality of `experience.json`), `judged` (those of the words that no statement below says: the
     author's own judgement, named as such), `said` (the statements it rests on, each with `source`, its `reference`
     or `address`, and what it says: `text` where it is quoted, `says`, in our words, where the source's terms do not
     allow a quotation or are not known), `threshold` (`ppm` in air, `kind` measured, calibrated or estimated, `source`),
     `pleasantness` (`value` in −1 to 1 and its `basis`), `irritant`, and a `note` for the panel where there is
     something a player should know (the nose tires of hydrogen sulfide; some people cannot smell hydrogen cyanide).
     Keep the draft's threshold and pleasantness unless a source says otherwise, and then say which.
   - `"decision": "odourless"`: `said` with the statement that says so, or `searched` with what was looked in.
   - `"decision": "relatives"`: no public description was found: `searched` says where it was looked for, and
     `relatives` names the rows it is like. Its smell is made from theirs when the table is made.
   Mirror images that smell differently are two rows (the carvones), each with its own `smiles`.
4. **`make smell-table`**: refused, with every reason said, while a row is a draft, lacks a part, or a species has
   no row; else it prints each row's words of experience, its nearest rows, and the record (`RECORD=1`).
5. **Its look and the game's table**: `make smell-found WIDE=1 NAME=<table> ... ADD=` finds the new row's look
   against the kept table as it stands; `make smell-bake NAME=<table>` writes `data/smell/table.json` from it and
   checks it (`tools/smell_rows.py`). The file is never edited by hand: a settled row changed and not baked again
   fails the gate (`smell_rows`).

How the draft's numbers are made (`smell/lab.py`):

| Number | From | Kind |
|---|---|---|
| Threshold | Abraham et al. 2012 where it has the compound | measured |
| | else the mean (in the logarithm) of the amounts in air PubChem's statements give, moved down by the median difference between the two sources where both have a compound (0.80 in the logarithm, 155 compounds) | calibrated |
| | else Stage 593's student, reading the structure, by the fit that never saw the molecule (off by about a factor of ten: read a source if one exists) | estimated |
| Pleasantness | Keller & Vosshall 2016 where the raters plainly smelled it (40 of 100 or more), stretched by 1.4 | measured |
| | else the description's own word (pleasant: 0.7, foul: −0.7) and an estimate from the words' vector (a ridge on Keller's ratings: r 0.63 held out), in equal parts; the estimate alone where no word says | estimated |
| Irritant | a word of irritation in a statement (pungent, suffocating, acrid, choking, ...) | read |
| Irritation threshold | the "irritating concentration" of PubChem's threshold statements (Ruth 1986's rows), read apart from the odour threshold | measured |

`python -I tools/smell/run.py panel | mixtures | psycho | rows | sums` (with the pipeline's interpreter): the lab
panel, Snitz's rated mixtures, intensity's fitted growth, the rows' counts, the hashes two machines compare.

- **Whose words are quoted where, and under what terms**: `TERMS.md` (this directory's and `bench/smell/`'s).
- **Nothing fetched is committed.** `sources.json` names each file's address, its terms and its hash as first read;
  the files live under the cache (`smell/cache.py`). A source whose `ships` is false is research only: nothing
  derived from it enters `data/` (R-LIC-1).
- **`run.py`** is the one entry, run with `-I`; **`smell/`** the package; **`tests/`** its tests (pytest).
- **`smell/mixture.py`**: a mixture's smell point from the airborne amounts (SMELL.md §3), with its invariants.
- **`smell/features.py`**: what the student reads of a molecule, countable by the game's tables layer.
- **`smell/inputs.py`**: every molecule's inputs and targets; **`smell/models.py`**: the models; **`smell/e1.py`**:
  how well each predicts a smell from a structure, by split.
- **`panel.json`**: the lab panel, never trained on.
- **`lab_smells.json`** with **`smell/lab.py`**: the lab's smell rows, settled by hand, and the procedure above.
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
- **`smell/tell.py`** (Stage 639): whether smells are told apart by a mapping's looks, on the lab's own smells: each
  recognised among the others, no two different ones the same to the eye (colour and form, by a stand-in of no learned
  weights), other eyes, mixtures, the pleasantness' tint. **`smell/relatives.py`**: a compound with no row takes its relatives'
  smell, shifted by its structure and altered by dice seeded with its own structure.
- **A table with no mapping** (Stage 639, `learned.found_together`, `Found`): each row's own fifteen numbers, found
  together by gradient through the encoder (a picture picks its own words among the others'; looks lie as far apart
  as smells). A mixture's look is its parts' numbers blended before the sigmoid. **Adding a compound**: `make
  smell-found ADD=<id>` finds its row against the kept table (`made/learned/table_<name>.npz`), whose rows are drawn
  at every step and never changed; nothing is trained again.
- **The wide table** (Stage 654): kept by words (a look is its words': rows of the same words have one look, and a
  row finds its look by what it says), found a part at a time, each part against every row found before it
  (`learned.found_by_parts`); the lab's own looks are where it begins and none of them moves. **A compound with no
  row** takes its nearest relative's own look, altered by dice of its own structure (each number by the spread
  learned between relatives' looks on the table's own numbers, times `tell.ALTERED`; `relatives.of_rows`,
  `tell.of_table`), and its five nearest relatives' pleasantness and threshold with no dice; under a likeness of
  `tell.FLOOR` it has no relative. A sign of its kin, not a forecast: relatives' own looks are as far apart as
  strangers' (TDD 654 §5).
- **The bands as a shader** (Stage 658): `viz/bands.glsl`, drawn offline by `smell/shader.py` and in the browser by
  the review page, held to `procedural.py`'s pictures by a test. A look is a formula, so it is drawn at the screen's
  own pixels at any zoom: its edge a pixel wide (`procedural.edge`), what is too thin to draw left out by its cycles
  a pixel (`procedural.thin`). `make smell-tell SHARP=1` scores the looks drawn so.
- **The review page** (Stage 658, `make smell-review`): one self-contained file; nothing on it must be answered. Its
  answers are kept in the browser and saved to `smell_review.json`; `make smell-review FILE=<it>` says what they hold.
- **The store is bounded** (Stage 658): what it downloads and makes is held to 12 GB (`SMELL_STORE_MOST_GB`) after
  every command; past it, what is made goes, the longest unused first (a command makes it again), never a download
  or a kept table (`made/learned`). `make smell-store` shows the sizes.
- Stage by stage: `docs/TDD_593_SMELL_FROM_STRUCTURE.md` onward.
