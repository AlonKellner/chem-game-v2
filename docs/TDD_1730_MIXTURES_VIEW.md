# TDD 1730: the compendium's Mixtures view (stage D of the four views, second part)

Session Year1. `docs/roadmap/COMPENDIUM_VIEWS.md` section 3 and stage D; on Stage 1704 (the memory, the recognizers, CV3's list clause), and stacked on Stages 1712 (the
tables tab, where the view lives) and 1714 (a name's press opens its page). GAME_SPEC §13.27, §13.28, §13.33, §18 CV3. No kernel behaviour changes; no digest moves.

## The design (written before the code)

1. **A page of the panel, not a chip of the compounds' list.** `Impl::PAGES` gets "mixtures" at its END (index 7), so no number that stands in the code moves; the panel's
   first row is elements, compounds, mixtures, reactions (`groups()` in `ui_tables.cpp` gives the order). The loops from `FIRST_TABLE_PAGE` ask `ref_table(k)`, null for it. The
   notebook's old strip does not get the entry (that tab goes in a later stage): `ref_button` answers no for it. In a puzzle it is given where the compendium is.
2. **The list** (`paint_mixtures`, painted by `paint_tables_pages` with the page's own share, so it fades as every page does, SM1): "Mixtures you have met (n)", a row for each
   of `compendium::mixtures_met(memory)`: its everyday name, its scientific name, its kind (solution, gas); "›". None met: one line saying how one is met. The foot says that what is not
   met stays hidden. No number of how many there are. Names `mixtures:<id>`; a row is a stop of Tab with its words said.
3. **A mixture's page**: `page_open` = `mixture:<id>`, `PageKept` a third kind. Its two names, its kind, its `rule`, the proportions as the source states them, its components (each a
   name: `name:<species>`, its hover card and its page by 1699's and 1714's rule; "solvent", "solute" or "gas" beside it), what the source has and the table lacks (argon in air), each number
   with its source marker (PG1's rule: nothing without a source). Its back goes where the trail says, else to the mixtures' list; while it is open the panel's "mixtures" button is the chosen one.
4. **Links in**: a compound's page has "in mixtures" (`mixtures_with(species)`, met ones only), a line that is not there where there is none.
5. **Names**: a mixture's name wherever this view draws it. (`{name:<id>}` in a text is NOT built: no text names a mixture yet; see below.) A rest opens a card (the everyday name, the scientific one, its components), a press opens the
   page and pins nothing: 1699's one-card rule. One not met is written as text, no name of the screen (CV3).
6. **CV3 with what is DRAWN**: the test gathers the ids from the draw list and the element tree (rows, pages, cards), and gives those to `check_CV3`; an unmet row put in fires it.
7. **Met by handling only** (Stage 1704). A card is shown for a met mixture alone, so no route "met by a card" is needed.

## To hold (tests at a person's pace, `test_mixtures_view.cpp`)

Salt poured into water in the hand: brine is in the list only after; its page; a component's name to sodium chloride's page and back; a beaker of an arbitrary blend adds no row; a hidden row is neither
drawn nor told; the list's and the page's changes eased frame by frame; Tab and Enter reach the same; a secret bench's dish adds none.
RB1 (nothing outside the panel's rectangle), PG1 (each number its source) over all rows.

## Known from Stage 1704

A dish of limewater shows no `air` row; a dish's own headspace is `air` (so a first handled vessel meets air). Screen reviews the look. The science read of the sources is made (`docs/reads/MIXTURES_SOURCES_READ.md`).

## Not built

- `{name:<id>}` of a mixture in a lesson's or a puzzle's text: no text has one, and the reader of the marker asks the species alone.
- An element's page does not list the mixtures its substances are in; the list has no filters (three rows).
- The list has no scroll: `data/mixtures.json` has three rows, and the panel holds more than ten.
- The notebook's old strip has no "mixtures" entry; the notebook opened while the panel's page is the mixtures shows that list, with no entry of its strip chosen (the tab goes in a later stage).

## Found by its own test, mended

The notebook opened with the panel's page the mixtures painted the rows, but they were no names of the screen there (`Ui::locate` asked the hosts of the compendium's body alone), and a press on one went to the
reference tables (`ref_table_shown` took every page from 3 up for a table). Both mended; the case is `mixtures view: at a person's pace, the notebook opened on its reference ...`.

## Each piece taken out in turn (`test_mixtures_view.cpp`, this machine)

| taken out | the failing line |
|---|---|
| a row's press | `:153` and on (three cases) |
| the row's fade (it comes whole) | `:150` (a frame's jump), `:154` (no frame between none and whole) |
| a click on a mixture's name opens its page | `:247`, `:249` |
| "back" goes to the mixtures' list | the case of a row, a component and back |
| the notebook's rows as names of the screen | the notebook's case (its row is not on the screen) |
| a limit that is the game's choice left off | `:353`, `:365`, `:366` |
| the reverse index over a substance's states | `:380` |
| the list holds the met alone (CV3) | the dish's case, a row's case, the reverse index's |

- The first run of these found the fade held by nothing: the case began to watch after the press, and read "air" from the health bars' own label. It watches from before the press now, in the panel alone.
- Not held by a case: `open_page`'s refusal of a mixture not met. No name of one is on the screen (CV3's cases), so no hand reaches it; it stays as a guard.
- `data/gestures/mixtures_view.txt`: the page opened from a row and from its name. A mixture's page was a "button" in the element tree, found by that script; it is a region as every page is.

## What Stage 1714's last review left, taken here (61468fdd6: PASS, two minors)

- `test_tables_front.cpp`, the busy bench's case showed nothing of `at_rest`'s term for a card on its way: no frame of it was ever kept short. It requires a kept frame first now, then has the lab
  put the vessel where its card changes its side with nothing else easing: none of the slide's frames is kept, and some are once it is there. With `cards_sliding()` out of `at_rest`, 17 to 19 of
  the 20 frames watched are kept, in each of four runs.
- `docs/ARCHITECTURE.md` and a comment in `test_reactions_seen.cpp` still told of a card's "open the page"; `ui_a11y.cpp`'s did until Stage 1714's code was merged here.

## The line beside "back" and the lit button (the Judge, on Stage 1714's picture of oxygen's page)

The picture showed "Compendium: elements" with "compounds" lit. The button says where "back" goes, as Screen asked of a mixture's component; the line named the page's kind. Both say where back goes now,
on every page: the page this one was come to from, by its name ("Compendium: brine"), else the list behind it: "elements" for the periodic table, "compounds you have met (n)", "mixtures you have
met (n)". So an element's page opened from a name on the bench says the list its back goes to, whichever that is.

- Held by "compendium page: at a person's pace, the line beside "back" names where back goes"; with the old line it fails (the compound's name is not there, "elements" is).
- `test_compendium_compounds.cpp`: the count is read on the page opened from the list; on the one opened from copper's page the line names copper.
- Moved, three pins of `test_reference_body_pins.cpp` (the notebook's own body: copper the metal's page, come to from the element's): the line's words alone. The commands are as many as they were
  (100, 128, 84), and with the old line the old pins hold.

## The first review's round (652e6acb8: PASS, four majors, one minor; all mended)

- **Air's page said what is not so.** "argon and traces of other gases too, which this lab has not": the lab has helium, hydrogen and methane. The rule says now that the lab's air is made without them,
  and the two rows are "argon (not in the lab's air)" and "traces (not in the lab's air)".
- **A mixture's page left by "reactions" or a reference table was kept**, and "compounds" showed it. `from_mixture()` (the page open began at a mixture, whatever the panel shows): "compounds", "elements" and
  "mixtures" shut such a page, in the panel and in the notebook's strip. A compounds' page is kept behind the others as before.
- **"Back" in the notebook** went to the compounds' list where its line said the mixtures'. `to_mixtures()` is the one way there, for both hosts.
- **A list nobody asked for flashed** as a mixture's page went to the mixtures' list: the page was shut while its share was whole. It is `page_leaving` now: painted as it was, trail and all, until its fade is
  over (`ref_settle`), then shut. The notebook paints the page that goes too (`paint_page_one`), for any page: before, it drew the list in its place.
- **The calculator's "compounds"** went back from the page, so to the mixtures. It shuts it (`page_shut`, the one place that clears a page).

Each taken out in turn (`test_mixtures_view.cpp`, this machine): each of these fails a case.

| taken out | the failing case |
|---|---|
| "compounds" shuts a mixture's page, in the panel; in the strip | the panel's buttons; the notebook's |
| "back" to the mixtures' list in the notebook | the notebook's; the fade's |
| the page kept until its fade ends | the fade's (a step of the heading, another list's words) |
| the notebook paints the page that goes | the fade's |
| the calculator's link shuts the page | the panel's buttons |

The second review (549531dd9: PASS, one minor): the new sentence gave the wrong cause of the shares not summing to 100 %. They are real air's; argon and the traces are the rest. Mended.

## Fable's read of the final version (8fbe14efb: PASS, two majors, four minors; all mended)

- **Limewater's page said it had no sources** and then named one: its only number is the game's own choice and is left off. The list of sources takes the row's works with the numbers' now, and says "none" where
  both are empty. No case had opened that page on the screen; one does.
- **The busy bench's case** was said to fail on main where nothing on its path had changed: that verdict was the first run's, kept (its main had not Stage 1714 yet). Its waits for a busy
  thread are longer now: main's thirty frames stand as they were, and after them the case plays until a frame is kept short, 4000 frames at most (`until_kept`); after the slide this stage's own bound
  went from 480 to the same 4000. That is openly wider: it waits for the case's precondition, which comes at the machine's pace, and limits nothing of the game. Both are followed by a check that a frame
  was kept, and what the case claims, that none of the slide's frames is kept, is as it was (the inbox's ruling, request 1957).
- **Words that fitted today's rows alone** are the row's own: what a molality is counted in, whose air (or other gas) a constituent is not in.
- **A trackpad's two fingers, and the wheel, over the mixtures' list** moved the bench behind the panel: they do nothing there now. In the panel alone: over the same list in the old
  notebook two fingers still move the bench, as over its reactions; that tab is to be taken out (the backlog's next compendium stage).
- **A mixture's page open as another progress is loaded** is shut where that one has not met it (CV3), its component's page too.
- **CV3 is checked as the list is laid**, as Stage 1704's row promised, and in the tests on what is drawn.

passes on base: tables front: on a busy bench whose step outlasts a frame, its steps on a thread and unwaited, a card that changes its side slides there all the same, no frame's jump (SM1) (Stage 1714): the mend it holds (`cards_sliding()` in `at_rest`) landed with Stage 1714; this stage makes its test show it, as that stage's last review asked: with the term taken out it fails, 17 to 19 of 20 frames kept, in each of four runs.

## Left by Fable's second read (dd7197c12: PASS, five minors, none mended here: each is code, and a new round)

1. Limewater's scientific name says "25 C", without the degree sign (`data/mixtures.json`).
2. Another progress loaded with an unmet mixture's page shown: the page goes, and for its fade the compounds' list is painted (`mixtures_forgotten` should settle the shares at once).
3. `within_panel` looks at texts, and at their right and bottom edges alone: the new list and page are to be held by `check_RB1` and `check_RB1_names` (with `mixtures:` among the body's names).
4. No case has a row met with another already listed: that the first keeps its place and the new one stands after it (§13.27) is held by nothing.
5. A component's part (solvent, solute, gas) is drawn on a mixture's page and told nowhere in the accessibility tree.
