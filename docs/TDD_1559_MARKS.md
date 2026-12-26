# TDD 1559: a marked place on the bench, and the hand

GAME_SPEC §13.24, "A marked place on the bench" and "The hand". Puzzle 2a ("set the cup down on A"); the user asked for
"a general place goal, reusable later". The design was settled with Puzzle (approved: one colour, one square, `on_mark`
built on Stage 1550's `square_x`/`square_y` rather than as a reading of its own, the letter fixed). Mishap asked that
the hand be the lab's fact, per item, so Stage 1551's burn can read it; it is, saved and not digested (the gate's
in_the_way test: a refused guided step must leave the lab's digest as it was, and a hand that only held changed it; the
review: a field that steers saved state, the goals' timing, must be saved, or a lab loaded mid-carry goes on otherwise). Stacked on Stage 1550 (its squares'
reading), so it lands after 1550.

## What a mark is

- An item of kind `mark` (`Kind::Mark`, kinds.cpp): one square, `"label"` its letter, no cell, no matter. It is built
  clamped (`build_mark`), so every lifting command refuses it (Stage 1199's `clamped_not_lifted`), and `lift` too.
- It takes no room: `standing_in` (placing, restoring, setting beside) and a move's overlap both pass over a mark, so
  anything may be set down over it.
- `on_mark` (conditions.cpp for the view, lab_items.cpp for the lab, the same law): the item's square read as Stage
  1550 reads it (on the bench, not in the hand), and the mark's square under its foot row (the footprint's bottom row, where its body stands): 1, else 0. A mark the
  bench does not hold, or a measure that is not a mark, reads nothing, so a goal naming it is never met.

## The hand

- `Item::in_hand`, saved and not digested (state_tables: a lab opened again goes on with what was in the hand, and a
  hand that only held moves no digest: the gate's in_the_way and threaded tests hold that), told in
  `ItemView::in_hand`, read as `in_hand` (1 or 0).
- `lift` (a LIFTS command: refused for a clamped thing, a mark, or what is off the bench) and `set_down` (anything in
  the hand, wherever it went: TRASH_OK, so a thing carried to the trash is let go there). A second lift or a set_down
  of what is not held is refused.
- What is in the hand stands nowhere: `square_x`/`square_y` read nothing and `on_mark` reads 0. This replaces any rule
  on the screen's side: the goal reads the lab's fact.
- What stands on a mark stands on it by its foot: the footprint's bottom row (where the body is drawn), in its columns
  (`stands_on_square`, conditions.hpp; the lab's, the view's, the tree's and the readout's readings all call it). The
  rows above are the vessel's height's room, not where it stands.
- The screen (`Ui::Impl::tell_hand`, each frame after the lab's last steps are collected) compares the lab's hands with
  its own carry (picked up by a click, `carrying`, or dragged with the button held, `moved`; the item in hand and every
  item of a selection carried with it) and sends a lift or a set_down when they differ. A signal part, a mark or a
  clamped thing is never asked, and a hand command the lab refused is not asked again until the carry ends
  (`hand_refused`). It is sent to the lab directly, not through `act`: a hand is no gesture of its own; the journal
  keeps the two commands, the procedure (the report) and `procedure_steps` (the replay library's chapters, the run
  comparison) leave them out. One place serves every way a carry ends (put down, put back, stowed, trashed, a fresh
  start), without a call in each.

## What is seen

- The tape: four slabs of `tape_yellow` (ui_kinds.cpp `body_mark`), 1 cm wide (at most a quarter of the square), laid
  2 mm in from the square's edges, 0.2 mm thick, half a square behind what stands on it.
- `tape_yellow` is a measured yellow pigment: the BabelColor average of the ColorChecker Classic's yellow patch,
  fitted as a base, a logistic rise and one band (a surface may now have a `rise`, as a transmitting medium may).
  Gate test: within 0.015 of all 36 measured values (the fit's own worst is 0.011). `docs/DATA_SOURCES.md`, "A mark's
  tape".
- The letter is a dark chip of the screen's own (`paint_marks`, `mark_chip`), 24 px high, in the middle of the square
  at every zoom, drawn under the HUD labels. It is the label, whatever stands there.
- The tree: a mark is told as an item, `item:<id>`, its label "mark A" and its value "nothing stands on it" or "on it:
  <name>". Its readout's line says the same.

## Tests (`native/tests/game/test_marks.cpp`)

1. Lab: carried over the mark and held 3 s, not on it and the goal not met. Set down, it is on it; the goal is met
   after its `for_s` of 2 s, not before. Lifted again, it is off.
2. Lab: a mark refuses lift and move; a set_down of what is not held and a second lift are refused; the label stays
   "A"; an unknown mark reads nothing.
3. Lab: saved mid-carry, the bench opens again with the cup in the hand (no square), its digest the same; set down,
   out of it, and a save with nothing in the hand writes no hand.
7. Lab: a cup listed before the mark it stands on opens (anything may stand over a mark); `on_mark` and `in_hand` are
   said with no unit, by name ("on mark spot_a", "in the hand").
8. Screen, at a person's pace: a press on the mark takes nothing and is refused nothing; a rectangle drawn over two
   cups and the mark takes the cups, never the mark; the two carried together (dragged by the first) are both in the
   hand and neither reads a square or the mark; let go, neither is; the report has no lift or set_down.
4. Measured: the tape's reflectance against the 36 values.
5. Screen, at a person's pace: the cup walked to over 24 frames, picked up (in the hand), walked a second to over the
   mark and held 3 s (not on it, the goal waiting, the mark telling "nothing stands on it"), put down (out of the hand,
   on it, "on it: cup", the label and the drawn letter still "A" where they were), met after 2.5 s.
6. Screen: drawn flat, a yellow band at the mark's square.
7. Lab: a cup listed before the mark it stands on opens; a cup whose top row only is over a mark is not on it;
   `on_mark` and `in_hand` have no unit and a name.
8. Screen, at a person's pace: a press on the mark takes nothing; a rectangle over two cups and the mark takes the
   cups; the pair dragged (held a quarter square off a cup's middle) is in the hand, let go a square to the right
   (checked), out of it; the report and the replay library's chapters (`summarize_journal` of the recorded journal)
   hold no lift or set_down.
9. Lab: a cup lifted and trashed is set down there.
10. Screen: a timer and a clamped flask dragged: nothing asked, nothing refused; a cup taken by a press on the tape.
11. Screen: a cup picked up by its middle and let go with the pointer on the tape stands on the mark (`snap_to_mark`);
    a cup, and then a chosen pair, carried to the trash through the Supplies card are let go there, nothing refused.

On 1550's tip all of them fail: there is no `mark` kind, no `lift` and no `on_mark`.

## Records

The screen now sends `lift` and `set_down` as it carries, and these go into the lab's journal. A session's record that
counts commands or hashes the journal may move. Every walked experiment carries things, so records of that kind are
made again on the train, listed here when they move. No state digest moves: `in_hand` is saved and not digested. The screen tells the hand with each pointer, in the pointers'
order (not by the frames between, nor while a bench is authored or a command runs beside the frames), so a run
beside the frames and a plain one tell the same.

Left out: marks of other colours, sizes or shapes (Puzzle: one for now); a mark placed or moved by the player (it is
the author's); an on-screen hint of the goal at the mark (the goal strip carries it, Stage 1513).

## After Stage 1550 (merged from main)

Stage 1550 wrote that the lab is not told of a carry, so a vessel in the hand reads the square it LEFT and a cup lifted
off a mark goes on reading it. This stage tells the lab (`lift`, `set_down`): a vessel in the hand reads no square and
no mark. 1550's paragraph (GAME_SPEC "Where a vessel stands") and its comments in `lab_items.cpp` and `conditions.cpp`
are made to say so; its tests read a vessel stowed, standing in another and put back, none of them in the hand, and
hold as they were.

## The review's mends (Opus 5.6, 2026-12-26)

- The hand saved (not digested), not declared derived: it steers the goals' timing, which is saved.
- `lift` and `set_down` left out of the procedure (journal.cpp): the report and the run comparison read no hand.
- A selection carried together is told whole: every chosen item, and a drag as a click's carry.
- A mark is out of a press's hit (`item_at`) and a rectangle's take, so a group never sends a `move` naming it.
- A mark listed after what stands on its square opens; `on_mark` and `in_hand` have no unit and a name.
- `separate`'s pending share line, left from the hand's first, saved design, taken out (no record moves).
- GAME_SPEC §13.24 named where §13.5 was.

## The review's mends, round 4 (Opus 5.6 PASS, its majors mended before the ask)

- A thing let go with the pointer on a mark's tape stands on it by its foot (`snap_to_mark`), however it was held:
  before, a cup held by its middle landed a row low and did not count.
- A refused hand command is asked once a carry, the set cleared when a new carry begins (not when none is carried).
- A water tap's pillar is covered by no mark. The hand is told only of what stands on the bench: a copy taken from
  Supplies, or a tube lifted out of a bath, reads `in_hand` 0 while carried (GAME_SPEC says so).
- Tests 8, 10 and 11 as listed above; 11 fails on the drop before `snap_to_mark`.

## The review's mends, round 3 (Opus 5.6, 2026-12-26)

- `set_down` is TRASH_OK: a thing carried to the trash is let go there (before, refused, and asked again a frame).
- A part, a clamped thing and a refused hand command are not asked of the lab again within a carry.
- `on_mark` by the footprint's foot row, not its whole box (a cup's top row over a tape is not on it).
- `procedure_steps` leaves the hand out (the replay library's chapters, next step, the comparison).
- The journal reads "do" only where it is a string.
- Tests 9 to 11: a cup carried to the trash and set down; at a person's pace a timer and a clamped flask dragged with
  nothing refused, and a cup taken by a press on the tape and let go on it; the report test recorded, its procedure
  required not empty. Each fails on the code before these mends (the footprint, the trash, the refusals).
