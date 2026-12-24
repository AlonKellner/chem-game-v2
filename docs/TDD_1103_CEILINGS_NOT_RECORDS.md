# TDD 1103: a branch whose own gate failed on a pace ceiling does not board on 'records'

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 02:05)

1026's own gate failed on verify_golden.metal_unknown alone. Its steps were over their ceilings: "!! most_steps 96, the record's 67 and a 10% margin", and 70 against 17 at 100x's cap. It boarded on 'records' (Stage 757). The train makes the golden record again, but not data/pace.json's ceilings: raising them for a slower pace needs the user's word (question 966). So the train's full gate would fail on it, and the train with it.

| Phase | What | Test |
|---|---|---|
| 1 | train ceilings_hit: a gate that would board on 'records' has its failed shards' logs read for check_pace's ceiling line ("!! ..., the record's N and a M% margin"). That is a few gates a night, about 100 KB each. With one found, the gate stays 'failed', its note saying "over a pace ceiling: needs the user's word". Logs not read (GitHub silent): 'records', as before. LAND_RECORDS_CEILING=0: not read, as before. | train self_test_1103, the own_gate cases of self_test 447 |
