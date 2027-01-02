# TDD 1946: a liquid's stream stays on its glass's layer

Main's red since Stage 1897: `lab_tests.stream.9` (Stage 1354), "beaker~stream on layer 1, its glass on 0, at step 15" of
`sulfate`. Seen by a train (run 53279675194).

**Cause.** Stage 1897 keeps what still falls on the hand's layer as the vessel it left is set down. In `sulfate` that is a tip: the
beaker's residue let go at once, which `tipped_out` draws as a powder's `~stream` for some 0.3 s (traced: every frame at fault has
it, at 113.80 to 113.93 s of the screen's clock). Its glass had gone to the bench's layer, and Stage 1354 has a stream on its
glass's own layer at every frame.

**Now.** The glass stays on the hand's layer as well until what left it there has landed (`lands_in_hand`), with what stands in it. Both
rules hold: what falls is not put behind the glass it falls into (Stage 1897), nor apart from the glass it left (Stage 1354).

**Two tries that failed `stream.9` as main does**: the rule for solids alone (a tip's are solids), and for a tip alone (it is one).

**Why it was not seen.** `stream.9` is over the gate's time limit: it was among the entries the gate of 1897 left to main, and its
ask did not name it.

**Not changed.** The lab: no digest, no reading. No test is changed.
