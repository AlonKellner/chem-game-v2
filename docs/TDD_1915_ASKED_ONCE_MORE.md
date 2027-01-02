# TDD 1915: a gate asked once over a sign-off, and false refusals of the ruling tools

Tooling only: no behaviour of the lab, no digest and no golden moves. Six faults, met or told on 2027-01-02.

| Fault | Seen on | What it does now | Test |
|---|---|---|---|
| A gate asked where a sign-off had moved the queued tip was not written to the list on disk (`train.py`, `ask_gate` by way of `signed_on`: its `ask` was set by then, so the call took itself for a test's), and the next conductor asked it again | 1864: asked at 05:23Z, cancelled at 05:38Z, asked again at 05:39Z by the conductor of 05:28Z | the tip is kept on disk as any other | `self_test_852`; the code before fails it |
| An argument added to a Python function's head read as a limit changed | 1884 | a head with arguments added and nothing else changed is not listed; a default changed, an argument taken out or put in front still is | `changed_tests.py --self-test` |
| The `return` of a lambda put into a test was listed as a way out of the test, and `no_less` refused | 1875, `test_booknotes.cpp:533` | what stands in a lambda's braces leaves the lambda alone; one that does not close among the lines put in is read as before | the same |
| A new `TEST_CASE` right under a changed line of main's was compared with that line, so its limits were "changes of main's" | 1853, request 2392, `test_head.cpp:305` | compared is what stands for main's lines: new cases put in beside them are left out (`review_rulings.replacing`) | `review_gate_test.py` |
| A ruling asked from a folder with no branch checked out was filed with an empty branch, and none could be given | request 2380 | the ask is refused there and says why; nothing is filed and no place kept as pending | `inbox.py --self-test` |
| A control put on the screen with no row in the gestures' list passed its gate and its train, and main was red | 1870: both left the four shares `lab_tests.gestures_1.1` to `_4.1` out for time | where a stage changes `native/game/src/ui*.cpp` or `ui*.hpp`, neither a limit nor the cover leaves them out of a release gate (`gate_cache.screen_must`); some eight runner minutes | `test_gate_cache.py` |

## What is still refused

A cut at the first new case would let a limit of main's be widened unseen where it stands under that case. So:

- Where main's own lines hold a case's head (a case renamed), all of the new lines are compared.
- A line of main's that now stands only among a new case's lines, with its number or its comparison changed, is refused (`review_rulings.elsewhere`).
- What follows a new case's closing brace stands for main's lines again.
- A check of main's that is gone is refused, unless it stands elsewhere in the file.

## Measured

- The list over main's last 120 landings: 661 places before, 657 now, none new. The four gone are each a lambda's own return: `test_bar_boundaries.cpp:88` (Stage 1798) and `:1969` (1757),
  `test_ui.cpp:2077` (1739) and `test_kept.cpp:193` (1737).
- 1853's place, as it was asked: the rule before refuses it with the words of request 2392, this one finds nothing looser.

## Left out

- The tests that a gate left out for time, named at the ask: a stage of its own, by 2027-01-06.
- `ask_gate.py`'s self-test, which fails by chance where a commit's first nine digits are all decimal: with that stage.
- A gate that the train asks because a signed stage's tip has code no gate judged (1863, 1853): that is the train's rule, not this fault.
