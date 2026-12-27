# Stage 1627: a sign-off's gate is looked for, not taken from the words

Tooling only. The Inbox, 2026-12-27, on Watch's proposal: "YES, build it"; "a request whose words say 'gate passed' while the tool finds
none is refused outright as a false claim".

## Why

Request 1760 (Stage 1615) said "Branch gate passed". None had: its only full gate on GitHub started a minute after the signature. The
Inbox signed on the sentence, and the stage's train failed at 07:48 on 30 numbers with no entry in `data/sources.json`, a check of
seconds. `make ask` looked for the pace, the review, the kernel's run and the moved records, and never for the gate.

## What it does (`tools/ask_gate.py`)

- **The gate is found as the train finds it** (`train.own_gate`), on the commit asked or an earlier one of the branch where all that
  follows is main merged by itself, documents or generated files. `GAME_SPEC.md` counts as a document here: its version line meets
  main's at nearly every merge. A conflict settled by hand in code, a test or data wants a new gate.
- **`make ask`**: found and passed, the request says so with the commit and the run. Running, failed or none: not asked, or INCOMPLETE
  with that reason, as for the pace.
- **A claim that does not hold** ("gate passed", "gate green") is refused whatever INCOMPLETE says, unless its sentence names a run or a
  commit whose gate did pass.
- **The signature looks again** (`inbox.decide`), so a request made with a branch's older tools is held too: with no gate passed, the
  Inbox's why has to name the gate. The user's own signature stands over it.

A gate that failed on main's own known failures alone counts as passed, and is said. Documents alone need none. Where GitHub does not
answer, nothing is known, and that is said.

## Tests

`ask_gate.py --self-test`, on a repository of its own: each state; what follows a gate; claims true and false, 1760's words among them.
`inbox.py --self-test`: `make ask` and the signature whole, each refusal and what gets past it. Tried on the day's tips: Stage 1616's
gate is found, 1615's is said to have failed.

## Left out

- The Mac's own `make gate` keeps no commit, so it does not count here.
- What a passed gate left out for time or by its cover is not said here: `tools/ci.py left RUN` lists it.
- The claim is found by its words: one put another way is not seen, but the request then lacks the tool's own sentence.
