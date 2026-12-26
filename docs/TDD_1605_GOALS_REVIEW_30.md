# Stage 1605: the goals review, first three (30, 48, 58)

**Why:** the Inbox's goals review (2026-12-26): 17 listed puzzles whose goals carry no amount or purity term, read one by one through PZ1 (`puzzle_solutions.json`); an exploit a goal allows is fixed in the same stage.

**30, Cold from what dissolves** (`data/puzzles/cold_without_ice.json`): the goal was one term, `celsius below 12` on the cup. The water poured away into the salt's beaker and the saltpetre tipped on the bare glass reads whatever it reads, and the cup is the glass, not the water. Fixed: a second term, `water at_least 25 g` (30 g on the bench; dissolving removes none and 25 g leaves room for the little that leaves). `test_puzzle_goals_1605.cpp`: the way (stir, tip the saltpetre, wait 120 s) meets it; the exploit does not; the bench as opened does not. PZ1's steps are unchanged.

**48, A drop at a time:** read, nothing to mend. Flow's Stage 1569 ends it green in ten drops (pH 6.89 at the 9th, 7.08 at the 10th, 7.36 at the 12th, 7.59 at the 14th): the window 6.8 to 7.4 spans drops 9 to 12, so one drop cannot make pH 7.

**58, Halves of a salt:** read, nothing to mend. Each cup's goal holds both its ions at 0.019 mol and the other half's ions at 0.0001 mol or less, with pH 2 to 12; the four bottles hold 0.04 mol each and there is no water source, so every cup made right takes exactly its half: a cup given more leaves another short. No water term is needed.

**Next in the review:** 5, 7, 35, 24, 25, 26, 61, 65, 67, 69, 72, 73, 12, 34, 19 (one stage each or a few together as they go).
