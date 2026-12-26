# Stage 1435: the puzzles in sequence

**The user** (2026-12-25, through the inbox): "a mode or option to play all puzzles in sequence. Then, it should be given to
Playtest, and an agent playtester should be able to solve the entire thing end to end. This mode should have a \"next puzzle\"
button unlocked when the puzzle is completed successfully, and a \"previous puzzle\" button to go back. There should also be a
menu with all puzzles in order, and the player should be able to go to any of the puzzles they unlocked so far at any time."
Requirement R-PUZ-SEQ.

## What it does (GAME_SPEC §13.7 "In sequence")

- The puzzles' list has "in order" (`menu:puzzles:order`), off by default: free play stays as it was (every puzzle open).
- On, puzzle k is open when it is solved, is the first, follows a solved one, or is no later than `reached`. Any other is
  locked. Its row is painted "locked", and its value says "locked: solve <the one before> first". A press says why and
  opens nothing.
- The puzzle's card (the help card, Stage 1171) has `puzzle:previous` and `puzzle:next`. Each value is where it goes
  ("open: 19. ..."), why it is locked ("locked: solve this one first"), or "the first puzzle" / "the last puzzle". Next opens
  only once this puzzle is solved, however it was solved (an undo or a rewind included: the inbox, 2026-12-25).
- News, said once: "Solved. Next is open: <title>" at the solve; "<title>. Goals: ..." as a puzzle opens by them or the list.
- The rules: a solved puzzle stays solved; previous and next open the bench fresh, so the hand is empty and the old
  puzzle's panels are gone; reset resets this puzzle alone; progress is never lost.
- Kept in chem-progress/1 as `"in_order": true` and `"reached": "<id>"`, so a restart keeps both. Older files lack them and
  are read as off.
- Headless (for Playtest): `chem_tool play --sequence [PUZZLE] --progress FILE`.
  - PUZZLE is an id or its number. Every puzzle before it is let in (`reached`). With none, play starts at the first one
    not solved.
  - FILE is made where missing, read at the start, and written at each change. It is never the player's own.
  - Without `--progress`, a fresh start in memory.

## Tests (`test_puzzle_sequence.cpp`, failing first at 916a93f268; at a person's pace: the hand glides 0.5 s to each name)

- Next is locked before the solve (a press says why, nothing opens) and open after it. It opens puzzle 2 and says it.
  Previous goes back, and the puzzle is still solved.
- The list's rows say solved, open, or locked with the reason. A locked row opens nothing. An unlocked one opens from
  anywhere. With the order off, everything is open and there is no next or previous.
- Progress keeps the order and `reached`: a fresh screen given it opens the same puzzles; `reached` lets in up to it.
- By text (`TextPlayer`): next and previous by name, their state in words, the solve and the new puzzle said as news.

## What follows (Stage B, the inbox: keep it close behind)

- A report a puzzle at close.
- One journal a puzzle, replayable alone.
- Every puzzle's walk-through played on the bench the sequence opens, to its goals, by a machine.

Then Playtest's run end to end.

**Records**: none moves (a mode off by default; the list's paint changes only with it on).
