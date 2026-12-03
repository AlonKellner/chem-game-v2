# TDD 145: Exports (Stage 145)

GAME_SPEC §13.9. The roadmap's T-EXP-1, for R-EXP-1 and R-EXP-4 (`docs/roadmap/EXPORTS_AND_REPLAY.md` §3 and §7,
step 1). The user, 2026-12-02: "Your ideas of extensive exports, both of bench collected data and lab activity replay
info are very good and required." Taken after Stage 143 landed ("Approved, land and proceed", 2026-12-03).

## Design

- **What an instrument states** (`lab::stated`, beside `lab::reading` in `lab/notebook.hpp`): for each quantity an
  instrument reads, its name, its error `a` and its resolution `r`, from the same models the readings are made with
  (`lab/instruments.hpp`, `lab/glassware.hpp`, `lab/spectro.hpp`):

  | Quantity | Instrument | a | r |
  |---|---|---|---|
  | `celsius` | thermometer | its accuracy | its resolution |
  | `ph`, `kpa` | pH meter, pressure gauge | its accuracy | its resolution |
  | `us_cm` | conductivity meter | a share of the truth | its range's step |
  | `volts` | multimeter | a share of the truth, plus its counts | its last digit |
  | `reads_g` | balance (its model) | its linearity, in proportion to the load less the tare | its readability |
  | `liquid_ml`, `condensed_ml` | a vessel's marks; a graduated cylinder's scale | the marks' error; the class tolerance along the scale | a mark; a tenth of a division |
  | `scale_ml`, `plunger_ml` | a burette's or a syringe's scale | the tolerance along it; none | a tenth; half a division |
  | `reading_c`, `absorbance` | mercury thermometer, spectrophotometer | none | 0.1 °C; 0.001 |

  An error that is a share of the truth is stated from the reading, widened to cover any truth that reading could
  come from: `share × (|reading| + more + r / 2) / (1 − share)`. The standard uncertainty is GUM type B, with both
  terms rectangular: `u = √(a²/3 + r²/12)` (JCGM 100:2008 §4.3.7 and F.2.2.1).
- **The exports** (`lab/export.hpp`, pure): they return text, and the core never writes a file.
  - **Notebook:** `chem-notebook/1` JSON, long CSV and wide CSV.
  - **Plot:** SVG, drawn from the plot's points, axes, transforms and fit.
  - **Report:** `chem-report/1` JSON, CSV and Markdown. Truths and choices that hold are shown only once the item is
    checked, as the panel shows them.
  - **Spectrum:** a viewer's spectrum as CSV.
  - **CSV:** RFC 4180, UTF-8 with a byte-order mark. Numbers use the shortest text that reads back as the same
    double, and no exponent where a person wouldn't write one.
  - **Measures:** a quantity's measure is given only for a species.
- **The screen:** "export" in the notebook panel (`notebook:export`) gathers `Ui::exports()`. The host takes the set
  with `Ui::take_exports()` and the panel says "exported N files". The lab is not touched.
- **The boundary:**
  - `cg_lab_notebook(lab, "json" | "csv" | "wide")`;
  - `cg_ui_exports` and `cg_ui_take_exports`, both with `cg_exports {size, count, files}` and each file
    `{name, text, text_size}`;
  - `chem_tool run SESSION --export DIR`;
  - the Godot host writes each set byte for byte into `user://exports/<date>_<time>.<ms>/` (`ChemLab::keep_exports`,
    `exports_folder()`), in C++. The GDScript budget is unchanged.

## Phases

| Phase | Topic | Status |
|---|---|---|
| 145.1 | `lab::stated`, held to every reading on every shipped bench | Done |
| 145.2 | `lab/export.hpp`: the notebook, the plot, the report, a spectrum | Done |
| 145.3 | The screen's export, the C API, `chem_tool run --export`, the Godot host | Done |
| 145.4 | Documents, the commit gate and the pre-land, the user's sign-off (2026-12-03: "Approved, land and then stop for now") | Done |

## Measured

- **Instrument statements hold.** On the 75 shipped benches, at their start and 2 s on: 2952 readings by 12
  instruments, every one within its stated `a + r / 2` of what it follows. The closest came to 95 % of its
  statement, so no statement is loose by more than that.
- **Tests:**
  - one Charles's-law run played at a person's pace, its report checked, then the notebook exported: seven files,
    and the lab's digest unchanged;
  - the C smoke test, for the notebook's three formats and the set;
  - a GUT test that writes the set to `user://exports/` and reads it back.

## Found

- **No single statement of instrument error existed.** Invariant I1's catalogue row named each instrument's error,
  but nothing in the game held one: its reads were built only in tests. `lab::stated` is now that statement, and a
  test holds it to the readings.
- **A graduated cylinder's "liquid" reading follows what it holds** (`condensed_ml`), not its liquid alone: its scale
  is read where solids lie too.
- **The notebook's cap** (`NOTEBOOK_MOST`, 2000) moved to `lab.hpp`, so the export states the cap the lab keeps.

## Open

- **The design's open questions**, settled here by its defaults; each one is the user's to change:
  - the report's truth is hidden until checked (question 5);
  - the notebook keeps no count of dropped entries, which would change the save and the goldens (question 4). The
    export gives the cap instead;
  - the spectrophotometer exports what was measured, with no scan (question 3).
- **The lab report document** and the procedure written from the journal wait for the journal (T-EXP-3, T-EXP-5).
  So do the snapshot offered on the screen and PNG plots.
- **The notebook shows a reading as the lab holds it,** a double such as 19.900000000000002, next to its shown
  text ("19.9 C"). Rounding the stored reading would change saves and goldens.
