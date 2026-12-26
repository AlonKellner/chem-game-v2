# Stage 1607: a test that zooms to a thing asks that it sees it

## The question

Since Stage 779 things stand lower on the screen. A test that zooms to one of them may leave it past the screen's foot, and go on
reading pixels that show little of it. `drop_body.3` failed for that (Stage 1566), which was luck: another could pass. Stage 1566 listed
the tests at risk; none had been looked at.

## What was found

Each listed test asked, after its zoom, whether its subject's top, foot and sides are on the screen (run 52005199002, on main
9a33d4652's successor a340e1cc1):

- **The glassware tests see their flask whole**: `covers`, `kept`, `kept_walls`, `work`.
- **The flame tests see their flame.** In eleven entries of `display_paced`, `flame_brightness`, `flame_colours`, `glare` and `glare_drawn`
  the burner's foot is past the screen's, and nothing else is; what they read stands over the burner's top.
- `flocs_lab` asks already that its window is on the screen, and `sound` reads no pixel.

No test was blind. What each compares, its limits and its zoom are as they were.

## What holds now

`tests/support/reach.hpp`: `cut_off(ui, "item:flask")` says which parts of a thing are not seen, `flame_cut_off(ui, "item:burner")` whether the
burner's top and four times its height over it are. Each listed test requires it empty after its zoom, so a later change of the bench's
layout that hides a subject fails there, by name. Both ask for places alone: nothing is drawn and no count of rays moves.

`test_subject_in_view.cpp` holds that both fire on a zoom that cuts, and not in the whole view nor on a zoom of 16 that leaves the
beaker whole.

## Beside it: the CHANGELOG's title

On main since fcbd53e3e (Stage 1585's merge) the title stood under some 270 lines of entries, and twice since 83577fd18. The merge driver
splits the file at its `## ` headings, so a title that a union left among the entries was a part of the one above it and moved with it.
`merge_changelog.py` now puts it first, once; `lint_changelog.py` fails where it is not. No entry's text changed.
