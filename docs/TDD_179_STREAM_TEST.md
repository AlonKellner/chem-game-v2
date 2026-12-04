# TDD 179: A test that read a freed view (Stage 179, a fix of main after Stage 172)

## What failed

Main's verification after Stage 172 landed (1adeb26e3; `!! main's verification failed ... (gate asan)`): under the
address sanitizer, `stream: an open burette's stream falls from its tip ...` (`native/tests/game/test_stream.cpp`,
Stage 172) stopped with a heap use after free. The test's helper `item(view, id)` gave back a reference to an item
of the view it was handed; the test handed it `ui->lab().view()`, a temporary, and kept the reference:

    const lab::ItemView &burette = item(ui->lab().view(), "burette");
    CHECK(burette.drains_ml_s > 0.2);   // read after the view was freed

The game is not at fault: nothing of it changes. An ordinary build read the freed memory before anything wrote
over it, so the commit gate, the pre-land and the stage's own uncached run of every lab test passed.

## Phases

| Phase | Work | State |
|-------|------|-------|
| 179.1 | The helper gives a copy of the item | done |
| 179.2 | The stream's, the surface's, the pour's, the clock's, the play's and the walks' tests, and the screen's hand-pour cases, under ASan and UBSan: 53 cases, all passing | done |
| 179.3 | The commit gate; landed under the user's standing rule for a failed verification of main | done |

## Kept for later stages

A stage that adds tests runs them once in the sanitizers' build (`make asan-build`, then the new cases by name)
before its close: the commit gate and the pre-land do not, and main's verification finds it only after the land.
