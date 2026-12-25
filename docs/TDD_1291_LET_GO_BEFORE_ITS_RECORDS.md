# TDD 1291: a train made on one that ended is let go before its records begin, too

A fault of the conductor (`tools/train.py`), of the night of 2026-12-25.

While a train is gated, the next is made on its tip (Stage 309). Where the train below fails or main moves past it, the one being made is let go
at once: its records are stopped by `L.STOPS`, its branches wait for the next train (Stage 1090). But that signal exists only from the moment the
train's early run is pushed, as its records begin; one asked for before, while the branches are still being merged, found nothing to set.

At 00:24:39 main had moved past the train f61d428c7. The one made on it (stage-1163, stage-1171, stage-712) was still merging; at 00:24:43 its early
run was pushed and its records began. It made all of them, 17 experiments in 1008 s on the Mac, where the first train's own were being made
again and waited for slots, and at 00:41:56 it was dropped.

Now the tip of a train that ended is kept (`LET_GONE`), and a train made on it starts no early run and makes no records (`prepare`). It is looked at
again once the signal exists, for a train below that ends in between. A stop blames no branch: the tip is returned as it was, as before.

Self-test: `tools/train.py --self-test` (`self_test_1291`); it fails with the look taken out.
