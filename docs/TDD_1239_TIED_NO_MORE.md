# TDD 1239: a branch queued again without WITH= is tied to nothing

`make land WITH=stage-M` queues a branch to board only beside stage-M (Stage 1038). Where stage-M is not queued the conductor holds
the branch and says what to do: "make land on it, or on stage-N again without WITH=". The second did nothing: an entry queued again
keeps what the new one does not name, and a land without WITH= named nothing.

On 2026-12-24 Chem landed 1177 again at 17:33 without 890, which had to be merged by hand and asked again. At 18:05 1177 was still
held for it, by a line that asked for what Chem had done already.

A land says its tie now, none being one: `with` and `carries` (Stage 1142) are taken away where it names none. A sign-off that queues
a branch (Stage 1018) says nothing of them and leaves them. The place in the queue and the priority are kept as they were.

Self-test: `self_test_1239` in `tools/train.py`.
