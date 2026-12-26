# Stage 1382: the puzzle's help card folds to its tab

**Why** (the user's look of 2026-12-25, through the Inbox): "it's really good, but after I opened it fully, it covers a
lot of the screen. Maybe there should be an `x` to minimise it, or maybe have it like all other menus, minimised by
default until focused, and pinnable." The Inbox chose the second, the house pattern of the supplies and details booknotes.

**What changes** (stacked on Stage 779, which reworks `ui_booknotes.cpp`)
- `ui_impl.hpp`: `fold_keeps(tab, open, reach, x, y)`, the booknotes' reach rule lifted out word for word (Screen's
  review), and `Fold` (hover, pinned, since: `follow`, `press`, `set_hover`, `fade`, `told`). `booknotes_hover` calls
  `fold_keeps`, so the booknotes and the help card keep one rule.
- `ui_help.cpp`: a puzzle's card has a tab (`booknote:help`, "help", 120 by 32 at its corner) and is folded to it by
  default (`help_layout_as(open)`). The pointer on the tab opens it (`help_follow`, from `booknotes_hover`); a click on the
  tab pins it or lets it go (`help_press`); the pointer gone from card, tab and the gap between folds it unless pinned.
  Hints revealed stay revealed (they were always kept per puzzle).
- SM1: the card fades in and out over 0.2 s by scaling the alpha of its paint commands; turned back midway, it goes on
  from where it had got to (`since` set so the fade is kept, Screen's review).
- The keys: focus on the tab or on a name in the card opens it; focus elsewhere folds it unless pinned (`ui_a11y.cpp`,
  beside Stage 679's booknotes).
- The tree: the tab groups with the booknotes (`reach.hpp` opens it as a booknote's panel), and says Stage 1349's words:
  "pinned open: a press unpins it", "open, not pinned", "shut, not pinned".
- No `x`: the pin is the booknotes' way, and the user named it as the house pattern.
- A section's summary card does not fold (it comes once, as its last puzzle is solved, and has its own "close").

**Tests** (`native/tests/game/test_help_fold.cpp`, failing first, a frame at a time):
- folded on opening; the hand on the tab opens it; down into it, a hint clicked; the hand away folds it; back, the hint
  is still there;
- a click on the tab pins it (open with the hand away), another unpins it;
- in over frames, never at once; turned back midway, no frame moves it more than one frame's share;
- the keys: focus on the tab opens it, on a hint keeps it, on another booknote folds it.
- `test_puzzle_help.cpp` reaches the card through its tab (its person-paced test by `reach::way_to`; its reader rests
  on the tab first); `test_text_player.cpp`'s card test pins it by "click booknote:help".

**Records**: none moves.

## After 779 and 1326 landed (2026-12-26)

- **Main's tests that read the card** (1365's number and title, 1435's next and previous, 1486's "given: a table"; the
  branch's first gate on main merged, run 51935939353) read it folded. One way for all of them, as 779's
  `reach::rest_on_pill`: `reach::rest_on_help` (tests/support/reach.hpp) takes the hand to the tab and rests there before
  a card control, or before what the card tells, unless the hand is on the card already (a card the keys alone opened folds
  as the hand moves off it, as for a person). 1435's reader reaches next and previous by name while the card is folded (the
  focus opens it: its `said`); its text play opens it at the tab (`hover booknote:help`). Every other test that loads the
  puzzles passed that gate: none reads the card. The card's tests on the runners: 24 of 24 (run 51939891991).
- **Stage 1326's rest** (the Inbox: one reach rule for both): the tab opens the card once the pointer has rested on it
  `BOOKNOTE_REST_S`, on the booknotes' clock (`Fold::rest`, from `booknotes_rest`, so `Ui::hand_rests` rests on it too);
  a brushed tab opens nothing (a new test, at a person's pace); a press, or the keys, open it at once. The fold's own
  tests rest on the tab where the hand lands on it.
