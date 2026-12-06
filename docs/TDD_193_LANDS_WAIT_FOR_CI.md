# TDD 193: A land waits for CI (Stage 193)

The redesign's T-DEV-9 (`docs/roadmap/REDESIGN.md`), the switch of the approved dev-cycle plan (2026-12-04, the
user's decision: "a land waits for the full release suite on CI on the pre-land merge"). Stage 192 ran CI in shadow
beside the local fast tier; its exit criteria: ten lands or a week, no unexplained CI-only failure, a CI pre-land under
45 minutes at the 90th percentile. Stage 224 moved the gates to Linux to meet the last.

**No behaviour of the game changes**: the landing tool alone.

## The shadow's verdicts

`make ci-compare` (the log `~/Library/Caches/chem-game-v2/land/ci_shadow.jsonl`): 37 pre-lands with both verdicts,
7 apart, each explained:

| Merge | Local | CI | Why |
|---|---|---|---|
| 871c7dd7f (Stage 197) | ok | failed | Godot's import crash on CI's runner, the optics CSVs imported as translations (Stage 212's `data/optics/.gdignore`) |
| 0be2e5f7e (204), 1afdb098b (201), babd7d24d (197), 266464e15 (211) | ok | failed | `verify_golden.*` (demo, vacuum, hydrate, carbonate, vapour, ...): golden records gone stale on main (Stage 217 re-recorded them); the local fast tier ran 30 s of the entries, CI all |
| 8d3134d0d (208) | ok | failed | `lab_tests.stream.1/4/5` before Stage 219's fix |
| 040884a9c (Stage 223) | ok | failed | `lab_tests.author.7`: Stage 215's round flask missing from Stage 220's palette (Stage 224 fixed main) |

In each CI saw a real failure the local tier had not run (left to main's verification) or could not see (the
import crash struck one run in three to five): what the switch is for.

## The design

- **`LAND_CI=1`, the default** (`tools/land.py`): a pre-land runs the local fast tier on its merge (as before: a
  minute, it finds a broken merge before CI's half hour), pushes the merge to `land/<branch>` (before the local tier,
  as in shadow) and **waits for CI's full gate there** (`preland.yml`'s run on the commit, `tools/ci.py preland SHA`),
  polling every 30 s, at most `LAND_CI_WAIT_S` (5,400 s). Its state keeps CI's verdict (`ci`, `ci_url`, `ci_on`).
- **A sign-off costs no second run.** The sign-off commit makes the branch's tip new, so its merge is a new commit;
  CI's run on an earlier merge of the branch whose tree differs only by the stage's CHANGELOG entry and TDD doc
  (`SIGN_OFF_ONLY`, Stage 121's rule) stands for it (`ci_twin`): nothing is pushed, its verdict taken (or waited for).
  The branch's pushed merges are kept in its state (`ci_shas`, the last ten).
- **`make land`** lands only a merge CI passed (or its twin). It waits for CI **before** the landing lock: another
  stage lands meanwhile, and then this one's pre-land is made again on main's new tip and CI asked again (at most
  `LAND_PRE_ROUNDS` + 1 times). After the lock, main is checked again.
- **A refresh** (after every land, the other branches' pre-lands on the new main) pushes while CI's queue is short
  and does not wait: no one waits on it; the land waits on its run.
- **The machine's slots** (Stage 210): `make pre-land` and `make land` no longer run under `tools/slots.py`;
  `land.py` takes the slots around its local tier alone (`gates.sh`), so a half hour's wait for CI holds none.
- **GitHub unanswered** once is waited through (this stage's second pre-land took one failed question for an outage
  and stopped); offline only after `LAND_CI_MISSES` (10) questions running. The merges pushed to CI are carried from
  pre-land to pre-land (the first state a pre-land wrote dropped them: a sign-off found no twin).
- **A busy machine**: when the local tier cannot have its slots within `LOCAL_MOST_S` (Stage 210's refusal, exit 75:
  2026-12-06, another session's full check after an Xcode update held them), it is left to CI's full gate, which
  runs every entry it would; the pre-land waits for CI alone (`local: left to CI` in its state).
- **A failed run** stops the pre-land (`result: ci-failed`), with the commands: its log (`gh run view RUN
  --log-failed`), and for a runner's failure, not the code's, `gh run rerun RUN --failed` then `make pre-land` again
  (the local tier is not run again: its verdict is kept, CI asked again).
- **`LAND_CI=shadow`** is Stage 192's; **`LAND_CI=0`** the local fast tier alone, nothing pushed: for GitHub down,
  the user's call.
- `make gate` before each commit stays (a minute here; the plan made it optional, but CI's commit gate is twenty).

## Measured

CI's pre-land (`preland.yml`, from the push to its verdict), successful runs:

| | runs | median | 90th percentile |
|---|---|---|---|
| Before Stage 224 (macOS, 6 jobs a gate) | 19 | 88 min | 181 min |
| After Stage 224 landed (Linux; the Mac's share one macOS job) | 6 | 14 min | 62 min |

The four after: 14, 28, 62 and 15 minutes (the last this stage's own pre-land through `LAND_CI=1`: the local tier
taken from the branch's gate, then 14.9 minutes waiting for CI, the machine's slots all free meanwhile), then 12.1 and 10.8 (this stage's
pre-land again after its fixes: main moved while CI ran, the pre-land merged it and waited again). The 62's macOS job waited behind Stage 194's two macOS surveys
(`converge_survey.py --remote macos`, the same five runners), the others had the runners to themselves.

## Tests

- `land_self_test`: `alike` (nothing, or the CHANGELOG and a TDD doc: alike; anything else, GAME_SPEC.md included:
  not), `ci_hint` (a failed run's commands, the offline case's `LAND_CI=0`).
- `land_self_test`, the wait (`ci_verdict` with GitHub's answers stubbed): unanswered three times, then running, then
  ok: ok; unanswered every time: offline after `LAND_CI_MISSES` (10, five minutes) running.
- `ci_self_test` as before.
- The land of this stage itself: its pre-land waited for CI's full gate, and its sign-off's land took that run.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | `land.py`: the wait, the twin, the lock after the wait, the slots | done |
| 2 | Docs: `CLAUDE.md`, `docs/WORKFLOW.md` ("Landing", "CI") | done |
| 3 | This stage's own pre-land and land through CI | at the sign-off |

## Open

- **The 90th percentile under 45 minutes** holds for five of six runs; the macOS job's queue is its risk (the other
  sessions' `--remote macos` runs and record re-records take the same five runners). If it does not hold: the Mac's
  share run here by the pre-land (109 entries, a few minutes) and CI's macOS job only after the land.
- **A ruleset on main** (no force push, no deletion; the plan's): declined by the user at the sign-off (2026-12-06:
  "I don't want the repository settings change").
- **Branches before this stage** land as in shadow until they merge main (their own `tools/land.py`).
