# TDD 859: a conflict with a branch ahead held behind it, not refused

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 00:20)

make land refused a branch that would conflict with a branch queued ahead (Stage 357), and wrote nothing to its state. At least six signed stages were refused tonight: 731, 740, 785, 812, 832 and 849. Each waited out of the queue, by hand or by its own loop, unseen by land-status.

Two of those conflicts were only textual:
- 849 and 741 each added one add_test line at one place in native/CMakeLists.txt;
- 740 and 706 changed the same line of native/tests/capi/smoke.c (a real conflict).

| Phase | What | Test |
|---|---|---|
| 1 | A conflict with branches queued ahead only: queued held behind them (the entry's behind, the state's train_behind), said. Once none of them is queued it boards, merged with main as any branch: where the drivers settle it, it lands; where not, it leaves with conflict, as before. | self_test_859 |
| 2 | A conflict with main: refused as before, and now written to the branch's state (conflict, its files, the hint), so land-status and make errors show it | land self-test |
| 3 | native/CMakeLists.txt merge=added: two add_test lines added at one place are both kept; an edit of one line by both stays a conflict | merge_added on 741's and 849's shape: both kept |
