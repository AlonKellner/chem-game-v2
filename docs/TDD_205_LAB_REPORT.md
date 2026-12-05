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
| `journal.jsonl` | the session's journal, whole (from the host's file), its mark last |
| `resume.json` | where the game stood (`chem-resume/1`) |
| `report.html`, `report.md`, `report.tex` | the lab report (Stage 206: `report.docx`) |
| the Stage 145 exports | `notebook.json`, `notebook.csv`, `notebook-wide.csv`, `plot.svg`, `report.json`, `report.csv`, `spectrum-*.csv` |

**Verified by replay**: `chem_tool submission BUNDLE` checks the manifest's hashes, replays the journal through a
screen (D9) to its mark, and writes the lab report again from the replay: the bundle verifies where every entry's hash
holds, the replay reproduces every record, and the report it writes is the bundle's, byte for byte. A report edited
by hand, or a journal edited, is found.

### 2.5 On the screen, and the host

- **The notebook's "export"** opens a small panel: a box for each format (the lab report as HTML, Markdown, LaTeX;
  Word in 206; the data as CSV, JSON, SVG), as last chosen, and "save to…". The host asks where (a folder, its native
  dialog, the last folder chosen first) and writes the files chosen there; cancelled, nothing.
- **"submit"** (beside it): the journal marked; the host asks where to save the bundle (a file, its native dialog,
  named `<experiment>-<lab time>.zip`), writes it there, and keeps the journal (renamed `.jsonl` at once, as a "keep"
  would). Cancelled: nothing is written, the journal not marked.
- **The C API**: `cg_ui_export_formats` / `cg_ui_set_export_formats` (the boxes), `cg_ui_take_exports` (as now, the
  files chosen), `cg_ui_take_submit_asked`, `cg_ui_submission(ui, journal_text)` (the bundle's bytes),
  `cg_ui_lab_report(ui, format)`.
- **The Godot host**: the folder and file dialogs (`DisplayServer::file_dialog_show`; a test sets the path instead),
  the last folder remembered in `user://settings.json`.

## 3. Invariants

**D10 (Stage 205): a submission verifies by replay.** A bundle written by the screen holds its entries' hashes, its
journal replays through a screen to its mark (D9), and the lab report written from the replay is the bundle's, byte
for byte. Its self-test: an entry changed by a byte, a report's number edited, a journal's command changed: each found,
named.

**A1 (Stage 205): each writer is its format's.** Every lab report of the shipped experiments' plays, written as HTML,
is well-formed XHTML-compatible markup (a strict parse); as LaTeX, its braces and environments balance and it holds no
unescaped special; as Markdown, every table's rows have the header's columns; the zip reads back to its entries (its
own reader, and `unzip -t` in a ctest where present). Its self-test: an unescaped `&`, `%`, `|` in a label is found.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 205.1 | `lab::doc`: the document and the HTML, Markdown and LaTeX writers; A1 | |
| 205.2 | The procedure: the journal's entries with the vessels' contents, the merge, its wording; kept with the screen's work | |
| 205.3 | `lab::lab_report`: the sections from the screen and the procedure | |
| 205.4 | `lab/zip.hpp` (stored, CRC-32, reader); the bundle and its manifest; `chem_tool submission` (D10) | |
| 205.5 | The screen: the export panel's formats, "submit"; the C API; the host's dialogs | |
| 205.6 | GAME_SPEC §13.9, §14, §18; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open

- The procedure begins where the journal does: a game resumed from before Stage 205 has no entries for what was done
  before it.
