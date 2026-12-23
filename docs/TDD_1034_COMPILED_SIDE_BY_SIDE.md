# TDD 1034: a game train's long build compiled on four runners

Tooling only: no behaviour of the lab, no limit and no record moves; the same compiler, flags and tests.

On 2026-12-23 builds were 239 of the 902 minutes of 39 game train runs, ten of them over 8 minutes and 145 together. Stage 996
takes the objects of the builds nearest to a train, which cures a train that changed little. A train that changes a header
of the kernel must compile what includes it whatever it takes: abf72df92 (18:15) changed `species.hpp`, which 536 of the 630
sources include, and compiled 528 in 23 minutes.

**Tried** (run 51411752961, scratch): that train built again from the objects it had, once alone and once dealt to four runners, 528
compiled each time.

| | Alone | Dealt to four |
|---|---|---|
| From the first compile to the last program linked | 18.0 min | 7.0 min |
| Runner-minutes, each job's setup among them | 19.2 | 29.7 |

| Phase | What | Test |
|---|---|---|
| 1 | `split_build.py due`: the sources to compile, those that none of the builds whose objects are taken (`ci.objects_picked`) held as they are, their includes followed. For abf72df92 it says 539; for a train that changed nothing of the game, 0 | `split_build_self_test` |
| 2 | They are dealt by the seconds each took before (`tools/ci/compile_s.json`, the medians of this Mac's builds; one not in it counts as the median) | the same |
| 3 | `gate.yml`'s `compile` jobs, on game trains alone (`land/train*`, not the tooling lanes'): three parts beside the build, each left as an artifact. Under 150 sources they stop before any setup | the trial below |
| 4 | `split_build.py build`: the first part, then the others' as they end. A part is waited for no longer than the first took, and not at all where its job has no runner; `make core` then compiles whatever is missing | `split_build_self_test` |

An object is keyed by all it is compiled of, so a wrong or missing part costs time and cannot make a build wrong. No job needs
the `compile` jobs and none of them can fail the run. The repository variable `CI_SPLIT=0` switches them off.
`compile_s.json` going stale makes the parts uneven, nothing more.
