# Stage 1646: a click that was never played

A tutorial step's gestures (`play`) are handed out while one of its checks asks something of the player (`Tutorial::gestures`). Beside
waits alone they are never played, by any of verify's modes, and nothing said so.

**What it did.** Stage 1345 gave copper_ore a step "Until it is dry": one check, a wait, and a click on 60x. The clock stood at 1x since
step 23, so the drying (260 s of the lab) and the cooling after it (1,489 s) ran at 1x, 1/60 s a step: 105,000 steps, where the lesson had
taken 11,300. Its recorded time went from 11 to 42 minutes, its test from some 50 s to over 280 s on a Mac and to its limit on the runners,
where five trains ran it twice (reported as flaky). A player who does what the step says clicks 60x, and that works.

- **copper_ore**: the step has the check its other fast steps have, "the clock at 10x or more". Its records are made
  again: 14 minutes (384 s on the screen, from 2,102); 11 before Stage 1345, whose washing and drying are the other three. The readings of
  steps 26 to 28 move within their resolution (the acid's 19.7159 C is 19.7155 C); no approval is listed.
- **The test** (`test_tutorial.cpp`): no step of `data/tutorials` has gestures beside waits alone. Eight have, listed in it, owed by the Chem
  group: alum 19, ammine 22, dumas 13, gravimetric 21 and sulfate 21 are played slower than their words say, and mending one makes its
  records again; copper_cycle 20, separate 13 and yield 21 stand at 60x already. One mended must leave the list.
- **`make ask`** names every lesson a branch makes more than a quarter longer (`data/times.json`), with both figures (the inbox's word).
  It refuses nothing.

**Why the pace hold did not show it**: it holds samples of 10 lab seconds at the 10x and 100x caps, whatever the lesson's clock is.
