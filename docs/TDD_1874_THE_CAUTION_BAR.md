# TDD 1874: the caution bar

The user (2026-12-31) asked for a bar that penalises dangerous behaviour which is not an injury. Ruled by the inbox
(2287, 2027-01-01) before anything was built: its rule, its place, its speed.

## The rule
What the hand holds asks gear (Stage 1708: a hot wall the gloves; a corrosive liquid the gloves, the coat and the goggles). A
piece of it is not worn, and caution falls. No list of items: a later danger joins by saying what it asks.
- **How fast**: whole in 30 s for the worst, a corrosive. That is a choice of the game with no source: at the skin's own three minutes
  a carry would cost 1 or 2 %, which nobody sees. A hot wall costs what it costs the hands (`item_burn`), no faster than the worst.
  One number, `data/burn.json` `caution.empty_s`.
- **The worst** of what is held, not the sum. A hot wall held bare costs hands and caution; caution does not pay again for that.
- **It fills** by the other bars' law (600 s from empty). A goal on `caution` is judged by the worst it read, as theirs are.
- Nothing is refused; the words about what was not worn stay as they are, beside it. No sound.

## The screen
A second row under the air, the person's rows' height and letters (A of the two pictures). The air's bar moved up to the first row and is 108 px
long like theirs, it was 128. Amber whenever it is below full, never red: nobody is hurt.

Puzzle 2a's last goal said "bars kept full" beside a bar that had fallen. It says "nobody hurt" now (ruled at the ask, 2389): what it asks stays, the
person's four bars at 0.99, and caution is no part of it, so a beginner's first bare lift does not lose the puzzle. Its summary, last hint and explanation say the same.

## What does not count yet
Stirring or pouring an open vessel at the bench without goggles; a flame; a pressure. A bench that offers no gear asks none, so its
bar stands. A carry given as one command takes no time and costs nothing.

## Tests
`test_caution_1874.cpp`, limits set first: 3 s of acid bare-handed is a tenth, nobody hurt; each missing piece alone is enough; gloves keep
a hot beaker's; a save goes on alike; on screen under the air and under a pixel a frame.
