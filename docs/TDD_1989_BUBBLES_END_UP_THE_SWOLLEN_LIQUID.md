# TDD 1989: bubbles end as far up the swollen liquid

GAME_SPEC §11 (Boiling over), §12.8 `SM1`.

**What was wrong.** precipitate's step 5 heats a beaker to a boil at 60 times the clock. As its bubbles first reached the surface the top 24
rows of the liquid whitened in one frame (by 8.3). `bubbles::boil` finds where they end in the liquid without its vapour; Stage 1357 put
the end at the swollen surface, once they reach it. Short of it the end was still the unswollen liquid's: it went from 2.24 to 2.76 cm in
one step of the lab, its steps before 0.27 and 0.35.

**Now.** The end is stretched by the swell always: as far up the swollen liquid as up the liquid alone. At the surface it is Stage 1357's.

**What it changes besides.** The readout's "gone N mm up", and how far the sound has a bubble rise, by the swell. The lab's state: no
digest, no record.

Test: `test_bubbles_swell_1989.cpp`, step 5 walked.
