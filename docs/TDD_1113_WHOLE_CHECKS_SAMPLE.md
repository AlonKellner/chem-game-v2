# TDD 1113: a remote check of nearly every test samples as the gates do

Tooling only: no behaviour of the lab, no gate, no train, no limit and no record moves.

In the day to 2026-12-24 02:00 UTC seven remote checks of nearly every test took 30.8 runner-hours: four failed, three were cancelled,
none passed. Each ran its entries at every sample (`LAB_SPARSE=1`), where every gate takes a third.

**Measured, one commit both ways** (stage-830's 01801b03cc, `RE='^(chem_tests|lab_tests)'`, 3,221 entries each):

| | every sample (run 51348430133) | a third (run 51510594638) |
|---|---|---|
| runner-minutes | 299 | 155 |
| slowest shard | 90 min | 28 min |
| start to end | 102 min | 58 min |
| failed entries | 27 | 24 of the same 27 |

The three it does not find are `lab_tests.next_body.8.0` to `.2`, which fail between the thirds alone, on main too: the daily run of
every sample (`samples.yml`, Stage 995) holds them.

| Phase | What | Test |
|---|---|---|
| 1 | `remote.py whole_sparse`: a check of over 1000 entries takes a third and says so; `SPARSE=n`, `THOROUGH=1`, the sanitizers and narrower checks as before | `self_test_1113` |
| 2 | The build knows how many entries there are, so it chooses; the choice goes to the shards in the plan | `self_test_1113`; a trial with the threshold at three (run 51510601792): `GATE_SPARSE=3` at the build and in the shard |

(The inbox's question 994.)
