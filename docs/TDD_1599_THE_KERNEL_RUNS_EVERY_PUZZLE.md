# Stage 1599: a kernel stage's ask names its run of every puzzle and experiment

Watch, 2026-12-26, at the inbox's word. Tooling: no game code, no record.

**Why.** Stage 1393 gave each species its own slope in the solver, and puzzle 40's solution then failed P1 on main
(`lab_tests.puzzles_1301.2`; mended by Stage 1577). A branch's gate leaves out the entries over 10 s. The user's rule since
(2026-12-26): a stage that changes `native/core` runs every puzzle's and every experiment's test on the runners before its ask.

**The run.** `make kernel-check`: a remote check of the entries `^lab_tests\.[a-z_]*(puzzle|experiment)` (312 on 813c9e7f5), the long
ones too, at every sample, with no result kept from before. It asks for a clean tree, as the run counts for a commit.

**The ask.** `make ask` looks for it (`tools/kernel_run.py`), among the remote runs asked on this Mac, and writes into the request what
it finds: the run and that it passed, what it failed, that it still runs, or that there is none. The inbox's `decide` looks again and
warns where none passed at the commit asked. Neither refuses: the inbox judges, a failure of main's own among the rest.

Beside it, the review gate's refusal of a request that names no author (asked with a branch's tools from before Stage 1591) says
what to do: merge main and ask again.

A run counts where it asked for just these entries, of a tree as committed, on the commit asked or on one that differs from it by a
clean merge of main and generated files alone (`tools/follow.py`).

| Test (`kernel_run.py --self-test`, a scratch repository) | Holds |
| --- | --- |
| the kernel left alone | nothing said |
| no run; fewer entries; at fewer samples; an uncommitted change in it | none counts |
| passed, failed (its entries named), still running, GitHub not answering | each said; only the first is ok |
| the kernel changed since the run; main merged cleanly since | not counted, and the older named; counted |
| `inbox.py --self-test` | the words are shown in the request; `decide` signs, warns, and keeps what is found then |
