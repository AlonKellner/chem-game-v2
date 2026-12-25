# TDD 1125: one maintenance of the shared git repository at a time

Tooling only: no behaviour of the lab and no record moves.

On 2026-12-24 Chem found 110 `git maintenance run --auto --detach` at once on this Mac (05:11 UTC; the oldest from about 04:50), each
repacking the one repository all worktrees share. Git starts one after a fetch, a merge or a commit that finds the repository
untidy; why its own lock did not keep the second from starting was not found. 72 to 83 % of the CPU was the system's overhead of
them, pace and verify runs had 2 to 4 % of a core each, and a pace-hold of 8 minutes held five slots for over 50. The Inbox set
`gc.auto=0` and `maintenance.auto=false` in the shared config at 05:13; as the first ended, the rest ended faster (96 at 05:17, 34 at 05:20, none at 05:22). Watch had ended the ten of its own worktrees.

It also lost objects. `git fsck --connectivity-only` at 05:22 found five of commit 5a1e5254e missing (a probe branch of Mishap's, made at
04:47, as the repacks began); that repacks racing each other dropped them is the likely cause, not shown. Main and every other ref,
index and reflog were whole. The five were fetched from GitHub into a repository apart and unpacked into this one, after which only the old
commit-graph (of 12-06 to 12-12) names 11 commits no longer held, which no ref reaches.

| Phase | What | Test (`git_upkeep.py --self-test`, ctest `git_upkeep_self_test`) |
|---|---|---|
| 1 | `tools/git_upkeep.py run`: where git's own bounds are passed (6700 loose objects or 50 packs), and three hours after the last at the least, one `git maintenance run` in the foreground, two slots of `tools/slots.py` | on a repository of its own: not due, not run; one asked for while one runs does not start; what failed is asked again; not again within three hours; its objects all there after |
| 2 | the automatic one is kept off: set again where it is not, and said | set in the test's repository, said once |
| 3 | `land.py refresh`, which each land starts in the background, starts it | by hand: `python3 -I tools/git_upkeep.py run` |

Left out: maintenance while nothing lands (the loose objects come from the lands' own work), and why git's lock did not hold.
