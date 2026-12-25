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

| Branch | Run's tree | When | Landed |
|---|---|---|---|
| stage-1207 | 087279064, 9ca7dd52c | 12-24 16:11, 16:13 | no |
| stage-1282 | 6655eabf8 | 12-25 08:31 | no |
| stage-830 | 58533835a | 12-23 00:08 | no |
| stage-890 | f11066cad | 12-25 14:10 | no |
| stage-1440, stage-1444, stage-1449 | 2bbdcda50, 6c8780885, 8a7802df3 | 12-25 20:00 | no (QA's own: checked again by RE=) |
| s1248ff, stage-1248 | 8ac6f3127, a4ae1dc22, 1e289a4eb | 12-24 18:47 to 19:11 | yes |
| stage-1170 | b32fe46be | 12-24 11:33 | yes |
| stage-693 | 2411df3f8 | 12-24 12:13 | yes |

No run with `RE=` matched no entry in that week.

## The mend

| What | Where |
|---|---|
| A filtered check (TC, LTC, LSF or RE) whose shards together ran no test case and no entry fails: "nothing matched the filter (its filter)"; judged over the whole run, since one shard of several may rightly hold none | `tools/remote.py` `summary_of`, `doctest_cases` |
| TC= with LTC= or LSF= is refused, here and on the runners' side alike: one binary is built and run; two checks, or RE= | `tools/remote.py` check; `make check` |
| `make check` by area: ctest's `--no-tests=error` (a regex that matches nothing is an error, not "No tests were found" and 0) | `Makefile` |
| Self-test: the 809-skipped run fails naming its filter; two shards, one with none, pass; two with none fail; an unfiltered run as before | ctest `remote_self_test` |
