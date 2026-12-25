# TDD 1273: a branch is left out at the tip it boarded with, and what is made on it waits with it

Two faults of the conductor (`tools/train.py`), both of the train fc4a8af3f on 2026-12-24.

**A mended branch dropped for its old tip.** Its merges left out stage-693 (its CHANGELOG), stage-1228 and stage-1232 (conflicts) at 21:51. Each
owner mended it and queued the new tip within minutes. At 22:26 the train was formed, and `prepare` took every branch left out from the queue by
name, and wrote its state over: all three were out, with nothing to mend. Now a branch leaves the queue only at the tip it boarded with
(`dequeued_at`); one queued since at another tip keeps its place and its state, and the log says so.

**A branch carried without the one it is made on.** stage-701 is made on 693, and held it as it was the day before. It is held until 693 lands or
boards; it boarded beside 693, and when 693 was left out, 701 was merged all the same. The train then had an older 693 under 701's name, with
its water and air data: `lab_tests.supply_lab.21` failed on it, and 34 minutes of its records' making were lost. Had it passed, it would have landed so. Now a
branch made on one left out of the same train is not merged (`on_one_left`), and stays queued: it is held at the next forming as any branch
whose base has not landed. One that holds the left tip whole goes on, as before (Stage 1060: it carries it).

Self-test: `tools/train.py --self-test` (`self_test_1273`); and on the evening's real tips: 701 beside 693 waits, 1248, which holds 1228's old tip whole,
goes on.
