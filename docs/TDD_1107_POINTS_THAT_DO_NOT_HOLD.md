# TDD 1107: points the recorder chose again are kept where the old ones do not hold

Tooling only: no behaviour of the lab, no limit and no record moves.

A long experiment is played in parts, each from a point saved on its record's run. A busy Mac chooses other points by its CPU's
share, so `make records` puts a points file back where the experiment's digests did not move (Stage 816). But the record's run
also chooses points again where the kept ones are not stood at on this build, and those were put back too.

Met on Stage 946 (Mishap, 2026-12-24): solubility's digests stood, its points did not ("point 1 not stood at"). Put back, a part
never reached its end point, played on to the run's end, and `make pace-parts` refused it as 3.34 times its record. It could not
be mended by running it again.

| Phase | What | Test |
|---|---|---|
| 1 | `tools/records_scope.py keep` reads the record's own word (`native/build-core/verify_record.txt`, "the record's kept do not hold") and leaves those points as chosen | its self-test (ctest): another experiment's word puts alum's back, alum's own keeps them |

Points re-picked while the old ones hold are put back as before. Read, not run: the whole chain of `make records` on 946, which is
Mishap's to run.
