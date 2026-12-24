# TDD 885: a claim signed by the folder names no session

Tooling only: no behaviour of the lab and no record moves.

`make claim` in the main checkout signs with its folder, chem-game-v2. The error ledger reads a claim's first word as a
session's name (mishap-3 is Mishap), so since a session called Chem is open, every stage claimed there was Chem's: on
2026-12-23 at 02:51 Stages 786 and 800, both Pack's. The self-test had this claim, with no Chem among its sessions.

| Phase | What | Test |
|---|---|---|
| 1 | The folder's name is no session's: "?", so that its owner is looked for, not guessed | errors_self_test, with Chem open: chem-game-v2 "?", chem-2 Chem |
