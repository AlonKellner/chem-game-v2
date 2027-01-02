# TDD 1871: what the review after landing found in its own tools

Tooling only: no behaviour of the lab, no digest and no golden moves. The first round of the review after landing (2027-01-02, 18 stages) read Stages 1786 and 1788 too, and found
eleven faults in them (F1 to F11, one a blocker). Each way round the rule "no test judges less without the user's word" it named is closed here.

| Finding | What was wrong | What it does now | Test |
|---|---|---|---|
| F1 (blocker) | any block put into a test with its braces closed was taken for a helper, so an early `return` behind a statement was not listed | a block is a helper where it begins with a function's, a lambda's or a type's own line; any other way out is listed, but for a `continue` or `break` of a loop put in with it | `changed_tests.py --self-test`: seven ways out, and five helpers and loops not listed |
| F2 | each line that begins with `*` or `//` was a comment: `*limit = x / 2;`, `* doctest::may_fail()`, `// ctest: checks` | those three run, so they are listed | the same |
| F3 | a test made from a row of a CMake table could go unlisted | each line changed or taken out below `if(CHEM_BUILD_TESTS)` is listed, and a `list(REMOVE_ITEM` or `list(FILTER` put in | the same |
| F4 | the Judge could rule on a test put aside by `#if 0`, a block comment, `if (false)` or an early return | none of `no_less`, `stricter`, `reasonable` is taken there: the user's words alone | `review_gate.py --self-test`, `looser` |
| F5 | any session could say its own finding mended, or another's | `mended`, `own` and `again` are Watch's or the Judge's; the mending stage landed after the finding | `review_landed.py --self-test` |
| F6 | three reads that never reached the model (no usage left, no network) left a stage unread for good | such a read is no try, and the round ends there; `review_landed.py again STAGE` has one that was given up read once more | the same |
| F7 | a raised shader or pass budget, or an entry of `tools/ci/mac_only.txt`, was not listed | the three files are records | `changed_tests.py --self-test` |
| F8 | a `no_less` given since the check stands elsewhere held after that check was gone | the ruling keeps the checks it leaned on; one gone, it lapses and the place is asked anew | `review_gate.py --self-test`, `leaning` |
| F9 | Watch was told a stage was given up at its first failure | only of one given up by this very read | by reading |
| F10 | `REPAIR=` with any open finding passed an open blocker | it names one of the blockers | by reading |
| F11 | a line put into the list's own rules was not listed | it is; `changed_tests.py` and `review_rulings.py` wait for the inbox's hand | `changed_tests.py --self-test` |

Found beside them, by Year1 and Torch on 2027-01-02: **`make claim` never asked for open blockers at all.** `peers.py` runs with `-I`, which leaves `tools/` off its path, so it printed
"the review after landing's ledger was not asked" and gave the number. The self-test had it in the same process, where the neighbour was loaded already. It finds its neighbours now, and the
test runs it with `-I` as make does.

## Measured

(The Judge, request 2339) For a way out the list is the two rules together: what the rule before listed or the new one lists. Nothing is listed less, so a loop put in with its own
`continue` is still asked about. Over 120 landings: 721 places before, 755 now, none gone; and every case of main's own self-test holds over the new rule with the answer it wanted.

Both lists over the last 60 landings on main: 319 places before, 332 now. None of the 319 is gone. Ten of the thirteen new ones are lines put into the list's own rules (F11). The other three
are blocks put into standing tests that hold a way out, which landed unlisted: `test_bar_boundaries.cpp:88` (Stage 1798), `test_goal_labels_seen.cpp:128` (1790) and `test_puzzle_solutions.cpp:79`
(1785). Read here, none of them puts a check aside: the first is the `return` of a lambda within a call, which the program lists for safety.

## Changed lines of main's tests

`review_landed_test.py`: two failed reads of the played reviewer now cost a dollar, since one that costs nothing did not reach the model and is no try (F6).
