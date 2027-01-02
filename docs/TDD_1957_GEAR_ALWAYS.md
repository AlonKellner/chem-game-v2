# TDD 1957: safety gear on every bench, and the warning points at it

The user, 2027-01-02, playing "White, and white": "I heated a beaker and wanted to put on safety gear, but I couldn't. Putting on safety gear should
always be available. Hovering or clicking the danger warning should point toward the safety gear."

## What changes

- **Every piece on every bench.** A bench's `gear` said two things: what may be worn, and what is asked at a hazardous hold. It says the second alone now.
  `wear` takes any of the four pieces anywhere; no icon is greyed. Labs saved before are the same file, and take the gear too.
- **What a bench asks stands** (`hold_asks`, `held_caution`, `worn_throughout`: untouched), so no caution bar moves and no lift says more. Widening what is
  asked is Stage 1952's.
- **One notice had to learn of the gloves.** Where a bench asks no gloves, lifting a hot thing says that it burns your bare hands (Stage 1883). It never
  looked at what was worn, since nothing could be. In gloves it is silent now.
- **The warning points.** The pointer on the red line (Stage 1888), or a click on it for 4 s after, rings the gloves (the ring of Stage 1713) and draws a thin
  red line from the warning to the pill's foot, then up beside the gloves to the gloves themselves (the look of Stage 1799's pointer; the mask stands under
  them in the same column, so a line that ended at the pill named neither). It is drawn over the pill, in the pill's own red there. Which piece: the burn law's own guards of heat, no list. Eased
  over 0.4 s each way. Nothing is put on by it. The line of words stays while the pointer is on it: before, it left with the vessel's hover.
- **A press on the screen's own things, in a zoomed view.** The mouse outline's "settings" (Stage 1808) was looked for in the room's coordinates, so in a view
  fitted to the bench, as every puzzle opens, a click on it took the vessel behind it. It is looked for where it is drawn now, as the warning is.
- **The warning stays under the pointer.** Its beaker, pointed at, stands nearer and its titles with it; pointed at no more it settled back, and took the line 13 pixels up from under the pointer that had come to it (the line is 22
  high): the gloves were ringed, and a click a moment later took the beaker. The line is held where it was while the pointer is on it, and goes back a little each frame once the pointer has gone. The first gate found it, by the gesture `warning_to_gear`.
- What lies under a point is named `warning:ID` on the line (it was named the thing behind it), so a play of the hand records the press as what it is.
- By the screen reader: the warning is a button, and the piece says "not worn, it stops what the warning says".

## Tests

`test_gear_always_1957.cpp`: every bench of the game, all four on and off; a lab saved before; the lift in gloves and bare; the pointer and the click at a
person's pace, no jump between two frames; "White, and white" as the user played it. The gesture `warning_to_gear` is in the list for Playtest.

Main's tests changed, each by the user's word above:

| Test | Was | Now |
|---|---|---|
| `test_gear.cpp`, a piece is worn and taken off | on a bench with no gear, goggles are refused | they go on |
| `test_gear_pill.cpp`, a piece not put out | "not on this bench"; a click changes nothing | "not worn"; a click puts it on |
| `test_look_b_bars_1918.cpp`, the top in look B (Stage 1941's branch) | a piece not on this bench is grey, 3 to 1 on white and 3 to 1 from one that is there | it is drawn as one that is there, for it can be worn as well |

## On the white card (Stage 1941)

Stage 1941 makes the bars' pill a white card in look B's colours, so what this stage draws over it takes them: the line's end and its arrow are `look_b::BAD_INK`, a piece not worn is drawn in `look_b::INK`, a worn one as 1941 has it. 1941's grey for a piece
"not on this bench" is gone with the rule it showed: every piece is out on every bench.
