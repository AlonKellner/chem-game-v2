# TDD 1668: what judges is compared with main

Tooling alone (`tools/review_gate.py`, the reviewer's prompt v4): nothing of the game, its records or its tests moves.

**What happened.** Stage 1647's re-review blocked it as "judges less": it had dropped a test case. The stage had added that case itself,
two reviews earlier, and it was never on main. A re-review reads what changed since the last review, and held those lines to the stage's own
earlier commit. The user, 2026-12-27 (asked 17:00, answered 17:27 UTC, relayed by the Judge): a test the stage added itself and that never reached
main may go, provided the reviewer says no real cover is lost. Everything on main stays under the user's rule as it is.

| Phase | What | Self-test (`review_gate_test.py`, `own_lines`) |
|---|---|---|
| 1 | A place whose every line the stage added since main is marked `own` (by git's own diff of main to the reviewed tree, not by its words) | its own case dropped: `own` |
| 2 | An `own` place that judges less blocks unless the reviewer answers `cover_lost: false`; no answer counts as lost | passes on false; blocks on true and on none |
| 3 | A case of main's dropped blocks, whatever is said of cover; so does one piece that holds lines of both | both |
| 4 | A file with an `own` place is also held to main's lines, whole (`against: main`) | main's limit 0.1, made 0.05 and reviewed, then 0.9: blocked by main's 0.1; main's case moved by the stage and its copy then dropped: named |
| 5 | Where the branch holds another stage's work not landed yet, nothing is `own`; nor in a whole review, which compares with main already | both |
| 6 | Prompt v4: says the above; "the Judge" for "the Inbox" | |

Phase 4 is why comparing with the last review could not simply be turned off for the stage's own lines: a limit made stricter first and wider
later would have passed as the stage's own.

Tried on the case itself (56ce593a2 to 25e1fd407): its one place, 40 lines, is `own`, and nothing of main's is touched. No reviewer has been run
on prompt v4 yet: the first re-review after the land is its first use. Reviews already made stand: v3 stays on main.
