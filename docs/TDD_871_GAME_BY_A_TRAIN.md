# TDD 871: game branches by a train, not landed alone

Tooling only: no behaviour of the lab and no record moves.

## Why (Gate; the inbox's option A on question 490, 2026-12-23)

Branch gates were half of CI: 50 of 102 runner-hours since 21:00.

Gate's next stage cuts a stage branch's own gate to:
- the tests that between them run every line;
- no Godot part unless the branch reaches the Godot project, its host or the C API.

It saves about 18 of a game branch's 50 minutes. The tests left out are not recorded as passed, so a train must run them. A game branch must therefore never land on its own gate alone, which 771's lever B allowed.

| Phase | What | Test |
|---|---|---|
| 1 | DIRECT_GAME defaults to 0: a game branch (lane_of_entry's game) goes by a train, a train of one if need be. A tooling or documents branch lands alone, as before. LAND_DIRECT_GAME=1 restores lever B. | train self-test |
