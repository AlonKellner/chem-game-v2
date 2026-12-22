# TDD 829: A validation case's misread noted (Stage 829)

Docs only: no behaviour of the lab, no record moves, no case's run or score changed.

## What was found

Chem (2026-12-22), on the engine evaluation's validation case `silver-chloride-in-ammonia-25c` (scored −11.59 at
Stage 707): its harness reads "before" from the flask's first reading. The lab's first step lets the silver chloride
come to its balance with the ammonia, so the first reading comes after the dissolving: of the 8.6 g weighed in, 6.61 g
is left at it and 1.97 g of silver diammine is in solution. Before less after is then about 0 (−0.0037 mol/L: a little
silver chloride coming back as ammonia leaves the open flask). Taken from the 8.6 g weighed, the engine dissolves 0.136
mol/L against the measured 0.147 ± 0.013: near the line, not "none dissolves".

## What is done

`docs/EVALUATION.md` §4 (Stage 707, the inbox's request 192) lets a case written wrong be mended only before any
reading; this one has been read. The inbox's question 421 went to the user, its provisional answer B: the score stands,
`docs/evaluation/VALIDATION.md`'s row says the harness misreads and what the engine gives, the row leaves Pack's list,
and cases still to be written take a weighed amount from the bench. If the user allows harness errors in the validation
set to be mended after a reading (option A, both scores logged; the test set unchanged), the case is mended and the set
scored again in a later stage.

## Phases

| Phase | What | State |
|---|---|---|
| 1 | VALIDATION.md's row and its note for cases still to be written; CHANGELOG | done |
| 2 | Sign-off | the inbox, on the user's behalf, 2026-12-22 (inbox request 422) |
