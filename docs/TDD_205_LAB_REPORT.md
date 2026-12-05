# TDD 205: The lab-report document, and the submission bundle (Stage 205)

The roadmap's T-EXP-5 (`docs/roadmap/EXPORTS_AND_REPLAY.md` §3, §5, §7.5; R-EXP-4, R-EXP-6's offline route). Stage 145
exported the notebook, the plot and the report as data files; Stage 186 and 200 made a session's journal that replays
exactly. This stage writes a **lab report** a student hands in (aim, equipment, a procedure written from what was
done, data, plots, results) in the formats people read, and packs a session into a **submission bundle** an instructor
verifies by replay. The Word writer is Stage 206.

## 1. The user's choices (2026-12-05)

| Question | Choice |
|---|---|
| The bundle's container | **A zip, entries stored** (no compression: a small writer in the core, no dependency) |
| The report's formats | **All of them, the player choosing which and where, as a good editor's "save" does.** Proposed and taken: one document model, a writer a format: HTML (one file, figures inline as SVG), Markdown (figures as SVG files beside it), LaTeX (`siunitx`, `booktabs`, figures as `pgfplots` from the data); Word (`.docx`, figures as Word's own charts from the data) in Stage 206 |
| The procedure | **Merged steps**: like actions in a row one line with the lab's time ("02:14 poured 25.0 mL of acid from the bottle into the flask"); a stir or a heating as one line from its start to its end; refused commands left out of it, listed in an appendix |
| Where a student submits | **A "submit" button** (the notebook's): the journal marked and kept (no closing question for it), the bundle saved where the player chooses |

## 2. Design

### 2.1 The document (`lab/report_doc.hpp`, namespace `lab::doc`)

A small, format-free document: a title, then blocks:

| Block | Holds |
|---|---|
| `Heading` | a level (1-3) and its text |
| `Paragraph` | text runs: plain, emphasised, a quantity (value, its standard uncertainty, unit: written `25.0 ± 0.1 mL` and in LaTeX `\SI{25.0(1)}{mL}`) |
| `List` | items (ordered or not), each a paragraph |
| `Table` | a caption, a header, rows of cells (text or a quantity), each column's alignment |
| `Figure` | a plot as data (`exports::Plot`: axes, points, the fit) and its caption |

Each writer is a pure function of a document: `doc::markdown(d, figure_name)`, `doc::html(d)`, `doc::latex(d)`
(Stage 206: `doc::docx(d)`, bytes). Text is escaped for its format (HTML's `&<>"`, LaTeX's ten specials, Markdown's
table pipes). Numbers are written as shown on the screen and by their uncertainty's digits (GUM: the uncertainty to
two significant figures, the value to the same place).

### 2.2 The lab report (`lab::lab_report`)

Made from the screen at a moment (what it holds: the lab, the notebook, the plot, the report's answers, the experiment
shown) and the session's procedure:

1. **Title** (the experiment's, or the bench's), with lines for the student's name and the date left blank (the
   journal holds no names and no absolute times: `EXPORTS_AND_REPLAY.md` §6).
2. **Aim**: the experiment's summary from the catalogue; none: a line to write it.
3. **Equipment and materials**: the items the procedure used (glassware with its volume, instruments with what each
   states of its readings: its error `a` and resolution `r`), and each supply taken, by its contents.
4. **Procedure**: the merged steps (§2.3), each with the lab's time (`mm:ss`, `h:mm:ss` past an hour).
5. **Data**: the notebook's entries as a table (label, value ± u, unit, the instrument or "exact (the model)" or
   "written"), the newest 200 at most (and how many more the notebook holds, in the bundle's CSV).
6. **Plots**: the notebook's plot, with its fit's equation and r², when it has points.
7. **Results**: the report's items (answer, prediction, whether within once checked; the truth only once checked, as
   Stage 145's export).
8. **Appendix**: the refusals (each command refused, its time and its reason's English), and the notices the lab
   raised (a danger, a failed invariant).

### 2.3 The procedure (`lab::Procedure`)

A journal is told of every command as it runs; it now also keeps, **for the procedure**, each command with the lab's
time and, for every vessel the command names (`from`, `to`, `item`, `vessel`, `over`), its contents' mass and liquid
volume before and after (read through the lab's view; only while a journal is set). Merging:

- a hand's pour (`hold` ... `pour` at rates ... `unpour`): one line, the volume the source lost ("poured 25.0 mL of
  the acid from *acid* into *flask*"); a scripted pour (`ml`, `all`): one line;
- a `tip`: the mass moved; `take`/`place`/`move` of the same item in a row: one line ("set the flask on the bench");
- a `stir`, a `heat`, a `pump`, a log: one line from its start to its end ("stirred the flask from 02:14 to 05:30");
- `note`, `record`: "recorded <label>: <value>" (the data table holds the numbers);
- `wait`: "waited 5 min"; the clock's own runs between commands: not lines;
- every other command: a sentence from its fields (one wording a command kind, `procedure.cpp`), so none is lost.

The entries are kept with the screen's work (`chem-screen/1`'s `procedure`), so a game resumed (Stage 196) continues
its procedure; a replay's screen makes the same entries, so a report made from a replay is the student's (§2.5).

### 2.4 The submission bundle (`chem-submission/1`)

A zip (entries stored, CRC-32 each; `lab/zip.hpp`, a reader too, for the instructor's side) holding:

| Entry | What |
|---|---|
| `manifest.json` | `chem-submission/1`: the build, the tables' hash, the experiment, the lab's time, each entry's size and SHA-256, and the journal's mark (digest and save hash) |
| `journal.jsonl` | the session's journal (the host's whole file) cut at the press's mark (`"by": "submit"`): what the run did after it is not the submission's |
| `lab-report.html`, `lab-report.md`, `lab-report.tex` | the lab report (Stage 206: `lab-report.docx`; `report.md` stays Stage 145's answers) |
| the Stage 145 exports | `notebook.json`, `notebook.csv`, `notebook-wide.csv`, `plot.svg`, `report.json`, `report.csv`, `report.md`, `spectrum-*.csv` |
| `resume.json` | where the game stood (`chem-resume/1`) |

Every file but the journal and the manifest is made **as "submit" is pressed** (`Ui::submission_files`), and the
host's journal file is cut at that press's mark (`Ui::submission(journal)`), so the bundle is the moment of the press
whatever the host did after it.

**Verified by replay** (`lab::verify_submission`, `chem_tool submission BUNDLE [--catalogue F]`): every entry as the
manifest says (size, SHA-256) and none it does not list; the journal replayed through a screen (D9) to its end, every
lab record reproduced, ending at the manifest's digest; and the replaying screen, which presses "submit" itself (the
press is one of the journal's inputs), makes every file again: each the bundle's, byte for byte. A report edited by
hand (its hash made to agree), a file changed, a journal's command edited, an entry added: each found, named.
`chem_tool submit BENCH PLAY OUT` makes one headless (a play, then the notebook's "submit").

### 2.5 On the screen, and the host

- **The notebook's "export"** opens a small panel: a box for each format (the lab report as HTML, Markdown, LaTeX;
  Word in 206; the data as CSV, JSON, SVG), as last chosen, and "save to…". The host asks where (a folder, its native
  dialog, the last folder chosen first) and writes the files chosen there; cancelled, nothing.
- **"submit"** (beside it): the journal marked and the files made at once; the host asks where to save the bundle (a
  file, its native dialog, named `submission_<date>_<time>.zip`) and writes it there; the run's journal is kept at its
  close without the question (its submission names it). Cancelled: nothing is written (the mark stays in the journal:
  a later "submit" makes another).
- **The C API**: `cg_ui_export_formats` / `cg_ui_set_export_formats` (the boxes, comma-separated extensions),
  `cg_ui_take_exports` (as before, the files chosen), `cg_ui_take_submit_asked`, `cg_ui_submission(ui, journal, size,
  &bytes, &size)` (the bundle's bytes), `cg_ui_lab_report(ui, "html" | "md" | "tex")`.
- **The Godot host**: the folder and file dialogs (`DisplayServer::file_dialog_show`, where the platform has them;
  headless, or `dialogs = false`: `user://exports/<time>/` and `user://submissions/`), the formats and the last folder
  kept in `settings_path` (the main scene's `user://settings.json`).

## 3. Invariants

**D10 (Stage 205): a submission verifies by replay.** A bundle written by the screen holds its entries' hashes, its
journal replays through a screen to its mark (D9), and every file the replaying screen makes at its own press of
"submit" is the bundle's, byte for byte (`test_submission.cpp`; `chem_tool_submission`, the cost play's pour by hand
too). Its self-test: a report's heading edited (its hash made to agree), a CSV changed (its hash not), a journal's
command edited (its hash made to agree), an entry added: each found, named.

**A1 (Stage 205): each writer is its format's.** A lab report written as HTML is well-formed XHTML-compatible markup
(tags close in order, attributes quoted, `&` only as an entity); as LaTeX, its braces and environments balance, no
special is bare and a table's rows have its columns' `&`s; as Markdown, every table's rows have the header's columns
(`tests/support/doc_check.hpp`): a document of every block holding every special, Beer and Lambert's experiment
followed through, and the cost play's. The zip reads back to its entries (its own reader, which checks each CRC-32, and
`unzip -t` in `chem_tool_submission`). Its self-test: each special left unescaped in turn is found. (No TeX is on the
machine or the runners: the LaTeX is checked by its structure, not compiled; Open.)

## Phases

| Phase | Topic | Status |
|---|---|---|
| 205.1 | `lab::doc`: the document and the HTML, Markdown and LaTeX writers; A1 | done |
| 205.2 | The procedure: the journal's entries with the vessels' contents, the merge, its wording; kept with the screen's work | done |
| 205.3 | `Ui::lab_report`: the sections from the screen and the procedure | done |
| 205.4 | `lab/zip.hpp` (stored, CRC-32, reader); the bundle and its manifest; `chem_tool submit` and `submission` (D10) | done |
| 205.5 | The screen: the export panel's formats, "submit"; the C API; the host's dialogs | done |
| 205.6 | GAME_SPEC §13.9, §14, §18; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Fixes on the way

- **The replay made a submission's mark twice.** A replaying screen meeting a recorded mark writes one itself (a
  host's `mark_journal`), and its own press of "submit" wrote another: D10's first run said "the replaying screen wrote
  more than was recorded". A submission's mark is now `"by": "submit"` (the journal's `mark` record gains the key),
  and the replay leaves it to the press.
- **The report's body as a member of the screen's `Impl`** shadowed its members (`text`, `held`, `view`): it is a free
  function of the `Impl`.

## Open

- The procedure begins where the journal does: a game resumed from before Stage 205 has no entries for what was done
  before it.
- The LaTeX is not compiled in any gate (no TeX on the machine or the runners): A1 holds its structure. A TeX
  installation on a runner would let a gate compile every report.
- `resume.json` is most of a bundle (the lab's save: 260 KB of the cost play's 350 KB); stored, not compressed, as
  chosen.
