# Stage 1441: a row a session in the main checkout, landed stages' rows hidden

Tooling; no behaviour, no record moves. The Inbox, 2026-12-25 19:35 UTC: Gate's status "2.8 h old", though it was set at 19:11.

`make status` kept one line a worktree (Stage 629). The main checkout is every session's, so there each session's line was
written over the last one's: Gate's of 19:11 was lost to another's. And a stage's line stayed for a day after its land:
of some 80 rows, 42 were of landed stages whose session had said a newer line.

## The change (`tools/status.py`)

- In the main checkout (`.git` a folder) a line is its session's own, by WHO. One said there with no WHO is nobody's: it takes no
  name from the line before it. `make status-clear WHO=` takes a session's away there. A line of before this stage goes when its own
  session says its next.
- `make sessions-status` hides a landed stage's row where the same session said a newer line, and counts them on its last
  line. A session's newest line is always shown, landed or not. `ALL=1` shows every row.

## Test

`status.py --self-test`: two sessions in one main checkout keep a line each; no name is taken over; a line of before; landed rows
hidden, a newest or a nameless one shown, ALL=1 whole.
