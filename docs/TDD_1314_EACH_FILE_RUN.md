# TDD 1314: each file that LSF names is run

Tooling only: no behaviour of the lab and no record moves.

`make check LSF=` and `make remote-check LSF=` put one star before what they were given, and doctest matches a source file by its whole
path. So `LSF=test_ui.cpp,test_a11y.cpp` ran the first file's cases, passed over the second's, and ended green: 55 cases where the two
files hold 67. The check that a filter matched something (`doctest_run.sh`, Stage 284) cannot see it, as the first file does match.

In the day before this stage 6 remote runs named several files, and 5 of them had no star on the second: 51653436567 and 51643980163
(Stage 1240), 51549244595 (Stage 1026), 51536379977 and 51522543448 (Stage 1033). No run on the Mac did.

| Phase | What | Test |
|---|---|---|
| 1 | `remote.py lsf_pattern` and the Makefile: a star before every name, whether the caller gave one or not | `remote_self_test`; `make -n check LSF=a.cpp,b.cpp` |
| 2 | `lsf_said`: the files matched are printed before the run, and a name that no test file has is told with `!!`; it stops nothing | the same |
