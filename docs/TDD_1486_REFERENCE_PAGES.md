# TDD 1486: the reference tables as pages of the notebook's reference tab (RT-B)

GAME_SPEC §13.35. `docs/roadmap/REFERENCE_TABLES.md` stage RT-B: the screen's side of Year1's design (checked by Puzzle;
Puzzle's iteration 4, the user: "tools ... with more technical info more often"). Stacked on Stage 1433 (RT-A,
`docs/TDD_1433_REFERENCE_TABLES.md`, `lab/reference_tables.hpp`), which makes the four tables from the data and the
model. Here they are drawn as pages of the reference tab, in the compendium's look. Screen's ordering note: these
read-only pages fix the tab's layout and navigation. Calculators C and D (`docs/roadmap/CALCULATORS.md`) reuse them
later: a strip of the pages a bench gives, a page that scrolls, rows of names and numbers, and the keys that reach them.

Mock-ups for Screen, at the notebook's real size (530 by 1010) and look. Colours, sizes and fonts are read from
`ui_impl.hpp`, `ui_aids.cpp` and `ui_compendium*.cpp`; the numbers are TDD 1433's own. They are in
`~/Library/Caches/chem-game-v2/wip/reference_pages/`, made by `gen.py` and `render.sh`:
`densities.png` (a puzzle's: puzzle 18's rows, iron's source box open, the keys' focus on iron), `solubility.png` (the
free lab's: every page in the strip), `dyes.png` (each form at a few drops and strong, the strengths said under the rows), `metals.png` (its "why" open) and `metals_closed.png` (as it first
shows).

| Phase | What | Test |
|---|---|---|
| 0 | The tests first, failing, against stubs (`Ui::reference_pages`, `Ui::reference_page`: `ui_reference.cpp`) | `test_reference_pages.cpp` (lab_tests) |
| 1 | The strip: the pages a bench gives (`reftab::given`), word-wide buttons; Stage 58's solubility page becomes the table. **Built** (`Impl::ref_pages`, `ref_button`: two rows, per Screen's review) | case 1 |
| 2 | A table's page: title, heading, columns with units, rows (names of §13.26), source markers; scrolled as the compendium is | cases 2, 3, 6. **Built** (`ui_reference.cpp`, `paint_ref_page`; one general page, the scroller `eased_scroll` shared with the compendium) |
| 2b | The dyes at two strengths (Chem): RT-A's dyes table gains each form's strong colour and its `note` | case 8. **Built**: `Row::deep`, `RefTable::note`, `dye_rgba`; the strong names stacked under the few drops' (the tests' reading of Screen's "two columns": the width holds two colour columns only stacked) |
| 3 | The metals' "why"; the page change's fade (SM1) | cases 4, 5, 9. **Built**: `RefTable::why` and `ends`, `ref_why_share`; `ref_settle`, `ref_share` |
| 4 | The puzzle says what it gives ("given: a table of densities") | case 7. **Built**: `ref_given_words`, the help card's "given:" and its link `given:open` |
| 5 | The tree (a11y): the strip's buttons, the rows one stop of Tab, the markers and "why" buttons | case 6. **Built** (`ref_names`, `ref_said`, groups `<table> rows`, `<table> sources`) |
| N | Sign-off (LOOK: the four pages in the free lab and in a puzzle) | |

## The strip: which pages the tab lists

- The reference tab's pages are one strip under the tabs, at the place of Stage 58's four buttons (y + 60, 30 high).
  Each page is a button as wide as its word at 13 px plus 12, set 4 px apart and packed from the left. The free lab
  lists seven: `elements`, `compendium`, `reactions`, `densities`, `solubility`, `dyes`, `metals`. Measured in the
  mock-up with the game's font, the seven take 490 of the panel's 490 px. The strip's test holds the last button left
  of the close button, so a stage that adds a page must find it room (or ask Screen for a second row).
- Stage 58's `solubility` page (copper sulfate under its blue crystals, every ten degrees) is the solubility table now.
  Copper sulfate's pentahydrate is one row of it, its numbers the same as TDD 1433 shows. Its button keeps its name and
  place in the order, so `notebook:ref:solubility` still names it. `PAGES` grows from four to seven.
- **Which pages:** read from the bench by RT-A's one rule for every aid (`lab::reftab::given(bench, where)`, where
  `pred_offered` reads it; kept by the bench's text and whether a puzzle is shown, as `pred_offer_key` is):
  - In the free lab and the tutorials, every page, each table with every row. That is RT-A's rule for a bench that says
    no tools, and the calculator's today.
  - In a puzzle, the compendium and the tables its bench's `"tools"` give, each with only the rows it names, and no
    other page. **A change players will see:** a puzzle no longer shows `elements` and `reactions` (the reactions page
    lists the lab's reactions with their kinetics, which can give a puzzle away). This follows the design's words: "In a
    puzzle, only the pages the puzzle gives are in the tab, plus the compendium of what has been met." It is a question
    for Screen and Puzzle (below).
  - A bench that names tools gives those, wherever it is (RT-A).
- The page shown is kept by name. A page the new bench does not give falls back to the compendium, which is always
  given.
- `Ui::reference_pages()` returns the strip's pages in order, and `Ui::reference_page()` the page shown ("" where the
  reference tab is not shown). Both are for tests and hosts, as `compendium_page()` is.

## A table's page

The design: "A table page uses the compendium's look: a title, rows with names (hover cards), numbers with their units,
source markers." Every word and number drawn comes from RT-A's `RefTable`: its title, heading, columns and rows. The
screen types in no number and no heading.

- **Title**: `RefTable::title`, at the compendium list's title's place and size (x + 20, y + 120, 17 px bold, INK).
- **Heading**: `RefTable::heading`, under the title (13 px, DIM). It says what the numbers are: "g in each mL, at 25 °C";
  "g in 100 g of water"; "each indicator's colour in acid and in base, and the pH it changes over, at 25 °C".
- **Columns**: each column's label (13 px bold, DIM), with its unit under it (11 px, DIM) where it has one ("density" /
  "g/mL"; "0 °C" / "g/100 g"; "changes over" / "pH"; "standard potential" / "V"). Numbers are right-aligned to their
  column's right edge; a column of words is left-aligned. A grid line runs under the heads.
- **Rows**: one per `RefTable::Row`, 30 px high (the dyes' 44: a swatch with its colour's name under it), each with a
  grid line under it. The list runs from y + 196 to the compendium list's foot (y + 972). It is scrolled by the wheel and
  the arrows from where it is, each row faded as it leaves the list's edge. This is the compendium list's code
  (`comp_scroll`, `comp_shown`), made general over a list's height and not copied (one scroller for the compendium, the
  pages and calculators C/D).
  - **Its name** in the accent (15 px bold) is a name of the screen (§13.26): its hover run is `name:<Row::species>`, so
    a rest on it opens the substance's card, and the card's "open the page ›" leads to its compendium page. A
    solution's row ("salt water, 5 %") opens the card of the salt it is made of (`Row::species`, RT-A's).
  - **Its cells**: `page::Fact::value`, drawn as the compendium page draws a value (`value_runs`: a power of ten raised,
    "1.5 × 10^−4"). A cell with no value is a dash. The dyes' colours are swatches, each rendered by the bench's optics
    as the acid chart's are (Stage 1368's `AcidStep::colour`), with the colour's name under it. A colourless form is an
    empty outlined box.
  - **The dyes' colours at two strengths** (Chem, 2026-12-25): a colour's name depends on strength. With a peak
    absorbance of 0.5 to 1 (a few drops in a flask), methyl orange's and methyl red's acid forms read pink; at about 4
    they read red and crimson, the textbook's words. So each form is shown at both: a few drops (its strongest
    absorbance across a tube 1, `DYE_PEAK_ABSORBANCE`, RT-A's) above, strong (4, `DYE_STRONG_ABSORBANCE`, new) below,
    each a small swatch with its name beside it. Each colour column's unit line reads "a few drops / strong", and a
    line under the rows says the strengths (`RefTable::note`, the table's own words, made by `make`): "a few drops:
    strong enough that its strongest absorbance across a tube is 1; strong: 4". RT-A's table gains two word columns
    (each form's strong colour, `dye_colour(table, species, DYE_STRONG_ABSORBANCE)`; `dye_colour` took the peak as a
    parameter in this stage's first commit, its default RT-A's 1, so no output changes) and its `note`. A step is left
    off only where its two forms have one name at both strengths. Phenolphthalein's acid form is colourless at both.
    The mock-up's strong names are illustrative; the model names them.
  - **Its source marker**: the compendium page's circled i (12 px, DIM; the accent while open) at the row's right
    (x + 496). A press opens the page's source box (`CITE_FILL`, `CITE_EDGE`, 12 px text, eased as a card is), next to
    the row. It names each cell's column, value and works: `page::cited` for a value as given, the cell's `how` for the
    model's own. One box at a time, as on the page; Esc or a press elsewhere shuts it. A row whose cells are all words
    (the metals' with "why" shut) has no marker.
- **Foot** (12 px, DIM, centred at the panel's foot, as the compendium's): what is below ("... 98 more below") and "each
  number's source: its i".
- **The metals' page**: rows in RT-A's order (most willing first), each with its place (1 to 7, DIM) and name. With
  "why" shut, plain words stand by the first and last rows: "gives up its electrons most readily", "least readily".
  Under the heading, a button `reference:metals:why` reads "why? the electrons ›" (shut) or "why: hide the electrons"
  (open, outlined in the accent as a chosen toggle is: Stage 1404's look). A press opens the two columns, "goes into
  water as" (the ion and the electrons given up) and "standard potential" / "V", with each row's marker, and a line
  under the rows: "E°: the standard potential of each metal's ion, from the tables' own energies; the lower, the more
  readily its electrons go". The columns fade in as the plain words fade out (SM1, `cards::FADE_S`). The button sits
  in its own line, not over the heading, so nothing moves when it opens. Pressed again, it shuts the same way. It is
  remembered while the notebook is open, and starts shut on a new bench.

## Navigation and SM1

- **A page change fades.** The page left fades out as the page pressed fades in, both over `cards::FADE_S`, every
  frame's step within `ceil(255 · dt / FADE_S) + 3` of alpha (the periodic table switch's bound, Stage 1411). The strip
  is the tab's and never moves or fades. Pressing the shown page again does nothing; pressing the compendium again goes
  back to its list (Stage 1295, as now).
- **A row is never cut.** Rows fade at the list's edges (`COMP_FADE_PX`), and the list scrolls only by easing (the
  compendium's SM1 rule). A page opened shows its list from the top.
- **The source box and the "why"** fade as cards do (`cards::share`).

## The element tree (Ui::locate, a11y)

| Name | Role | What |
|---|---|---|
| `notebook:ref:<page>` | Button (On while shown) | the strip's pages, as now: `elements`, `compendium`, `reactions`, `densities`, `solubility`, `dyes`, `metals` |
| `reference:<table>:<k>` | Row, group `"<table> rows"` | the k-th row shown (0 first). Its label is the row's name; its value is its cells, each with its column and unit, `; `-separated ("0 °C 2.94 g/100 g; 20 °C 5.81 g/100 g; ...") |
| `reference:<table>:cite:<k>` | Button | the k-th row's source marker |
| `reference:cite` | Text | the open source box |
| `reference:metals:why` | Button (On while open) | the metals' "why" |
| `name:<species>` | (a name spot) | a row's name: rest for its card |

Rows are indexed, not keyed: the densities' three salt water rows share the key "salt water" (RT-A's `given_rows`).
The rows of a page are one stop of Tab, like the compendium's rows (`ui_a11y.cpp`: the group joins `"compendium rows"`
in the list of groups the arrows move within). Down and Up go row to row and scroll the list to keep the focused row in
sight. Enter pins the focused row's card, as the compendium's Enter does. Only whole rows are found (`locate` refuses a
row faded at an edge, as the compendium does).

## The puzzle says what it gives

Where the puzzle's help card tells the puzzle (`ui_help.cpp`'s layout, a line of words under its goal), a puzzle whose
bench gives tables says so: "given: " and each table given, in the strip's order, joined by ", " with " and " before the
last. The densities are "a table of densities", the solubility "a table of how much dissolves", the dyes "the dyes'
colours" and the metals "the metals' willingness". A puzzle that gives none says nothing of tables. Where exactly the
line sits is a question for Screen (below).

## Tests (lab_tests, `test_reference_pages.cpp`, written first, failing against the stubs)

1. `reference pages: at a person's pace, a puzzle's reference tab lists the compendium and the pages its bench gives, and no other; the free lab lists every page (Stage 1486)`.
   The free lab gives all seven, each on the screen and the last left of the close button. `pour_apart` as a puzzle,
   its bench given `{"reference:densities": [puzzle 18's rows]}`: the compendium and the densities alone, and the page
   shows exactly `given_rows`'s rows, in order, by name. Given no tools: the compendium alone.
2. `reference pages: at a person's pace, each page heads its table with what its numbers are, its columns with their units (Stage 1486)`.
   For each table: its `title` and `heading` drawn whole at full alpha, and each column's label and unit.
3. `reference pages: at a person's pace, resting on a row's name opens its substance's card, and its source marker opens its source (Stage 1486)`.
4. `reference pages: at a person's pace, the metals' order shows first in plain words, and a press on "why" opens the electrons each gives up and its potential, eased in (Stage 1486)`.
   It is a Button in the tree, toggled On; every frame's alpha step is bounded; a second press shuts it.
5. `reference pages: at a person's pace, a page changes by a fade, every frame looked at, the strip never moving (SM1) (Stage 1486)`.
6. `reference pages: at a person's pace, the keys reach the rows: the strip's pages buttons, the rows one stop of Tab whose arrows go row to row and scroll, Enter pins a row's card (Stage 1486)`.
   On the solubility table (107 rows): Tab reaches row 0; 40 Downs reach row 40, each focused row in sight; Enter pins
   its card.
7. `reference pages: a puzzle that gives a table says so where the puzzle is told, and one that gives none says nothing of tables (Stage 1486)`.
8. `reference pages: at a person's pace, the dyes' page says at which strength each colour is named, and shows each form at a few drops and strong (Stage 1486)`.
   The table's `note` names both strengths (the constants' own numbers) and is drawn whole; the colour columns read
   "a few drops / strong"; methyl orange's acid form's names at 1 and at 4 (`dye_colour`) are both drawn.

Each case is played at a person's pace (`glide`, `pause`, a press a frame held). Things are found only where the screen
shows them (`Ui::locate` within 1920 by 1080, `name_at` under the pointer). All words and numbers are compared with
RT-A's `lab::reftab::make` over the built-in tables and the data's sources, never typed in the test.

Kept passing: `test_compendium.cpp`, `test_compendium_pages.cpp`, `test_periodic_table.cpp`,
`test_calculator_screen.cpp` (they open `notebook:ref:compendium`, which keeps its name), `test_reference_tables.cpp`,
`test_ui.cpp`'s notebook cases, and any test that opens the old `notebook:ref:solubility` page (to be found by grep in
phase 1).

## Records

None expected. Nothing the lab steps, saves or digests reads the pages. The pages are drawn only while the notebook's
reference tab is open, and no session, experiment, play or walk opens it; that is to be checked in phase 1 by grepping
`notebook:ref` in `bench/`, `data/plays/` and the walks. The screen's work (`chem-screen/1`) keeps `reference_page` as a
number today. If it is written into the screen's work, it becomes the page's name, and an older file's 0 to 3 are read
as Stage 58's pages. Records that hold a screen's work are re-made only if they hold that field (to be checked). The
`solubility` page's copper sulfate numbers are the same model's.

## Questions for Screen (with the mock-ups)

1. **The strip at seven pages** fills the panel's width exactly (490 px, 13 px words). Is one row of word-wide buttons
   right, or should the tables go in a second row, or under one "tables" button with their own row of four? One row
   keeps a single press to every page, and calculators C/D's strip can follow it.
2. **In a puzzle, elements and reactions go** (the design's words). Agreed? The reactions page can name a puzzle's
   answer. Puzzle may want the elements page kept.
3. **Units under the column labels** (one rule for every table), or after the label on one line ("density, g/mL")?
   The solubility table's four temperature columns only fit with the unit under.
4. **A source marker per row**, its box naming each cell's source, rather than per cell. Per cell would put four i's
   on each solubility row.
5. **The "given:" line**: on the puzzle's help card, or on its listing in the puzzles' menu?
6. **The dyes at two strengths**: a swatch pair a form, stacked, with the names beside (the mock-up), or a dilute and
   a strong column each? The stacked pair keeps the change-over column on the row.
7. **The metals' "why"** as a toggle in its own line under the heading (Stage 1404's chosen look). The plain words
   stand by the first and last rows while it is shut.

## Left out

- A search or a filter over a table's rows. The densities table has 151 rows in the free lab; scrolling and the keys
  reach every one. The compendium's search field could be shared later (a question for the LOOK).
- Sorting by a column (by density, by solubility at 20 °C).
- Puzzles naming their tables (the design's stage 3, Puzzle's): no puzzle of the data gives a table yet, so the tests
  give one to `pour_apart` by the bench reader, as Stage 1404's calculator test does.
- Calculators C/D themselves: they reuse the strip, the scroller and the rows' tree.

## Screen's review (2026-12-25), to build to

The answers to the questions above. A choice the user would notice still goes through Puzzle and the Inbox.

1. **The tab strip is two rows, grouped.** What has been met (elements, compendium, reactions) sits above; the tables (densities, solubility, dyes, metals) sit below. Targets are at least 24 px, with at least 8 px between them. Seven buttons on one row in 490 px leave no margin for a larger font or a translation, and the second row leaves room for the calculators.
2. **In a puzzle, elements and reactions go,** through the bench's tools and limits: the general rule the calculator tab uses, not a special case for puzzles.
3. **Units sit dim under each column's label.** The tree reads "density, g/mL".
4. **One source marker per row.** Its box lists each cell's source, and the tree tells the row's sources.
5. **A puzzle's "given:" line goes on its help card,** where its givens are told, with a link that opens the page. The menu entry stays short.
6. **The dyes have two columns, "few drops" and "strong".** Comparing down a column is the use.
7. **The metals' "why" is a button with its state in the tree** ("why, shut"). It is shut by default, and opening it eases (SM1).

The compendium's scroller is made general and shared, not copied.

## Built (2026-12-26): what the build chose where the TDD left a choice

- Two strip rows at y + 50 and y + 82 (24 px high, 8 px apart); a compendium page's back button moved from y + 104 to y + 110
  to clear the second row. The page's rows run from y + 212 to y + 956 (the list is 744 px, 24 rows of 30, 16 of the dyes' 44),
  the note under it at y + 976, the foot at the panel's foot.
- Dyes: two colour columns each holding a pair (few drops above, strong below, a swatch each, the names beside). Screen's
  "two columns" and the tests' "a few drops / strong" under each label are one stacked pair; two more columns do not fit 490 px.
- A table's rows are found by `Ui::locate` only whole in the list; the keys' focus eases the list so that the next row comes.
- The "why" is remembered while the bench stays, shut on a new one; the source box shuts on a page change, Esc or a press elsewhere.
- `test_reference_pages.cpp`'s bench is given the data's sources by `experiments()` as `test_compendium_pages.cpp`'s is
  (the screen reads the sources beside its catalogue); `test_calculator.cpp` checks the solubility page's unit line.
