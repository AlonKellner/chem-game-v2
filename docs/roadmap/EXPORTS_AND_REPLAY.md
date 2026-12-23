# Exports and replay

**Requirements:** R-EXP-1 to R-EXP-6 (`REQUIREMENTS.md`).

> **The community pivot (2026-12-06, Stage 231).** Kept in full: the exports (§3), the journal and its replays (§2),
> the lab report and every writer (Markdown, HTML, LaTeX, Word). **Retired in Stage 231:** the submission bundle
> (§3's row, §7 step 5's second half), what the instructor sees (§4) and the class. **Dropped:** the LMS (§5, T-EXP-7;
> R-EXP-6). Replays go on in the community tracks: the replay library (T-COM-3), side-by-side replays (T-COM-4) and
> comparisons (T-COM-5) (`COMMUNITY.md`; R-EXP-5 rewritten).
**Status** (2026-12-21): built (T-EXP-1 to T-EXP-5, Stages 145 to 206; the community's replays, Stages 236 to 255), but
for §3's snapshot on the screen and PNG plots; each step's stage is in §7.
**Stage:** 141 (2026-12-02).
**Research**, with every hook's file:line, the size estimate, LMS standards and privacy law:
`research/R7_exports_replay.md`.

The user, 2026-12-02: "Your ideas of extensive exports, both of bench collected data and lab activity replay info
are very good and required."

The ideas it endorsed:
- CSV from the notebook, so students analyse their data as in a real lab.
- A replay of what each student did, so a professor sees where a student went wrong and what mistakes are common
  across a class.
- Grades sent back to the learning-management system.

## 1. What exists today

(As of Stage 141. Every "None" and "Never saved" below has been built since: §7.)

| | Today | Where |
|---|---|---|
| Notebook | `NoteEntry{step, ticks, label, Quantity, value, unit, instrument}` and loggers; the last 2000 are kept, and a drop is silent | `lab.hpp:242-260`; `lab_impl.hpp:92` |
| Notebook export | **None.** The notebook is in `LabView` (`lab.hpp:335`) and leaves only inside a whole save (`lab_save.cpp:172-184`, through `cg_lab_save` and `cg_ui_take_export`); no report and no C API call of its own carry it | |
| Screen-only work | Report answers, predictions, report checks, plot axes and fit, calculator fields, planner route. **Never saved** | `ui_impl.hpp:474-513` |
| Saves | `chem-save/1`, bit-exact (D2); the debug panel's "export" writes one | `lab_save.cpp`; `cg_ui_take_export` |
| Digest | SHA-256 of the state. It **leaves out where things stand** | `lab_report.cpp:552`; GAME_SPEC.md:3612-3615 |
| Sessions | `chem-session/1` scripts; `chem_tool run --record` writes `{i, do, step, digest}` lines | `native/hosts/headless/run.cpp:160-170` |
| Plays | `chem-play/1`: scripted pointer targets, for tests and timing | `play.hpp:9-22` |
| Recording a player | **None** | |
| Wall-clock time | Only in the export's file name | `native/hosts/godot/chem_lab.cpp:413` |

## 2. The replay: a journal of the lab

### 2.1 Why it can be exact

Nothing nondeterministic reaches the lab's state:
- There is no `rand`, `random_device` or `time()` in the core or the lab.
- A hand's miss comes from the bench's seed, which is state.
- Of the screen's threads, picture capture never touches the lab, and the stepper (Stage 164: the frame's steps on
  a thread of their own) runs the lab's own steps one after another, the screen's thread waiting for it before
  anything else touches the lab: a command still lands between whole steps, after the steps a frame held.

**What the frame budget decides.** The screen's frame budget (`ui.cpp:403-412`) decides only how many steps a frame
runs. With `whole = true`, which the screen always uses, a step's length does not depend on the ticks asked for
(`lab_step.cpp:278-280,334-339`). So the k-th step after a state is the same whatever frame it falls in.

**So the journal needs only:**
- each `Lab::run` call's `longest` and `done` (the clock's ticks it ran: with whole steps they fix where each step
  ends, so a count of steps adds nothing, and would mean nothing once parts of a bench step by their own guides:
  `REDESIGN.md` T-CORE-12; Stage 146, agreed with Stage 145's session);
- every command;
- every replacement of the lab.

With these it reproduces the digest bit for bit. Invariant D1 (GAME_SPEC.md:4818) already promises this. Runs at
one speed with nothing between them merge into one record (D1 again), which keeps the journal small.

**The limit.** Bit-exactness is the design across architectures: every chem target is built with
`-ffp-contract=off -fno-fast-math` (`native/cmake/fp.cmake`, since Stage 0; MSVC's `/fp:precise`), and the core
computes its own `exp` and `log`. The check on other architectures is Stages 191, 254 and 257's: the same bits on arm64,
x86-64 and wasm (R-CORE-3, met). (Corrected at Stage 146: this paragraph said the build set no such flag.)

### 2.2 Where it hooks

**At the lab, not at `Ui::Impl::act`.**
- Two paths bypass `act`: a play's commands (`play.cpp:109`) and the headless speed tool (`speed.cpp:48`).
- So `Lab::set_journal(JournalSink*)` takes calls from `Lab::command` (`lab_commands.cpp:2549`), `Lab::run`
  (`lab.cpp:709-724`) and `Lab::advance` (`lab.cpp:734-749`).
- The sink belongs to one lab instance, so scratch copies (`ui_menu.cpp:265`, `lab_controls.cpp:223`,
  `lab_save.cpp:796`) stay silent with no special case.

**Lab replacement is the screen's decision, and the screen logs it:**
- opening (`ui.cpp:15`);
- reset and choosing an experiment (`ui_reports.cpp:532`);
- the two **rollbacks** of a supply copy (`ui_controls.cpp:371`, `ui_press.cpp:46`).

**Correction to an earlier assumption: the two rollbacks are not undo.** One of them rewinds the bench's clock over
the frames that ran while a copy was in hand. Undo is an ordinary `restore` command (`ui_input.cpp:243-258`).

### 2.3 Format: `chem-journal/1`

One JSONL stream, compressed as a whole, with three layers:
1. **The lab layer** (required, exact): `cmd`, `run`, `adv`, `open`, `load`, `fail`. Replayed headless.
2. **The screen layer** (optional, for a visual replay): input (pointer, keys, zoom, pan), each frame's seconds, and
   the screen's settings.
3. **Marks and checkpoints:**
   - each mark holds a digest plus `sha256(save())`, since the digest leaves out positions;
   - a `chem-save/1` checkpoint is taken every 5 minutes, at a quiet moment, plus at every `open` and `load`;
   - with each checkpoint goes a small `chem-screen/1`: view, speed, panels, the report's answers, plot axes, and the
     tutorial's step. That is also the first save of the screen-only work.

**The header** names:
- the build, the data hash, the architecture and the host;
- the bench or save it starts from, with its **seed** (R-SEED-1: a fresh seed is recorded here, so a session with
  per-reading noise still replays exactly);
- the limits the file declared (`EDITOR.md` §2.7);
- the experiment, the tutorial's hash and the mode;
- the consent scope;
- an LMS-issued pseudonym, or nothing (dropped with the LMS, 2026-12-06; the replay library takes a player's name
  from the host's settings, T-COM-3);
- (T-COM-1) the level's identity: `level: {id, sha256, files}` at each open (`COMMUNITY.md` §3).

**Size for 3 hours**, as estimated in the research:
- the lab layer: about 0.7 MB compressed, checkpoints included;
- the screen layer: about 1–1.5 MB.

That is about 2 MB, comparable to a Doom demo's 140 B/s. Writing is buffered and flushed at each checkpoint, so the
journal doubles as crash recovery.

### 2.4 Checking a replay: invariant D5

- **Marks:** after every command the digest is compared; at each checkpoint and `load`, the save's hash too.
- **On a mismatch** the report gives the first record that differs and the checkpoint before it, as Factorio's
  desync reports do.
- **A new invariant, D5: "a journal replays to its marks."** It joins GAME_SPEC §18 with a self-test on a corrupted
  journal (one run with a step too many; one command with a digit changed).
- **The gate** replays a recorded play's journal headless.
- **Across builds** a replay is advisory, as `make sessions` re-records after a physics change. Long-lived records
  therefore keep their derived analytics and exports, computed when they were made.

### 2.5 The replay's interface

- `lab::Replay`: `open`, `step_to(n)`, `seek(seconds)` (the nearest checkpoint, then forward), `verify()`.
- `Ui::open_replay(journal)`. The screen takes its runs from the journal instead of the clock, and ignores live input
  except the replay's controls: pause, speed, seek and scrub.
- **The probe** reads rays under a wall-clock budget, but its reading never enters lab state. A replay either logs
  each frame's ray count or lets the probe settle at its own pace.
- `chem_tool replay FILE [--verify] [--to N] [--export DIR]` serves batch use and CI.

## 3. The exports

| Export | Format | Contents |
|---|---|---|
| Notebook | `chem-notebook/1` JSON; CSV (long); CSV (wide: one row per logger moment, one column per label) | index, step, seconds, label, item, quantity, value, unit, source (instrument, truth or written), resolution, **uncertainty**, the instrument's model. Uncertainty is derived at export time from the instrument (`instruments.hpp:16-43`), as GUM type B: u = √(a²/3 + r²/12). Truth entries say "exact (model)". The export states how many entries were dropped by the 2000 cap. **Done: Stage 145** (the 2000 cap stated, not a count of the dropped) |
| Plot | SVG (PNG optional, rasterised by the host) | Written from the plot's data (`plot_points`, `ui_notebook.cpp:238-270`), not scraped from the draw list: axes, ticks, transforms, points, the fit and its equation. **Partly: Stage 145** (SVG)**; left: PNG.** |
| Report | `chem-report/1` JSON, CSV, Markdown | Per item: prediction, answer, truth, ideal, tolerance, within, and when checked. The truth and ideal are hidden in a student's export until checked, or as the instructor sets. **Done: Stage 145** |
| Lab report | Markdown, then single-file HTML with inline SVG | Aim, equipment (with each instrument's resolution), **a procedure generated from the journal** ("14:02 poured 25.0 mL of HCl into the flask"), data, plots, calculations, results, and warnings. **Done: Stages 205, 206** (LaTeX and Word too) |
| Spectrum | CSV | The probe's 401 bins: nm, mean, rays, sd, sem and the shown curve, with its aim and whether it has settled. The spectrophotometer exports what the student measured; a full scan is an instrument feature of its own. **Done: Stage 145** |
| Snapshot | `chem-save/1`, `Lab::report()` JSON, and per-item composition CSV | Offered on the screen, not only in the debug panel. Withheld while a file declares `debug: false` (`EDITOR.md` §2.7). **Open** (the save still leaves by the debug panel alone) |
| Submission | `chem-submission/1` zip | **Retired in Stage 231** (built in Stage 205). Was: the journal, its checkpoints, the report, notebook CSVs, SVGs, and a manifest with hashes |

CSV is written as RFC 4180, UTF-8 with a BOM (so "°C" survives Excel), with a dot as the decimal separator. Values
are printed both round-trip and as shown. A decimal comma for a localised export is `TEACHING.md` §7's concern.

**The host writes the files.** The core never touches the filesystem (the split at `chem_lab.cpp:406-427`). The C
API gains borrowed-view exports and the journal's calls:
- exports: `cg_lab_notebook(format)`, `cg_ui_report_export(format, reveal)`, `cg_ui_plot_svg`, `cg_ui_probe_csv`,
  `cg_ui_lab_report_doc(format)`, `cg_ui_take_exports`;
- the journal and replay: `cg_ui_journal_start`, `cg_ui_journal_take`, `cg_ui_journal_stop`, `cg_replay_open`,
  `cg_replay_seek`, `cg_replay_verify`, `cg_ui_open_replay`.

The Godot host writes them to `user://exports/…` in C++, as `ChemLab::keep_export` already writes a save (`chem_lab.cpp:406-427`): the GDScript budget is at 300 of 300 lines.

## 4. What the instructor sees

**Retired in Stage 231** (built in Stages 211, 218, 222: `lab::analytics`, `chem_tool class`, the class panel; D11,
D13, D15). Kept from it: a procedure's steps and the edit distance between two (`lab/procedure.hpp`), which the
side-by-side tracks read; and the pattern of many replays read a little each frame, the replay library's loader
(T-COM-3).

Everything here is computed by replaying headless and reading `LabView` along the way. Nothing more is collected.
The derivations live in an engine-free, tested `lab::analytics`, used by both the service and the game's own
instructor mode.

- **A timeline per student:**
  - lab time against real time;
  - commands by item;
  - notebook entries;
  - warnings;
  - tutorial steps passed and failed;
  - report checks;
  - a visual replay from any moment.
- **The outcome per student:** report items within tolerance, the signed distance from the truth, predictions
  against results, and whether the final state is `conserved`.
- **Mistakes across the class**, by experiment:
  - refused commands, grouped by reason;
  - dangers (bursts, overflows, spills) and invariant stops;
  - the steps with the most failures or the longest dwell;
  - common wrong answers;
  - deviations from the reference procedure (an edit distance over command sequences);
  - rollbacks, a sign of interface confusion.
- **Time on task:** active time (input within 60 s), lab time simulated, time per step, and time to the first
  reading.
- **Instruments:** which were used, how many readings, loggers, plots and fits.
- **Integrity:** a journal that does not verify, a build mismatch, or a gap.

## 5. The learning-management system

**Dropped 2026-12-06 (Stage 231; T-EXP-7, R-EXP-6).**

- **LTI 1.3 with Assignment and Grade Services and Deep Linking is required.**
  - Canvas, Moodle, Blackboard and D2L are certified for LTI Advantage
    ([1EdTech](https://www.1edtech.org/standards/lti); confirm in the product directory).
  - Deep Linking lets an instructor pick an experiment and its settings inside the tool.
  - Names and Roles is used without names where possible.
- **A desktop game needs a small web service.** The service-to-LMS calls are signed with the tool's private key,
  which cannot live safely in a desktop binary. So the pattern is:
  1. The LMS launches the tool's web page.
  2. The page hands off to the game with a one-time code (`chemlab://launch?code=…`, or a pasted code).
  3. The game uploads its submission to the service.
  4. The service **verifies it by replaying the journal headless**, then posts the grade.

  A grade derived from a replayed state cannot be faked by editing the report file. That is the strongest reason to
  make replay exact.
- **Offline, without a service:**
  - The student uploads the submission bundle as an ordinary assignment file.
  - The instructor opens it in the game, or runs `chem_tool` over a folder.
  - Integrity is by replay, not by signature: an HMAC key cannot be secret in a desktop binary.
- **xAPI and Caliper are optional.** The service can turn the journal into a few hundred semantic statements
  ("poured 25 mL HCl into flask", "answered item 3: within tolerance") for an institution with a learning record
  store.

## 6. Privacy

Written for a classroom (FERPA, an institution's consent). Since the pivot what remains is the journal's own rule:
it holds no names, times or fingerprints; a player's name, for the replay library, is what the player sets and
chooses to share.

- **The law.** Under FERPA, activity logs tied to a student are education records, and the game is the institution's
  processor: no secondary use, deletion and export on request. GDPR's minimisation and protection by default apply;
  consent is weak between a student and an institution. COPPA applies under 13.
- **What the journal never holds:**
  - names, e-mails, or an LMS id in the clear (it uses an opaque pseudonym);
  - absolute times (it uses relative ones; the service stamps the submission);
  - paths and hardware fingerprints beyond the architecture and build that replay needs.
- **A student can still type a name into a note label,** so the journal is treated as personal data.
- **Defaults:**
  - journaling is local only;
  - sending is off until an institution's launch enables it;
  - a visible recording mark;
  - the student can review and delete local journals and read exactly what a bundle holds (plain JSONL and CSV);
  - retention is set by the institution.

## 7. Order of work

1. **Notebook, report and plot exports.** Small, independent, and useful at once. **Done: Stage 145** (T-EXP-1);
   left: the snapshot on the screen, PNG plots (§3).
2. **Saving the screen-only work** (`chem-screen/1`): report answers, predictions, plots. **Done: Stage 196** (T-EXP-2).
3. **The lab journal, its replay, and D5.** **Done: Stage 186** (T-EXP-3).
4. **The screen layer and the visual replay.** **Done: Stages 200, 202** (T-EXP-4).
5. **The lab report document and the submission bundle.** This gives the offline LMS route. (**Done: Stages 205,
   206**, T-EXP-5; the bundle retired in Stage 231, the report kept.)
6. **`lab::analytics` and the instructor mode.** (**Done: Stages 211, 218, 222; retired in Stage 231**, T-EXP-6.)
7. ~~**The LTI tool service.** Optionally xAPI.~~ **Dropped (the community pivot, 2026-12-06)**, T-EXP-7.
8. **Then the community's replays:** T-COM-1 (the level in the journal), T-COM-3 (the library), T-COM-4 and T-COM-5
   (side by side) (`COMMUNITY.md` §4). **Done: Stages 236, 243, 249, 250, 255**; left, the library's several journals
   chosen at once.

## 8. Open: questions for the user

1. Should the screen layer always be recorded (about 1–1.5 MB per 3 hours), local only by default?
2. ~~Floating point across architectures: add `-ffp-contract=off`?~~ **Closed (Stage 146):** the flag is set on every
   target since Stage 0 (§2.1, The limit); the same bits on a second architecture and on wasm since Stage 257 (R-CORE-3).
3. Should the spectrophotometer export only what was measured, or gain a scan?
4. Should the notebook's 2000 cap rise, or should the state keep a count of dropped entries? Either is a save change.
5. Should a student's export show the report's truth: hidden, after checking, or as the instructor sets? (Since
   Stage 214, a level's rule `report_truth` sets it.)
6. ~~LMS scope: the offline bundle first, then an LTI service? Who hosts the service?~~ **Dropped** with the LMS
   (2026-12-06).
7. Is the clock rewind on a supply copy's rollback (`ui_controls.cpp:371`) intended? Analytics must allow for lab time
   that runs backwards. (Stage 186: the journal records a rollback as what it is, the lab replaced by its earlier
   save, `open` with why `rollback`; so a replay is exact either way, and analytics can tell the rewind apart.)
