# TDD 1367: the reaction signs on the screen, their panels, and a bench that hides what forms

GAME_SPEC §13.24, §18 RS2. Puzzle system 11, the screen's phase of Stage 1165's reaction signs (`docs/TDD_1165_REACTION_SIGNS.md`,
its phases 2 and 4), from the user's answers to inbox questions 1085 and 1115: one sign on a vessel for each net process
running in it, opened to its equation, its names and its heat; a bench may hide the products, so the player finds out
what forms. Screen saw a mock-up first and asked for six changes (below), all built.

| Phase | What | Test |
|---|---|---|
| 0 | The mock-up, made again after Screen's review: `~/Library/Caches/chem-game-v2/wip/reaction_signs/A_sign_panel.png` (`gen.py`; the first, `A_sign_panel_v1.png`) | |
| 1 | The bench's `products_hidden` (chem-bench/2): read, in `LabView`, saved, not digested | `test_reaction_signs_screen.cpp` |
| 2 | `lab::signs` (`lab/sign_cards.hpp`): the badge's heat and mark, the panel's lines, the tree's words, RS2 | `test_reaction_signs_screen.cpp` |
| 3 | The badges (`ui_signs.cpp`), the panel as a name card, the press, the tree | `test_reaction_signs_screen.cpp`, at a person's pace |
| N | Sign-off | |

## Screen's review (and what was built for each point)

1. **Placement.** The badges go beside the vessel's top-right corner, outside the glass, not on its mouth (the mouth takes
   a pour's stream and the bar's foot, and the hover ring circles the vessel). The badge's left edge is the vessel's right
   edge and its top is the vessel's top, on the screen as the vessel is seen (a carried vessel's by its own picture's ease,
   as the HUD labels are placed). A row holds `SHOWN_MOST` (3), then a "+n" box counts the rest that run.
2. **Presses.** A press on a vessel takes it up (Stage 1248). The badge is a name of the screen's (`names_shown`) whose box
   is exactly the badge, with none of the name's `NAME_PAD_Y`. `names_press` runs before the room's press, so a press there
   is the sign's: it pins the panel and is taken. A press a pixel off it, on the glass, goes on to the vessel. Tested.
3. **Opening.** A rest opens the panel, a press pins it, and leaving unpins it. Puzzle's `Fold` (the tab, the open
   panel and the gap between) was not on main when this stage was built (grepped 2026-12-25), so the name cards' own
   equivalent is used: a card is held while the pointer is in the rectangle spanning its word and the card
   (`spanning(anchor, at)`), so the gap between badge and panel holds it. For a sign's panel (`NameCard::entered`), a
   pinned panel whose fold the pointer has been in is unpinned once the pointer leaves it (a level-1 name card open over
   it still holds it). Pinned by the keyboard, with the pointer never in it, it stays until a press elsewhere or Esc. Its
   place (`sign_card_place`): over its badge, from the badge's left; at the screen's top edge, beside the vessel's row
   (past its last badge), then beside the vessel's other side, then under the vessel. It never covers its vessel: the
   first three by their place, the last by being under it. When `Fold` lands, the hold becomes its rule (one line in
   `names_follow`'s `holds`).
4. **Not colour alone.** The ring is orange where the process gives heat, blue (`0x6f8fe8`, further from the links' cyan
   than the mock-up's) where it takes heat, grey where it is not known. Inside it is a mark: a small upward flame, a tick
   down, or "?".
5. **SM1.** A badge's share is its running share (2 s, `FADE_S`) times its hand share (0.25 s, `HAND_FADE_S`). The hand
   share falls while its vessel is carried, out of the view or under a panel, and rises again when the vessel is set down.
   A zoom moves the badge with its vessel's corner in the screen's pixels, so its size never changes and it never pops.
   RS2 holds each badge's shares frame by frame.
6. **The tree.** `sign:<vessel>:<n>` is a button in the group `bench`. `control_of` makes it its vessel's, so Tab comes to
   it after the vessel's own controls (the tree lists the names in `names_now`'s order, the signs last). Its label is the
   equation as written and its value "gives heat, 105 W now", "takes heat, 3.2 W now" or "not known". Under
   `products_hidden` the label is what it takes, then "-> products to find out", and no product is named anywhere in the
   tree. Enter pins its panel, as a press does.

## The badges

`Ui::Impl::follow_signs` (each frame, before `names_follow`): each vessel's `ItemView::reactions` (the screen's shaped
view) matched to its badges, those running first, each to the badge not yet taken whose last sign shares the most of its
reactions (the same `signs::key_of` first). A net process gains or loses an equilibrium as its rates shift: the chalk's
sign in the first run on the runners was given a new badge whenever it did, so it moved along its row and its panel
named another sign's species. Matched by what it shares, it keeps its badge. A new sign that runs
takes its vessel's least free slot. A slot is freed only once its badge has faded out, so a badge never moves along its
row. A sign that stopped, or left the view's signs, keeps its last words while it fades over 2 s. Its name is
`sign:<vessel>:<slot>`. `paint_signs` (after the HUD labels, under the panels) draws it in the screen's own pixels.

## Its panel

A sign's panel is a name card at level 0 (`open_card`; `card_content` gives its words through `signs::content_of`), 440 px
wide, with no picture (`card_laid` and `paint_name_cards` leave out a picture where the content has none). Its lines:

- "reaction in the flask · running" (or "stopped" while it fades);
- the equation in runs (`signs::equation_runs`): each term's formula written back in the table's spelling
  (`table_formula`: "Ca2+" to "Ca+2", "SO4 2-" to "SO4-2", the table's own written forms first), laid by
  `typeset::formula_runs` with its counts lowered and its charge raised, its phase after it, and a coefficient glued to it;
- "from" and what it takes, "makes" and what it makes, each a `{name:<species>}` (`typeset::markup`), so each opens its
  own card over the panel (level 1). These are the species of `ReactionSign::changes` over a fiftieth of its largest, the
  largest first. They are the species that change, not the formula units the equation shows (HCl(aq) is hydrogen and
  chloride ions; the chloride, a spectator, is not shown);
- "heat" and "−17.8 kJ/mol, gives heat, 105 W now", or "not known".

Its height follows its words each frame (`names_follow`), so a figure that changes width never leaves text outside it.

**The arrow.** Stage 1173's drawn arrow (`typeset::Mark::Arrow`, `equation_runs` in `lab/reaction_log.hpp`) was signed and
queued but not on main when this was built (grepped 2026-12-25), so the panel writes "->" as text. When 1173 lands, the
panel takes 1173's `equation_runs` and `table_formula` in place of its own (the same reading of an equation), with the
right side kept for `products_hidden`.

## The bench's flag

`"products_hidden": true` (chem-bench/2's schema, `data/schema/chem-bench-2.json`, and the experiments' schema that holds a
bench) is read by `Lab::open` (any other value refused, with the reason) and given in `LabView::products_hidden`. A save
keeps it (`truth`, from Stage 1367, not digested, so no verify digest moves; a bench without it saves as before:
`data/schema/chem-save-2.json`). No experiment sets it yet: a puzzle's bench will.

## A secret bench

The land's own gate (after Stage 1246 reached main) failed in `test_label_actions.cpp`: on a secret bench (Stage 1170's
`limits.secret`, a mystery label on a cup of salt water), the sign's tree label was the equation and named NaCl before
the bench was solved. That was a real leak. While `LabView::secret` holds (secret and not yet solved), a sign names no
substance at all: `signs::label_of` and `signs::content_of` take `secret` and give `signs::SECRET_WORDS`, "a process runs
here: to find out". The panel says where the process runs, those words and its heat, with no equation and no names.
`Ui::signs` gives the same words for the equation. The badge, its ring and its heat's mark show as on any bench.
`products_hidden` is unchanged for a bench that is not secret.

## Tests (`test_reaction_signs_screen.cpp`, lab_tests)

The bench: chalk tipped into 0.1 mol of hydrochloric acid as it is set out (its `setup`). The sign runs for minutes,
since the acid's share a lab minute stays over the floor long after.

- RS2 holds a 2 s fade and fires on a sign come at once, gone at once, a jump and a share past 1.
- The flag: read, saved and loaded, absent from a save without it, and refused for "yes".
- The panel's lines (`signs::content_of` on the lab's own sign): the equation's runs, chalk and carbon dioxide named, the
  heat, no picture. Under `products_hidden`, no product's formula or name in any run or in the label. The ring's heat for
  gives, takes and not known.
- A sign fades in over 2 s (115 to 125 frames between none and all, never down, RS2) beside the vessel's corner, located
  and named where it is.
- At a person's pace: a press on the badge pins the panel and takes nothing up. The pointer leaving unpins it and it
  goes. A press a pixel left of the badge takes the vessel up.
- At a person's pace: a rest opens the panel after 17 to 19 frames on the badge, faded in (NC1), on the screen and over
  none of its vessel. Its names are found in it, and its tree's words are checked. It is held across the gap to its
  middle, pinned by a press, and leaving unpins it so it fades out a little each frame.
- At a person's pace: the vessel carried, its badge out within a quarter second, a little a frame. The badge takes no
  press while carried, and comes back over frames once the vessel is set down. A zoom of 30 frames keeps it at the corner,
  24 px, wholly shown.
- Tab from the vessel's square comes to its sign after its controls only. The sign is a button in `bench` whose label is
  the equation and whose value is its heat. Enter pins its panel.
- A puzzle's bench at a person's pace: the label says products to find out, chalk is named in the panel, and no product
  is named in the tree.
- A secret bench at a person's pace (the chalk bench with `"limits": {"secret": true}` and no goals, so never solved): the
  badge is shown whole, a rest opens its panel, and a press pins it without taking the flask. Every `sign:` element's
  label is the secret words and its value its heat, naming no formula of the reaction. No name element lies in the
  panel, and the drawing holds the words and no formula more than before the panel opened. Written against the leak
  that Stage 1246's test caught on the land's gate (the label was the equation).

## Records

No verify digest moves: no state is changed and the flag is not digested. A screen picture where a sign runs now shows
its badge (the badge is new on the screen); see the gate's report for the records it holds.

## Not in this stage

The atoms coloured by where they came from (Stage 1165's phase 3). A "+n" box is drawn but takes no press: the signs
past three are told by its count alone (a later stage may open a list from it).
