# Stage 1941: the puzzle's help is a question mark in the top row

The user, 2027-01-02T09:47:24Z: "I want the help menu to be somewhere with the rest of the top menus, the clock and the health bars.
Maybe as just a question mark icon in a ciruclar/square button, so it's compact." (Row helptop.) Stands on Stage 1918.

- **The button**: 52 px square, 2 px corners, a white card left of the room's air, as tall as the bars; a question mark 34 px high in
  the links' blue; the open tab's blue with a white mark while its card is open; a dot when pinned. It is still `booknote:help`, told "help".
- **Its card**: where it was (x 700, 540 wide), 10 px under the button; 32 px shorter, the tab's row gone. Contents, rest, pin and keys as before.
- **A solved puzzle's "next puzzle"** stood over that empty row when the card was pinned. The card now goes down by 34 px as that button
  fades in, and up again as it fades, so neither covers the other.
- **A recorder's bar** (an author's) starts 64 px further left, clear of the button.
- **The card "Preparing the optical pass"** (Stage 197) lay over the question mark, the air and half the bars while the passes compile, which
  takes minutes at a cold start. It stands at the top row's left now, 600 px wide, over nothing.
- Not changed: a section's summary card; an experiment with no help has no button.

## Tests

`test_help_top_1941.cpp`: its place, size and mark, nothing else on it; a hand at a person's pace from the button to a hint and away, and
pinned; the card's way down under "next puzzle" a little each frame.
Readers changed in main's tests: `test_help_fold.cpp` finds the card by its width (was: its left edge the tab's); `test_look_b_bars_1918.cpp`
reads the card and the button as two places; a comment in `test_puzzle_next_1670.cpp`.

passes on base: help fold: the card turned back midway goes from where it had got to, a frame's share at a time (SM1; Stage 1382): only its reader of the card changed, from its left edge to its width, which is 540 on main too; what it asks of the card is main's.

**Main merged, 2027-01-02.** Stage 1850's tags of the goals handed in to Storage ("#1", "#2") stood on Supplies' tiles while it was open. They go as
it slides over them and come back as it shuts; each goal's row stands beside the panel meanwhile.
