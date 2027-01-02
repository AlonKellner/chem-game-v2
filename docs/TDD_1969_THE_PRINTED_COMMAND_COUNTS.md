# Stage 1969: the run that the ask tells of counts

An ask that waits for tests its gate left out prints the command that runs them (`tools/left_tests.py`, Stage 1947). Pack ran it for Stage
1889, all three entries passed (run 53306777469), and the next ask still said that they had not passed by name.

**Cause.** A check by `RE=` or `ENTRIES=` takes its branch gate's build, and with it the gate's sampling (`tools/remote.py`, Stage 789:
`"sparse": 3` in its request). `covers()` refused every request with `sparse` in it, `SPARSE=1` too.

**Now.**
- A sampled run counts for a test whose file thins nothing. `sparse()` (`native/tests/support/sparse.hpp`) is the one reader of
  `LAB_SPARSE`: a file that does not call it runs every sample at any setting. No limit is loosened.
- For a file that calls it, a sampled run counts no more than before; the printed command ends in `SPARSE=1`, and that run counts.

## Tests

`left_tests_self_test`: a check with the gate's sampling counts for three files that thin nothing; once one of them calls `sparse()` it is
owed again and the command says `SPARSE=1`; the sampled run does not pay it, the whole one does. With `covers()` as it was, it fails at the
first of these.
