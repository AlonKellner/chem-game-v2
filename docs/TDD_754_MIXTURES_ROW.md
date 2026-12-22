# TDD 754: mixtures' boiling row given back to its smooth record

No behaviour of the lab moves: one row of `bench/smooth/mixtures.json` given back as it stood before Stage 666.

## Why

Stage 666's records (d03477568, "56 rows gone") dropped mixtures' step 11 "The ethanol boils", `ethanol` (by 21.0, 9
tiles, 3 frames). The jump is still there: 666's own full walks (`run_stage-666_196d137d6`, `run_stage-666_aeea4b69a`)
met step 11 at 15.9 but named it by the `bath`; main's walk at 549d739fb (run 51064198186, Wall's bisect) names it by
the `ethanol` again, at 21.2, and main's daily smooth check fails on it as new. The row stood before 666 (b192a16e7^1),
so giving it back needs no new word from the user (the inbox, 2026-12-22).

## The other 55 rows 666 dropped

Held against 666's final full walk (`run_stage-666_196d137d6`, at its final commit): none of the 55 is met there. Of
them, main's walk at 549d739fb walked triiodide's 11 again: none met. The rest are main's daily walk's to tell; a row
met again by another body's name, as this one, is given back the same way.

| Phase | What | Test |
|---|---|---|
| 1 | mixtures' step 11 `ethanol` row back (21.0, 9 tiles, 3 frames) | `make smooth-check ID=mixtures` (main's walk at 549d739fb: 21.2, within the record's 1.25 x + 2) |
