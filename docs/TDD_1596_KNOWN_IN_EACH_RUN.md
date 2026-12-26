# Stage 1596: a test main fails in two kinds of run is known, and mended, in each

Watch, 2026-12-26. Tooling: no game code, no record.

## The faults

**Two signed branches put out for main's own failure.** `lab_tests.lay.10` failed on main in the ordinary run (`core`, 60eff822f)
and under the sanitizer (`asan`, 54797ec82). `ci.known_failures` kept one row an entry, the older one's kind of run. Stage 1568
mended both; main's ordinary run passed it first. Stage 1360's rule (a gate's failure is main's where main failed it when that gate
began) then had to find the ordinary failure among the mended, but the entry was still known, under the sanitizer, so it was not
listed as mended. At 16:21 stages 1582 and 1548 were put out of the queue and had to be queued again by hand.

**Main's pace check held every slot a play leaves.** At 17:33 it took all four for 20 minutes, the last of them on one process,
and the next train's build waited behind it.

## The rules

- A known failure's row has `trees`, every kind of run main's newest runs fail it in. Its age is still the oldest one's.
- A mended row has `ends`: for each kind of run, when it was mended and until when a gate may have had main's failure in it.
- `own_gate` excuses a failure where main fails it now, or failed it when the gate began, in that same kind of run. An entry whose
  time is up is excused in none. `make errors` judges by the same rows.
- `main_holds` runs the pace check on two slots while a person plays. It counts instructions, which a game beside it does not change.

Nothing is excused that main's own runs did not fail in the same kind of run.

## Tests

| Test | Holds |
| --- | --- |
| `ci.py --self-test` | an entry failed in both runs is known in both |
| `alarms.py --self-test` | mended in one kind while the other fails; each until its own time; failed again in one |
| `train.py --self-test` (`self_test_447`) | the case of 16:21 is main's; not without main's failure then; not once its time is up. It fails with the old rule |
| `errors.py --self-test` | the same for the ledger's rows, and for a gate begun after the mend |
| `main_holds.py --self-test` | two slots while a person plays, else as before |
