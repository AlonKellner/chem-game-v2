# TDD 816: a stage's records touch only its own experiments

Tooling only: no behaviour of the lab and no record moves.

## Why (the inbox, q398, 2026-12-22; Year1's detail)

Year1's 759 adds one experiment, henry, and changes no kernel. Its records step also changed other experiments:
- alum's and solubility's points were picked again;
- alum's pace parts were recorded again (part 0 from 5444 to 6224 steps, +14%), across Gate's 810.

742 and 752 did the same with smaller moves.

There were two causes:
- `make pace-parts` passed no ids to `check_pace.py --make-parts`, so `ID=X` was ignored and every parted experiment's parts were recorded again.
- A records step re-picks the points of any experiment whose kept points do not hold on this machine. Points are placed by the CPU share (Stage 801), so a busy Mac re-picks the points of experiments the stage never touched.

Separately (Gate and the inbox, 21:30): 815 changed gate.yml and landed on its self-tests (Stage 811). Its first draft passed every self-test, and GitHub refused the file, which would have stopped every gate.

| Phase | What | Test |
|---|---|---|
| 1 | `make pace-parts` passes `ONLY` and `ID` (a,b) to `--make-parts`. | `make -n pace-parts ID=alum,ksp` names alum and ksp |
| 2 | `make records`: after verify-record, `records_scope.py keep` puts back the points of every experiment whose digests did not move. pace-parts then runs for `records_scope.py own` alone (the experiments whose digests the tree moved, or that it adds), and not at all where none moved. | `records_scope --self-test`: alum's points put back, ksp's kept (its digest moved) |
| 3 | `records_scope.py check`, at `make ask` (a sign-off) and `make land`: another experiment's points, pace or times entry changed on the branch is refused, unless REASON names it (`REASON='alum: why'`). | `records_scope --self-test`: 759's case (alum, solubility refused, henry its own); 810's case (alum's parts alone, named) |
| 4 | A direct land's self-tested lane (811) excludes the gate's own files (.github/workflows/, gate_cache.py, impact.py, commit_gate.py, gate_env.sh): they wait for one real gate run. | `train --self-test` (self_test_811) |
