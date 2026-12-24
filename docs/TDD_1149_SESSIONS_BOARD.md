# TDD 1149: an own gate red on the sessions' digests alone boards on 'records'; the train makes the sessions on its tip

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 09:00)

Several own gates today failed on the same three entries for one cause: chemsim_run, chem_tool_tables_in_play and pressure_session, all reading "the session differs from bench/sessions/pressure.jsonl at command 2". That happened after 944 (06:54) moved the session on main. The branches had not touched the session, or had made it before their last merge of main. Each author then ran make sessions on the Mac (a minute or two), pushed, and waited for a new gate of 30 to 60 min and the queue again: about four gates and three hours of waiting.

| Phase | What | Test |
|---|---|---|
| 1 | An own gate whose failures are only the sessions' digest checks (`SESSION_ENTRY`: RECORD_ENTRIES' sessions rows), alone or with golden records, has the verdict 'records' and boards. Its merge in the train is marked as a both-sides sessions change is (Stage 277): played on the train's build (the Mac's, as the sessions' records are) and re-recorded where every measured result is main's or the branch's, or within its instrument's resolution of one. A result beyond resolution still leaves it out on 'records', listed as now. No limit moves. The train's full gate checks the sessions again. LAND_SESSIONS_BOARD=0: out of the queue, as before. | train self_test_1149 (@beside) |
