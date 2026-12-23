# TDD 942: no gate runs its shards in single file on forty runners

Tooling only: no behaviour of the lab, no limit and no record moves; the same tests run, for the same runner-minutes.

How many shards of a gate run at once beside a train is told once, when its build ends, by what the others hold at that
moment (Stage 408), one at the least. GitHub holds the run to it to its end. Stage 755 gave a remote run three at the least
and Stage 934 main's gate four; a branch's gate still had one.

**Measured, 2026-12-23 05:39 to 08:45.** GitHub runs 40 jobs at once for this account (Pro), and up to 36 were seen. Fewer than
30 ran for 145 of 179 minutes, while 4 to 10 shards waited on average. Of some 32 branch gates of two shards or more, six
were told one of four and two were told two.

| Phase | What | Test |
|---|---|---|
| 1 | `ci.py parallel_of`: a gate off `land/*` at least `GATE_LEAST` (3) at once where `CI_RUNNERS` is 40 or more | `ci.py --self-test` |
| 2 | the words and the one estimate that still said 20 runners say 40 | |

A gate of four shards of 7 minutes told one takes 28 minutes after its build; told three, 14. That is one gate in five sooner,
not cheaper. What it costs: at a busy moment up to two more jobs a gate stand in GitHub's queue, a train's among those behind.
