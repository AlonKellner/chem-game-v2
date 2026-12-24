# TDD 1244: a time the train makes again does not stop its records

A train's early run is read while its records are made, and a failure no record explains stops them: the train cannot pass (Stage
1089). What a record explains is known by the entry's name. `lab_tests.times.*`, which hold `data/times.json`, were not among them,
though the train makes the marked rows of that file again (Stage 1082); nor the entries that hold the sessions, which it plays again
(Stage 277).

On 2026-12-24 at 18:27 the train dd36b7bdf, nine stages, stopped its records by `lab_tests.schema.4`, a fault, and `lab_tests.times.2`,
none: Stage 1167 had changed the demo's cards and its time (770 s of reading), main the same row for another reason, and the merge
kept main's 718.5 until the demo's person run would be made again. Without the schema's fault the train would have stopped all the
same, and laid it on 1167.

Such an entry no longer stops the records. It passes nothing: the train's next tip runs it with everything else, and there it holds the
time as made. A fault of its own among them is found by that run, later than now by the records' time.
`LAND_TIMES_MADE=0`: as before.

Self-test: `self_test_1089` in `tools/train.py`.
