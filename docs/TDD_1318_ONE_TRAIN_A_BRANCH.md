# TDD 1318: a branch rides one train, over two conductors as well

Tooling only: no behaviour of the lab, no limit and no record moves.

**A branch on two trains at once** (Watch, 2026-12-25, 04:39 UTC). When main's tools change, a new conductor starts and the one before ends with
the trains it has. The game-2 lane of the old one held 69848516e (1248, 1301, 1305, 1302, 1164, 1234). The new one stacked 8ec263548 on its own
game train with 1245, 1300, 1248 and 1301: two of them on both, each train on its own full gate with runners short, and whichever landed second
to be made again without them. A stacked train asked only which branches this process's other lanes hold (`CLAIMED`, in its memory). It now
leaves those written in the other lanes' locks too, as a lane's first train does since Stage 506. The locks are read before the queue
(Stage 855), and a lock nobody holds says nothing.

**Three small ones beside it**

| Was | Now |
|---|---|
| `make verify-record ONLY='a b'` ignored ONLY without a word and made every record | ONLY names the same as ID=a,b, as for `make pace-parts`; ID goes first |
| worktrees_self_test failed once on a runner on `git worktree add`, exit 128, git's words lost | git's words are in the failure; git's own maintenance is off in the test's repository. Not reproduced: the cause is not known |
| `tools/worktrees.py prune` with nobody to answer ended in a traceback | it is a no: nothing removed |

Self-test: `self_test_1318` (`tools/train.py --self-test`); it fails with the lanes' locks not asked.
