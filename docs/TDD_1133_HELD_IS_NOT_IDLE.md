# TDD 1133: a lane held for a set made again is no error

Tooling only: no behaviour of the lab and no record moves.

1. On 2026-12-24 at 06:42 the errors' ledger said `lane_idle:tools`: three tooling stages ready and no train for 16 minutes. The conductor held
   them for the game lane's ten, made again four times (Stage 1122: nothing lands over a set made again until it lands). The ledger now
   asks `train.remade_apart` which of a lane's branches may board: a lane with none is not idle; one with a branch apart from the set still is.
   Test: `errors_self_test`, both.
2. `test_float.cpp`, Stage 485's plastics: its CHECK_MESSAGE called `density_of`, which has a REQUIRE of its own. Run with doctest's `-s`
   (passing checks printed) the REQUIRE is printed from inside the message being printed, and waits for the reporter's lock for ever: a run of
   stage-891 held two of the Mac's slots for 17 minutes so. The density is worked out before the message. The same checks are made.
   Test: the case run with `-s` ends.
