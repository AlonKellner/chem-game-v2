# TDD 1240: the font and the spans (the compendium's row a)

The user (2026-12-24, inbox q1179): a compound named on the screen is "colored or bold or something, and as a subscript
it should have the chemical formula for it"; the answer chose the subscripts version ("chalk CaCO₃", the formula after the
word, small, lowered, grey) and one bundled font whose widths the screen knows. The design: `docs/roadmap/COMPENDIUM.md`.
This stage builds what every later row stands on: the font, its measure, and text in runs. No screen draws runs yet.

| Phase | What | Test |
|---|---|---|
| 1 | Open Sans 3.003's static TTFs, SemiBold and Bold, and `OFL.txt` in `data/fonts/` (googlefonts/opensans at bd7e376). `tools/font_metrics.py` reads head, hhea, hmtx and cmap into `data/font_metrics.json`, embedded; `lab::typeset::width` is the sum of the advances, each on a 64th of a pixel. Cited (`opensans2023`), credited, a licence `ofl`, packed as `FONT_LICENSE.txt`. | ctest `font_metrics_source` (+ `_self_test`); lab_tests `a run's width is the sum of its advances ...` |
| 2 | `lab/text_spans.hpp`: `Run` (text, face, colour, level, raised, hover, glued, gap), `lay`, `wrap` by measured width, `lay_block`, `formula_runs`, the `{name:species}` markup, `check_TX1`. | lab_tests `a subscript run follows its word ...`, `wrapping by width never parts a name from its formula ...`, `the markup's runs for a name ...` |
| 3 | `Ui::show_text`: a block of runs over the screen, a Text command a run, its face in the command's `w`; hover runs are names for `locate` and `name_at`. | lab_tests `a hover run is a name the screen locates by its id ...` |
| 4 | The Godot host loads the bundled faces (raw from `res://data/fonts/`, or imported in an export) with the fallback's rendering settings, kerning off, three fonts: the screen's own text as the fallback places it (`w` 0), and runs in the regular and the bold on quarter pixels (`w` 1, 2); `cg_text_width`. | GUT `test_text_widths.gd` (the 1 px gate), `capi_c_smoke` |

**Which font.** Godot 4.7's `ThemeDB.fallback_font`, measured: "Open Sans SemiBold", "Version 3.003; ttfautohint
(v1.8.4)", antialiasing gray, hinting light, subpixel positioning auto. The bundled SemiBold, loaded with those settings,
measures the same as the fallback in every one of 78 lines and sizes (11 to 36 px): the screen's text draws as it did.
Kerning: Godot applies none to this face as it is (a pair "AV" repeated is the sum of its letters, kern on or off), so
turning it off moves nothing; it is off so that it stays so. Ligatures (ffi) are left on: their advance is their
letters'.

**Godot's widths.** `get_string_size` is whole pixels. With the fallback's placing (subpixel positioning "auto") Godot
keeps each advance to a 64th of a pixel up to 20 px and rounds the sum up, within a pixel of the native sum; past 20 px
it places glyphs on whole pixels, each advance as FreeType's hinter rounds it, and a line drifts from its advances' sum
(CI's first run of the gate: up to 3 px at 21 to 36 px, the same on macOS and Linux). Rather than copy the hinter into
the lab, a run is drawn with its glyphs on a quarter pixel at every size (`SUBPIXEL_POSITIONING_ONE_QUARTER`): its width
is then its advances' sum rounded up, within 0.99 px on every sample. The screen's own text keeps the fallback's
placing (`w` 0), so it draws as it did; a run and the screen's own text at one size past 20 px differ in their spacing
by that drift.

**Subscripts.** `SUB_SCALE` 0.70, `SUB_DROP` 0.20 em of the size above: a lining digit (0.71 em) is 0.50 em, half under
its baseline as printed chemistry sets a count, its foot within the face's descender (0.29 em). The face's own OS/2
subscript (0.60, lowered 0.075 em) is a typesetter's inferior figure, too small and too high to read as a count at 12 px.
A charge is raised `SUPER_RISE` 0.35 em, the face's own OS/2 superscript offset. A name's formula is level 1 and its
counts level 2 (0.49 of the line), as the mock-up A that the user chose.

**Left for later rows.** A character Open Sans lacks (the arrows → ⇌ ⇄, the superscript minus ⁻) is drawn by the host
from a system font and measured natively by the face's .notdef (0.6 em), about right (a charge in runs is a raised −,
which the face has); the reaction arrows want a face that has them, or drawn
arrows, before stage b writes equations in runs. Names in the accessibility tree (`name:<id>`, Tab) and the hover card
are stage b.

**Records.** None moves: no screen draws runs, the screen's own text is drawn in the same face with the fallback's own
settings (the gate holds its widths to the fallback's, to the pixel), and a Text command's `w` is 0 as before (only runs
set it). Not measured here: the Godot screenshots (`make screenshots`,
main's), which this branch could not run (the extension's cold godot-cpp build is past this machine's five minutes).
