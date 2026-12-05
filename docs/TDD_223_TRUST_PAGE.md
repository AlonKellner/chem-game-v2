# TDD 223: The trust page (Stage 223)

The roadmap's T-TEACH-3 (`docs/roadmap/TEACHING.md` §9; R-TEACH-8): a page per experiment, generated from data so it
stays true as the code changes, for the instructor (and, turned round, a student's "find the simplification"). It
says what the experiment models, where it differs from the textbook as reality does, where it differs from reality,
the data behind it, what its pictures are not, and its instruments' errors.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| What next | **T-TEACH-3, the trust page** (over T-TEACH-7 groups, T-TEACH-1 two-way grading, T-EXP-7 LTI) |
| How a GAME_SPEC §20 row is tied to the experiments it touches | **§20 moves into data**: `data/simplifications.json`, each row's text, its error, what it is about and what it touches; GAME_SPEC §20 generated from it, a drift ctest; a row cannot go in untagged |
| Where the page is | **The tool and the game**: one document per experiment through the report's writers (HTML, Markdown, LaTeX, Word); `chem_tool trust [ID]`; the experiments' list gains "how far to trust it", saved as the exports are; a ctest makes every experiment's page and holds each section filled |

## 2. Design

### 2.1 The simplifications as data (`data/simplifications.json`, `chem-simplifications/1`)

Each of §20's rows, in its order: `id`, `text` (the simplification), `error` (its size, where known), `about`
(`model`: what the lab computes; `picture`: what the optical pass draws; `instrument`: what an instrument reads), and
`touches`: the facts of an experiment it applies to, any of them (an entry a fact, or a list of facts all of which
hold). A fact:

- `all`: every experiment;
- `species:<id>`, `reaction:<id>` (`*` in an id: any matching; a pattern must match at least one id the tables hold);
- `kind:<item kind>`, `glassware:<id>`; `phase:gas|liquid|solid|aqueous`;
- `tube` (glass tubing laid, or an item with a bore), `sides` (a vessel divided side by side), `scene:<name>` (an
  optics scene with no bench).

GAME_SPEC §20 is written from it (`tools/simplifications.py --write`; ctest `simplifications_drift`: §20 is what the
data writes). Every fact a row names is one the data knows (ctest in `lab_tests.trust`).

### 2.2 An experiment's facts (`lab::trust::facts`)

From its bench opened as a lab (the screen's own catalogue: bench and tutorial): its items' kinds and glassware, the
species its items and supplies hold (an aqueous salt's ions too, an electrode's material) and the room's air; then
every reaction of the lab's tables whose reactants are all there, its products added, again until nothing is added
(what the lab can make of what it holds: more than a run may show, never less); the phases of those species; `tube`
where its tutorial lays tubing or an item has a bore; `sides` where a vessel is divided. A scene: `scene:<name>`.

### 2.3 The page (`lab::trust::page`: a `doc::Document`)

1. **What it models**: the species (by name and formula), the reactions (as a student writes them), the items.
2. **Where it differs from the textbook, as reality does**: each report item's `why` from its tutorial.
3. **Where it differs from reality**: the simplifications about the model that touch it, with their error.
4. **The data behind it**: each `data/sources.json` entry whose data the experiment reads (its species', reactions',
   glassware's, instruments', its bench's and tutorial's), measured, calibrated or a design, its source, whether a
   test holds it to its source, and its rows in `docs/DATA_SOURCES.md`.
5. **What the pictures are not**: the spectral picture is physical; the simplifications about the picture that touch
   it; overlays (labels, the notebook, the hand) are drawn flat.
6. **The instruments' errors**: each instrument it has, its resolution and stated error (`data/instruments.json`),
   and the simplifications about instruments that touch it.

The data the page reads beyond the catalogue (`simplifications.json`, `sources.json`, `instruments.json`) is read by
the catalogue's own `read` (a host's data folder), so the game and the tool read the same files.

### 2.4 Where it is

- `chem_tool trust [ID...] [--format html|md|tex|docx] [--out DIR]`: each experiment's page (all where none is
  named).
- The game: the experiments' list's "how far to trust it" on the experiment shown, saved through the export panel's
  formats (the host's save, as an export).

## 3. Invariants

**D16 (Stage 223): the trust page is the data's.** Every experiment in the catalogue has a page, each of its six
sections filled (a section with nothing to say says so in words); every simplification on it touches one of the
experiment's facts, and every simplification touching one is on it; every §20 row is a simplification of the data,
word for word. Its self-test: a row's touch removed drops it from the pages it was on; a row added to §20 by hand
alone fails the drift.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 223.1 | `data/simplifications.json` (its format, schema, sources entry), every §20 row tagged; §20 written from it, the drift ctest | Done |
| 223.2 | `lab::trust`: an experiment's facts, the page; `chem_tool trust`; every experiment's page (D16) | Done |
| 223.3 | The game: "how far to trust it", saved as an export (the host's own export save: no C API change) | Done |
| 223.4 | GAME_SPEC §13.7, §18 D16; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | Done |

## What was found

- **How §20's rows are tagged.** Of the 120 rows, 86 are about the model, 24 the picture, 10 the instruments. Their
  touches: 36 a species, 36 an item kind, 29 every experiment (`all`: the room's pressure, one temperature a cell,
  the processes in sequence), 18 a phase, 12 a glassware, 9 a reaction, 5 tubing, one a divided vessel, one a scene;
  8 a list whose facts must all hold (a solid in a liquid; an electrode of copper).
- **A salt's ions are the facts, not the salt.** A bench holds copper sulfate as a unit retired into its ions; the page
  names what the lab holds (the ions), so the facts take a retired unit's ions and an aqueous species' basis.
- **The closure over-includes.** Every reaction whose reactants are all present is taken, so a page names what the lab
  can make of what it holds (Beer's line's water vaporizes; the demo's malachite decomposes), never less than a run
  shows.
- **A list's row out of sight.** The experiments' list opens centred on the experiment shown, so a row's button can be
  out of sight: `lab::tap` scrolls to `trust:ID` as it does to `experiment:ID`.

## Open

- **The closure is what the lab could make, not what a run makes.** A page may name a simplification about a
  reaction no step of the experiment reaches (rated reactions forward, at any temperature). Reading a played run's
  reactions (the golden record's) would narrow it; not done.
- **Sources are tied by name.** A `data/sources.json` entry is the experiment's where a segment of its data pattern
  equals one of the experiment's names (a species, a reaction, a glassware id, its bench or tutorial file); the rest
  are summarised by file. An entry naming a value by another word is shown among the general ones.
- **The knobs' parts wait.** "What is on", each reason's measured share and the GPU tier (`TEACHING.md` §9) come with
  T-KNOB-3 and the GPU knob.
- **Not on the Godot host's own screen.** The page is saved as files, as the exports are; it is not shown in the game.
