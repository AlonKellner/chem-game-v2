# Stage 443: the cold finger's coat sampled sparsely under the sanitizers

Main's verification failed at 765352308 (run 49027050861, the ASan shard 2): `lab_tests.things.4` timed out at 300 s.
The case is Stage 425's "the cold finger experiment at a person's pace", in `test_cold_deposits_lab.cpp`. It plays
the experiment for 90 s of the lab's time, then compares up to 150 of the coat's pixels with the truth
(`optics_area_truth` at 8 rays across).

## 1. Where the time goes

Release build, this machine: the case 58.6 s, of which the truth's comparison 54.8 s. The play is about 4 s. Under
ASan the comparison is several times slower and takes the case past its 300 s.

## 2. The change

The other cases that hold many pixels to the truth sample them sparsely under the sanitizers (`sparse()`,
`tests/support/sparse.hpp`; the sanitizer build sets `LAB_SPARSE=3`). This one does the same:
- every third of its pixels each way (a stride of 12 in place of 4);
- at most a ninth as many (16 in place of 150);
- half the rays across (4 in place of 8), as the grating's case does.

The release ctest is unchanged: `sparse()` is 1 there, and the case compares 150 pixels at 8 rays.

## 3. Measured

| Build | Pixels | Case |
|---|---|---|
| release, `LAB_SPARSE=1` | 150, none over the eye's least | 50.5 s |
| release, `LAB_SPARSE=3` | 16, none over the eye's least | 4.5 s |
| ASan on the runners (run 49043155238) | 16 | 24 s for the filter, passed |

## 4. Phases

| Phase | What | State |
|---|---|---|
| P1 | The case sampled by `sparse()` | done |
| P2 | Under ASan on the runners | done |
