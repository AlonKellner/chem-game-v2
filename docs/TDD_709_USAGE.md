# Stage 709: the week's use of the plan, by session

**Stage:** 709 (2026-12-22; the inbox, question 186: after item 1). Tooling only: no behaviour of the lab and no record
moves.

## 1. Why

The plan's weekly limit is shared by every session and was over pace (the user, 2026-12-22). The inbox manages it
(measure, forecast, cut waste) but had no measure but a draft script of its own: which session spends what, and where
the week will end.

## 2. What changes

`tools/usage.py` (`make usage [TOP=] [SINCE=ISO]`), read-only:

- **What a session used.** Every answer in `~/.claude/projects/*/*.jsonl` (and the subagents' logs beside each, counted
  with their session) carries `message.usage`. A transcript repeats an answer split over several lines, so each is
  counted once, by its message id and request id. Calls and tokens: input, cache writes (an hour's, five minutes'),
  cache reads, output.
- **Weighed** by the API's list prices for Opus 5.5 (4, 8, 5, 0.20 and 20 dollars a million): one number to compare
  sessions and days, not a bill. Cache reads dominate the count (4.6 G tokens this week), which is why cost = calls x
  context (the usage rules).
- **Named** by the session's own name (its transcript's `customTitle` or `agentName`), else by the status line of a
  worktree it worked in (Stage 629), else its id's first 8 characters.
- **The week** runs from the last reset, Saturday 01:00 UTC. Each session's share of it and of the last 24 hours, and
  the week by day.
- **The plan's percent** is the client's cached figure (`~/.claude.json`, `cachedUsageUtilization.utilization.seven_day`),
  said with its age, and left out where fetched before this week's reset. Where known it is carried to the reset at
  the last 24 hours' pace (the percent a unit of weight bought this week, times the last day's weight, times the days
  left), and said OVER past 100 %. Nothing else of that file is read or printed.

## 3. The week at the build (2026-12-22, 09:00 UTC)

22,750 calls since Saturday 01:00. Wall 12.9 %, Smell 11.8 %, Dev 11.0 %, Pack 10.3 %, Torch 9.5 %, Smooth 8.7 %, Sep
8.1 %, Artifact 8.0 %, Year1 7.2 %, Inbox 5.5 %, the rest under 4 % each. By day: 270, 538, 732 and 194 so far. The
client's cached percent was from before the reset, so no forecast was given.

## Checks

- `usage_self_test` (`usage.py --self-test`): the week's start on and either side of the reset; an answer repeated in
  a transcript counted once; one before the week left out; a subagent's log counted with its session; an hour's cache
  write where the client gives no split; a session named by its own name before a worktree's; the plan's percent kept
  this week and left out from before it, and none without the file; the forecast and its OVER; the report's lines.

## Phases

| Phase | Status |
|---|---|
| `tools/usage.py`, its self-test, `make usage` | done |
| Docs (WORKFLOW, ARCHITECTURE, CHANGELOG, this) | done |
