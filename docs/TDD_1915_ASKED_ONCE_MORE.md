# TDD 1915: a gate asked once over a sign-off, and the gestures' scripts in every screen stage's gate

Tooling only: no behaviour of the lab, no digest and no golden moves. Three faults, met or told on 2027-01-02.

| Fault | Seen on | What it does now | Test |
|---|---|---|---|
| A gate asked where a sign-off had moved the queued tip was not written to the list on disk (`train.py`, `ask_gate` by way of `signed_on`: its `ask` was set by then, so the call took itself for a test's), and the next conductor asked it again | 1864: asked at 05:23Z, cancelled at 05:38Z, asked again at 05:39Z by the conductor of 05:28Z | the tip is kept on disk as any other | `self_test_852`; the code before fails it |
| A ruling asked from a folder with no branch checked out was filed with an empty branch, and none could be given | request 2380 | the ask is refused there and says why; nothing is filed and no place kept as pending | `inbox.py --self-test` |
| A control put on the screen with no row in the gestures' list passed its gate and its train, and main was red | 1870: both left the four shares `lab_tests.gestures_1.1` to `_4.1` out for time | where a stage changes `native/game/src/ui*.cpp` or `ui*.hpp`, neither a limit nor the cover leaves them out of a release gate (`gate_cache.screen_must`); some eight runner minutes | `test_gate_cache.py` |

## Left out

- Three false refusals of the ruling tools (a lambda's own return, an argument added to a head, a new case under a changed line): Stage 1924, which waits for
  the user's word, since each makes the tools that hold the Judge's rulings refuse less.
- The tests that a gate left out for time, named at the ask: a stage of its own, by 2027-01-06.
- `ask_gate.py`'s self-test, which fails by chance where a commit's first nine digits are all decimal: with that stage.
- A gate that the train asks because a signed stage's tip has code no gate judged (1863, 1853): that is the train's rule, not this fault.
