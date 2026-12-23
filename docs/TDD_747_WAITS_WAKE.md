# TDD 747: a wait sent off with & is refused too

Tooling only: no behaviour of the lab and no record moves. A follow-up to Stage 741 (Flow's proposal B).

## Why

"In the background" (CLAUDE.md's word for `make ask-wait` and `make land`) was often read as a shell `&`. A process sent
off with `&` is no task of the session's: when it ends nothing wakes the session. That is the lost wake-up, 14 % of the
waits measured on 2026-12-22, and Flow did it too. Stage 741's Stop hook catches it once, at the session's idle.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `session_hooks.py pretool`: `make land`/`ask-wait`/`remote-wait`/`pre-land`, `remote.py wait`, `gh run watch` sent off with `&` or `nohup` are refused, with the same command to run by run_in_background | `session_hooks_self_test`: three more refused, `make play-ready ... &` still passes |
| 2 | CLAUDE.md: "in the background" is the Bash tool's run_in_background, never `&` | — |
