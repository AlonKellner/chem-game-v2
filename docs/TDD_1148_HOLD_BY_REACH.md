# TDD 1148: a remade train's hold over another lane's land judges reach, as its void does, not shared files alone

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-24 08:35)

A game train is made again where main moves by game files whose reach on its entries is not known (a header, CMake, data, a new test) or is reached (carried_over, game_reached). But Stage 892's hold of the other lane's land looked only for a file both change. From 07:05 to 08:30 the game lane's train was made again six times, each within minutes of its making, as single branches landed beside it (1102, 1045, 1115, 1120, 1144). None shared a file with it, and each was "what both reach not known": 7 of the day's 11 remakes. A finer reach (headers from depfiles) would rarely help, since almost every game change reaches lab_tests (Stage 872: 0 of 10 apart). What helps is a hold that agrees with the void.

| Phase | What | Test |
|---|---|---|
| 1 | protected_against holds another lane's passed train where it is not `apart` (Stage 765) from the remade train, as well as where a file is shared. LAND_HOLD_REACH=0: files alone. | train self_test_1148 (@beside) |
