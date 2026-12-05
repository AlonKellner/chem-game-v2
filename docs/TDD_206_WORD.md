# TDD 206: The lab report as a Word document (Stage 206)

The roadmap's T-EXP-5, its second part (`docs/roadmap/EXPORTS_AND_REPLAY.md` §3; R-EXP-4). Stage 205 wrote the lab
report as HTML, Markdown and LaTeX from one document (`lab::doc`), and split Word off to this stage: the format most
students and most departments hand in, its figures **Word's own charts, made from the data** (the user's choice of
2026-12-05, with Stage 205's split).

## 1. Choices

| Question | Choice |
|---|---|
| The figures | **Word's own charts** (DrawingML's `c:scatterChart`), the points and the fitted line from the plot's data: Word draws them, restyles them, and "Edit Data" opens them, from a workbook embedded beside each (a small `.xlsx` of the points), as a chart made in Word would have |
| The writer | Ours, in the core: the package is a zip (Stage 205's, stored) of a few XML parts; no dependency. Office Open XML, transitional (ECMA-376 5th ed. Part 1; what Word writes) |
| Deterministic | The same document gives the same bytes: no time in the package (its core properties hold the title and the game, no dates), so a submission's `lab-report.docx` replays byte for byte (D10) |

## 2. Design

### 2.1 The package (`lab::doc::docx(d)`, `src/report_docx.cpp`; bytes)

| Part | What |
|---|---|
| `[Content_Types].xml` | `xml`, `rels` by default; each part's type by override |
| `_rels/.rels` | the document, the core and app properties |
| `docProps/core.xml`, `docProps/app.xml` | the title; the application ("chem-game-v2"); no dates |
| `word/document.xml` | the body (§2.2), A4 with 2.5 cm margins |
| `word/styles.xml` | Normal (Calibri 11 pt), Title, Heading 1–3, Caption, a table style (a rule under the header, a rule under the last row: booktabs' look) |
| `word/numbering.xml` | a decimal list and a bulleted list; each ordered list its own instance, so each begins at 1 |
| `word/_rels/document.xml.rels` | the styles, the numbering, each chart |
| `word/charts/chartN.xml` and its rels | a figure's chart (§2.3), its data cached in it |
| `word/embeddings/Microsoft_Excel_Worksheet{N}.xlsx` | its points as a sheet (x, y; the fit's two ends), for "Edit Data" |

### 2.2 The body

- **Title**: the Title style. **Headings**: Heading 1–3 (Word's navigation pane and its table of contents see them).
- **Paragraphs**: runs as the document has them: text; emphasis italic; a name (an item's id) in a monospaced font
  (Consolas, then Courier New); a quantity as Stage 205 writes it (`25.034 ± 0.058 mL`, by GUM's two figures), its
  spaces no-break.
- **Lists**: Word's own numbering (a list Word continues as the student types).
- **Tables**: the caption above (Caption style, kept with the table), the header row repeated on each page, each
  column aligned as the document says, the width the page's.
- **Figures**: the chart inline (16 × 10 cm), the caption under it with the fit's equation and r².
- Text escaped for XML (`& < > "`); a character XML 1.0 does not allow is left out.

### 2.3 A chart (`c:chartSpace`)

A scatter chart: a series "measured" (markers, no line) of the plot's points; with a fit, a series "fit" (a line, no
markers) from the least x to the greatest; both value axes titled with the plot's labels, gridlines on y; no legend
without a fit. Each series' x and y hold their numbers cached (`c:numCache`) and name their cells in the embedded
sheet (`Sheet1!$A$2:$A$n`), so Word draws from the cache and edits from the sheet.

The embedded workbook (`lab::doc::xlsx_of(plot)`, the same writer's): a sheet of the points (x, y with the axes' labels
as headers) and the fit's two ends; numbers written round-trip (`%.17g`).

### 2.4 Where it goes

- **The export panel**: a box more, "lab report: Word" (`docx`, first), ticked at first as the others. The host now
  keeps what the player turned off (`export_formats_off`), so a format added later is on (`cg_ui_export_format_names`:
  every format). A Stage 205 settings file's `export_formats` is not read: every format is on once.
- **The submission**: `lab-report.docx` beside the other three; D10 holds it byte for byte as the others.
- **The C API**: `cg_ui_take_exports` gives it with its size, as any file; `cg_ui_lab_report` stays the text formats'
  ("" for `docx`); `cg_ui_lab_report_file(ui, format, &bytes, &size)` gives any format's bytes.

## 3. Invariants

**A1, extended (Stage 206): the Word writer is its format's.** A lab report written as Word: the zip reads back (each
CRC-32); every part is well-formed XML (one root, every tag closed in order, attributes quoted, `&` only as an entity;
`tests/support/doc_check.hpp`'s `xml`); every part has a content type (by its extension's default or an override) and
every content type's part is there; every relationship's target is a part of the package; the document's text holds
each heading's, each cell's and each list item's text; each chart's cached numbers are the plot's points, its sheet
holds them too (the embedded workbook held to the same checks). Its self-test: a part with a bare `&`, a relationship
to a part that is not there, a part with no content type, a chart's cached point changed: each found, named.

No Word on the machine or the runners: the package is held to its structure, and the user opens it in Word (and
LibreOffice, Pages, Google Docs where at hand) when testing (Open).

## Phases

| Phase | Topic | Status |
|---|---|---|
| 206.1 | The checks: `doc_check::xml` and `doc_check::package` (A1 extended), their self-test | done |
| 206.2 | `doc::docx`: the package, the body, styles, numbering | done |
| 206.3 | The charts and their embedded workbooks | done |
| 206.4 | The export panel's "Word", the submission's `lab-report.docx`, `cg_ui_lab_report_file`; the host | done |
| 206.5 | GAME_SPEC §13.9, §18 A1; ARCHITECTURE, CHANGELOG, the roadmap; the gate; the user's sign-off | |

## Open

- Word, LibreOffice and Pages are not on the machine or the runners: the package is held to its structure (A1) and
  opened by the user. A schema validation of the parts (ECMA-376's XSDs) would hold the elements' order too; none
  runs here.
- A name's monospaced font is Consolas (Word substitutes where it is missing; `w:cs` Courier New).
