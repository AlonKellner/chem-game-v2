# TDD 741: the sessions' hooks: no idle wait with nothing to wake it, no long foreground wait

Tooling only: no behaviour of the lab and no record moves. Flow's proposal B, the user's yes (2026-12-22, "Proceed with
your recommendation about Flows proposals"), and the Inbox's finding the same day (Screen sat 32 minutes in a foreground
`sleep 2900`, Pack 22 in a foreground `make land`).

## Why

Of about 260 session-hours of waiting in the 36 hours to 2026-12-22 11:00, 14 % were lost wake-ups: a session idle with
nothing in flight to wake it when what it waited on ended (Sep 330 minutes, Torch 142). A foreground wait hides the same
loss: the session shows busy, so `make sessions-stuck` (Stage 730) can't see it.

## What

| Phase | What | Test |
|---|---|---|
| 1 | `tools/session_hooks.py stop` (Claude Code's Stop hook): a background session (CLAUDE_JOB_DIR) about to go idle whose newest status line names a WAITING, with no task in flight and no wake set, is told once (per WAITING) to put the wait in the background, or act on it, or clear it. Never where `stop_hook_active` (no loop), never for the Inbox | `session_hooks_self_test` |
| 2 | `session_hooks.py pretool` (PreToolUse, Bash): a background session's foreground `sleep` of 240 s or more (one, or a for loop's in all), a while/until polling loop with a sleep, `make land`/`ask-wait`/`remote-wait`/`pre-land`, `remote.py wait`, `gh run watch` not sent to the background are refused (exit 2) with how to run them instead; `run_in_background` passes. Not for the Inbox; outside a background session nothing | the same |
| 3 | `.claude/settings.json` (checked in): both hooks. A session takes them when its worktree has them (main merged) and it starts again; a hook's own error lets the session go on | — |
