# TDD 1865: the list and its menus in look B

The user chose look B on 2027-01-01 (white cards, blue headings, one corner of 2 px on everything). The drawing of its menus is question
2302 (`pictures/lookB/menus/menus_x1.png`); the Judge's three words on it are built in. This stage is the panel of the puzzles and the
experiments with its settings, packs, models and replays. The tabs on the screen's sides and their panels are the next.

| | before | now |
|---|---|---|
| the panel | dark grey, buttons of five sizes | a white card under one row of tabs, the open one blue |
| to the experiments | the puzzles' button, renamed while they are shown | a tab of their own (`menu:list`); the open list's tab leaves it as it is |
| a section | its title repeated in each row | one heading over its puzzles, with how many are solved; a step lighter than the open tab |
| a puzzle's row | 84 px, two buttons always | 56 px: number and title, what it asks, its kind, solved / next / locked |
| "how far to trust it", "edit a copy" | in every row | in the row pointed at, or under the keys |
| "summary" of a finished section | on its first row | in its heading |
| a search | | rows by nearness, under no headings |

A tab answers from every panel. An open panel took every press first, so from the packs or the settings some of the others were dead.

All colours and the corner are `look_b.hpp`'s. The settings, packs, models and replays are painted by their old code; `look_b_from` turns
the dark look's colours to look B's, by what each part is and what each word stands on.

In the settings the label of the export's formats lay on the line over it (on main too): it stands beside its buttons now.

A screen reader was told "on" by the old green of a painted button; it now takes the new blue as well, and the bench that is open is told by
what it is and not by its row's colour.

Test: `test_menus_1865.cpp`: each tab by a hand at a person's pace from every other, every puzzle and section reached, the links by pointer and
by keys, no text of a panel on another, and every word of each panel against its ground (4.5 to 1; white on the chosen blue, 4.2). `test_puzzles.cpp` and
`test_list_lines_1855.cpp` go back to the experiments by their own tab.
