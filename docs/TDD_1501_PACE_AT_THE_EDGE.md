# TDD 1501: experiments at the edge of their pace limit, with the stage that last owed each

Stage 1501, Speed. Asked by the inbox (2026-12-25), from Chem's trace of q1523.

## Why

q1523's alarm, `rates` at 100x over its limit, named Stage 1307 (+0.7 %). The cost was Stage 591's: its debt was paid
back to just under 1.25 of the record, its `owed` row was dropped (`lowered_row`: "a row with no figure over its margin
loses its `owed`"), and the next stage to add anything tipped it. Nothing on record said `rates` stood at the edge, or
whose the slowdown was. An alarm blames the last lands (`pace_daily.alarm`: the stages since the last hold, narrowed by
halving), so a row a hair under its limit blames whoever comes next, however little they add.

## What changes

1. **The last owner is kept.** When `lowered_row` drops a row's `owed` (paid back), it writes `paid: {"why": <the
   owed's why>}` in its place, at the row's top. A later `owed` replaces it. `last_owner(rec)` reads the stage from
   `owed.why`, else `paid.why`: the first `Stage N` in it ("since Stage 591; Wall owes the fix" gives 591), else None.
2. **The edge is listed.** `EDGE = 0.03`. `edge(run, rec, rules)` gives `(of_limit, where)` for a run whose dearest
   figure, at either cap, is within 3 % under its limit (`of_limit` in (0.97, 1.0]), else None. The limit is
   `record × (1 + work_over)`, or, where the cap is owed, `owed × (1 + owed_over)`: what `held` fails beyond. `hold`
   prints one line a run:
   `check_pace: edge {"rates": {"of_limit": 0.983, "at": "x100 work_most", "owed_by": 591}, ...}` (sorted keys; read
   by the tools), and a line per row for a person:
   `  pace: rates: at the edge, 0.983 of its limit (x100 work_most); last owed by Stage 591`.
3. **A miss names its owner.** A miss (`!! pace: ID: ...`) on a row with a `last_owner` ends with
   `; last owed by Stage N`. `pace_daily.alarm` keeps the last passing hold's edge (`s["edge"]`, from that line) and,
   for each row it finds dearer that was at the edge, writes "ID stood at E of its limit since Stage N (its debt paid
   there); the stage that tipped it may own only its last part". `stage-N` joins the owner branches, after the lands.
4. **Backfill, once.** `check_pace.py --paid-from-history` walks `git log -p data/pace.json`. For each row without
   `owed` that had one, it writes `paid` with the last `owed.why` it had. It runs once, in this stage; its result is
   committed and the option stays for a row it missed.

No reading of the lab moves. `data/pace.json` gains text only (`paid.why`), no number (`data_sources` is not touched).

## Tests (in `--self-test`, written first and failing, then built)

- `check_pace.self_test_1501`: `last_owner` from `owed.why`, from `paid.why`, and None; `lowered_row` writes `paid` when
  it drops `owed` and keeps no `paid` beside a live `owed`; `edge` at 0.98 of the limit (in), at 0.96 (out), at 1.01
  (out: a miss, not an edge), at an owed cap (the owed ceiling is the limit); the miss line carries "last owed by Stage
  591".
- `pace_daily.self_test`: an alarm on `rates`, the last passing hold having had it at the edge with `owed_by` 591,
  names Stage 591 beside 1307 and lists `stage-591` among the owner branches; one not at the edge is as before.

- `records_scope.self_test`: an entry whose only change is `paid` is no change of a record (the sign-off's records check
  read the 28 rows as re-recorded by a stage that owns none of them).
- `merge_records.self_test`: `paid` goes with its debt in a three-way merge: kept where one side paid it, dropped beside a
  debt that came again.

## Backfill

`--paid-from-history` gave 28 rows their `paid`: 27 "since Stage 591; Wall owes the fix" (`rates` among them), one
`separate` "since Stage 1167; Chem owes the fix".

## Left out

- The land's own hold (`land.py` on this Mac) prints the hold's lines as they are: the miss's "last owed by" reaches it
  through `hold`, with nothing more.
- No threshold tuning: 3 % is the inbox's figure.
- Parts' rows (`bench/verify/parts.json`) gain `paid` as their debts are paid from now on (`lowered_row` is theirs too), with no
  backfill from history.

## Run

`make pace-hold ONLY='rates magnesium_oxide fizz boyle'` on main's 5e6c02225 plus this stage, on this Mac:
`!! pace: rates: at 100x's cap: work_most 0.45 G instructions, 1.26 of the record's 0.36 G ...; last owed by Stage 591`
(q1523's miss, main's own, its owner now named); `magnesium_oxide` known, owed since Stage 591; none of the four at the
edge (`check_pace: edge {}`).

Main merged (28de42f22): the merge driver in use was the repository's copy, `.git/chem-drivers/merge_records.py`, from
before this stage. It took main's rows for `activity_series` and `ammine`, whose records the train had made again, and
dropped their `paid`. `--paid-from-history` gave them back. Once this stage is on main, the driver keeps `paid` with its
debt.
