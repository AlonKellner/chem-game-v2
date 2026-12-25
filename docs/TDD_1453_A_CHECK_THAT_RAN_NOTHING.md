# TDD 1453: a filtered check that ran no test fails

Tooling only: no behaviour of the lab, no limit and no record moves. The findings ledger's Q-11 (QA, 2026-12-25);
Watch's requirements.

## The hole

`make remote-check TC=... LSF=...` (or TC= with LTC=) built chem_tests alone (`tools/remote.py`, the target is
chem_tests whenever TC is set) and ran it with LSF's lab_tests files as `-sf` (or LTC as a second `-tc`): nothing
matched, doctest exited 0 on 0 test cases, and the run said "every shard passed". A filter that matched nothing
anywhere passed the same way. Stage 284 closed this for `make check` here (`tools/doctest_run.sh`), not on the runners.

Runs of the last seven days fetched to this Mac (`~/Library/Caches/chem-game-v2/wip/remote/`; a run not waited for
is not there) that ran 0 test cases and passed:

| Branch | Run's tree | Its filter (the run's request) | Why it matched nothing | Landed |
|---|---|---|---|---|
| stage-1207 | 087279064 | `LSF=native/tests/game/test_schema.cpp` | a path from the repository's root: doctest knows a file by its build's path | yes (12-24) |
| stage-1207 | 9ca7dd52c | `LSF=native/tests/game/test_model_switch.cpp` | the same | yes |
| stage-1248, s1248ff | 1e289a4eb, 8ac6f3127, a4ae1dc22 | `LTC='*Stage 1248*'` | no test case is named for Stage 1248 (its test, test_puzzles.cpp, says it in a comment) | yes |
| stage-1170 | b32fe46be | `LSF=test_secret.cpp` | no such file (its tests: test_hidden_contents.cpp, test_ui.cpp) | yes |
| stage-693 | 2411df3f8 | `LSF='test_pour_all.cpp test_demo_record.cpp'` | two files apart by a space: one pattern | yes |
| stage-1282 | 6655eabf8 | `TC='*ice*,*salt*' LTC='*frost*' LSF=test_freezing_lab.cpp` | TC with LTC and LSF: chem_tests given lab_tests' filters | no |
| stage-830 | 58533835a | `TC='*Stage 830*,...' LTC='phase family*'` | the same | no |
| stage-890 | f11066cad | `TC='*(Stage 830)*,...' LSF='*test_crucible_lab.cpp,...'` | the same | no |
| stage-1440, 1444, 1449 | 2bbdcda50, 6c8780885, 8a7802df3 | TC with LSF or LTC | the same (QA's own: checked again by RE=) | no |

The landed stages' tests (their files' entries) were run again on main by RE= (Stage 1453's run). Every form above now
fails the run, naming its filter.

No run with `RE=` matched no entry in that week.

## The mend

| What | Where |
|---|---|
| A filtered check (TC, LTC, LSF or RE) whose shards together ran no test case and no entry fails: "nothing matched the filter (its filter)"; judged over the whole run, since one shard of several may rightly hold none | `tools/remote.py` `summary_of`, `doctest_cases` |
| TC= with LTC= or LSF= is refused, here and on the runners' side alike: one binary is built and run; two checks, or RE= | `tools/remote.py` check; `make check` |
| `make check` by area: ctest's `--no-tests=error` (a regex that matches nothing is an error, not "No tests were found" and 0) | `Makefile` |
| Self-test: the 809-skipped run fails naming its filter; two shards, one with none, pass; two with none fail; an unfiltered run as before | ctest `remote_self_test` |
