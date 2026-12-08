# TDD 318: no branch stops the land train, and a stopped one is said (Stage 318)

The user asked on 2026-12-08, after the train stopped: "Why didn't you get notified of that? How could we make sure
that these kinds of failures are not missed in the future?", then "Yes, claim 318 and do it before 305".

**Bit:** tooling only. Every digest, record and session stays as it was.

## 1. What happened

- **13:06:** the train landed Stage 303. The conductor took the queue's next three (300, 299, 297) and gave Stage
  299 its version. 299's CHANGELOG entry stood below two newer versions (0.298.1, 0.298.2): it had been put there by
  hand after a merge of main. Versioned, it was not the newest, and the lint refused it. `versioned` raised
  `SystemExit`, and the conductor ended. It wrote no outcome for any of the three.
- **13:06 to 13:45:** three waiters (299's, 300's and 297's) polled. Stage 296 had taught them "landed", an outcome,
  and "lost" (out of the queue with no conductor). A branch still queued with no conductor was none of these, so they
  waited, silent. The one line that said why was in `train.log`, and in `make land-status` for whoever asked.
- **13:45:** the user asked for the status. 299's entry was moved first and the land asked again, which started a
  conductor.

Two faults:
- **The conductor ended on one branch's error, for every branch.**
- **Nothing said so:** not the waiters, not any make.

A third made it possible: **the lint accepted an Unreleased entry anywhere**, and only the train's versioning step
cared.

## 2. The design

- **One branch's error is that branch's.** `train.versioned` returns (version, errors). A CHANGELOG the lint refuses
  once versioned leaves its branch out of the train: outcome "version", its lint's lines, a hint. The train goes on
  with the others.
- **It is met earlier.**
  - `tools/lint_changelog.py`: an Unreleased entry below a versioned one is an error. That is ctest
    `changelog_form` at every gate.
  - The pre-land gives its merge the train's version (`land.versioned_texts`, `versioning_errors`, `version_ok`)
    and lints it. A refusal there is the pre-land's result "version", said by its verdict line and banner.
- **The conductor's other errors.** Any exception in a round is logged with its traceback and the round is tried
  again after `STOP_RETRY_S` (30 s). The same error twice running ends that train: its branches leave the queue with
  outcome "stopped" and the error, so their waiters return 1 and say why, and the conductor ends. Two different errors
  are each tried again.
- **A queue with no conductor is started again.** A waiter whose branch is queued and finds no conductor twice running
  starts one (`start_conductor`, the main checkout's tools), and says so. After `RESTARTS_MOST` (3) it returns 1 with
  the log's last lines.
- **And said at every make, in every worktree.** `stalled_banner`: a queue whose oldest entry is over two minutes old
  (`STALL_GRACE_S`) with no conductor prints `!! the land train is stopped: N queued (...), no conductor running; its
  log's last line: ... -- make land (any queued branch's) starts one`.
- **`FINAL`** names the outcomes that end a wait: landed, conflict, records, failed, version, stopped.

## 3. Tests

- `lint_changelog --self-test` (ctest `changelog_form_self_test`): an Unreleased entry below a released one fails; a
  "## Stage N" entry with no version among them does not.
- `land.py self-test` (ctest `land_refresh`): Stage N's version given; an entry below a released one refused; a
  stage with no entry nothing to give.
- `train.py --self-test` (ctest `train_self_test`):
  - `versioned` on a CHANGELOG with 299's entry below a version: refused, the files as they were;
  - the conductor (a dry run's state) with a round that raises the same error twice: "stopped", out of the queue;
    with two different errors and then a land: tried again, landed;
  - a waiter queued with no conductor: one started, the land read; one that keeps ending: 3 started, then 1 with the
    log's lines; "version" and "stopped" end a wait;
  - the banner: an old queue with no conductor said; a young one, a conducted one, an empty one not.

## Open

- The waiters of a land started before this stage are on the old tools: a waiter that started before the land does
  not restart a conductor. Every make's banner says a stop meanwhile.
