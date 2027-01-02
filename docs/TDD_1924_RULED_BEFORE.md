# TDD 1924: a ruling already given on the same lines is carried, and four false refusals

Tooling only. **Each part makes the tools that hold the Judge's rulings refuse or ask less, so the stage waits for the user's word** (the Judge, 2027-01-02, request 2436). Each change of a line of main's tests is put to the Judge (Stage 1786), once a branch. A branch that carries another's commits had the same lines asked again: on 2027-01-02,
from 05:20Z, 1864's two counts were ruled five times and 1863's lines of `sm1_walk.hpp` twice.

At the ask, a place the Judge has ruled on already where it stands on another branch takes that ruling (`review_rulings.ruled_before`), and the ask says so: "as ruled in 2395 (stage-1863)".
It is the same place where its key is: the file, the test case it stands in, which of several alike there, the old lines and the new, letter for letter.

Asked as before:

- a place with any difference in one of these;
- one whose last ruling, on any branch, is a refusal: a refusal is never carried, nor passed over by an earlier ruling;
- a record, which a program makes;
- one ruled to lose nothing since its check stands elsewhere in the file, where that check does not stand in this branch's file;
- one **allowed by the user's own words**: those were said of the stage they name, and the Judge alone cannot give them to another.

The list that the user reads on Saturday names such a place once, where it was first ruled on.

## Three false refusals (out of Stage 1915)

| Fault | Seen on | What it does now | Test |
|---|---|---|---|
| An argument added to a Python function's head read as a limit changed | 1884 | a head with arguments added and nothing else changed is not listed; a default changed, an argument taken out or put in front still is | `changed_tests.py --self-test` |
| The `return` of a lambda put into a test was listed as a way out of the test, and `no_less` refused | 1875, `test_booknotes.cpp:533` | what stands in a lambda's braces leaves the lambda alone; one that does not close among the lines put in is read as before | the same |
| A new `TEST_CASE` right under a changed line of main's was compared with that line, so its limits were "changes of main's" | 1853, request 2392, `test_head.cpp:305` | compared is what stands for main's lines: new cases put in beside them are left out (`review_rulings.replacing`) | `review_gate_test.py` |

### What is still refused

A cut at the first new case would let a limit of main's be widened unseen where it stands under that case. So:

- Where main's own lines hold a case's head (a case renamed), all of the new lines are compared.
- A line of main's that now stands only among a new case's lines, with its number or its comparison changed, is refused (`review_rulings.elsewhere`).
- What follows a new case's closing brace stands for main's lines again.
- A check of main's that is gone is refused, unless it stands elsewhere in the file.

## One more (the Judge, 2027-01-02)

- **Lines that are on main already.** 1873 was asked about five lines that had landed with 1867 six minutes before: it carried 1867's commits, and not its
  merge, so the two were compared from before both. A place that main itself has changed so since they parted, letter for letter, is no longer listed.
  Taken back on main, it is listed again.

Not changed: 1893's place 6, held to be "a test of measured data or of an invariant" since a helper there is called `broken` and the spec writes of "broken grains". Tried and taken out: names of one
plain word let go of 587 names of main's (`aluminium` of `tools/molten_data.py` among them); and the function around the helper is `self_test`, as in every tool, those of measured data too.
The tool of that place holds names to sourced rows itself. Such a line stays the user's.

Not changed: a row added to a test's table of floors (2418). In that table a puzzle with no row is not held at all, so the row judges more; in a table of exceptions
the same line judges less. A program cannot tell which, so it stays the Judge's `reasonable`.

## Measured

- The list over main's last 120 landings: 661 places before, 657 now, none new. The four gone are each a lambda's own return: `test_bar_boundaries.cpp:88` (Stage 1798) and `:1969` (1757),
  `test_ui.cpp:2077` (1739) and `test_kept.cpp:193` (1737).
- 1853's place, as it was asked: the rule before refuses it with the words of request 2392, this one finds nothing looser.
- Carried rulings: of 437 places ruled on until 2027-01-02, 21 would have been carried, in ten requests; three of those requests (2376, 2381, 2409) had nothing else in them.

Test: `review_gate.py --self-test`, `carried`: the same lines on another branch are not asked; one changed figure, a line more, a record, a refusal since, a check gone are.
