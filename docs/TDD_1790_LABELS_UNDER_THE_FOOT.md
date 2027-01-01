# Stage 1790: labels under the foot, names, the title above the checklist

A look stage (inbox/SHOW_FIRST.md): built rough, asked with stills. GAME_SPEC §13 (the screen's labels).

- A vessel's plate hangs at its foot, its goal's label under it with the arrow up; the plate's room is from its left neighbour's
  middle to its right neighbour's middle (less a margin); a line that does not fit is cut at a whole word with "..." (the head before
  ":" or "," first), and only the plates that touch are cut further. A plate of a vessel behind the cabinet, a drawer or the
  checklist is not shown, and has no leader; goal labels keep theirs. The puzzle's number and title stand above the checklist.
- Tests: `test_goal_labels_seen.cpp` over all 80 puzzles, cabinet shut and open: no plate without words, every label within 45 px
  of its vessel's middle; `faint pour bars` place 12 holds in the pour's opening view.

## Changed lines of main's tests

- `test_label_types.cpp`, `test_goal_strip.cpp`, `test_puzzle_next_1670.cpp`: a label's place (under the foot, not over the mouth).
- `test_goal_labels_seen.cpp`: main's "lies over the mouth of <other vessel>" rule is replaced by "lies on the vessel" and the
  under-the-middle rule; it contradicts the design (a label hangs above whatever lies in a row below) and failed in 28 cases.
- `test_faint_bars.cpp` place 12: the fixture's `whole` and `lift` parameters; the held vessel's card fades, and every bench label
  that no chip meets stays whole.

## Fail-first

passes on base: faint pour bars: the held vessel's own label fades while the pair is faint, the others stay (Stage 1745): a fade is the same on base; the lines changed are the labels it reads (plates at the foot), not what it holds
passes on base: goal look: a met goal's tab is green and says done; the pointer on a row, or on the goal's label on the bench, makes the row's edge orange (Stage 1772): only where the label stands moved (the test finds it by its element); what it judges, the edge's colour, is the same on base
passes on base: puzzle next: a marquee held down and dragged across its place on a zoomed view takes the vessels the pointer encloses and leaves the next out, as with no button (Stage 1670): its start moved out of a place a label now stands in; the marquee's own behaviour is unchanged
