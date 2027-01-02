# Stage 1988: eight branch gates at once, the next in turn

Two trains of 2027-01-02 took 43 and 52 minutes, 35 and 40 of them waiting for a runner (train.log, 16:27Z and 16:48Z). The Judge asked for a standing rule: a train's
jobs get the machines before branches' gates. GitHub knows no priority: a job starts about when it was asked.

**What was there.** A session's ask waits on its Mac while a train's job waits for a runner (Stages 1331, 1379; 45 minutes at most, Stage 1927). Between two trains
nothing waits, so every ask held until then goes at once, and the next train stands behind them all. At 16:55Z fifteen branch gates were at the runners, all but
two of them asked before the train `6c99fd766` of 16:53Z.

| What | Was | Is |
|---|---|---|
| a session's ask of its gate | waits while a train waits | and while 8 branches' gates have not ended (`GATES_MOST`; `CI_GATES_MOST`, 0: as before) |
| those that wait | each goes when it next looks | in the order they came, by a file each in `~/Library/Caches/chem-game-v2/gate_turns` (`Turn`); one whose process has ended has no place |
| one just asked | not seen until GitHub lists its run | counts for a minute by its file |
| the longest wait | 45 minutes | the same: then it is asked all the same |

The conductor's own asks and a mend of main's red (`REMOTE_PRIORITY=1`) wait for nothing, as before. Remote runs have a bound of their own (Stage 682).

Eight is a first number: a gate has about four jobs at once and a train up to sixteen, of 40 runners. Measured by `train_costs.jsonl` (the minutes a train waits) a day
after it lands.

## Tests

`commit_gate.py --self-test` (ctest `commit_gate_self_test`): with seven running the first goes and the second and third wait; a dead one's place is not kept; one just
asked holds the next for a minute and no longer; with eight running none goes; with the bound off all do.
