# Stage 1020: routine tooling stages signed by rule as they are asked

The user, 2026-12-23 about 18:30, through the inbox: routine tooling stages are signed automatically. The target is
landings per usage week (`docs/WORKFLOW.md`, "The target"). A tooling stage the inbox would plainly sign waits for the
inbox to read it; while it waits it lands nothing, and the inbox spends usage reading it.

## The rule (`tools/auto_sign.py`, called by `inbox.py ask` for a sign-off)

Signed by rule when ALL hold:

- **(a)** The branch changes, from its merge base with main, only `tools/`, `.github/`, `docs/`, the `Makefile` and
  `CHANGELOG.md`: no game code or data.
- **(b)** No record moved: nothing under `bench/` or `data/`, which (a) already excludes. No approvals listed by its branch.
- **(c)** The self-test of each tool it changes ran here and passed, 150 s at most each; a changed tool (`tools/*.py`, `*.sh`) with no self-test goes to the hand (the inbox, q850: never vacuous). A timeout is a
  failure.
- **(d)** Every CI run it cites reached the goldens and passed, by Stage 1015's reading (`tools/ask_runs.py`), or it cites
  none. A run cited where the runs cannot be read is left for the hand.
- **(e)** It is a sign-off, not a question, and was asked complete: no `INCOMPLETE=`, no `RUNS_SAID=1`.

The WHY reads "signed by rule (routine tooling): " followed by each check as it held. The signed request then goes on as
any signed one does: `make ask-wait` sees it signed, and with Stage 1018 the sign-off queues it.

Left for the inbox's hand, said in the log:
- every 5th that would be signed;
- any that touches the train (`tools/train.py`), the gate's workflow (`.github/workflows/gate.yml`), or the inbox and
  this rule themselves (`tools/inbox.py`, `auto_sign.py`, `ask_runs.py`, `ask_complete.py`).

`AUTO_SIGN=0` turns it off. The rules sign only where they are main's own (`auto_sign.py`, `inbox.py`, `ask_runs.py` blob for blob, as Stage 1018's `alarms.live_tools`): a branch's changed copy signs nothing by rule. Each, signed or left, is a line in `~/Library/Caches/chem-game-v2/inbox/auto_signed.log`
(when, request, branch, signed / hand / every-5th, why).

## Self-tests

`auto_sign.py --self-test` covers:
- signed: tooling alone, with the checks in its why;
- left: game code, data, bench, approvals listed, a self-test failed, a run stopped or a shard failed, runs unreadable, a
  question, INCOMPLETE, RUNS_SAID;
- the hand files; every 5th; AUTO_SIGN=0; the self-test runner and its timeout.

End to end in a scratch repository, a tooling-only branch was signed by rule and one touching `native/` was left.

This stage touches `tools/inbox.py` itself, so the inbox judges it by hand. It stacks on Stage 1018 (Flow's), which
queues a signed stage, and the two land together. Tooling only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `auto_sign.py`, the call in `inbox.py ask` | done |
| 2 | Sign-off (the inbox, by hand), land with 1018 | |
