# TDD 979: a passed train settled over main carries its own records commit

Tooling only: no behaviour of the lab and no record moves.

## Why (Watch, 2026-12-23 14:22)

- The train 6620109d1's records were made on its tip (695 s) as d462fd97b. CI passed it at 14:12.
- Main had moved by 974 and 976 alone, the tooling lane's files, none the train's. So its verdict should have held, landing within a minute as 722afbfce and d3bdce5b2 did.
- But remade_on merged the branches again onto the new main and made demo, alkaline_earths, alum and solubility a second time (592 s).
- They came out byte for byte the same but for one pace figure of the Mac's in data/pace.json. So "its merges differ in data/pace.json: gated again", and the eight stages went round a second hour.

| Phase | What | Test |
|---|---|---|
| 1 | remade_on asks prepare to carry the passed tip's own commits after its last merge (records, shares), file for file, onto the merges made again on the new main, where main's move changed none of those files. They are committed as "carried from", with none made again; else, as before. The tree then differs from the gated one by main's files alone, and the verdict holds. | train self_test_979: carried over a tooling move; not where main changed a record's file; not where the tip has no commit of its own after its merges |
