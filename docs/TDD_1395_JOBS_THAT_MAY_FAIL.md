# TDD 1395: a job that may fail is no failure

Tooling only (the conductor). No behaviour of the lab, no test limit and no record moves.

On 2026-12-25 at 14:06 GitHub refused the runners' questions (the allowance of the installation was used up). In train 5757f3040's early
run (51796398646, eight stages) the three `compile` jobs failed on it. gate.yml lets them fail (`continue-on-error`, Stage
1034: the build compiles what they did not) and the run went on. The conductor counted them: at 14:07:41 it stopped the
train's records and marked the train as one that cannot pass (Stage 1089). When main then moved (14:14), such a train is
settled as failed (Stage 1150): a culprit looked for among eight stages that had failed nothing.

- `tools/ci.py`, `MAY_FAIL`: gate.yml's jobs that may fail, held to gate.yml by the self-test. `run_failures` counts none
  of them, so a run that failed only main's known entries is still forgiven when such a job failed beside them.
- `tools/train.py`, `failed_jobs`: nor does the early look.
- `early_fatal`: main's known failure forgives an entry only in its own tree, as the gate's end does since Stage 1106. By
  name alone, a train whose release run fails what main fails under the sanitizers alone made its records to their end
  before it was found out: minutes lost, never a wrong land.
- `early_fatal_watch`: its list of the train's branches was written over by the failed entries' names at the first failed
  job, so a branch taken out after that was not noticed there (Stage 1090). The two have their own names now.

What refused the runners is Stage 1394's.

Tests: `ci_self_test` and `train_self_test` (Stage 1395's lines); each fails without its mend.
