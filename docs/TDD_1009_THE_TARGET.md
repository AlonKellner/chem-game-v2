# Stage 1009: the target written down, and `make efficiency`

The inbox, 2026-12-23, at the user's word: the target every session maximises is landings per usage week. It lived in
the inbox's cache (`METRIC.md`, `efficiency.py`), where no session's compaction keeps it. Now:

- `docs/WORKFLOW.md` opens with "The target: landings per usage week", the inbox's text.
- `tools/efficiency.py`, the inbox's monitor brought into the repository:
  - `make efficiency` (no flags): the number now, for any session. It writes nothing and asks no usage; it takes the
    usage as the inbox last measured it, if that was within 3 h.
  - `--record [--usage]`: the inbox's hourly run, which writes `efficiency.json` and `efficiency.log` in
    `~/Library/Caches/chem-game-v2/inbox/` as before.
  - The week's reset moves on by itself: the next Saturday 01:00 UTC after now, the window from the last reset (or the
    user's own reset of 2026-12-23 09:50, while that is later). It was a constant to edit each week. Self-test:
    `--self-test`.
  - The thresholds are the inbox's, unchanged.

Tooling only: no behaviour of the lab and no record moves.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | The section, the tool, `make efficiency` | done |
| 2 | Sign-off (the inbox), land PRIORITY=1; the inbox's hourly run moves to `tools/efficiency.py --record --usage` | |
