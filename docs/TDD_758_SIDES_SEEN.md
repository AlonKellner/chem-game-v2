# TDD 758: a split vessel's sides seen as they run across (Stage 758)

GAME_SPEC §6 (Side by side), §18 SM1. The fix-forward of Stage 704's standing row. The user, through the inbox (q293,
2026-12-22): land 704 with the sides row standing at 82; the next stage clears it, vertically: "the copper layer on
the right's floor grows in thickness from zero, using the established layers pattern ... exceptions to smoothness must
be rare and deliberate. This standing row is temporary; clear it in the very next stage." The inbox's q344, on the
user's behalf: "B: drawing the lab's own states replayed, at most 0.5x the lab's pace, when a split vessel's exchange
runs faster than the screen can show ... agree it with Screen before building ... say in the ask what the player sees
and can do while the screen is behind the lab (no hand acting on a state not yet shown)."

## 1. What was wrong

The sides beaker (copper sulfate solution on the left, water on the right, the partition open) exchanges by a lock
exchange: the copper solution runs under the water, the water over it, the front at 0.47 sqrt(g'H). In the lab it is
over in some 0.29 s, and the sides join (the split ends) once they are alike. At full time that is 17 frames, and
three things showed at once:

- **The right's floor layer** came in one frame (Stage 704's row, 82.2 by eye).
- **The surface's sheen went out** on the first step and came back at the join (27.2, then 25.1): a split side keeps
  its film (the top cell, no liquid) as a band of its own; once two liquid bands of different index lay under it, the
  column was graded (Stage 460), and its rays were traced without the surface. A true-traced picture of frame 1 with
  grading switched off showed the surface as frame 0 has it.
- **The join**: at 91.8 while the exchange played in a few frames.

## 2. What is done

- **The clock at half time at most** (`Ui::Impl::clock_speed`, `EXCHANGE_SPEED` 0.5) while a split vessel's open
  sides (no partition held, no porous divider) are unlike as wholes: each side's mean density (its liquids' and what
  is dissolved in them, over their volume) more than a thousandth from the other's. Their ends are no guide: the
  same liquid reaches both floors and both tops in the first frames, while the sides still differ (0.086 mol of copper
  on the left against 0.027 on the right). At most `EXCHANGE_MOST_S` (two lab seconds) from when they began, so a
  slow tail never holds the clock (Screen's caution).
- **Agreed with Screen** (2026-12-22): "yes, no clash. 764 reads neither clock_speed() nor the hand cap ... One
  caution: the cap must lift once the sides' liquids no longer differ visibly ... or the clock could stay at 0.5x for
  a long tail." No history buffer: the lab steps at half the pace, and the screen draws each state it makes.
- **What the player sees and can do meanwhile**: the lab and the screen stay in step (nothing is drawn behind the
  lab), the clock runs at half time for at most two lab seconds (the sides beaker: 0.29 lab s, 0.6 s of the
  screen's), and every hand acts on the state shown. The speed control shows the player's speed; the slower clock
  is the exchange's alone.
- **The layer new at a side's end grows** (`Flowing::Grown`, `note_grown`; in `drawn_item`): a side of one liquid
  till its step before that now holds a layer at its floor (denser) or under its surface (lighter) of a liquid unlike
  the one there: its layers but its own liquid's are drawn from that liquid's colour to their own over ARRIVE_S
  (0.3 s, smoothstep), each at the thickness the lab gives it. The lab cutting its layers again changes nothing drawn
  at once; the layer at that end thickens step by step as the lab brings it.
- **A split side's empty film is in no band** (`optics_scene.cpp`, `bands_of`): its top liquid's band runs on over
  the level, as a whole vessel's and the joined sides' do. A film with liquid or something floating in it stays a band.
- Dropped: the first build's hiding of what came (taken out of the end's layers and given to the side's own), which
  moved the side's level and jumped where the lab cut its layers again (59.1 at lab 0.025 s); the fake two sides of
  the work in progress.

## 3. What moved

- `bench/smooth/sides.json`: no row (Stage 704's 82.2 gone; main's 5.9 since Stage 695 gone too). A local walk of
  sides on the final commit: none at once.
- divider: its record's row as it stands (step 5, "The goal", 57.2 recorded; walked 55.0 and 52.0).
- No digest: the lab is not changed; the clock's cap is the screen's.

## 4. Phases

| Phase | What | State |
|---|---|---|
| 758.1 | The layer grown in (first build), the clock cap agreed with Screen | done |
| 758.2 | The cap by the sides' wholes; the ease by colour; the film in no band | done |
| 758.3 | sides' record made again; the gate; the ask | in progress |
