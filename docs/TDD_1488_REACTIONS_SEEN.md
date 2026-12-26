# TDD 1488: the reactions seen, on a substance's page (the compendium's row d)

The user (2026-12-24, inbox q1179): a page has "full details about it, including everything so far, but more"; the
design (`docs/roadmap/COMPENDIUM.md` row d): "The page: properties, **reactions seen**, calculators, sources". Stage 1295
built the page with a titled hook in the reactions' place (`page:reactions`, "not kept yet"), because Stage 1165's
signs were not on its base. Stage 1173's reaction log (every net process the player has seen running, kept with
progress) and Stage 1367's signs on the screen (and their rule for a secret bench) are this stage's base (`stage-1367`).
GAME_SPEC §13.28 (the page), §13.29 (the log), §18 PG2 (new). Session Year1.

| Phase | What | Test (`test_reactions_seen.cpp`) |
|---|---|---|
| 1 | `lab/reaction_log.hpp`: a row keeps what it takes and makes (`takes`, `makes`: species' ids, as its sign names them) and what its bench kept from view (`Hidden`: None, Products, All). `ReactionLog::see` fills them from the sign (`signs::species_of`) and the view (`LabView::secret`, `products_hidden`); a row seen again on a bench that keeps less is lowered. Kept with progress: `"takes"`, `"makes"`, `"hidden"` written only where a row has them. | `... kept with progress, "takes", "makes" and "hidden" ...` |
| 2 | `shown_as` (a row's `hidden`, or None once its bench is in progress's `done`), `species_in` (a row's lists; an older file's row, from its terms), `seen_with` (the rows a page lists), `check_PG2`. | `... a page lists each row of the log ...`, `... a row of a secret bench is on no page ...`, `... PG2 fires on ...` |
| 3 | The page on the screen (`ui_compendium_page.cpp`): the section's rows in place of the hook, laid with the page and kept by its key (the log's length and `done` in it); each other substance a name; "none seen yet" where it has none. PG2 checked as the page is laid. | the person-paced cases |
| 4 | The log's own tab (`ui_log.cpp`) follows `shown_as`: a secret row says `signs::SECRET_WORDS` and its heat; a row hiding its products shows "?" for them. (Found reading 1173 and 1367 together: the tab shows a secret bench's equation today, a leak of R-LESSON-2.) | `... a secret bench's process is on no page and its log row names nothing ...` |

## The section

Under the prediction's box (Stage 1404), where the hook stood, the heading "REACTIONS YOU HAVE SEEN" (its part keeps the
name `page:reactions`, which Stage 1295's and 1404's tests find). Then a row for each reaction of the log that takes or
makes this substance, the newest first (as the log's tab):

- **its equation** as the sign wrote it, in runs (§13.25: `lab::equation_runs`, counts lowered, charges raised, phases
  after, the arrow a drawn mark), at 15 px, wrapped to the page's width;
- **what it takes and makes**, a line at 13 px: "from chalk, hydrogen ion · makes carbon dioxide, calcium ion, water",
  each substance by its name as the names' table has it, through `typeset::markup` (`{name:<id>}`): each a name of
  §13.26, its hover card, and from the card its page. The page's own substance is written in the text's ink, not a name
  (its card would open the page it is on);
- **its note**, as the log's tab writes it: "heat −17.8 kJ/mol · first seen in flask at 0:42, <bench>" (`heat_said`,
  `when`), dim.

Each row's part is `page:reaction:<k>`, k its index in the log (oldest first, so a row keeps its name as rows are added,
and the same reaction has the same name on every page that lists it). Its words in the tree (`Element::value`): the
equation, then "; from ...; makes ...; heat ...; first seen in <vessel> at <time>", as the log's tab says its rows.

**None seen yet.** A page whose substance is in no reaction seen says so, under the heading: "none seen yet: each
reaction you see it in is listed here". Chosen over leaving the section out: the page is the same shape for every
substance, and the player learns that it grows as they work (the brief's preference). The words replace 1295's "not kept
yet ...".

**Which reactions hold a substance.** Those that take or make it: the species of the sign's changes, as the sign's own
panel names them ("from", "makes": `signs::species_of`, largest first, a term under `SHOWN_SHARE` of the largest left
out). A spectator is not in it: chalk in hydrochloric acid is written in formula units, "2 HCl(aq)" and "CaCl2(aq)", but
chloride ion neither goes nor comes, and its page does not list it (its sign's panel does not name it either). The
lists are kept in the row when it is logged, because a sign's equation alone cannot say which species it was ("HCl(aq)"
is the hydrogen and chloride ions; "Fe3+" and "NO3-" are told apart only by the table), and the table a save is read
with may be another. A row of an older file has none: `species_in` reads its terms back (each term's formula, as
`table_formula` reads it, and its phase: the table's species of both; a formula-unit term the table has not, as
"CaCl2(aq)", left out), so an old save's rows are on the pages of what they plainly name.

**The page's key.** The page is laid once and kept by a key (`page_now`); the key gains the log's length and the
number of `done` experiments, and each row's `hidden` (`seen_key`), so a reaction logged while the page is open, a row
lowered, or a puzzle solved, lays it again. Laid again with the same page open, each row that stood before, and what
is under the rows (the sources), eases from where it was shown to where it is laid now (`seen_dy`: a row's parts layer
3, by its index; what is under them layer 5), linearly over `FOCUS_FADE_S` × (its largest move / 40 px, held to 1 to 3),
as the page's own scroll eases; a row new since the page was last laid (layer 4) fades in over the same time, and is
found only once it has (SM1). Positions are kept from the section's top, so what the prediction's result moves
(`pred_shift`) is not moved twice. Opening a page shows its rows where they lie: only what comes while it is open eases.
Its case: `reactions seen: at a person's pace, a reaction seen while its substance's page is open comes in at the
section's top and the rows under it ease down, no frame's jump (SM1)` (an older chalk row from progress, chalk's page
open at its section, the chalk then tipped into the acid: the new row listed, the older one watched each frame while
wholly shown, never more than 10 px a frame, only down, 20 px or more in all). For Screen's look: while the new row
fades in, the row it displaces is still easing out from under it (an overlap of up to a quarter second).

## The secret rule (R-LESSON-2, Stage 1367)

A sign on a secret bench not yet solved (`LabView::secret`) names no substance: `SECRET_WORDS`, "a process runs here: to
find out", and its heat. On a bench with `products_hidden` it names what it takes and "?" for what it makes. The log
(Stage 1173) logs every running sign on any bench and its tab writes the equation: so today the reactions tab names a
secret bench's chalk and hydrochloric acid, and a puzzle's hidden products, the moment they run. This stage closes that
and keeps the page from opening it again:

- A row keeps what its bench kept from view when it was seen (`hidden`: All on a secret bench, Products on one hiding
  its products, else None). Seen again on a bench that keeps less (the same equation, running, on an open bench, or on
  the same bench once solved), it is lowered; where and when it was first seen stay.
- **What it shows** (`shown_as`): its `hidden`, until its bench is solved: its id in progress's `done` (a puzzle's goals
  all met, a tutorial finished: `Ui::Impl::done`). The free lab's bench ("") is never solved; a secret bench opened
  outside the catalogue keeps its rows hidden until they are seen on an open bench.
- **On a page**: a row shown All is on no page (being listed on chalk's page would say chalk is in it). A row shown
  Products is on the pages of what it takes, its equation's right side "?" (`signs::equation_runs`, products_hidden),
  its line "from ... · makes ? to find out"; it is on no page of what it makes.
- **On the log's tab**: a row shown All is `SECRET_WORDS` and its heat, with where and when (the vessel's label as the
  bench showed it); a row shown Products, its equation with "?" on the right. Its words in the tree the same.

## PG2 (§18, new)

| Id | Statement | Resolution | Stage |
|---|---|---|---|
| PG2 | A page lists the reactions seen with its substance, and no secret (Stage 1488; §13.28; `lab::check_PG2`, `lab/reaction_log.hpp`): the rows a substance's page lists are every row of the log that takes or makes it and may be shown on its page (`shown_as`: a row shown All on no page, one shown Products not on a page of what it makes), each once, the newest first; checked as each page is laid; the self-test lists a row that holds no substance of it, misses one, lists one twice, lists them oldest first, names a row the log has not, lists a secret row, and lists a row hiding its products on its product's page | exact | 1488 |

PG1 stays the facts' (a reaction seen is an observation of the player's, not a fact with a source: it is not in the
facts' table, and its heat is the sign's, the model's own). CL1 to CL3 are Stage 1444's; PG2 is free (`grep -n PG2
GAME_SPEC.md`: none).

## Tests (`native/tests/game/test_reactions_seen.cpp`, lab_tests)

Failing first against stubs (commit `eee7c7c478`: `seen_with` and `check_PG2` return nothing, `shown_as` ignores `done`,
`species_in` returns the row's lists, the json has no new fields, the page has the hook):

- `reactions seen: a page lists each row of the log that takes or makes its substance, newest first, and none other`:
  a made-up log of three rows (silver chloride forming, chalk in acid, zinc in acid); chalk's page lists the second,
  carbon dioxide's (what it makes) the same, hydrogen ion's the third then the second, sodium chloride's none; a row with
  no lists is read from its terms.
- `... a row of a secret bench is on no page and one hiding its products on what it takes only, until its bench is solved`.
- `... kept with progress, "takes", "makes" and "hidden" written only where a row has them ...`: round trip, an older
  file written back as it was, a "hidden" of another word refused.
- `... PG2 fires on ...`: the seven corruptions, and the two that hold.
- At a person's pace (the pointer a frame at a time, a minimum-jerk reach, a name's card opened by a rest, the page
  scrolled by a person's wheel, a thing found only wholly on the screen):
  - `chalk seen fizzing in acid is then on the page of each substance it takes or makes, and a name in it opens that
    substance's card and page`: Stage 1367's chalk bench, the process logged; chalk's page (from a name's card) scrolled
    to its section: one row, its equation, heat and vessel, drawn in runs, each product a name in it and chalk not; a
    product's name rested on, its card's "open the page" pressed: that page lists the same `page:reaction:<k>`, chalk a
    name there; back returns to chalk's page.
  - `a substance in no reaction seen says so, and the process not seen is on no page`: the acid standing alone (nothing
    logged): chalk's, hydrogen ion's and water's pages say "none seen yet"; on the chalk bench, sodium chloride's page
    too.
  - `a secret bench's process is on no page and its log row names nothing; a bench hiding what forms shows "?" ...`:
    the secret chalk bench (no goals: never solved): logged with "hidden": "all", on neither chalk's nor its product's
    page, the log's tab row `SECRET_WORDS`, no formula of it in the tree or drawn more than before; the bench hiding
    its products: on chalk's page with "-> ?" and no product's formula or name, on the product's page none.
  - `a row kept from a puzzle hiding what forms is named whole on every page once that puzzle is in progress's done`:
    progress given with the row (bench "puzzle_chalk", hidden products): carbon dioxide's page lists none; the same
    progress with "puzzle_chalk" done: it lists `page:reaction:1` whole, its heat "−17.8 kJ/mol", chalk a name whose card
    opens chalk's page.

Stage 1295's `... a name's card says "open the page" ...` (it scrolls to `page:reactions` and checks the heading) and
Stage 1404's `test_calculator_screen.cpp` (it finds `page:reactions` under the prediction) keep passing: the heading
keeps the name. Stage 1173's and 1367's cases are run again (the log's tab and the signs).

## SM1 (the page's scroll and fades)

Nothing new moves at once: the section's rows are page parts, scrolled with the page (eased from where it is), faded over
14 px at the view's edge as every part is, found only whole. A row logged while the page is open eases the parts below it
down (above); a card opened from a name in a row fades in as every name's card does (§13.26). No row comes or goes in a
frame: the page is laid again only on a new key, and what was shown stands where it was until it eases.

## The log tab's heights (SM1, LG1; the user's rule: made smooth in the stage that touches the tab)

Stage 1514 left one jump: a puzzle solved with the reactions tab open changed a row's words at once (the secret words,
one line, became the equation, two or more), and so its height, and every row under it. Now each row's height as shown
(`Ui::Impl::log_h`, oldest first) eases from where it stood to what its words need (`ease_lists`, the scroll's own time
constant, 0.12 s); the rows under it move with it (`list_rows` lays them from the shown heights), and the scroll limit
follows the shown total (`list_height`). Text changing at once is fine: only the height is eased. A row new is shown at
its own height; the tab shut shows every row at its height (the list is cleared); a progress loaded with another number
of rows is shown at once (`set_progress` clears it), the same rows solved ease. LG1 (§18, `lab::check_LG1`): one row's
height or top, frame by frame, moves no more than 600 px a second times the frame; held in the person-paced case of
puzzles 52 and 38 solved with the tab open (every frame of 120, in the tree all the while), the self-test firing on a
jump, a jump back and a height that is not a number.

## The calculator's test (Stage 1404), and why it failed on this stage

`test_calculator_screen.cpp`'s case "the hand opens a page, picks the second substance ... works it out" failed at
`hand.drawn("falls ")` on the first gate. Measured on the runners (a probe case, removed): when the hand has come to the
calculator (`down_to_calculator`: wheel notches of 40 px until `page:predict:with` is above y 330, at most 80), the
wheel is already at the page's end: `with` stood at y 627 at the stop and 627 after sixty notches more, 0 px still to
go. It never reached 330: the stop was the clamp, `page_most() = page height + pred_shift() - PAGE_VIEW.h`. So where the
answer lands was fixed by the page's height, to the pixel. This stage changed the page's last section: the hook was a
heading (18 + 26 px) and a 24 px line, 68 px; the section with no row is the heading and one line of words (13 + 6 px),
63 px. The page is 5 px shorter, the content at the clamp 5 px lower, and the answer's last line ("falls out") fell under
the area's foot, where `pred_area_bottom` fades parts out (14 px): it was drawn before by about a pixel. The test was
fragile: it read the answer where the page's end happened to put it, by a count of notches. Now it reads on as a person
does, a notch of the wheel at a time until the line is drawn (at most 20), the page's end no longer its measure.

## Records

None expected. The page is the screen's: no save, digest, export or record holds it (progress, the host's, holds the
log; its new fields are written only where a row has them, so an older file is written back as it was). No verify digest
moves: the lab is only read (`see` reads the view). The log's tab changes only for a row of a secret bench or one hiding
its products: the benches with either are seven puzzles (`data/puzzles/`: four_clear_cups, acid_or_water,
acid_water_base, sharp_or_deep, hold_salt, one_dye_a_little_base, two_dyes), and no record under `bench/` (verify,
sessions, smooth) names any of them or the reactions tab (checked 2026-12-25); none of the O4 screenshots opens the
notebook. Checked at the design:
nothing in `bench/` holds "REACTIONS YOU HAVE SEEN", "not kept yet" or `page:reactions`; only `GAME_SPEC.md`, the 1295
TDD, `test_compendium_pages.cpp` and `test_calculator_screen.cpp` name them.

## Docs

Written: GAME_SPEC §13.28's "Reactions you have seen" bullet (the hook replaced by the section) and its locate list,
§13.29 (what a row keeps from view), §18's PG2 row; `docs/roadmap/COMPENDIUM.md` row d; CHANGELOG; ARCHITECTURE's 1488
lines (no new header: `lab/reaction_log.hpp` grows).

## State (2026-12-25, end of the night)

- Phases 1 to 4 written, the easing too. Every changed file passes a syntax check
  with the lab's flags (`-Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion`; the tests' without `-Wconversion`).
- The worktree has no build tree, and a full `lab_tests` build here passes the five-minute rule, so no case has run in
  `lab_tests` yet. The three table-free unit cases (secret rule, progress round trip, PG2's self-test) pass in a
  harness of `reaction_log.cpp`, `sign_cards.cpp` and `text_spans.cpp` linked against main's older libraries (32
  assertions); the first unit case reads the table and the older library's table is laid out differently, so it waits
  for the real build. Against the stubs (`eee7c7c478`) every case fails.
- Next: `make check LSF=test_reactions_seen.cpp` (remote if refused), then 1295's, 1404's
  (`test_calculator_screen.cpp`), 1173's and 1367's files; the records check above; Screen's look at the section and
  its fade.
