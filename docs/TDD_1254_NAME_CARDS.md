# TDD 1254: names and their cards (the compendium's row b)

The user (2026-12-24, inbox q1179): "when any chemical compound is mentioned it should be colored or bold or something,
and as a subscript it should have the chemical formula for it. Hovering over the word should show the actual details of
the molecule"; the answers: the subscripts version, "It should just say names and have the diagram. The table of
properties belongs just in the compendium page itself", and atoms apart, "hovering an atom name in a molecule page
should open an atom preview ... It's a sub hover thing". The design: `docs/roadmap/COMPENDIUM.md` (row b; it gains here
the periodic table as the user answered q1211). The card's behaviour is Screen's review of the mock-ups. GAME_SPEC §13.26.

| Phase | What | Test (`test_name_cards.cpp`) |
|---|---|---|
| 0 | COMPENDIUM.md: "The periodic table, as answered (q1211, 2026-12-24)", the six points | |
| 1 | `names_written` writes `{name:<species>\|<words>}` as its words, word for word, telling nothing, and `{element:<symbol>}` as the element's name (`\|<words>` the same); it keeps the lesson marked (`{name:<species>\|<its words>}`, the formula left to the runs). `TutorialView::text_marked`, `why_marked`. The reading time counts a lesson's names as written. | `names: a {name:...\|words} is written as its words ...` |
| 2 | `data/elements.json` gains `z` and `name` for its 30 elements (IUPAC's periodic table; `data/sources.json`, `docs/DATA_SOURCES.md` "Atomic numbers", the reference `iupac2022periodic`), embedded for the lab (`lab/elements_data.hpp`); the kernel's tables read only the weights, as before. | `sources: atomic numbers are IUPAC's periodic table's (Stage 1254)` |
| 3 | `lab/name_cards.hpp`: the elements' facts, `elements_in`, `cards::content_of` (a substance's card: everyday and scientific names, the formula as its picture, "made of" each element by name, each `element:<symbol>`; an element's: name, symbol, atomic number, standard atomic weight), `cards::share`, `check_NC1`. | `name cards: a substance's card says ...`, `name cards: NC1 holds a fade and fires ...` |
| 4 | The tutorial card paints a lesson that names any in runs (`paint_lesson`): the name in the accent, semi-bold, its formula a grey subscript; each name's box a name of the screen. | `name cards: fizz's cards, their names marked, read word for word ...` |
| 5 | The cards (`ui_name_cards.cpp`): a rest of 0.3 s opens; beside the word, away from its panel, clamped; faded over FOCUS_FADE_S, turned back from where it is; held on the word, the card and between, the word's panel held open with it; pinned by a press, let go by a press elsewhere or Esc; one card a level; the nested element card. | the four `at a person's pace` cases |
| 6 | The tree: `name:<species>` and `element:<symbol>`, label and value the card's, On while pinned; the group `names`, one stop of Tab (a grid: the arrows between names); Enter or a space pins (the press at the focus). `readout:rows` reads a lesson in runs by its words, as before. | `... Tab reaches a name and Enter pins its card` |
| 7 | (Screen's review) A fading card covers nothing (`name_card_at` and the press: open cards only). A card follows its word or shuts (`cards::follows`, `FOLLOW_PX` 2 px from its anchor). `Ui::locate_screen` of a room name under an open card: Stage 1191's search (`part_seen`, the nearest of 7 x 7 points of its area the card leaves seen and `name_at` names), none: not on the screen. Each name's box padded `NAME_PAD_Y` (3 px) above and under (`hover_box`); `Ui::show_text`'s names are names with cards too (the tests' word that moves). | `... a card follows its word or shuts, and one fading out covers nothing ...`, `... an item under an open card is located at a part of it the card leaves seen ...` |

**The accent.** `#38bcd8`, a cyan-teal: apart from the focus outline (white edged dark), the tutorial's pointing highlight
(`GUIDE`, yellow), the buttons (`BUTTON` grey, `BUTTON_ON` green) and the record buttons (grey with ink), and from the run
colours' blue (`RUN_B`, `#64a8f0`) by its hue. A name's formula is `#9aa2ab` under the card's ink; under a dim line's
words (why) a step darker, `#7c848c`, so it still reads apart from them.

**Which experiment.** fizz, three steps: its whys name sulfuric acid, malachite and carbon dioxide (twice), each marked
`{name:<id>|<the words as they stood>}`, so the written text is the same, character for character (the test takes the
marks off by hand and compares; and the reading time counts the same words). Its step texts name nothing but inside a
button's quoted label ("tip in the malachite"), which is left as it is: a button's words are matched by the steps'
reader.

**One card per side.** The cards keep one open at a level: a name's card shuts the last name's card (and any nested over
it); an element's card shuts the last element's. The details the right button opened and holds (Stage 1028,
`details_by_right`) are shut where a card opens over the room on their side and its word is not in them; every name today
is in the details' tutorial card, so this never comes to pass yet: the hook is there for the notebook's names (row c).

**Nesting.** A level-0 card (a word's in a panel) lays out its "made of" names as level-1 names of the screen; resting on
one opens its card beside the first, away from it. A card is held while the pointer is in the rectangle over its word and
it (word, card and the way between), or while one over it is held or pinned; so the substance's card stays while the
pointer is in the element's. A card's word gone (the step passed, the panel shut, the card under it shut) shuts it.

**Held open.** The pointer going from a word in the details to its card leaves the details' reach (the card is to their
left): `booknotes_hover` keeps a panel open while a card of a word in it holds the pointer, or is pinned.

**No hook yet** for the compendium's page (row c/d): a press on a card pins it; "open in the compendium" will be a name in
it.

**Records.** None moves. Before and after the marks, `chem_tool verify fizz --catalogue data/experiments.json --modes
strict,person,free,keys` (on the runners: this machine's slots were full) printed the same seconds (below). No screen but
the tutorial card of a marked step draws differently; the element tree gains the names only where a marked step is shown.

## Runs

This machine's slots were full throughout (other sessions' pace holds and builds): every run went to GitHub's runners.

| Run | What | Outcome |
|---|---|---|
| [51658517732](https://github.com/AlonKellner/chem-game-v2/actions/runs/51658517732) | `chem_tool verify fizz --catalogue data/experiments.json --modes strict,person,free,keys`, the marks on and taken off (sed) | the same both ways: strict 109 s, person 109 s, free 109 s, keys 114 s |
| [51661229781](https://github.com/AlonKellner/chem-game-v2/actions/runs/51661229781) | the same verify after the names' Tab stop moved next to the tutorial's card; lab_tests by file: `test_a11y`, `_colour`, `_gaps`, `_twins`, `test_booknotes`, `test_right_controls`, `test_tutorial`, `test_ui` (55 cases), `test_text_spans`, `test_names`, `test_times`, `test_told_controls`, `test_screen_truth` | fizz the same (109, 109, 109, 114 s); every file green but `test_name_cards`' rest count (it counted from the glide's end, the pointer on the word some frames before) |
| [51664270534](https://github.com/AlonKellner/chem-game-v2/actions/runs/51664270534) | `test_name_cards.cpp` | 9 cases, 1759 assertions, green |
| [51664793201](https://github.com/AlonKellner/chem-game-v2/actions/runs/51664793201) | the branch's commit gate on 3a4213830 (the fast tier and the long entries the change reaches, on its merge with main) | ok |
| [51665010122](https://github.com/AlonKellner/chem-game-v2/actions/runs/51665010122) | after `{element:<symbol>}` and the clock kept while a name is rested on: `test_name_cards`, `test_text_spans`, `test_names`, `test_tutorial`, `test_times`, `test_booknotes` | all green |
| [51667787125](https://github.com/AlonKellner/chem-game-v2/actions/runs/51667787125) | fizz verified again on that tip, four modes | the same: 109, 109, 109, 114 s |
| [51672286926](https://github.com/AlonKellner/chem-game-v2/actions/runs/51672286926) | Screen's review (b75720e3b): `test_name_cards`, `test_ui`, `test_booknotes`, `test_tutorial`, `test_text_spans`, `test_a11y` | the build failed: the tests called `Ui::locate_screen`, private (now `Ui::locate`, which goes through it) |
| [51673544230](https://github.com/AlonKellner/chem-game-v2/actions/runs/51673544230) | the same six on 181065190 | `test_ui` 55, `test_booknotes` 11, `test_tutorial` 13, `test_a11y` 12 green; `test_text_spans` 1 failed (a `show_text` name kept in the painted names until the next picture) and `test_name_cards` 1 (its card shut a frame late, for the same reason) |
| [51676111722](https://github.com/AlonKellner/chem-game-v2/actions/runs/51676111722) | the same six on bba51ee37 (`show_text`'s names read where they lie now) | all green but one check of `test_name_cards` (a card turned this frame is at its whole share: its fade starts the next) |
| [51678233778](https://github.com/AlonKellner/chem-game-v2/actions/runs/51678233778) | `test_name_cards`, `test_text_spans` on 242997a07 | 11 cases (2523 assertions) and 5 cases (4403), green |

What the first person-paced runs found and changed: the names' Tab stop sorted by where the names lie came after other
groups, whose focus shut the details (and the names with them), so Tab never reached one: the names' group now sorts
right after the tutorial's card. A press of the keys at a panel's name comes at the panel's own point: it is taken to the
screen first. A card's middle is its picture, a point on no name (a point lower lay on its "made of" names).
