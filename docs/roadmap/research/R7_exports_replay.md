> **Research notes, Stage 141 (2026-12-02).** Gathered by a research agent for the roadmap set (`../README.md`) and kept
> as written: not reviewed line by line. Claims marked [unverified] or (verify) were not confirmed at their source;
> nothing here enters `data/` until its row is verified (`docs/DATA_SOURCES.md`). File:line references are to main at
> e4a9352 (GAME_SPEC 0.137.1).

# R7: Exports and replay (research for the design document)

Tree read: `.claude/worktrees/stage-139` at `e4a9352` (main, GAME_SPEC 0.137.1). Paths below are relative to that
tree. Nothing was built or run. The only outside-the-repo look was at the sizes of the local Godot export saves.

---

## 0. Summary

- **The lab is replayable as it stands.** No source of nondeterminism reaches lab state. The only real-time
  input is the screen's frame budget (`ui.cpp:403-412`), and it decides only how many steps a frame runs. It does
  not change what each step is: with `whole = true`, a step's length does not depend on the ticks asked for
  (`lab_step.cpp:334-339`, `:278-280`). So **a journal that logs, for each `Lab::run`, its `longest` and the steps
  it ran (plus every command string and every lab replacement) reproduces the digest bit for bit.** Invariant D1
  (GAME_SPEC §18, `GAME_SPEC.md:4818`) already promises this: the same digest however steps fall into frames, and
  whether or not they are checked.
- **Hook at the Lab, not at `Ui::Impl::act`.** Two call sites bypass `act`: `play.cpp:109` and the headless
  `speed.cpp:48` both call `ui.lab().command(...)` directly. Lab replacement happens in five places in the Ui.
- **Verification needs more than the digest.** The digest leaves out "where things stand" (`GAME_SPEC.md:3612-3615`),
  so a mark should also hash `save()`.
- **Two corrections to the brief:**
  - The two `Lab::load` sites are not undo. They are **rollbacks of a supply copy**, and one of them **rewinds the
    clock** over the frames that ran while the copy was in hand.
  - The undo key is an ordinary `restore` command (`ui_input.cpp:243-258`).
- **Size:** about 1 MB compressed for a 3-hour session, all layers included (§4).
- **Exports need a small C API:**
  - the notebook (it is already in `LabView`, `lab.hpp:335`, but no C function reaches it);
  - the screen's report checks;
  - the probe's spectrum;
  - the journal itself.
- **A desktop game takes part in an LMS through a small web service.** LTI 1.3 is a browser OIDC flow. The
  service-to-LMS calls need a private key that cannot live safely in a desktop binary. An offline-file fallback
  (signed journal and report uploaded as an assignment submission) covers the case where no service is running.

---

## 1. Verified facts (with corrections)

| Claim in the brief | Status | Where |
|---|---|---|
| `NoteEntry{step, ticks, label, Quantity, value, unit, instrument}` | ✔ | `native/game/include/lab/lab.hpp:242-251` |
| `NoteLogger{label, Quantity, every_s, next}` | ✔ | `lab.hpp:254-260` |
| The last 2000 entries are kept | ✔ `NOTEBOOK_MOST = 2000` | `native/game/src/lab_impl.hpp:92`; enforced at `lab_commands.cpp:2290-2292` |
| Commands `note`, `record`, `log`, `unlog`, `erase` | ✔ | `note` at `lab_commands.cpp:2282-2294` (label ≤ 24 characters, finite value, optional unit); the others at `:2296-2330+` |
| Notebook helpers | ✔ | `notebook.hpp:18` `reading`, `:22-27` `LineFit`/`fit_line`, `:30-32` `AxisTransform`/`transformed`, `:38` `evaluate` |
| Notebook not in `Lab::report` | ✔ | `lab_report.cpp:337-544`, no `notebook` key. **But it is in `LabView`**: `lab.hpp:335-336`, filled at `lab.cpp:893-894`. No C function returns it (`chem_api.h` has `cg_lab_report` and `cg_ui_report` → `lab().report()`, `chem_api.cpp:775`). |
| Saved under `bench.notebook` | ✔ | `lab_save.cpp:172-184`: pages with each value as its bits, loggers with `every` as its bits |
| Screen-only state never saved | ✔ | `ui_impl.hpp:474-513`: report `answers`, `guesses`/`predictions`, `report_checks`, `plot_x/y`, `plot_tx/ty`, `plot_fit`, `note_label/value`, calculator fields, planner route |
| Digest is SHA-256 | ✔ | `lab_report.cpp:552-` |
| **The digest leaves out positions** | **new** | `GAME_SPEC.md:3612-3615`: "Where things stand is not in it." |
| `chem_tool run --record` writes JSONL `{i, do, step, digest}` | ✔ | `native/hosts/headless/run.cpp:160-170`; golden files in `bench/sessions/demo.jsonl` (26 lines) and `pressure.jsonl` |
| Every screen action goes through `Ui::Impl::act` | **Partly** | `ui_controls.cpp:350-356` is the screen's only `lab->command` call, but `play.cpp:109` (a play's `"do"`) and `native/hosts/headless/speed.cpp:48` call `ui.lab().command` directly. `Ui::lab()` returns a mutable `Lab&` (`ui.cpp:477`). |
| Time advances per frame through `Lab::run` | ✔ | `ui.cpp:365-429`: `longest = llround(speed × STEP_TICKS)`, `whole = true`, `stop_on_ring = true`, `most_steps` from the budget (`fits()`, `:405-412`), one checked step a frame (`:387`) |
| The guide (step length) is state | ✔ | Saved when it is not 1/60 s (`lab_save.cpp:164-165`, loaded at `:562`) |
| Lab replacement: "undo" | **Corrected** | `ui_controls.cpp:371` (`settle_fresh`: a supply copy put nowhere is rolled back to `fresh_undo`, the save taken at the press, `ui_press.cpp:533-541`) and `ui_press.cpp:46` (a copy dropped on equipment and refused is rolled back). Neither is an undo. The **undo key** sends `{"do":"restore"}` (`ui_input.cpp:243-258`), an ordinary command. |
| Reset and reopen | ✔ | Reset `ui_press.cpp:358-369`; experiment `ui_menu.cpp:99-111`; both go through `Ui::Impl::begin` (`ui_reports.cpp:532`); the first open is `ui.cpp:15` (a bench or a `chem-save/1`) |
| Debug single step | ✔ | `ui_reports.cpp:377-395`: `lab->advance(1, why, true)`, checked |
| A hand pour sends `pour` each frame | ✔ refined | `ui.cpp:342-363`: a `pour` command only on frames where the tilt changed. The tilt rises over `TILT_SECONDS = 2.5` and falls over `UNTILT_SECONDS = 0.6` (`ui_impl.hpp:394-396`), so at most about 190 commands per pour. `rate` is a double computed from frame seconds (wall time). |
| A scratch lab that must **not** be journaled | **new** | `ui_menu.cpp:265-266` (`guided_commit` tries a command on `Lab::load(lab->save())`). The same pattern appears in `lab_controls.cpp:223` and `lab_save.cpp:796`. |
| Wall-clock time only in the export filename | ✔ | `native/hosts/godot/chem_lab.cpp:406-427` (the path has no `src/`); the name is at `:413` (`get_unix_time_from_system() × 1000`). The budget is `LAB_STEP_BUDGET_MS = 3.0` (`chem_lab.cpp:40`, set at `:205`). A frame is `cg_ui_frame(ui_, playing ? 1/120 : delta)` (`:282`). |
| The Ui's clock can be injected | **new** | `Ui::set_clock` (`ui.hpp:139`; default `steady_clock`, `ui_impl.hpp:309`) |
| An existing input-replay format | **new** | `chem-play/1` (`native/game/include/lab/play.hpp:9-22`): pointer targets, frames, buttons, zoom, typing, `do` commands, marks, shots. It is a script of named targets, not a recording of raw input. |

Other sources of nondeterminism checked:

- No `rand`, `random_device` or `time()` in `native/game/src` or `native/core/src`.
- The hand's miss is drawn from the bench `seed` (`instruments.hpp:49`), which is state and part of the digest
  (`lab_report.cpp:560-562`).
- Environment variables read: `LAB_CHECK` (`lab_impl.hpp:70`; D1 says checking does not change state),
  `CHEM_GUIDE_TRACE` (`lab_step.cpp:305`, prints only), `LAB_THREADS` and `LAB_O4_PRINT` (optics only).
- The only thread in the screen is the async picture capture (`ui_notebook.cpp:459`), which never touches the lab.
- `Lab::set_step_ticks` and `set_guide_limits` are "not state" (`lab.hpp:409-418`). The screen never calls them;
  only `converge.cpp:55-77` does.
- **Floating point across machines:** `native/CMakeLists.txt` sets no `-ffp-contract` or `-ffast-math`. Clang's
  default `-ffp-contract=on` may fuse multiply-adds on arm64 but not on baseline x86-64. **Bit-exact replay is
  therefore guaranteed only for the same binary on the same architecture.** `math.hpp` (no libm, ctest
  `core_no_libm`) removes the libm half of the problem. Fiedler's rule (same compiler, same architecture, strict
  settings) applies, as does Frontier's GDC 2024 advice to take extreme care (§10).

---

## 2. Is `Lab::run` under a wall-clock budget deterministic, given its logged step count?

**Yes.** The argument:

1. **`Lab::run`** (`lab.cpp:709-724`) clamps `longest ≥ 1` and calls `Impl::run_for` (`lab_step.cpp:334-347`).
   - That loops `guided_step(o.whole ? o.longest : min(o.longest, ticks - done))` until
     `done ≥ ticks`, `steps == most_steps`, or (with `stop_on_ring`) a ring.
   - With `whole = true` (always so on the screen, `ui.cpp:390`), **the argument does not depend on `ticks` or
     `done`**.
2. **`guided_step`** (`lab_step.cpp:277-293`) sets
   `h = min(guide, limit)` with `limit = max(1, min(longest, slowed, until_event(), hand_longest()))`, then
   stretches `h` to `limit` when `limit - h < GUIDE_LEAST`.
   - `guide`, `until_event()` and `hand_longest()` are state.
   - `slowed` reads `sim->step_ticks()`, which the screen never changes.
   - So the k-th step after a state S is the same whatever frame it falls in.
3. **The budget** (`spent()` and `fits()`, `ui.cpp:403-412`) only decides how many `run` calls a frame makes and
   their `most_steps`. Splitting N steps differently gives the same N steps (D1, `GAME_SPEC.md:4818`; ctest
   coverage per the spec's Stage 7 row).
4. **Checking** alternates (`ui.cpp:387`, first step checked). D1 covers checked against unchecked.
   - The one way checking changes state is `broken`: a violation found stops the lab.
   - A replay that checks more steps can only find a violation the original missed, which is worth reporting.
   - A replay that checks fewer steps can miss a recorded failure. So **log failures explicitly** (`ok == false`,
     with `why`).
5. **The tutorial path** (`ui.cpp:419-429`) runs a second at a time and calls `refresh()` and `follow()` between
   runs.
   - `follow()` → `settle_fresh()` (`ui_reports.cpp:504-505`) can **replace the lab in the middle of a frame**
     (the rollback).
   - `tutorial->follow` can change `held()` and stop the loop.
   - Both are visible to a Lab-level journal: the rollback as a replacement, `held()` only as a smaller step
     count.

**What replay needs per run record:** `longest`, `steps` (the step delta) and `done` (ticks).

- Replay calls `run(done, why, {stop_on_ring: true, longest, whole: true, most_steps: steps}, &ran)` and asserts
  `ran == done` and that the step delta equals `steps`.
- Because every step has `h > 0`, the cumulative `done` reaches the logged value exactly after the same step.
- **Consecutive run records with the same `longest` and nothing between them can be merged into one** (D1). This
  is what makes the log small.

---

## 3. The recorder (design)

### 3.1 Layers

1. **The lab journal** (required; exact): everything that changes lab state. Replaying it reproduces the
   digest after every record. It uses headless `chem_tool` and needs no screen.
2. **The screen journal** (optional; for visual replay): raw input (pointer, keys, wheel/zoom/pan) and each
   frame's `seconds`. Fed to a `Ui` whose lab steps come from layer 1 instead of its budget, it reproduces what
   was on the screen.
3. **Checkpoints and marks:** `chem-save/1` snapshots for seeking, and digest plus save-hash marks for checking.

**One file, one ordered stream.** Every record carries a global sequence number and the frame index. Records stay
in the order they happened, because inside a frame the order matters: `pour` commands (`ui.cpp:359`), then the
runs, then the tutorial's mid-frame rollbacks, then `follow()` at the end (`ui.cpp:448`). Layer-1 replay filters
the screen records out.

### 3.2 Format: `chem-journal/1` (JSONL, gzip or zstd as a whole)

- **Text, not binary.** It matches `chem-session/1` and the `.jsonl` records, it diffs, and the screen layer
  compresses about 8–10×.
- **Doubles** are written as their bits, as saves already do (`bits(...)` in `lab_save.cpp`), or in nlohmann's
  round-trip form.

Header:

```json
{"format":"chem-journal/1","build":"<cg_build_name()>","api":<cg_api_version()>,"data":"<hash of the embedded tables>",
 "arch":"arm64","host":"godot|headless","screen":[1920,1080],"budget_ms":3.0,"check":"first-of-frame",
 "start":{"bench":<bench JSON inline, 2–12 KB> | "save":<chem-save/1 inline>},
 "catalogue":"<sha256>","experiment":"<id>","tutorial":"<sha256>","strict":true,"progress":[...],
 "consent":{"scope":"local|class","policy":"<id>"}, "pseudonym":"<LMS-issued opaque id or empty>"}
```

Records (`n` = sequence, `f` = frame):

| `k` | Meaning | Fields | Source |
|---|---|---|---|
| `cmd` | `Lab::command` | `json` (the exact string passed), `ok`, `why`, `step`, `ticks`, optionally `digest` | `lab_commands.cpp:2549` |
| `run` | `Lab::run`, merged | `longest`, `steps`, `done`, `rang`, `ok`, `why` | `lab.cpp:709` |
| `adv` | `Lab::advance` (debug step) | `steps`, `ring` | `lab.cpp:734` |
| `open` | a new lab from a bench | `bench` (sha256, or inline when it differs from the header's) | `ui.cpp:15`, `ui_press.cpp:360`, `ui_menu.cpp:99` |
| `load` | a lab replaced by a save | `of`: the `n` of the mark where that save was taken, plus `sha256(save)` | `ui_controls.cpp:371`, `ui_press.cpp:46` |
| `fail` | an invariant stopped the lab | `why` | `lab.cpp:715`, `lab_step.cpp:368-372` |
| `ui` | screen settings | `strict`, `tutor`, `choose`, `progress`, `infrared`, `budget` | `ui.cpp:491-663, 747, 759` |
| `in` | input | `p:[x,y,state]`, `key:[k,cp]`, `zoom:[x,y,f]`, `pan:[dx,dy]`, `view0` | `ui.cpp:24, 665, 674, 700, 713` |
| `fr` | a frame | `s` (seconds as bits), RLE `idle:n` for unchanged frames | `ui.cpp:337` |
| `mark` | a verification point | `digest`, `save_sha256` | §3.5 |
| `ckpt` | a checkpoint | offset of a sidecar `chem-save/1` (and `chem-screen/1`) | §3.4 |

A `load` record needs no save inline: the save it restores was taken at a point the replay itself passes.
`fresh_undo` is taken at the press (`ui_press.cpp:533`). The journal logs a `mark` with `save_sha256` there, and
the replayer keeps that save until the `load`.

**Things that must not be in it (privacy, §9):**

- real names, e-mail, an LMS user id in the clear;
- absolute wall-clock times (keep the frame index and seconds since start);
- machine and user paths (the Godot export path `chem_lab.cpp:418-424` includes the user's home directory once
  made global, `:424`).

### 3.3 Where to hook

**Lab level:** a new `lab/journal.hpp` with
`struct JournalSink { virtual void command(...); virtual void ran(...); ... }` and
`void Lab::set_journal(JournalSink*)`. Sink calls go in:

- `Lab::command` (`lab_commands.cpp:2549`, on both return paths);
- `Lab::run` (`lab.cpp:709-724`);
- `Lab::advance` (`lab.cpp:734-749`).

The sink attaches to a lab instance, so scratch copies (`ui_menu.cpp:265`, `lab_controls.cpp:223`,
`lab_save.cpp:796`) stay silent without special cases. Covering the Lab boundary also covers `play.cpp:109` and
`speed.cpp:48`.

**Lab replacement** (the Ui decides it, so the Ui logs it), and the sink re-attached:

- `Ui::open` (`ui.cpp:15`);
- `Ui::Impl::begin` (`ui_reports.cpp:532`; reset and experiments come through here, `ui_press.cpp:362`,
  `ui_menu.cpp:111`);
- the rollbacks at `ui_controls.cpp:371-372` and `ui_press.cpp:46-47`;
- the press save at `ui_press.cpp:32` and `:533` (a `mark` with the save's hash).

**Screen input:** the top of each public `Ui` method that takes input (`ui.cpp:24, 337, 491, 505, 513, 608, 631,
665, 674, 700, 713, 747, 759`). Logging in `Ui` rather than in `chem_api.cpp` keeps headless and plays covered.
The C API adds only start, stop and take.

**Checkpoint trigger:** at the end of `Ui::frame` (after `follow()`, `ui.cpp:448`) when the checkpoint is due and
the screen is quiet (§3.4).

### 3.4 Checkpoints (seeking)

- **Lab checkpoint:** `Lab::save()` every **5 minutes of wall time**, or 2 minutes of lab time at high speed,
  whichever comes first. Also at every `open` and `load`.
  - D2 (`GAME_SPEC.md:4819`) guarantees that load-and-continue equals the uninterrupted run, even in the middle
    of a step.
  - A seek loads the nearest earlier checkpoint and replays layer 1 forward. Steps cost what they cost in play,
    so a seek in a heavy scene can take as long as the stretch it skips. 5 minutes keeps that bounded.
- **Screen checkpoint:** the screen keeps state the save does not (`ui_impl.hpp:300-513`: view, speed, paused,
  owed, panels, drafts, report answers, plot axes, a copy in hand, a pour's tilt). Two options:
  - (a) **Quiet checkpoints only:** take one when nothing is in hand (`drag < 0`, `!pouring`), no editor is open
    (`draft.edit == None`) and no fresh copy is out. Then only a small `chem-screen/1` is saved: view, speed,
    paused, `owed`, `owed_speed`, open panels, notebook tab, plot axes and fit, report answers, guesses, notice
    filters, `strict`, tutorial step.
  - (b) A full Ui snapshot. Much larger and more brittle.
  - **Recommend (a).** It also gives the missing save for the screen-only work (the report answers and plot),
    which the brief's §2 exports need anyway.
- **Size:** local saves measure 52–277 KB raw, 5–11 KB gzipped (13 files in the user's Godot `saves/`). With
  36 checkpoints in 3 hours: about 5 MB raw, **about 0.3 MB gzipped**.

### 3.5 Checking a replay

- **After every `cmd`:** compare `digest` (cheap: SHA-256 over state; sessions already do it per command, D4,
  `GAME_SPEC.md:4821`).
- **At each `ckpt` and `load`:** also compare `sha256(save())`, which covers positions the digest leaves out.
- **On a mismatch:** report the first record that differs and the checkpoint before it (bisect between them).
  This mirrors Factorio's desync report, which keeps both sides' saves (§10).
- **A new invariant D5** ("a journal replays to its marks") belongs in §18, with a self-test on a corrupted
  journal (a `run` record with one step too many, a command with one digit changed). This follows CLAUDE.md:
  invariants over examples.
- **Across builds:** a journal names its `build` and `data`. On another build the replay is attempted but is
  "advisory". Mismatches are expected after a physics change, just as `make sessions` re-records goldens.
  - For long-lived records (an instructor reviewing last term), **the journal is not enough**. Keep the derived
    analytics (§8) and the exports (§5) computed at recording time, plus the checkpoints. The checkpoints load
    only on their own build (`cg_lab_load` refuses another build's data, `chem_api.h:127`).
  - Optionally, archive the build per term.

### 3.6 Size for a 2–3 hour session

Assumptions:

- 60 fps; 3 hours = 648,000 frames;
- about 1,500 gestures that become commands (one every 7 s);
- 100 hand pours of about 190 `pour` commands each;
- the pointer moving on about 40 % of frames.

| Part | Records | Raw | Compressed |
|---|---|---|---|
| Header with the bench inline | 1 | ≤ 15 KB | 5 KB |
| `cmd` (≈ 120 B each, digest 64 B included) | 1,500 + 19,000 pours | ≈ 2.0 MB | ≈ 200 KB |
| `run`, merged (breaks at each command, speed change and ring) | ≈ 21,000 | ≈ 1.2 MB | ≈ 120 KB |
| `mark`, `ckpt` lines | ≈ 1,600 | 0.2 MB | 0.1 MB |
| Checkpoint saves (sidecar) | 36 | ≈ 5 MB | ≈ 0.3 MB |
| **Lab layer total** | | **≈ 8.5 MB** | **≈ 0.7 MB** |
| `fr` + `in` as JSONL (idle frames run-length encoded) | ≈ 650,000 | ≈ 25–35 MB | ≈ 3–5 MB |
| The same as packed binary varints (seconds in µs, pointer deltas) | | ≈ 3–4 MB | ≈ 1–1.5 MB |

**Recommendation:** JSONL for the lab layer, and a compact binary chunk (or JSONL with zstd) for the screen
layer. All told **≈ 2 MB per 3 hours**, comparable to a Doom demo's 140 B/s (≈ 1.5 MB in 3 hours, §10).

**Write cost:** append to a buffered file; flush at every checkpoint. A crash loses at most the last few minutes.
The journal also serves as crash recovery: reopen at the last checkpoint and replay the tail.

### 3.7 Replay API (native, with C API mirrors)

- `lab::Replay::open(journal, why)`, then:
  - `step_to(n)`: apply records up to sequence n;
  - `seek(seconds)`: nearest checkpoint, then forward;
  - `verify()`: run to the end, checking marks;
  - `lab()`.
- **Visual replay:** `Ui::open_replay(journal)` with a flag that makes `Ui::frame` take its `run` records from
  the journal instead of `fits()`, the budget and the clock. Every `in` and `fr` record goes to the `Ui` as the
  host would give it. Under a replay the screen ignores live input except replay controls (pause, speed, seek,
  scrub).
- **The probe** (`Spectrometer::read`, `spectrometer.hpp:42-46`) reads rays under a wall-clock `more()`. Its
  curve depends "only on how many rays it has read", so log each frame's ray count (`k:"probe"`) or accept a
  replayed probe that settles at its own pace. Either is honest: the probe's reading never enters lab state.
- `chem_tool replay FILE [--verify] [--to N] [--export DIR]`: headless; for a teacher's batch processing and for CI.

---

## 4. Exports

### 4.1 Notebook → CSV and JSON

Source: `LabView::notebook` and `loggers` (`lab.hpp:335-336`).

Columns:

`index, step, seconds (ticks/6e7), label, item, what, measure, value, unit, source (instrument|truth|written), resolution, uncertainty, instrument_model`

- **Uncertainty** is not stored in a `NoteEntry`. Derive it from the instrument model at export time
  (`instruments.hpp:16-24`): `Balance{readability_g, linearity_g}`, `Meter{resolution, accuracy, time_constant_s}`,
  the conductivity meter's per-range resolution (`:33-43`), and the spectrophotometer's `resolution = 0.001`
  (`spectro.hpp:26`).
  - Report `u = sqrt(accuracy² / 3 + resolution² / 12)` (GUM type B, rectangular distributions), or simply the
    stated accuracy plus or minus half the resolution, which is what invariant I1 holds (`instruments.hpp:74-75`).
  - `written` entries (the `note` command) carry no uncertainty.
  - `truth` entries (benches without instruments) state "exact (model)".
- **CSV dialect:** RFC 4180; UTF-8 with a BOM, because Excel reads units like "°C" wrongly without it; a dot as
  the decimal separator; values printed round-trip (`%.17g`) or to the instrument's resolution (two columns:
  `value` and `value_shown`).
- **JSON:** `chem-notebook/1` `{bench, experiment, build, entries[], loggers[], plot:{x, y, tx, ty, fit:{slope, intercept, r2}}}`.
- **Wide CSV for spreadsheets:** one row per logger moment, one column per label (loggers of one interval write at
  the same moments, `lab_commands.cpp:2330+`). Students graph this directly.
- **The 2000-entry cap:** an export should say when entries were dropped (`dropped: n`).
  - Today the drop is silent (`erase(begin())`). The journal can recover dropped entries, because they are
    reproduced on replay.
  - Consider raising the cap for exports, or keeping a count of drops in state. That would be a save-format
    change, so gate it.

### 4.2 Plots → SVG (and PNG)

- The plot is computed by `plot_points()` (`ui_notebook.cpp:238-270`) with `transformed` and `fit_line`, and
  drawn into the draw list (`ui.hpp:26-53`: Rect, Outline, Line, Polygon, Circle, Text, Image).
- **SVG:** do not scrape the draw list. Write it from the same data: axes, ticks, points, the fit line and its
  equation, labels with units and transforms ("ln ", "1/", `transform_name`, `notebook.hpp:32`). Engine-free,
  tested natively, about 200 lines.
- **PNG:** rasterise the SVG on the host (Godot's `Image` can load SVG), or have the core render the plot to RGB
  as the supplies' pictures are rendered (`DrawImage`). Prefer SVG; PNG is optional.

### 4.3 The report (answers, truth, tolerance)

- Items are `TutorialReport{label, unit, truth (an expression), choices, single, ideal, tolerance, relative, why,
  predict}` (`tutorial.hpp:79-89`).
- The student's side is `ReportCheck{done, within, truth, yours, why, held}`, plus `answers`, `guesses` and
  `predictions` (`ui_impl.hpp:477-493`). Today these live only on the screen.
- **Export** `chem-report/1`, one row per item: `label, unit, prediction, answer, truth (evaluated), ideal, tolerance (abs|rel), within, checked_at (step, seconds), why`.
- **Mind the answer key:** a student-facing export should hide `truth` and `ideal` until checked, or entirely by
  the instructor's setting (an LMS custom parameter). The instructor's export (from a replay) shows everything.

### 4.4 The lab report as a document

- **Markdown first** (engine-free, diffable, renders in every LMS text box and in GitHub and Notion), then
  **HTML** (a single self-contained file with the inline SVG plots).
- PDF only through the host or an external converter. A native PDF writer for text and vector plots is feasible
  but is scope.
- **Content:**
  - the header (experiment, bench, build, date when consented);
  - aim (from the experiment's summary);
  - equipment (from `LabView.items`: kind, model, instrument resolution);
  - procedure (generated from the journal's commands: "14:02 poured 25.0 mL of HCl into the flask");
  - data (notebook tables);
  - plots;
  - calculations (calculator rows if kept, §3.4);
  - results and report items;
  - notices of level Warning and Danger (`Notice`, `lab.hpp:205-213`).
- The **procedure from the journal** is the payoff of the recorder: an honest, automatic method section.

### 4.5 Bench state snapshots

- `chem-save/1` exists (debug panel; `cg_ui_take_export`). Add `Lab::report()` JSON (already exists) as a
  human-readable "state at time t" and a CSV of per-item composition from the report.
- Offer "export snapshot" in the screen, not only in the debug panel.

### 4.6 Spectra → CSV

- **Spectral probe** (`Spectrometer`, `spectrometer.hpp:37-70`): 401 nm bins, 380–780 nm (`SPECTRUM_NM`, `:16`).
  - Columns: `nm, mean (factor of the room's light), rays (counts), spread (sd), sem = spread/sqrt(rays), shown (curve(), interpolated)`.
  - The header gives the probe's aim (`x`, `y`, `radius`), whether it has settled, and its restart count.
  - This is the screen's (`Ui::probe(viewer)`, `ui.hpp:150`), so the export is a Ui function.
- **Spectrophotometer:** state holds only one wavelength's reading (`lab.hpp:194-198`: `nm`, `blank_nm`,
  `absorbance`).
  - A full scan export is a **pedagogical decision**. Either export only what the student measured (notebook
    entries of the absorbance at the wavelengths they set), or add a "scan" feature that sweeps 380–780 nm on a
    scratch copy (`Lab::load(save())`, as `guided_commit` does) using `spectro::absorbance` and `display_text`
    rules (`spectro.hpp:47-60`) and writes `nm, A, T%`.
  - Recommend the first by default and the scan as an instrument feature with its own stage.

### 4.7 C API additions

Size-prefixed and borrowed-view style as existing:

```c
/* exports: borrowed until the next call on this lab/ui */
CG_API const char *cg_lab_notebook(cg_lab *lab, int32_t format);  /* CG_FMT_JSON | CG_FMT_CSV | CG_FMT_CSV_WIDE */
CG_API const char *cg_ui_report_export(cg_ui *ui, int32_t format, int32_t reveal_truth); /* chem-report/1 | CSV | Markdown */
CG_API const char *cg_ui_plot_svg(cg_ui *ui);
CG_API const char *cg_ui_probe_csv(cg_ui *ui, const char *viewer);
CG_API const char *cg_ui_lab_report_doc(cg_ui *ui, int32_t format); /* CG_DOC_MARKDOWN | CG_DOC_HTML */
CG_API const char *cg_ui_take_exports(cg_ui *ui); /* the screen's "export" button: a chem-export/1 manifest of what was asked */
/* the journal */
CG_API cg_status cg_ui_journal_start(cg_ui *ui, const char *header_json);  /* consent, pseudonym, budget */
CG_API const char *cg_ui_journal_take(cg_ui *ui);       /* the bytes appended since the last take (host writes them) */
CG_API cg_status cg_ui_journal_stop(cg_ui *ui);
CG_API cg_replay *cg_replay_open(const char *journal, size_t size);
CG_API cg_status cg_replay_seek(cg_replay *r, int64_t record);
CG_API cg_status cg_replay_verify(cg_replay *r, cg_replay_result *out);
CG_API cg_ui *cg_ui_open_replay(cg_replay *r);
CG_API void cg_replay_close(cg_replay *r);
```

- **The host writes files.** The core never touches the filesystem, keeping the current split
  (`chem_lab.cpp:406-427`).
- Godot side: `user://exports/<experiment>-<n>/` plus "show in folder". That stays within the 300-line GDScript
  budget, because the C++ host does the work.

---

## 5. LMS integration

### 5.1 LTI 1.3 and LTI Advantage (1EdTech)

- **LTI Core 1.3:** an OIDC third-party-initiated login followed by a signed `id_token` (JWT) launch posted by
  the user's browser to the tool. LTI Advantage adds three services (1EdTech implementation guide and FAQ):
  - **Assignment and Grade Services 2.0 (AGS):** line items (gradebook columns) and scores posted to them. The
    Score's `activityProgress` and `gradingProgress` fit "in progress, submitted, fully graded". Canvas adds
    a submission extension: a score can carry a submission (text, URL or file), which suits sending the report
    and journal along with the grade (Canvas "Assignment tools").
  - **Deep Linking 2.0:** the instructor picks an experiment inside the tool, and the LMS gets an
    `ltiResourceLink` with custom parameters (experiment id, strict mode, reveal truth, journaling on or off) and
    optionally a line item.
  - **Names and Role Provisioning Services 2.0 (NRPS):** the roster, to match journals to students and see who
    has not started. **Minimise:** request the roster without names or emails where possible (privacy, §9).
- **Service calls** (AGS, NRPS) use OAuth 2.0 client credentials with a JWT client assertion signed by the
  **tool's private key** (1EdTech Security Framework 1.0). **A desktop binary cannot hold that key safely**
  (anyone can extract it and post grades). So **a desktop game needs a small web service** ("the tool") to own the
  key, receive launches, and call AGS and NRPS.
- **Certification and adoption:** Blackboard, Canvas (Instructure), Moodle and Sakai were the first platforms
  certified on all of LTI Advantage. D2L is among the early and later certified (1EdTech announcements; confirm
  current status in the 1EdTech Product Directory).
- **The launch is browser-bound.** The OIDC state is tied to the browser by a cookie. Platforms need workarounds
  for blocked third-party cookies (`lti_storage_target`; Blackboard and Canvas docs).
  - A Moodle thread on native and mobile LTI 1.3 reaches no firm answer.
  - Pattern for a desktop app: **the LMS launches a web page of the tool. That page hands off to the desktop game
    with a short-lived one-time code** (a custom URL scheme `chemlab://launch?code=…`, or a code the student
    pastes). The game redeems the code with the tool service (as OAuth's device and authorisation-code flows do)
    for a launch context: assignment, line item, pseudonymous user id, custom parameters. It uploads its outputs
    to the service, which posts to AGS.

### 5.2 xAPI, LRS and cmi5

- **xAPI** (ADL; now IEEE 9274.1.1-2023, "xAPI 2.0"): statements are actor–verb–object with optional result and
  context, sent to a **Learning Record Store** through the Statement API. Statements are immutable; voiding is
  the only undo.
  - It suits the journal's *semantic* level, not its raw frames: "poured 25 mL HCl into flask", "recorded
    temperature 23.4 °C", "answered item 3: within tolerance", "invariant stopped the lab", "completed
    experiment".
  - Keep it to a few hundred statements per session, not 650k frames.
- **cmi5** is the xAPI profile for LMS-launched content: the LMS launches an Assignable Unit with `endpoint`,
  `fetch`, `actor`, `registration` and `activityId`, and defines `launched`, `initialized`, `completed`,
  `passed`/`failed`, `terminated`. ADL notes it supports content outside a browser, including mobile and offline,
  which suits a desktop game better than SCORM. LMS support for cmi5 is thinner in higher-ed LMSs than in
  corporate ones.
- **IMS Caliper 1.2:** a JSON-LD Event (actor, action, object, eventTime) in an Envelope sent by a Sensor to an
  endpoint. Profiles include Assessment, Assignable, Grading, Session, **Tool Use**, Tool Launch and General.
  - Tool Use plus Assessment cover "used the lab" and "submitted report".
  - Canvas emits its own Live Events in Caliper 1.1 or Canvas format to SQS or HTTPS, best-effort and not
    aggregated. Blackboard Learn documents its Caliper metric profiles.
- **Which to pick:**
  - **LTI 1.3 with AGS and Deep Linking is the must-have** (every major LMS).
  - **xAPI is a nice-to-have** for institutions with an LRS (Moodle via logstore plugins, corporate LMSs, research).
  - **Caliper only if a customer asks** (mostly Blackboard and Canvas data pipelines).
  - The tool service can emit xAPI from the journal after the upload, so the game itself speaks only to its
    service.

### 5.3 What each LMS offers (verify current versions before committing)

| LMS | LTI 1.3 / Advantage | Grade return | xAPI / Caliper |
|---|---|---|---|
| Canvas | Certified LTI Advantage; Developer Keys (LTI 1.3) | AGS plus the Canvas submission extension (file and URL submissions with a score) | Live Events in Caliper 1.1 or Canvas JSON (out of Canvas); no built-in LRS |
| Moodle (4.x) | Certified LTI Advantage (External tool, LTI 1.3, Dynamic Registration) | AGS | xAPI out through plugins (`logstore_xapi`, TRAX logs, which lists LTI activity support); a core xAPI subsystem for H5P |
| Blackboard Learn (Ultra) | Certified LTI Advantage | AGS | Caliper (documented metric profiles); xAPI status unclear |
| D2L Brightspace | Certified LTI Advantage | AGS | Secondary sources claim xAPI and Caliper in the Engagement Dashboard; not confirmed in D2L docs |

### 5.4 What a desktop game must do to take part

- **A. Full (recommended for classes).** A small tool service: LTI 1.3 endpoints (login, launch, JWKS, deep
  linking), a launch-to-game handoff code, an upload endpoint for `chem-journal/1`, `chem-report/1` and exports,
  an AGS score post, optional xAPI forwarding, and an instructor page (§8).
  - Hosted per institution or by the project. LTI-as-a-service products (for example LTIAAS) can shrink this.
  - The service verifies uploads by **replaying the journal headlessly** (`chem_tool replay --verify` on the same
    build). A grade derived from a replayed state cannot be faked by editing the report file. This is the strong
    reason to make replay exact.
- **B. Offline (no service).** The game writes a **submission bundle** `chem-submission/1.zip`: journal,
  checkpoints, report (Markdown, HTML, JSON), notebook CSV, SVGs, and a manifest with hashes. The student uploads
  it as a file to an ordinary LMS assignment, and the instructor opens it in the game ("open submission" →
  replay and verify) or runs `chem_tool` in batch.
  - No integration needed; works everywhere.
  - Integrity: an HMAC cannot be secret in a desktop binary, so **verification is by replay**, not by signature.
    The bundle's hash list only detects accidental damage.
- **C. Hybrid:** B, plus an "upload" button when a launch code is present.

---

## 6. What an instructor's view would show from replays

Everything below is computed by replaying (headless) and reading `LabView` along the way. No extra collection is
needed.

- **Per student, a timeline:**
  - lab time against real time (the speed slider and pauses visible);
  - commands as a swim-lane by item;
  - notebook entries;
  - notices (Warning and Danger);
  - tutorial step passes and failures;
  - report checks;
  - scrub, then open the visual replay at that moment.
- **Per student, the outcome:** report items within tolerance, the distance from the truth (signed and relative),
  predictions against results, and the final state's conservation (`conserved`, `lab.cpp:891`).
- **Mistakes across the class** (aggregate by experiment):
  - refused commands (`ok == false`, grouped by `why`);
  - Danger notices (bursts, overflows, spills);
  - invariant stops;
  - tutorial steps with the most failures or longest dwell;
  - common wrong answers (binned);
  - order-of-operations deviations from the experiment's reference procedure (an edit distance between command
    sequences, as ChemCollective's log research detects strategies by rules over action logs);
  - rollbacks (supply copies dropped nowhere: a sign of interface confusion).
- **Time on task:**
  - active time = frames with input within a 60 s idle window, separate from wall time with the app open;
  - lab seconds simulated;
  - time per tutorial step;
  - time to the first notebook entry.
  - Caliper names this `MinutesOnTask`.
- **Instrument use:** which instruments, how many readings, whether a logger was used, plots made, and fits
  (slope, intercept, r²).
- **Integrity flags:** a journal that does not verify, a build mismatch, or a gap (a missing checkpoint
  interval).

These views exist on the tool service (option A) or in the game's own "instructor mode" over a folder of
bundles (option B). Keep the analytics derivations in native code (`lab::analytics`, engine-free and tested), so
both use the same code.

---

## 7. Privacy (FERPA, GDPR, children's data)

- **FERPA (US):** activity logs tied to a student are education records.
  - A vendor receives them under the **"school official" exception**: performing an institutional service,
    under the institution's **direct control** over use and maintenance, using data only for the authorised
    purpose. Unilateral policy changes, deletion without notice, or "product development" uses can break
    eligibility (PTAC; CDT).
  - The game should therefore act as a processor for the institution: no secondary use, deletion on request,
    export on request.
- **GDPR (EU and UK):**
  - **Lawful basis:** for institutions it is usually public task or legitimate interests for teaching analytics.
    Consent is weak where there is a power imbalance (student and institution), especially for children
    (Council of Europe; Irish National Forum guidance; Jisc).
  - Art. 5(1)(c) **data minimisation**, 5(1)(e) storage limitation, and Art. 25 **data protection by design and
    by default**.
  - Art. 8: a child's consent age is 13–16 by member state (UK 13).
  - Analytics beyond the teaching purpose (research) need their own basis, and usually consent or anonymisation.
- **COPPA (US, under 13):** applies if the game is offered to K-12 students under 13 through an online service.
  The school may consent on the parents' behalf only for an educational purpose. Check the FTC's amended rule.
- **What the recorder must not collect:**
  - no names, e-mails, LMS user ids in the clear (use the LTI `sub`, an opaque pseudonymous id, or a
    service-issued random id; NRPS names stay on the service);
  - no absolute timestamps in the journal (only relative ones; the service adds the submission time);
  - no machine, OS user or file paths;
  - no hardware fingerprint beyond `arch` and `build` (needed for replay);
  - no free-text keystrokes outside the game's own fields (the journal records only `Ui::key` codepoints for its
    fields: note labels of ≤ 24 characters, report answers, search fields; still, a student can type a name into
    a note label, so treat the journal as personal data);
  - no window position, no other apps, no microphone or camera;
  - no network beyond the tool service the institution configured.
- **Defaults:**
  - journaling **local-only** by default (it doubles as crash recovery and personal replay);
  - sending is off until the institution's launch enables it (a custom LTI parameter);
  - a visible "recording" indicator and a one-screen notice;
  - the student can review and delete local journals and see exactly what a submission bundle contains (it is
    plain JSONL and CSV);
  - retention set by the institution (the term plus N), with deletion on the service.
- **PhET-iO's model** is a good precedent: rich interaction streams, but PhET states that no personally
  identifiable information is collected by default. The wrapper (the institution's page) supplies identity.

---

## 8. Prior art

- **Deterministic lockstep and input recording:**
  - Bettner and Terrano, "1500 Archers on a 28.8" (Age of Empires, GDC 2001): commands, not state, in fixed
    turns. Commands rescheduled two turns ahead; out-of-sync checks by checksums of world state.
  - Fiedler, "Deterministic Lockstep" and "Floating Point Determinism": send inputs only; floating-point
    determinism holds only with the same binary and architecture and strict settings.
  - Frontier's GDC 2024 talk on cross-platform determinism: float is possible with extreme care, fixed point is
    safer.
  - **Factorio:** replays are per-tick input actions, and save and load must be deterministic for replays to
    survive saving (FFF #270). A desync report holds both copies of the save (FFF #188, #340; wiki).
  - **Doom demos (.lmp):** a header plus one 4-byte `ticcmd` per player per tic (≈ 140 B/s). They play back only
    on the same executable and data, the same fragility as `chem-journal/1` across builds.
- **In this repo:** `chem-session/1` with its digest record (D4), D1 and D2, and `chem-play/1` (scripted input).
  The journal unifies them: a session is a journal with no screen layer, and a play is a journal written by hand.
- **Virtual labs and simulations:**
  - **PhET-iO:** a hierarchical JSON event stream with index, timestamp, type and parent/child causality. It
    captures clicks and drags for researchers, and dashboards built on it measure engagement from the duration,
    number and location of clicks.
  - **ChemCollective / ChemVLab+** (CMU, WestEd): action logs from open-ended virtual labs, rule-based strategy
    detection on 99 logs, data-mining logs of about 1,300 students (IES award). Cuadros et al. 2015 analysed 60
    logs (37,791 actions) and time on lab. The caveat: a strategy in a log is not proof of intent.
  - **Labster:** markets LMS integration through LTI 1.3. No public xAPI detail was found.

---

## 9. Decisions for the user (open)

1. **Screen layer:** always record it (≈ 1–1.5 MB per 3 hours) or only the lab layer? Recommend always, local
   only by default.
2. **Floating point across architectures:** add `-ffp-contract=off` (and check the optics and core for `fma`) so
   journals replay across arm64 and x86? That changes every golden (a behaviour change needing approval), or
   bind replay to build plus architecture.
3. **Spectrophotometer scan:** export only what was measured, or add a scan feature?
4. **Notebook cap:** raise 2000, or keep a count of drops in state (a save change)?
5. **A report's truth in student exports:** hidden, shown after checking, or set by the instructor?
6. **LMS scope:** an offline bundle first (no service), then an LTI tool service? Who hosts it?
7. **Supply-copy rollback rewinding the clock** (`ui_controls.cpp:371`, `ui_press.cpp:46`): the time that ran
   while a copy was in hand is undone for the whole bench. Is that intended? The journal records it either way,
   but analytics must allow for non-monotonic lab time.
8. **A new invariant D5** (a journal replays to its marks), and whether `make gate` replays a recorded play
   journal (a `chem-play/1` run through the Ui with journaling, then verified headless).

---

## Sources

### LTI
- 1EdTech LTI Advantage Implementation Guide: https://www.imsglobal.org/node/177591 ;
  https://standards.1edtech.org/lti/
- LTI Advantage FAQ: https://www.imsglobal.org/lti-advantage-faq
- Specifications:
  - LTI Core 1.3: https://www.imsglobal.org/spec/lti/v1p3
  - AGS 2.0: https://www.imsglobal.org/spec/lti-ags/v2p0
  - Deep Linking 2.0: https://www.imsglobal.org/spec/lti-dl/v2p0
  - NRPS 2.0: https://www.imsglobal.org/spec/lti-nrps/v2p0
  - Security Framework 1.0: https://www.imsglobal.org/spec/security/v1p0/
- Certifications: https://www.1edtech.org/article/1edtech-consortium-announces-first-edtech-solutions-achieve-lti-advantage-certification ;
  https://www.1edtech.org/article/1edtech-consortium-announces-next-wave-lti-advantage-certifications
- Platform documentation:
  - Canvas, LTI launch: https://developerdocs.instructure.com/services/canvas/external-tools/lti/file.lti_launch_overview
  - Canvas, assignment tools and AGS submission: https://developerdocs.instructure.com/services/canvas/external-tools/lti/file.assignment_tools
  - Blackboard, OIDC: https://docs.blackboard.com/docs/blackboard/lti/1.3/core/oidc-auth
  - Moodle, LTI 1.3 in a mobile app: https://moodle.org/mod/forum/discuss.php?d=445216
- LTIAAS, grade passback: https://docs.ltiaas.com/guides/flows/grade-passback

### xAPI, cmi5 and Caliper
- xAPI: https://github.com/adlnet/xAPI-Spec (IEEE branch: https://github.com/adlnet/xAPI-Spec/blob/IEEE/xAPI-Data.md) ;
  https://en.wikipedia.org/wiki/Experience_API
- cmi5: https://github.com/AICC/CMI-5_Spec_Current ; https://adlnet.gov/projects/cmi5-specification ;
  https://xapi.com/cmi5/technical/
- Caliper 1.2: https://www.imsglobal.org/spec/caliper/v1p2 ; https://www.imsglobal.org/spec/caliper/v1p2/impl
- Canvas Live Events: https://developerdocs.instructure.com/services/canvas/data-services/live-events
- Blackboard Caliper: https://docs.blackboard.com/docs/blackboard/caliper/metric-profiles
- Moodle xAPI plugins: https://moodle.org/plugins/logstore_xapi ; https://moodle.org/plugins/logstore_trax

### Privacy
- FERPA:
  - https://studentprivacy.ed.gov/faq/who-school-official-under-ferpa
  - https://studentprivacy.ed.gov/resources/responsibilities-third-party-service-providers-under-ferpa
  - https://tech.ed.gov/files/2014/09/Student-Privacy-and-Online-Educational-Services-February-2014.pdf
  - https://cdt.org/wp-content/uploads/2021/01/UPDATED-2021-01-21-Student-Privacy-2pg-Commercial-Edtech-Final.pdf
- GDPR:
  - https://gdpr-info.eu/art-5-gdpr/ ; https://gdpr-info.eu/art-8-gdpr/ ; https://gdpr-info.eu/art-25-gdpr/
  - Council of Europe, educational settings: https://rm.coe.int/t-pd-2019-06bisrev3com-mos2-guidelines-educational-settings-compil-com/1680a066c8
  - Jisc, learning analytics and GDPR: https://community.jisc.ac.uk/system/files/391/LA%20and%20GDPR%20v0-07.pdf
  - Irish National Forum: https://ul.ie/sites/default/files/ctl/tl_gdpr_web.pdf
  - ICDPPC e-learning resolution: https://www.edps.europa.eu/sites/default/files/publication/icdppc-40th_dewg-resolution_adopted_en_0.pdf
- COPPA: https://www.ftc.gov/legal-library/browse/rules/childrens-online-privacy-protection-rule-coppa

### Prior art
- Lockstep and determinism:
  - https://www.gamedeveloper.com/programming/1500-archers-on-a-28-8-network-programming-in-age-of-empires-and-beyond
  - https://gafferongames.com/post/deterministic_lockstep/ ; https://gafferongames.com/post/floating_point_determinism
  - https://media.gdcvault.com/gdc2024/Slides/GDC+slide+presentations/Pollard_Bradley_CrossPlatformDeterminism+2024-03-26+09.34.19.pdf
- Factorio: https://factorio.com/blog/post/fff-188 ; https://cf-www.factorio.com/blog/post/fff-270 ;
  https://factorio.com/blog/post/fff-340 ; https://wiki.factorio.com/Desynchronization
- Doom demos: https://doomwiki.org/wiki/Demo ;
  https://sources.debian.org/src/dsda-doom/0.29.0%2Bdfsg-1/docs/dsda_demo_format.md
- PhET-iO: https://phet-io.colorado.edu/devguide ; https://phet-io.colorado.edu/io-features ;
  https://phet.colorado.edu/iw/privacy-policy ; https://www.per-central.org/perc/2018/posters/PERC-Poster.pdf
- ChemCollective and ChemVLab+:
  - https://ies.ed.gov/use-work/awards/investigating-use-virtual-labs-promote-chemical-reasoning-and-practice-skills?ID=1940
  - https://recercat.cat/bitstream/handle/2072/336554/Analyzing%20a%20Virtual-Lab%20Based%20Contextualized%20Activity%20from%20Action%20Logs.pdf?sequence=5

**Not confirmed from primary sources** (marked in the text):
- D2L's xAPI and Caliper support;
- Blackboard's current xAPI support;
- Labster's analytics;
- whether each LMS's current certification is still in force (check the 1EdTech Product Directory).
