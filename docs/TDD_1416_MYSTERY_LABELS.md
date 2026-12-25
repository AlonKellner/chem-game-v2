# Stage 1416: the secret puzzles' mystery labels, first puzzle 27

**Why**: the user's label design (q1176: given, mystery with "?", goal, marker; GAME_SPEC §13.10 Label types, built in
Stages 1245, 1246, 1292) has no puzzle wearing a mystery label. The Inbox's answer to q1464 (2026-12-25): go on with
mystery labels on the secret puzzles; start with one puzzle and person-paced tests, then the rest.

**The rule**: in a secret puzzle, each vessel whose answer is the puzzle wears a mystery label with the question the
puzzle asks as its guess, **the same guess on each**, so no tag gives its cup away (a tag that differed from cup to cup
would be a hint the player had not earned). Solving the bench turns each over (Stage 1246/1292): a tick where the guess
was right, a cross and what it held where it was not. The tag is the question made visible, and its turning over is the
reveal.

**Puzzle 27, Hold the salt** (`data/puzzles/hold_salt.json`): cups 1 to 6 each wear `{"type": "mystery", "text": "salt
water", "right": ...}`, right on cups 1, 3 and 5 (the salt cups). Data only.

**The rest, proposed** (later stages, one at a time):
- 37 (acid or water), 45 (one dye, a little base) and 52 (sharp or deep), two-way: "acid", "acid" and "the strong acid".
- 18 (heavier for its size): its trays already name the answers; no tag (the trays are the goals).
- 38, 41 and 44 (three or four kinds): one guess cannot be the same on each cup and mean anything; left for the user's
  look (a tag per kind, or none).

**Tests** (`native/tests/game/test_mystery_labels.cpp`, failing first):
- each of the six cups wears the guess "salt water", which says neither right nor wrong, and nothing paints "it held";
- at a person's pace: the hand glides to cup 2's tag and presses it: "a guess, to check", no value; solved (each cup into
  its jug), the salt cups' tags read `guess, right: "salt water"`, the others `guess, wrong: "salt water"; it held H2O`;
  cup 2's chip then reads "wrong: it held ...".
- `test_puzzle_mysteries.cpp` (Stage 1362) takes the bench's own mystery guesses (the author's words, read from its labels) out of each
  line before looking for answer words: the rest of the line, and every other line, is held as before (the inbox's q1478: skipping whole
  lines was looser than needed).

**Records**: none moves.
