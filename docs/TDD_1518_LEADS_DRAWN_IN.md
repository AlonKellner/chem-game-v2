# Stage 1518: a lead put on grows from its end, one taken off draws back into it (battery step 5, SM1)

## The request

Main's smooth walk (51756889526, section J; Screen gave it to this session, 2026-12-25): battery step 5 ("Through a
resistor"), at 49.8 s of the screen's time, body 48 by 131.6 over 20 tiles at (800, 896): of the two wire leads between
the pots, one is gone the next frame. A new SM1 row is made smooth in its stage, never recorded.

## The cause (read from the code, 2026-12-25)

Step 5 sends no command about the resistor itself: it is two `unlead`s and then three `lead`s. A click on the LED's anode
sends `unlead copper2:led.anode` (`ui_leads.cpp` ~30), the cathode's the zinc1 lead's; the lab erases the pair
(`lab_circuit.cpp` ~386) and the view's leads lose it (`lab.cpp` ~1475). The screen draws each lead as six bars straight
from that list (`ui_compose.cpp`, ~2974 to 2987 on main) and keeps nothing between frames: the next frame has no bars for
it, all six gone at once; a lead put on comes whole in one frame. Its bodies are named `a:b`, no item's: SM1's "the
screen's own".

## The mend

As the screen's fade of a flame that goes out (`flames_shown`), on the screen's own clock: the screen keeps each lead as
last drawn (its ends, colour and the share of it shown). A lead put on grows from its first end over 0.25 s; one taken
off draws back into that end from where it last lay, then is gone. Those there as the screen first opens are drawn whole;
settled, the bars are today's exactly. The state is swapped with the theory lab's view (`ui_shadow.cpp`, `ui_impl.hpp`).
Stage 1494 (wires: one router) takes this grow and withdraw over when it lands.

## Tests

| Test | What it holds |
|---|---|
| `smooth: at a person's pace, battery's step 5: ... (Stage 1518)` (`test_smooth_screen.cpp`) | frame by frame at 60 Hz, a lead taken off goes over 10 to 20 frames and one put on grows over 10 to 20, never more than a tenth of its length a frame; should fail on main (whole in one frame) |

## Records

No lab record moves. Pictures taken just after a lead command may change (the screen's): listed at the ask if any moves.

## To do before the ask

Build and run the test (it has only been syntax-checked), walk battery on the branch (step 5's row gone; step 7's too if
it is the same cause), CHANGELOG, `docs/ARCHITECTURE.md` line, GAME_SPEC §13 sentence, the gate, then "ready to ask 1518"
to Screen.
