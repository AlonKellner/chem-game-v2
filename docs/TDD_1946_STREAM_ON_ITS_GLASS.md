# TDD 1946: a vessel waits over its place until what it let go of has landed

Main's red since Stage 1897: `lab_tests.stream.9` (Stage 1354), "beaker~stream on layer 1, its glass on 0, at step 15" of
`sulfate`. Seen by a train (run 53279675194).

**Cause.** Stage 1897 keeps what still falls on the hand's layer as the vessel it left is set down. In `sulfate` that is a tip: the
beaker's residue let go at once, which `tipped_out` draws as a powder's `~stream` for some 0.3 s (traced: every frame at fault has
it, at 113.80 to 113.93 s of the screen's clock). Its glass had gone to the bench's layer, and Stage 1354 has a stream on its
glass's own layer at every frame.

**Now.** A vessel let go of glides to just over its place on the hand's layer, and comes down from there on the bench's (Stage 557).
It now waits over its place until what it let go of has landed (`Landing::waits_s`), and comes down then. What falls is its
glass's at every frame (Stage 1354) and never goes behind the glass it falls into (Stage 1897); `falls_near` is gone.

**Three tries that failed.** Stage 1897's rule for solids alone, and for a tip alone: `stream.9` fails as on main (a tip is both).
The glass kept on the hand's layer where it stands: `stream.9` passes, but the glass then changed layer with its foot down, and
the walk of `sulfate` 15 jumped there by 24.2 (clean before).

**Why it was not seen.** `stream.9` is over the gate's time limit: it was among the entries the gate of 1897 left to main, and its
ask did not name it.

**Not changed.** The lab: no digest, no reading. No test is changed.
