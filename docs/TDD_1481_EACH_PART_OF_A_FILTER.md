# TDD 1481: each part of a filter that names nothing is said; a gate never asked is NOT ASKED

QA, the findings ledger's Q-13 (Watch's assignment, 2026-12-25). Tooling: `tools/remote.py`. No game change, no record.

## What was wrong

Stage 1453 failed a filtered remote check that ran nothing at all. A filter of several parts still passed when one part
reached tests and another reached none:

| Run | Filter | What ran |
|---|---|---|
| stage-1452, 51857698923 | `RE='^lab_tests\.layers_boil\|^verify_golden\.(alum\.0$\|(ethanol_rises\|gravimetric\|...)\.)'` | 5 entries, all layers_boil; no play (unparted ids are `verify_golden.ID`, with no `.N`): "every shard passed" |
| Mishap, today | `LTC='table_set*'`, `LTC='demo_record*'` | nothing: the cases are named "table set: ...", the files' entries `lab_tests.table_set.N` |

And `remote.py gate` (and a remote check with no filter, which waits on the branch's gate) exited 2 both for a gate that
failed and for one never asked (edits not committed, a tip not pushed, the ask refused).

Worse, make itself changed the filter: `make remote-check RE='^a$|^b$'` sent `--regex '^a^b'` (make reads `$|` and `$)`
as its own variables, empty). QA's 1469 run (`RE='...|^chem_tool_run_balance$|^changelog_form$'`) ran 2 entries of 4
for it, and 1452's play run (51858997190) was refused on the runner as unbalanced (ledger Q-14).

## What is held now

| What | Where |
|---|---|
| Before a runner is asked: each TC or LTC pattern that matches no test case of its binary (in the files LSF names, if any), and each LSF name no test file has, refuses the check, naming each. Where a pattern names a test file's entries (`table_set*`), it says what to type: `RE='^lab_tests\.table_set\.'`, or `LTC='table set*'` by its cases' names | `filter_unknown`, `entry_hint` |
| On the runner: each part of RE= that matches none of the entries that will run fails the run, named. A part is a top-level alternative, with a group's alternatives spelled out where each names something (`(gravimetric\|sulfate)` two parts; `(\.\|$)` one choice); a quantified group is kept whole; past 400 parts, the top level alone | `regex_parts`, `regex_unmatched`, `runner_build` |
| On the runner: each TC, LTC and LSF name by doctest's own `--count`, the rest of the filter beside it | `filter_parts_unmatched`, `runner_shard` |
| The summary fails on any part that matched nothing, though others ran: "parts of the filter matched nothing: ..." | `summary_of` |
| `make remote-check` passes RE, TC, LTC and LSF by their raw values, single-quoted (`text`, Stage 1383): `^a$\|^b$` arrives as written | `Makefile` |
| The same for every target that takes a person's words: `impact-map` IMPACT_RE, `land-out` WHY, `gpu-study` RUN (SUMMARY, LOOK, QUESTION, EVIDENCE, TOPIC already went by `text`) | `Makefile` |
| ctest `make_passes_words` (`tools/check_make_words.py`): each of those targets printed by `make -n` with words holding `$\|`, `$)`, `$5`, an apostrophe and quotes, each argument as written; main's Makefile fails it on six words | the test, through make itself |
| A gate never asked, a check refused here, TC with LTC or LSF: exit 4 (`NOT_ASKED`), the last line beginning `NOT ASKED:`; a failed gate stays 1 | `not_asked`, `branch_gate`, `gate_away`, `main` |

No caller reads exit 2 as such (approvals.py, gate_cache.py, records_fan.py and the Makefile pass the code on). Gate's
`commit_gate.ask_here` keeps its values (2 a quick check failed or the tip unpushed, 3 GitHub refused); remote.py turns
any nonzero answer into NOT ASKED.

## Replayed

Stage 1453's thirteen zero-case runs: the five knowable from the sources (a root path in LSF, `*Stage 1248*`, a file
that does not exist, two files apart by a space) are now refused here, before a runner is used; the TC-with-LTC four
were refused by 1453. Mishap's two are refused with the RE to type. Good filters (`table set*`, `measured:*,kinetics:*`,
`shock:*,smooth:*`, LSF test_shimmer.cpp) pass.

## Its limit

ctest's regex is read as Python's (ctest's own, KWSys's, is a subset): a part Python cannot read is taken to match. A
test case named by a C++ string with an escape other than `\"` or `\\` is not judged here; the runner's count judges it.

## Mended after its sign-off: a case name with an escape

Merging main before the land (2026-12-26, after 1449, 1450 and 1452) brought a lab_tests case named with a C++ escape:
`"... a 40 by 30 \"\u00d7\" read as \"close\" ..."` (test_reaction_log.cpp). `case_names` gave None for any name with
an escape it did not read, and one None turned the before-a-runner check off for every case of lab_tests. The self-test
failed on the merged tree (its Mishap case was no longer judged).

`case_text` now reads a name through `\"`, `\\`, `\uXXXX`, `\UXXXXXXXX`, `\xHH`, `\n` and `\t`. A name with any other
escape is still None. The self-test holds that every case name of lab_tests is read.

