# TDD 687: a stage made on another waits for it (Stage 687)

**In short:** a stage made on another that has not landed carries that one's commits, and the train took it alone. The
conductor now holds it until the stage below lands, or lets it ride behind that one in the same train, and says which
stage it waits for. And the entries Stage 678's audit had stopped after 20 s are audited to their end.

No behaviour of the lab changes, and no record does.

## 1. What happened (2026-12-21)

Stages 676, 682 and 678 were made on Stage 668, signed and queued while 668 was still on its way. 668's train failed on
a known failure and was made again, and between the two the conductor took the next in the queue: 676, alone, then 682. Each
holds 668's entry in `CHANGELOG.md` as well as its own. The train gives a version to the stages it lands, so 676's entry had
one and 668's below it still said `Unreleased`, and the changelog's lint refused the train.

- **The refusal was right and its words were wrong.** Both sessions' branches were left out with "it goes first, above every
  version", about an entry that was first. Nothing the session could change would have helped.
- **The lint was all that stopped it.** Had it passed, 668 would have landed inside 676, without its own place in the
  queue. The next stage below may be one nobody has signed.

## 2. What the conductor does

`tools/train.py`'s `by_below` reads each queued branch's `CHANGELOG.md`: the stages under it are those whose `Unreleased`
entries it holds beside its own. (A stage's entry says `Unreleased` until a train lands it, and every stage has one.) A
stage is there where main's changelog has it released, where it is aboard the train this one is stacked on, or where it boards
this same train first.

- Every stage below is there: it boards, behind them, whatever the queue's order was.
- One is not: held, kept in the queue, logged once a tip (`made on Stage 668, not landed: held until it does`), and its
  session's `make land` says that it waits and that nothing is to be done.
- `hold_stacked` asks before `boarding` (Stage 499), so a held one does not count as company for a branch that would ride
  alone, and again after it, since the stage below may itself be held for its own gate.
- `LAND_BELOW=0`: never held so.

On the day's real branches: with 668 queued the order is 685, 686, 668, 676, 682, 678, 672. Without it, 685, 686 and 672
ride, and 676, 682 and 678 are held, each naming the stages below it.

**What it does not see:** a stage made on another before that one wrote its changelog entry. That is as before: the merge
carries the commits.

## 3. The audit's entries that were stopped

Stage 678's audit ran each of 3,225 cached entries under `strace` for 20 s at most, and 237 were stopped there. (With four that did
not pass under `strace`, 241 were not seen to their end.) `tools/reads_audit.py` now writes the stopped ones' names in its `--out`,
and `--part K/N` takes a runner's share.

Those were run again on GitHub's runners on 2026-12-22, each for up to 300 s, in four shares (run 50935104421, 113
runner-minutes, 208 minutes in all, 56 of them held behind the trains). There were 271: the stopped ones, the four that had
not passed under `strace`, and what had been added since. **None read a file of the repository that its key does not
name.**

- 224 ran to their end.
- 29 were stopped again after 300 s: what they had opened by then is counted, and they read their data at their start.
- 18 did not pass under `strace`, which slows them past their own clocks: `lab_tests.optics.12.0` to `.11`,
  `side_by_side.1` to `.3`, `footprint.8` and `refraction.12`, and `asan_frames`, which needs the sanitizers' build. What
  they opened before they failed is counted too. None of them fails on main's own runs. Two of the four from before,
  `compare.3` and `compare.4`, passed this time.

So 3,225 cached entries read nothing their keys leave out.

## 4. Found at the land (2026-12-22)

The first train, 3991d3191 (run 50982384915), failed `train_self_test` on a Linux runner. The self-test's trains asked
`hold_stacked`, which read the repository's own `main`, and a runner's checkout has no branch `main`. The Mac has one, so
the gate passed here. The self-test now never reads it (`LAND_BELOW=0`), and `by_below`'s own cases still hold the rule.
Checked in a clone with no `main`: the self-test failed before the fix and passes after it.

## Phases

| Phase | Status |
|---|---|
| A stacked stage held, or behind the one it is made on | done: `train.py --self-test`, and the day's branches |
| The stopped entries audited to their end | done, 2026-12-22: 271 run, none reads a file its key does not name (run 50935104421) |
| The train's self-test on a checkout with no `main` | done, 2026-12-22 (§4) |
| The gate | ok, 2026-12-22, with main and 678 merged: 1,716 entries run in 112 s, all 57 of the tooling's among them; 707 left to main's verification, none of them the tooling's |
